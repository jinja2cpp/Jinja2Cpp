#ifndef JINJA2CPP_SRC_LEXER_H
#define JINJA2CPP_SRC_LEXER_H

#include "internal_value.h"
#include "lexertk.h"
#include "unicode_tables.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace jinja2
{
inline namespace v2
{
struct CharRange
{
    size_t startOffset;
    size_t endOffset;
    [[nodiscard]] auto size() const { return endOffset - startOffset; }
};

enum class Keyword
{
    Unknown,

    // Keywords
    LogicalOr,
    LogicalAnd,
    LogicalNot,
    True,
    False,
    None,
    In,
    Is,
    For,
    Endfor,
    If,
    Else,
    ElIf,
    EndIf,
    Block,
    EndBlock,
    Extends,
    Macro,
    EndMacro,
    Call,
    EndCall,
    Filter,
    EndFilter,
    Autoescape,
    EndAutoescape,
    Set,
    EndSet,
    Include,
    Import,
    Recursive,
    Scoped,
    With,
    EndWith,
    Without,
    Ignore,
    Missing,
    Context,
    From,
    As,
    Do,
};

struct Token
{
    // One-character operators are their character; the rest count up from Eof
    enum Type // NOLINT(readability-enum-initial-value)
    {
        Unknown,

        // One-symbol operators
        Lt = '<',
        Gt = '>',
        Plus = '+',
        Minus = '-',
        Percent = '%',
        Mul = '*',
        Div = '/',
        LBracket = '(',
        RBracket = ')',
        LSqBracket = '[',
        RSqBracket = ']',
        LCrlBracket = '{',
        RCrlBracket = '}',
        Assign = '=',
        Comma = ',',
        Colon = ':',
        Eof = 256,

        // General
        Identifier,
        IntegerNum,
        FloatNum,
        String,

        // Operators
        Equal,
        NotEqual,
        LessEqual,
        GreaterEqual,
        StarStar,
        DashDash,
        MulMul,
        DivDiv,
        True,
        False,
        None,

        // Keywords
        LogicalOr,
        LogicalAnd,
        LogicalNot,
        In,
        Is,
        For,
        Endfor,
        If,
        Else,
        ElIf,
        EndIf,
        Block,
        EndBlock,
        Extends,
        Macro,
        EndMacro,
        Call,
        EndCall,
        Filter,
        EndFilter,
        Autoescape,
        EndAutoescape,
        Set,
        EndSet,
        Include,
        Import,
        Recursive,
        Scoped,
        With,
        EndWith,
        Without,
        Ignore,
        Missing,
        Context,
        From,
        As,
        Do,

        // Template control
        CommentBegin,
        CommentEnd,
        RawBegin,
        RawEnd,
        MetaBegin,
        MetaEnd,
        StmtBegin,
        StmtEnd,
        ExprBegin,
        ExprEnd,
    };

    Type type = Unknown;
    // What the text of a symbol token is as a keyword, found once by the lexer
    Keyword keyword = Keyword::Unknown;
    // The value of a literal is read from here when the parser asks (LexScanner::GetValue): the
    // token stays trivial to copy and to drop
    CharRange range = { 0, 0 };

    [[nodiscard]] bool IsEof() const
    {
        return type == Eof;
    }

    bool operator==(char ch) const
    {
        return type == ch;
    }

    bool operator==(Type t) const
    {
        return type == t;
    }

    template<typename T>
    bool operator!=(T v) const
    {
        return !(*this == v);
    }
};


struct LexerHelper
{
    virtual ~LexerHelper() = default;
    virtual std::string GetAsString(const CharRange& range) = 0;
    // The text of a narrow template, null for a wide one: LexScanner::GetAsView reads names from it
    [[nodiscard]] virtual const char* NarrowSource() const = 0;
    // A wide template's text converted to UTF-8; valid until the next call
    virtual std::string_view GetAsConvertedView(const CharRange& range) = 0;
    // The value of a string or number literal
    virtual InternalValue GetAsValue(const CharRange& range, Token::Type type) = 0;
    // Whether GetAsValue met a string literal with a malformed escape sequence since the last
    // call; the flag is cleared
    virtual bool TakeLiteralError() = 0;
    virtual Keyword GetKeyword(const CharRange& range) = 0;
    // The line, from 1, of the source offset
    virtual unsigned GetLineNumber(size_t offset) = 0;
    // Where the offset is, as Jinja2 words it in a message: `line 3`, or `line 3 in 'name'` for a named template.
    // The text goes to `out`, from a buffer on the stack for a name that fits (a parse that succeeds allocates nothing)
    virtual void PositionText(std::size_t offset, FunctionRef<void(std::string_view)> out) = 0;
};

using TokensList = std::vector<Token>;

// A numeric literal as the lexer has checked it: an int (a big integer beyond int64), or a
// double when it is not an integer
InternalValue ParseNumberLiteral(std::string number);

// The class of a template unit in a tag, as bits, one table load per unit: an ASCII unit by
// its table row, any other unit (UTF-8 lead and continuation bytes, wide units above 0x7F) is
// NonAscii. The locale never decides a class
namespace char_class
{
enum : uint8_t
{
    Operator = 1,
    NameStart = 2,
    NameContinue = 4,
    Digit = 8,
    Quote = 16,
    NonAscii = 32,
};

// A template unit as an unsigned number. A narrow unit goes through unsigned char, so a
// high byte is never sign-extended on its way to a wider type
template<typename CharT>
[[nodiscard]] constexpr auto CodeUnit(CharT ch) noexcept
{
    if constexpr (sizeof(CharT) == 1)
    {
        return static_cast<unsigned char>(ch);
    }
    else
    {
        return static_cast<std::make_unsigned_t<CharT>>(ch);
    }
}

constexpr std::array<uint8_t, 256> MakeTable()
{
    std::array<uint8_t, 256> table{};
    for (const char ch : std::string_view("+-*/^<>=,!()[]{}%:?&|;~"))
    {
        table[static_cast<unsigned char>(ch)] = Operator;
    }
    for (unsigned ch = 'a'; ch <= 'z'; ++ch)
    {
        table[ch] = NameStart | NameContinue;
        table[ch - 'a' + 'A'] = NameStart | NameContinue;
    }
    for (unsigned ch = '0'; ch <= '9'; ++ch)
    {
        table[ch] = NameContinue | Digit;
    }
    table['_'] = NameStart | NameContinue;
    table['\''] = Quote;
    table['"'] = Quote;
    for (unsigned ch = 0x80; ch < 0x100; ++ch)
    {
        table[ch] = NonAscii;
    }
    return table;
}

inline constexpr std::array<uint8_t, 256> kTable = MakeTable();

template<typename CharT>
constexpr uint8_t Of(CharT ch)
{
    const auto unit = CodeUnit(ch);
    if constexpr (sizeof(CharT) == 1)
    {
        return kTable[unit];
    }
    else
    {
        return unit < 0x80 ? kTable[unit] : uint8_t{ NonAscii };
    }
}
} // namespace char_class

// The lexer of a tag's body (docs/tasks/0142). It reads the template source in place and makes
// the parser's tokens straight away. LexToEnd also finds where the tag ends, so the splitter does
// not scan a tag before it is lexed. `Helper` gives the keyword a name is (GetKeyword).
template<typename CharT, typename Helper>
class TagLexer
{
public:
    TagLexer(std::basic_string_view<CharT> source, Helper& helper, TokensList& tokens)
        : m_src(source)
        , m_helper(helper)
        , m_tokens(tokens)
    {
        m_tokens.clear();
    }

    // Lexes [begin, end) as a whole; false on a lexing error
    bool LexRange(size_t begin, size_t end)
    {
        // A tag whose start modifier is also the first character of its end delimiter, as in
        // `{{-}` with the end `-}`, ends before its body starts
        if (end < begin)
        {
            return false;
        }
        m_base = begin;
        for (size_t pos = SkipWhitespace(begin, end); pos != end; pos = SkipWhitespace(m_next, end))
        {
            if (!ScanToken(pos, end, m_tokens.emplace_back()))
            {
                return false;
            }
        }
        PushEof(end);
        return true;
    }

    // `-` before an end delimiter strips whitespace; `+` keeps it, but only where `plusModifier` allows
    static bool IsEndModifier(CharT ch, bool plusModifier) { return ch == '-' || (plusModifier && ch == '+'); }

    // Lexes from `begin` up to the first `end` delimiter, or `-` (and, where `plusModifier` is set,
    // `+`) and the delimiter, that starts a token outside brackets, as Jinja2 finds the end of a
    // tag; Jinja2 has `+%}` but no `+}}`. Returns where the
    // delimiter itself starts, or npos when the splitter has to find the end by its own scan:
    // after a lexing error, and in a tag that runs to the end of the template. Only for
    // an `end` that cannot start inside a token (UsableEnd). Out of line, so that ScanToken is
    // inlined into its loop rather than LexToEnd into the parser (4-5% of Load).
    JINJA2CPP_OUTLINE_INLINE size_t LexToEnd(size_t begin, std::basic_string_view<CharT> end, bool plusModifier)
    {
        m_base = begin;
        const auto size = m_src.size();
        unsigned balance = 0;
        for (size_t pos = SkipWhitespace(begin, size);; pos = SkipWhitespace(m_next, size))
        {
            if (pos == size)
            {
                return std::basic_string_view<CharT>::npos;
            }
            if (balance == 0)
            {
                const auto ch = m_src[pos];
                if (IsEndModifier(ch, plusModifier) && IsAt(pos + 1, end))
                {
                    PushEof(pos);
                    return pos + 1;
                }
                if (IsAt(pos, end))
                {
                    PushEof(pos);
                    return pos;
                }
            }
            auto& tok = m_tokens.emplace_back();
            if (!ScanToken(pos, size, tok))
            {
                return std::basic_string_view<CharT>::npos;
            }
            // A tag that is never closed would be lexed to the end of the template before the
            // splitter's own scan reports it: check for an end delimiter once the tag is long
            if (m_tokens.size() == LongTag && m_src.find(end, m_next) == std::basic_string_view<CharT>::npos)
            {
                return std::basic_string_view<CharT>::npos;
            }
            if (tok.type == '(' || tok.type == '[' || tok.type == '{')
            {
                ++balance;
            }
            else if ((tok.type == ')' || tok.type == ']' || tok.type == '}') && balance != 0)
            {
                --balance;
            }
        }
    }

    // Whether LexToEnd can find `end`: every place outside a string literal where it may match
    // has to be where a token starts, so that the scan by characters the splitter did before
    // finds the same end. That holds unless `end` starts with a character that can be inside a
    // token: of a name, a number, a two-character operator or a modifier.
    static bool UsableEnd(std::basic_string_view<CharT> end)
    {
        if (end.empty())
        {
            return false;
        }
        const auto ch = end[0];
        if (!traits::is_ascii(ch) || traits::is_letter_or_digit(ch) || traits::is_whitespace(ch))
        {
            return false;
        }
        // A switch, which compiles to a bit test: every Load asks this of two delimiters (docs/tasks/0711)
        switch (static_cast<char>(ch))
        {
        case '_':
        case '.':
        case '=':
        case '<':
        case '>':
        case '*':
        case '/':
        case '-':
        case '+':
        case '\'':
        case '"':
        case '\\':
            return false;
        default:
            return true;
        }
    }

private:
    using traits = detail::lexertk::details::lexer_traits<CharT>;

    // Jinja2's whitespace_re is `\s+`: Python's whitespace, Unicode included (docs/tasks/0447)
    [[nodiscard]] size_t SkipWhitespace(size_t pos, size_t end) const
    {
        while (pos != end)
        {
            const auto unit = char_class::CodeUnit(m_src[pos]);
            if (unit == ' ' || (unit >= '\t' && unit <= '\r'))
            {
                ++pos;
                continue;
            }
            // U+001C-U+001F and the non-ASCII spaces; rare, so out of line
            const size_t len = unit >= 0x80 || (unit >= 0x1C && unit <= 0x1F) ? OtherSpaceLength(pos, end) : 0;
            if (len == 0)
            {
                break;
            }
            pos += len;
        }
        return pos;
    }

    // The length of the space other than ' ' and \t-\r at `pos`, or 0
    [[nodiscard]] JINJA2CPP_OUTLINE_INLINE size_t OtherSpaceLength(size_t pos, size_t end) const
    {
        const auto unit = char_class::CodeUnit(m_src[pos]);
        if constexpr (sizeof(CharT) == 1)
        {
            if (unit >= 0x80)
            {
                return Utf8SpaceLength(pos, end);
            }
        }
        return unicode::IsSpace(static_cast<uint32_t>(unit)) ? 1 : 0;
    }

    // The length of the UTF-8 sequence at `pos` if it is a space, or 0. Every Unicode space is in
    // the BMP: a two- or three-byte sequence
    [[nodiscard]] size_t Utf8SpaceLength(size_t pos, size_t end) const
    {
        const auto lead = static_cast<unsigned char>(m_src[pos]);
        if (lead < 0xC2 || lead >= 0xF0)
        {
            return 0;
        }
        const size_t len = lead >= 0xE0 ? 3 : 2;
        if (len > end - pos)
        {
            return 0;
        }
        uint32_t cp = lead & (0x7FU >> len);
        for (size_t idx = 1; idx != len; ++idx)
        {
            const auto next = static_cast<unsigned char>(m_src[pos + idx]);
            if ((next & 0xC0) != 0x80)
            {
                return 0;
            }
            cp = (cp << 6) | (next & 0x3FU);
        }
        // An overlong form is not a space
        return cp >= (len == 3 ? 0x800U : 0x80U) && unicode::IsSpace(cp) ? len : 0;
    }

    // Delimiters are short and the first character decides most calls: no compare call
    [[nodiscard]] bool IsAt(size_t pos, std::basic_string_view<CharT> str) const
    {
        if (str.size() > m_src.size() - pos || m_src[pos] != str[0])
        {
            return false;
        }
        for (size_t idx = 1; idx < str.size(); ++idx)
        {
            if (m_src[pos + idx] != str[idx])
            {
                return false;
            }
        }
        return true;
    }

    void PushEof(size_t pos)
    {
        auto& eof = m_tokens.emplace_back();
        eof.type = Token::Eof;
        eof.range = { pos, pos };
    }

    // The token that starts at `pos` (not whitespace), lexed up to `end` at most; false on a
    // lexing error. m_next gets where the next one may start. Inlined in the two loops that lex
    // a tag, the hottest code of a load
    JINJA2CPP_HOT_INLINE bool ScanToken(size_t pos, size_t end, Token& tok)
    {
        const auto cls = char_class::Of(m_src[pos]);
        if (cls & char_class::Operator)
        {
            return ScanOperator(pos, end, tok);
        }
        if (cls & char_class::NameStart)
        {
            auto last = pos + 1;
            uint8_t next = 0;
            while (last != end && ((next = char_class::Of(m_src[last])) & char_class::NameContinue))
            {
                ++last;
            }
            // A name with a character above ASCII goes on out of line, so this stays inlined
            if (last != end && (next & char_class::NonAscii))
            {
                return ScanNonAsciiName(pos, last, end, tok);
            }
            SetSymbol(pos, last, tok);
            return true;
        }
        if (m_src[pos] == '.')
        {
            // Python has no .5 literal: the dot is an attribute or subscript operator
            return ScanOperator(pos, end, tok);
        }
        if (cls & char_class::Digit)
        {
            return ScanNumber(pos, end, tok);
        }
        if (cls & char_class::Quote)
        {
            return ScanString(pos, end, tok);
        }
        return (cls & char_class::NonAscii) && ScanNonAsciiName(pos, pos, end, tok);
    }

    // Jinja2's numbers start with an ASCII digit: the locale's classes (MSVC's iswdigit takes
    // U+0663) do not decide one
    static bool IsAsciiDigit(CharT ch) { return (char_class::Of(ch) & char_class::Digit) != 0; }

    // A name with a character above ASCII, from `pos`, whose characters up to `last` were taken
    // (none when last == pos); false when `pos` starts no name. Jinja2 lexes a name as a run of
    // word characters and requires str.isidentifier() of it: the first character is XID_Start or
    // '_', the others XID_Continue (Unicode as in the pinned Python, unicode_tables.h)
    JINJA2CPP_COLD_INLINE bool ScanNonAsciiName(size_t pos, size_t last, size_t end, Token& tok)
    {
        const auto src = m_src.substr(0, end);
        while (last != end)
        {
            const auto cls = char_class::Of(m_src[last]);
            if (!(cls & char_class::NonAscii))
            {
                if (!(cls & (last == pos ? char_class::NameStart : char_class::NameContinue)))
                {
                    break;
                }
                ++last;
                continue;
            }
            uint32_t cp = 0;
            const auto len = detail::DecodeCodePoint(src, last, cp);
            // A malformed sequence decodes as its first unit, which is no character of a name
            if ((sizeof(CharT) == 1 && len == 1) || !(last == pos ? unicode::IsXidStart(cp) : unicode::IsXidContinue(cp)))
            {
                break;
            }
            last += len;
        }
        if (last == pos)
        {
            return false;
        }
        SetSymbol(pos, last, tok);
        return true;
    }

    bool ScanOperator(size_t pos, size_t end, Token& tok)
    {
        const auto c0 = m_src[pos];
        tok.range = { pos, pos + 1 };
        m_next = pos + 1;
        if (pos + 1 != end)
        {
            const auto c1 = m_src[pos + 1];
            auto type = Token::Unknown;
            if (c1 == '=')
            {
                switch (c0)
                {
                case '<':
                    type = Token::LessEqual;
                    break;
                case '>':
                    type = Token::GreaterEqual;
                    break;
                case '!':
                    type = Token::NotEqual;
                    break;
                case '=':
                    type = Token::Equal;
                    break;
                case ':':
                    // `:=` lexes as `=`
                    type = Token::Assign;
                    break;
                default:
                    break;
                }
            }
            else if (c0 == '<' && c1 == '>')
            {
                type = Token::NotEqual;
            }
            else if (c0 == c1)
            {
                switch (c0)
                {
                case '*':
                    type = Token::MulMul;
                    break;
                case '/':
                    type = Token::DivDiv;
                    break;
                // `<<` and `>>` are no Jinja2 operators: the parser rejects these types
                case '<':
                    type = static_cast<Token::Type>(ShiftLeft);
                    break;
                case '>':
                    type = static_cast<Token::Type>(ShiftRight);
                    break;
                default:
                    break;
                }
            }
            if (type != Token::Unknown)
            {
                tok.type = type;
                tok.range.endOffset = m_next = pos + 2;
                return true;
            }
        }
        // Jinja2 has no `;` operator: an unexpected character, as below
        if (c0 == ';')
        {
            return false;
        }
        if (c0 == '&')
        {
            // A name to the parser, which rejects it
            SetSymbol(pos, pos + 1, tok);
            return true;
        }
        // One-character operators are their character
        tok.type = static_cast<Token::Type>(c0); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
        return true;
    }

    void SetSymbol(size_t pos, size_t last, Token& tok)
    {
        tok.range = { pos, last };
        m_next = last;
        tok.keyword = m_helper.GetKeyword(tok.range);
        switch (tok.keyword)
        {
        case Keyword::None:
            tok.type = Token::None;
            break;
        case Keyword::True:
            tok.type = Token::True;
            break;
        case Keyword::False:
            tok.type = Token::False;
            break;
        default:
            // The name stays in the source: the parser reads it with LexScanner::GetAsString
            // where a node needs it
            tok.type = Token::Identifier;
            break;
        }
    }

    [[nodiscard]] bool IsDigitAt(size_t pos, size_t end) const { return pos < end && IsAsciiDigit(m_src[pos]); }

    // A numeric literal as Python writes it: 123, 1.5, 1e3, 1.5E-3, 1_000, 0x1F, 0o17, 0b101
    bool ScanNumber(size_t begin, size_t end, Token& tok)
    {
        if (m_src[begin] == '0' && begin + 1 != end)
        {
            if (const int radix = GetRadix(m_src[begin + 1]))
            {
                return ScanRadixNumber(begin, end, radix, tok);
            }
        }

        // A number right after a dot is an integer: l.0.1 is l .0 .1
        DecimalState state;
        state.afterDot = begin != m_base && m_src[begin - 1] == '.';
        auto pos = begin;
        for (; pos != end; ++pos)
        {
            const auto step = DecimalStep(begin, pos, end, state);
            if (step == Step::Error)
            {
                return false;
            }
            if (step == Step::Stop)
            {
                break;
            }
        }

        // 1e+ has no exponent digits; Python rejects decimal integers with a leading zero (01,
        // 0_1), except 0, 00 and 0_0
        if ((state.exponent && !state.exponentDigit) || (!state.dot && !state.exponent && m_src[begin] == '0' && !IsZeroInteger(begin, pos)))
        {
            return false;
        }
        SetNumber(begin, pos, tok);
        return true;
    }

    // What a decimal literal has met so far
    struct DecimalState
    {
        bool afterDot = false;
        bool dot = false;
        bool exponent = false;
        bool exponentSign = false;
        bool exponentDigit = false;
    };

    enum class Step
    {
        Consume,
        Stop,
        Error,
    };

    // Whether the character at `pos` continues the decimal literal that starts at `begin`
    Step DecimalStep(size_t begin, size_t pos, size_t end, DecimalState& state) const
    {
        const auto ch = m_src[pos];
        if (ch == '.')
        {
            // As in Jinja2, a fraction needs a digit after the dot: 1.e3 is 1 .e3, 1.5.2 is 1.5 .2
            if (state.dot || state.exponent || state.afterDot || !IsDigitAt(pos + 1, end))
            {
                return Step::Stop;
            }
            state.dot = true;
            return Step::Consume;
        }
        // As in Jinja2, a literal has one exponent: 1e1e-1 is 1e1 e - 1
        if ((ch == 'e' || ch == 'E') && !state.afterDot && !state.exponent)
        {
            if (pos + 1 == end || (m_src[pos + 1] != '+' && m_src[pos + 1] != '-' && !IsAsciiDigit(m_src[pos + 1])))
            {
                return Step::Error;
            }
            state.exponent = true;
            return Step::Consume;
        }
        if (state.exponent && (ch == '+' || ch == '-') && !state.exponentDigit)
        {
            if (state.exponentSign)
            {
                return Step::Error;
            }
            state.exponentSign = true;
            return Step::Consume;
        }
        if (IsAsciiDigit(ch))
        {
            state.exponentDigit = state.exponentDigit || state.exponent;
            return Step::Consume;
        }
        // Digit separator, as in Python: 1_000, 1_000.5, 1e1_0
        if (ch == '_' && pos != begin && IsAsciiDigit(m_src[pos - 1]) && IsDigitAt(pos + 1, end))
        {
            return Step::Consume;
        }
        return Step::Stop;
    }

    static int GetRadix(CharT ch)
    {
        switch (ch)
        {
        case 'x':
        case 'X':
            return 16;
        case 'o':
        case 'O':
            return 8;
        case 'b':
        case 'B':
            return 2;
        default:
            return 0;
        }
    }

    static bool IsRadixDigit(CharT ch, int radix)
    {
        if (ch >= '0' && ch <= '9')
        {
            return static_cast<int>(ch - '0') < radix;
        }
        return radix == 16 && ((ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'));
    }

    [[nodiscard]] bool IsZeroInteger(size_t begin, size_t end) const
    {
        for (; begin != end; ++begin)
        {
            if (m_src[begin] != '0' && m_src[begin] != '_')
            {
                return false;
            }
        }
        return true;
    }

    // 0x1F, 0o17, 0b101, with single underscores before digits (0x_ff, 0b1_0). Like Python, the
    // number stops at the first character that is not a digit of its radix: 0x1for x is 0x1f or x
    bool ScanRadixNumber(size_t begin, size_t end, int radix, Token& tok)
    {
        bool digitFound = false;
        auto pos = begin + 2;
        while (pos != end)
        {
            if (IsRadixDigit(m_src[pos], radix))
            {
                digitFound = true;
            }
            else if (m_src[pos] != '_' || pos + 1 == end || !IsRadixDigit(m_src[pos + 1], radix))
            {
                break;
            }
            ++pos;
        }
        if (!digitFound)
        {
            return false;
        }
        SetNumber(begin, pos, tok);
        return true;
    }

    void SetNumber(size_t begin, size_t last, Token& tok)
    {
        tok.type = Token::FloatNum;
        tok.range = { begin, last };
        m_next = last;
    }

    // A string literal: the token's range is its text between the quotes
    bool ScanString(size_t pos, size_t end, Token& tok)
    {
        const auto quote = m_src[pos];
        if (end - pos < 2)
        {
            return false;
        }
        auto cur = pos + 1;
        bool escaped = false;
        for (; cur != end; ++cur)
        {
            if (escaped)
            {
                escaped = false;
            }
            else if (m_src[cur] == '\\')
            {
                escaped = true;
            }
            else if (m_src[cur] == quote)
            {
                break;
            }
        }
        if (cur == end)
        {
            return false;
        }
        tok.type = Token::String;
        tok.range = { pos + 1, cur };
        m_next = cur + 1;
        return true;
    }

    // The tokens after which LexToEnd makes sure the tag has an end at all
    static constexpr size_t LongTag = 256;
    // The token types lexertk gave `<<` and `>>`, kept for the error messages
    static constexpr int ShiftRight = 11;
    static constexpr int ShiftLeft = 12;

    std::basic_string_view<CharT> m_src;
    Helper& m_helper;
    TokensList& m_tokens;
    // Where the tag's body starts
    size_t m_base = 0;
    size_t m_next = 0;
};

class LexScanner
{
public:
    struct State
    {
        TokensList::const_iterator m_begin;
        TokensList::const_iterator m_end;
        TokensList::const_iterator m_cur;
    };

    struct StateSaver
    {
        explicit StateSaver(LexScanner& scanner)
            : m_state(scanner.m_state)
            , m_scanner(scanner)
        {
        }
        StateSaver(const StateSaver&) = delete;
        StateSaver(StateSaver&&) = delete;
        StateSaver& operator=(const StateSaver&) = delete;
        StateSaver& operator=(StateSaver&&) = delete;

        ~StateSaver()
        {
            if (!m_commited)
            {
                m_scanner.m_state = m_state;
            }
        }

        void Commit()
        {
            m_commited = true;
        }

        State m_state;
        LexScanner& m_scanner;
        bool m_commited = false;
    };

    LexScanner(const TokensList& tokens, LexerHelper* helper)
        : m_helper(helper)
        , m_narrowSource(helper->NarrowSource())
    {
        m_state.m_begin = tokens.begin();
        m_state.m_end = tokens.end();
        Reset();
    }

    void Reset()
    {
        m_state.m_cur = m_state.m_begin;
    }

    [[nodiscard]] auto GetState() const
    {
        return m_state;
    }

    void RestoreState(const State& state)
    {
        m_state = state;
    }

    const Token& NextToken()
    {
        if (m_state.m_cur == m_state.m_end)
        {
            return EofToken();
        }

        return *m_state.m_cur++;
    }

    void EatToken()
    {
        if (m_state.m_cur != m_state.m_end)
        {
            ++m_state.m_cur;
        }
    }

    void ReturnToken()
    {
        if (m_state.m_cur != m_state.m_begin)
        {
            --m_state.m_cur;
        }
    }

    [[nodiscard]] const Token& PeekNextToken() const
    {
        if (m_state.m_cur == m_state.m_end)
        {
            return EofToken();
        }

        return *m_state.m_cur;
    }

    bool EatIfEqual(char type, Token* tok = nullptr)
    {
        // A token type is a character for every one-character operator, enumerator or not
        return EatIfEqual(static_cast<Token::Type>(type), tok); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
    }

    bool EatIfEqual(Token::Type type, Token* tok = nullptr)
    {
        if (m_state.m_cur == m_state.m_end)
        {
            if (type == Token::Type::Eof && tok)
            {
                *tok = EofToken();
            }

            return type == Token::Type::Eof;
        }

        return EatIfEqualImpl(tok, [type](const Token& t) { return t.type == type; });
    }

    // The token's source text: the name of an identifier (which the lexer does not copy into
    // the token's value), or a keyword token that also serves as a name (is none)
    [[nodiscard]] std::string GetAsString(const Token& tok) const
    {
        return m_helper->GetAsString(tok.range);
    }

    // GetAsString without a copy: valid until the next call, and as long as the source
    [[nodiscard]] std::string_view GetAsView(const Token& tok) const
    {
        if (m_narrowSource)
        {
            return { m_narrowSource + tok.range.startOffset, tok.range.size() };
        }
        return m_helper->GetAsConvertedView(tok.range);
    }

    // Where the token is, as Jinja2 words it in a message
    void PositionText(const Token& tok, FunctionRef<void(std::string_view)> out) const { m_helper->PositionText(tok.range.startOffset, out); }

    // The value of a string or number literal
    [[nodiscard]] InternalValue GetValue(const Token& tok) const
    {
        return m_helper->GetAsValue(tok.range, tok.type);
    }

    // True if GetValue met a string literal with a malformed escape sequence (Python's SyntaxError)
    [[nodiscard]] bool TakeLiteralError() const { return m_helper->TakeLiteralError(); }
    // The line, from 1, of the source offset
    [[nodiscard]] unsigned LineOf(size_t offset) const { return m_helper->GetLineNumber(offset); }

    bool EatIfEqual(Keyword kwType, Token* tok = nullptr)
    {
        if (m_state.m_cur == m_state.m_end)
        {
            return false;
        }

        return EatIfEqualImpl(tok, [kwType](const Token& t) { return t.keyword == kwType; });
    }

private:
    template<typename Fn>
    bool EatIfEqualImpl(Token* tok, const Fn& predicate)
    {
        if (predicate(*m_state.m_cur))
        {
            if (tok)
            {
                *tok = *m_state.m_cur;
            }
            ++m_state.m_cur;
            return true;
        }

        return false;
    }

    State m_state;
    LexerHelper* m_helper;
    const char* m_narrowSource;

    // Made once: a write on each call raced between threads loading templates (verifier of 0521)
    static const Token& EofToken()
    {
        static const Token eof = [] {
            Token token;
            token.type = Token::Eof;
            return token;
        }();
        return eof;
    }
};

} // namespace v2
} // namespace jinja2

namespace std
{
template<>
struct hash<jinja2::Keyword>
{
    size_t operator()(jinja2::Keyword kw) const
    {
        return std::hash<int>{}(static_cast<int>(kw));
    }
};
} // namespace std

#endif // JINJA2CPP_SRC_LEXER_H
