#include "yaml.h"

#include <jinja2cpp/big_int.h>

#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <limits>
#include <locale>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2::cli
{
namespace
{

struct YamlError
{
    std::string message;
    YAML::Mark mark = YAML::Mark::null_mark();
};

bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

bool IsHex(char c)
{
    return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

int DigitValue(char c)
{
    if (IsDigit(c))
    {
        return c - '0';
    }
    return (c >= 'a' && c <= 'f' ? c - 'a' : c - 'A') + 10;
}

// True when every character of text[from..] satisfies the predicate and there is at least one
template<typename Pred>
bool AllOf(std::string_view text, std::size_t from, Pred pred, bool needOne = true)
{
    if (needOne && from >= text.size())
    {
        return false;
    }
    for (std::size_t i = from; i < text.size(); ++i)
    {
        if (!pred(text[i]))
        {
            return false;
        }
    }
    return true;
}

bool IsOneOf(std::string_view text, std::initializer_list<std::string_view> words)
{
    for (const auto word : words)
    {
        if (text == word)
        {
            return true;
        }
    }
    return false;
}

// A sexagesimal tail: one or more `:` followed by one or two digits, the first of which is 0-5 when there are two
bool IsSexagesimalTail(std::string_view text)
{
    std::size_t i = 0;
    if (text.empty())
    {
        return false;
    }
    while (i < text.size())
    {
        if (text[i] != ':')
        {
            return false;
        }
        ++i;
        std::size_t digits = 0;
        const std::size_t start = i;
        while (i < text.size() && IsDigit(text[i]))
        {
            ++i;
            ++digits;
        }
        if (digits == 0 || digits > 2 || (digits == 2 && text[start] > '5'))
        {
            return false;
        }
    }
    return true;
}

std::string StripUnderscores(std::string_view text)
{
    std::string out;
    for (const char c : text)
    {
        if (c != '_')
        {
            out.push_back(c);
        }
    }
    return out;
}

double ParseDouble(const std::string& text)
{
    std::istringstream stream(text);
    stream.imbue(std::locale::classic());
    double value = 0;
    stream >> value;
    if (stream.fail() && std::fabs(value) >= std::numeric_limits<double>::max())
    {
        // Out of range: the stream leaves the largest double, Python's float() gives infinity
        return std::numeric_limits<double>::infinity();
    }
    return value;
}

// The scalar of a plain (unquoted) YAML 1.1 node, as PyYAML's safe_load resolves it
// An integer beyond 64 bits, kept exact as the JSON reader keeps it (docs/tasks/0714)
tools::ExactJson BigScalar(const std::string& text, const std::string& digits, int base, bool negative)
{
    // Python's int() stops at 4300 decimal digits. The same width bounds the other bases: the conversion is
    // quadratic, an alias repeats it, and Python cannot print a wider number either
    const double bitsPerDigit = std::log2(static_cast<double>(base));
    const std::size_t significant = digits.size() - std::min(digits.find_first_not_of('0'), digits.size());
    if (static_cast<double>(significant) * bitsPerDigit > static_cast<double>(kYamlMaxDecimalDigits) * std::log2(10.0))
    {
        throw YamlError{ "the integer '" + text.substr(0, 40) + "...' is wider than " + std::to_string(kYamlMaxDecimalDigits) + " decimal digits", YAML::Mark::null_mark() };
    }
    return tools::BigInteger(BigInt::FromDigits(digits, base, negative).ToString());
}

tools::ExactJson ResolvePlain(const std::string& text)
{
    using Json = tools::ExactJson;
    if (text.empty() || IsOneOf(text, { "~", "null", "Null", "NULL" }))
    {
        return Json(nullptr);
    }
    if (IsOneOf(text, { "yes", "Yes", "YES", "true", "True", "TRUE", "on", "On", "ON" }))
    {
        return Json(true);
    }
    if (IsOneOf(text, { "no", "No", "NO", "false", "False", "FALSE", "off", "Off", "OFF" }))
    {
        return Json(false);
    }

    std::string_view body = text;
    bool negative = false;
    bool signedNumber = false;
    if (body.front() == '-' || body.front() == '+')
    {
        negative = body.front() == '-';
        signedNumber = true;
        body.remove_prefix(1);
    }
    if (body.empty())
    {
        return Json(text);
    }

    // Floats (PyYAML tries them before ints): `1.5`, `.5`, `1_0.`, `1:30.5`, `.inf`, `.nan`; an exponent needs a sign
    const auto isFloatBody = [&]() {
        std::size_t i = 0;
        const auto digitsOrUnderscore = [&](std::size_t from) {
            while (from < body.size() && (IsDigit(body[from]) || body[from] == '_'))
            {
                ++from;
            }
            return from;
        };
        const auto exponent = [&](std::size_t from) -> std::ptrdiff_t {
            if (from == body.size())
            {
                return static_cast<std::ptrdiff_t>(from);
            }
            if ((body[from] != 'e' && body[from] != 'E') || from + 2 >= body.size() + 0 || (body[from + 1] != '-' && body[from + 1] != '+'))
            {
                return -1;
            }
            std::size_t j = from + 2;
            if (j >= body.size() || !AllOf(body, j, IsDigit))
            {
                return -1;
            }
            return static_cast<std::ptrdiff_t>(body.size());
        };
        if (IsDigit(body[0]))
        {
            i = digitsOrUnderscore(0);
            if (i < body.size() && body[i] == '.')
            {
                i = digitsOrUnderscore(i + 1);
                return exponent(i) >= 0;
            }
            // `1:30.5`
            std::size_t colon = i;
            if (colon < body.size() && body[colon] == ':')
            {
                std::size_t dot = body.find('.', colon);
                if (dot != std::string_view::npos && IsSexagesimalTail(body.substr(colon, dot - colon)))
                {
                    return AllOf(body, dot + 1, [](char c) { return IsDigit(c) || c == '_'; }, false);
                }
            }
            return false;
        }
        if (body[0] == '.')
        {
            if (body == ".inf" || body == ".Inf" || body == ".INF")
            {
                return true;
            }
            if (!signedNumber && (body == ".nan" || body == ".NaN" || body == ".NAN"))
            {
                return true;
            }
            if (body.size() > 1 && IsDigit(body[1]) && !signedNumber)
            {
                i = digitsOrUnderscore(1);
                return exponent(i) >= 0;
            }
        }
        return false;
    };
    if (isFloatBody())
    {
        if (body == ".inf" || body == ".Inf" || body == ".INF")
        {
            return Json(negative ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity());
        }
        if (body == ".nan" || body == ".NaN" || body == ".NAN")
        {
            return Json(std::numeric_limits<double>::quiet_NaN());
        }
        const std::string clean = StripUnderscores(body);
        double value = 0;
        const std::size_t colon = clean.find(':');
        if (colon != std::string::npos)
        {
            // Base 60: the digits are weighed by 60^k, the last one may have a fraction
            std::size_t start = 0;
            while (true)
            {
                const std::size_t next = clean.find(':', start);
                value = value * 60 + ParseDouble(clean.substr(start, next == std::string::npos ? std::string::npos : next - start));
                if (next == std::string::npos)
                {
                    break;
                }
                start = next + 1;
            }
        }
        else
        {
            value = ParseDouble(clean);
        }
        return Json(negative ? -value : value);
    }

    // Ints: binary, octal, decimal, hex, base 60
    unsigned base = 0;
    std::string_view digits;
    if (body.size() > 2 && body[0] == '0' && body[1] == 'b' && AllOf(body, 2, [](char c) { return c == '0' || c == '1' || c == '_'; }))
    {
        base = 2;
        digits = body.substr(2);
    }
    else if (body.size() > 2 && body[0] == '0' && body[1] == 'x' && AllOf(body, 2, [](char c) { return IsHex(c) || c == '_'; }))
    {
        base = 16;
        digits = body.substr(2);
    }
    else if (body.size() > 1 && body[0] == '0' && AllOf(body, 1, [](char c) { return (c >= '0' && c <= '7') || c == '_'; }))
    {
        base = 8;
        digits = body.substr(1);
    }
    else if (body == "0" || (body[0] >= '1' && body[0] <= '9' && AllOf(body, 1, [](char c) { return IsDigit(c) || c == '_'; }, false)))
    {
        base = 10;
        digits = body;
    }
    else if (body[0] >= '1' && body[0] <= '9')
    {
        std::size_t i = 1;
        while (i < body.size() && (IsDigit(body[i]) || body[i] == '_'))
        {
            ++i;
        }
        if (i < body.size() && IsSexagesimalTail(body.substr(i)))
        {
            base = 60;
            digits = body;
        }
    }
    if (base == 0)
    {
        return Json(text);
    }
    if ((base == 2 || base == 16) && StripUnderscores(digits).empty())
    {
        // `0b_`, `0x_`: PyYAML matches the pattern and then int('') raises
        throw YamlError{ "the integer '" + text + "' has no digits", YAML::Mark::null_mark() };
    }

    std::uint64_t value = 0;
    long double approx = 0;
    bool overflow = false;
    const auto push = [&](std::uint64_t unit, unsigned radix) {
        approx = approx * radix + static_cast<long double>(unit);
        if (value > (std::numeric_limits<std::uint64_t>::max() - unit) / radix)
        {
            overflow = true;
        }
        else
        {
            value = value * radix + unit;
        }
    };
    if (base == 60)
    {
        std::string clean = StripUnderscores(digits);
        std::size_t start = 0;
        while (true)
        {
            const std::size_t next = clean.find(':', start);
            std::uint64_t part = 0;
            long double partApprox = 0;
            bool partBig = false;
            for (std::size_t i = start; i < (next == std::string::npos ? clean.size() : next); ++i)
            {
                partApprox = partApprox * 10 + static_cast<long double>(clean[i] - '0');
                if (!partBig)
                {
                    const auto digit = static_cast<std::uint64_t>(clean[i] - '0');
                    // Past 64 bits the part has no exact integer; below that push() decides
                    partBig = part > (std::numeric_limits<std::uint64_t>::max() - digit) / 10;
                    part = partBig ? part : part * 10 + digit;
                }
            }
            if (partBig)
            {
                // Too large for an integer here: the value is a double
                overflow = true;
                approx = (start != 0 ? approx * 60 : 0) + partApprox;
            }
            else if (start != 0)
            {
                push(part, 60);
            }
            else
            {
                value = part;
                approx = static_cast<long double>(part);
            }
            if (next == std::string::npos)
            {
                break;
            }
            start = next + 1;
        }
    }
    else
    {
        for (const char c : digits)
        {
            if (c != '_')
            {
                push(static_cast<std::uint64_t>(DigitValue(c)), base);
            }
        }
    }
    if (overflow || (negative && value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + 1))
    {
        // A sexagesimal number this large has no exact reading here: it is a double
        if (base == 60)
        {
            return Json(negative ? -static_cast<double>(approx) : static_cast<double>(approx));
        }
        return BigScalar(text, StripUnderscores(digits), static_cast<int>(base), negative);
    }
    if (negative)
    {
        return Json(value == static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + 1 ? std::numeric_limits<std::int64_t>::min() : -static_cast<std::int64_t>(value));
    }
    if (value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
    {
        return Json(value);
    }
    return Json(static_cast<std::int64_t>(value));
}

class Converter
{
public:
    tools::ExactJson Convert(const YAML::Node& node, std::size_t depth)
    {
        using Json = tools::ExactJson;
        if (++m_nodes > kYamlMaxNodes)
        {
            Fail("the document expands to more than " + std::to_string(kYamlMaxNodes) + " nodes (aliases and merge keys count at each use)", node);
        }
        if (depth > kYamlMaxDepth)
        {
            Fail("the document is nested deeper than " + std::to_string(kYamlMaxDepth) + " levels (or an anchor contains itself)", node);
        }
        switch (node.Type())
        {
        case YAML::NodeType::Null:
            return Json(nullptr);
        case YAML::NodeType::Scalar:
            return Scalar(node);
        case YAML::NodeType::Sequence:
        {
            CheckTag(node, false);
            Json array = Json::array();
            for (const YAML::Node& item : node)
            {
                array.push_back(Convert(item, depth + 1));
            }
            return array;
        }
        case YAML::NodeType::Map:
        {
            CheckTag(node, false);
            std::vector<std::pair<std::string, YAML::Node>> entries;
            std::map<std::string, std::size_t> index;
            Collect(node, entries, index, 0);
            // The keys are unique already (Put): append, instead of the linear search of object[key]
            Json object = Json::object();
            auto& members = object.get_ref<Json::object_t&>();
            members.reserve(entries.size());
            for (const auto& [key, value] : entries)
            {
                members.emplace_back(key, Convert(value, depth + 1));
            }
            return object;
        }
        default:
            Fail("an undefined node", node);
        }
    }

private:
    [[noreturn]] static void Fail(const std::string& message, const YAML::Node& node)
    {
        throw YamlError{ message, node.Mark() };
    }

    void ChargeBytes(std::size_t count, const YAML::Node& node)
    {
        m_bytes += count;
        if (m_bytes > kYamlMaxExpandedBytes)
        {
            Fail("the document expands to more than " + std::to_string(kYamlMaxExpandedBytes) + " bytes of text (aliases count at each use)", node);
        }
    }

    // Only the default tags: a plain or quoted scalar, and !!str; PyYAML's safe_load rejects the other tags it has no constructor for
    static void CheckTag(const YAML::Node& node, bool scalar)
    {
        const std::string& tag = node.Tag();
        if (tag.empty() || tag == "?" || tag == "!")
        {
            return;
        }
        if (scalar && tag == "tag:yaml.org,2002:str")
        {
            return;
        }
        if (!scalar && (tag == "tag:yaml.org,2002:map" || tag == "tag:yaml.org,2002:seq"))
        {
            return;
        }
        Fail("the tag '" + tag + "' is not supported", node);
    }

    tools::ExactJson Scalar(const YAML::Node& node)
    {
        CheckTag(node, true);
        const std::string& text = node.Scalar();
        ChargeBytes(text.size(), node);
        // yaml-cpp marks a quoted scalar with the tag "!", an explicit !!str with its full name: both are strings
        if (node.Tag() == "!" || node.Tag() == "tag:yaml.org,2002:str")
        {
            return tools::ExactJson(text);
        }
        try
        {
            return ResolvePlain(text);
        }
        catch (const YamlError& e)
        {
            Fail(e.message, node);
        }
    }

    // The entries of a mapping with the `<<` merge keys applied as PyYAML does: merged entries first (the
    // earlier map of a sequence wins over the later), then the mapping's own, a repeated key keeps its first place and its last value
    void Collect(const YAML::Node& map, std::vector<std::pair<std::string, YAML::Node>>& entries, std::map<std::string, std::size_t>& index, std::size_t depth)
    {
        if (depth > kYamlMaxDepth)
        {
            Fail("merge keys are nested deeper than " + std::to_string(kYamlMaxDepth) + " levels", map);
        }
        std::vector<YAML::Node> own;
        for (const auto& pair : map)
        {
            if (++m_nodes > kYamlMaxNodes)
            {
                Fail("the document expands to more than " + std::to_string(kYamlMaxNodes) + " nodes (aliases and merge keys count at each use)", map);
            }
            if (IsMergeKey(pair.first))
            {
                const YAML::Node& source = pair.second;
                if (source.IsMap())
                {
                    Collect(source, entries, index, depth + 1);
                }
                else if (source.IsSequence())
                {
                    std::vector<YAML::Node> maps(source.begin(), source.end());
                    for (auto it = maps.rbegin(); it != maps.rend(); ++it)
                    {
                        if (!it->IsMap())
                        {
                            Fail("a merge key needs a mapping or a list of mappings", *it);
                        }
                        Collect(*it, entries, index, depth + 1);
                    }
                }
                else
                {
                    Fail("a merge key needs a mapping or a list of mappings", source);
                }
            }
            else
            {
                own.push_back(pair.first);
                own.push_back(pair.second);
            }
        }
        for (std::size_t i = 0; i < own.size(); i += 2)
        {
            ChargeBytes(own[i].IsScalar() ? own[i].Scalar().size() : 0, own[i]);
            Put(entries, index, KeyOf(own[i]), own[i + 1]);
        }
    }

    static void Put(std::vector<std::pair<std::string, YAML::Node>>& entries, std::map<std::string, std::size_t>& index, std::string key, const YAML::Node& value)
    {
        const auto found = index.find(key);
        if (found != index.end())
        {
            // reset() points the entry at the value; `=` would write into the node, which an anchor shares
            entries[found->second].second.reset(value);
            return;
        }
        index.emplace(key, entries.size());
        entries.emplace_back(std::move(key), value);
    }

    static bool IsMergeKey(const YAML::Node& key)
    {
        return key.IsScalar() && key.Tag() == "?" && key.Scalar() == "<<";
    }

    // JSON keys are strings: a number or a boolean key is its text, as `yq -o=json` writes it
    static std::string KeyOf(const YAML::Node& key)
    {
        if (key.IsNull())
        {
            return "null";
        }
        if (!key.IsScalar())
        {
            Fail("a mapping key must be a scalar", key);
        }
        CheckTag(key, true);
        return key.Scalar();
    }

    std::size_t m_nodes = 0;
    std::size_t m_bytes = 0;
};

} // namespace

namespace
{

// Well-formed UTF-8, as the JSON reader requires
bool IsValidUtf8(const std::string& text)
{
    std::size_t i = 0;
    while (i < text.size())
    {
        const auto c = static_cast<unsigned char>(text[i]);
        std::size_t extra = 0;
        if (c < 0x80)
        {
            ++i;
            continue;
        }
        if (c >= 0xC2 && c <= 0xDF)
        {
            extra = 1;
        }
        else if (c >= 0xE0 && c <= 0xEF)
        {
            extra = 2;
        }
        else if (c >= 0xF0 && c <= 0xF4)
        {
            extra = 3;
        }
        else
        {
            return false;
        }
        if (i + extra >= text.size())
        {
            return false;
        }
        for (std::size_t k = 1; k <= extra; ++k)
        {
            if ((static_cast<unsigned char>(text[i + k]) & 0xC0) != 0x80)
            {
                return false;
            }
        }
        const auto second = static_cast<unsigned char>(text[i + 1]);
        if ((c == 0xE0 && second < 0xA0) || (c == 0xED && second > 0x9F) || (c == 0xF0 && second < 0x90) || (c == 0xF4 && second > 0x8F))
        {
            return false;
        }
        i += extra + 1;
    }
    return true;
}

} // namespace

std::optional<tools::ExactJson> ParseYaml(const std::string& text, std::string& error)
{
    if (text.size() > kYamlMaxBytes)
    {
        error = "the file is larger than " + std::to_string(kYamlMaxBytes) + " bytes";
        return std::nullopt;
    }
    if (!IsValidUtf8(text) || text.find('\0') != std::string::npos)
    {
        error = "the file is not valid UTF-8 text";
        return std::nullopt;
    }
    try
    {
        const std::vector<YAML::Node> documents = YAML::LoadAll(text);
        if (documents.size() > 1)
        {
            error = "the file has more than one YAML document";
            return std::nullopt;
        }
        if (documents.empty())
        {
            return tools::ExactJson(nullptr);
        }
        Converter converter;
        return converter.Convert(documents.front(), 0);
    }
    catch (const YamlError& e)
    {
        error = e.message;
        if (!e.mark.is_null())
        {
            error = "line " + std::to_string(e.mark.line + 1) + ", column " + std::to_string(e.mark.column + 1) + ": " + error;
        }
        return std::nullopt;
    }
    catch (const YAML::Exception& e)
    {
        // yaml-cpp's own message starts with "yaml-cpp: error at line N, column M: "
        error = e.what();
        constexpr std::string_view prefix = "yaml-cpp: ";
        if (error.rfind(prefix, 0) == 0)
        {
            error.erase(0, prefix.size());
        }
        // yaml-cpp stops at a nesting depth of its own (about 250 levels of flow collections) with a bare "bad file"
        constexpr std::string_view bareDepthError = ": bad file";
        if (error.size() >= bareDepthError.size() && error.compare(error.size() - bareDepthError.size(), bareDepthError.size(), bareDepthError) == 0)
        {
            error.erase(error.size() - bareDepthError.size() + 2);
            error += "the document is nested deeper than " + std::to_string(kYamlMaxDepth) + " levels";
        }
        return std::nullopt;
    }
    catch (const std::exception& e)
    {
        error = std::string("cannot read the YAML document: ") + e.what();
        return std::nullopt;
    }
}

} // namespace jinja2::cli
