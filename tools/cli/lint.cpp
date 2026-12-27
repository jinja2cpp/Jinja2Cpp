#include "lint.h"

#include <cstddef>

namespace jinja2::cli
{
namespace
{

bool IsIdentStart(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || static_cast<unsigned char>(c) >= 0x80;
}

bool IsIdentChar(char c)
{
    return IsIdentStart(c) || (c >= '0' && c <= '9');
}

bool IsSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

class Scanner
{
public:
    explicit Scanner(std::string_view source)
        : m_src(source)
    {
    }

    std::vector<NameUse> Run()
    {
        std::size_t i = 0;
        while (i < m_src.size())
        {
            if (m_src[i] != '{' || i + 1 >= m_src.size())
            {
                ++i;
                continue;
            }
            const char kind = m_src[i + 1];
            if (kind == '#')
            {
                i = SkipPast(i + 2, "#}");
            }
            else if (kind == '%')
            {
                i = Statement(i + 2);
            }
            else if (kind == '{')
            {
                i = Body(i + 2, '}');
            }
            else
            {
                ++i;
            }
        }
        return std::move(m_uses);
    }

private:
    std::size_t SkipPast(std::size_t from, std::string_view end) const
    {
        const std::size_t pos = m_src.find(end, from);
        return pos == std::string_view::npos ? m_src.size() : pos + end.size();
    }

    std::size_t SkipSpace(std::size_t i) const
    {
        while (i < m_src.size() && IsSpace(m_src[i]))
        {
            ++i;
        }
        return i;
    }

    // A filter or test name may be dotted (`length.nosuch`): the engine takes it as one name
    std::string_view DottedNameAt(std::size_t i) const
    {
        std::size_t end = i + WordAt(i).size();
        while (end + 1 < m_src.size() && m_src[end] == '.' && IsIdentStart(m_src[end + 1]))
        {
            end += 1 + WordAt(end + 1).size();
        }
        return m_src.substr(i, end - i);
    }

    std::string_view WordAt(std::size_t i) const
    {
        std::size_t end = i;
        while (end < m_src.size() && IsIdentChar(m_src[end]))
        {
            ++end;
        }
        return m_src.substr(i, end - i);
    }

    // A statement tag: a `raw` block is skipped to its end tag, anything else is scanned
    std::size_t Statement(std::size_t i)
    {
        std::size_t start = i;
        if (start < m_src.size() && (m_src[start] == '-' || m_src[start] == '+'))
        {
            ++start;
        }
        start = SkipSpace(start);
        if (WordAt(start) == "raw")
        {
            std::size_t pos = start + 3;
            while (true)
            {
                pos = m_src.find("{%", pos);
                if (pos == std::string_view::npos)
                {
                    return m_src.size();
                }
                std::size_t word = pos + 2;
                if (word < m_src.size() && (m_src[word] == '-' || m_src[word] == '+'))
                {
                    ++word;
                }
                word = SkipSpace(word);
                if (WordAt(word) == "endraw")
                {
                    return SkipPast(word, "%}");
                }
                pos += 2;
            }
        }
        return Body(i, '%');
    }

    unsigned LineAt(std::size_t pos)
    {
        // Lines are counted forward only: the scan visits positions in order
        while (m_countedTo < pos)
        {
            if (m_src[m_countedTo] == '\n')
            {
                ++m_line;
                m_lineStart = m_countedTo + 1;
            }
            ++m_countedTo;
        }
        return m_line;
    }

    // linePos is the position whose line is reported: Jinja2 gives a test the line of its `is`
    void Add(bool isTest, std::size_t pos, std::string_view name, std::size_t linePos)
    {
        NameUse use;
        use.isTest = isTest;
        use.name = std::string(name);
        use.line = LineAt(linePos);
        const std::size_t lineStart = m_lineStart;
        // The column is the name's when it is on that line, else the `is`'s
        use.column = static_cast<unsigned>((LineAt(pos) == use.line ? pos : linePos) - lineStart + 1);
        m_uses.push_back(std::move(use));
    }

    // The expression text of a tag, up to its end delimiter (`}}` or `%}`, outside strings and braces)
    std::size_t Body(std::size_t i, char endChar)
    {
        int depth = 0;
        while (i < m_src.size())
        {
            const char c = m_src[i];
            if (c == '\'' || c == '"')
            {
                i = SkipString(i);
            }
            else if (c == '{')
            {
                ++depth;
                ++i;
            }
            else if (c == endChar && depth == 0 && i + 1 < m_src.size() && m_src[i + 1] == '}')
            {
                return i + 2;
            }
            else if (c == '}')
            {
                if (depth > 0)
                {
                    --depth;
                }
                ++i;
            }
            else if (c == '|')
            {
                i = AfterPipe(i + 1);
            }
            else if (IsIdentStart(c))
            {
                i = Word(i);
            }
            else if (c >= '0' && c <= '9')
            {
                // A number, with its exponent and suffix letters, is not a word
                while (i < m_src.size() && (IsIdentChar(m_src[i]) || m_src[i] == '.'))
                {
                    ++i;
                }
            }
            else
            {
                ++i;
            }
        }
        return i;
    }

    std::size_t SkipString(std::size_t i) const
    {
        const char quote = m_src[i++];
        while (i < m_src.size() && m_src[i] != quote)
        {
            i += m_src[i] == '\\' ? std::size_t{ 2 } : std::size_t{ 1 };
        }
        return i < m_src.size() ? i + 1 : m_src.size();
    }

    std::size_t AfterPipe(std::size_t i)
    {
        const std::size_t name = SkipSpace(i);
        if (name < m_src.size() && IsIdentStart(m_src[name]))
        {
            const std::string_view word = DottedNameAt(name);
            Add(false, name, word, name);
            return name + word.size();
        }
        return i;
    }

    std::size_t Word(std::size_t i)
    {
        const std::string_view word = WordAt(i);
        const std::size_t next = i + word.size();
        // `q. is` is the attribute too: look back over white space for the dot
        std::size_t before = i;
        while (before > 0 && IsSpace(m_src[before - 1]))
        {
            --before;
        }
        const bool attribute = before > 0 && m_src[before - 1] == '.';
        if (word != "is" || attribute)
        {
            return next;
        }
        std::size_t name = SkipSpace(next);
        if (name == next)
        {
            return next;
        }
        if (name < m_src.size() && WordAt(name) == "not")
        {
            const std::size_t afterNot = SkipSpace(name + 3);
            if (afterNot == name + 3)
            {
                return next;
            }
            name = afterNot;
        }
        if (name < m_src.size() && IsIdentStart(m_src[name]))
        {
            const std::string_view test = DottedNameAt(name);
            Add(true, name, test, i);
            return name + test.size();
        }
        return next;
    }

    std::string_view m_src;
    std::vector<NameUse> m_uses;
    std::size_t m_countedTo = 0;
    std::size_t m_lineStart = 0;
    unsigned m_line = 1;
};

} // namespace

std::vector<NameUse> ScanFilterAndTestNames(std::string_view source)
{
    return Scanner(source).Run();
}

} // namespace jinja2::cli
