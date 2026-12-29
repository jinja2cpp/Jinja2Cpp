#ifndef JINJA2CPP_SRC_TEXT_SEARCH_H
#define JINJA2CPP_SRC_TEXT_SEARCH_H

#include "recursion_guard.h"

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace jinja2
{
inline namespace v2
{
namespace detail
{
// Character comparisons a search may do before it counts them: some 100 us of work
inline constexpr std::size_t SearchSlice = std::size_t{ 1 } << 20;

// The start positions a slice of a search for `size` characters tries: each may compare all of them
constexpr std::size_t SliceStarts(std::size_t size)
{
    return std::max<std::size_t>(SearchSlice / size, 1);
}
} // namespace detail

// text.find(sub, pos) for a render with a deadline. The standard search is quadratic at worst ('a' * n ~ 'b' in
// 'a' * 2n), minutes of work at maxSequenceSize, so it runs in slices that count their work (CountWork,
// docs/tasks/0282)
template<typename CharT>
std::size_t FindTextSliced(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub, std::size_t pos)
{
    constexpr auto npos = std::basic_string_view<CharT>::npos;
    if (sub.empty() || pos > text.size() || text.size() - pos < sub.size())
    {
        return text.find(sub, pos);
    }
    const auto step = detail::SliceStarts(sub.size());
    // One past the last position a match can start at
    const auto end = text.size() - sub.size() + 1;
    while (pos < end)
    {
        const auto starts = std::min(step, end - pos);
        // The first character alone, which skips the slices without one at the speed of memchr
        const auto first = text.substr(pos, starts).find(sub.front());
        if (first == npos)
        {
            CountWork(starts);
            pos += starts;
            continue;
        }
        const auto found = text.substr(pos, starts + sub.size() - 1).find(sub, first);
        if (found != npos)
        {
            CountWork(found + sub.size());
            return pos + found;
        }
        CountWork(starts + sub.size());
        pos += starts;
    }
    return npos;
}

// text.rfind(sub) for a render with a deadline, as FindTextSliced
template<typename CharT>
std::size_t RfindTextSliced(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub)
{
    constexpr auto npos = std::basic_string_view<CharT>::npos;
    if (sub.empty() || text.size() < sub.size())
    {
        return text.rfind(sub);
    }
    const auto step = detail::SliceStarts(sub.size());
    for (auto end = text.size() - sub.size() + 1; end != 0;)
    {
        const auto starts = std::min(step, end);
        const auto begin = end - starts;
        const auto last = text.substr(begin, starts).rfind(sub.front());
        if (last != npos)
        {
            const auto found = text.substr(begin, last + sub.size()).rfind(sub);
            if (found != npos)
            {
                CountWork(starts - found + sub.size());
                return begin + found;
            }
            CountWork(sub.size());
        }
        CountWork(starts);
        end = begin;
    }
    return npos;
}

// text.find(sub, pos), which a deadline of the running render can stop
template<typename CharT>
std::size_t FindText(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub, std::size_t pos = 0)
{
    return CountsWork() ? FindTextSliced(text, sub, pos) : text.find(sub, pos);
}

// text.rfind(sub), which a deadline of the running render can stop. libc++ looks for every match from the front and
// returns the last one, quadratic time where they overlap ('a' * n in 'a' * 3n), so there it always runs in slices
template<typename CharT>
std::size_t RfindText(std::basic_string_view<CharT> text, std::basic_string_view<CharT> sub)
{
#ifdef _LIBCPP_VERSION
    return RfindTextSliced(text, sub);
#else
    return CountsWork() ? RfindTextSliced(text, sub) : text.rfind(sub);
#endif
}
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_TEXT_SEARCH_H
