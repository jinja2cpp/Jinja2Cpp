// The property of AutoescapeMode::Prompt (docs/tasks/0358, docs/cpp-only-filters.md): data that the template does not
// trust never puts a special token in the output. Shared by the fuzz target fuzz_prompt_escape.cpp and the fixed-seed
// sample in test/filters_test.cpp.
//
// The input bytes choose a template from a grammar of the constructs that compose escaped values (output, `~`, `+`,
// format, `%`, join, macros, set blocks, loops, the escaping and HTML filters, filters that keep Markup, the str
// methods of Markup that cut or change case) and the data strings. The specials begin and end with private-use code
// points U+E000-U+E007, which the template source never contains, and may have ASCII letters inside; the tags are
// `document` and `task`, whose `<` the template text never writes; the separator is U+E00F, which neither the template
// nor the data contains. So every special or tag in the output comes from the data (the guarantee leaves out one that
// begins and ends in trusted text), and the template cannot name the separator to remove it. Left out of the grammar
// are the ways a template author trusts or edits escaped text on purpose (`safe`, `{% autoescape false %}`,
// `neutralize` with arguments, slicing, `reverse` and `replace` of Markup), which the guarantee leaves to the author.
// Data letters include `ſ` and the Kelvin sign, whose case maps to ASCII `S` and `k`.
#ifndef JINJA2CPP_FUZZ_PROMPT_ESCAPE_CASE_H
#define JINJA2CPP_FUZZ_PROMPT_ESCAPE_CASE_H

#include <jinja2cpp/prompt.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2_fuzz
{

// One generated template, its data and the specials it must not let through
struct PromptEscapeCase
{
    std::string source; // UTF-8, without private-use code points
    jinja2::ValuesMap params;
    std::vector<std::string> specials;
};

// The outcome of rendering a case in one width
enum class PromptEscapeResult
{
    Clean,       // rendered; no special in the output
    NotRendered, // the template or its render failed, which the grammar allows (`+` of a list and a string)
    Leaked,      // a special in the output: the property fails
};

namespace detail
{
class ByteReader
{
public:
    ByteReader(const std::uint8_t* data, std::size_t size)
        : m_data(data)
        , m_size(size)
    {
    }

    // The next byte; zeros once the input ends, so every input is a case
    std::uint8_t Next() { return m_pos < m_size ? m_data[m_pos++] : 0; }
    std::size_t Pick(std::size_t count) { return count == 0 ? 0 : Next() % count; }
    [[nodiscard]] bool Done() const { return m_pos >= m_size; }

private:
    const std::uint8_t* m_data;
    std::size_t m_size;
    std::size_t m_pos = 0;
};

// U+E000 + index in UTF-8
inline std::string PrivateUse(unsigned index)
{
    const unsigned cp = 0xE000U + index;
    std::string result;
    result.push_back(static_cast<char>(0xE0U | (cp >> 12U)));
    result.push_back(static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU)));
    result.push_back(static_cast<char>(0x80U | (cp & 0x3FU)));
    return result;
}

// The number of code points of UTF-8 text, and the byte offset of the code point at `index`
inline std::size_t CodePoints(const std::string& text)
{
    std::size_t count = 0;
    for (const char byte : text)
    {
        count += (static_cast<unsigned char>(byte) & 0xC0U) == 0x80U ? 0 : 1;
    }
    return count;
}

inline std::size_t CodePointOffset(const std::string& text, std::size_t index)
{
    std::size_t pos = 0;
    for (std::size_t count = 0; pos < text.size(); ++pos)
    {
        if ((static_cast<unsigned char>(text[pos]) & 0xC0U) != 0x80U && count++ == index)
        {
            break;
        }
    }
    return pos;
}

inline std::string AsciiLower(std::string text)
{
    for (auto& byte : text)
    {
        if (byte >= 'A' && byte <= 'Z')
        {
            byte = static_cast<char>(byte - 'A' + 'a');
        }
    }
    return text;
}

// A special, or `<tag` or `</tag` followed by a tag boundary, ASCII case ignored, as the escaper matches them
inline bool HasPattern(const std::string& text, const std::vector<std::string>& specials, const std::vector<std::string>& tags, const std::string& separator)
{
    const auto lower = AsciiLower(text);
    for (const auto& special : specials)
    {
        if (lower.find(AsciiLower(special)) != std::string::npos)
        {
            return true;
        }
    }
    for (const auto& tag : tags)
    {
        for (const auto& opening : { "<" + tag, "</" + tag })
        {
            for (auto pos = lower.find(opening); pos != std::string::npos; pos = lower.find(opening, pos + 1))
            {
                const auto end = pos + opening.size();
                if (end == lower.size() || std::string_view(">/ \t\r\n").find(lower[end]) != std::string_view::npos || lower.compare(end, separator.size(), separator) == 0)
                {
                    return true;
                }
            }
        }
    }
    return false;
}

// Text of the template: printable ASCII without what starts a tag or ends a literal, so no private-use code point
// and nothing that changes the template's structure. No `<` either: `<{{ x }}` with `x = "task>"` is a tag the
// template writes around a value, which the escaper cannot see (docs/cpp-only-filters.md, "Guarantee")
inline std::string SourceText(ByteReader& in, std::size_t maxLength)
{
    static const char alphabet[] = "ab (>|/[]_-\n.x";
    std::string result;
    const std::size_t length = in.Pick(maxLength + 1);
    for (std::size_t idx = 0; idx < length; ++idx)
    {
        result.push_back(alphabet[in.Pick(sizeof(alphabet) - 1)]);
    }
    return result;
}

inline std::string Literal(ByteReader& in)
{
    return "'" + SourceText(in, 4) + "'";
}

class Generator
{
public:
    explicit Generator(ByteReader& in)
        : m_in(in)
    {
    }

    // Every input byte is read in the order the text is written, in statements of their own: the operands of an
    // overloaded + are unsequenced, and GCC and Clang read them in opposite orders, so one input made two templates
    // (docs/tasks/0636)
    std::string Expression(int depth)
    {
        static const char* const variables[] = { "d0", "d1", "d2", "d3", "l[0]", "l[1]", "l|join", "m.k" };
        if (depth <= 0)
        {
            return m_in.Pick(3) == 0 ? Literal(m_in) : variables[m_in.Pick(8)];
        }
        const auto inner = [this, depth] { return Expression(depth - 1); };
        // A str method's receiver, escaped or not: a plain string calls str's method and is escaped on output
        const auto receiver = [this, &inner] {
            std::string text = "(" + inner();
            text += m_in.Pick(2) == 0 ? ")" : ")|e";
            return "(" + text + ")";
        };
        // An argument from the data, so that it can hold the specials' code points and letters
        const auto argument = [this] { return "a" + std::to_string(m_in.Pick(3)); };
        std::string result;
        switch (m_in.Pick(32))
        {
        case 0:
            return Literal(m_in);
        case 1:
            result = "(" + inner();
            result += " ~ " + inner() + ")";
            return result;
        case 2:
            result = "(" + inner();
            result += " ~ " + inner();
            result += " ~ " + inner() + ")";
            return result;
        case 3:
            result = "(" + inner();
            result += " + " + inner() + ")";
            return result;
        case 4:
            return "(" + inner() + ")|e";
        case 5:
            return "(" + inner() + ")|forceescape";
        case 6:
            return "(" + inner() + ")|neutralize";
        case 7:
            result = "(" + inner() + ")|";
            result += m_in.Pick(2) == 0 ? "upper" : "lower";
            return result;
        case 8:
            result = "(" + inner() + ")|";
            result += m_in.Pick(2) == 0 ? "trim" : "title";
            return result;
        case 9:
            return "(" + inner() + ")|center(9)";
        case 10:
            result = "(" + inner() + ")|truncate(";
            result += std::to_string(3 + m_in.Pick(6)) + ", true, ";
            result += Literal(m_in) + ", 0)";
            return result;
        case 11:
            result = "'{}" + SourceText(m_in, 2) + "{}'.format(";
            result += inner() + ", ";
            result += inner() + ")";
            return result;
        case 12:
            result = "'%s" + SourceText(m_in, 2) + "%.2s'|format(";
            result += inner() + ", ";
            result += inner() + ")";
            return result;
        case 13:
            result = "('%s|%s' % (" + inner() + ", ";
            result += inner() + "))";
            return result;
        case 14:
            result = "[" + inner() + ", ";
            result += inner() + "]|join(";
            result += Literal(m_in) + ")";
            return result;
        case 15:
            result = Literal(m_in) + ".join([";
            result += inner() + ", ";
            result += inner() + "])";
            return result;
        case 16:
            return "(" + inner() + ")|tojson";
        case 17:
            return "(" + inner() + ")|urlize";
        case 18:
            return "{'k': " + inner() + "}|xmlattr";
        case 19:
            return "(" + inner() + ")|fence";
        case 20:
            result = "(" + inner() + " if d";
            result += std::to_string(m_in.Pick(4)) + " else ";
            result += inner() + ")";
            return result;
        case 21:
            return "mc(" + inner() + ")";
        case 22:
            result = "d" + std::to_string(m_in.Pick(4)) + "|replace(";
            result += Literal(m_in) + ", ";
            result += Literal(m_in) + ")";
            return result;
        case 23:
            return "(" + inner() + ")|string";
        case 24:
            return "(" + inner() + ")|indent(2, true)";
        case 25:
        {
            // Cuts at the edges, with the default whitespace or the characters of an argument
            static const char* const methods[] = { ".strip(", ".lstrip(", ".rstrip(" };
            result = receiver();
            result += methods[m_in.Pick(3)];
            result += m_in.Pick(2) == 0 ? ")" : argument() + ")";
            return result;
        }
        case 26:
            result = receiver();
            result += m_in.Pick(2) == 0 ? ".removeprefix(" : ".removesuffix(";
            result += argument() + ")";
            return result;
        case 27:
        {
            // The pieces of a split, joined again or one of them
            static const char* const methods[] = { ".split(", ".rsplit(" };
            result = receiver();
            result += methods[m_in.Pick(2)];
            const auto args = m_in.Pick(3);
            if (args == 1)
            {
                result += argument();
            }
            else if (args == 2)
            {
                result += argument();
                result += ", " + std::to_string(m_in.Pick(3));
            }
            result += ")";
            result += m_in.Pick(2) == 0 ? "|last" : "|join(" + Literal(m_in) + ")";
            return result;
        }
        case 28:
            result = receiver();
            result += m_in.Pick(2) == 0 ? ".splitlines()" : ".splitlines(true)";
            result += "|join(" + Literal(m_in) + ")";
            return result;
        case 29:
            result = receiver();
            result += m_in.Pick(2) == 0 ? ".partition(" : ".rpartition(";
            result += argument() + ")";
            result += "[" + std::to_string(m_in.Pick(3)) + "]";
            return result;
        case 30:
        {
            static const char* const methods[] = { ".upper()", ".lower()", ".casefold()", ".swapcase()", ".title()", ".capitalize()" };
            result = receiver();
            result += methods[m_in.Pick(6)];
            return result;
        }
        default:
            result = "(" + inner() + ")|default(";
            result += Literal(m_in) + ")";
            return result;
        }
    }

    std::string Body(int depth)
    {
        std::string result;
        const std::size_t nodes = 1 + m_in.Pick(depth > 1 ? 6 : 3);
        for (std::size_t idx = 0; idx < nodes && !m_in.Done(); ++idx)
        {
            switch (depth <= 0 ? m_in.Pick(2) : m_in.Pick(9))
            {
            case 0:
                result += SourceText(m_in, 6);
                break;
            case 1:
            case 2:
            case 3:
                result += "{{ " + Expression(1 + static_cast<int>(m_in.Pick(3))) + " }}";
                break;
            case 4:
                result += "{% for c in d" + std::to_string(m_in.Pick(4)) + " %}{{ c }}";
                result += SourceText(m_in, 1) + "{% endfor %}";
                break;
            case 5:
                result += "{% for v in l %}" + Body(depth - 1) + "{% endfor %}";
                break;
            case 6:
                result += "{% set s %}" + Body(depth - 1) + "{% endset %}{{ s }}{{ s ~ ";
                result += Expression(1) + " }}";
                break;
            case 7:
                result += "{% if d" + std::to_string(m_in.Pick(4)) + " %}";
                result += Body(depth - 1) + "{% else %}";
                result += Body(depth - 1) + "{% endif %}";
                break;
            default:
                // A runtime value: the volatile path of `~`
                result += "{% autoescape t %}" + Body(depth - 1) + "{% endautoescape %}";
                break;
            }
        }
        return result;
    }

private:
    ByteReader& m_in;
};
// One to four specials of two to four code points: the first and the last from U+E000-U+E007, an inner one also an
// ASCII letter, so that a case change of the data can complete one
inline std::vector<std::string> MakeSpecials(ByteReader& in)
{
    static const char* const letters[] = { "s", "k", "S", "K" };
    std::vector<std::string> result;
    const std::size_t specials = 1 + in.Pick(4);
    for (std::size_t idx = 0; idx < specials; ++idx)
    {
        std::string special;
        const std::size_t length = 2 + in.Pick(3);
        for (std::size_t unit = 0; unit < length; ++unit)
        {
            const auto pick = in.Pick(12);
            const bool edge = unit == 0 || unit + 1 == length;
            special += edge || pick < 8 ? PrivateUse(static_cast<unsigned>(pick % 8)) : std::string(letters[pick - 8]);
        }
        result.push_back(std::move(special));
    }
    return result;
}

// Data from an alphabet with the specials' code points, ASCII, letters whose case maps to ASCII (long s, Kelvin sign),
// tag forms, and whole specials and their halves, so that pieces of data can meet; the separator U+E00F is not in it
inline std::string DataString(ByteReader& in, const std::vector<std::string>& specials, std::size_t maxLength)
{
    static const char* const alphabet[] = { "a", "<", ">", " ", "|", "\n", "/", "\xC3\xA9", "s", "k", "t", "S", "K",
                                            "\xC5\xBF" /* long s */, "\xE2\x84\xAA" /* Kelvin sign */, "<task", "</TAsk",
                                            "<document", "<ta\xC5\xBFk", "<tas\xE2\x84\xAA" };
    static constexpr std::size_t alphabetSize = sizeof(alphabet) / sizeof(alphabet[0]);
    std::string text;
    const std::size_t length = in.Pick(maxLength + 1);
    for (std::size_t idx = 0; idx < length; ++idx)
    {
        const auto pick = in.Pick(8 + alphabetSize + 3);
        if (pick < 8)
        {
            text += PrivateUse(static_cast<unsigned>(pick));
            continue;
        }
        if (pick < 8 + alphabetSize)
        {
            text += alphabet[pick - 8];
            continue;
        }
        const auto& special = specials[in.Pick(specials.size())];
        const std::size_t half = 1 + in.Pick(CodePoints(special) - 1); // whole code points, a proper part
        const auto split = CodePointOffset(special, half);
        if (pick == 8 + alphabetSize)
        {
            text += special;
        }
        else
        {
            text += pick == 9 + alphabetSize ? special.substr(0, split) : special.substr(split);
        }
    }
    return text;
}
} // namespace detail

inline PromptEscapeCase MakePromptEscapeCase(const std::uint8_t* data, std::size_t size)
{
    detail::ByteReader in(data, size);
    PromptEscapeCase result;
    result.specials = detail::MakeSpecials(in);
    auto dataString = [&in, &result](std::size_t maxLength) { return detail::DataString(in, result.specials, maxLength); };
    for (const char* name : { "d0", "d1", "d2", "d3" })
    {
        result.params[name] = dataString(7);
    }
    auto item0 = dataString(7);
    auto item1 = dataString(7);
    result.params["l"] = jinja2::ValuesList{ std::move(item0), std::move(item1) };
    result.params["m"] = jinja2::ValuesMap{ { "k", dataString(7) } };
    // The arguments of str methods: short, and never empty, as an empty separator is an error
    for (const char* name : { "a0", "a1", "a2" })
    {
        auto argument = dataString(1);
        result.params[name] = argument.empty() ? std::string("a") : argument;
    }
    result.params["t"] = true;
    detail::Generator generator(in);
    result.source = "{% macro mc(p) %}[{{ p }}]{{ caller() if caller }}{% endmacro %}" + generator.Body(2);
    return result;
}

// The tags the case registers: `task` meets the long s and the Kelvin sign of the data
inline std::vector<std::string> PromptEscapeTags()
{
    return { "document", "task" };
}

// Renders the case in prompt mode, narrow or wide, and checks the output for the specials and tags
template<typename CharT>
PromptEscapeResult RenderPromptEscapeCase(const PromptEscapeCase& escapeCase)
{
    jinja2::TemplateEnv env;
    auto& settings = env.GetSettings();
    settings.autoescape = true;
    settings.autoescapeMode = jinja2::AutoescapeMode::Prompt;
    jinja2::PromptEscapeOptions options;
    options.specialTokens = escapeCase.specials;
    options.tags = PromptEscapeTags();
    options.separator = detail::PrivateUse(0xF);
    settings.promptEscaper = jinja2::PromptEscaper(std::move(options));
    jinja2::BasicTemplate<CharT> tpl(&env);
    if (!tpl.Load(jinja2::ConvertString<std::basic_string<CharT>>(escapeCase.source)))
    {
        return PromptEscapeResult::NotRendered;
    }
    auto rendered = tpl.RenderAsString(escapeCase.params);
    if (!rendered)
    {
        return PromptEscapeResult::NotRendered;
    }
    const auto output = jinja2::ConvertString<std::string>(*rendered);
    return detail::HasPattern(output, escapeCase.specials, PromptEscapeTags(), detail::PrivateUse(0xF)) ? PromptEscapeResult::Leaked : PromptEscapeResult::Clean;
}

// The same for HTML (docs/tasks/0744): with autoescape on, no `<` of the data reaches the output. The template text never
// writes one, and `urlize` and `fence` are the only filters of the grammar that make tags, so a template that names
// one of them is only rendered
template<typename CharT>
PromptEscapeResult RenderHtmlEscapeCase(const PromptEscapeCase& escapeCase)
{
    jinja2::TemplateEnv env;
    env.GetSettings().autoescape = true;
    jinja2::BasicTemplate<CharT> tpl(&env);
    if (!tpl.Load(jinja2::ConvertString<std::basic_string<CharT>>(escapeCase.source)))
    {
        return PromptEscapeResult::NotRendered;
    }
    const auto rendered = tpl.RenderAsString(escapeCase.params);
    if (!rendered)
    {
        return PromptEscapeResult::NotRendered;
    }
    const bool makesTags = escapeCase.source.find("|urlize") != std::string::npos || escapeCase.source.find("|fence") != std::string::npos;
    return !makesTags && rendered->find(CharT('<')) != std::basic_string<CharT>::npos ? PromptEscapeResult::Leaked : PromptEscapeResult::Clean;
}

} // namespace jinja2_fuzz

#endif // JINJA2CPP_FUZZ_PROMPT_ESCAPE_CASE_H
