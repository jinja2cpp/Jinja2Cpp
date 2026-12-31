#ifndef JINJA2CPP_SRC_TEXT_SEARCH_H
#define JINJA2CPP_SRC_TEXT_SEARCH_H

#include "hash_map.h"
#include "internal_value.h"
#include "recursion_guard.h"

#include <algorithm>
#include <bitset>
#include <cstddef>
#include <string_view>
#include <type_traits>

namespace jinja2
{
inline namespace v2
{
namespace detail
{
// Up to this many characters of a needle the standard search runs: a comparison at each position is a small constant
inline constexpr std::size_t ShortNeedle = 32;

// text.find(sub, pos) for a needle of 1 to ShortNeedle characters. In slices where a deadline runs, which it can stop
// between them (CountWork, docs/tasks/0282)
template<typename CharT>
std::size_t FindShortText(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub, std::size_t pos)
{
    constexpr auto npos = std::basic_string_view<CharT>::npos;
    if (!CountsWork())
    {
        return text.find(sub, pos);
    }
    // The positions a slice tries
    constexpr std::size_t slice = std::size_t{ 1 } << 16;
    for (; pos < text.size(); pos += slice)
    {
        const auto found = text.substr(pos, slice + sub.size() - 1).find(sub);
        if (found != npos)
        {
            CountWork(found + sub.size());
            return pos + found;
        }
        CountWork(std::min(slice, text.size() - pos));
    }
    return npos;
}

// The text read from its end, for a search of the last match
template<typename CharT>
class ReversedText
{
public:
    explicit ReversedText(std::basic_string_view<CharT> text)
        : m_text(text)
    {
    }
    CharT operator[](std::size_t idx) const { return m_text[m_text.size() - 1 - idx]; }
    [[nodiscard]] std::size_t size() const { return m_text.size(); }

private:
    std::basic_string_view<CharT> m_text;
};

// Where the largest suffix of `sub` starts, in the order of the characters or in its reverse, and the suffix's period
struct Suffix
{
    std::size_t start = 0;
    std::size_t period = 1;
};
template<typename Text>
Suffix MaximalSuffix(const Text& sub, bool isReversed)
{
    Suffix result;
    // The candidate suffix, and how much of it equals the best one
    std::size_t candidate = 1;
    std::size_t same = 0;
    while (candidate + same < sub.size())
    {
        const auto ch = sub[candidate + same];
        const auto best = sub[result.start + same];
        if (ch == best)
        {
            if (++same == result.period)
            {
                candidate += result.period;
                same = 0;
            }
        }
        else if ((ch < best) != isReversed)
        {
            candidate += same + 1;
            same = 0;
            result.period = candidate - result.start;
        }
        else
        {
            result = { candidate, 1 };
            ++candidate;
            same = 0;
        }
    }
    return result;
}

// The first match of `sub` at `pos` or after, or npos: the two-way search of Crochemore and Perrin ("Two-way
// string-matching", 1991), which CPython and glibc use for long needles. At most about 2n comparisons after O(m) of
// preparation, and no memory
template<typename Text>
std::size_t FindTwoWay(const Text& text, const Text& sub, std::size_t pos)
{
    const auto size = sub.size();
    // The critical factorisation: the later of the two suffixes
    const auto forward = MaximalSuffix(sub, false);
    const auto reversed = MaximalSuffix(sub, true);
    const auto cut = std::max(forward.start, reversed.start);
    auto period = forward.start > reversed.start ? forward.period : reversed.period;
    // Whether the part before the cut repeats with that period too: then a shift by it keeps what is known to match
    bool isPeriodic = cut + period <= size;
    for (std::size_t idx = 0; isPeriodic && idx < cut; ++idx)
    {
        isPeriodic = sub[idx] == sub[idx + period];
    }
    if (!isPeriodic)
    {
        period = std::max(cut, size - cut) + 1;
    }
    // The characters at the start of `sub` that match at `pos` already
    std::size_t known = 0;
    WorkMeter meter;
    while (pos + size <= text.size())
    {
        auto idx = std::max(cut, known);
        while (idx < size && sub[idx] == text[pos + idx])
        {
            ++idx;
        }
        meter.Count(idx - cut + 1);
        if (idx < size)
        {
            pos += idx - cut + 1;
            known = 0;
            continue;
        }
        idx = cut;
        while (idx > known && sub[idx - 1] == text[pos + idx - 1])
        {
            --idx;
        }
        if (idx <= known)
        {
            return pos;
        }
        pos += period;
        known = isPeriodic ? size - period : 0;
    }
    return std::string_view::npos;
}

// The comparisons of whole needles a search may lose before it changes to FindTwoWay: as many characters as it went
// past, and a few needles for the search that finds one soon
constexpr std::size_t LostComparisons(std::size_t passed, std::size_t size)
{
    return passed + (4 * size);
}

// FindText of a needle longer than ShortNeedle. The standard search for its first characters, which most texts do not
// hold by chance, and a comparison of the rest where they are
template<typename CharT>
JINJA2CPP_NOINLINE std::size_t FindLongText(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub, std::size_t pos)
{
    using View = std::basic_string_view<CharT>;
    const auto prefix = sub.substr(0, ShortNeedle);
    const auto rest = sub.substr(ShortNeedle);
    const auto start = pos;
    std::size_t lost = 0;
    for (;;)
    {
        pos = FindShortText(text, prefix, pos);
        if (pos == View::npos || text.size() - pos < sub.size())
        {
            return View::npos;
        }
        if (text.substr(pos + ShortNeedle, rest.size()) == rest)
        {
            return pos;
        }
        ++pos;
        lost += rest.size();
        CountWork(rest.size());
        if (lost > LostComparisons(pos - start, sub.size()))
        {
            return FindTwoWay(text, sub, pos);
        }
    }
}
} // namespace detail

// text.find(sub, pos) in time linear in the characters it passes and in `sub`. The standard search is quadratic at
// worst ('a' * n ~ 'b' in 'a' * 2n, docs/tasks/0731)
template<typename CharT>
std::size_t FindText(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub, std::size_t pos = 0)
{
    if (sub.size() > detail::ShortNeedle)
    {
        return detail::FindLongText(text, sub, pos);
    }
    return sub.empty() ? text.find(sub, pos) : detail::FindShortText(text, sub, pos);
}

// text.rfind(sub) in linear time, as FindText. Position by position from the end, as libstdc++ does; libc++ looks for
// every match from the front
template<typename CharT>
std::size_t RfindText(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub)
{
    constexpr auto npos = std::basic_string_view<CharT>::npos;
    if (sub.empty() || text.size() < sub.size())
    {
        return text.rfind(sub);
    }
    const auto prefix = sub.substr(0, detail::ShortNeedle);
    const auto rest = sub.substr(prefix.size());
    std::size_t lost = 0;
    WorkMeter meter;
    // One past the position tried next
    for (auto end = text.size() - sub.size() + 1; end != 0; --end)
    {
        meter.Count();
        const auto pos = end - 1;
        if (text[pos] != prefix.front() || text.substr(pos, prefix.size()) != prefix)
        {
            continue;
        }
        const auto passed = text.size() - pos;
        if (text.substr(pos + prefix.size(), rest.size()) == rest)
        {
            // To the thread's count, which the meter's rest is not part of: rsplit makes a short search per separator
            CountWork(passed);
            return pos;
        }
        lost += rest.size();
        meter.Count(rest.size());
        if (lost > detail::LostComparisons(passed, sub.size()))
        {
            const auto found = detail::FindTwoWay(detail::ReversedText<CharT>(text), detail::ReversedText<CharT>(sub), passed - sub.size() + 1);
            return found == npos ? npos : text.size() - found - sub.size();
        }
    }
    return npos;
}

// The characters of a string, to ask whether one is among them in less time than a look at each takes: Python's
// str.strip(chars) of a long text and as many `chars`. It views the string
template<typename CharT>
class CharSet
{
public:
    using View = std::basic_string_view<CharT>;

    explicit CharSet(View chars)
    {
        WorkMeter meter;
        ForEachCodePoint(chars, [this, &meter](View ch) {
            meter.Count();
            if (IsAsciiChar(ch))
            {
                m_ascii.set(static_cast<std::size_t>(ch.front()));
            }
            else
            {
                m_others.insert(ch);
            }
        });
    }

    [[nodiscard]] bool Contains(View ch) const
    {
        return IsAsciiChar(ch) ? m_ascii.test(static_cast<std::size_t>(ch.front())) : m_others.count(ch) != 0;
    }

private:
    static constexpr std::size_t AsciiSize = 128;

    static bool IsAsciiChar(View ch) { return ch.size() == 1 && static_cast<std::make_unsigned_t<CharT>>(ch.front()) < AsciiSize; }

    std::bitset<AsciiSize> m_ascii;
    // Keyed, as the names of a template: the characters are the template's too
    struct Hash
    {
        using is_avalanching = void;
        std::size_t operator()(View ch) const noexcept { return detail::HashName(ch.data(), ch.size() * sizeof(CharT)); }
    };
    detail::FlatSet<View, Hash> m_others;
};
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_TEXT_SEARCH_H
