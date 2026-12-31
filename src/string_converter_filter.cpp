#include "case_mapping.h"
#include "engine_errors.h"
#include "filters.h"
#include "function_base.h"
#include "host_object.h"
#include "html_entities.h"
#include "internal_value.h"
#include "markup.h"
#include "prompt_escape.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "span.h"
#include "text_search.h"
#include "undefined.h"
#include "unicode_case.h"
#include "unicode_tables.h"
#include "value_visitors.h"

#include <jinja2cpp/error_info.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std::string_literals;

namespace jinja2
{
inline namespace v2
{
namespace filters
{

template<typename D>
struct StringEncoder : public visitors::BaseVisitor<TargetString>
{
    using BaseVisitor::operator();

    template<typename CharT>
    TargetString operator()(const std::basic_string<CharT>& str) const
    {
        std::basic_string<CharT> result;

        for (auto& ch : str)
        {
            static_cast<const D*>(this)->EncodeChar(ch, [&result](auto... chs) { AppendChar(result, chs...); });
        }

        return TargetString(std::move(result));
    }

    template<typename CharT>
    TargetString operator()(const std::basic_string_view<CharT>& str) const
    {
        std::basic_string<CharT> result;

        for (auto& ch : str)
        {
            static_cast<const D*>(this)->EncodeChar(ch, [&result](auto... chs) { AppendChar(result, chs...); });
        }

        return TargetString(std::move(result));
    }

    // Not a string, as an int is not
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    TargetString operator()(const BigIntView& /*val*/) const { return TargetString(); }

    template<typename Str, typename CharT>
    static void AppendChar(Str& str, CharT ch)
    {
        str.push_back(static_cast<typename Str::value_type>(ch));
    }
    template<typename Str, typename CharT, typename... Args>
    static void AppendChar(Str& str, CharT ch, Args... chs)
    {
        str.push_back(static_cast<typename Str::value_type>(ch));
        AppendChar(str, chs...);
    }
};

template<typename Fn>
struct GenericStringEncoder : public StringEncoder<GenericStringEncoder<Fn>>
{
    explicit GenericStringEncoder(Fn fn)
        : m_fn(std::move(fn)) {}

    template<typename CharT, typename AppendFn>
    void EncodeChar(CharT ch, AppendFn&& fn) const
    {
        m_fn(ch, std::forward<AppendFn>(fn));
    }

    mutable Fn m_fn;
};

// Port of Python's textwrap.wrap as Jinja2's wordwrap calls it (expand_tabs, replace_whitespace
// off; drop_whitespace on). Lengths are counted in code points. Each paragraph of the input is
// wrapped separately and all lines are joined with wrapString.
template<typename CharT>
class TextWrapper
{
public:
    using View = std::basic_string_view<CharT>;
    using String = std::basic_string<CharT>;
    using Range = std::pair<size_t, size_t>;

    TextWrapper(int64_t width, bool breakLongWords, bool breakOnHyphens, bool floatWidth)
        : m_width(width)
        , m_breakLongWords(breakLongWords)
        , m_breakOnHyphens(breakOnHyphens)
        , m_floatWidth(floatWidth)
    {
    }

    String Wrap(View text, const String& wrapString)
    {
        std::vector<String> lines;
        for (auto& paragraph : SplitParagraphs(text))
        {
            // The chunks of a paragraph and their lines are counted as they are made
            CountWork();
            m_line = &paragraph;
            lines.push_back(Join(WrapChunks(SplitChunks()), wrapString));
        }
        m_line = nullptr;
        return Join(lines, wrapString);
    }

private:
    static int AsciiOf(View ch)
    {
        auto unit = CodeUnit(ch[0]);
        return ch.size() == 1 && unit < 0x80 ? static_cast<int>(unit) : -1;
    }

    // textwrap chunks on ASCII whitespace only (its _whitespace), not on str.isspace()
    static bool IsSpace(View ch)
    {
        auto c = AsciiOf(ch);
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
    }

    // The line boundaries of str.splitlines()
    static bool IsLineBreak(View ch)
    {
        auto c = CodePointValue(ch);
        return (c >= 0x0A && c <= 0x0D) || (c >= 0x1C && c <= 0x1E) || c == 0x85 || c == 0x2028 || c == 0x2029;
    }

    static bool IsHyphen(View ch) { return AsciiOf(ch) == '-'; }

    static String Join(const std::vector<String>& parts, const String& separator)
    {
        String result;
        WorkMeter meter;
        for (size_t n = 0; n != parts.size(); ++n)
        {
            meter.Count(1 + parts[n].size());
            CheckSequenceSize(uint64_t{ result.size() } + (n != 0 ? separator.size() : 0) + parts[n].size(), "a wrapped string");
            result += (n == 0 ? String() : separator) + parts[n];
        }
        return result;
    }

    static std::vector<std::vector<View>> SplitParagraphs(View text)
    {
        std::vector<std::vector<View>> paragraphs;
        std::vector<View> current;
        auto chars = SplitCodePoints(text);
        WorkMeter meter;
        for (size_t n = 0; n < chars.size(); ++n)
        {
            meter.Count();
            if (!IsLineBreak(chars[n]))
            {
                current.push_back(chars[n]);
                continue;
            }
            if (AsciiOf(chars[n]) == '\r' && n + 1 < chars.size() && AsciiOf(chars[n + 1]) == '\n')
            {
                ++n;
            }
            paragraphs.push_back(std::move(current));
            current.clear();
        }
        if (!current.empty())
        {
            paragraphs.push_back(std::move(current));
        }
        return paragraphs;
    }

    [[nodiscard]] const std::vector<View>& Line() const { return *m_line; }

    // textwrap's letter is [^\d\W]: a word character that is not a decimal digit
    [[nodiscard]] bool IsLetter(size_t idx) const
    {
        if (idx >= Line().size())
        {
            return false;
        }
        auto cp = CodePointValue(Line()[idx]);
        return unicode::IsWordChar(cp) && !unicode::IsDecimal(cp);
    }

    [[nodiscard]] bool IsHyphenAt(size_t idx) const { return idx < Line().size() && IsHyphen(Line()[idx]); }

    // \w, and textwrap's word punctuation [\w!"'&.,?]
    [[nodiscard]] bool IsWordChar(size_t idx) const { return idx < Line().size() && unicode::IsWordChar(CodePointValue(Line()[idx])); }

    [[nodiscard]] bool IsWordPunct(size_t idx) const
    {
        auto c = idx < Line().size() ? AsciiOf(Line()[idx]) : -1;
        return IsWordChar(idx) || (c >= 0 && std::strchr("!\"'&.,?", c) != nullptr && c != 0);
    }

    // Length of an em-dash ("--" or longer, followed by a word character) starting at idx
    [[nodiscard]] size_t EmDashAt(size_t idx) const
    {
        auto end = idx;
        while (IsHyphenAt(end))
        {
            ++end;
        }
        return end - idx >= 2 && IsWordChar(end) ? end - idx : 0;
    }

    // An em-dash right after word punctuation starts a chunk of its own
    [[nodiscard]] bool EmDashAfterWord(size_t idx) const { return m_breakOnHyphens && idx > 0 && IsWordPunct(idx - 1) && EmDashAt(idx) != 0; }

    // A word is split after a hyphen between letters, like "long-word" -> "long-", "word"
    [[nodiscard]] bool SplitsAfter(size_t h) const
    {
        bool before = h >= 2 && IsLetter(h - 1) && (IsLetter(h - 2) || (h >= 3 && IsHyphenAt(h - 2) && IsLetter(h - 3)));
        bool after = IsLetter(h + 1) && (IsLetter(h + 2) || (IsHyphenAt(h + 2) && IsLetter(h + 3)));
        return before && after;
    }

    // End of the word chunk that starts at pos
    [[nodiscard]] size_t WordEnd(size_t pos) const
    {
        auto end = pos;
        while (end < Line().size() && !IsSpace(Line()[end]))
        {
            if (end > pos && EmDashAfterWord(end))
            {
                break;
            }
            if (m_breakOnHyphens && IsHyphen(Line()[end]) && end > pos && SplitsAfter(end))
            {
                return end + 1;
            }
            ++end;
        }
        return end;
    }

    [[nodiscard]] size_t ChunkEnd(size_t pos) const
    {
        if (IsSpace(Line()[pos]))
        {
            auto end = pos + 1;
            while (end < Line().size() && IsSpace(Line()[end]))
            {
                ++end;
            }
            return end;
        }
        // An em-dash between words is a chunk of its own: "hello--world" -> "hello", "--", "world"
        if (EmDashAfterWord(pos))
        {
            return pos + EmDashAt(pos);
        }
        return WordEnd(pos);
    }

    [[nodiscard]] std::vector<Range> SplitChunks() const
    {
        std::vector<Range> chunks;
        WorkMeter meter;
        for (size_t pos = 0; pos < Line().size();)
        {
            auto end = ChunkEnd(pos);
            meter.Count(end - pos);
            chunks.emplace_back(pos, end);
            pos = end;
        }
        return chunks;
    }

    static int64_t ChunkLen(const Range& r) { return static_cast<int64_t>(r.second - r.first); }

    // Chunks split on ASCII whitespace, but drop_whitespace tests chunk.strip() == '',
    // which is Unicode-aware: a chunk of NBSPs is dropped too
    [[nodiscard]] bool IsSpaceChunk(const Range& r) const
    {
        for (auto n = r.first; n != r.second; ++n)
        {
            if (!unicode::IsSpace(CodePointValue(Line()[n])))
            {
                return false;
            }
        }
        return true;
    }

    // How much of a too-long chunk fits in spaceLeft; with break_on_hyphens, the cut moves back
    // to just after the last hyphen that has a non-hyphen before it
    [[nodiscard]] size_t LongWordCut(const Range& chunk, int64_t spaceLeft) const
    {
        auto end = static_cast<size_t>(spaceLeft);
        if (!m_breakOnHyphens || ChunkLen(chunk) <= spaceLeft)
        {
            return end;
        }
        for (size_t h = end; h-- > 1;)
        {
            if (!IsHyphen(Line()[chunk.first + h]))
            {
                continue;
            }
            for (size_t n = 0; n != h; ++n)
            {
                if (!IsHyphen(Line()[chunk.first + n]))
                {
                    return h + 1;
                }
            }
            return end;
        }
        return end;
    }

    // textwrap's _handle_long_word: next points at a chunk longer than the width
    void HandleLongWord(std::vector<Range>& chunks, size_t& next, std::vector<Range>& curLine, int64_t curLen) const
    {
        auto spaceLeft = m_width < 1 ? 1 : m_width - curLen;
        auto& chunk = chunks[next];
        if (m_breakLongWords)
        {
            // textwrap slices the word with the width; a float width of 1 or more fails there
            if (m_floatWidth && m_width >= 1)
            {
                throw TemplateRuntimeError("slice indices must be integers or None or have an __index__ method");
            }
            auto end = LongWordCut(chunk, spaceLeft);
            curLine.emplace_back(chunk.first, chunk.first + end);
            chunk.first += end;
        }
        else if (curLine.empty())
        {
            curLine.push_back(chunk);
            ++next;
        }
    }

    [[nodiscard]] String LineText(const std::vector<Range>& curLine) const
    {
        String out;
        for (const auto& [first, last] : curLine)
        {
            for (auto n = first; n != last; ++n)
            {
                out.append(Line()[n].begin(), Line()[n].end());
            }
        }
        return out;
    }

    [[nodiscard]] std::vector<String> WrapChunks(std::vector<Range> chunks) const
    {
        std::vector<String> wrapped;
        WorkMeter meter;
        size_t next = 0;
        while (next < chunks.size())
        {
            const auto lineStart = next;
            std::vector<Range> curLine;
            int64_t curLen = 0;
            if (!wrapped.empty() && IsSpaceChunk(chunks[next]))
            {
                ++next;
            }

            for (; next < chunks.size() && curLen + ChunkLen(chunks[next]) <= m_width; ++next)
            {
                curLine.push_back(chunks[next]);
                curLen += ChunkLen(chunks[next]);
            }

            if (next < chunks.size() && ChunkLen(chunks[next]) > m_width)
            {
                HandleLongWord(chunks, next, curLine, curLen);
            }

            if (!curLine.empty() && IsSpaceChunk(curLine.back()))
            {
                curLine.pop_back();
            }
            if (!curLine.empty())
            {
                wrapped.push_back(LineText(curLine));
            }
            // The chunks of the line and its characters
            meter.Count(1 + (next - lineStart) + static_cast<size_t>(curLine.empty() ? 0 : curLine.back().second - curLine.front().first));
        }
        return wrapped;
    }

    int64_t m_width;
    bool m_breakLongWords;
    bool m_breakOnHyphens;
    bool m_floatWidth;
    const std::vector<View>* m_line = nullptr;
};

template<typename CharT>
std::basic_string<CharT> WordWrap(std::basic_string_view<CharT> text,
                                  int64_t width,
                                  bool breakLongWords,
                                  const std::basic_string<CharT>& wrapString,
                                  bool breakOnHyphens,
                                  bool floatWidth)
{
    return TextWrapper<CharT>(width, breakLongWords, breakOnHyphens, floatWidth).Wrap(text, wrapString);
}

template<typename CharT>
std::basic_string<CharT> AsciiString(const char* str)
{
    return std::basic_string<CharT>(str, str + std::strlen(str));
}

// The line boundaries of str.splitlines()
inline bool IsLineBreak(uint32_t cp)
{
    return (cp >= 0x0A && cp <= 0x0D) || (cp >= 0x1C && cp <= 0x1E) || cp == 0x85 || cp == 0x2028 || cp == 0x2029;
}

// Python's str.replace(old, new, count): an empty old inserts new before every character and
// at the end. The result is capped like any other sequence
template<typename CharT>
std::basic_string<CharT> PythonReplace(std::basic_string_view<CharT> str, std::basic_string_view<CharT> oldStr, std::basic_string_view<CharT> newStr, uint64_t count)
{
    std::basic_string<CharT> result;
    auto append = [&result](std::basic_string_view<CharT> part) {
        CheckSequenceSize(static_cast<uint64_t>(result.size()) + part.size(), "a replaced string");
        result.append(part);
    };
    uint64_t done = 0;
    size_t pos = 0;
    if (oldStr.empty())
    {
        WorkMeter meter;
        for (;;)
        {
            meter.Count();
            if (done < count)
            {
                append(newStr);
                ++done;
            }
            if (pos == str.size())
            {
                break;
            }
            if (done >= count)
            {
                append(str.substr(pos));
                break;
            }
            const auto next = NextCodePoint(str, pos);
            append(str.substr(pos, next - pos));
            pos = next;
        }
        return result;
    }
    for (; done < count; ++done)
    {
        const auto found = FindText(str, oldStr, pos);
        if (found == std::basic_string_view<CharT>::npos)
        {
            break;
        }
        append(str.substr(pos, found - pos));
        append(newStr);
        pos = found + oldStr.size();
    }
    append(str.substr(pos));
    return result;
}

// Port of Jinja2's do_indent
template<typename CharT>
std::basic_string<CharT> Indent(std::basic_string_view<CharT> text, const std::basic_string<CharT>& indention, bool first, bool blank)
{
    // Jinja2 appends a newline before splitting, so a trailing newline is dropped
    std::basic_string<CharT> str(text.begin(), text.end());
    str.push_back('\n');
    std::vector<std::basic_string<CharT>> lines;
    std::basic_string<CharT> current;
    auto chars = SplitCodePoints(std::basic_string_view<CharT>(str));
    WorkMeter meter;
    for (size_t n = 0; n < chars.size(); ++n)
    {
        meter.Count();
        auto cp = CodePointValue(chars[n]);
        if (!IsLineBreak(cp))
        {
            current.append(chars[n].begin(), chars[n].end());
            continue;
        }
        if (cp == '\r' && n + 1 < chars.size() && CodePointValue(chars[n + 1]) == '\n')
        {
            ++n;
        }
        lines.push_back(std::move(current));
        current.clear();
    }

    std::basic_string<CharT> result;
    for (size_t n = 0; n != lines.size(); ++n)
    {
        meter.Count(1 + indention.size() + lines[n].size());
        if (n != 0)
        {
            result.push_back('\n');
        }
        if (n != 0 && (blank || !lines[n].empty()))
        {
            result += indention;
        }
        result += lines[n];
    }
    return first ? indention + result : result;
}

// Port of Jinja2's urlize (jinja2/utils.py). Python's regular expressions are matched by hand,
// so that a long word cannot exhaust the stack of std::regex.
template<typename CharT>
class Urlizer
{
public:
    using String = std::basic_string<CharT>;
    using View = std::basic_string_view<CharT>;

    // undefinedLimit: a trim_url_limit the call passes as undefined, which fails slicing a URL
    Urlizer(std::optional<int64_t> trimUrlLimit, const String& rel, const String& target, std::vector<String> extraSchemes, InternalValue undefinedLimit = InternalValue())
        : m_trimUrlLimit(trimUrlLimit)
        , m_undefinedLimit(std::move(undefinedLimit))
        , m_extraSchemes(std::move(extraSchemes))
    {
        if (!rel.empty())
        {
            m_relAttr = Ascii(" rel=\"") + EscapeHtml(View(rel)) + Ascii("\"");
        }
        if (!target.empty())
        {
            m_targetAttr = Ascii(" target=\"") + EscapeHtml(View(target)) + Ascii("\"");
        }
    }

    // A Markup text is already escaped, as markupsafe.escape leaves it alone
    String operator()(View text, bool isMarkup) const
    {
        auto escaped = isMarkup ? String(text) : EscapeHtml(text);
        auto chars = SplitCodePoints(View(escaped));
        String result;
        WorkMeter meter;
        for (size_t pos = 0; pos < chars.size();)
        {
            const bool isSpace = unicode::IsSpace(CodePointValue(chars[pos]));
            const auto start = static_cast<std::size_t>(chars[pos].data() - escaped.data());
            std::size_t size = 0;
            for (; pos < chars.size() && unicode::IsSpace(CodePointValue(chars[pos])) == isSpace; ++pos)
            {
                size += chars[pos].size();
            }
            meter.Count(1 + size);
            const auto word = View(escaped).substr(start, size);
            // Whitespace runs come out unchanged
            if (isSpace)
            {
                result += word;
            }
            else
            {
                AppendWord(result, word);
            }
        }
        return result;
    }

    // filters._uri_scheme_re: ^([\w.+-]{2,}:(/){0,2})$
    static bool IsValidScheme(View scheme)
    {
        auto chars = SplitCodePoints(scheme);
        size_t colon = 0;
        for (; colon < chars.size(); ++colon)
        {
            auto cp = CodePointValue(chars[colon]);
            if (cp == ':')
            {
                break;
            }
            if (!unicode::IsWordChar(cp) && cp != '.' && cp != '+' && cp != '-')
            {
                return false;
            }
        }
        if (colon < 2 || colon == chars.size() || chars.size() - colon > 3)
        {
            return false;
        }
        for (size_t n = colon + 1; n < chars.size(); ++n)
        {
            if (CodePointValue(chars[n]) != '/')
            {
                return false;
            }
        }
        return true;
    }

private:
    using Chars = std::vector<View>;

    static String Ascii(const char* str) { return AsciiString<CharT>(str); }
    static bool StartsWith(const String& str, const char* prefix)
    {
        auto p = Ascii(prefix);
        return str.compare(0, p.size(), p) == 0;
    }
    static size_t Count(View str, View sub)
    {
        size_t result = 0;
        for (auto pos = str.find(sub); pos != View::npos; pos = str.find(sub, pos + sub.size()))
        {
            ++result;
        }
        return result;
    }

    static int AsciiLower(View ch)
    {
        auto cp = CodePointValue(ch);
        if (cp >= 0x80)
        {
            return -1;
        }
        return cp >= 'A' && cp <= 'Z' ? static_cast<int>(cp - 'A' + 'a') : static_cast<int>(cp);
    }
    static bool StartsWithNoCase(const Chars& chars, size_t pos, const char* prefix)
    {
        for (; *prefix != 0; ++prefix, ++pos)
        {
            if (pos >= chars.size() || AsciiLower(chars[pos]) != *prefix)
            {
                return false;
            }
        }
        return true;
    }
    template<typename Pred>
    static bool All(const Chars& chars, size_t from, size_t to, const Pred& pred)
    {
        for (; from != to; ++from)
        {
            if (!pred(CodePointValue(chars[from])))
            {
                return false;
            }
        }
        return true;
    }
    static bool IsLabelChar(uint32_t cp) { return unicode::IsWordChar(cp) || cp == '%' || cp == '-'; }
    // Splits [from, to) on '.'
    static std::vector<std::pair<size_t, size_t>> SplitLabels(const Chars& chars, size_t from, size_t to)
    {
        std::vector<std::pair<size_t, size_t>> labels;
        size_t start = from;
        for (size_t n = from; n != to; ++n)
        {
            if (CodePointValue(chars[n]) == '.')
            {
                labels.emplace_back(start, n);
                start = n + 1;
            }
        }
        labels.emplace_back(start, to);
        return labels;
    }

    // The end of the host, before the port, path, query and fragment
    static size_t FindHostEnd(const Chars& chars, size_t scheme)
    {
        // The path, query and fragment ([/?#]\S*) is whatever follows the host and port
        size_t end = scheme;
        for (; end < chars.size(); ++end)
        {
            auto ch = AsciiLower(chars[end]);
            if (ch == '/' || ch == '?' || ch == '#')
            {
                break;
            }
        }
        // The port (:[\d]{1,5}); no host form ends in a colon and digits
        for (size_t colon = end; colon-- > scheme;)
        {
            if (CodePointValue(chars[colon]) != ':')
            {
                continue;
            }
            if (end - colon >= 2 && end - colon <= 6 && All(chars, colon + 1, end, unicode::IsDecimal))
            {
                end = colon;
            }
            break;
        }
        return end;
    }

    // (([\w%-]+\.)+)? ([a-z]{2,63} | xn--[\w%]{2,59}) on [prefix, end)
    static bool IsDomainHost(const Chars& chars, size_t prefix, size_t end)
    {
        auto labels = SplitLabels(chars, prefix, end);
        auto& tld = labels.back();
        auto tldLen = tld.second - tld.first;
        bool basicTld = tldLen >= 2 && tldLen <= 63 && All(chars, tld.first, tld.second, [](uint32_t cp) { return cp < 0x80 && std::isalpha(static_cast<int>(cp)); });
        bool idnaTld = StartsWithNoCase(chars, tld.first, "xn--") && tldLen >= 6 && tldLen <= 63 && All(chars, tld.first + 4, tld.second, [](uint32_t cp) { return unicode::IsWordChar(cp) || cp == '%'; });
        bool tldOk = basicTld || idnaTld;
        bool labelsOk = std::all_of(labels.begin(), labels.end() - 1, [&chars](auto& l) { return l.second != l.first && All(chars, l.first, l.second, IsLabelChar); });
        return tldOk && labelsOk;
    }

    // ([\w%-]{2,63}\.)+ (com|net|int|edu|gov|org|info|mil) on [0, end)
    static bool IsCommonTldHost(const Chars& chars, size_t end)
    {
        auto labels = SplitLabels(chars, 0, end);
        auto& tld = labels.back();
        static const char* const tlds[] = { "com", "net", "int", "edu", "gov", "org", "info", "mil" };
        bool tldOk = std::any_of(std::begin(tlds), std::end(tlds), [&](const char* t) { return tld.second - tld.first == std::strlen(t) && StartsWithNoCase(chars, tld.first, t); });
        bool labelsOk = std::all_of(labels.begin(), labels.end() - 1, [&chars](auto& l) {
            auto len = l.second - l.first;
            return len >= 2 && len <= 63 && All(chars, l.first, l.second, IsLabelChar);
        });
        return labels.size() >= 2 && tldOk && labelsOk;
    }

    // ((\d{1,3})(\.\d{1,3}){3}) on [scheme, end)
    static bool IsIpv4Host(const Chars& chars, size_t scheme, size_t end)
    {
        auto labels = SplitLabels(chars, scheme, end);
        return labels.size() == 4 && std::all_of(labels.begin(), labels.end(), [&chars](auto& l) {
                   auto len = l.second - l.first;
                   return len >= 1 && len <= 3 && All(chars, l.first, l.second, unicode::IsDecimal);
               });
    }

    // (\[([\da-f]{0,4}:){2}([\da-f]{0,4}:?){1,6}]) on [scheme, end)
    static bool IsIpv6Host(const Chars& chars, size_t scheme, size_t end)
    {
        if (end - scheme < 2 || end - scheme > 42 || CodePointValue(chars[scheme]) != '[' || CodePointValue(chars[end - 1]) != ']')
        {
            return false;
        }
        std::string inner;
        for (size_t n = scheme + 1; n != end - 1; ++n)
        {
            auto cp = CodePointValue(chars[n]);
            if (cp >= 0x80)
            {
                return false;
            }
            inner.push_back(static_cast<char>(cp));
        }
        static const std::regex ipv6("([0-9a-fA-F]{0,4}:){2}([0-9a-fA-F]{0,4}:?){1,6}");
        return std::regex_match(inner, ipv6);
    }

    // utils._http_re
    static bool IsHttpUrl(const String& str)
    {
        auto chars = SplitCodePoints(View(str));
        size_t scheme = 0;
        if (StartsWithNoCase(chars, 0, "https://"))
        {
            scheme = 8;
        }
        else if (StartsWithNoCase(chars, 0, "http://"))
        {
            scheme = 7;
        }
        size_t end = FindHostEnd(chars, scheme);

        // (https?://|www\.) (([\w%-]+\.)+)? ([a-z]{2,63} | xn--[\w%]{2,59})
        size_t prefix = scheme;
        if (prefix == 0 && StartsWithNoCase(chars, 0, "www."))
        {
            prefix = 4;
        }
        if (prefix != 0 && IsDomainHost(chars, prefix, end))
        {
            return true;
        }

        // ([\w%-]{2,63}\.)+ (com|net|int|edu|gov|org|info|mil)
        if (IsCommonTldHost(chars, end))
        {
            return true;
        }

        if (scheme == 0)
        {
            return false;
        }

        // (https?://) ((\d{1,3})(\.\d{1,3}){3})
        if (IsIpv4Host(chars, scheme, end))
        {
            return true;
        }

        // (https?://) (\[([\da-f]{0,4}:){2}([\da-f]{0,4}:?){1,6}])
        return IsIpv6Host(chars, scheme, end);
    }

    // utils._email_re: ^\S+@\w[\w.-]*\.\w+$
    static bool IsEmail(const String& str, size_t from)
    {
        auto chars = SplitCodePoints(View(str).substr(from));
        // The last '@', or npos
        size_t at = chars.size() - 1;
        while (at != static_cast<size_t>(-1) && CodePointValue(chars[at]) != '@')
        {
            --at;
        }
        if (at == static_cast<size_t>(-1) || at == 0 || at + 1 == chars.size() || !unicode::IsWordChar(CodePointValue(chars[at + 1])))
        {
            return false;
        }
        // The last '.' after the character that follows '@', or at + 1
        size_t dot = chars.size() - 1;
        while (dot > at + 1 && CodePointValue(chars[dot]) != '.')
        {
            --dot;
        }
        if (dot == at + 1 || dot + 1 == chars.size() || !All(chars, dot + 1, chars.size(), unicode::IsWordChar))
        {
            return false;
        }
        return All(chars, at + 1, dot, [](uint32_t cp) { return unicode::IsWordChar(cp) || cp == '.' || cp == '-'; });
    }

    [[nodiscard]] String TrimUrl(const String& url) const
    {
        CheckUndefinedUse(m_undefinedLimit, UndefinedUse::Arithmetic);
        if (!m_trimUrlLimit)
        {
            return url;
        }
        auto chars = SplitCodePoints(View(url));
        auto size = static_cast<int64_t>(chars.size());
        auto limit = *m_trimUrlLimit;
        if (size <= limit)
        {
            return url;
        }
        // x[:limit] with Python's slice semantics for a negative limit
        auto keep = static_cast<size_t>(limit >= 0 ? limit : std::max<int64_t>(0, size + limit));
        String result;
        for (size_t n = 0; n != keep; ++n)
        {
            result.append(chars[n].begin(), chars[n].end());
        }
        return result + Ascii("...");
    }

    // One of `marks` at the start of the word, or an empty view
    template<std::size_t N>
    static View MarkAtStart(View word, const std::array<String, N>& marks)
    {
        const auto mark = std::find_if(marks.begin(), marks.end(), [word](const String& m) { return word.substr(0, m.size()) == View(m); });
        return mark == marks.end() ? View() : word.substr(0, mark->size());
    }
    // The same at its end
    template<std::size_t N>
    static View MarkAtEnd(View word, const std::array<String, N>& marks)
    {
        const auto mark = std::find_if(marks.begin(), marks.end(), [word](const String& m) { return word.size() >= m.size() && word.substr(word.size() - m.size()) == View(m); });
        return mark == marks.end() ? View() : word.substr(word.size() - mark->size());
    }

    // The end of the link in `word`, which starts at `begin` and ends at `end` but for the closing brackets it takes
    // back: Jinja2 prefers balancing parentheses in URLs instead of ignoring a trailing character
    static std::size_t BalanceBrackets(View word, std::size_t begin, std::size_t end)
    {
        static const std::array<std::pair<String, String>, 3> brackets{ { { Ascii("("), Ascii(")") }, { Ascii("<"), Ascii(">") }, { Ascii("&lt;"), Ascii("&gt;") } } };
        for (const auto& [open, close] : brackets)
        {
            const auto middle = word.substr(begin, end - begin);
            const auto openCount = Count(middle, open);
            if (openCount <= Count(middle, close))
            {
                continue;
            }
            // Up to as many closing brackets after the link as it opens
            for (auto n = openCount; n != 0; --n)
            {
                const auto found = word.find(View(close), end);
                if (found == View::npos)
                {
                    break;
                }
                end = found + close.size();
            }
        }
        return end;
    }

    // The word without its surrounding punctuation as a link, or unchanged
    [[nodiscard]] String MakeLink(String middle) const
    {
        if (IsHttpUrl(middle))
        {
            auto href = StartsWith(middle, "https://") || StartsWith(middle, "http://") ? middle : Ascii("https://") + middle;
            middle = Ascii("<a href=\"") + href + Ascii("\"") + m_relAttr + m_targetAttr + Ascii(">") + TrimUrl(middle) + Ascii("</a>");
        }
        else if (StartsWith(middle, "mailto:") && IsEmail(middle, 7))
        {
            middle = Ascii("<a href=\"") + middle + Ascii("\">") + middle.substr(7) + Ascii("</a>");
        }
        else if (middle.find('@') != String::npos && !StartsWith(middle, "www.") && !StartsWith(middle, "@") && middle.find(':') == String::npos && IsEmail(middle, 0))
        {
            middle = Ascii("<a href=\"mailto:").append(middle).append(Ascii("\">")).append(middle).append(Ascii("</a>"));
        }
        else
        {
            for (auto& scheme : m_extraSchemes)
            {
                if (middle != scheme && middle.compare(0, scheme.size(), scheme) == 0)
                {
                    middle = Ascii("<a href=\"").append(middle).append(Ascii("\"")).append(m_relAttr).append(m_targetAttr).append(Ascii(">")).append(middle).append(Ascii("</a>"));
                }
            }
        }
        return middle;
    }

    // Places in the word, not strings that each bracket is moved between, which took quadratic time (docs/tasks/0731)
    void AppendWord(String& result, View word) const
    {
        static const std::array<String, 3> leading{ Ascii("("), Ascii("<"), Ascii("&lt;") };
        static const std::array<String, 6> trailing{ Ascii(")"), Ascii(">"), Ascii("."), Ascii(","), Ascii("\n"), Ascii("&gt;") };
        std::size_t begin = 0;
        for (auto mark = MarkAtStart(word, leading); !mark.empty(); mark = MarkAtStart(word.substr(begin), leading))
        {
            begin += mark.size();
        }
        auto end = word.size();
        for (auto mark = MarkAtEnd(word.substr(begin), trailing); !mark.empty(); mark = MarkAtEnd(word.substr(begin, end - begin), trailing))
        {
            end -= mark.size();
        }
        end = BalanceBrackets(word, begin, end);
        result += word.substr(0, begin);
        result += MakeLink(String(word.substr(begin, end - begin)));
        result += word.substr(end);
    }

    std::optional<int64_t> m_trimUrlLimit;
    InternalValue m_undefinedLimit;
    std::vector<String> m_extraSchemes;
    String m_relAttr;
    String m_targetAttr;
};

// An ASCII code unit in upper- or lowercase; any other unit unchanged. ASCII maps the same
// in every locale, as in Python's str methods. In a UTF-8 string this covers every byte:
// the others are parts of multi-byte characters.
template<bool upper, typename CharT>
CharT AsciiWithCase(CharT ch)
{
    const CharT from = upper ? 'a' : 'A';
    return ch >= from && ch <= from + 25 ? static_cast<CharT>(ch ^ 0x20) : ch;
}

template<typename CharT>
bool IsAscii(std::basic_string_view<CharT> str)
{
    // A reduction rather than an early exit, so that the compiler vectorises it
    uint32_t bits = 0;
    for (auto ch : str)
    {
        bits |= CodeUnit(ch);
    }
    return bits < 0x80;
}

// A string filter's fn(text) on the text of a string value (docs/tasks/0151); any other value
// gives an empty string, as when the filters returned TargetString
template<typename Fn>
InternalValue ConvertText(const InternalValue& val, Fn&& fn)
{
    auto result = ApplyStringConverter(val, std::forward<Fn>(fn));
    return result.Kind() == ValueKind::Undefined ? InternalValue(TargetString()) : result;
}

// Python's str.strip(chars): without chars, Unicode whitespace. Only the characters at the two
// ends are looked at; they split as SplitCodePoints splits them.
template<typename CharT>
std::basic_string_view<CharT> PythonStrip(std::basic_string_view<CharT> str, const std::optional<std::basic_string<CharT>>& chars)
{
    std::optional<CharSet<CharT>> stripSet;
    if (chars)
    {
        stripSet.emplace(*chars);
    }
    auto isStripped = [&](std::basic_string_view<CharT> ch) {
        if (!stripSet)
        {
            return unicode::IsSpace(CodePointValue(ch));
        }
        CountWork();
        return stripSet->Contains(ch);
    };
    size_t first = 0;
    while (first != str.size())
    {
        auto end = first + 1;
        while (end != str.size() && IsCodePointTail(str[end]))
        {
            ++end;
        }
        if (!isStripped(str.substr(first, end - first)))
        {
            break;
        }
        first = end;
    }
    size_t last = str.size();
    while (last != first)
    {
        auto start = last - 1;
        while (start != first && IsCodePointTail(str[start]))
        {
            --start;
        }
        if (!isStripped(str.substr(start, last - start)))
        {
            break;
        }
        last = start;
    }
    return str.substr(first, last - first);
}

// The non-ASCII path of MapCase, out of line so that the ASCII path inlines into the
// string visitor as before 0048 (Render/many_tags)
template<bool upper, bool capitalize, typename CharT>
JINJA2CPP_OUTLINE_INLINE InternalValue MapCaseUnicode(std::basic_string_view<CharT> str)
{
    if constexpr (upper)
    {
        return InternalValue(UpperUnicode(str));
    }
    else if constexpr (capitalize)
    {
        return InternalValue(CapitalizeUnicode(str));
    }
    else
    {
        return InternalValue(LowerUnicode(str));
    }
}

// Upper, lower or capitalize (first character titlecase, the rest lower) a string
template<bool upper, bool capitalize, typename CharT>
JINJA2CPP_ALWAYS_INLINE InternalValue MapCase(std::basic_string_view<CharT> str)
{
    if (IsAscii(str))
    {
        return InternalValue::MakeText<CharT>(str.size(), [str](Span<CharT> chars) {
            auto out = chars.begin();
            auto it = str.begin();
            if (capitalize && it != str.end())
            {
                *out++ = AsciiWithCase<true>(*it++);
            }
            std::transform(it, str.end(), out, AsciiWithCase<upper, CharT>);
        });
    }
    return MapCaseUnicode<upper, capitalize>(str);
}

// The non-ASCII path of TitleCase, out of line like MapCaseUnicode
template<typename CharT>
JINJA2CPP_OUTLINE_INLINE InternalValue TitleCaseUnicode(std::basic_string_view<CharT> str)
{
    std::basic_string<CharT> result;
    CaseChars<CharT> chars(str);
    auto isDelim = [&chars](size_t idx) {
        auto cp = chars.cps[idx];
        return cp == '-' || cp == '(' || cp == '{' || cp == '[' || cp == '<' || unicode::IsSpace(cp);
    };
    for (size_t idx = 0; idx < chars.cps.size();)
    {
        if (isDelim(idx))
        {
            CountWork();
            AppendUnchanged(result, chars, idx);
            ++idx;
            continue;
        }
        auto end = idx + 1;
        while (end != chars.cps.size() && !isDelim(end))
        {
            ++end;
        }
        CountWork();
        AppendMapped(result, chars, idx, unicode::ToUpper);
        AppendLower(result, chars, idx + 1, idx + 1, end);
        idx = end;
    }
    return InternalValue(result);
}

// Port of Jinja2's do_title: each word (split on runs of -, whitespace, (, {, [ and <) gets
// an uppercase first character and lowercase others, item[0].upper() + item[1:].lower()
template<typename CharT>
JINJA2CPP_ALWAYS_INLINE InternalValue TitleCase(std::basic_string_view<CharT> str)
{
    if (IsAscii(str))
    {
        return InternalValue::MakeText<CharT>(str.size(), [str](Span<CharT> chars) {
            auto out = chars.begin();
            bool wordStart = true;
            for (auto ch : str)
            {
                ch = wordStart ? AsciiWithCase<true>(ch) : AsciiWithCase<false>(ch);
                wordStart = ch == '-' || ch == '(' || ch == '{' || ch == '[' || ch == '<' || unicode::IsSpace(CodeUnit(ch));
                *out++ = ch;
            }
        });
    }
    return TitleCaseUnicode(str);
}

// A cased character that str.lower() changes, or that str.upper() changes; characters with no
// case (digits, CJK) are neither. A titlecase character counts as uppercase.
inline bool ChangesUnder(CaseFn map, uint32_t cp)
{
    uint32_t mapped[3];
    return unicode::IsCased(cp) && (map(cp, mapped) != 1 || mapped[0] != cp);
}

inline bool IsUpperChar(uint32_t cp)
{
    return ChangesUnder(unicode::ToLower, cp);
}

inline bool IsLowerChar(uint32_t cp)
{
    return !IsUpperChar(cp) && ChangesUnder(unicode::ToUpper, cp);
}

// The words camelize and underscorize build an identifier from, as [begin, end) indexes of
// chars: runs of \w characters other than _, split before an uppercase character that follows
// a lowercase one or a digit (fooBar, Vector3D), and before the last of a run of uppercase
// ones that a lowercase one follows (HTTPServer is HTTP and Server)
template<typename CharT>
std::vector<std::pair<size_t, size_t>> IdentifierWords(const CaseChars<CharT>& chars)
{
    const auto& cps = chars.cps;
    auto inWord = [&cps](size_t idx) { return cps[idx] != '_' && unicode::IsWordChar(cps[idx]); };
    std::vector<std::pair<size_t, size_t>> words;
    WorkMeter meter;
    for (size_t idx = 0; idx < cps.size();)
    {
        meter.Count();
        if (!inWord(idx))
        {
            ++idx;
            continue;
        }
        auto begin = idx++;
        for (; idx < cps.size() && inWord(idx); ++idx)
        {
            meter.Count();
            if (!IsUpperChar(cps[idx]))
            {
                continue;
            }
            const bool afterLower = IsLowerChar(cps[idx - 1]) || unicode::IsDecimal(cps[idx - 1]);
            const bool acronymEnd = IsUpperChar(cps[idx - 1]) && idx + 1 < cps.size() && IsLowerChar(cps[idx + 1]);
            if (afterLower || acronymEnd)
            {
                words.emplace_back(begin, idx);
                begin = idx;
            }
        }
        words.emplace_back(begin, idx);
    }
    return words;
}

// camelize: the words of IdentifierWords, each with a titlecase first character and lowercase
// others, joined; with upperFirst false the first word is all lowercase ("http_server" and
// "HTTPServer" are HttpServer, or httpServer)
template<typename CharT>
InternalValue Camelize(std::basic_string_view<CharT> str, bool upperFirst)
{
    const CaseChars<CharT> chars(str);
    std::basic_string<CharT> result;
    bool first = true;
    for (const auto& [begin, end] : IdentifierWords(chars))
    {
        CountWork();
        if (first && !upperFirst)
        {
            AppendLower(result, chars, begin, begin, end);
        }
        else
        {
            AppendMapped(result, chars, begin, unicode::ToTitle);
            AppendLower(result, chars, begin, begin + 1, end);
        }
        first = false;
    }
    return InternalValue(result);
}

// underscorize: the words of IdentifierWords in lowercase, joined with _ ("HTTPServer" and
// "http-server" are http_server)
template<typename CharT>
InternalValue Underscorize(std::basic_string_view<CharT> str)
{
    const CaseChars<CharT> chars(str);
    std::basic_string<CharT> result;
    for (const auto& [begin, end] : IdentifierWords(chars))
    {
        CountWork();
        if (!result.empty())
        {
            CheckCaseMappedSize(result, 1);
            result.push_back('_');
        }
        AppendLower(result, chars, begin, begin, end);
    }
    return InternalValue(result);
}

// escapecpp: the text as the contents of a C++ string literal. Backslash, double quote and
// control characters are escaped, the latter as \n-style escapes or three octal digits (an
// octal escape ends after three, where \x would swallow the hex digits that follow); other
// characters, non-ASCII ones too, are kept as they are.
template<typename CharT>
std::basic_string<CharT> EscapeCpp(std::basic_string_view<CharT> str)
{
    std::basic_string<CharT> result;
    result.reserve(str.size());
    auto append = [&result](const char* text) {
        for (; *text; ++text)
        {
            result.push_back(static_cast<CharT>(*text));
        }
    };
    WorkMeter meter;
    for (auto ch : str)
    {
        meter.Count();
        const auto unit = CodeUnit(ch);
        switch (unit)
        {
        case '\\':
            append("\\\\");
            break;
        case '"':
            append("\\\"");
            break;
        case '\n':
            append("\\n");
            break;
        case '\r':
            append("\\r");
            break;
        case '\t':
            append("\\t");
            break;
        case '\a':
            append("\\a");
            break;
        case '\b':
            append("\\b");
            break;
        case '\f':
            append("\\f");
            break;
        case '\v':
            append("\\v");
            break;
        default:
            if (unit < 0x20 || unit == 0x7F)
            {
                result.push_back('\\');
                for (int shift = 6; shift >= 0; shift -= 3)
                {
                    result.push_back(static_cast<CharT>('0' + ((unit >> shift) & 7)));
                }
            }
            else
            {
                result.push_back(ch);
            }
            break;
        }
    }
    return result;
}

// The code point a numeric character reference stands for, as html.unescape maps it; 0 for
// the references it drops (html._invalid_codepoints)
inline uint32_t CharRefCodePoint(uint64_t value)
{
    // html._invalid_charrefs: C1 controls are read as Windows-1252
    static const uint16_t cp1252[32] = { 0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
                                         0x2039, 0x0152, 0x8D, 0x017D, 0x8F, 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
                                         0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178 };
    auto cp = static_cast<uint32_t>(value);
    if (cp >= 0x80 && cp <= 0x9F)
    {
        return cp1252[cp - 0x80];
    }
    if (cp == 0 || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
    {
        return 0xFFFD;
    }
    // html._invalid_codepoints: controls, noncharacters
    if (cp < 0x20 ? (cp != 0x09 && cp != 0x0A && cp != 0x0C && cp != 0x0D) : (cp == 0x7F || (cp >= 0xFDD0 && cp <= 0xFDEF) || (cp & 0xFFFE) == 0xFFFE))
    {
        return 0;
    }
    return cp;
}

// &#123; or &#x1F; (the ';' is optional) at pos; false when no digits follow
template<typename CharT>
bool UnescapeNumeric(const std::basic_string<CharT>& str, size_t& pos, std::basic_string<CharT>& result)
{
    auto next = pos + 2;
    bool hex = next < str.size() && (str[next] == 'x' || str[next] == 'X');
    if (hex)
    {
        ++next;
    }
    auto digitsStart = next;
    uint64_t value = 0;
    for (; next < str.size(); ++next)
    {
        auto ch = CodeUnit(str[next]);
        int digit = -1;
        if (ch >= '0' && ch <= '9')
        {
            digit = static_cast<int>(ch - '0');
        }
        else if (hex && ch >= 'a' && ch <= 'f')
        {
            digit = static_cast<int>(ch - 'a' + 10);
        }
        else if (hex && ch >= 'A' && ch <= 'F')
        {
            digit = static_cast<int>(ch - 'A' + 10);
        }
        if (digit < 0)
        {
            break;
        }
        value = std::min<uint64_t>((value * (hex ? 16 : 10)) + static_cast<uint64_t>(digit), 0x110000);
    }
    if (next == digitsStart)
    {
        return false;
    }
    if (next < str.size() && str[next] == ';')
    {
        ++next;
    }
    if (auto cp = CharRefCodePoint(value))
    {
        AppendCodePoint(result, cp);
    }
    pos = next;
    return true;
}

// &name at pos (Python's _charref: up to 32 characters other than \t \n \f space < & # ;, then
// an optional ';'). The whole name is looked up in the HTML5 table, else its longest prefix of
// two or more characters (the legacy names like "amp" exist without ';'); false when none is
// one.
template<typename CharT>
bool UnescapeNamed(const std::basic_string<CharT>& str, size_t& pos, std::basic_string<CharT>& result)
{
    // The ASCII of the name; any other character stands as one placeholder byte
    std::string name;
    size_t chars = 0;
    auto next = pos + 1;
    for (; next < str.size(); ++next)
    {
        auto unit = CodeUnit(str[next]);
        if (unit == '\t' || unit == '\n' || unit == '\f' || unit == ' ' || unit == '<' || unit == '&' || unit == '#' || unit == ';')
        {
            break;
        }
        if (IsCodePointTail(str[next]))
        {
            continue;
        }
        if (chars == 32)
        {
            break;
        }
        ++chars;
        name.push_back(unit < 0x80 ? static_cast<char>(unit) : '\x80');
    }
    if (name.empty())
    {
        return false;
    }
    if (next < str.size() && str[next] == ';')
    {
        name.push_back(';');
        ++next;
    }
    if (const auto* entity = html::FindHtmlEntity(name))
    {
        AppendCodePoint(result, entity->first);
        if (entity->second != 0)
        {
            AppendCodePoint(result, entity->second);
        }
        pos = next;
        return true;
    }
    for (auto len = name.size() - 1; len >= 2; --len)
    {
        if (const auto* entity = html::FindHtmlEntity(std::string_view(name).substr(0, len)))
        {
            AppendCodePoint(result, entity->first);
            if (entity->second != 0)
            {
                AppendCodePoint(result, entity->second);
            }
            pos += 1 + len;
            return true;
        }
    }
    return false;
}

// html.unescape, which markupsafe's striptags ends with: numeric references and the HTML5
// named ones
template<typename CharT>
std::basic_string<CharT> HtmlUnescape(const std::basic_string<CharT>& str)
{
    std::basic_string<CharT> result;
    WorkMeter meter;
    for (size_t pos = 0; pos < str.size();)
    {
        meter.Count();
        if (str[pos] == '&')
        {
            bool numeric = pos + 1 < str.size() && str[pos + 1] == '#';
            if (numeric ? UnescapeNumeric(str, pos, result) : UnescapeNamed(str, pos, result))
            {
                continue;
            }
        }
        result.push_back(str[pos++]);
    }
    return result;
}

// Takes each block from `open` to the next `close` out of `value`, as markupsafe does one by one, and stops at one that
// is not closed. What a block leaves behind can open the next with the text after it ("<" ~ "!--")
template<typename CharT>
void RemoveBlocks(std::basic_string<CharT>& value, const std::basic_string<CharT>& open, const std::basic_string<CharT>& close)
{
    using Traits = std::char_traits<CharT>;
    // The text is value[0, kept) and value[rest, end): one pass that moves each part once (docs/tasks/0731)
    std::size_t kept = 0;
    std::size_t rest = 0;
    for (;;)
    {
        const auto start = value.find(open, rest);
        const auto end = start == std::basic_string<CharT>::npos ? start : value.find(close, start);
        if (end == std::basic_string<CharT>::npos)
        {
            break;
        }
        const auto next = end + close.size();
        CountWork(next - rest);
        Traits::move(&value[kept], &value[rest], start - rest);
        kept += start - rest;
        // The characters that may start an `open` go back in front of the rest, into the room the block leaves
        const auto back = std::min(kept, open.size() - 1);
        kept -= back;
        rest = next - back;
        Traits::move(&value[rest], &value[kept], back);
    }
    value.erase(kept, rest - kept);
}

// Port of markupsafe's Markup.striptags: drop comments, then tags, collapse whitespace, unescape
template<typename CharT>
std::basic_string<CharT> StripTags(std::basic_string_view<CharT> text)
{
    using String = std::basic_string<CharT>;
    String value(text.begin(), text.end());
    RemoveBlocks(value, AsciiString<CharT>("<!--"), AsciiString<CharT>("-->"));
    RemoveBlocks(value, AsciiString<CharT>("<"), AsciiString<CharT>(">"));

    // " ".join(value.split())
    String collapsed;
    bool pendingSpace = false;
    WorkMeter meter;
    for (auto ch : SplitCodePoints(std::basic_string_view<CharT>(value)))
    {
        meter.Count();
        if (unicode::IsSpace(CodePointValue(ch)))
        {
            pendingSpace = !collapsed.empty();
            continue;
        }
        if (pendingSpace)
        {
            collapsed.push_back(' ');
        }
        pendingSpace = false;
        collapsed.append(ch.begin(), ch.end());
    }
    return HtmlUnescape(collapsed);
}

// Jinja2's url_quote: urllib's quote of the UTF-8 bytes, keeping "/" unless quoting for a
// query string, where a space becomes "+"
inline std::string UrlQuote(const std::string& str, bool forQuery)
{
    static const char hexDigits[] = "0123456789ABCDEF";
    std::string result;
    WorkMeter meter;
    for (auto ch : str)
    {
        meter.Count();
        auto byte = static_cast<unsigned char>(ch);
        if ((std::isalnum(byte) && byte < 0x80) || ch == '_' || ch == '.' || ch == '-' || ch == '~' || (ch == '/' && !forQuery))
        {
            result.push_back(ch);
        }
        else if (ch == ' ' && forQuery)
        {
            result.push_back('+');
        }
        else
        {
            result.push_back('%');
            result.push_back(hexDigits[byte >> 4]);
            result.push_back(hexDigits[byte & 0x0F]);
        }
    }
    return result;
}

// What an argument Jinja2 hands to Python code must be: any number or an int (str.center)
enum class NumberKind
{
    Any,
    Int
};

namespace
{

// A string or a list fails in that Python code with a TypeError
int64_t NumericArgument(const InternalValue& val, const char* filter, const char* arg, NumberKind kind)
{
    const auto* asDouble = GetIf<double>(&val);
    bool isAcceptedDouble = asDouble != nullptr && kind == NumberKind::Any;
    // An int outside int64 is a number, which no index-sized argument can hold (OverflowError)
    bool isNumber = GetIf<int64_t>(&val) != nullptr || GetIf<bool>(&val) != nullptr || val.Kind() == ValueKind::BigInt || isAcceptedDouble;
    if (!isNumber)
    {
        throw TemplateRuntimeError(std::string(filter) + "(): '" + arg + "' must be " + (kind == NumberKind::Any ? "a number" : "an integer"));
    }
    return ConvertToInt(val);
}

// Python's len(): code points, not UTF-8 bytes
template<typename CharT>
int64_t CodePointCount(const std::basic_string<CharT>& str)
{
    if (sizeof(CharT) != 1)
    {
        return static_cast<int64_t>(str.size());
    }
    return std::count_if(str.begin(), str.end(), [](CharT ch) { return (static_cast<unsigned char>(ch) & 0xC0) != 0x80; });
}

// truncate's leeway; isSet: FunctionBase::IsArgumentSet. Unset is the policy's (truncate.leeway, 5); Python adds
// an undefined one to the length, which fails (docs/tasks/0310)
int64_t TruncateLeeway(const InternalValue& leewayVal, bool isSet, RenderContext& context)
{
    if (!isSet)
    {
        return context.GetRendererCallback()->GetFilterPolicies().truncateLeeway;
    }
    CheckUndefinedUse(leewayVal, UndefinedUse::Arithmetic);
    return NumericArgument(leewayVal, "truncate", "leeway", NumberKind::Any);
}

} // namespace

StringConverter::StringConverter(const FilterParams& params, StringConverter::Mode mode)
    : m_mode(mode)
{
    switch (m_mode)
    {
    case ReplaceMode:
    {
        static const auto args = MakeArgumentsTable({ { "old", true }, { "new", true }, { "count", false } });
        ParseParams(args, params);
        break;
    }
    case TruncateMode:
    {
        static const auto args = MakeArgumentsTable({ { "length", false, static_cast<int64_t>(255) }, { "killwords", false, false }, { "end", false, "..."s }, { "leeway", false } });
        ParseParams(args, params);
        break;
    }
    case CenterMode:
    {
        static const auto args = MakeArgumentsTable({ { "width", false, static_cast<int64_t>(80) } });
        ParseParams(args, params);
        break;
    }
    case WordWrapMode:
    {
        static const auto args = MakeArgumentsTable({ { "width", false, static_cast<int64_t>(79) }, { "break_long_words", false, true }, { "wrapstring", false }, { "break_on_hyphens", false, true } });
        ParseParams(args, params);
        break;
    }
    case IndentMode:
    {
        static const auto args = MakeArgumentsTable({ { "width", false, static_cast<int64_t>(4) }, { "first", false, false }, { "blank", false, false } });
        ParseParams(args, params);
        break;
    }
    case UrlizeMode:
    {
        static const auto args = MakeArgumentsTable({ { "trim_url_limit", false }, { "nofollow", false, false }, { "target", false }, { "rel", false }, { "extra_schemes", false } });
        ParseParams(args, params);
        break;
    }
    case TrimMode:
    {
        static const auto args = MakeArgumentsTable({ { "chars", false } });
        ParseParams(args, params);
        break;
    }
    case CamelMode:
    {
        static const auto args = MakeArgumentsTable({ { "upper_first", false, true } });
        ParseParams(args, params);
        break;
    }
    default:
        ParseParams(NoArguments(), params);
        break;
    }
}

InternalValue StringConverter::ApplyUrlEncode(const InternalValue& baseVal, RenderContext& context) // NOLINT(readability-function-cognitive-complexity): score 26, kept whole (task 0600)
{
    // Jinja2's do_urlencode: a dict is a query string of its items, any other iterable one of
    // the pairs it gives (each unpacked as `k, v`), anything else (an object such as namespace()
    // too, and a host object that has no __iter__) is quoted as str()
    auto* callback = context.GetRendererCallback();
    auto asText = [callback](const InternalValue& val) { return IsStringValue(val) ? AsString(val) : AsString(InternalValue(callback->GetAsTargetString(val))); };
    if (baseVal.Kind() == ValueKind::KeyValuePair)
    {
        // A dictsort pair is a tuple of two, whose first item `k, v` cannot unpack (docs/tasks/0689)
        return ApplyUrlEncode(PairAsTuple(baseVal), context);
    }
    // An undefined value iterates as nothing (StrictUndefined refuses)
    if (baseVal.IsUndefined())
    {
        bool isList = false;
        static_cast<void>(ConvertToList(baseVal, isList, false));
        return InternalValue(std::string());
    }
    const auto objectMap = AsMap(baseVal);
    // An iterable object (a host object with __iter__, Jinja2's LoopContext, which gives the
    // rest of its loop as (item, loop) pairs: docs/tasks/0382) gives its items; a host dict is a dict to it,
    // and any other host mapping is iterated, which gives its keys (docs/tasks/0404)
    const auto* hostObject = objectMap ? objectMap->GetHostObject() : nullptr;
    const bool objectIterates = objectMap && objectMap->Iterates() && (hostObject == nullptr || !hostObject->IsDict());
    if (IsStringValue(baseVal) || (baseVal.Kind() != ValueKind::Map && baseVal.Kind() != ValueKind::List) || (objectMap && objectMap->GetObjectClass() && !objectIterates))
    {
        return InternalValue(UrlQuote(asText(baseVal), false));
    }
    std::string query;
    auto appendPair = [&](const InternalValue& key, const InternalValue& value) {
        query += (query.empty() ? "" : "&") + UrlQuote(asText(key), true) + "=" + UrlQuote(asText(value), true);
    };
    // A mappingproxy is no dict to it: its keys are the pairs to unpack (docs/tasks/0538)
    if (objectMap && !objectIterates && !objectMap->GetProxiedMapping())
    {
        for (auto& [key, value] : objectMap->GetItemEntries())
        {
            appendPair(key, value);
        }
        return InternalValue(query);
    }
    bool isList = false;
    const auto items = ConvertToList(baseVal, isList, false);
    for (const auto& item : items)
    {
        // `k, v = item`: any iterable of two, a string of two characters too
        bool isPair = false;
        const auto pair = ConvertToList(item, isPair, false);
        if (!isPair)
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, std::string("cannot unpack non-iterable ") + Apply<visitors::PythonTypeNameGetter>(item) + " object");
        }
        // Unpacking reads a third value at most, as Python's does
        std::array<InternalValue, 2> parts;
        size_t count = 0;
        pair.ForEach([&parts, &count](InternalValue&& part) {
            if (count == parts.size())
            {
                ++count;
                return false;
            }
            parts[count++] = std::move(part);
            return true;
        });
        if (count > parts.size())
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::ValueError, "too many values to unpack (expected 2)");
        }
        if (count < parts.size())
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::ValueError, "not enough values to unpack (expected 2, got " + std::to_string(count) + ")");
        }
        appendPair(parts[0], parts[1]);
    }
    return InternalValue(query);
}

InternalValue StringConverter::ApplyReplace(const InternalValue& baseVal, RenderContext& context)
{
    TargetString result;
    // Jinja2's do_replace: under autoescape a Markup string, or a Markup old or new, makes it a Markup replace
    auto oldVal = GetArgumentValue("old", context);
    auto newVal = GetArgumentValue("new", context);
    InternalValue srcVal = baseVal;
    bool isMarkup = false;
    if (context.IsAutoescape())
    {
        auto* callback = context.GetRendererCallback();
        // Not in prompt mode, whose literals are Markup: deleting from neutralized text can put a special back together
        // (`x|replace('\n', '')`), so a value that is not Markup is replaced as a str and escaped on output
        if (!callback->IsPromptMode() && (oldVal.IsMarkup() || (newVal.IsMarkup() && !baseVal.IsMarkup())))
        {
            srcVal = MarkupEscape(baseVal, callback);
        }
        isMarkup = srcVal.IsMarkup();
        // MarkupSafe 3 escapes only `new`
        if (isMarkup)
        {
            newVal = MarkupEscape(newVal, callback);
        }
    }
    // str.replace's count: None (Jinja2's default, -1) or a negative count replaces every one
    bool countGiven = false;
    const auto countVal = GetArgumentValue("count", context, countGiven);
    uint64_t count = std::numeric_limits<uint64_t>::max();
    if (const auto* intVal = GetIf<int64_t>(&countVal))
    {
        count = *intVal < 0 ? count : static_cast<uint64_t>(*intVal);
    }
    else if (const auto* boolVal = GetIf<bool>(&countVal))
    {
        count = *boolVal ? 1 : 0;
    }
    else if (countVal.Kind() == ValueKind::BigInt)
    {
        throw TemplateRuntimeError("Python int too large to convert to C ssize_t");
    }
    else if (IsArgumentSet(countVal, countGiven))
    {
        throw TemplateRuntimeError("'"s + Apply<visitors::PythonTypeNameGetter>(countVal) + "' object cannot be interpreted as an integer");
    }
    result = ApplyStringConverter(srcVal, [&context, &oldVal, &newVal, count](auto srcStr) -> TargetString {
        using CharT = typename decltype(srcStr)::value_type;
        using String = std::basic_string<CharT>;
        // Jinja2 replaces the str() of old and new
        auto strOf = [&context, &srcStr](const InternalValue& val) -> String {
            if (auto str = GetAsSameString(srcStr, val))
            {
                return std::move(*str);
            }
            return std::visit([](const auto& text) { return ConvertString<String>(text); }, context.GetRendererCallback()->GetAsTargetString(val));
        };
        const auto oldStr = strOf(oldVal);
        const auto newStr = strOf(newVal);
        return PythonReplace<CharT>(srcStr, oldStr, newStr, count);
    });
    InternalValue replaced(result);
    replaced.SetMarkup(isMarkup);
    return replaced;
}

namespace
{
// Prompt mode: the kept part of Markup text that truncate cut, with the separator back at its cut end (docs/tasks/0636)
template<typename CharT>
std::basic_string_view<CharT> GuardCutEnd(const detail::PromptEscaperImpl* prompt, std::basic_string_view<CharT> kept, std::basic_string<CharT>& storage)
{
    if constexpr (std::is_same_v<CharT, char> || std::is_same_v<CharT, wchar_t>)
    {
        if (prompt && prompt->GuardCut(kept, false, true, storage))
        {
            return storage;
        }
    }
    return kept;
}

// Whether a text has a line boundary of str.splitlines() other than \n, which indent replaces with \n
template<typename CharT>
bool HasOtherLineBreak(std::basic_string_view<CharT> text)
{
    for (std::size_t start = 0; start != text.size();)
    {
        const auto end = NextCodePoint(text, start);
        const auto cp = CodePointValue(text.substr(start, end - start));
        if (cp != '\n' && IsLineBreak(cp))
        {
            return true;
        }
        start = end;
    }
    return false;
}
} // namespace

InternalValue StringConverter::ApplyTruncate(const InternalValue& baseVal, RenderContext& context)
{
    // Jinja2 asserts length >= len(end) first, so end must have a length
    const auto endVal = GetArgumentValue("end", context);
    // len(end) of an undefined end is 0, which StrictUndefined refuses
    CheckUndefinedUse(endVal, UndefinedUse::Operator);
    if (!IsStringValue(endVal) && !endVal.IsUndefined())
    {
        throw TemplateRuntimeError("object of type '"s + Apply<visitors::PythonTypeNameGetter>(endVal) + "' has no len()");
    }
    if (!IsStringValue(baseVal))
    {
        return TruncateNonString(baseVal, context);
    }
    return ConvertText(baseVal, [this, &baseVal, &endVal, &context](auto srcStr) {
        using CharT = typename decltype(srcStr)::value_type;
        using String = std::basic_string<CharT>;
        bool leewayGiven = false;
        auto leewayVal = this->GetArgumentValue("leeway", context, leewayGiven);
        auto length = NumericArgument(this->GetArgumentValue("length", context), "truncate", "length", NumberKind::Any);
        auto killWords = ConvertToBool(this->GetArgumentValue("killwords", context));
        auto end = GetAsSameString(srcStr, endVal).value_or(String());
        auto leeway = TruncateLeeway(leewayVal, FunctionBase::IsArgumentSet(leewayVal, leewayGiven), context);
        auto endLength = CodePointCount(end);
        // Jinja2 asserts both
        if (length < endLength || leeway < 0)
        {
            throw TemplateRuntimeError("truncate(): expected length >= len(end) and leeway >= 0");
        }

        // Port of Jinja2's do_truncate, counting code points
        auto chars = SplitCodePoints(srcStr);
        // length + leeway can overflow; length >= 0 here, so the subtraction cannot
        if (static_cast<int64_t>(chars.size()) - length <= leeway)
        {
            // The string itself, sharing its text
            return IsStringValue(baseVal) ? baseVal : InternalValue::FromText(srcStr);
        }

        // The first length - len(end) characters, which the code points split up in order
        auto kept = static_cast<size_t>(length - endLength);
        auto truncated = srcStr.substr(0, kept == 0 ? 0 : static_cast<size_t>(chars[kept - 1].data() + chars[kept - 1].size() - srcStr.data()));
        // Without killwords the last partial word goes: rsplit(" ", 1)[0]
        if (!killWords)
        {
            auto space = truncated.rfind(CharT(' '));
            if (space != std::basic_string_view<CharT>::npos)
            {
                truncated = truncated.substr(0, space);
            }
        }
        // s[:n] + end, which an undefined end fails
        CheckUndefinedUse(endVal, UndefinedUse::Arithmetic);
        // Markup + end escapes end, with the active escaper
        String guarded;
        if (baseVal.IsMarkup())
        {
            end = EscapeText<CharT>(end, context.GetRendererCallback());
            truncated = GuardCutEnd(context.GetRendererCallback()->GetPromptEscaper(), truncated, guarded);
        }
        return InternalValue::FromText<CharT>({ truncated, end });
    });
}

// Jinja2's do_truncate on a value that is not a string: it takes len(), so only a list or a
// dict can pass, and one no longer than length + leeway comes back as itself. A longer one
// fails where the string code meets it (s[:n].rsplit(), s[:n] + end)
InternalValue StringConverter::TruncateNonString(const InternalValue& baseVal, RenderContext& context)
{
    bool leewayGiven = false;
    auto leewayVal = GetArgumentValue("leeway", context, leewayGiven);
    auto length = NumericArgument(GetArgumentValue("length", context), "truncate", "length", NumberKind::Any);
    auto leeway = TruncateLeeway(leewayVal, IsArgumentSet(leewayVal, leewayGiven), context);
    int64_t endLength = 0;
    ApplyStringConverter(GetArgumentValue("end", context), [&endLength](auto endStr) -> TargetString {
        endLength = CodePointCount(std::basic_string(endStr));
        return {};
    });
    if (length < endLength || leeway < 0)
    {
        throw TemplateRuntimeError("truncate(): expected length >= len(end) and leeway >= 0");
    }

    // An undefined is empty, as Jinja2's Undefined.__len__ says
    std::optional<size_t> size;
    auto map = AsMap(baseVal);
    if (baseVal.IsUndefined())
    {
        size = 0;
    }
    else if (map && !map->GetObjectClass())
    {
        size = map->GetSize();
    }
    else if (baseVal.Kind() == ValueKind::KeyValuePair)
    {
        // A dictsort pair is a tuple of two
        size = 2;
    }
    else if (auto list = AsList(baseVal); list && !IteratorTypeName(list->GetIteratorKind()))
    {
        // A generator has no len() (docs/tasks/0401), a dict view has (docs/tasks/0489)
        size = list->GetSize();
    }
    else if (const auto* host = GetHostObject(baseVal))
    {
        // len() of an object of the host language is its own, as the length filter reads it
        size = static_cast<size_t>(host::Len(*host));
    }
    if (!size)
    {
        throw TemplateRuntimeError("object of type '"s + Apply<visitors::PythonTypeNameGetter>(baseVal) + "' has no len()");
    }
    if (static_cast<int64_t>(*size) - length <= leeway)
    {
        return baseVal;
    }
    if (map)
    {
        // A dict slice is a missing key
        throw TemplateRuntimeError("slice(None, " + std::to_string(length - endLength) + ", None)");
    }
    // The slice of a group is a plain tuple
    const auto items = AsList(baseVal);
    const std::string typeName = items && items->GetFieldNames() ? "tuple" : Apply<visitors::PythonTypeNameGetter>(baseVal);
    if (ConvertToBool(GetArgumentValue("killwords", context)))
    {
        // A range slice is a range, which has no + (docs/tasks/0401)
        if (auto list = AsList(baseVal); list && list->GetRangeInfo())
        {
            throw TemplateRuntimeError("unsupported operand type(s) for +: 'range' and 'str'");
        }
        throw TemplateRuntimeError("can only concatenate " + typeName + " (not \"str\") to " + typeName);
    }
    throw TemplateRuntimeError("'" + typeName + "' object has no attribute 'rsplit'");
}

TargetString StringConverter::ApplyIndent(const InternalValue& baseVal, RenderContext& context)
{
    return ApplyStringConverter(baseVal, [this, &context, &baseVal](auto srcStr) -> TargetString {
        using CharT = typename decltype(srcStr)::value_type;
        auto width = this->GetArgumentValue("width", context);
        // Every line gets the indentation, so the result can be far longer than either
        const auto lines = static_cast<uint64_t>(std::count(srcStr.begin(), srcStr.end(), CharT('\n'))) + 1;
        auto checkSize = [lines](uint64_t indentSize) {
            const auto maxSize = std::numeric_limits<uint64_t>::max();
            CheckSequenceSize(indentSize != 0 && lines > maxSize / indentSize ? maxSize : lines * indentSize, "an indented string");
        };
        // A string width is the indentation itself, a number counts spaces
        auto indention = GetAsSameString(srcStr, width);
        if (indention)
        {
            checkSize(indention->size());
        }
        else
        {
            // " " * width: an int or a bool, not a float or anything else
            if (!GetIf<int64_t>(&width) && !GetIf<bool>(&width) && width.Kind() != ValueKind::BigInt)
            {
                throw TemplateRuntimeError("can't multiply sequence by non-int of type '"s + Apply<visitors::PythonTypeNameGetter>(width) + "'");
            }
            const auto spaces = static_cast<uint64_t>(std::max<int64_t>(0, ConvertToInt(width)));
            checkSize(spaces);
            indention = std::basic_string<CharT>(static_cast<size_t>(spaces), ' ');
        }
        auto first = ConvertToBool(this->GetArgumentValue("first", context));
        auto blank = ConvertToBool(this->GetArgumentValue("blank", context));
        // indent of Markup trusts a string width, and turns the other line boundaries into \n, which a special can
        // contain: in prompt mode either neutralizes the result again (docs/tasks/0636)
        if constexpr (std::is_same_v<CharT, char> || std::is_same_v<CharT, wchar_t>)
        {
            const auto* prompt = context.GetRendererCallback()->GetPromptEscaper();
            if (prompt && baseVal.IsMarkup() && ((IsStringValue(width) && !width.IsMarkup()) || HasOtherLineBreak(srcStr)))
            {
                return detail::NeutralizeString(*prompt, Indent(srcStr, *indention, first, blank));
            }
        }
        return Indent(srcStr, *indention, first, blank);
    });
}

TargetString StringConverter::ApplyUrlize(const InternalValue& baseVal, RenderContext& context) // NOLINT(readability-function-cognitive-complexity): score 40, kept whole (task 0600)
{
    return ApplyStringConverter(baseVal, [this, &context, &baseVal](auto srcStr) -> TargetString { // NOLINT(readability-function-cognitive-complexity): score 26, kept whole (task 0600)
        using CharT = typename decltype(srcStr)::value_type;
        using String = std::basic_string<CharT>;
        bool limitGiven = false;
        auto limitVal = this->GetArgumentValue("trim_url_limit", context, limitGiven);
        std::optional<int64_t> limit;
        if (!IsEmpty(limitVal))
        {
            limit = ConvertToInt(limitVal);
        }

        const FilterPolicies& policies = context.GetRendererCallback()->GetFilterPolicies();
        // The rel words, plus nofollow and the policy's (urlize.rel, noopener), sorted and unique
        std::vector<String> relParts;
        std::basic_istringstream<CharT> relWords(GetAsSameString(srcStr, this->GetArgumentValue("rel", context)).value_or(String()));
        for (String word; relWords >> word;)
        {
            relParts.push_back(word);
        }
        if (ConvertToBool(this->GetArgumentValue("nofollow", context)))
        {
            relParts.push_back(AsciiString<CharT>("nofollow"));
        }
        std::basic_istringstream<CharT> policyWords(ConvertString<String>(policies.urlizeRel));
        for (String word; policyWords >> word;)
        {
            relParts.push_back(word);
        }
        std::sort(relParts.begin(), relParts.end());
        relParts.erase(std::unique(relParts.begin(), relParts.end()), relParts.end());
        String rel;
        for (auto& part : relParts)
        {
            rel += (rel.empty() ? String() : String(1, ' ')) + part;
        }

        bool targetGiven = false;
        auto targetVal = this->GetArgumentValue("target", context, targetGiven);
        auto target = GetAsSameString(srcStr, targetVal).value_or(String());
        // None or unset: the policy's target. An undefined one that is passed is no None: it adds no target
        if (!FunctionBase::IsArgumentSet(targetVal, targetGiven) && policies.urlizeTarget)
        {
            target = ConvertString<String>(*policies.urlizeTarget);
        }

        std::vector<String> extraSchemes;
        InternalValue pairStorage;
        bool schemesGiven = false;
        auto schemesVal = this->GetArgumentValue("extra_schemes", context, schemesGiven);
        // A string is iterated too, one scheme per character, none of them valid
        if (auto text = GetAsSameString(srcStr, schemesVal); text && !text->empty())
        {
            context.GetRendererCallback()->ThrowRuntimeError(ErrorCode::InvalidValueType, ValuesList{});
        }
        // Any other iterable gives its items (a dict its keys); anything else is no iterable.
        // Each is checked as it is read, so a long iterable stops at its first bad item
        auto addSchemeText = [&context, &extraSchemes](std::optional<String> str) {
            if (!str || !Urlizer<CharT>::IsValidScheme(*str))
            {
                context.GetRendererCallback()->ThrowRuntimeError(ErrorCode::InvalidValueType, ValuesList{});
            }
            CheckSequenceSize(extraSchemes.size() + 1, "a list");
            extraSchemes.push_back(std::move(*str));
        };
        auto addScheme = [&srcStr, &addSchemeText](const InternalValue& scheme) { addSchemeText(GetAsSameString(srcStr, scheme)); };
        if (!FunctionBase::IsArgumentSet(schemesVal, schemesGiven))
        {
            // None or unset: the policy's schemes (urlize.extra_schemes), checked like the argument
            for (const auto& scheme : policies.urlizeExtraSchemes)
            {
                addSchemeText(ConvertString<String>(scheme));
            }
        }
        else if (auto map = AsMap(schemesVal))
        {
            for (const auto& entry : map->GetEntries())
            {
                addScheme(entry.key);
            }
        }
        else if (const auto list = AsList(PairAsTuple(schemesVal, pairStorage)))
        {
            for (const auto& item : *list)
            {
                addScheme(item);
            }
        }
        else if (!IsEmpty(schemesVal) && !GetAsSameString(srcStr, schemesVal))
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "'"s + Apply<visitors::PythonTypeNameGetter>(schemesVal) + "' object is not iterable");
        }

        // Python slices each URL with the limit, which fails for an undefined one (docs/tasks/0310)
        return Urlizer<CharT>(limit, rel, target, std::move(extraSchemes), limitGiven ? limitVal : InternalValue())(srcStr, baseVal.IsMarkup());
    });
}

TargetString StringConverter::ApplyCenter(const InternalValue& baseVal, RenderContext& context)
{
    return ApplyStringConverter(baseVal, [this, &context](auto srcStr) -> TargetString {
        auto width = NumericArgument(this->GetArgumentValue("width", context), "center", "width", NumberKind::Int);
        auto str = std::basic_string(srcStr);
        auto length = CodePointCount(str);
        if (length >= width)
        {
            return str;
        }
        // CPython's str.center puts the odd space on the left only when width is odd too
        CheckSequenceSize(static_cast<uint64_t>(width), "a centered string");
        auto margin = width - length;
        auto left = (margin / 2) + (margin & width & 1);
        str.insert(0, static_cast<size_t>(left), ' ');
        str.append(static_cast<size_t>(margin - left), ' ');
        return TargetString(std::move(str));
    });
}

TargetString StringConverter::ApplyWordWrap(const InternalValue& baseVal, RenderContext& context)
{
    return ApplyStringConverter(baseVal, [this, &context](auto srcStr) -> TargetString {
        using CharT = typename decltype(srcStr)::value_type;
        // A float width compares like its floor, but textwrap fails slicing a long word with it
        auto widthVal = this->GetArgumentValue("width", context);
        const auto* floatWidth = GetIf<double>(&widthVal);
        auto width = NumericArgument(widthVal, "wordwrap", "width", NumberKind::Any);
        auto breakLongWords = ConvertToBool(this->GetArgumentValue("break_long_words", context));
        auto breakOnHyphens = ConvertToBool(this->GetArgumentValue("break_on_hyphens", context));
        // Jinja2 wraps with the environment's newline_sequence unless wrapstring is given
        auto* callback = context.GetRendererCallback();
        const std::string newline = callback ? callback->GetSettings().newlineSequence : "\n"s;
        const auto wrapStringVal = this->GetArgumentValue("wrapstring", context);
        // wrapstring.join(...), which an undefined wrapstring has not
        CheckUndefinedUse(wrapStringVal, UndefinedUse::Method);
        auto wrapString = GetAsSameString(srcStr, wrapStringVal).value_or(std::basic_string<CharT>(newline.begin(), newline.end()));
        // Python raises "invalid width", except for an empty text it returns early
        if ((floatWidth ? *floatWidth <= 0 : width <= 0) && !srcStr.empty())
        {
            context.GetRendererCallback()->ThrowRuntimeError(ErrorCode::InvalidValueType, ValuesList{});
        }
        return WordWrap(srcStr, width, breakLongWords, wrapString, breakOnHyphens, floatWidth != nullptr);
    });
}

InternalValue StringConverter::MapChars(const InternalValue& baseVal) const
{
    switch (m_mode)
    {
    case UpperMode:
        return ConvertText(baseVal, [](auto str) { return MapCase<true, false>(str); });
    case LowerMode:
        return ConvertText(baseVal, [](auto str) { return MapCase<false, false>(str); });
    default:
        return ConvertText(baseVal, [](auto str) { return MapCase<false, true>(str); });
    }
}

int64_t StringConverter::WordCount(const InternalValue& baseVal)
{
    // Jinja2 counts the matches of \w+ in the str() of the value, by code point
    int64_t wc = 0;
    ApplyStringConverter(baseVal, [&wc](auto srcStr) -> TargetString {
        bool inWord = false;
        ForEachCodePoint(srcStr, [&wc, &inWord](auto ch) {
            const bool isWord = unicode::IsWordChar(CodePointValue(ch));
            wc += isWord && !inWord ? 1 : 0;
            inWord = isWord;
        });
        return {};
    });
    return wc;
}

// Markup's own string methods return Markup, as do truncate's slice and concatenation;
// urlize returns Markup under autoescape
bool StringConverter::ReturnsMarkup(const InternalValue& baseVal, RenderContext& context) const
{
    switch (m_mode)
    {
    case UpperMode:
    case LowerMode:
    case CapitalMode:
    case TrimMode:
    case CenterMode:
    case IndentMode:
    case TruncateMode:
        return baseVal.IsMarkup();
    case UrlizeMode:
        return context.IsAutoescape();
    default:
        return false;
    }
}

// The modes that return a string, Markup or not as ReturnsMarkup says
InternalValue StringConverter::Convert(const InternalValue& baseVal, RenderContext& context)
{
    switch (m_mode)
    {
    case TrimMode:
        return ConvertText(baseVal, [this, &context](auto srcStr) {
            bool charsGiven = false;
            const auto charsVal = this->GetArgumentValue("chars", context, charsGiven);
            auto chars = GetAsSameString(srcStr, charsVal);
            // An undefined argument is Python's Undefined object, no str (docs/tasks/0310)
            if (!chars && FunctionBase::IsArgumentSet(charsVal, charsGiven))
            {
                throw TemplateRuntimeError("strip arg must be None or str");
            }
            return InternalValue::FromText(PythonStrip(srcStr, chars));
        });
    case TitleMode:
        return ConvertText(baseVal, [](auto srcStr) { return TitleCase(srcStr); });
    case UpperMode:
    case LowerMode:
    case CapitalMode:
        return MapChars(baseVal);
    case TruncateMode:
        return ApplyTruncate(baseVal, context);
    case IndentMode:
        return InternalValue(ApplyIndent(baseVal, context));
    case UrlizeMode:
        return InternalValue(ApplyUrlize(baseVal, context));
    case StriptagsMode:
        return InternalValue(ApplyStringConverter(baseVal, [](auto srcStr) -> TargetString { return StripTags(srcStr); }));
    case CenterMode:
        return InternalValue(ApplyCenter(baseVal, context));
    case WordWrapMode:
        return InternalValue(ApplyWordWrap(baseVal, context));
    case CamelMode:
    {
        const bool upperFirst = ConvertToBool(this->GetArgumentValue("upper_first", context));
        return ConvertText(baseVal, [upperFirst](auto srcStr) { return Camelize(srcStr, upperFirst); });
    }
    case UnderscoreMode:
        return ConvertText(baseVal, [](auto srcStr) { return Underscorize(srcStr); });
    case EscapeCppMode:
        return InternalValue(ApplyStringConverter(baseVal, [](auto srcStr) -> TargetString { return EscapeCpp(srcStr); }));
    default:
        return InternalValue(TargetString());
    }
}

InternalValue StringConverter::Filter(const InternalValue& baseVal, RenderContext& context) // NOLINT(readability-function-cognitive-complexity): score 29, kept whole (task 0600)
{
    if (const auto* undef = GetIf<UndefinedValue>(&baseVal))
    {
        // indent appends to the value and wordwrap calls its methods, which Undefined lacks;
        // truncate takes its len(), which only StrictUndefined refuses
        if (m_mode == IndentMode || m_mode == WordWrapMode)
        {
            CheckUndefinedUse(baseVal, UndefinedUse::Method);
        }
        CheckStrictUndefined(*undef);
    }
    else if (m_mode == IndentMode && !IsStringValue(baseVal))
    {
        // indent appends "\n" to its value before any str() call: only a string takes it,
        // and a list that does has no splitlines()
        const std::string typeName = Apply<visitors::PythonTypeNameGetter>(baseVal);
        if (baseVal.Kind() == ValueKind::List)
        {
            throw TemplateRuntimeError("'" + typeName + "' object has no attribute 'splitlines'");
        }
        throw TemplateRuntimeError("unsupported operand type(s) for +=: '" + typeName + "' and 'str'");
    }
    else if (m_mode == WordWrapMode && !GetAsSameString(std::string(), baseVal))
    {
        // wordwrap calls the value's splitlines(), which only a string has
        throw TemplateRuntimeError("'"s + Apply<visitors::PythonTypeNameGetter>(baseVal) + "' object has no attribute 'splitlines'");
    }
    // safe, striptags and forceescape take __html__() of an object that has it, as Jinja2's do
    if (m_mode == SafeMode || m_mode == StriptagsMode || m_mode == ForceEscapeMode)
    {
        if (const auto* host = GetHostObject(baseVal); host && host->IsMarkupLike())
        {
            return Filter(host::Html(*host, context.GetRendererCallback()->IsWideTarget()), context);
        }
        // A template module's __html__ is its output (docs/tasks/0309)
        if (const auto map = AsMap(baseVal); map && map->GetStrValue())
        {
            return Filter(InternalValue(*map->GetStrValue()).SetMarkup(), context);
        }
    }
    switch (m_mode)
    {
    case SafeMode:
    {
        if (!IsStringValue(baseVal))
        {
            return MakeMarkup(baseVal, context.GetRendererCallback());
        }
        InternalValue result = baseVal;
        result.SetMarkup();
        return result;
    }
    case ToStringMode:
        if (baseVal.IsMarkup())
        {
            return baseVal;
        }
        return context.GetRendererCallback()->GetAsTargetString(baseVal);
    case EscapeHtmlMode:
        return MarkupEscape(baseVal, context.GetRendererCallback());
    case ForceEscapeMode:
    {
        InternalValue val = baseVal;
        val.SetMarkup(false);
        return MarkupEscape(val, context.GetRendererCallback());
    }
    case UrlEncodeMode:
        return ApplyUrlEncode(baseVal, context);
    case IndentMode:
    case UrlizeMode:
    case LowerMode:
    case UpperMode:
    case CapitalMode:
    case TitleMode:
    case CenterMode:
    case TrimMode:
    case ReplaceMode:
    case WordCountMode:
    case StriptagsMode:
    case CamelMode:
    case UnderscoreMode:
    case EscapeCppMode:
        // These filters convert any value with str() first
        if (!IsStringValue(baseVal))
        {
            return Filter(InternalValue(context.GetRendererCallback()->GetAsTargetString(baseVal)), context);
        }
        break;
    default:
        break;
    }

    if (m_mode == WordCountMode)
    {
        return InternalValue(WordCount(baseVal));
    }
    if (m_mode == ReplaceMode)
    {
        return ApplyReplace(baseVal, context);
    }
    InternalValue resultVal = Convert(baseVal, context);
    const bool markup = ReturnsMarkup(baseVal, context);
    // urlize writes HTML, which is Markup for HTML: in prompt mode it is neutralized first (docs/tasks/0358)
    auto* callback = context.GetRendererCallback();
    if (const auto* prompt = callback->GetPromptEscaper(); prompt && markup && m_mode == UrlizeMode)
    {
        return detail::PromptEscape(resultVal, *prompt, callback);
    }
    // Prompt mode: trim of Markup can cut off an edge separator, and a letter outside ASCII can change case into one a
    // pattern matches (docs/tasks/0636)
    if (const auto* prompt = callback->GetPromptEscaper(); prompt && markup)
    {
        if (m_mode == TrimMode)
        {
            return detail::PromptGuardPart(baseVal, resultVal.SetMarkup(), *prompt);
        }
        if (m_mode == UpperMode || m_mode == LowerMode || m_mode == CapitalMode)
        {
            return detail::PromptRecheckCase(baseVal, resultVal.SetMarkup(), *prompt, callback);
        }
    }
    resultVal.SetMarkup(markup);
    return resultVal;
}

} // namespace filters
} // namespace v2
} // namespace jinja2

namespace jinja2
{
inline namespace v2
{
namespace detail
{
namespace
{
// The code points of str.lower(), final sigma included
template<typename CharT>
std::vector<uint32_t> LowerCodePoints(std::basic_string_view<CharT> str)
{
    const CaseChars<CharT> chars(str);
    std::vector<uint32_t> result;
    result.reserve(chars.cps.size());
    for (size_t idx = 0; idx != chars.cps.size(); ++idx)
    {
        if (chars.cps[idx] == 0x3A3)
        {
            result.push_back(IsFinalSigma(chars.cps, 0, chars.cps.size(), idx) ? 0x3C2U : 0x3C3U);
            continue;
        }
        uint32_t mapped[3];
        const auto count = unicode::ToLower(chars.cps[idx], mapped);
        result.insert(result.end(), std::begin(mapped), std::begin(mapped) + static_cast<std::ptrdiff_t>(count));
    }
    return result;
}

template<typename CharT>
int CompareLower(std::basic_string_view<CharT> left, std::basic_string_view<CharT> right)
{
    const auto l = LowerCodePoints(left);
    const auto r = LowerCodePoints(right);
    if (l == r)
    {
        return 0;
    }
    return std::lexicographical_compare(l.begin(), l.end(), r.begin(), r.end()) ? -1 : 1;
}
} // namespace

void LowerUtf8Unicode(std::string_view str, std::string& out)
{
    out.clear();
    const CaseChars<char> chars(str);
    AppendLower(out, chars, 0, 0, chars.cps.size());
}

void LowerWideUnicode(std::wstring_view str, std::wstring& out)
{
    out.clear();
    const CaseChars<wchar_t> chars(str);
    AppendLower(out, chars, 0, 0, chars.cps.size());
}

int CompareLowerUnicode(std::string_view left, std::string_view right)
{
    return CompareLower(left, right);
}

int CompareLowerUnicode(std::wstring_view left, std::wstring_view right)
{
    return CompareLower(left, right);
}
} // namespace detail
} // namespace v2
} // namespace jinja2
