#include "value_methods.h"

#include "big_int.h"
#include "borrowed_cells.h"
#include "call_stop.h"
#include "case_mapping.h"
#include "cycle_collector.h"
#include "decimal_number.h"
#include "dialect.h"
#include "engine_errors.h"
#include "expression_evaluator.h"
#include "host_object.h"
#include "internal_value.h"
#include "markup.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "set_index.h"
#include "shared_value.h"
#include "stable_sort_values.h"
#include "template_dict.h"
#include "text_search.h"
#include "undefined.h"
#include "unicode_case.h"
#include "unicode_printable.h"
#include "unicode_tables.h"
#include "value_visitors.h"

#include "fmt_include.h"
#include <jinja2cpp/exception.h>
#include <jinja2cpp/markup.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std::string_literals;

namespace jinja2
{
inline namespace v2
{
namespace methods
{
namespace
{
[[noreturn]] void Raise(const std::string& message)
{
    throw TemplateRuntimeError(message);
}

std::string TypeName(const InternalValue& val)
{
    return visitors::PythonTypeName(val);
}

// Python's == (1 == 1.0, 'a' == 'a' across string kinds)
bool Equals(const InternalValue& lhs, const InternalValue& rhs)
{
    return ConvertToBool(Apply2<visitors::BinaryMathOperation>(lhs, rhs, BinaryExpression::LogicalEq));
}

// Python's PyObject_RichCompareBool, which list.index(), count(), remove() and a dict lookup use: an
// item is equal to itself, and a StrictUndefined refuses == (docs/tasks/0495)
bool ItemEquals(const InternalValue& lhs, const InternalValue& rhs)
{
    return CheckItemsCompare(lhs, rhs) || Equals(lhs, rhs);
}

// Python hashes a dict key before it looks at the dict: a list or a dict is a TypeError
void CheckHashable(const InternalValue& key)
{
    if (const char* type = UnhashableType(key))
    {
        ThrowUnhashable(type);
    }
}

// Positional argument `idx`, or the keyword argument `kwName` when the method takes one
const InternalValue* Arg(const CallParams& params, size_t idx, const char* kwName = nullptr)
{
    if (idx < params.posParams.size())
    {
        return &params.posParams[idx];
    }
    if (kwName)
    {
        auto p = params.kwParams.find(kwName);
        if (p != params.kwParams.end())
        {
            return &p->second;
        }
    }
    return nullptr;
}

const InternalValue* ArgOrNone(const CallParams& params, size_t idx, const char* kwName = nullptr)
{
    const auto* arg = Arg(params, idx, kwName);
    return !arg || arg->IsNone() ? nullptr : arg;
}

// Python's arity check; keyword arguments are accepted only where Python takes them
void CheckArgs(const CallParams& params, const char* name, size_t minArgs, size_t maxArgs, std::initializer_list<const char*> kwNames = {})
{
    for (const auto& kw : params.kwParams)
    {
        if (std::find_if(kwNames.begin(), kwNames.end(), [&kw](const char* n) { return kw.first == n; }) == kwNames.end())
        {
            Raise(std::string(name) + "() got an unexpected keyword argument '" + kw.first + "'");
        }
    }
    auto count = params.posParams.size() + params.kwParams.size();
    if (count < minArgs || params.posParams.size() > maxArgs)
    {
        if (minArgs == maxArgs)
        {
            Raise(fmt::format("{}() takes exactly {} argument{} ({} given)", name, minArgs, minArgs == 1 ? "" : "s", count));
        }
        if (count < minArgs)
        {
            Raise(fmt::format("{}() takes at least {} argument{} ({} given)", name, minArgs, minArgs == 1 ? "" : "s", count));
        }
        Raise(fmt::format("{}() takes at most {} argument{} ({} given)", name, maxArgs, maxArgs == 1 ? "" : "s", count));
    }
}

// A width or precision a method pads to counts against the same cap as every other string
// the template builds (maxSequenceSize, docs/tasks/0263); Python raises MemoryError or
// OverflowError well before a template could allocate this much
int64_t WidthArg(int64_t width)
{
    if (width > 0)
    {
        CheckSequenceSize(static_cast<uint64_t>(width), "a padded string");
    }
    return width;
}

int64_t IntArg(const InternalValue& val, const char* name)
{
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
    Raise(std::string(name) + "(): '" + TypeName(val) + "' object cannot be interpreted as an integer");
}

// Python's slice bounds: a negative index counts from the end, then it is clamped. A bound
// past int64 clamps too, as Python's _PyEval_SliceIndex does. str's methods take None for an
// omitted bound; list.index and tuple.index do not (`allowNone` false)
size_t SliceIndex(const InternalValue* val, size_t len, size_t def, bool allowNone = true)
{
    if (!val)
    {
        return def;
    }
    if (val->IsNone() && allowNone)
    {
        return def;
    }
    if (const auto big = AsBigInt(*val))
    {
        return big->Sign() < 0 ? 0 : len;
    }
    const auto* i = GetIf<int64_t>(val);
    const auto* b = GetIf<bool>(val);
    if (!i && !b)
    {
        Raise(allowNone ? "slice indices must be integers or None or have an __index__ method" : "slice indices must be integers or have an __index__ method");
    }
    auto idx = i ? *i : (*b ? 1 : 0);
    if (idx < 0)
    {
        idx += static_cast<int64_t>(len);
    }
    return static_cast<size_t>(std::min<int64_t>(std::max<int64_t>(idx, 0), static_cast<int64_t>(len)));
}

// Whether str's start argument lies past the end, where Python's find and startswith match
// nothing, not even an empty string; a positive bound past int64 does too
bool StartPastEnd(const InternalValue& start, size_t len, const char* name)
{
    if (const auto big = AsBigInt(start))
    {
        return big->Sign() > 0;
    }
    return IntArg(start, name) > static_cast<int64_t>(len);
}

InternalValue MakeTuple(InternalValueList items)
{
    return ListAdapter::CreateAdapter(std::move(items)).MarkAsTuple();
}

// ---------------------------------------------------------------------------------------
// str

// The ASCII fast paths of the case methods; other strings take case_mapping.h's full mappings
inline bool IsAsciiUpper(uint32_t cp)
{
    return cp >= 'A' && cp <= 'Z';
}
inline bool IsAsciiLower(uint32_t cp)
{
    return cp >= 'a' && cp <= 'z';
}
inline bool IsAlphaCp(uint32_t cp)
{
    return unicode::IsWordChar(cp) && !unicode::IsDecimal(cp) && cp != '_';
}

template<typename CharT>
struct StrOps
{
    using Str = std::basic_string<CharT>;
    using View = std::basic_string_view<CharT>;
    using Chars = std::vector<View>;

    static InternalValue Result(Str str) { return InternalValue(TargetString(std::move(str))); }

    static Str StrArg(View self, const InternalValue& val, const char* name)
    {
        auto str = GetAsSameString(self, val);
        if (!str || !IsStringValue(val))
        {
            Raise(std::string(name) + "() argument must be str, not " + TypeName(val));
        }
        return std::move(*str);
    }

    // The characters [b, e) of chars as a string
    static Str Join(const Chars& chars, size_t b, size_t e)
    {
        if (b >= e)
        {
            return Str();
        }
        // The characters are views into one string, so [b, e) is contiguous
        const auto* end = chars[e - 1].data() + chars[e - 1].size();
        return Str(chars[b].data(), static_cast<size_t>(end - chars[b].data())); // NOLINT(bugprone-suspicious-stringview-data-usage): sized
    }

    // The code unit offset of character idx
    static size_t UnitOffset(View self, const Chars& chars, size_t idx)
    {
        return idx >= chars.size() ? self.size() : static_cast<size_t>(chars[idx].data() - self.data());
    }

    // The character index of a code unit offset
    static size_t CharIndex(View self, const Chars& chars, size_t offset)
    {
        auto p = std::lower_bound(chars.begin(), chars.end(), self.data() + offset, [](View ch, const CharT* pos) { return ch.data() < pos; });
        return static_cast<size_t>(p - chars.begin());
    }

    static bool IsAscii(View self)
    {
        CountWork(self.size());
        return std::all_of(self.begin(), self.end(), [](CharT ch) { return CodeUnit(ch) < 0x80; });
    }

    // fn of each character of an ASCII string
    template<typename Fn>
    static Str MapChars(View self, const Fn& fn)
    {
        Str result;
        result.reserve(self.size());
        WorkMeter meter;
        for (auto ch : self)
        {
            meter.Count();
            result.push_back(static_cast<CharT>(fn(CodeUnit(ch))));
        }
        return result;
    }

    static InternalValue Upper(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "upper", 0, 0);
        if (!IsAscii(self))
        {
            return Result(UpperUnicode(self));
        }
        return Result(MapChars(self, [](uint32_t cp) { return IsAsciiLower(cp) ? cp - 32 : cp; }));
    }
    static InternalValue Lower(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "lower", 0, 0);
        if (!IsAscii(self))
        {
            return Result(LowerUnicode(self));
        }
        return Result(MapChars(self, [](uint32_t cp) { return IsAsciiUpper(cp) ? cp + 32 : cp; }));
    }
    // str.casefold(): lower() without the final sigma rule, and full folding ('ß' is 'ss')
    static InternalValue Casefold(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "casefold", 0, 0);
        if (!IsAscii(self))
        {
            Str result;
            CaseChars<CharT> chars(self);
            WorkMeter meter;
            for (size_t idx = 0; idx != chars.cps.size(); ++idx)
            {
                meter.Count();
                AppendMapped(result, chars, idx, unicode::ToFold);
            }
            return Result(std::move(result));
        }
        return Result(MapChars(self, [](uint32_t cp) { return IsAsciiUpper(cp) ? cp + 32 : cp; }));
    }
    static InternalValue Swapcase(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "swapcase", 0, 0);
        if (!IsAscii(self))
        {
            return Result(SwapcaseUnicode(self));
        }
        return Result(MapChars(self, [](uint32_t cp) {
            if (IsAsciiUpper(cp))
            {
                return cp + 32;
            }
            return IsAsciiLower(cp) ? cp - 32 : cp;
        }));
    }
    static InternalValue Title(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "title", 0, 0);
        if (!IsAscii(self))
        {
            return Result(PythonTitleUnicode(self));
        }
        bool prevCased = false;
        return Result(MapChars(self, [&prevCased](uint32_t cp) {
            bool isCased = IsAsciiUpper(cp) || IsAsciiLower(cp);
            if (isCased)
            {
                cp = prevCased ? (IsAsciiUpper(cp) ? cp + 32 : cp) : (IsAsciiLower(cp) ? cp - 32 : cp);
            }
            prevCased = isCased;
            return cp;
        }));
    }
    static InternalValue Capitalize(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "capitalize", 0, 0);
        if (!IsAscii(self))
        {
            return Result(CapitalizeUnicode(self));
        }
        bool first = true;
        return Result(MapChars(self, [&first](uint32_t cp) {
            auto mapped = first ? (IsAsciiLower(cp) ? cp - 32 : cp) : (IsAsciiUpper(cp) ? cp + 32 : cp);
            first = false;
            return mapped;
        }));
    }

    static InternalValue StripImpl(View self, const CallParams& params, const char* name, bool left, bool right)
    {
        CheckArgs(params, name, 0, 1);
        auto chars = SplitCodePoints(self);
        std::function<bool(View)> isStripped = [](View ch) { return unicode::IsSpace(CodePointValue(ch)); };
        WorkMeter meter;
        Str stripChars;
        std::optional<CharSet<CharT>> stripSet;
        if (const auto* arg = ArgOrNone(params, 0))
        {
            stripChars = StrArg(self, *arg, name);
            stripSet.emplace(View(stripChars));
            isStripped = [&stripSet, &meter](View ch) {
                meter.Count();
                return stripSet->Contains(ch);
            };
        }
        size_t b = 0;
        size_t e = chars.size();
        while (left && b < e && isStripped(chars[b]))
        {
            ++b;
        }
        while (right && e > b && isStripped(chars[e - 1]))
        {
            --e;
        }
        return Result(Join(chars, b, e));
    }
    static InternalValue Strip(View self, const CallParams& params, RenderContext&) { return StripImpl(self, params, "strip", true, true); }
    static InternalValue Lstrip(View self, const CallParams& params, RenderContext&) { return StripImpl(self, params, "lstrip", true, false); }
    static InternalValue Rstrip(View self, const CallParams& params, RenderContext&) { return StripImpl(self, params, "rstrip", false, true); }

    static InternalValue MakeList(std::vector<Str> parts)
    {
        InternalValueList items;
        items.reserve(parts.size());
        WorkMeter meter;
        for (auto& p : parts)
        {
            meter.Count();
            items.emplace_back(TargetString(std::move(p)));
        }
        return ListAdapter::CreateAdapter(std::move(items));
    }

    // str.split() without a separator, from the left
    static std::vector<Str> SplitWhitespace(const Chars& chars, int64_t maxSplit)
    {
        auto isSpace = [&chars](size_t idx) { return unicode::IsSpace(CodePointValue(chars[idx])); };
        std::vector<Str> parts;
        WorkMeter meter;
        size_t pos = 0;
        while (true)
        {
            // Each word is made and scanned; the characters were counted as they were split
            meter.Count();
            while (pos < chars.size() && isSpace(pos))
            {
                ++pos;
            }
            if (pos == chars.size())
            {
                break;
            }
            if (maxSplit >= 0 && static_cast<int64_t>(parts.size()) == maxSplit)
            {
                size_t end = chars.size();
                parts.push_back(Join(chars, pos, end));
                break;
            }
            size_t start = pos;
            while (pos < chars.size() && !isSpace(pos))
            {
                ++pos;
            }
            parts.push_back(Join(chars, start, pos));
        }
        return parts;
    }

    // str.rsplit() without a separator
    static std::vector<Str> RsplitWhitespace(const Chars& chars, int64_t maxSplit)
    {
        auto isSpace = [&chars](size_t idx) { return unicode::IsSpace(CodePointValue(chars[idx])); };
        std::vector<Str> parts;
        WorkMeter meter;
        size_t pos = chars.size();
        while (true)
        {
            meter.Count();
            while (pos > 0 && isSpace(pos - 1))
            {
                --pos;
            }
            if (pos == 0)
            {
                break;
            }
            if (maxSplit >= 0 && static_cast<int64_t>(parts.size()) == maxSplit)
            {
                parts.push_back(Join(chars, 0, pos));
                break;
            }
            size_t end = pos;
            while (pos > 0 && !isSpace(pos - 1))
            {
                --pos;
            }
            parts.push_back(Join(chars, pos, end));
        }
        std::reverse(parts.begin(), parts.end());
        return parts;
    }

    // str.split(sep), from the left
    static std::vector<Str> SplitOnSep(View self, const Str& sep, int64_t maxSplit)
    {
        std::vector<Str> parts;
        size_t start = 0;
        while (maxSplit < 0 || static_cast<int64_t>(parts.size()) < maxSplit)
        {
            auto p = FindText<CharT>(self, sep, start);
            if (p == View::npos)
            {
                break;
            }
            parts.emplace_back(self.substr(start, p - start));
            start = p + sep.size();
        }
        parts.emplace_back(self.substr(start));
        return parts;
    }

    // str.rsplit(sep)
    static std::vector<Str> RsplitOnSep(View self, const Str& sep, int64_t maxSplit)
    {
        std::vector<Str> parts;
        size_t end = self.size();
        while (maxSplit < 0 || static_cast<int64_t>(parts.size()) < maxSplit)
        {
            if (end < sep.size())
            {
                break;
            }
            auto p = RfindText<CharT>(self.substr(0, end), sep);
            if (p == View::npos)
            {
                break;
            }
            parts.emplace_back(self.substr(p + sep.size(), end - p - sep.size()));
            end = p;
        }
        parts.emplace_back(self.substr(0, end));
        std::reverse(parts.begin(), parts.end());
        return parts;
    }

    static InternalValue SplitImpl(View self, const CallParams& params, const char* name, bool fromRight)
    {
        CheckArgs(params, name, 0, 2, { "sep", "maxsplit" });
        const auto* sepArg = ArgOrNone(params, 0, "sep");
        const auto* maxArg = Arg(params, 1, "maxsplit");
        int64_t maxSplit = !maxArg ? -1 : IntArg(*maxArg, name);

        if (!sepArg)
        {
            // Runs of whitespace separate; leading and trailing whitespace is dropped
            auto chars = SplitCodePoints(self);
            return MakeList(fromRight ? RsplitWhitespace(chars, maxSplit) : SplitWhitespace(chars, maxSplit));
        }

        auto sep = StrArg(self, *sepArg, name);
        if (sep.empty())
        {
            Raise("empty separator");
        }
        return MakeList(fromRight ? RsplitOnSep(self, sep, maxSplit) : SplitOnSep(self, sep, maxSplit));
    }
    static InternalValue Split(View self, const CallParams& params, RenderContext&) { return SplitImpl(self, params, "split", false); }
    static InternalValue Rsplit(View self, const CallParams& params, RenderContext&) { return SplitImpl(self, params, "rsplit", true); }

    static InternalValue Splitlines(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "splitlines", 0, 1, { "keepends" });
        const auto* keepArg = Arg(params, 0, "keepends");
        bool keepEnds = keepArg != nullptr && ConvertToBool(*keepArg);
        auto chars = SplitCodePoints(self);
        std::vector<Str> parts;
        WorkMeter meter;
        size_t start = 0;
        for (size_t pos = 0; pos < chars.size(); ++pos)
        {
            meter.Count();
            auto cp = CodePointValue(chars[pos]);
            bool isBreak = (cp >= 0x0A && cp <= 0x0D) || (cp >= 0x1C && cp <= 0x1E) || cp == 0x85 || cp == 0x2028 || cp == 0x2029;
            if (!isBreak)
            {
                continue;
            }
            size_t end = pos + 1;
            if (cp == '\r' && end < chars.size() && CodePointValue(chars[end]) == '\n')
            {
                ++end;
            }
            parts.push_back(Join(chars, start, keepEnds ? end : pos));
            start = end;
            pos = end - 1;
        }
        if (start < chars.size())
        {
            parts.push_back(Join(chars, start, chars.size()));
        }
        return MakeList(std::move(parts));
    }

    static InternalValue JoinMethod(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "join", 1, 1);
        bool isConverted = false;
        auto list = ConvertToList(params.posParams[0], isConverted, false);
        if (!isConverted)
        {
            Raise("can only join an iterable");
        }
        Str result;
        size_t idx = 0;
        for (const auto& item : list)
        {
            auto str = GetAsSameString(self, item);
            if (!str || !IsStringValue(item))
            {
                Raise(fmt::format("sequence item {}: expected str instance, {} found", idx, TypeName(item)));
            }
            CheckSequenceSize(uint64_t{ result.size() } + (idx != 0 ? self.size() : 0) + str->size(), "a joined string");
            if (idx++ != 0)
            {
                result.append(self.begin(), self.end());
            }
            result += *str;
        }
        return Result(std::move(result));
    }

    static InternalValue Replace(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "replace", 2, 3, { "count" });
        auto oldStr = StrArg(self, params.posParams[0], "replace");
        auto newStr = StrArg(self, params.posParams[1], "replace");
        const auto* countArg = Arg(params, 2, "count");
        int64_t count = !countArg ? -1 : IntArg(*countArg, "replace");
        Str result;
        if (oldStr.empty())
        {
            // An empty pattern matches before every character and at the end
            auto chars = SplitCodePoints(self);
            WorkMeter meter;
            for (size_t n = 0; n <= chars.size(); ++n)
            {
                meter.Count();
                if (count < 0 || static_cast<int64_t>(n) < count)
                {
                    CheckSequenceSize(uint64_t{ result.size() } + newStr.size() + (n < chars.size() ? chars[n].size() : 0),
                                      "a replaced string");
                    result += newStr;
                }
                if (n < chars.size())
                {
                    result.append(chars[n].begin(), chars[n].end());
                }
            }
            return Result(std::move(result));
        }
        size_t start = 0;
        for (int64_t done = 0; count < 0 || done < count; ++done)
        {
            auto p = FindText<CharT>(self, oldStr, start);
            if (p == View::npos)
            {
                break;
            }
            CheckSequenceSize(uint64_t{ result.size() } + (p - start) + newStr.size(), "a replaced string");
            result.append(self.begin() + static_cast<std::ptrdiff_t>(start), self.begin() + static_cast<std::ptrdiff_t>(p));
            result += newStr;
            start = p + oldStr.size();
        }
        result.append(self.begin() + static_cast<std::ptrdiff_t>(start), self.end());
        return Result(std::move(result));
    }

    // self[start:end] for the methods that take optional start and end arguments; none where
    // Python's find, count and startswith match nothing, not even an empty string: a start past
    // the end (a positive one past int64 too) or an end before the start. Both bounds are
    // checked first, as Python parses them before it looks at either
    static std::optional<View> Window(View self, const Chars& chars, const CallParams& params, size_t firstIdx, const char* name, size_t* startChar = nullptr)
    {
        const auto* startArg = Arg(params, firstIdx);
        auto start = SliceIndex(startArg, chars.size(), 0);
        auto end = SliceIndex(Arg(params, firstIdx + 1), chars.size(), chars.size());
        if (end < start || (startArg && !startArg->IsNone() && StartPastEnd(*startArg, chars.size(), name)))
        {
            return std::nullopt;
        }
        if (startChar)
        {
            *startChar = start;
        }
        auto b = UnitOffset(self, chars, start);
        return self.substr(b, UnitOffset(self, chars, end) - b);
    }

    static InternalValue AffixImpl(View self, const CallParams& params, const char* name, bool atStart)
    {
        CheckArgs(params, name, 1, 3);
        auto chars = SplitCodePoints(self);
        // A range that matches nothing still checks each affix's type, as Python's tail match does
        const auto range = Window(self, chars, params, 1, name);
        auto matches = [&](const InternalValue& affixVal) {
            auto affix = GetAsSameString(self, affixVal);
            if (!affix || !IsStringValue(affixVal))
            {
                Raise(std::string(name) + " first arg must be str or a tuple of str, not " + TypeName(affixVal));
            }
            if (!range)
            {
                return false;
            }
            const auto window = *range;
            if (affix->size() > window.size())
            {
                return false;
            }
            return atStart ? window.substr(0, affix->size()) == View(*affix) : window.substr(window.size() - affix->size()) == View(*affix);
        };
        const auto& affixes = params.posParams[0];
        // A dictsort pair is a tuple of two
        InternalValue pairStorage;
        if (auto list = AsList(PairAsTuple(affixes, pairStorage)))
        {
            if (!list->IsTuple())
            {
                Raise(std::string(name) + " first arg must be str or a tuple of str, not list");
            }
            for (const auto& item : *list)
            {
                if (matches(item))
                {
                    return InternalValue(true);
                }
            }
            return InternalValue(false);
        }
        return InternalValue(matches(affixes));
    }
    static InternalValue Startswith(View self, const CallParams& params, RenderContext&) { return AffixImpl(self, params, "startswith", true); }
    static InternalValue Endswith(View self, const CallParams& params, RenderContext&) { return AffixImpl(self, params, "endswith", false); }

    static int64_t FindImpl(View self, const CallParams& params, const char* name, bool fromRight)
    {
        CheckArgs(params, name, 1, 3);
        auto sub = StrArg(self, params.posParams[0], name);
        auto chars = SplitCodePoints(self);
        size_t startChar = 0;
        const auto range = Window(self, chars, params, 1, name, &startChar);
        if (!range)
        {
            return -1;
        }
        const auto window = *range;
        if (sub.empty())
        {
            return static_cast<int64_t>(fromRight ? CharIndex(self, chars, static_cast<size_t>(window.data() - self.data()) + window.size()) : startChar);
        }
        auto p = fromRight ? RfindText<CharT>(window, sub) : FindText<CharT>(window, sub);
        if (p == View::npos)
        {
            return -1;
        }
        return static_cast<int64_t>(CharIndex(self, chars, static_cast<size_t>(window.data() - self.data()) + p));
    }
    static InternalValue Find(View self, const CallParams& params, RenderContext&) { return FindImpl(self, params, "find", false); }
    static InternalValue Rfind(View self, const CallParams& params, RenderContext&) { return FindImpl(self, params, "rfind", true); }
    static InternalValue Index(View self, const CallParams& params, RenderContext&)
    {
        auto result = FindImpl(self, params, "index", false);
        if (result < 0)
        {
            Raise("substring not found");
        }
        return result;
    }
    static InternalValue Rindex(View self, const CallParams& params, RenderContext&)
    {
        auto result = FindImpl(self, params, "rindex", true);
        if (result < 0)
        {
            Raise("substring not found");
        }
        return result;
    }

    static InternalValue Count(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "count", 1, 3);
        auto sub = StrArg(self, params.posParams[0], "count");
        auto chars = SplitCodePoints(self);
        const auto range = Window(self, chars, params, 1, "count");
        if (!range)
        {
            return static_cast<int64_t>(0);
        }
        const auto window = *range;
        if (sub.empty())
        {
            return static_cast<int64_t>(CodePointCount(window) + 1);
        }
        int64_t result = 0;
        for (auto p = FindText<CharT>(window, sub); p != View::npos; p = FindText<CharT>(window, sub, p + sub.size()))
        {
            ++result;
        }
        return result;
    }

    template<typename Pred>
    static InternalValue AllChars(View self, const CallParams& params, const char* name, const Pred& pred)
    {
        CheckArgs(params, name, 0, 0);
        auto chars = SplitCodePoints(self);
        if (chars.empty())
        {
            return InternalValue(false);
        }
        WorkMeter meter;
        return InternalValue(std::all_of(chars.begin(), chars.end(), [&pred, &meter](View ch) {
            meter.Count();
            return pred(CodePointValue(ch));
        }));
    }
    static InternalValue Isdigit(View self, const CallParams& params, RenderContext&) { return AllChars(self, params, "isdigit", unicode::IsDigit); }
    static InternalValue Isdecimal(View self, const CallParams& params, RenderContext&) { return AllChars(self, params, "isdecimal", unicode::IsDecimal); }
    static InternalValue Isnumeric(View self, const CallParams& params, RenderContext&) { return AllChars(self, params, "isnumeric", unicode::IsNumeric); }
    // isascii() and isprintable() hold for the empty string, unlike the other tests
    static InternalValue Isascii(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "isascii", 0, 0);
        return InternalValue(IsAscii(self));
    }
    static InternalValue Isprintable(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "isprintable", 0, 0);
        auto chars = SplitCodePoints(self);
        return InternalValue(std::all_of(chars.begin(), chars.end(), [](View ch) { return detail::IsPythonPrintable(CodePointValue(ch)); }));
    }
    static InternalValue Isidentifier(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "isidentifier", 0, 0);
        auto chars = SplitCodePoints(self);
        if (chars.empty() || !unicode::IsXidStart(CodePointValue(chars.front())))
        {
            return InternalValue(false);
        }
        return InternalValue(std::all_of(std::next(chars.begin()), chars.end(), [](View ch) { return unicode::IsXidContinue(CodePointValue(ch)); }));
    }
    static InternalValue Isalpha(View self, const CallParams& params, RenderContext&) { return AllChars(self, params, "isalpha", IsAlphaCp); }
    static InternalValue Isalnum(View self, const CallParams& params, RenderContext&)
    {
        return AllChars(self, params, "isalnum", [](uint32_t cp) { return unicode::IsWordChar(cp) && cp != '_'; });
    }
    static InternalValue Isspace(View self, const CallParams& params, RenderContext&) { return AllChars(self, params, "isspace", unicode::IsSpace); }

    // CPython's unicode_isupper and unicode_islower (IsCaseOnly)
    static InternalValue CaseCheck(View self, const CallParams& params, const char* name, bool upper)
    {
        CheckArgs(params, name, 0, 0);
        return InternalValue(IsCaseOnly(self, upper));
    }
    static InternalValue Isupper(View self, const CallParams& params, RenderContext&) { return CaseCheck(self, params, "isupper", true); }
    static InternalValue Islower(View self, const CallParams& params, RenderContext&) { return CaseCheck(self, params, "islower", false); }
    // CPython's unicode_istitle: uppercase and titlecase characters only start a run of cased
    // characters, lowercase ones only continue one
    static InternalValue Istitle(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "istitle", 0, 0);
        bool hasCased = false;
        bool prevCased = false;
        for (auto ch : SplitCodePoints(self))
        {
            auto cp = CodePointValue(ch);
            if (unicode::IsUppercase(cp) || unicode::IsTitlecase(cp))
            {
                if (prevCased)
                {
                    return InternalValue(false);
                }
                prevCased = hasCased = true;
            }
            else if (unicode::IsLowercase(cp))
            {
                if (!prevCased)
                {
                    return InternalValue(false);
                }
                prevCased = hasCased = true;
            }
            else
            {
                prevCased = false;
            }
        }
        return InternalValue(hasCased);
    }

    static InternalValue Zfill(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "zfill", 1, 1);
        auto width = WidthArg(IntArg(params.posParams[0], "zfill"));
        auto len = static_cast<int64_t>(CodePointCount(self));
        if (width <= len)
        {
            return Result(Str(self.begin(), self.end()));
        }
        Str result(static_cast<size_t>(width - len), static_cast<CharT>('0'));
        if (!self.empty() && (self[0] == '+' || self[0] == '-'))
        {
            return Result(Str(1, self[0]) + result + Str(self.begin() + 1, self.end()));
        }
        return Result(result + Str(self.begin(), self.end()));
    }

    static InternalValue PadImpl(View self, const CallParams& params, const char* name, int align)
    {
        CheckArgs(params, name, 1, 2);
        auto width = WidthArg(IntArg(params.posParams[0], name));
        Str fill(1, static_cast<CharT>(' '));
        if (const auto* fillArg = Arg(params, 1))
        {
            fill = StrArg(self, *fillArg, name);
            if (CodePointCount(View(fill)) != 1)
            {
                Raise("The fill character must be exactly one character long"s);
            }
        }
        auto len = static_cast<int64_t>(CodePointCount(self));
        if (width <= len)
        {
            return Result(Str(self.begin(), self.end()));
        }
        auto pad = width - len;
        // Python's center() puts the odd character on the left when the width is odd
        int64_t left = (pad / 2) + (pad & width & 1);
        if (align != 0)
        {
            left = align < 0 ? 0 : pad;
        }
        Str result;
        for (int64_t n = 0; n < left; ++n)
        {
            result += fill;
        }
        result.append(self.begin(), self.end());
        for (int64_t n = left; n < pad; ++n)
        {
            result += fill;
        }
        return Result(std::move(result));
    }
    static InternalValue Center(View self, const CallParams& params, RenderContext&) { return PadImpl(self, params, "center", 0); }
    static InternalValue Ljust(View self, const CallParams& params, RenderContext&) { return PadImpl(self, params, "ljust", -1); }
    static InternalValue Rjust(View self, const CallParams& params, RenderContext&) { return PadImpl(self, params, "rjust", 1); }

    static InternalValue PartitionImpl(View self, const CallParams& params, const char* name, bool fromRight)
    {
        CheckArgs(params, name, 1, 1);
        auto sep = StrArg(self, params.posParams[0], name);
        if (sep.empty())
        {
            Raise("empty separator");
        }
        auto p = fromRight ? RfindText<CharT>(self, sep) : FindText<CharT>(self, sep);
        Str whole(self.begin(), self.end());
        if (p == View::npos)
        {
            return fromRight ? MakeTuple({ TargetString(Str()), TargetString(Str()), TargetString(whole) })
                             : MakeTuple({ TargetString(whole), TargetString(Str()), TargetString(Str()) });
        }
        return MakeTuple({ TargetString(Str(self.substr(0, p))), TargetString(sep), TargetString(Str(self.substr(p + sep.size()))) });
    }
    static InternalValue Partition(View self, const CallParams& params, RenderContext&) { return PartitionImpl(self, params, "partition", false); }
    static InternalValue Rpartition(View self, const CallParams& params, RenderContext&) { return PartitionImpl(self, params, "rpartition", true); }

    static InternalValue Removeprefix(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "removeprefix", 1, 1);
        auto prefix = StrArg(self, params.posParams[0], "removeprefix");
        if (self.substr(0, prefix.size()) == View(prefix))
        {
            self.remove_prefix(prefix.size());
        }
        return Result(Str(self.begin(), self.end()));
    }
    static InternalValue Removesuffix(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "removesuffix", 1, 1);
        auto suffix = StrArg(self, params.posParams[0], "removesuffix");
        if (!suffix.empty() && self.size() >= suffix.size() && self.substr(self.size() - suffix.size()) == View(suffix))
        {
            self.remove_suffix(suffix.size());
        }
        return Result(Str(self.begin(), self.end()));
    }

    // Python's expandtabs: a tab pads to the next multiple of tabsize columns, \n and \r start
    // column 0 again, a tabsize of 0 or less drops tabs; columns count code points. The size is
    // checked against the sequence cap before the string is built (docs/tasks/0452)
    static InternalValue Expandtabs(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "expandtabs", 0, 1, { "tabsize" });
        int64_t tabsize = 8;
        if (const auto* arg = Arg(params, 0, "tabsize"))
        {
            tabsize = IntArg(*arg, "expandtabs");
            // Python's tabsize is a C int
            if (tabsize < std::numeric_limits<int>::min() || tabsize > std::numeric_limits<int>::max())
            {
                Raise("OverflowError: Python int too large to convert to C int"s);
            }
        }
        uint64_t size = 0;
        auto forEachPiece = [&self, tabsize](const auto& fn) {
            int64_t column = 0;
            WorkMeter meter;
            for (auto ch : self)
            {
                meter.Count();
                if (ch == '\t')
                {
                    if (tabsize > 0)
                    {
                        const auto pad = tabsize - (column % tabsize);
                        column += pad;
                        fn(ch, pad);
                    }
                    continue;
                }
                fn(ch, 0);
                if (ch == '\n' || ch == '\r')
                {
                    column = 0;
                }
                else if (!IsCodePointTail(ch))
                {
                    ++column;
                }
            }
        };
        // Each step stays within the cap, so neither the size nor the column overflows
        forEachPiece([&size](CharT, int64_t pad) {
            size += pad > 0 ? static_cast<uint64_t>(pad) : 1;
            CheckSequenceSize(size, "an expanded string");
        });
        Str result;
        result.reserve(static_cast<size_t>(size));
        forEachPiece([&result](CharT ch, int64_t pad) {
            if (pad > 0)
            {
                result.append(static_cast<size_t>(pad), static_cast<CharT>(' '));
            }
            else
            {
                result.push_back(ch);
            }
        });
        return Result(std::move(result));
    }

    // table[cp] as str.translate looks it up: nullopt where the table has no such item (Python's
    // LookupError, which keeps the character)
    static std::optional<InternalValue> TranslateLookup(const InternalValue& table, uint32_t cp, RenderContext& context)
    {
        const InternalValue key(static_cast<int64_t>(cp));
        if (table.IsUndefined())
        {
            CheckUndefinedUse(table, UndefinedUse::Attribute);
            return std::nullopt;
        }
        if (const auto* host = GetHostObject(table))
        {
            return host->GetItem(key);
        }
        if (const auto map = AsMap(table); map && map->GetAttrPolicy() != MapAttrPolicy::KeysOnly)
        {
            return map->FindItem(key);
        }
        const auto list = AsList(table);
        if (table.Kind() == ValueKind::KeyValuePair)
        {
            // A dictsort pair: a tuple of two
            return cp < 2 ? std::optional<InternalValue>(Subscript(table, key, &context)) : std::nullopt;
        }
        if (list && table.Kind() == ValueKind::List && list->GetIteratorKind() == IteratorKind::None)
        {
            const auto size = list->GetSize();
            return size && cp < *size ? std::optional<InternalValue>(Subscript(table, key, &context)) : std::nullopt;
        }
        Raise("'" + TypeName(table) + "' object is not subscriptable");
    }

    // Python's str.translate(table): each character's table item is None (dropped), an int (a code
    // point) or a str; a character the table lacks stays
    static InternalValue Translate(View self, const CallParams& params, RenderContext& context)
    {
        CheckArgs(params, "translate", 1, 1);
        const auto& table = params.posParams[0];
        Str result;
        // Each piece is checked against the sequence cap before it is appended, so a large
        // replacement never builds an oversized result first
        auto append = [&result](View piece) {
            CheckSequenceSize(static_cast<uint64_t>(result.size()) + piece.size(), "a translated string");
            result.append(piece);
        };
        // A str table is split once: indexing it per character would rescan it each time
        if (IsStringValue(table))
        {
            const auto tableStr = StrArg(self, table, "translate");
            const auto tableChars = SplitCodePoints(View(tableStr));
            ForEachCodePoint(self, [&append, &tableChars](View ch) {
                CountWork();
                const auto cp = CodePointValue(ch);
                append(cp < tableChars.size() ? tableChars[cp] : ch);
            });
            return Result(std::move(result));
        }
        ForEachCodePoint(self, [&result, &append, &table, &self, &context](View ch) {
            CountWork();
            const auto mapped = TranslateLookup(table, CodePointValue(ch), context);
            if (!mapped)
            {
                append(ch);
            }
            else if (IsStringValue(*mapped))
            {
                append(StrArg(self, *mapped, "translate"));
            }
            else if (mapped->Kind() == ValueKind::Int || mapped->Kind() == ValueKind::Bool || mapped->Kind() == ValueKind::BigInt)
            {
                const auto* value = GetIf<int64_t>(&*mapped);
                const auto cp = value ? *value : (mapped->Kind() == ValueKind::Bool ? int64_t{ *GetIf<bool>(&*mapped) } : -1);
                if (cp < 0 || cp > 0x10FFFF)
                {
                    Raise("character mapping must be in range(0x110000)"s);
                }
                CheckSequenceSize(static_cast<uint64_t>(result.size()) + EncodedUnits<CharT>(static_cast<uint32_t>(cp)), "a translated string");
                AppendCodePoint(result, static_cast<uint32_t>(cp));
            }
            else if (!mapped->IsNone())
            {
                Raise("character mapping must return integer, None or str"s);
            }
        });
        return Result(std::move(result));
    }

    // The one code point of a str key of maketrans's dict, or of a character of its arguments
    static uint32_t SingleCodePoint(View str) { return CodePointValue(str); }

    static Str MaketransStr(View self, const CallParams& params, size_t idx)
    {
        const auto& val = params.posParams[idx];
        auto str = GetAsSameString(self, val);
        if (!str || !IsStringValue(val))
        {
            Raise(fmt::format("maketrans() argument {} must be str, not {}", idx + 1, TypeName(val)));
        }
        return std::move(*str);
    }

    // Python's str.maketrans: a dict of code points to what translate puts in their place, from
    // one dict (its str keys of one character become code points) or from two strings of the
    // same length and a third whose characters are dropped
    static InternalValue Maketrans(View self, const CallParams& params, RenderContext&)
    {
        CheckArgs(params, "maketrans", 1, 3);
        TemplateDict result;
        const auto& first = params.posParams[0];
        if (params.posParams.size() == 1)
        {
            const auto map = AsMap(first);
            if (!map || first.Kind() != ValueKind::Map || map->GetAttrPolicy() == MapAttrPolicy::KeysOnly)
            {
                Raise("if you give only one argument to maketrans it must be a dict"s);
            }
            for (auto& entry : map->GetEntries())
            {
                if (IsStringValue(entry.key))
                {
                    const auto key = StrArg(self, entry.key, "maketrans");
                    if (CodePointCount(View(key)) != 1)
                    {
                        Raise("string keys in translate table must be of length 1"s);
                    }
                    result.Set(InternalValue(static_cast<int64_t>(SingleCodePoint(key))), std::move(entry.value));
                }
                else if (const auto kind = entry.key.Kind(); kind == ValueKind::Int || kind == ValueKind::Bool || kind == ValueKind::BigInt)
                {
                    result.Set(entry.key, std::move(entry.value));
                }
                else
                {
                    Raise("keys in translate table must be strings or integers"s);
                }
            }
            return CreateMapAdapter(std::move(result));
        }
        if (!IsStringValue(first))
        {
            Raise("first maketrans argument must be a string if there is a second argument"s);
        }
        const auto from = MaketransStr(self, params, 0);
        const auto to = MaketransStr(self, params, 1);
        const auto fromChars = SplitCodePoints(View(from));
        const auto toChars = SplitCodePoints(View(to));
        if (fromChars.size() != toChars.size())
        {
            Raise("the first two maketrans arguments must have equal length"s);
        }
        for (size_t n = 0; n < fromChars.size(); ++n)
        {
            result.Set(InternalValue(static_cast<int64_t>(SingleCodePoint(fromChars[n]))), InternalValue(static_cast<int64_t>(SingleCodePoint(toChars[n]))));
        }
        if (params.posParams.size() == 3)
        {
            const auto dropped = MaketransStr(self, params, 2);
            ForEachCodePoint(View(dropped), [&result](View ch) { result.Set(InternalValue(static_cast<int64_t>(SingleCodePoint(ch))), InternalValue(NoneValue())); });
        }
        return CreateMapAdapter(std::move(result));
    }

    static Str ToStr(const InternalValue& val, bool asRepr)
    {
        Str result;
        visitors::RenderValue(val, result, asRepr);
        return result;
    }

    static Str Ascii(const std::string& str) { return Str(str.begin(), str.end()); }
    // The same for a string the caller gives up: a narrow one moves rather than being copied
    static Str Ascii(std::string&& str)
    {
        if constexpr (std::is_same_v<CharT, char>)
        {
            return std::move(str);
        }
        else
        {
            const std::string owned = std::move(str);
            return Str(owned.begin(), owned.end());
        }
    }

    // Python's ascii(): the repr with every non-ASCII character escaped as \\xhh, \\uhhhh or
    // \\Uhhhhhhhh
    static Str AsciiRepr(const InternalValue& val)
    {
        auto repr = ToStr(val, true);
        if (IsAscii(repr))
        {
            return repr;
        }
        Str result;
        for (auto ch : SplitCodePoints(View(repr)))
        {
            const auto cp = CodePointValue(ch);
            if (cp < 0x80)
            {
                CheckSequenceSize(static_cast<uint64_t>(result.size()) + ch.size(), "a string");
                result.append(ch.begin(), ch.end());
                continue;
            }
            std::string escaped;
            if (cp <= 0xFF)
            {
                escaped = fmt::format("\\x{:02x}", cp);
            }
            else if (cp <= 0xFFFF)
            {
                escaped = fmt::format("\\u{:04x}", cp);
            }
            else
            {
                escaped = fmt::format("\\U{:08x}", cp);
            }
            CheckSequenceSize(static_cast<uint64_t>(result.size()) + escaped.size(), "a string");
            result.append(escaped.begin(), escaped.end());
        }
        return result;
    }

    // A parsed spec in the subset of Python's format mini-language that templates use:
    // [[fill]align][sign][#][0][width][,|_][.precision][type]
    struct FormatSpec
    {
        Str fill = Str(1, static_cast<CharT>(' '));
        CharT align = 0;
        uint32_t sign = 0;
        bool alternate = false;
        int64_t width = 0;
        uint32_t grouping = 0;
        int64_t precision = -1;
        uint32_t type = 0;
        // The fill came with the align, which a '0' before the width keeps
        bool fillSet = false;
        // A '0' before the width without an align: a number pads after its sign ('='), anything else left aligns
        bool zeroPad = false;
    };

    static bool IsAlign(uint32_t cp) { return cp == '<' || cp == '>' || cp == '^' || cp == '='; }

    static FormatSpec ParseFormatSpec(View text)
    {
        FormatSpec spec;
        auto chars = SplitCodePoints(text);
        size_t pos = 0;
        if (chars.size() >= 2 && IsAlign(CodePointValue(chars[1])))
        {
            spec.fill = Str(chars[0].begin(), chars[0].end());
            spec.fillSet = true;
            spec.align = chars[1][0];
            pos = 2;
        }
        else if (!chars.empty() && IsAlign(CodePointValue(chars[0])))
        {
            spec.align = chars[0][0];
            pos = 1;
        }
        auto peek = [&]() -> uint32_t { return pos < chars.size() ? CodePointValue(chars[pos]) : 0; };
        if (peek() == '+' || peek() == '-' || peek() == ' ')
        {
            spec.sign = CodePointValue(chars[pos++]);
        }
        if (peek() == '#')
        {
            spec.alternate = true;
            ++pos;
        }
        // Python's '0' fills with zeros unless a fill was given, whatever the align
        if (peek() == '0')
        {
            if (!spec.fillSet)
            {
                spec.fill = Str(1, static_cast<CharT>('0'));
            }
            spec.zeroPad = spec.align == 0;
            ++pos;
        }
        auto readNumber = [&]() {
            int64_t value = 0;
            while (peek() >= '0' && peek() <= '9')
            {
                value = WidthArg((value * 10) + (CodePointValue(chars[pos++]) - '0'));
            }
            return value;
        };
        spec.width = readNumber();
        if (peek() == ',' || peek() == '_')
        {
            spec.grouping = CodePointValue(chars[pos++]);
        }
        if (peek() == '.')
        {
            ++pos;
            if (!(peek() >= '0' && peek() <= '9'))
            {
                Raise("Format specifier missing precision");
            }
            spec.precision = readNumber();
        }
        if (pos < chars.size())
        {
            spec.type = CodePointValue(chars[pos++]);
        }
        if (pos != chars.size())
        {
            Raise("Invalid format specifier");
        }
        return spec;
    }

    // A presentation type as Python's errors print it: 'x', or '\xe9' outside printable ASCII
    static std::string TypeChar(uint32_t type) { return type > 32 && type < 128 ? std::string(1, static_cast<char>(type)) : fmt::format("\\x{:x}", type); }

    // Python checks the separator against the type (`type`, the value's default for none) before anything else:
    // ',' goes with the decimal and float types, '_' also with b, o, x and X
    static void CheckGrouping(const FormatSpec& spec, uint32_t type)
    {
        if (spec.grouping == 0)
        {
            return;
        }
        switch (type)
        {
        case 0:
        case 'd':
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
        case '%':
            return;
        case 'b':
        case 'o':
        case 'x':
        case 'X':
            if (spec.grouping == '_')
            {
                return;
            }
            break;
        default:
            break;
        }
        Raise(fmt::format("Cannot specify '{}' with '{}'.", static_cast<char>(spec.grouping), TypeChar(type)));
    }

    static Str FormatAsString(const InternalValue& val, const FormatSpec& spec)
    {
        CheckGrouping(spec, spec.type == 0 ? 's' : spec.type);
        if (spec.type != 0 && spec.type != 's')
        {
            Raise(fmt::format("Unknown format code '{}' for object of type '{}'", TypeChar(spec.type), TypeName(val)));
        }
        if (spec.sign != 0)
        {
            Raise("Sign not allowed in string format specifier");
        }
        if (spec.alternate)
        {
            Raise("Alternate form (#) not allowed in string format specifier");
        }
        if (spec.align == '=')
        {
            Raise("'=' alignment not allowed in string format specifier");
        }
        Str body = ToStr(val, false);
        if (spec.precision >= 0)
        {
            auto bodyChars = SplitCodePoints(View(body));
            if (static_cast<size_t>(spec.precision) < bodyChars.size())
            {
                body = Join(bodyChars, 0, static_cast<size_t>(spec.precision));
            }
        }
        return body;
    }

    static bool IsIntegerType(uint32_t type)
    {
        return type == 0 || type == 'd' || type == 'b' || type == 'o' || type == 'x' || type == 'X' || type == 'n' || type == 'c';
    }

    static bool IsFloatType(uint32_t type)
    {
        return type == 0 || type == 'e' || type == 'E' || type == 'f' || type == 'F' || type == 'g' || type == 'G' || type == '%' || type == 'n';
    }

    static int IntegerBase(uint32_t type)
    {
        if (type == 'b')
        {
            return 2;
        }
        if (type == 'o')
        {
            return 8;
        }
        return type == 'x' || type == 'X' ? 16 : 10;
    }

    // Digits of magnitude in the base the type selects, grouped; the 0b/0o/0x prefix goes with the sign.
    // minWidth: the width grouped zero padding fills (GroupedZeroWidth)
    static std::string IntegerDigits(uint64_t magnitude, const FormatSpec& spec, int64_t minWidth)
    {
        const auto type = spec.type;
        const int base = IntegerBase(type);
        std::string digits;
        do
        {
            auto d = static_cast<int>(magnitude % static_cast<uint64_t>(base));
            digits.push_back(static_cast<char>(d < 10 ? '0' + d : (type == 'X' ? 'A' : 'a') + d - 10));
            magnitude /= static_cast<uint64_t>(base);
        } while (magnitude != 0);
        std::reverse(digits.begin(), digits.end());
        return DecorateDigits(std::move(digits), base, spec, minWidth);
    }

    // The same for an integer outside int64 (docs/tasks/0270): decimal digits are subject to
    // CPython's digit limit, the power-of-two bases are not
    static std::string IntegerDigits(const BigIntView& val, const FormatSpec& spec, int64_t minWidth)
    {
        const int base = IntegerBase(spec.type);
        std::string digits;
        if (base == 10)
        {
            digits = std::string(CheckedMagnitude(val));
        }
        else
        {
            digits = MagnitudeInBase(val, base);
            if (spec.type == 'X')
            {
                std::transform(digits.begin(), digits.end(), digits.begin(), [](char ch) { return ch >= 'a' && ch <= 'f' ? static_cast<char>(ch - 'a' + 'A') : ch; });
            }
        }
        return DecorateDigits(std::move(digits), base, spec, minWidth);
    }

    // Groups `digits`, most significant first, every `groupSize` from the least significant one, with leading zeros
    // grouped as well up to `minWidth` characters, as CPython's _PyUnicode_InsertThousandsGrouping does: the result
    // never starts with a separator, so that it can come out one character longer ('{:08,}' of 1234 is 0,001,234)
    static std::string GroupDigits(std::string_view digits, size_t groupSize, char separator, int64_t minWidth)
    {
        std::string result;
        const auto zeros = minWidth > static_cast<int64_t>(digits.size()) ? static_cast<size_t>(minWidth) - digits.size() : 0;
        result.reserve(digits.size() + zeros + ((digits.size() + zeros) / groupSize) + 1);
        size_t remaining = digits.size();
        for (bool first = true;; first = false)
        {
            if (!first)
            {
                result.push_back(separator);
                --minWidth;
            }
            const auto wanted = std::max<int64_t>({ static_cast<int64_t>(remaining), minWidth, 1 });
            const auto length = std::min(static_cast<size_t>(wanted), groupSize);
            const auto taken = std::min(remaining, length);
            for (size_t n = 0; n != taken; ++n)
            {
                result.push_back(digits[remaining - 1 - n]);
            }
            result.append(length - taken, '0');
            remaining -= taken;
            minWidth -= static_cast<int64_t>(length);
            if (remaining == 0 && minWidth <= 0)
            {
                break;
            }
        }
        std::reverse(result.begin(), result.end());
        return result;
    }

    // Groups digits, given most significant first and never empty; digits with nothing to add come back as they
    // are, uncopied (docs/tasks/0577)
    static std::string DecorateDigits(std::string digits, int base, const FormatSpec& spec, int64_t minWidth)
    {
        if (spec.grouping == 0)
        {
            return digits;
        }
        return GroupDigits(digits, base == 10 ? 3 : 4, static_cast<char>(spec.grouping), minWidth);
    }

    // {:.<precision><type>}, or with '#' the alternate form, which keeps the decimal point and the trailing zeros
    static std::string FixedPrecision(double magnitude, char type, int precision, bool alternate)
    {
        // '%' multiplies by 100, which may give inf
        if (precision > MaxFmtPrecision && std::isfinite(magnitude))
        {
            return FormatLongPrecision(magnitude, type, precision, alternate);
        }
        switch (type)
        {
        case 'f':
            return alternate ? fmt::format("{:#.{}f}", magnitude, precision) : fmt::format("{:.{}f}", magnitude, precision);
        case 'e':
            return alternate ? fmt::format("{:#.{}e}", magnitude, precision) : fmt::format("{:.{}e}", magnitude, precision);
        default:
            return alternate ? fmt::format("{:#.{}g}", magnitude, precision) : fmt::format("{:.{}g}", magnitude, precision);
        }
    }

    // A precision without a type: 'g', except that a digit follows the decimal point, so the exponent form
    // starts one power of ten earlier (CPython's Py_DTSF_ADD_DOT_0)
    static std::string UntypedDigits(double magnitude, int precision, bool alternate)
    {
        auto exponentForm = FixedPrecision(magnitude, 'e', precision - 1, alternate);
        const auto mantissaEnd = exponentForm.find('e');
        const auto exponent = std::string_view(exponentForm).substr(mantissaEnd + 1);
        // The exponent has a sign and at least two digits
        if (exponent == fmt::format("{:+03}", precision - 1))
        {
            if (!alternate && exponentForm.find('.') != std::string::npos)
            {
                auto kept = exponentForm.find_last_not_of('0', mantissaEnd - 1);
                if (exponentForm[kept] != '.')
                {
                    ++kept;
                }
                exponentForm.erase(kept, mantissaEnd - kept);
            }
            return exponentForm;
        }
        auto digits = FixedPrecision(magnitude, 'g', precision, alternate);
        if (digits.find_first_of(".e") == std::string::npos)
        {
            digits += ".0";
        }
        return digits;
    }

    // Digits of a non-negative double for the float presentation types
    static std::string FloatDigits(double magnitude, const FormatSpec& spec)
    {
        const auto type = spec.type;
        const int prec = spec.precision < 0 ? 6 : static_cast<int>(spec.precision);
        if (std::isinf(magnitude) || std::isnan(magnitude))
        {
            return std::string(std::isnan(magnitude) ? "nan" : "inf") + (type == '%' ? "%" : "");
        }
        if (type == 'f' || type == 'F')
        {
            return FixedPrecision(magnitude, 'f', prec, spec.alternate);
        }
        if (type == '%')
        {
            return FixedPrecision(magnitude * 100, 'f', prec, spec.alternate) + "%";
        }
        if (type == 'e' || type == 'E')
        {
            return FixedPrecision(magnitude, 'e', prec, spec.alternate);
        }
        if (type == 0 && spec.precision < 0)
        {
            auto digits = visitors::FormatPythonFloat(magnitude);
            if (const auto mantissaEnd = digits.find('e'); spec.alternate && mantissaEnd != std::string::npos && digits.find('.') == std::string::npos)
            {
                digits.insert(mantissaEnd, 1, '.');
            }
            return digits;
        }
        if (type == 0)
        {
            return UntypedDigits(magnitude, std::max(prec, 1), spec.alternate);
        }
        // 'g' and 'n': significant digits, trailing zeros dropped
        return FixedPrecision(magnitude, 'g', std::max(prec, 1), spec.alternate);
    }

    // Inserts the separator every three digits of the integer part; zero padding fills what the sign (signWidth)
    // and the rest leave of the width with grouped zeros. nan and inf have no integer part and pad as they are
    static std::string GroupIntegerPart(const std::string& digits, const FormatSpec& spec, int64_t signWidth)
    {
        auto intEnd = digits.find_first_not_of("0123456789");
        if (intEnd == std::string::npos)
        {
            intEnd = digits.size();
        }
        if (intEnd == 0)
        {
            return digits;
        }
        const auto minWidth = GroupedZeroWidth(spec, signWidth + static_cast<int64_t>(digits.size() - intEnd));
        return GroupDigits(std::string_view(digits).substr(0, intEnd), 3, static_cast<char>(spec.grouping), minWidth) + digits.substr(intEnd);
    }

    static std::string FormatFloat(double magnitude, const FormatSpec& spec, int64_t signWidth)
    {
        auto digits = FloatDigits(magnitude, spec);
        if (spec.type == 'E' || spec.type == 'F' || spec.type == 'G')
        {
            std::transform(digits.begin(), digits.end(), digits.begin(), [](char ch) { return static_cast<char>(std::toupper(static_cast<unsigned char>(ch))); });
        }
        if (spec.grouping != 0)
        {
            digits = GroupIntegerPart(digits, spec, signWidth);
        }
        return digits;
    }

    static CharT EffectiveAlign(const FormatSpec& spec, bool numeric)
    {
        if (spec.align != 0)
        {
            return spec.align;
        }
        if (!numeric)
        {
            return '<';
        }
        return spec.zeroPad ? '=' : '>';
    }

    // The characters of a number's sign: '-', or '+' and ' ' when the spec asks
    static int64_t SignWidth(bool negative, const FormatSpec& spec) { return negative || spec.sign == '+' || spec.sign == ' ' ? 1 : 0; }

    // The width grouped digits fill with grouped zeros, given the width of what goes beside them (sign, prefix,
    // fraction): only zeros padding after the sign group, as CPython's calc_number_widths has it; 0 for no padding
    static int64_t GroupedZeroWidth(const FormatSpec& spec, int64_t besideWidth)
    {
        if (spec.grouping == 0 || spec.width <= 0 || spec.fill.size() != 1 || spec.fill[0] != '0' || EffectiveAlign(spec, true) != '=')
        {
            return 0;
        }
        return spec.width - besideWidth;
    }

    // Pads sign and body to the spec's width; '=' puts the padding between them
    static Str PadFormatted(const FormatSpec& spec, const Str& signStr, Str body, bool numeric)
    {
        // No width: the body moves out with its sign, rather than being counted and copied
        auto len = spec.width <= 0 ? 0 : static_cast<int64_t>(CodePointCount(View(signStr)) + CodePointCount(View(body)));
        if (spec.width <= len)
        {
            body.insert(0, signStr);
            return body;
        }
        auto pad = spec.width - len;
        const CharT align = EffectiveAlign(spec, numeric);
        auto makePad = [&spec](int64_t n) {
            Str result;
            for (int64_t i = 0; i < n; ++i)
            {
                result += spec.fill;
            }
            return result;
        };
        switch (align)
        {
        case '<':
            return signStr + body + makePad(pad);
        case '^':
            return makePad(pad / 2) + signStr + body + makePad(pad - (pad / 2));
        case '=':
            return signStr + makePad(pad) + body;
        default:
            return makePad(pad) + signStr + body;
        }
    }

    // A formatted value before padding: the sign is added by PadFormatted
    struct Formatted
    {
        Str body;
        bool numeric = false;
        bool negative = false;
        // The presentation type of a 0b/0o/0x prefix, which goes with the sign, before '=' padding
        uint32_t prefix = 0;
    };

    // The presentation type of an integer's 0b/0o/0x prefix ('#'), or 0
    static uint32_t PrefixOf(const FormatSpec& spec) { return spec.alternate && IntegerBase(spec.type) != 10 ? spec.type : 0; }

    // The width grouped zero padding fills beside an integer's sign and prefix
    static int64_t IntegerZeroWidth(const Formatted& result, const FormatSpec& spec)
    {
        return GroupedZeroWidth(spec, SignWidth(result.negative, spec) + (result.prefix != 0 ? 2 : 0));
    }

    static Formatted FormatInteger(int64_t value, const FormatSpec& spec)
    {
        if (spec.precision >= 0)
        {
            Raise("Precision not allowed in integer format specifier");
        }
        Formatted result;
        // A character aligns as a number does: right, and after the sign it has none of with '0' padding
        result.numeric = true;
        if (spec.type == 'c')
        {
            if (spec.sign != 0)
            {
                Raise("Sign not allowed with integer format specifier 'c'");
            }
            if (spec.alternate)
            {
                Raise("Alternate form (#) not allowed with integer format specifier 'c'");
            }
            if (value < 0 || value > 0x10FFFF)
            {
                throw IntegerOutOfRangeError("%c arg not in range(0x110000)");
            }
            AppendCodePoint(result.body, static_cast<uint32_t>(value));
            return result;
        }
        result.negative = value < 0;
        result.prefix = PrefixOf(spec);
        uint64_t magnitude = result.negative ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
        result.body = Ascii(IntegerDigits(magnitude, spec, IntegerZeroWidth(result, spec)));
        return result;
    }

    static Formatted FormatBigInteger(const BigIntView& value, const FormatSpec& spec)
    {
        if (spec.precision >= 0)
        {
            Raise("Precision not allowed in integer format specifier");
        }
        if (spec.type == 'c')
        {
            throw IntegerOutOfRangeError("Python int too large to convert to C long");
        }
        Formatted result;
        result.numeric = true;
        result.negative = value.Sign() < 0;
        result.prefix = PrefixOf(spec);
        result.body = Ascii(IntegerDigits(value, spec, IntegerZeroWidth(result, spec)));
        return result;
    }

    static Formatted FormatReal(const InternalValue& val, double value, const FormatSpec& spec)
    {
        if (!IsFloatType(spec.type))
        {
            Raise(fmt::format("Unknown format code '{}' for object of type '{}'", TypeChar(spec.type), TypeName(val)));
        }
        Formatted result;
        result.numeric = true;
        result.negative = std::signbit(value) && !std::isnan(value);
        result.body = Ascii(FormatFloat(std::fabs(value), spec, SignWidth(result.negative, spec)));
        return result;
    }

    // format(value, spec), see FormatSpec for the supported spec
    static Str FormatValue(const InternalValue& val, View specText)
    {
        if (specText.empty())
        {
            return ToStr(val, false);
        }
        auto spec = ParseFormatSpec(specText);
        const auto type = spec.type;

        const auto* intVal = GetIf<int64_t>(&val);
        const auto* boolVal = GetIf<bool>(&val);
        const auto* dblVal = GetIf<double>(&val);
        const auto bigVal = AsBigInt(val);
        int64_t intValue = 0;
        if (intVal)
        {
            intValue = *intVal;
        }
        else if (boolVal)
        {
            intValue = *boolVal ? 1 : 0;
        }
        // A bool formats as its int under any spec but the empty one (Python's int.__format__)
        const bool isInt = intVal != nullptr || bigVal.has_value() || boolVal != nullptr;
        Formatted out;
        if (IsStringValue(val))
        {
            out.body = FormatAsString(val, spec);
        }
        else if (isInt && IsIntegerType(type))
        {
            CheckGrouping(spec, type);
            out = bigVal ? FormatBigInteger(*bigVal, spec) : FormatInteger(intValue, spec);
        }
        else if (isInt || dblVal)
        {
            CheckGrouping(spec, type);
            auto real = static_cast<double>(intValue);
            if (dblVal)
            {
                real = *dblVal;
            }
            else if (bigVal)
            {
                real = BigIntToDouble(*bigVal);
            }
            out = FormatReal(val, real, spec);
        }
        else
        {
            Raise("unsupported format string passed to " + TypeName(val) + ".__format__");
        }

        Str signStr;
        if (out.negative)
        {
            signStr = Ascii("-");
        }
        else if (out.numeric && (spec.sign == '+' || spec.sign == ' '))
        {
            signStr = Str(1, static_cast<CharT>(spec.sign));
        }
        if (out.prefix != 0)
        {
            signStr.push_back(static_cast<CharT>('0'));
            signStr.push_back(static_cast<CharT>(out.prefix));
        }
        return PadFormatted(spec, signStr, std::move(out.body), out.numeric);
    }

    static std::string Narrow(View str) { return ConvertString<std::string>(str); }

    static bool IsDigits(View str)
    {
        return !str.empty() && std::all_of(str.begin(), str.end(), [](CharT c) { return c >= '0' && c <= '9'; });
    }

    // A field's index or key of digits: Python's limit is its Py_ssize_t
    static std::int64_t ParseFieldNumber(View digits)
    {
        const auto narrow = Narrow(digits);
        std::int64_t result = 0;
        const auto parsed = std::from_chars(narrow.data(), narrow.data() + narrow.size(), result);
        if (parsed.ec != std::errc())
        {
            Raise("Too many decimal digits in format string");
        }
        return result;
    }

    // Python forbids mixing {} with {0} in one format string. mapping: format_map's argument,
    // the only source of named fields, which leaves no positional ones
    struct FieldNumbering
    {
        size_t autoIdx = 0;
        bool usedAuto = false;
        bool usedManual = false;
        const InternalValue* mapping = nullptr;
    };

    // The argument a field's first name refers to: a position ({} or {0}) or a keyword, or for
    // format_map the mapping's item (CPython's get_field_object)
    static InternalValue LookupArg(View first, const CallParams& params, FieldNumbering& numbering, RenderContext& context)
    {
        if (!first.empty() && !IsDigits(first))
        {
            if (numbering.mapping)
            {
                return FormatItem(*numbering.mapping, InternalValue(Narrow(first)), context);
            }
            auto p = params.kwParams.find(Narrow(first));
            if (p == params.kwParams.end())
            {
                Raise("'" + Narrow(first) + "'");
            }
            return p->second;
        }
        size_t idx = 0;
        if (first.empty())
        {
            if (numbering.usedManual)
            {
                Raise("cannot switch from manual field specification to automatic field numbering");
            }
            numbering.usedAuto = true;
            idx = numbering.autoIdx++;
        }
        else
        {
            if (numbering.usedAuto)
            {
                Raise("cannot switch from automatic field numbering to manual field specification");
            }
            numbering.usedManual = true;
            idx = static_cast<size_t>(ParseFieldNumber(first));
        }
        if (numbering.mapping)
        {
            Raise("Format string contains positional fields");
        }
        if (idx >= params.posParams.size())
        {
            Raise(fmt::format("Replacement index {} out of range for positional args tuple", idx));
        }
        return params.posParams[idx];
    }

    // Python's getattr, as a field's .attr part looks it up: the methods of a value and the
    // attributes of an object, but not the items of a dict (the attr filter's rule)
    static InternalValue FormatAttr(const InternalValue& value, const std::string& attr, RenderContext& context)
    {
        if (value.IsUndefined())
        {
            // __class__ is an attribute the undefined object has, whatever its policy (docs/tasks/0490)
            if (auto cls = ClassAttribute(value, attr, &context))
            {
                return std::move(*cls);
            }
            CheckUndefinedUse(value, UndefinedUse::Attribute);
            return value;
        }
        std::optional<InternalValue> result;
        auto map = AsMap(value);
        const bool isObject = map && (map->HasAttributes() || map->GetObjectClass() != nullptr);
        // A named tuple (groupby's groups) has its fields as attributes
        const auto list = AsList(value);
        const auto* fields = list ? list->GetFieldNames() : nullptr;
        const bool isField = fields != nullptr && std::find(fields->begin(), fields->end(), attr) != fields->end();
        if (const auto* host = GetHostObject(value))
        {
            result = host->GetAttr(attr);
        }
        else if (auto replacement = SandboxedNativeAttribute(&context, value, attr))
        {
            // The sandbox's formatter reads a field's attribute as the sandbox lets the template read it: a refused
            // one is its undefined value, which formats as one (SandboxedFormatter.get_field)
            return std::move(*replacement);
        }
        else if (const auto* method = FindMethod(value, attr); method && (!isObject || map->GetAttrPolicy() == MapAttrPolicy::MethodsFirst || !map->HasValue(attr)))
        {
            result = MakeBoundMethod(value, *method);
        }
        else if (auto attrValue = GetNumberDataAttr(value, attr, nullptr)) // the policy was asked above
        {
            result = std::move(attrValue);
        }
        else if (auto cls = ClassAttribute(value, attr, nullptr))
        {
            result = std::move(cls);
        }
        else if (isObject || isField || value.Kind() == ValueKind::Callable)
        {
            // The fields of a reflected object, of namespace(), loop or a named tuple, the
            // attributes of a macro
            result = Subscript(value, attr, &context);
        }
        // An attribute that holds an undefined value is there and formats as one
        const bool present = isField || (isObject && map->HasValue(attr));
        if (!result || (result->IsUndefined() && !present))
        {
            Raise("'" + TypeName(value) + "' object has no attribute '" + attr + "'");
        }
        return std::move(*result);
    }

    // Whether the key or index is in a map or list, so that an item that holds an undefined
    // value is told from a missing one
    static bool HasItem(const InternalValue& value, const InternalValue& key)
    {
        if (auto map = AsMap(value))
        {
            return IsStringValue(key) && map->HasValue(AsString(key));
        }
        const auto list = AsList(value);
        const auto* idx = GetIf<int64_t>(&key);
        const auto size = list ? list->GetSize() : std::nullopt;
        if (!idx || !size)
        {
            return false;
        }
        const auto count = static_cast<int64_t>(*size);
        return *idx >= -count && *idx < count;
    }

    // The class whose __getitem__ raises: a named tuple (groupby's groups) is a tuple, a Markup a string
    static std::string SequenceName(const InternalValue& value)
    {
        if (IsStringValue(value))
        {
            return "string";
        }
        const auto list = AsList(value);
        return list && list->GetFieldNames() ? "tuple" : TypeName(value);
    }

    // A str key of a str, list, tuple or range: Python's TypeError
    static void ThrowIfSequence(const InternalValue& value)
    {
        if (IsStringValue(value))
        {
            Raise("string indices must be integers, not 'str'");
        }
        const auto list = AsList(value);
        if ((list && list->GetIteratorKind() == IteratorKind::None) || value.Kind() == ValueKind::KeyValuePair)
        {
            Raise(SequenceName(value) + " indices must be integers or slices, not str");
        }
    }

    // Python's obj[key], as a field's [key] part looks it up: __getitem__ only, so an object
    // such as namespace() or loop is not subscriptable and a missing key fails
    static InternalValue FormatItem(const InternalValue& value, const InternalValue& key, RenderContext& context)
    {
        if (value.IsUndefined())
        {
            CheckUndefinedUse(value, UndefinedUse::Attribute);
            return value;
        }
        std::optional<InternalValue> result;
        auto map = AsMap(value);
        if (const auto* host = GetHostObject(value))
        {
            result = host->GetItem(key);
        }
        // Python's str.format reads obj[key], which a number has not; only the sandbox's formatter goes through
        // getitem, which falls back to the number's data attributes (GetItem)
        else if (const auto kind = value.Kind(); kind == ValueKind::Callable || (map && map->GetAttrPolicy() == MapAttrPolicy::KeysOnly)
                                                 || (!context.GetSandboxPolicy() && (kind == ValueKind::Int || kind == ValueKind::BigInt || kind == ValueKind::Double || kind == ValueKind::Bool)))
        {
            Raise("'" + TypeName(value) + "' object is not subscriptable");
        }
        // A dict's items only: GetItem would fall back to its methods ('{0[items]}' is a KeyError)
        else if (map && value.Kind() == ValueKind::Map)
        {
            result = map->FindItem(key);
        }
        else
        {
            // A sequence takes an index only: GetItem would fall back to its attributes ('{0[start]}' of a range, a
            // named tuple's field), which only the sandbox's formatter reaches through getitem (docs/tasks/0475)
            const bool plainFormatter = IsStringValue(key) && context.GetSandboxPolicy() == nullptr;
            if (plainFormatter)
            {
                ThrowIfSequence(value);
            }
            // Nor is __class__ an item of anything that has items ('{0[__class__]}' of None fails)
            result = plainFormatter && AsString(key) == "__class__" ? Subscript(value, key, &context) : GetItem(value, key, &context);
        }
        if (!result || (result->IsUndefined() && !HasItem(value, key)))
        {
            if (map)
            {
                ThrowKeyError(key);
            }
            if (value.Kind() == ValueKind::List || value.Kind() == ValueKind::String)
            {
                Raise(SequenceName(value) + " index out of range");
            }
            Raise("'" + TypeName(value) + "' object is not subscriptable");
        }
        return std::move(*result);
    }

    // Applies the .attr and [key] parts that follow a field's first name
    static InternalValue ApplyAccessors(InternalValue value, View rest, RenderContext& context)
    {
        while (!rest.empty())
        {
            if (rest[0] == '.')
            {
                auto end = rest.find_first_of(Ascii(".["), 1);
                auto attr = Narrow(rest.substr(1, end == View::npos ? View::npos : end - 1));
                if (attr.empty())
                {
                    Raise("Empty attribute in format string");
                }
                value = FormatAttr(value, attr, context);
                rest = end == View::npos ? View() : rest.substr(end);
                continue;
            }
            auto end = rest.find(']');
            if (end == View::npos)
            {
                Raise("Missing ']' in format string");
            }
            auto key = rest.substr(1, end - 1);
            InternalValue keyVal = IsDigits(key) ? InternalValue(ParseFieldNumber(key)) : InternalValue(Narrow(key));
            value = FormatItem(value, keyVal, context);
            rest = rest.substr(end + 1);
            if (!rest.empty() && rest[0] != '.' && rest[0] != '[')
            {
                Raise("Only '.' or '[' may follow ']' in format field specifier");
            }
        }
        return value;
    }

    // A replacement field, parsed: name[!conversion][:spec]
    struct Field
    {
        View name;
        CharT conversion = 0;
        View spec;
        // The spec holds fields of its own ('{:{}}')
        bool nestedSpec = false;
    };

    // CPython's parse_field on the text after a field's '{'; pos ends after its '}'. A '}' or
    // ':' inside [key] belongs to the key.
    static Field ParseField(View str, size_t& pos)
    {
        Field field;
        const auto nameStart = pos;
        CharT stop = 0;
        while (pos < str.size())
        {
            auto ch = str[pos++];
            if (ch == '{')
            {
                Raise("unexpected '{' in field name");
            }
            if (ch == '[')
            {
                while (pos < str.size() && str[pos] != ']')
                {
                    ++pos;
                }
            }
            else if (ch == '}' || ch == ':' || ch == '!')
            {
                stop = ch;
                break;
            }
        }
        if (stop == 0)
        {
            Raise("expected '}' before end of string");
        }
        field.name = str.substr(nameStart, pos - 1 - nameStart);
        if (stop == '!' && !ParseConversion(str, pos, field))
        {
            return field;
        }
        if (stop == '!' || stop == ':')
        {
            ParseSpec(str, pos, field);
        }
        return field;
    }

    // The conversion after '!'; false when the field ends right after it ('{!r}')
    static bool ParseConversion(View str, size_t& pos, Field& field)
    {
        if (pos >= str.size())
        {
            Raise("end of string while looking for conversion specifier");
        }
        field.conversion = str[pos++];
        if (pos < str.size())
        {
            auto ch = str[pos++];
            if (ch == '}')
            {
                return false;
            }
            if (ch != ':')
            {
                Raise("expected ':' after conversion specifier");
            }
        }
        return true;
    }

    // The spec after ':', which ends at the '}' that balances the field's '{'
    static void ParseSpec(View str, size_t& pos, Field& field)
    {
        const auto specStart = pos;
        size_t depth = 1;
        while (pos < str.size())
        {
            auto ch = str[pos++];
            if (ch == '{')
            {
                field.nestedSpec = true;
                ++depth;
            }
            else if (ch == '}' && --depth == 0)
            {
                field.spec = str.substr(specStart, pos - 1 - specStart);
                return;
            }
        }
        Raise("unmatched '{' in format spec");
    }

    struct FormatStop final : std::exception
        , StopIteration
    {
    };

    // format(value, spec) of a host object that has a __format__ (Python's objects always do): its result, and
    // whether that is a Markup, which Markup.format takes as it is. The sandbox's formatter has run before
    // (ISandboxPolicy::Format) and reads attributes through its own checkpoint, so it does not come here
    static std::optional<std::pair<Str, bool>> HostFormat(const InternalValue& value, View spec, RenderContext& context)
    {
        const auto* host = GetHostObject(value);
        if (!host || context.GetSandboxPolicy())
        {
            return std::nullopt;
        }
        // Python looks a special method up on the type, past the instance's own attributes: type(x).__format__(x, spec)
        const auto cls = host->GetAttr("__class__");
        const auto* clsHost = cls ? GetHostObject(*cls) : nullptr;
        auto method = clsHost ? clsHost->GetAttr("__format__") : std::nullopt;
        if (!method || method->IsUndefined())
        {
            return std::nullopt;
        }
        CallParams callParams;
        callParams.posParams.push_back(value);
        callParams.posParams.push_back(InternalValue(TargetString(Str(spec))));
        const auto result = CallExpression::CallValue(context, std::move(*method), callParams);
        if (result.IsUndefined())
        {
            // The host's call turned a StopIteration into undefined (Context.call); in Python it leaves str.format,
            // which FormatGuardingStop turns into the format call's undefined (docs/tasks/0500)
            throw FormatStop();
        }
        if (!IsStringValue(result) && !result.IsMarkup())
        {
            Raise("__format__ must return a str, not " + TypeName(result));
        }
        return std::make_pair(ToStr(result, false), result.IsMarkup());
    }

    // One replacement field. Its value is looked up first, then the nested fields of its spec
    // are expanded, so '{:{}}' numbers the value 0 and the width 1.
    // escape: Markup's format() (markupsafe's EscapeFormatter), which escapes each field after
    // formatting it and takes Markup fields as they are; nested fields are escaped too
    static Str ReplaceField(const Field& field, const CallParams& params, FieldNumbering& numbering, RenderContext& context, bool escape, int depth)
    {
        // The first name, then .attr and [key] parts
        auto nameEnd = field.name.find_first_of(Ascii(".["));
        auto first = field.name.substr(0, nameEnd == View::npos ? field.name.size() : nameEnd);
        auto rest = nameEnd == View::npos ? View() : field.name.substr(nameEnd);
        auto value = ApplyAccessors(LookupArg(first, params, numbering, context), rest, context);
        if (field.conversion == 'a')
        {
            value = TargetString(AsciiRepr(value));
        }
        else if (field.conversion == 'r' || field.conversion == 's')
        {
            value = TargetString(ToStr(value, field.conversion == 'r'));
        }
        else if (field.conversion != 0)
        {
            Raise("Unknown conversion specifier");
        }
        Str expanded;
        View spec = field.spec;
        if (field.nestedSpec)
        {
            expanded = Build(field.spec, params, numbering, context, escape, depth - 1);
            spec = expanded;
        }
        if (escape && !context.GetSandboxPolicy())
        {
            // An object with __html_format__ or __html__ formats itself as markupsafe's EscapeFormatter has it
            if (const auto* host = GetHostObject(value))
            {
                if (auto html = host->HtmlFormat(ConvertString<std::string>(std::basic_string<CharT>(spec))))
                {
                    return ConvertString<Str>(*html);
                }
            }
        }
        if (auto hosted = HostFormat(value, spec, context))
        {
            return escape && !hosted->second ? EscapeText<CharT>(hosted->first, context.GetRendererCallback()) : hosted->first;
        }
        if (!escape)
        {
            return FormatValue(value, spec);
        }
        if (value.IsMarkup())
        {
            if (!spec.empty())
            {
                Raise("Unsupported format specification for Markup.");
            }
            return ToStr(value, false);
        }
        return EscapeText<CharT>(FormatValue(value, spec), context.GetRendererCallback());
    }

    // CPython's build_string: the literal text with {{ and }} unescaped and each replacement
    // field formatted; depth counts down to the nested fields of a spec, which may not nest
    // again (Max string recursion exceeded)
    static Str Build(View self, const CallParams& params, FieldNumbering& numbering, RenderContext& context, bool escape, int depth)
    {
        if (depth <= 0)
        {
            Raise("Max string recursion exceeded");
        }
        // A field is parsed, looked up and written
        constexpr std::uint64_t fieldWork = 16;
        Str result;
        WorkMeter meter;
        for (size_t pos = 0; pos < self.size();)
        {
            meter.Count();
            auto ch = self[pos++];
            if (ch != '{' && ch != '}')
            {
                result.push_back(ch);
                continue;
            }
            const bool doubled = pos < self.size() && self[pos] == ch;
            if (doubled)
            {
                result.push_back(ch);
                ++pos;
                continue;
            }
            if (ch == '}')
            {
                Raise("Single '}' encountered in format string");
            }
            if (pos == self.size())
            {
                Raise("Single '{' encountered in format string");
            }
            meter.Count(fieldWork);
            auto field = ParseField(self, pos);
            result += ReplaceField(field, params, numbering, context, escape, depth);
            CheckSequenceSize(result.size(), "a formatted string");
        }
        return result;
    }

    // str.format: {}, {0}, {name}, attribute and index lookups {0.x} {a[k]}, !r/!s/!a, a
    // format spec and fields nested in it ('{:{}.{}f}')
    static InternalValue Format(View self, const CallParams& params, RenderContext& context, bool escape = false)
    {
        FieldNumbering numbering;
        return Result(Build(self, params, numbering, context, escape, 2));
    }

    // str.format_map(mapping): str.format with the mapping's items as the named fields and no
    // positional ones (docs/tasks/0443)
    static InternalValue FormatMap(View self, const CallParams& params, RenderContext& context, bool escape = false)
    {
        CheckArgs(params, "format_map", 1, 1);
        FieldNumbering numbering;
        numbering.mapping = params.posParams.data();
        return Result(Build(self, params, numbering, context, escape, 2));
    }
};

#define JINJA2CPP_STR_METHOD(Fn) \
    InternalValue Str##Fn(const InternalValue& self, const CallParams& params, RenderContext& context) \
    { \
        return ApplyStringConverter(self, [&params, &context](auto sv) -> InternalValue { \
            using CharT = typename decltype(sv)::value_type; \
            return StrOps<CharT>::Fn(sv, params, context); \
        }); \
    }

JINJA2CPP_STR_METHOD(Upper)
JINJA2CPP_STR_METHOD(Lower)
JINJA2CPP_STR_METHOD(Casefold)
JINJA2CPP_STR_METHOD(Swapcase)
JINJA2CPP_STR_METHOD(Title)
JINJA2CPP_STR_METHOD(Capitalize)
JINJA2CPP_STR_METHOD(Strip)
JINJA2CPP_STR_METHOD(Lstrip)
JINJA2CPP_STR_METHOD(Rstrip)
JINJA2CPP_STR_METHOD(Split)
JINJA2CPP_STR_METHOD(Rsplit)
JINJA2CPP_STR_METHOD(Splitlines)
JINJA2CPP_STR_METHOD(JoinMethod)
JINJA2CPP_STR_METHOD(Replace)
JINJA2CPP_STR_METHOD(Startswith)
JINJA2CPP_STR_METHOD(Endswith)
JINJA2CPP_STR_METHOD(Find)
JINJA2CPP_STR_METHOD(Rfind)
JINJA2CPP_STR_METHOD(Index)
JINJA2CPP_STR_METHOD(Rindex)
JINJA2CPP_STR_METHOD(Count)
// Jinja2 calls str.format through Context.call, the sandbox's format_string too: a StopIteration out of a field's
// lookup or conversion (a host property, __format__) makes the call's value undefined (docs/tasks/0500)
template<typename Fn>
InternalValue FormatGuardingStop(RenderContext& context, Fn&& format)
{
    HomeCall::Snapshot snapshot(context);
    try
    {
        return std::forward<Fn>(format)();
    }
    catch (...)
    {
        detail::KeepFailure();
    }
    if (!detail::KeptIsStop())
    {
        detail::RethrowKept();
    }
    detail::DropKept();
    snapshot.Undo();
    return detail::MakeStopUndefined(context);
}

// str.format and, with formatMap, str.format_map; Markup's escape each field (escape). A sandbox
// policy may format the string itself (ISandboxPolicy::Format)
InternalValue FormatString(const InternalValue& self, const CallParams& params, RenderContext& context, bool formatMap, bool escape)
{
    return FormatGuardingStop(context, [&]() -> InternalValue {
        if (const auto* policy = context.GetSandboxPolicy())
        {
            if (auto formatted = policy->Format(self, formatMap, params, context))
            {
                return std::move(*formatted);
            }
        }
        return ApplyStringConverter(self, [&params, &context, formatMap, escape](auto sv) -> InternalValue {
            using CharT = typename decltype(sv)::value_type;
            return formatMap ? StrOps<CharT>::FormatMap(sv, params, context, escape) : StrOps<CharT>::Format(sv, params, context, escape);
        });
    });
}
InternalValue StrFormat(const InternalValue& self, const CallParams& params, RenderContext& context)
{
    return FormatString(self, params, context, false, false);
}
InternalValue StrFormatMap(const InternalValue& self, const CallParams& params, RenderContext& context)
{
    return FormatString(self, params, context, true, false);
}
JINJA2CPP_STR_METHOD(Isdigit)
JINJA2CPP_STR_METHOD(Isdecimal)
JINJA2CPP_STR_METHOD(Isnumeric)
JINJA2CPP_STR_METHOD(Isascii)
JINJA2CPP_STR_METHOD(Isidentifier)
JINJA2CPP_STR_METHOD(Isprintable)
JINJA2CPP_STR_METHOD(Isalpha)
JINJA2CPP_STR_METHOD(Isalnum)
JINJA2CPP_STR_METHOD(Isspace)
JINJA2CPP_STR_METHOD(Isupper)
JINJA2CPP_STR_METHOD(Islower)
JINJA2CPP_STR_METHOD(Istitle)
JINJA2CPP_STR_METHOD(Zfill)
JINJA2CPP_STR_METHOD(Center)
JINJA2CPP_STR_METHOD(Ljust)
JINJA2CPP_STR_METHOD(Rjust)
JINJA2CPP_STR_METHOD(Partition)
JINJA2CPP_STR_METHOD(Rpartition)
JINJA2CPP_STR_METHOD(Removeprefix)
JINJA2CPP_STR_METHOD(Removesuffix)
JINJA2CPP_STR_METHOD(Expandtabs)
JINJA2CPP_STR_METHOD(Translate)
JINJA2CPP_STR_METHOD(Maketrans)

#undef JINJA2CPP_STR_METHOD

const MethodInfo StrMethods[] = {
    { "upper", StrUpper, false },
    { "lower", StrLower, false },
    { "casefold", StrCasefold, false },
    { "swapcase", StrSwapcase, false },
    { "title", StrTitle, false },
    { "capitalize", StrCapitalize, false },
    { "strip", StrStrip, false },
    { "lstrip", StrLstrip, false },
    { "rstrip", StrRstrip, false },
    { "split", StrSplit, false },
    { "rsplit", StrRsplit, false },
    { "splitlines", StrSplitlines, false },
    { "join", StrJoinMethod, false },
    { "replace", StrReplace, false },
    { "startswith", StrStartswith, false },
    { "endswith", StrEndswith, false },
    { "find", StrFind, false },
    { "rfind", StrRfind, false },
    { "index", StrIndex, false },
    { "rindex", StrRindex, false },
    { "count", StrCount, false },
    { "format", StrFormat, false },
    { "isdigit", StrIsdigit, false },
    { "isdecimal", StrIsdecimal, false },
    { "isnumeric", StrIsnumeric, false },
    { "isascii", StrIsascii, false },
    { "isidentifier", StrIsidentifier, false },
    { "isprintable", StrIsprintable, false },
    { "isalpha", StrIsalpha, false },
    { "isalnum", StrIsalnum, false },
    { "isspace", StrIsspace, false },
    { "isupper", StrIsupper, false },
    { "islower", StrIslower, false },
    { "istitle", StrIstitle, false },
    { "zfill", StrZfill, false },
    { "center", StrCenter, false },
    { "ljust", StrLjust, false },
    { "rjust", StrRjust, false },
    { "partition", StrPartition, false },
    { "rpartition", StrRpartition, false },
    { "removeprefix", StrRemoveprefix, false },
    { "removesuffix", StrRemovesuffix, false },
    { "format_map", StrFormatMap, false },
    { "expandtabs", StrExpandtabs, false },
    { "translate", StrTranslate, false },
    { "maketrans", StrMaketrans, false },
};

// ---------------------------------------------------------------------------------------
// Markup (markupsafe.Markup): the str methods return Markup, a list or tuple of strings one of
// Markup, and the text a method inserts (replace's new, a fill character, join's items) is
// escaped first

// Marks the strings a str method returned as Markup
InternalValue MarkupResult(InternalValue result)
{
    if (IsStringValue(result))
    {
        result.SetMarkup();
        return result;
    }
    auto list = AsList(result);
    if (!list || result.Kind() != ValueKind::List)
    {
        return result;
    }
    InternalValueList items;
    items.reserve(list->GetSize().value_or(0));
    for (auto item : *list)
    {
        item.SetMarkup(IsStringValue(item));
        items.push_back(std::move(item));
    }
    return list->IsTuple() ? MakeTuple(std::move(items)) : InternalValue(ListAdapter::CreateAdapter(std::move(items)));
}

constexpr size_t NoEscapedArg = static_cast<size_t>(-1);

// What prompt mode repairs in the result of a str method on Markup (docs/tasks/0636)
enum class PromptRepair
{
    None,
    Part,   // a substring (strip, removeprefix): the separator back at each end it cut off
    Pieces, // a list of substrings (split, partition): each piece guarded at both ends
    Case,   // case mapped: neutralized again when more than ASCII case changed
};

// Prompt mode: the result of a str method on Markup that cut or recased its text, repaired so that it cannot
// complete a special the escaped text did not show (docs/tasks/0636)
InternalValue RepairPromptResult(const InternalValue& self, InternalValue result, PromptRepair repair, RenderContext& context)
{
    auto* callback = context.GetRendererCallback();
    const auto* prompt = callback->GetPromptEscaper();
    if (!prompt || repair == PromptRepair::None)
    {
        return result;
    }
    if (repair == PromptRepair::Case)
    {
        return detail::PromptRecheckCase(self, result, *prompt, callback);
    }
    if (repair == PromptRepair::Part)
    {
        return detail::PromptGuardPart(self, result, *prompt);
    }
    auto list = AsList(result);
    if (!list || result.Kind() != ValueKind::List)
    {
        return result;
    }
    InternalValueList items;
    items.reserve(list->GetSize().value_or(0));
    for (const auto& item : *list)
    {
        // A piece is cut at both ends unless it is the whole text; the empty pieces of partition stay empty
        items.push_back(detail::PromptGuardPart(self, item, *prompt));
    }
    return list->IsTuple() ? MakeTuple(std::move(items)) : InternalValue(ListAdapter::CreateAdapter(std::move(items)));
}

// The str method fn on Markup; the positional argument escapedArg, if given, is escaped first
template<MethodFn fn, size_t escapedArg = NoEscapedArg, PromptRepair repair = PromptRepair::None>
InternalValue MarkupMethod(const InternalValue& self, const CallParams& params, RenderContext& context)
{
    if constexpr (escapedArg != NoEscapedArg)
    {
        if (params.posParams.size() > escapedArg)
        {
            CallParams escaped = params;
            escaped.posParams[escapedArg] = MarkupEscape(params.posParams[escapedArg], context.GetRendererCallback());
            return RepairPromptResult(self, MarkupResult(fn(self, escaped, context)), repair, context);
        }
    }
    return RepairPromptResult(self, MarkupResult(fn(self, params, context)), repair, context);
}

// Markup.join escapes every item, so items of any type join
InternalValue MarkupJoin(const InternalValue& self, const CallParams& params, RenderContext& context)
{
    CheckArgs(params, "join", 1, 1);
    bool isConverted = false;
    auto list = ConvertToList(params.posParams[0], isConverted, false);
    if (!isConverted)
    {
        Raise("can only join an iterable");
    }
    InternalValueList items;
    for (const auto& item : list)
    {
        items.push_back(MarkupEscape(item, context.GetRendererCallback()));
    }
    CallParams escaped;
    escaped.posParams.emplace_back(ListAdapter::CreateAdapter(std::move(items)));
    return MarkupResult(StrJoinMethod(self, escaped, context));
}

// markupsafe's EscapeFormatter: a policy's result is taken as it is, the engine's is Markup
InternalValue MarkupFormatString(const InternalValue& self, const CallParams& params, RenderContext& context, bool formatMap)
{
    return FormatGuardingStop(context, [&]() -> InternalValue {
        if (const auto* policy = context.GetSandboxPolicy())
        {
            if (auto formatted = policy->Format(self, formatMap, params, context))
            {
                return std::move(*formatted);
            }
        }
        return MarkupResult(ApplyStringConverter(self, [&params, &context, formatMap](auto sv) -> InternalValue {
            using CharT = typename decltype(sv)::value_type;
            return formatMap ? StrOps<CharT>::FormatMap(sv, params, context, true) : StrOps<CharT>::Format(sv, params, context, true);
        }));
    });
}
InternalValue MarkupFormat(const InternalValue& self, const CallParams& params, RenderContext& context)
{
    return MarkupFormatString(self, params, context, false);
}
InternalValue MarkupFormatMap(const InternalValue& self, const CallParams& params, RenderContext& context)
{
    return MarkupFormatString(self, params, context, true);
}

const MethodInfo MarkupMethods[] = {
    { "upper", MarkupMethod<StrUpper, NoEscapedArg, PromptRepair::Case>, false },
    { "lower", MarkupMethod<StrLower, NoEscapedArg, PromptRepair::Case>, false },
    { "casefold", MarkupMethod<StrCasefold, NoEscapedArg, PromptRepair::Case>, false },
    { "swapcase", MarkupMethod<StrSwapcase, NoEscapedArg, PromptRepair::Case>, false },
    { "title", MarkupMethod<StrTitle, NoEscapedArg, PromptRepair::Case>, false },
    { "capitalize", MarkupMethod<StrCapitalize, NoEscapedArg, PromptRepair::Case>, false },
    { "strip", MarkupMethod<StrStrip, NoEscapedArg, PromptRepair::Part>, false },
    { "lstrip", MarkupMethod<StrLstrip, NoEscapedArg, PromptRepair::Part>, false },
    { "rstrip", MarkupMethod<StrRstrip, NoEscapedArg, PromptRepair::Part>, false },
    { "split", MarkupMethod<StrSplit, NoEscapedArg, PromptRepair::Pieces>, false },
    { "rsplit", MarkupMethod<StrRsplit, NoEscapedArg, PromptRepair::Pieces>, false },
    { "splitlines", MarkupMethod<StrSplitlines, NoEscapedArg, PromptRepair::Pieces>, false },
    { "join", MarkupJoin, false },
    { "replace", MarkupMethod<StrReplace, 1>, false },
    { "startswith", StrStartswith, false },
    { "endswith", StrEndswith, false },
    { "find", StrFind, false },
    { "rfind", StrRfind, false },
    { "index", StrIndex, false },
    { "rindex", StrRindex, false },
    { "count", StrCount, false },
    { "format", MarkupFormat, false },
    { "isdigit", StrIsdigit, false },
    { "isdecimal", StrIsdecimal, false },
    { "isnumeric", StrIsnumeric, false },
    { "isascii", StrIsascii, false },
    { "isidentifier", StrIsidentifier, false },
    { "isprintable", StrIsprintable, false },
    { "isalpha", StrIsalpha, false },
    { "isalnum", StrIsalnum, false },
    { "isspace", StrIsspace, false },
    { "isupper", StrIsupper, false },
    { "islower", StrIslower, false },
    { "istitle", StrIstitle, false },
    { "zfill", MarkupMethod<StrZfill>, false },
    { "center", MarkupMethod<StrCenter, 1>, false },
    { "ljust", MarkupMethod<StrLjust, 1>, false },
    { "rjust", MarkupMethod<StrRjust, 1>, false },
    { "partition", MarkupMethod<StrPartition, NoEscapedArg, PromptRepair::Pieces>, false },
    { "rpartition", MarkupMethod<StrRpartition, NoEscapedArg, PromptRepair::Pieces>, false },
    { "removeprefix", MarkupMethod<StrRemoveprefix, NoEscapedArg, PromptRepair::Part>, false },
    { "removesuffix", MarkupMethod<StrRemovesuffix, NoEscapedArg, PromptRepair::Part>, false },
    { "format_map", MarkupFormatMap, false },
    { "expandtabs", MarkupMethod<StrExpandtabs>, false },
    // markupsafe wraps translate without escaping the table's strings; maketrans is str's
    { "translate", MarkupMethod<StrTranslate>, false },
    { "maketrans", StrMaketrans, false },
};
static_assert(std::size(MarkupMethods) == std::size(StrMethods), "Markup has every str method");

// ---------------------------------------------------------------------------------------
// list and tuple

ListRef ListOf(const InternalValue& self)
{
    auto list = AsList(self);
    if (!list)
    {
        Raise("not a list");
    }
    return *list;
}

InternalValueList& MutableItems(const InternalValue& self)
{
    auto* items = ListOf(self).GetMutableItems();
    // The call path makes the receiver mutable first (MakeMutable); a bound method kept its
    // receiver as it was read (`set f = l.append`), and a list of the host's data takes its copy
    // only now (docs/tasks/0049)
    if (!items)
    {
        if (IsMutable(MakeMutable(self)))
        {
            items = ListOf(self).GetMutableItems();
        }
    }
    if (!items)
    {
        Raise("this list cannot be changed");
    }
    return *items;
}

// The cell of the module's data `self` reads, if it has one
const BorrowedCell* ListCell(const InternalValue& self) noexcept
{
    try
    {
        const auto list = AsList(self);
        const auto* accessor = list ? list->GetAccessor() : nullptr;
        const auto* link = accessor ? accessor->GetCellLink() : nullptr;
        return link ? link->Get(*accessor) : nullptr;
    }
    catch (...)
    {
        // A link that cannot allocate finds no cell: the restore then copies as before
        return nullptr;
    }
}

InternalValue ListIndex(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "index", 1, 3);
    auto items = ListOf(self).ToValueList();
    auto start = SliceIndex(Arg(params, 1), items.size(), 0, false);
    auto end = SliceIndex(Arg(params, 2), items.size(), items.size(), false);
    for (auto n = start; n < end; ++n)
    {
        CountWork();
        if (ItemEquals(items[n], params.posParams[0]))
        {
            return static_cast<int64_t>(n);
        }
    }
    Raise(ListOf(self).IsTuple() ? "tuple.index(x): x not in tuple" : "list.index(x): x not in list");
}

InternalValue ListCount(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "count", 1, 1);
    int64_t result = 0;
    for (const auto& item : ListOf(self))
    {
        if (ItemEquals(item, params.posParams[0]))
        {
            ++result;
        }
    }
    return result;
}

InternalValue ListAppend(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "append", 1, 1);
    auto& items = MutableItems(self);
    CheckSequenceSize(uint64_t{ items.size() } + 1, "a list");
    ReserveCounted(items, items.size() + 1);
    NoteContainerStore(self, params.posParams[0]);
    items.push_back(params.posParams[0]);
    return InternalValue(NoneValue());
}

InternalValue ListExtend(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "extend", 1, 1);
    // Any iterable: a string's characters, a dict's keys (docs/tasks/0489)
    bool isConverted = false;
    auto other = ConvertToList(params.posParams[0], isConverted, false);
    if (!isConverted)
    {
        Raise("'" + TypeName(params.posParams[0]) + "' object is not iterable");
    }
    // A snapshot first: l.extend(l) doubles the list, as in Python
    auto newItems = other.ToValueList();
    auto& items = MutableItems(self);
    CheckSequenceSize(uint64_t{ items.size() } + newItems.size(), "a list");
    ReserveCounted(items, items.size() + newItems.size());
    for (auto& item : newItems)
    {
        NoteContainerStore(self, item);
    }
    items.insert(items.end(), newItems.begin(), newItems.end());
    return InternalValue(NoneValue());
}

InternalValue ListInsert(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "insert", 2, 2);
    auto& items = MutableItems(self);
    // An index, not a slice bound: None and a huge integer are errors, as in Python
    auto pos = IntArg(params.posParams[0], "insert");
    const auto len = static_cast<int64_t>(items.size());
    if (pos < 0)
    {
        pos += len;
    }
    const auto idx = static_cast<size_t>(std::min<int64_t>(std::max<int64_t>(pos, 0), len));
    CheckSequenceSize(uint64_t{ items.size() } + 1, "a list");
    ReserveCounted(items, items.size() + 1);
    NoteContainerStore(self, params.posParams[1]);
    items.insert(items.begin() + static_cast<std::ptrdiff_t>(idx), params.posParams[1]);
    return InternalValue(NoneValue());
}

InternalValue ListPop(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "pop", 0, 1);
    auto& items = MutableItems(self);
    if (items.empty())
    {
        Raise("pop from empty list");
    }
    int64_t idx = params.posParams.empty() ? -1 : IntArg(params.posParams[0], "pop");
    if (idx < 0)
    {
        idx += static_cast<int64_t>(items.size());
    }
    if (idx < 0 || idx >= static_cast<int64_t>(items.size()))
    {
        Raise("pop index out of range");
    }
    CycleCollector::NoteDropped(items[static_cast<size_t>(idx)]);
    auto result = std::move(items[static_cast<size_t>(idx)]);
    items.erase(items.begin() + static_cast<std::ptrdiff_t>(idx));
    return result;
}

InternalValue ListRemove(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "remove", 1, 1);
    auto& items = MutableItems(self);
    auto p = std::find_if(items.begin(), items.end(), [&params](const InternalValue& item) {
        CountWork();
        return ItemEquals(item, params.posParams[0]);
    });
    if (p == items.end())
    {
        Raise("list.remove(x): x not in list");
    }
    CycleCollector::NoteDropped(*p);
    items.erase(p);
    return InternalValue(NoneValue());
}

InternalValue ListReverse(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "reverse", 0, 0);
    auto& items = MutableItems(self);
    std::reverse(items.begin(), items.end());
    return InternalValue(NoneValue());
}

// list.sort(*, key=None, reverse=False), stable like Python's, comparing with `<` only. As in
// CPython the list looks empty while the keys are computed and compared, and a list changed
// meanwhile is an error; a key or comparison that fails leaves the list as it was.
InternalValue ListSort(const InternalValue& self, const CallParams& params, RenderContext& context) // NOLINT(readability-function-cognitive-complexity): score 29, kept whole (task 0600)
{
    if (!params.posParams.empty())
    {
        Raise("sort() takes no positional arguments");
    }
    for (const auto& kw : params.kwParams)
    {
        if (kw.first != "key" && kw.first != "reverse")
        {
            Raise("'" + kw.first + "' is an invalid keyword argument for sort()");
        }
    }
    const auto* keyFn = ArgOrNone(params, 0, "key");
    const auto* reverseArg = Arg(params, 0, "reverse");
    bool reverse = false;
    if (reverseArg)
    {
        reverse = ConvertToBool(*reverseArg);
    }

    InternalValueList values;
    // A key call's module call can hand the list to the host, and the restore below then needs a
    // copy of the list to write into (D8). It is made here, before anything changes, so that the
    // restore does not allocate and a list whose key call failed is as it was (docs/tasks/0485)
    auto& taken = MutableItems(self);
    InternalValue spare;
    if (keyFn && CycleCollector::InModuleCall() && ListCell(self))
    {
        spare = InternalValue(ListAdapter::CreateAdapter(InternalValueList{}));
    }
    values.swap(taken);
    // The render's memory budget counted the buffer taken here (docs/tasks/0459) if the list's storage was counted
    // (docs/tasks/0483)
    const std::uint64_t takenCapacity = values.capacity();
    const bool takenCharged = ListOf(self).ItemsCharged();
    // The items are found again after the key calls: a module call a key function makes can hand
    // the list's items to the host and give the list new ones (docs/tasks/0331, D8), and the
    // items the host was handed are never written again
    struct Restore
    {
        const InternalValue& self;
        InternalValueList& values;
        InternalValue& spare;
        Restore(const InternalValue& list, InternalValueList& taken, InternalValue& spareList)
            : self(list)
            , values(taken)
            , spare(spareList)
        {
        }
        Restore(const Restore&) = delete;
        Restore(Restore&&) = delete;
        Restore& operator=(const Restore&) = delete;
        Restore& operator=(Restore&&) = delete;
        ~Restore()
        {
            // Whatever a key call put into the list meanwhile is dropped, as in CPython
            if (values.empty())
            {
                return;
            }
            try
            {
                // The items the host was handed stay as they are; the list moves to the spare
                if (const auto* cell = AsList(spare) ? ListCell(self) : nullptr)
                {
                    cell->UnshareWith(spare);
                }
                MutableItems(self).swap(values);
            }
            catch (...) // NOLINT(bugprone-empty-catch): out of memory copying the list's items; it keeps what the key calls left
            {
            }
        }
    } restore{ self, values, spare };

    InternalValueList keys;
    if (keyFn)
    {
        keys.reserve(values.size());
        for (const auto& val : values)
        {
            CallParams keyParams;
            keyParams.posParams.push_back(val);
            keys.push_back(CallExpression::CallValue(context, *keyFn, keyParams));
        }
    }
    const auto& sortKeys = keyFn ? keys : values;
    std::vector<size_t> order(values.size());
    std::iota(order.begin(), order.end(), size_t{ 0 });
    // reverse=True keeps equal items in their order too
    StableSortValues(order.begin(), order.end(), [&sortKeys, reverse](size_t idx1, size_t idx2) {
        const auto& left = sortKeys[reverse ? idx2 : idx1];
        const auto& right = sortKeys[reverse ? idx1 : idx2];
        return ConvertToBool(Apply2<visitors::BinaryMathOperation>(left, right, BinaryExpression::LogicalLt, BinaryExpression::CaseSensitive));
    });
    // Found before the items move: it may copy the list (D8), and when that fails the restore
    // guard still holds them
    auto& items = MutableItems(self);
    // CPython's allocated == -1 sentinel: the list was left with no storage, and any change
    // that put an item in it gave it some, even when a later pop emptied it again
    const bool modified = items.capacity() != 0;
    InternalValueList sorted;
    sorted.reserve(values.size());
    for (auto idx : order)
    {
        sorted.push_back(std::move(values[idx]));
    }
    values.clear();
    // The taken buffer, and any a key call grew meanwhile, are freed for one that fits the items: the budget gives
    // back the difference, of the buffers that were counted. The new buffer is not counted, and a counted storage
    // gives it back with the rest when it is freed, so it is taken off here
    const bool itemsCharged = ListOf(self).ItemsCharged();
    const std::uint64_t replacedCapacity = (takenCharged ? takenCapacity : 0) + (itemsCharged ? items.capacity() : 0);
    items = std::move(sorted);
    const std::uint64_t keptCapacity = itemsCharged ? items.capacity() : 0;
    if (replacedCapacity >= keptCapacity)
    {
        ReleaseRenderMemory((replacedCapacity - keptCapacity) * sizeof(InternalValue));
    }
    else
    {
        // A counted copy (D8) of a list whose storage was not counted now holds the sorted buffer, which it gives
        // back when it goes: charged here, where nothing may throw any more (an overdraft fails the next step)
        ChargeObjectMemory((keptCapacity - replacedCapacity) * sizeof(InternalValue));
    }
    if (modified)
    {
        Raise("list modified during sort");
    }
    return InternalValue(NoneValue());
}

// The items a list lets go of (CycleCollector::NoteDropped)
void NoteDroppedItems(const InternalValueList& items)
{
    if (CycleCollector::InModuleCall())
    {
        for (const auto& item : items)
        {
            CycleCollector::NoteDropped(item);
        }
    }
}

InternalValue ListClear(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "clear", 0, 0);
    auto& items = MutableItems(self);
    NoteDroppedItems(items);
    items.clear();
    return InternalValue(NoneValue());
}

InternalValue ListCopy(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "copy", 0, 0);
    return ListAdapter::CreateAdapter(ListOf(self).ToValueList());
}

const MethodInfo ListMethods[] = {
    { "index", ListIndex, false },
    { "count", ListCount, false },
    { "append", ListAppend, true },
    { "extend", ListExtend, true },
    { "insert", ListInsert, true },
    { "pop", ListPop, true },
    { "remove", ListRemove, true },
    { "reverse", ListReverse, true },
    { "sort", ListSort, true },
    { "clear", ListClear, true },
    { "copy", ListCopy, false },
};

const MethodInfo TupleMethods[] = {
    { "index", ListIndex, false },
    { "count", ListCount, false },
};

// A dictsort or items pair (a KeyValuePair) is a two-item tuple: its key, then its value (docs/tasks/0563)
std::array<const InternalValue*, 2> PairItems(const InternalValue& self)
{
    const auto* pair = GetIf<KeyValuePair>(&self);
    if (!pair)
    {
        Raise("not a tuple");
    }
    return { &pair->key, &pair->value };
}

InternalValue PairIndex(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "index", 1, 3);
    const auto items = PairItems(self);
    const auto start = SliceIndex(Arg(params, 1), items.size(), 0, false);
    const auto end = SliceIndex(Arg(params, 2), items.size(), items.size(), false);
    for (auto n = start; n < end; ++n)
    {
        CountWork();
        if (ItemEquals(*items[n], params.posParams[0]))
        {
            return static_cast<int64_t>(n);
        }
    }
    Raise("tuple.index(x): x not in tuple");
}

InternalValue PairCount(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "count", 1, 1);
    int64_t result = 0;
    for (const auto* item : PairItems(self))
    {
        if (ItemEquals(*item, params.posParams[0]))
        {
            ++result;
        }
    }
    return result;
}

const MethodInfo PairMethods[] = {
    { "index", PairIndex, false },
    { "count", PairCount, false },
};

// ---------------------------------------------------------------------------------------
// dict

MapRef MapOf(const InternalValue& self)
{
    auto map = AsMap(self);
    if (!map)
    {
        Raise("not a dict");
    }
    return *map;
}

TemplateDict& MutableDict(const InternalValue& self)
{
    auto* items = MapOf(self).GetMutableItems();
    // As MutableItems does for a list
    if (!items)
    {
        if (IsMutable(MakeMutable(self)))
        {
            items = MapOf(self).GetMutableItems();
        }
    }
    if (!items)
    {
        Raise("this dict cannot be changed");
    }
    return *items;
}

// The views are lists marked with their kind (docs/tasks/0489) that keep their dict (0496) and read it live (0523).
// A view of a mappingproxy is one of its dict, as Python's
InternalValue DictView(const InternalValue& self, IteratorKind kind)
{
    const auto map = MapOf(self);
    const auto* proxied = map.GetProxiedMapping();
    const InternalValue& dict = proxied ? *proxied : self;
    InternalValue view = ListAdapter::CreateDictView(dict, kind);
    // The items of a dict that borrows the host's data point into it
    if (kind != IteratorKind::DictKeys && dict.ShouldExtendLifetime())
    {
        view.SetParentData(dict);
    }
    return view;
}

InternalValue DictKeys(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "keys", 0, 0);
    return DictView(self, IteratorKind::DictKeys);
}

InternalValue DictValues(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "values", 0, 0);
    return DictView(self, IteratorKind::DictValues);
}

InternalValue DictItems(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "items", 0, 0);
    return DictView(self, IteratorKind::DictItems);
}

InternalValue DictGet(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "get", 1, 2);
    const auto& map = MapOf(self);
    const auto& key = params.posParams[0];
    if (IsStringValue(key))
    {
        const auto name = AsString(key);
        if (map.HasValue(name))
        {
            return map.GetValueByName(name);
        }
    }
    else
    {
        // Python hashes the key first, also when the dict has no such key
        CheckHashable(key);
        if (auto found = map.FindItem(key))
        {
            return std::move(*found);
        }
    }
    return params.posParams.size() > 1 ? params.posParams[1] : InternalValue(NoneValue());
}

InternalValue DictSetdefault(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "setdefault", 1, 2);
    auto& items = MutableDict(self);
    const auto& key = params.posParams[0];
    CheckHashable(key);
    auto p = items.Find(key);
    if (p != items.end())
    {
        return p->second;
    }
    CheckSequenceSize(uint64_t{ items.size() } + 1, "a dict");
    InternalValue value = params.posParams.size() > 1 ? params.posParams[1] : InternalValue(NoneValue());
    // A key that is not a string is kept too, and a tuple key can hold a container
    NoteContainerStore(self, key);
    NoteContainerStore(self, value);
    items.Set(key, value);
    return value;
}

using DictUpdates = std::vector<std::pair<InternalValue, InternalValue>>;

// The key-value pairs of an iterable of pairs, d.update([(k, v), ...])
void CollectPairUpdates(const InternalValue& other, DictUpdates& updates)
{
    bool isConverted = false;
    auto pairs = ConvertToList(other, isConverted);
    if (!isConverted || IsStringValue(other))
    {
        Raise("'" + TypeName(other) + "' object is not iterable");
    }
    for (const auto& pairVal : pairs)
    {
        bool isPair = false;
        auto pairList = ConvertToList(pairVal, isPair);
        auto pair = isPair ? pairList.ToValueList() : InternalValueList();
        if (!isPair || pair.size() != 2)
        {
            Raise("dictionary update sequence element has wrong length; 2 is required");
        }
        // A failing update leaves the dict as it was: the keys are checked before any is stored
        CheckHashable(pair[0]);
        updates.emplace_back(pair[0], pair[1]);
    }
}

// The key-value pairs of the positional argument of d.update, a mapping or an iterable of pairs
void CollectPositionalUpdates(const InternalValue& other, DictUpdates& updates)
{
    // An object such as namespace() is no mapping, and not iterable either
    if (auto otherMap = AsMap(other); otherMap && !otherMap->GetObjectClass())
    {
        for (auto& entry : otherMap->GetEntries())
        {
            updates.emplace_back(std::move(entry.key), std::move(entry.value));
        }
    }
    else
    {
        CollectPairUpdates(other, updates);
    }
}

InternalValue DictUpdate(const InternalValue& self, const CallParams& params, RenderContext&)
{
    if (params.posParams.size() > 1)
    {
        Raise(fmt::format("update expected at most 1 argument, got {}", params.posParams.size()));
    }
    // Collect first: d.update(d) and failing pairs leave d as it was
    DictUpdates updates;
    if (!params.posParams.empty())
    {
        CollectPositionalUpdates(params.posParams[0], updates);
    }
    for (const auto& [name, value] : params.kwParams)
    {
        updates.emplace_back(InternalValue(name), value);
    }
    auto& items = MutableDict(self);
    for (auto& [key, value] : updates)
    {
        NoteContainerStore(self, key);
        NoteContainerStore(self, value);
        if (CycleCollector::InModuleCall())
        {
            if (auto old = items.Find(key); old != items.end())
            {
                CycleCollector::NoteDropped(old->second);
            }
        }
    }
    for (auto& [key, value] : updates)
    {
        if (items.Find(key) == items.end())
        {
            CheckSequenceSize(uint64_t{ items.size() } + 1, "a dict");
        }
        items.Set(key, std::move(value));
    }
    return InternalValue(NoneValue());
}

InternalValue DictPop(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "pop", 1, 2);
    auto& items = MutableDict(self);
    const auto& key = params.posParams[0];
    // Python does not hash the key when the dict is empty, so an unhashable one is no error there
    if (!items.empty())
    {
        CheckHashable(key);
    }
    auto p = items.empty() ? items.end() : items.Find(key);
    if (p == items.end())
    {
        if (params.posParams.size() > 1)
        {
            return params.posParams[1];
        }
        ThrowKeyError(key);
    }
    CycleCollector::NoteDropped(p->second);
    auto result = p->second;
    items.Erase(p);
    return result;
}

InternalValue DictPopitem(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "popitem", 0, 0);
    auto& items = MutableDict(self);
    if (items.empty())
    {
        Raise("popitem(): dictionary is empty");
    }
    auto last = std::prev(items.end());
    CycleCollector::NoteDropped(last->second);
    auto result = MakeTuple({ items.KeyOf(last->first), last->second });
    items.Erase(last);
    return result;
}

InternalValue DictCopy(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "copy", 0, 0);
    const auto& map = MapOf(self);
    if (const auto* items = map.GetMutableItems())
    {
        return CreateMapAdapter(TemplateDict(*items));
    }
    TemplateDict result;
    for (auto& entry : map.GetEntries())
    {
        result.Set(entry.key, std::move(entry.value));
    }
    return CreateMapAdapter(std::move(result));
}

InternalValue DictClear(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "clear", 0, 0);
    auto& items = MutableDict(self);
    if (CycleCollector::InModuleCall())
    {
        for (const auto& [key, value] : items)
        {
            CycleCollector::NoteDropped(value);
        }
    }
    items.Clear();
    return InternalValue(NoneValue());
}

// The key and value of an item of a dict_items view: a 2-tuple, as dictitems_contains asks
bool ViewItemParts(const InternalValue& item, InternalValue& key, InternalValue& value)
{
    if (const auto* pair = GetIf<KeyValuePair>(&item))
    {
        key = pair->key;
        value = pair->value;
        return true;
    }
    const auto list = AsList(item);
    if (!list || !list->IsTuple() || list->GetSize() != std::optional<size_t>(2))
    {
        return false;
    }
    key = list->GetValueByIndex(0);
    value = list->GetValueByIndex(1);
    return true;
}

// `in` of a dict_keys or dict_items view or a set as Python's is: one lookup of the item's key, not a
// walk of the view (docs/tasks/0489). A view asks its dict (0523); a set's items are held by their tokens
class DictViewLookup
{
public:
    explicit DictViewLookup(const ListRef& view)
        : m_mapping(view.GetViewMapping())
        , m_isItems(view.GetIteratorKind() == IteratorKind::DictItems)
    {
        if (m_mapping)
        {
            return;
        }
        for (const auto& entry : view)
        {
            InternalValue key = entry;
            InternalValue value;
            if (m_isItems && !ViewItemParts(entry, key, value))
            {
                continue;
            }
            // The keys of a view hash: they come from a dict
            if (auto token = MakeDictKey(key))
            {
                m_entries.emplace(std::move(*token), std::move(value));
            }
        }
    }

    // An unhashable key is Python's TypeError; an item that is no 2-tuple is in no dict_items
    [[nodiscard]] bool Contains(const InternalValue& item) const
    {
        InternalValue key = item;
        InternalValue value;
        if (m_isItems && !ViewItemParts(item, key, value))
        {
            return false;
        }
        const char* unhashable = nullptr;
        const auto token = MakeDictKey(key, &unhashable);
        if (!token)
        {
            ThrowUnhashable(unhashable);
        }
        if (m_mapping)
        {
            const auto map = AsMap(*m_mapping);
            const auto found = map ? map->FindItem(key) : std::nullopt;
            return found && (!m_isItems || ItemEquals(*found, value));
        }
        const auto found = m_entries.find(*token);
        return found != m_entries.end() && (!m_isItems || ItemEquals(found->second, value));
    }

private:
    const InternalValue* m_mapping;
    InternalDict m_entries;
    bool m_isItems;
};

InternalValue DictViewIsDisjoint(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "isdisjoint", 1, 1);
    // Any iterable: a string's characters, a dict's keys
    bool isConverted = false;
    auto other = ConvertToList(params.posParams[0], isConverted, false);
    if (!isConverted)
    {
        Raise("'" + TypeName(params.posParams[0]) + "' object is not iterable");
    }
    const auto view = *AsList(self);
    // Python walks the smaller of two set-like views and looks its items up in the larger one
    if (IsSetKind(other.GetIteratorKind()) && other.GetSize().value_or(0) > view.GetSize().value_or(0))
    {
        const DictViewLookup lookup(other.Ref());
        return std::none_of(view.begin(), view.end(), [&lookup](const InternalValue& item) { return lookup.Contains(item); });
    }
    const DictViewLookup lookup(view);
    return std::none_of(other.begin(), other.end(), [&lookup](const InternalValue& item) { return lookup.Contains(item); });
}

// The methods of dict_keys and dict_items; dict_values has none (docs/tasks/0489)
const MethodInfo DictViewMethods[] = {
    { "isdisjoint", DictViewIsDisjoint, false },
};

// ---------------------------------------------------------------------------------------
// set (docs/tasks/0545): a set keeps its items in a list, unique by their hash tokens (MakeDictKey), in the
// order they came. A method that changes it changes that list, as a list's do; Python's order is its hash
// table's, which no template can rely on

// The hash table a set method builds of the items it reads lives for the call only and is no value the render
// counts, so each of its entries is charged to the render's memory budget (maxRenderMemory) and given back when the
// call ends: `s.issubset(range(3000000))` fails with the limit as any other big allocation does
class SetScratch
{
public:
    SetScratch() = default;
    SetScratch(const SetScratch&) = delete;
    SetScratch& operator=(const SetScratch&) = delete;
    ~SetScratch() { ReleaseRenderMemory(m_charged); }
    // One more entry of a table that is being built
    void Entry()
    {
        constexpr std::uint64_t bytes = sizeof(InternalDict::value_type) + (2 * sizeof(void*));
        ChargeRenderMemory(bytes);
        m_charged += bytes;
    }

private:
    std::uint64_t m_charged = 0;
};

// The items of `range` by their hash tokens; an unhashable item is Python's TypeError
template<typename Range>
InternalDict SetEntries(const Range& range, SetScratch& scratch)
{
    InternalDict entries;
    for (const auto& item : range)
    {
        const char* unhashable = nullptr;
        auto token = MakeDictKey(item, &unhashable);
        if (!token)
        {
            ThrowUnhashable(unhashable);
        }
        if (entries.try_emplace(std::move(*token), item).second)
        {
            scratch.Entry();
            CheckSequenceSize(uint64_t{ entries.size() }, "a set");
        }
    }
    return entries;
}

// The items of the iterable a set method takes (a string's characters, a dict's keys), hashed
InternalDict SetArgumentEntries(const InternalValue& arg, SetScratch& scratch)
{
    bool isConverted = false;
    const auto other = ConvertToList(arg, isConverted, false);
    if (!isConverted)
    {
        Raise("'" + TypeName(arg) + "' object is not iterable");
    }
    return SetEntries(other, scratch);
}

InternalValue MakeSet(const InternalDict& entries)
{
    InternalValueList result;
    ReserveHint(result, entries.size());
    for (const auto& entry : entries)
    {
        result.push_back(entry.second);
    }
    return ListAdapter::CreateIterator(std::move(result), IteratorKind::Set);
}

enum class SetOp : uint8_t
{
    Union,
    Intersection,
    Difference,
    SymmetricDifference,
};

// The items of `source` that are (keepPresent) or are not in `reference`
InternalDict SetFiltered(const InternalDict& source, const InternalDict& reference, bool keepPresent, SetScratch& scratch)
{
    InternalDict kept;
    for (const auto& entry : source)
    {
        CountWork();
        if ((reference.find(entry.first) != reference.end()) == keepPresent)
        {
            scratch.Entry();
            kept.try_emplace(entry.first, entry.second);
        }
    }
    return kept;
}

// The items of `other` added to `entries`
void SetUnionInto(InternalDict& entries, const InternalDict& other, SetScratch& scratch)
{
    for (const auto& item : other)
    {
        CountWork();
        if (entries.try_emplace(item.first, item.second).second)
        {
            scratch.Entry();
            CheckSequenceSize(uint64_t{ entries.size() }, "a set");
        }
    }
}

// The items of `entries` that `other` has. They come from the argument, as Python's do (2.0 for 2), unless it is a set
// larger than the receiver
InternalDict SetIntersection(const InternalDict& entries, const InternalDict& other, const InternalValue& arg, SetScratch& scratch)
{
    const auto list = AsList(arg);
    const bool fromReceiver = list && list->GetIteratorKind() == IteratorKind::Set && other.size() > entries.size();
    InternalDict kept;
    for (const auto& entry : entries)
    {
        CountWork();
        if (const auto found = other.find(entry.first); found != other.end())
        {
            scratch.Entry();
            kept.try_emplace(entry.first, fromReceiver ? entry.second : found->second);
        }
    }
    return kept;
}

// The items that only one of `entries` and `other` has
InternalDict SetSymmetricDifference(const InternalDict& entries, const InternalDict& other, SetScratch& scratch)
{
    auto result = SetFiltered(entries, other, false, scratch);
    for (const auto& item : SetFiltered(other, entries, false, scratch))
    {
        scratch.Entry();
        result.try_emplace(item.first, item.second);
    }
    CheckSequenceSize(uint64_t{ result.size() }, "a set");
    return result;
}

// The set `op` makes of the receiver and the iterables of the call; every argument is read before anything is made
InternalDict SetCombine(SetOp op, const InternalValue& self, const CallParams& params, SetScratch& scratch)
{
    auto entries = SetEntries(ListOf(self), scratch);
    for (const auto& arg : params.posParams)
    {
        const auto other = SetArgumentEntries(arg, scratch);
        switch (op)
        {
        case SetOp::Union:
            SetUnionInto(entries, other, scratch);
            break;
        case SetOp::Intersection:
            entries = SetIntersection(entries, other, arg, scratch);
            break;
        case SetOp::Difference:
            entries = SetFiltered(entries, other, false, scratch);
            break;
        case SetOp::SymmetricDifference:
            entries = SetSymmetricDifference(entries, other, scratch);
            break;
        }
    }
    return entries;
}

template<SetOp op>
InternalValue SetCombined(const InternalValue& self, const CallParams& params, RenderContext&)
{
    constexpr const char* names[] = { "union", "intersection", "difference", "symmetric_difference" };
    constexpr bool single = op == SetOp::SymmetricDifference;
    CheckArgs(params, names[static_cast<size_t>(op)], single ? 1 : 0, single ? 1 : std::numeric_limits<size_t>::max());
    SetScratch scratch;
    return MakeSet(SetCombine(op, self, params, scratch));
}

// The index of the receiver, a set, which every set of the engine has
SetIndex& SetIndexOf(const InternalValue& self)
{
    auto* index = ListOf(self).GetSetIndex();
    if (!index)
    {
        Raise("not a set");
    }
    return *index;
}

InternalValue SetIsSubset(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "issubset", 1, 1);
    SetScratch scratch;
    const auto other = SetArgumentEntries(params.posParams[0], scratch);
    const auto entries = SetEntries(ListOf(self), scratch);
    return std::all_of(entries.begin(), entries.end(), [&other](const auto& entry) {
        CountWork();
        return other.find(entry.first) != other.end();
    });
}

InternalValue SetIsSuperset(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "issuperset", 1, 1);
    SetScratch scratch;
    const auto other = SetArgumentEntries(params.posParams[0], scratch);
    const auto entries = SetEntries(ListOf(self), scratch);
    return std::all_of(other.begin(), other.end(), [&entries](const auto& entry) {
        CountWork();
        return entries.find(entry.first) != entries.end();
    });
}

InternalValue SetCopy(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "copy", 0, 0);
    return ListAdapter::CreateIterator(ListOf(self).ToValueList(), IteratorKind::Set);
}

// The hash token of `item`, a set's key; an unhashable item is Python's TypeError
std::string SetToken(const InternalValue& item)
{
    const char* unhashable = nullptr;
    auto token = MakeDictKey(item, &unhashable);
    if (!token)
    {
        ThrowUnhashable(unhashable);
    }
    return std::move(*token);
}

// The receiver's slots, a set's items with those its methods erased (SetIndex, docs/tasks/0587)
InternalValueList& SetSlotsOf(const InternalValue& self)
{
    auto* slots = ListOf(self).GetSetSlots();
    if (!slots)
    {
        Raise("not a set");
    }
    return *slots;
}

// The position of the item equal to `item` (Python's ==, as the set's hash tokens find equal ones) in the receiver's
// slots, or SetIndex::NotFound, through the index beside them (docs/tasks/0561). `index` is that of the receiver
size_t SetFind(SetIndex& index, const InternalValueList& slots, const std::string& token, const InternalValue& item)
{
    return index.Find(slots, token, [&item](const InternalValue& other) { return ItemEquals(other, item); });
}

// Adds `item`, whose token is `token`, to the receiver unless it holds an equal one
void SetInsert(const InternalValue& self, InternalValueList& slots, SetIndex& index, std::string token, const InternalValue& item)
{
    if (SetFind(index, slots, token, item) != SetIndex::NotFound)
    {
        return;
    }
    CheckSequenceSize(uint64_t{ index.LiveCount(slots) } + 1, "a set");
    ReserveCounted(slots, slots.size() + 1);
    index.Reserve(slots, token);
    NoteContainerStore(self, item);
    slots.push_back(item);
    index.Appended(slots, std::move(token), slots.size() - 1);
}

// Takes the item equal to `item` out of the receiver; false when it holds none
bool SetErase(InternalValueList& slots, SetIndex& index, const std::string& token, const InternalValue& item)
{
    const auto found = SetFind(index, slots, token, item);
    if (found == SetIndex::NotFound)
    {
        return false;
    }
    const auto dropped = index.Erase(slots, token, found);
    CycleCollector::NoteDropped(dropped);
    return true;
}

InternalValue SetAdd(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "add", 1, 1);
    auto token = SetToken(params.posParams[0]);
    SetInsert(self, SetSlotsOf(self), SetIndexOf(self), std::move(token), params.posParams[0]);
    return InternalValue(NoneValue());
}

InternalValue SetRemoveItem(const InternalValue& self, const CallParams& params, bool mustExist)
{
    const auto token = SetToken(params.posParams[0]);
    if (!SetErase(SetSlotsOf(self), SetIndexOf(self), token, params.posParams[0]) && mustExist)
    {
        ThrowKeyError(params.posParams[0]);
    }
    return InternalValue(NoneValue());
}

InternalValue SetRemove(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "remove", 1, 1);
    return SetRemoveItem(self, params, true);
}

InternalValue SetDiscard(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "discard", 1, 1);
    return SetRemoveItem(self, params, false);
}

// Takes the first item, which for small ints is the one Python's pop takes
InternalValue SetPop(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "pop", 0, 0);
    auto& slots = SetSlotsOf(self);
    auto& index = SetIndexOf(self);
    const auto first = index.First(slots);
    if (first == SetIndex::NotFound)
    {
        ThrowKeyError(InternalValue(std::string("pop from an empty set")));
    }
    const auto token = SetToken(slots[first]);
    auto result = index.Erase(slots, token, first);
    CycleCollector::NoteDropped(result);
    return result;
}

// The items of the iterables a set method takes, with their tokens, every one read before the set changes
std::vector<std::pair<std::string, InternalValue>> SetArgumentItems(const std::vector<InternalValue>& args, SetScratch& scratch)
{
    std::vector<std::pair<std::string, InternalValue>> result;
    for (const auto& arg : args)
    {
        bool isConverted = false;
        const auto other = ConvertToList(arg, isConverted, false);
        if (!isConverted)
        {
            Raise("'" + TypeName(arg) + "' object is not iterable");
        }
        for (const auto& item : other)
        {
            auto token = SetToken(item);
            scratch.Entry();
            CheckSequenceSize(uint64_t{ result.size() } + 1, "a set");
            result.emplace_back(std::move(token), item);
        }
    }
    return result;
}

// update() and difference_update() through the index, so that each costs what its arguments hold (docs/tasks/0587)
template<bool add>
InternalValue SetUpdateItems(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, add ? "update" : "difference_update", 0, std::numeric_limits<size_t>::max());
    SetScratch scratch;
    auto items = SetArgumentItems(params.posParams, scratch);
    auto& slots = SetSlotsOf(self);
    auto& index = SetIndexOf(self);
    for (auto& [token, item] : items)
    {
        if constexpr (add)
        {
            SetInsert(self, slots, index, std::move(token), item);
        }
        else
        {
            SetErase(slots, index, token, item);
        }
    }
    return InternalValue(NoneValue());
}

// symmetric_difference_update() through the index: each item of the argument, once, leaves the set or joins it
InternalValue SetSymmetricDifferenceUpdate(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "symmetric_difference_update", 1, 1);
    SetScratch scratch;
    const auto other = SetArgumentEntries(params.posParams[0], scratch);
    auto& slots = SetSlotsOf(self);
    auto& index = SetIndexOf(self);
    for (const auto& [token, item] : other)
    {
        if (!SetErase(slots, index, token, item))
        {
            SetInsert(self, slots, index, token, item);
        }
    }
    return InternalValue(NoneValue());
}

// Keeps of the receiver's items those the iterables of the call all have, as Python's intersection_update does: it walks
// the argument, the smaller side as a rule, and the receiver only to drop what the argument lacks (docs/tasks/0593).
// Every argument is read before anything changes. The kept items come from the argument, as Python's do (2.0 for 2),
// unless it is a set larger than the receiver; the order is the receiver's
InternalValue SetIntersectionUpdate(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "intersection_update", 0, std::numeric_limits<size_t>::max());
    SetScratch scratch;
    std::vector<InternalDict> others;
    others.reserve(params.posParams.size());
    for (const auto& arg : params.posParams)
    {
        others.push_back(SetArgumentEntries(arg, scratch));
    }
    auto& slots = SetSlotsOf(self);
    auto& index = SetIndexOf(self);
    for (size_t argPos = 0; argPos != others.size(); ++argPos)
    {
        const auto& other = others[argPos];
        const auto list = AsList(params.posParams[argPos]);
        const bool fromReceiver = list && list->GetIteratorKind() == IteratorKind::Set && other.size() > index.LiveCount(slots);
        // The argument's items the receiver holds; the receiver's slot takes the argument's item
        InternalDict kept;
        for (const auto& [token, item] : other)
        {
            const auto found = SetFind(index, slots, token, item);
            if (found != SetIndex::NotFound)
            {
                if (!fromReceiver)
                {
                    slots[found] = item;
                }
                // Charged as SetCombine's tables are: a full overlap keeps a table as large as the receiver (Codex P2 on #1031)
                if (kept.try_emplace(token, InternalValue()).second)
                {
                    scratch.Entry();
                }
            }
        }
        if (kept.size() == index.LiveCount(slots))
        {
            continue;
        }
        // The rest leaves through the index; the slots close up first, so that each one is an item
        index.Compact(slots);
        CountSetIndexSteps(slots.size());
        std::vector<std::pair<std::string, InternalValue>> dropped;
        for (const auto& item : slots)
        {
            auto token = SetToken(item);
            scratch.Entry();
            if (kept.find(token) == kept.end())
            {
                dropped.emplace_back(std::move(token), item);
            }
        }
        for (const auto& [token, item] : dropped)
        {
            SetErase(slots, index, token, item);
        }
    }
    return InternalValue(NoneValue());
}

InternalValue SetClear(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "clear", 0, 0);
    auto& items = MutableItems(self);
    NoteDroppedItems(items);
    items.clear();
    SetIndexOf(self).Reset();
    return InternalValue(NoneValue());
}

// The methods of a set: those of the views, and Python's others. `intersection_update` is unsafe in an immutable
// sandbox, where Jinja2's own list of the methods that change a set leaves it out (docs/tasks/0545)
const MethodInfo SetMethods[] = {
    { "isdisjoint", DictViewIsDisjoint, false },
    { "union", SetCombined<SetOp::Union>, false },
    { "intersection", SetCombined<SetOp::Intersection>, false },
    { "difference", SetCombined<SetOp::Difference>, false },
    { "symmetric_difference", SetCombined<SetOp::SymmetricDifference>, false },
    { "issubset", SetIsSubset, false },
    { "issuperset", SetIsSuperset, false },
    { "copy", SetCopy, false },
    { "add", SetAdd, true },
    { "remove", SetRemove, true },
    { "discard", SetDiscard, true },
    { "pop", SetPop, true },
    { "clear", SetClear, true },
    { "update", SetUpdateItems<true>, true },
    { "intersection_update", SetIntersectionUpdate, true },
    { "difference_update", SetUpdateItems<false>, true },
    { "symmetric_difference_update", SetSymmetricDifferenceUpdate, true },
};

const MethodInfo DictMethods[] = {
    { "keys", DictKeys, false },
    { "values", DictValues, false },
    { "items", DictItems, false },
    { "get", DictGet, false },
    { "setdefault", DictSetdefault, true },
    { "update", DictUpdate, true },
    { "pop", DictPop, true },
    { "popitem", DictPopitem, true },
    { "copy", DictCopy, false },
    { "clear", DictClear, true },
};

// ---------------------------------------------------------------------------------------
// int, bool and float

InternalValue IntBitLength(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "bit_length", 0, 0);
    if (const auto big = AsBigInt(self))
    {
        return static_cast<int64_t>(BitLength(*big));
    }
    auto value = IntArg(self, "bit_length");
    uint64_t magnitude = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
    int64_t bits = 0;
    for (; magnitude != 0; magnitude >>= 1)
    {
        ++bits;
    }
    return bits;
}

InternalValue FloatIsInteger(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "is_integer", 0, 0);
    auto value = *GetIf<double>(&self);
    return InternalValue(std::isfinite(value) && std::floor(value) == value);
}

// An int, or a bool as the int it is (True.conjugate() is 1)
InternalValue AsIntValue(const InternalValue& self)
{
    if (const auto* b = GetIf<bool>(&self))
    {
        return static_cast<int64_t>(*b ? 1 : 0);
    }
    return self;
}

InternalValue IntBitCount(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "bit_count", 0, 0);
    if (const auto big = AsBigInt(self))
    {
        return static_cast<int64_t>(BitCount(*big));
    }
    auto value = IntArg(self, "bit_count");
    uint64_t magnitude = value < 0 ? 0 - static_cast<uint64_t>(value) : static_cast<uint64_t>(value);
    int64_t bits = 0;
    for (; magnitude != 0; magnitude &= magnitude - 1)
    {
        ++bits;
    }
    return bits;
}

InternalValue IntConjugate(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "conjugate", 0, 0);
    return AsIntValue(self);
}

InternalValue IntAsIntegerRatio(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "as_integer_ratio", 0, 0);
    return MakeTuple({ AsIntValue(self), InternalValue(int64_t{ 1 }) });
}

// int.is_integer (Python 3.12): always true
InternalValue IntIsInteger(const InternalValue&, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "is_integer", 0, 0);
    return InternalValue(true);
}

InternalValue FloatConjugate(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "conjugate", 0, 0);
    return self;
}

// 2**exponent as an int, a big one past int64
InternalValue PowerOfTwo(int exponent)
{
    if (exponent < 63)
    {
        return static_cast<int64_t>(uint64_t{ 1 } << exponent);
    }
    return IntegerFromDigits("1" + std::string(static_cast<size_t>(exponent), '0'), 2, false);
}

// CPython's float_as_integer_ratio: the fraction in lowest terms, whose denominator is a power of two
InternalValue FloatAsIntegerRatio(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "as_integer_ratio", 0, 0);
    const auto value = *GetIf<double>(&self);
    if (std::isinf(value))
    {
        Raise("OverflowError: cannot convert Infinity to integer ratio"s);
    }
    if (std::isnan(value))
    {
        Raise("ValueError: cannot convert NaN to integer ratio"s);
    }
    if (std::floor(value) == value)
    {
        return MakeTuple({ IntegerFromDouble(value), InternalValue(int64_t{ 1 }) });
    }
    int exponent = 0;
    const double fraction = std::frexp(std::fabs(value), &exponent);
    // fraction * 2**53 is the 53-bit significand; value = significand * 2**(exponent - 53)
    auto significand = static_cast<uint64_t>(std::ldexp(fraction, std::numeric_limits<double>::digits));
    exponent -= std::numeric_limits<double>::digits;
    // Not an integer, so the exponent stays negative while the trailing zeros go
    while ((significand & 1) == 0)
    {
        significand >>= 1;
        ++exponent;
    }
    const auto numerator = static_cast<int64_t>(significand);
    return MakeTuple({ InternalValue(value < 0 ? -numerator : numerator), PowerOfTwo(-exponent) });
}

// CPython's float_hex: [-]0x<digit>.<13 hex digits>p<exponent>, subnormals as 0x0.<digits>p-1022
InternalValue FloatHex(const InternalValue& self, const CallParams& params, RenderContext&)
{
    CheckArgs(params, "hex", 0, 0);
    const auto value = *GetIf<double>(&self);
    if (std::isnan(value))
    {
        return InternalValue("nan"s);
    }
    if (std::isinf(value))
    {
        return InternalValue(value < 0 ? "-inf"s : "inf"s);
    }
    const std::string sign = std::signbit(value) ? "-" : "";
    if (value == 0)
    {
        return InternalValue(sign + "0x0.0p+0");
    }
    int exponent = 0;
    double fraction = std::frexp(std::fabs(value), &exponent);
    const int shift = 1 - std::max(std::numeric_limits<double>::min_exponent - exponent, 0);
    fraction = std::ldexp(fraction, shift);
    exponent -= shift;
    constexpr char digits[] = "0123456789abcdef";
    std::string result = sign + "0x";
    auto digit = static_cast<int>(fraction);
    result.push_back(digits[digit]);
    fraction -= digit;
    result.push_back('.');
    constexpr int fractionDigits = (std::numeric_limits<double>::digits - 1) / 4;
    for (int n = 0; n < fractionDigits; ++n)
    {
        fraction *= 16.0;
        digit = static_cast<int>(fraction);
        result.push_back(digits[digit]);
        fraction -= digit;
    }
    return InternalValue(result + fmt::format("p{:+d}", exponent));
}

// The methods of int, bool and float the engine has; bytes ones (to_bytes, from_bytes) and the
// alternate constructor float.fromhex are not (docs/python.md, docs/tasks/0403)
const MethodInfo IntMethods[] = {
    { "bit_length", IntBitLength, false },
    { "bit_count", IntBitCount, false },
    { "conjugate", IntConjugate, false },
    { "as_integer_ratio", IntAsIntegerRatio, false },
    { "is_integer", IntIsInteger, false },
};

const MethodInfo FloatMethods[] = {
    { "is_integer", FloatIsInteger, false },
    { "conjugate", FloatConjugate, false },
    { "as_integer_ratio", FloatAsIntegerRatio, false },
    { "hex", FloatHex, false },
};

// The data attributes of int, bool and float (docs/tasks/0374): x.real, x.imag, and for an int
// x.numerator and x.denominator. A bool is an int here, as in Python (True.real is 1)
// And a dict view's `mapping` (docs/tasks/0496)
constexpr std::string_view NumberDataAttributes[] = { "real", "imag", "numerator", "denominator", "mapping" };

template<size_t N>
const MethodInfo* FindIn(const MethodInfo (&table)[N], std::string_view name)
{
    for (auto& m : table)
    {
        if (name == m.name)
        {
            return &m;
        }
    }
    return nullptr;
}

const MethodInfo* FindMethodByKind(const InternalValue& self, std::string_view name) // NOLINT(readability-function-cognitive-complexity): score 30, kept whole (task 0600)
{
    switch (self.Kind())
    {
    case ValueKind::String:
        return self.IsMarkup() ? FindIn(MarkupMethods, name) : FindIn(StrMethods, name);
    case ValueKind::List:
        if (auto list = AsList(self))
        {
            // An iterator (a lazy filter's generator) has none of a list's methods (docs/tasks/0383)
            if (const auto kind = list->GetIteratorKind(); kind != IteratorKind::None)
            {
                if (kind == IteratorKind::Set)
                {
                    return FindIn(SetMethods, name);
                }
                return IsSetKind(kind) ? FindIn(DictViewMethods, name) : nullptr;
            }
            return list->IsTuple() || list->GetRangeInfo() ? FindIn(TupleMethods, name) : FindIn(ListMethods, name);
        }
        return nullptr;
    case ValueKind::Map:
        if (auto map = AsMap(self))
        {
            // An object (KeysOnly) has no dict methods, and one of the host language only its own
            const auto policy = map->GetAttrPolicy();
            if (policy == MapAttrPolicy::KeysOnly || policy == MapAttrPolicy::Host)
            {
                return nullptr;
            }
            const auto* method = FindIn(DictMethods, name);
            // A mappingproxy has the dict's reading methods alone (docs/tasks/0523)
            return method && method->isMutating && map->GetProxiedMapping() ? nullptr : method;
        }
        return nullptr;
    case ValueKind::Int:
    case ValueKind::BigInt:
    case ValueKind::Bool:
        return FindIn(IntMethods, name);
    case ValueKind::Double:
        return FindIn(FloatMethods, name);
    case ValueKind::KeyValuePair:
        return FindIn(PairMethods, name);
    default:
        return nullptr;
    }
}
} // namespace

bool IsMethodName(std::string_view name)
{
    // The parser asks for every attribute: the names of each length are a short sorted list, so
    // most attributes (a, b, name, ...) are ruled out by their length or a compare or two
    static constexpr std::size_t maxLength = 32;
    static const auto names = [] {
        std::array<std::vector<std::string_view>, maxLength + 1> result;
        auto add = [&result](const auto& table) {
            for (const auto& method : table)
            {
                result[std::min(method.name.size(), maxLength)].push_back(method.name);
            }
        };
        add(StrMethods);
        add(ListMethods);
        add(DictMethods);
        add(DictViewMethods);
        add(SetMethods);
        add(IntMethods);
        add(FloatMethods);
        // The data attributes take the same getattr path
        for (const auto attr : NumberDataAttributes)
        {
            result[std::min(attr.size(), maxLength)].push_back(attr);
        }
        constexpr std::string_view classAttribute = "__class__";
        result[classAttribute.size()].push_back(classAttribute);
        // The hierarchy of a class object (docs/tasks/0490)
        for (const std::string_view attr : { "__mro__", "__bases__", "mro" })
        {
            result[attr.size()].push_back(attr);
        }
        for (auto& sameLength : result)
        {
            std::sort(sameLength.begin(), sameLength.end());
        }
        return result;
    }();
    const auto& sameLength = names[std::min(name.size(), maxLength)];
    return std::binary_search(sameLength.begin(), sameLength.end(), name);
}

namespace
{
std::optional<InternalValue> NumberDataAttr(const InternalValue& self, std::string_view name)
{
    const auto kind = self.Kind();
    if (kind == ValueKind::Double)
    {
        if (name == "real")
        {
            return self;
        }
        if (name == "imag")
        {
            return InternalValue(0.0);
        }
        return std::nullopt;
    }
    if (kind == ValueKind::List)
    {
        // A dict view's `mapping` is Python's read-only mappingproxy of its dict (docs/tasks/0523)
        const auto list = name == "mapping" ? AsList(self) : std::nullopt;
        const auto* mapping = list ? list->GetViewMapping() : nullptr;
        return mapping ? std::optional<InternalValue>(CreateMappingProxy(*mapping)) : std::nullopt;
    }
    if (kind != ValueKind::Int && kind != ValueKind::BigInt && kind != ValueKind::Bool)
    {
        return std::nullopt;
    }
    if (name == "real" || name == "numerator")
    {
        if (const auto* flag = GetIf<bool>(&self))
        {
            return InternalValue(static_cast<int64_t>(*flag ? 1 : 0));
        }
        return self;
    }
    if (name == "imag")
    {
        return InternalValue(static_cast<int64_t>(0));
    }
    if (name == "denominator")
    {
        return InternalValue(static_cast<int64_t>(1));
    }
    return std::nullopt;
}
} // namespace

std::optional<InternalValue> GetNumberDataAttr(const InternalValue& self, std::string_view name, const RenderContext* context)
{
    auto attr = NumberDataAttr(self, name);
    if (attr && context && context->GetSandboxPolicy())
    {
        if (auto replacement = SandboxedNativeAttribute(context, self, std::string(name)))
        {
            return replacement;
        }
    }
    return attr;
}

std::optional<InternalValue> ClassAttribute(const InternalValue& obj, std::string_view name, const RenderContext* context)
{
    if (name != "__class__")
    {
        // The hierarchy of a class object
        if (name == "__mro__" || name == "__bases__" || name == "mro")
        {
            if (auto hierarchy = ClassObjectAttribute(obj, name))
            {
                if (context && context->GetSandboxPolicy())
                {
                    if (auto replacement = SandboxedNativeAttribute(context, obj, std::string(name)))
                    {
                        return replacement;
                    }
                }
                return hierarchy;
            }
        }
        return std::nullopt;
    }
    // A host object answers for itself; a map's own `__class__` key is the attribute of a map whose keys come first
    if (GetHostObject(obj))
    {
        return std::nullopt;
    }
    // The sandbox refuses it as Jinja2's does, by its name
    if (context && context->GetSandboxPolicy())
    {
        if (auto replacement = SandboxedNativeAttribute(context, obj, std::string(name)))
        {
            return replacement;
        }
    }
    return MakeClassObject(obj);
}

bool IsDictMethodName(std::string_view name)
{
    return FindIn(DictMethods, name) != nullptr;
}

const MethodInfo* FindMethod(const InternalValue& self, std::string_view name)
{
    return FindMethodByKind(self, name);
}

InternalValue MakeBoundMethod(const InternalValue& self, const MethodInfo& method)
{
    Callable result(Callable::GlobalFunc, BoundMethodCall{ self, method.invoke });
    // The name its repr prints (<built-in method upper of str object at 0x...>, docs/tasks/0368);
    // without the object, which a string has no identity for, so that it compares as before.
    // The method table's names are literals
    result.SetBoundMethod(nullptr, method.name.data()); // NOLINT(bugprone-suspicious-stringview-data-usage)
    result.SetAttributes(SharedValue<InternalValueMap>(InternalValueMap{ { "__self__", self } }));
    return result;
}

bool IsReadOnlyContainers(const RenderContext& context)
{
    return detail::IsReadOnlyDialect(context.GetDialect());
}

InternalValue UnsafeMethod(const InternalValue& obj, std::string_view name, const RenderContext& context)
{
    // ImmutableSandboxedEnvironment.getattr: unsafe_undefined, a SecurityError when used
    return MakeUnsafeUndefined(context, "access to attribute '" + std::string(name) + "' of '" + TypeName(obj) + "' object is unsafe.");
}

namespace
{
// FindMethod, but a method that changes its receiver is unsafe (`unsafe` set, null returned)
// where containers are read-only
const MethodInfo* FindSafeMethod(const InternalValue& obj, std::string_view name, const RenderContext* context, bool& unsafe)
{
    const auto* method = FindMethod(obj, name);
    unsafe = method != nullptr && method->isMutating && context != nullptr && IsReadOnlyContainers(*context);
    return unsafe ? nullptr : method;
}
} // namespace

std::optional<InternalValue> SandboxedSyntheticAttribute(RenderContext* context, const InternalValue& obj, const std::string& name)
{
    if (!context || !context->GetSandboxPolicy())
    {
        return std::nullopt;
    }
    const auto map = AsMap(obj);
    if ((map && (map->GetObjectClass() || map->IsNamespace())) || GetIf<Callable>(&obj))
    {
        return SandboxedNativeAttribute(context, obj, name);
    }
    // The data attributes of a list the engine reads itself: a groupby group's `grouper` and `list`, a range's
    // `start`, `stop` and `step` (docs/tasks/0425)
    if (const auto list = AsList(obj))
    {
        const auto* fields = list->GetFieldNames();
        const bool isRangeField = name == "start" || name == "stop" || name == "step";
        const bool isData = fields ? std::find(fields->begin(), fields->end(), name) != fields->end() : isRangeField && list->IsRange();
        return isData ? SandboxedNativeAttribute(context, obj, name) : std::nullopt;
    }
    return std::nullopt;
}

InternalValue GetAttr(const InternalValue& obj, const std::string& name, RenderContext* context)
{
    bool unsafe = false;
    const auto* method = FindSafeMethod(obj, name, context, unsafe);
    if (method || unsafe)
    {
        auto map = AsMap(obj);
        if (!map || map->GetAttrPolicy() == MapAttrPolicy::MethodsFirst || !map->HasValue(name))
        {
            if (unsafe)
            {
                return UnsafeMethod(obj, name, *context);
            }
            // A sandbox policy decides about the method too (IEngineSandboxPolicy::NativeAttribute)
            if (context && context->GetSandboxPolicy())
            {
                if (auto replacement = SandboxedNativeAttribute(context, obj, name))
                {
                    return std::move(*replacement);
                }
            }
            return MakeBoundMethod(obj, *method);
        }
    }
    if (auto attr = GetNumberDataAttr(obj, name, context))
    {
        return std::move(*attr);
    }
    if (auto cls = ClassAttribute(obj, name, context))
    {
        return std::move(*cls);
    }
    return Subscript(obj, name, context);
}

InternalValue GetItem(const InternalValue& obj, const InternalValue& key, RenderContext* context)
{
    auto result = Subscript(obj, key, context);
    // A character of Markup is Markup
    if (obj.IsMarkup() && IsStringValue(result) && IsStringValue(obj))
    {
        result.SetMarkup();
        return result;
    }
    if (result.IsUndefined() && IsStringValue(key))
    {
        bool unsafe = false;
        if (const auto* method = FindSafeMethod(obj, AsString(key), context, unsafe))
        {
            if (context && context->GetSandboxPolicy())
            {
                if (auto replacement = SandboxedNativeAttribute(context, obj, AsString(key)))
                {
                    return std::move(*replacement);
                }
            }
            return MakeBoundMethod(obj, *method);
        }
        if (unsafe)
        {
            return UnsafeMethod(obj, AsString(key), *context);
        }
        // A number has no items: Jinja2's getitem falls back to getattr, its data attributes (0374)
        if (auto attr = GetNumberDataAttr(obj, AsString(key), context))
        {
            return std::move(*attr);
        }
        if (auto cls = ClassAttribute(obj, AsString(key), context))
        {
            return std::move(*cls);
        }
    }
    return result;
}

bool IsMutatingName(std::string_view name)
{
    // Asked at each method call: the names that change a list, a dict or a set, in short lists by length, so most
    // names (items, get, upper, ...) are ruled out by their length or a compare or two
    static constexpr std::size_t maxLength = 32;
    static const auto names = [] {
        std::array<std::vector<std::string_view>, maxLength + 1> result;
        auto add = [&result](const auto& table) {
            for (const auto& method : table)
            {
                if (method.isMutating && method.name.size() <= maxLength)
                {
                    result[method.name.size()].push_back(method.name);
                }
            }
        };
        add(ListMethods);
        add(DictMethods);
        add(SetMethods);
        return result;
    }();
    if (name.size() > maxLength)
    {
        return false;
    }
    const auto& sameLength = names[name.size()];
    return std::find(sameLength.begin(), sameLength.end(), name) != sameLength.end();
}

void NoteContainerStore(const InternalValue& container, const InternalValue& item)
{
    const auto kind = item.Kind();
    // Any other value refers to objects only through the anchor of the container it was read
    // from (SetParentData): an undefined `loop.nope` keeps the loop's frame (docs/tasks/0444)
    const auto* object = detail::InternalValueAccess::Object(item);
    if (kind == ValueKind::List || kind == ValueKind::Map || kind == ValueKind::Callable || kind == ValueKind::KeyValuePair || (object && object->IsTraversable()))
    {
        CycleCollector::NoteStore(container);
    }
}

void StoreItem(const InternalValue& container, const InternalValue& key, InternalValue value)
{
    if (auto list = AsList(container))
    {
        auto* items = list->GetMutableItems();
        const auto* idxVal = GetIf<int64_t>(&key);
        if (!items || !idxVal)
        {
            return;
        }
        auto idx = *idxVal < 0 ? *idxVal + static_cast<int64_t>(items->size()) : *idxVal;
        if (idx >= 0 && idx < static_cast<int64_t>(items->size()))
        {
            (*items)[static_cast<size_t>(idx)] = std::move(value);
        }
    }
    else if (auto map = AsMap(container))
    {
        auto* items = map->GetMutableItems();
        if (items)
        {
            items->Set(key, std::move(value));
        }
    }
}

bool StoreIntoDict(InternalValue& slot, std::string_view key, InternalValue& value)
{
    if (slot.Kind() != ValueKind::Map || Apply<visitors::PythonTypeNameGetter>(slot) != std::string_view("dict"))
    {
        return false;
    }
    if (!IsMutable(slot))
    {
        slot = MakeMutable(slot);
    }
    const auto map = AsMap(slot);
    auto* items = map ? map->GetMutableItems() : nullptr;
    if (!items)
    {
        return false;
    }
    const InternalValue keyValue{ std::string(key) };
    const auto old = items->Find(keyValue);
    if (old == items->end())
    {
        CheckSequenceSize(uint64_t{ items->size() } + 1, "a dict");
    }
    // The store may close a reference cycle, and what it replaces may be one an earlier call of a module made
    NoteContainerStore(slot, value);
    if (old != items->end() && CycleCollector::InModuleCall())
    {
        CycleCollector::NoteDropped(old->second);
    }
    items->Set(keyValue, std::move(value));
    return true;
}

bool IsContainer(const InternalValue& value)
{
    return value.Kind() == ValueKind::List || value.Kind() == ValueKind::Map;
}

namespace
{
// The key a KeyError keeps past the render, owned: None, a bool, a number or a string (a copy, never a view of the
// template's or the host's text). Nothing for another key: a tuple's items, a callable or a host value may be lent
// by the render
std::shared_ptr<const Value> OwnedKey(const InternalValue& key)
{
    switch (key.Kind())
    {
    case ValueKind::None:
    case ValueKind::Bool:
    case ValueKind::Int:
    case ValueKind::Double:
    case ValueKind::BigInt:
        return std::make_shared<const Value>(IntValue2Value(key));
    case ValueKind::String:
        if (const auto text = AsStringView<char>(key))
        {
            return std::make_shared<const Value>(key.IsMarkup() ? Value(Markup(*text)) : Value(std::string(*text)));
        }
        if (const auto text = AsStringView<wchar_t>(key))
        {
            return std::make_shared<const Value>(key.IsMarkup() ? Value(WMarkup(*text)) : Value(std::wstring(*text)));
        }
        return nullptr;
    default:
        return nullptr;
    }
}
} // namespace

void ThrowKeyError(const InternalValue& key)
{
    std::string spelling;
    Apply<visitors::ValueRenderer<char>>(key, spelling, true);
    throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::KeyError, "KeyError: " + spelling, OwnedKey(key));
}

bool IsMutable(const InternalValue& value)
{
    if (auto list = AsList(value))
    {
        return list->HasMutableItems();
    }
    if (auto map = AsMap(value))
    {
        // A host object changes through its own methods (`x.append` is its attribute): the
        // engine never copies it to change the copy
        return map->IsHost() || map->GetMutableItems() != nullptr;
    }
    return false;
}

InternalValue MakeMutable(const InternalValue& value) // NOLINT(readability-function-cognitive-complexity): score 32, kept whole (task 0600)
{
    if (IsMutable(value))
    {
        return value;
    }
    bool extendLifetime = value.ShouldExtendLifetime();
    if (auto list = AsList(value))
    {
        // Tuples and ranges are never changed in place: only their read-only methods exist. Nor are a dict's views,
        // which have no list methods: a copy would take a mutating call the view refuses (docs/tasks/0523)
        if (list->IsTuple() || list->GetRangeInfo() || list->GetViewMapping())
        {
            return value;
        }
        auto items = list->ToValueList();
        if (extendLifetime)
        {
            const auto* accessor = list->GetAccessor();
            const auto anchor = accessor ? accessor->LifetimeAnchor(value) : value;
            for (auto& item : items)
            {
                item.SetParentData(anchor);
            }
        }
        InternalValue copy(ListAdapter::CreateAdapter(std::move(items)));
        // The host's list becomes the copy for every name of it in the render (docs/tasks/0049)
        const auto* accessor = list->GetAccessor();
        return accessor && accessor->AdoptCopy(value, copy) ? value : copy;
    }
    // Nor is a mappingproxy, which has only the dict's reading methods (docs/tasks/0523)
    if (auto map = AsMap(value); map && map->GetProxiedMapping())
    {
        return value;
    }
    // Nor an object that keeps its attributes as a map (loop, cycler, joiner): a copy would be a dict that
    // takes the dict methods the object lacks (docs/tasks/0425)
    if (auto map = AsMap(value); map && map->GetObjectClass())
    {
        return value;
    }
    if (auto map = AsMap(value))
    {
        TemplateDict items;
        const auto* mapAccessor = map->GetAccessor();
        const auto anchor = extendLifetime && mapAccessor ? mapAccessor->LifetimeAnchor(value) : value;
        for (auto& [key, item] : map->GetEntries())
        {
            if (extendLifetime)
            {
                item.SetParentData(anchor);
            }
            items.Set(key, std::move(item));
        }
        InternalValue copy(CreateMapAdapter(std::move(items)));
        const auto* accessor = map->GetAccessor();
        return accessor && accessor->AdoptCopy(value, copy) ? value : copy;
    }
    return value;
}

void ThrowNoAttribute(const InternalValue& obj, const std::string& name)
{
    // Jinja2's getattr gives an Undefined for the missing attribute, which raises UndefinedError when called, under
    // every undefined policy (docs/tasks/0595)
    if (const auto* callable = name == "super" ? GetIf<Callable>(&obj) : nullptr)
    {
        if (const auto block = BlockReferenceAttribute(*callable, "name"); !block.IsUndefined())
        {
            throw UndefinedError(NoParentBlock(AsString(block)));
        }
    }
    throw UndefinedError("'" + ObjectTypeRepr(obj) + "' has no attribute '" + name + "'");
}

} // namespace methods

bool AllInDictView(const ListRef& items, const ListRef& view)
{
    const methods::DictViewLookup lookup(view);
    return std::all_of(items.begin(), items.end(), [&lookup](const InternalValue& item) { return lookup.Contains(item); });
}

InternalValue SetDifference(const ListRef& left, const ListRef& right)
{
    // set(left), then the discard of each of right's items, as Python's dict views do
    InternalDict kept;
    for (const auto& item : left)
    {
        const char* unhashable = nullptr;
        auto token = MakeDictKey(item, &unhashable);
        if (!token)
        {
            ThrowUnhashable(unhashable);
        }
        if (kept.try_emplace(std::move(*token), item).second)
        {
            CheckSequenceSize(uint64_t{ kept.size() }, "a set");
        }
    }
    for (const auto& item : right)
    {
        const char* unhashable = nullptr;
        const auto token = MakeDictKey(item, &unhashable);
        if (!token)
        {
            ThrowUnhashable(unhashable);
        }
        kept.erase(*token);
    }
    InternalValueList result;
    ReserveHint(result, kept.size());
    for (auto& entry : kept)
    {
        result.push_back(std::move(entry.second));
    }
    return ListAdapter::CreateIterator(std::move(result), IteratorKind::Set);
}
} // namespace v2
} // namespace jinja2
