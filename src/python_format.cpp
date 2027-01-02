#include "python_format.h"

#include "big_int.h"
#include "decimal_number.h"
#include "engine_errors.h"
#include "filters.h"
#include "host_object.h"
#include "internal_value.h"
#include "markup.h"
#include "prompt_escape.h"
#include "recursion_guard.h"
#include "undefined.h"
#include "value_methods.h"
#include "value_visitors.h"

#include "fmt_include.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace
{
// The class of each error is Python's, ValueError or TypeError (docs/tasks/0510); an OverflowError
// is an IntegerOutOfRangeError
using PyClass = TemplateRuntimeError::PythonClass;

// The widest a width or a "*" argument is taken: one past the hard cap on any sequence, which
// CheckSequenceSize rejects before padding (docs/tasks/0263); Python pads to any width
constexpr int64_t MaxWidth = static_cast<int64_t>(MaxSequenceSize) + 1;

// A precision is a C int in Python, which rejects anything past it (docs/tasks/0752)
constexpr int64_t MaxPrecision = std::numeric_limits<int32_t>::max();

// The longest of a float conversion (CPython's DOUBLE_TO_STRING_PRECISION_MAX, in 3.12 from a late patch release)
constexpr int64_t MaxFloatPrecision = MaxPrecision - 1024;

std::string Str(const InternalValue& val, bool asRepr = false)
{
    std::string result;
    visitors::RenderValue(val, result, asRepr);
    return result;
}

const char* TypeName(const InternalValue& val)
{
    if (GetIf<double>(&val))
    {
        return "float";
    }
    if (GetIf<int64_t>(&val) || val.Kind() == ValueKind::BigInt)
    {
        return "int";
    }
    if (GetIf<bool>(&val))
    {
        return "bool";
    }
    if (val.IsNone())
    {
        return "NoneType";
    }
    if (const auto* info = GetUndefinedInfo(val))
    {
        return UndefinedClassName(*info);
    }
    if (GetIf<UndefinedValue>(&val))
    {
        return "Undefined";
    }
    if (val.Kind() == ValueKind::Map)
    {
        // A host object is its own type, as Python's message names it
        if (const auto* hostObject = GetHostObject(val))
        {
            return hostObject->TypeName();
        }
        return "dict";
    }
    if (auto list = AsList(val))
    {
        if (const char* iterator = IteratorTypeName(list->GetIteratorKind()))
        {
            return iterator;
        }
        if (const char* view = DictViewTypeName(list->GetIteratorKind()))
        {
            return view;
        }
        return visitors::PythonTypeName(*list);
    }
    return val.IsMarkup() ? "Markup" : "str";
}

size_t CodePoints(std::string_view str)
{
    return static_cast<size_t>(std::count_if(str.begin(), str.end(), [](char ch) { return (static_cast<unsigned char>(ch) & 0xC0) != 0x80; }));
}

void AppendUtf8(std::string& out, uint32_t cp)
{
    if (cp < 0x80)
    {
        out.push_back(static_cast<char>(cp));
    }
    else if (cp < 0x800)
    {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    else if (cp < 0x10000)
    {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    else
    {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

struct Spec
{
    bool left = false;
    bool plus = false;
    bool space = false;
    bool zero = false;
    bool alternate = false;
    int64_t width = -1;
    int64_t precision = -1;
};

std::string_view Sign(bool negative, const Spec& spec)
{
    if (negative)
    {
        return "-";
    }
    if (spec.plus)
    {
        return "+";
    }
    return spec.space ? " " : "";
}

// Appends a converted value padded to the width: zeros go after the sign and the 0x/0o prefix
void AppendPadded(std::string& out, std::string_view body, const Spec& spec, bool isNumber)
{
    auto length = static_cast<int64_t>(CodePoints(body));
    if (spec.width <= length)
    {
        out.append(body);
        return;
    }
    auto fill = static_cast<size_t>(spec.width - length);
    CheckSequenceSize(uint64_t{ out.size() } + body.size() + fill, "a formatted string");
    if (spec.left)
    {
        out.append(body);
        out.append(fill, ' ');
        return;
    }
    if (!spec.zero || !isNumber)
    {
        out.append(fill, ' ');
        out.append(body);
        return;
    }
    size_t pos = 0;
    if (pos < body.size() && (body[pos] == '-' || body[pos] == '+' || body[pos] == ' '))
    {
        ++pos;
    }
    if (pos + 1 < body.size() && body[pos] == '0' && std::strchr("xXob", body[pos + 1]))
    {
        pos += 2;
    }
    out.append(body.substr(0, pos));
    out.append(fill, '0');
    out.append(body.substr(pos));
}

// Appends sign, prefix, precision zeros and digits padded to the width
void AppendDigits(std::string& out, bool negative, std::string_view prefix, std::string_view digits, const Spec& spec)
{
    auto sign = Sign(negative, spec);
    // Every piece is ASCII, so the byte length is the width it takes
    size_t precisionZeros = spec.precision > static_cast<int64_t>(digits.size()) ? static_cast<size_t>(spec.precision) - digits.size() : 0;
    auto length = static_cast<int64_t>(sign.size() + prefix.size() + precisionZeros + digits.size());
    auto fill = spec.width > length ? static_cast<size_t>(spec.width - length) : 0;
    CheckSequenceSize(uint64_t{ out.size() } + static_cast<uint64_t>(length) + fill, "a formatted string");
    if (fill != 0 && !spec.left && !spec.zero)
    {
        out.append(fill, ' ');
    }
    out.append(sign);
    out.append(prefix);
    out.append(precisionZeros + (spec.zero && !spec.left ? fill : 0), '0');
    out.append(digits);
    if (fill != 0 && spec.left)
    {
        out.append(fill, ' ');
    }
}

void AppendInteger(std::string& out, int64_t value, char conversion, const Spec& spec)
{
    auto magnitude = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
    // 22 octal digits hold any 64-bit magnitude
    char digitsBuffer[24];
    char* digitsEnd = digitsBuffer;
    std::string_view prefix;
    switch (conversion)
    {
    case 'x':
        digitsEnd = fmt::format_to(digitsEnd, "{:x}", magnitude);
        prefix = spec.alternate ? "0x" : "";
        break;
    case 'X':
        digitsEnd = fmt::format_to(digitsEnd, "{:X}", magnitude);
        prefix = spec.alternate ? "0X" : "";
        break;
    case 'o':
        digitsEnd = fmt::format_to(digitsEnd, "{:o}", magnitude);
        prefix = spec.alternate ? "0o" : "";
        break;
    default:
        break;
    }
    // Decimal, the common case, skips fmt's format string
    const fmt::format_int decimal(magnitude);
    std::string_view digits = digitsEnd != digitsBuffer ? std::string_view(digitsBuffer, static_cast<size_t>(digitsEnd - digitsBuffer))
                                                        : std::string_view(decimal.data(), decimal.size());
    AppendDigits(out, value < 0, prefix, digits, spec);
}

// The same for an integer outside int64 (docs/tasks/0270): decimal digits are subject to
// CPython's digit limit, the power-of-two bases are not
void AppendBigInteger(std::string& out, const BigIntView& value, char conversion, const Spec& spec)
{
    std::string digits;
    std::string_view prefix;
    switch (conversion)
    {
    case 'x':
        digits = MagnitudeInBase(value, 16);
        prefix = spec.alternate ? "0x" : "";
        break;
    case 'X':
        digits = MagnitudeInBase(value, 16);
        std::transform(digits.begin(), digits.end(), digits.begin(), [](char ch) { return ch >= 'a' && ch <= 'f' ? static_cast<char>(ch - 'a' + 'A') : ch; });
        prefix = spec.alternate ? "0X" : "";
        break;
    case 'o':
        digits = MagnitudeInBase(value, 8);
        prefix = spec.alternate ? "0o" : "";
        break;
    default:
        digits = std::string(CheckedMagnitude(value));
        break;
    }
    AppendDigits(out, value.Sign() < 0, prefix, digits, spec);
}

// Python's ascii(): every code point beyond ASCII becomes a backslash escape of 2, 4 or 8 lowercase hex digits (x, u, U)
std::string AsciiEscape(std::string_view text)
{
    std::string result;
    result.reserve(text.size());
    for (size_t pos = 0; pos < text.size();)
    {
        auto lead = static_cast<unsigned char>(text[pos]);
        if (lead < 0x80)
        {
            result.push_back(text[pos++]);
            continue;
        }
        size_t length = lead >= 0xF0 ? 4 : (lead >= 0xE0 ? 3 : 2);
        uint32_t cp = lead & (0x3F >> (length - 1));
        size_t used = 1;
        for (; used < length && pos + used < text.size() && (static_cast<unsigned char>(text[pos + used]) & 0xC0) == 0x80; ++used)
        {
            cp = (cp << 6) | (static_cast<unsigned char>(text[pos + used]) & 0x3F);
        }
        pos += used;
        if (cp < 0x100)
        {
            fmt::format_to(std::back_inserter(result), "\\x{:02x}", cp);
        }
        else if (cp < 0x10000)
        {
            fmt::format_to(std::back_inserter(result), "\\u{:04x}", cp);
        }
        else
        {
            fmt::format_to(std::back_inserter(result), "\\U{:08x}", cp);
        }
    }
    return result;
}

void AppendFloat(std::string& out, double value, char conversion, const Spec& spec)
{
    auto precision = spec.precision < 0 ? 6 : spec.precision;
    if (precision > MaxFloatPrecision)
    {
        throw TemplateRuntimeError(PyClass::ValueError, "precision too big");
    }
    if (precision > MaxFmtPrecision && std::isfinite(value))
    {
        // %g drops trailing zeros unless '#' keeps them
        if (spec.alternate || (conversion != 'g' && conversion != 'G'))
        {
            CheckSequenceSize(uint64_t{ out.size() } + static_cast<uint64_t>(precision), "a formatted string");
        }
        std::string body(Sign(std::signbit(value), spec));
        body += FormatLongPrecision(std::fabs(value), conversion, precision, spec.alternate);
        AppendPadded(out, body, spec, true);
        return;
    }
    // The fmt spec mirrors the flags: "{:+#.{}e}" at most
    char format[16];
    size_t size = 0;
    format[size++] = '{';
    format[size++] = ':';
    if (spec.plus)
    {
        format[size++] = '+';
    }
    else if (spec.space)
    {
        format[size++] = ' ';
    }
    if (spec.alternate)
    {
        format[size++] = '#';
    }
    for (char ch : std::string_view(".{}"))
    {
        format[size++] = ch;
    }
    format[size++] = conversion;
    format[size++] = '}';
    // Short results stay in the buffer's inline storage
    fmt::memory_buffer body;
    fmt::format_to(std::back_inserter(body), fmt::runtime(std::string_view(format, size)), value, precision);
    AppendPadded(out, std::string_view(body.data(), body.size()), spec, true);
}

// The parse of one directive, after its '%'
class DirectiveParser
{
public:
    DirectiveParser(std::string_view format, size_t pos, PercentDirective& directive)
        : m_format(format)
        , m_pos(pos)
        , m_directive(directive)
    {
    }

    // Fills the directive and returns the position after it; a format that ends inside
    // the directive leaves its error there
    size_t Parse()
    {
        if (m_pos >= m_format.size())
        {
            m_directive.error = PercentDirective::Error::Incomplete;
            return m_pos;
        }
        if (Peek() == '(' && !Key())
        {
            m_directive.error = PercentDirective::Error::IncompleteKey;
            return m_pos;
        }
        Flags();
        if (!WidthAndPrecision())
        {
            return m_pos;
        }
        if (m_pos >= m_format.size())
        {
            m_directive.error = PercentDirective::Error::IncompleteAfterSpec;
            return m_pos;
        }
        m_directive.hasConversion = true;
        m_directive.index = m_pos;
        m_directive.conversion = m_format[m_pos++];
        return m_pos;
    }

private:
    [[nodiscard]] char Peek() const { return m_pos < m_format.size() ? m_format[m_pos] : '\0'; }

    // Nullopt past `limit`, where Python stops with an error
    std::optional<int64_t> Number(int64_t limit)
    {
        int64_t result = 0;
        while (Peek() >= '0' && Peek() <= '9')
        {
            const int64_t digit = m_format[m_pos++] - '0';
            if (result > (limit - digit) / 10)
            {
                return std::nullopt;
            }
            result = (result * 10) + digit;
        }
        return result;
    }

    // "(key)", with nested parentheses; false when it is not closed
    bool Key()
    {
        m_directive.hasKey = true;
        int depth = 1;
        m_directive.keyStart = ++m_pos;
        for (; m_pos < m_format.size() && depth != 0; ++m_pos)
        {
            if (m_format[m_pos] == '(')
            {
                ++depth;
            }
            else if (m_format[m_pos] == ')')
            {
                --depth;
            }
        }
        if (depth != 0)
        {
            return false;
        }
        m_directive.keySize = m_pos - 1 - m_directive.keyStart;
        return true;
    }

    void Flags()
    {
        for (;; ++m_pos)
        {
            switch (Peek())
            {
            case '-':
                m_directive.left = true;
                break;
            case '+':
                m_directive.plus = true;
                break;
            case ' ':
                m_directive.space = true;
                break;
            case '#':
                m_directive.alternate = true;
                break;
            case '0':
                m_directive.zero = true;
                break;
            default:
                return;
            }
        }
    }

    // Width and precision, each a number or '*', and an ignored length modifier; false for a number out of range,
    // whose error is left in the directive
    bool WidthAndPrecision()
    {
        if (Peek() == '*')
        {
            ++m_pos;
            m_directive.widthStar = true;
        }
        else if (Peek() >= '0' && Peek() <= '9')
        {
            const auto width = Number(std::numeric_limits<int64_t>::max());
            if (!width)
            {
                m_directive.error = PercentDirective::Error::WidthTooBig;
                return false;
            }
            m_directive.width = std::min(*width, MaxWidth);
        }
        if (Peek() == '.')
        {
            ++m_pos;
            if (Peek() == '*')
            {
                ++m_pos;
                m_directive.precisionStar = true;
            }
            else
            {
                const auto precision = Number(MaxPrecision);
                if (!precision)
                {
                    m_directive.error = PercentDirective::Error::PrecisionTooBig;
                    return false;
                }
                m_directive.precision = *precision;
            }
        }
        if (Peek() == 'h' || Peek() == 'l' || Peek() == 'L')
        {
            ++m_pos;
        }
        return true;
    }

    std::string_view m_format;
    size_t m_pos;
    PercentDirective& m_directive;
};

// Splits a format into directives, handing each to `sink` as it is read. Nothing here
// depends on the arguments, so the result can be kept; a format that ends in an error ends
// with a directive carrying it
template<typename Sink>
void ParsePercentFormat(std::string_view format, const Sink& sink)
{
    size_t literalStart = 0;
    size_t pos = 0;
    while (pos < format.size())
    {
        auto percent = format.find('%', pos);
        if (percent == std::string_view::npos)
        {
            break;
        }
        CountWork(1 + percent - pos);
        PercentDirective directive;
        directive.literalStart = literalStart;
        directive.literalSize = percent - literalStart;
        pos = percent + 1;
        // Only a bare "%%" is a literal percent; Python rejects '%' after a key, flags or width
        if (pos < format.size() && format[pos] == '%')
        {
            // The literal runs on from the second '%'
            literalStart = pos++;
            sink(directive);
            continue;
        }
        pos = DirectiveParser(format, pos, directive).Parse();
        sink(directive);
        if (directive.error != PercentDirective::Error::None)
        {
            return;
        }
        literalStart = pos;
    }
    if (literalStart < format.size())
    {
        PercentDirective tail;
        tail.literalStart = literalStart;
        tail.literalSize = format.size() - literalStart;
        sink(tail);
    }
}

// Formats the arguments by the directives of a format, parsed as it goes or ahead of time
class Formatter
{
public:
    Formatter(const InternalValue& values, bool markup, const detail::PromptEscaperImpl* prompt)
        : m_map(AsMap(values))
        , m_markup(markup)
        , m_prompt(prompt)
    {
        // A host list or tuple is read as the engine's own (IEngineHostObject::IsSequence)
        if (m_map && m_map->IsHost())
        {
            if (auto items = host::AsSequence(*m_map->GetHostObject()))
            {
                m_map.reset();
                if (items->IsTuple())
                {
                    m_owned = items->ToValueList();
                    m_args = m_owned.data();
                    m_count = m_owned.size();
                }
                else
                {
                    m_args = &values;
                    m_count = 1;
                    m_isMapping = true;
                }
                return;
            }
        }
        // An object such as namespace() is one argument, not a mapping of them
        if (m_map && m_map->GetObjectClass())
        {
            m_map.reset();
        }
        auto list = AsList(values);
        if (const auto* pair = GetIf<KeyValuePair>(&values))
        {
            // A dictsort pair is a two-item tuple (docs/tasks/0689)
            m_owned = { pair->key, pair->value };
            m_args = m_owned.data();
            m_count = m_owned.size();
        }
        else if (list && list->IsTuple())
        {
            // A tuple is read item by item; a list of unknown size is copied once
            if (auto size = list->GetSize())
            {
                m_list = list;
                m_count = *size;
            }
            else
            {
                m_owned = list->ToValueList();
                m_args = m_owned.data();
                m_count = m_owned.size();
            }
        }
        else
        {
            m_args = &values;
            m_count = 1;
        }
        // A mapping is used by key, so it is never "not all arguments converted"; nor is a
        // list, which Python's PyMapping_Check takes for one too, nor an undefined, whose
        // __getitem__ makes it one: `'xy' % missing` is 'xy' (docs/tasks/0297)
        if (GetIf<UndefinedValue>(&values))
        {
            m_undefined = &values;
        }
        m_isMapping = m_map.has_value() || (list && !list->IsTuple()) || m_undefined != nullptr;
    }

    Formatter(const InternalValue* args, size_t count, bool markup, const detail::PromptEscaperImpl* prompt)
        : m_args(args)
        , m_count(count)
        , m_markup(markup)
        , m_prompt(prompt)
    {
    }

    std::string Run(std::string_view format)
    {
        std::string result;
        result.reserve(format.size() + 16);
        ParsePercentFormat(format, [&](const PercentDirective& directive) {
            Directive(format, directive, result);
            // One directive adds at most a clamped width, so the total is checked after each (docs/tasks/0263)
            CheckSequenceSize(result.size(), "a formatted string");
        });
        return Finish(std::move(result));
    }

    std::string Run(std::string_view format, const std::vector<PercentDirective>& directives)
    {
        std::string result;
        result.reserve(format.size() + 16);
        for (const auto& directive : directives)
        {
            Directive(format, directive, result);
            CheckSequenceSize(result.size(), "a formatted string");
        }
        return Finish(std::move(result));
    }

private:
    [[nodiscard]] std::string Finish(std::string result) const
    {
        if (!m_isMapping && m_next < m_count)
        {
            throw TemplateRuntimeError(PyClass::TypeError, "not all arguments converted during string formatting");
        }
        return result;
    }

    // The reference stays valid until the next call
    const InternalValue& NextArg()
    {
        // After "(key)" the mapping value is the only argument left, and only once, as in
        // Python: "%(a)*d" and "%(a)s %s" run out of arguments
        if (m_keyed)
        {
            if (m_keyedUsed)
            {
                throw TemplateRuntimeError(PyClass::TypeError, "not enough arguments for format string");
            }
            m_keyedUsed = true;
            return m_keyedValue;
        }
        if (m_next >= m_count)
        {
            throw TemplateRuntimeError(PyClass::TypeError, "not enough arguments for format string");
        }
        auto index = m_next++;
        if (m_list)
        {
            m_listItem = m_list->GetValueByIndex(static_cast<int64_t>(index));
            return m_listItem;
        }
        return m_args[index];
    }

    int64_t StarArg()
    {
        const auto& val = NextArg();
        // markupsafe's helper wraps the '*' argument too, and it is not an int
        if (m_markup)
        {
            throw TemplateRuntimeError(PyClass::TypeError, "* wants int");
        }
        if (const auto* i = GetIf<int64_t>(&val))
        {
            return *i;
        }
        if (const auto* b = GetIf<bool>(&val))
        {
            return *b ? 1 : 0;
        }
        if (val.Kind() == ValueKind::BigInt)
        {
            ThrowIndexOverflow();
        }
        throw TemplateRuntimeError(PyClass::TypeError, "* wants int");
    }

    // Selects the mapping value named by "(key)" as the argument
    void Key(std::string_view name)
    {
        // An undefined's item is an error, or for ChainableUndefined itself
        if (m_undefined)
        {
            CheckUndefinedUse(*m_undefined, UndefinedUse::Attribute);
            m_keyedValue = *m_undefined;
            m_keyed = true;
            m_keyedUsed = false;
            return;
        }
        if (!m_map)
        {
            throw TemplateRuntimeError(PyClass::TypeError, "format requires a mapping");
        }
        std::string key(name);
        if (!m_map->HasValue(key))
        {
            methods::ThrowKeyError(InternalValue(key));
        }
        m_keyedValue = m_map->GetValueByName(key);
        m_keyed = true;
        m_keyedUsed = false;
    }

    // The steps run in the order Python takes them, so that the first error is the same
    void Directive(std::string_view format, const PercentDirective& directive, std::string& out) // NOLINT(readability-function-cognitive-complexity): score 31, kept whole (task 0600)
    {
        out.append(format.substr(directive.literalStart, directive.literalSize));
        if (!directive.hasConversion && directive.error == PercentDirective::Error::None)
        {
            return;
        }
        if (directive.error == PercentDirective::Error::Incomplete)
        {
            throw TemplateRuntimeError(PyClass::ValueError, "incomplete format");
        }
        if (directive.hasKey)
        {
            if (directive.error == PercentDirective::Error::IncompleteKey)
            {
                if (!m_map)
                {
                    throw TemplateRuntimeError(PyClass::TypeError, "format requires a mapping");
                }
                throw TemplateRuntimeError(PyClass::ValueError, "incomplete format key");
            }
            Key(format.substr(directive.keyStart, directive.keySize));
        }
        if (directive.error == PercentDirective::Error::WidthTooBig)
        {
            throw TemplateRuntimeError(PyClass::ValueError, "width too big");
        }
        Spec spec;
        spec.left = directive.left;
        spec.plus = directive.plus;
        spec.space = directive.space;
        spec.zero = directive.zero;
        spec.alternate = directive.alternate;
        spec.width = directive.width;
        spec.precision = directive.precision;
        if (directive.widthStar)
        {
            // Clamped like a literal width, so a huge or INT64_MIN star neither allocates nor overflows on negation
            spec.width = std::clamp(StarArg(), -MaxWidth, MaxWidth);
            if (spec.width < 0)
            {
                spec.left = true;
                spec.width = -spec.width;
            }
        }
        if (directive.precisionStar)
        {
            const auto precision = StarArg();
            if (precision > MaxPrecision || precision < std::numeric_limits<int32_t>::min())
            {
                throw IntegerOutOfRangeError("Python int too large to convert to C int");
            }
            spec.precision = std::max<int64_t>(precision, 0);
        }
        if (directive.error == PercentDirective::Error::PrecisionTooBig)
        {
            throw TemplateRuntimeError(PyClass::ValueError, "precision too big");
        }
        if (directive.error == PercentDirective::Error::IncompleteAfterSpec)
        {
            throw TemplateRuntimeError(PyClass::ValueError, "incomplete format");
        }

        auto conversion = directive.conversion;
        const auto& arg = NextArg();
        switch (conversion)
        {
        case 's':
        case 'r':
        case 'a':
            // str() of a StrictUndefined fails; its repr() does not
            if (conversion == 's')
            {
                CheckUndefinedUse(arg, UndefinedUse::Operator);
            }
            ConvertText(out, arg, conversion, spec, m_markup, m_prompt);
            break;
        case 'x':
        case 'X':
        case 'o':
            // markupsafe's helper has __int__ but no __index__, which these need
            if (m_markup)
            {
                throw TemplateRuntimeError(PyClass::TypeError, fmt::format("%{} format: an integer is required, not _MarkupEscapeHelper", conversion));
            }
            ConvertInteger(out, arg, conversion, spec);
            break;
        case 'd':
        case 'i':
        case 'u':
            if (m_markup)
            {
                if (auto converted = HelperInt(arg, conversion))
                {
                    ConvertInteger(out, *converted, conversion, spec);
                    break;
                }
            }
            // A plain int, the common case, inline: ConvertInteger's host numbers keep it out of line (docs/tasks/0635)
            if (const auto* i = GetIf<int64_t>(&arg))
            {
                AppendInteger(out, *i, conversion, spec);
                break;
            }
            CheckUndefinedUse(arg, UndefinedUse::Arithmetic);
            ConvertInteger(out, arg, conversion, spec);
            break;
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
            if (m_markup)
            {
                if (auto converted = HelperFloat(arg))
                {
                    ConvertFloat(out, InternalValue(*converted), conversion, spec);
                    break;
                }
            }
            CheckUndefinedUse(arg, UndefinedUse::Arithmetic);
            ConvertFloat(out, arg, conversion, spec);
            break;
        case 'c':
            // markupsafe's helper is neither an int nor a one-character string
            if (m_markup)
            {
                throw TemplateRuntimeError(PyClass::TypeError, "%c requires int or char");
            }
            ConvertChar(out, arg, spec);
            break;
        default:
            throw TemplateRuntimeError(PyClass::ValueError, fmt::format("unsupported format character '{}' (0x{:x}) at index {}", conversion, static_cast<unsigned char>(conversion), directive.index));
        }
    }
    // markupsafe's _MarkupEscapeHelper converts the argument of %d and %f with int() and float(),
    // which parse a string (docs/tasks/0210). Nullopt for a number, which converts as it is
    static bool IsNumber(const InternalValue& arg)
    {
        return visitors::IsNumber(arg) || arg.Kind() == ValueKind::BigInt;
    }

    static std::optional<InternalValue> HelperInt(const InternalValue& arg, char conversion)
    {
        if (IsNumber(arg))
        {
            return std::nullopt;
        }
        CheckUndefinedUse(arg, UndefinedUse::Arithmetic);
        if (auto text = filters::PythonNumberText(arg))
        {
            if (auto result = filters::PythonIntOfText(*text))
            {
                return result;
            }
        }
        if (IsStringValue(arg) || IsStringView(arg))
        {
            throw TemplateRuntimeError(PyClass::ValueError, fmt::format("invalid literal for int() with base 10: {}", Str(arg, true)));
        }
        // Python's %d reports int()'s TypeError as its own, naming the helper
        throw TemplateRuntimeError(PyClass::TypeError, fmt::format("%{} format: a real number is required, not _MarkupEscapeHelper", conversion));
    }

    static std::optional<double> HelperFloat(const InternalValue& arg)
    {
        if (IsNumber(arg))
        {
            return std::nullopt;
        }
        CheckUndefinedUse(arg, UndefinedUse::Arithmetic);
        if (auto text = filters::PythonNumberText(arg))
        {
            if (auto result = filters::PythonFloatOfText(*text))
            {
                return result;
            }
        }
        if (IsStringValue(arg) || IsStringView(arg))
        {
            throw TemplateRuntimeError(PyClass::ValueError, fmt::format("could not convert string to float: {}", Str(arg, true)));
        }
        throw TemplateRuntimeError(PyClass::TypeError, fmt::format("float() argument must be a string or a real number, not '{}'", TypeName(arg)));
    }

    // With `escape` (a Markup format) the text is escaped before precision cuts it, except
    // the str() of a Markup argument
    static void ConvertText(std::string& out, const InternalValue& arg, char conversion, const Spec& spec, bool escape, const detail::PromptEscaperImpl* prompt)
    {
        // str() of a narrow string is the string itself, so it is not copied
        std::string owned;
        auto view = conversion == 's' ? AsStringView<char>(arg) : std::nullopt;
        if (!view)
        {
            owned = Str(arg, conversion != 's');
            if (conversion == 'a')
            {
                owned = AsciiEscape(owned);
            }
            view = owned;
        }
        if (escape && (conversion != 's' || !arg.IsMarkup()))
        {
            owned = prompt ? detail::NeutralizeString(*prompt, *view) : EscapeHtml(*view);
            view = owned;
        }
        auto text = *view;
        if (spec.precision >= 0 && static_cast<size_t>(spec.precision) < CodePoints(text))
        {
            size_t count = 0;
            size_t cut = 0;
            for (; cut < text.size(); ++cut)
            {
                if ((static_cast<unsigned char>(text[cut]) & 0xC0) != 0x80 && count++ == static_cast<size_t>(spec.precision))
                {
                    break;
                }
            }
            text = text.substr(0, cut);
            // In prompt mode the cut end of the escaped text gets its separator back (docs/tasks/0636)
            std::string guarded;
            if (escape && prompt && prompt->GuardCut(text, false, true, guarded))
            {
                AppendPadded(out, guarded, spec, false);
                return;
            }
        }
        AppendPadded(out, text, spec, false);
    }

    static void ConvertInteger(std::string& out, const InternalValue& arg, char conversion, const Spec& spec)
    {
        bool isDecimal = conversion == 'd' || conversion == 'i' || conversion == 'u';
        if (const auto* i = GetIf<int64_t>(&arg))
        {
            AppendInteger(out, *i, conversion, spec);
            return;
        }
        if (const auto* b = GetIf<bool>(&arg))
        {
            AppendInteger(out, *b ? 1 : 0, conversion, spec);
            return;
        }
        if (const auto big = AsBigInt(arg))
        {
            AppendBigInteger(out, *big, conversion, spec);
            return;
        }
        const auto* d = GetIf<double>(&arg);
        if (d && isDecimal)
        {
            if (std::isnan(*d))
            {
                throw TemplateRuntimeError(PyClass::ValueError, "cannot convert float NaN to integer");
            }
            if (std::isinf(*d))
            {
                throw IntegerOutOfRangeError("cannot convert float infinity to integer");
            }
            if (std::fabs(*d) < 9223372036854775808.0)
            {
                AppendInteger(out, static_cast<int64_t>(*d), conversion, spec);
                return;
            }
            // Beyond int64 a double is an integer already: its exact digits are those of "{:.0f}"
            AppendDigits(out, *d < 0, "", fmt::format("{:.0f}", std::fabs(*d)), spec);
            return;
        }
        // A host number (np.int64, Fraction, a class with __index__) is the integer int() of it gives (task 0582)
        if (const auto* hostObject = GetHostObject(arg))
        {
            if (auto number = hostObject->ToInt(); number && (number->Kind() == ValueKind::Int || number->Kind() == ValueKind::BigInt))
            {
                ConvertInteger(out, *number, conversion, spec);
                return;
            }
        }
        throw TemplateRuntimeError(PyClass::TypeError, fmt::format("%{} format: {} is required, not {}", conversion, isDecimal ? "a real number" : "an integer", TypeName(arg)));
    }

    static void ConvertFloat(std::string& out, const InternalValue& arg, char conversion, const Spec& spec)
    {
        // Python prints NaN without its sign bit
        if (const auto* d = GetIf<double>(&arg))
        {
            AppendFloat(out, std::isnan(*d) ? std::fabs(*d) : *d, conversion, spec);
            return;
        }
        if (const auto* i = GetIf<int64_t>(&arg))
        {
            AppendFloat(out, static_cast<double>(*i), conversion, spec);
            return;
        }
        if (const auto* b = GetIf<bool>(&arg))
        {
            AppendFloat(out, *b ? 1.0 : 0.0, conversion, spec);
            return;
        }
        if (const auto big = AsBigInt(arg))
        {
            AppendFloat(out, BigIntToDouble(*big), conversion, spec);
            return;
        }
        // A host number is the float float() of it gives
        if (const auto* hostObject = GetHostObject(arg))
        {
            if (auto number = hostObject->ToFloat(); number && GetIf<double>(&*number))
            {
                ConvertFloat(out, *number, conversion, spec);
                return;
            }
        }
        throw TemplateRuntimeError(PyClass::TypeError, fmt::format("must be real number, not {}", TypeName(arg)));
    }

    static void ConvertChar(std::string& out, const InternalValue& arg, const Spec& spec)
    {
        std::string text;
        int64_t cp = -1;
        if (const auto* i = GetIf<int64_t>(&arg))
        {
            cp = *i;
        }
        else if (const auto* b = GetIf<bool>(&arg))
        {
            cp = *b ? 1 : 0;
        }
        else if (arg.Kind() == ValueKind::BigInt)
        {
            throw IntegerOutOfRangeError("%c arg not in range(0x110000)");
        }
        else if (!GetIf<double>(&arg) && !IsEmpty(arg))
        {
            auto str = GetAsSameString(std::string(), arg);
            if (!str || CodePoints(*str) != 1)
            {
                throw TemplateRuntimeError(PyClass::TypeError, "%c requires int or char");
            }
            text = *str;
        }
        else
        {
            throw TemplateRuntimeError(PyClass::TypeError, "%c requires int or char");
        }
        if (text.empty())
        {
            if (cp < 0 || cp > 0x10FFFF)
            {
                throw IntegerOutOfRangeError("%c arg not in range(0x110000)");
            }
            AppendUtf8(text, static_cast<uint32_t>(cp));
        }
        AppendPadded(out, text, spec, false);
    }

    std::optional<MapRef> m_map;
    // The undefined that is the whole right operand, a mapping to Python (Key)
    const InternalValue* m_undefined = nullptr;
    bool m_isMapping = false;
    // Positional arguments: an array, or a tuple read by index
    const InternalValue* m_args = nullptr;
    std::optional<ListRef> m_list;
    size_t m_count = 0;
    InternalValueList m_owned;
    InternalValue m_listItem;
    size_t m_next = 0;
    // Set by the first "(key)", for the rest of the format
    bool m_keyed = false;
    bool m_keyedUsed = false;
    InternalValue m_keyedValue;
    bool m_markup = false;
    // Neutralizes instead of HTML-escaping in prompt mode
    const detail::PromptEscaperImpl* m_prompt = nullptr;
};

} // namespace

std::string PythonPercentFormat(std::string_view format, const InternalValue& values, bool markup, const detail::PromptEscaperImpl* prompt)
{
    return Formatter(values, markup, prompt).Run(format);
}

std::string PythonPercentFormat(std::string_view format, const InternalValue* args, size_t count, bool markup, const detail::PromptEscaperImpl* prompt)
{
    return Formatter(args, count, markup, prompt).Run(format);
}

CompiledPercentFormat::CompiledPercentFormat(std::string format)
    : m_format(std::move(format))
{
    ParsePercentFormat(m_format, [this](const PercentDirective& directive) { m_pieces.push_back(directive); });
}

std::string CompiledPercentFormat::Format(const InternalValue& values) const
{
    return Formatter(values, false, nullptr).Run(m_format, m_pieces);
}

std::string CompiledPercentFormat::Format(const InternalValue* args, size_t count) const
{
    return Formatter(args, count, false, nullptr).Run(m_format, m_pieces);
}

} // namespace v2
} // namespace jinja2
