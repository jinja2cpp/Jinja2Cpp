#include "prompt_fragments.h"

#include <jinja2cpp/prompt.h>
#include <jinja2cpp/string_helpers.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace jinja2
{
inline namespace v2
{
namespace detail
{
namespace
{
// Not std::tolower: the process locale must not change which letters match
template<typename CharT>
void FoldCase(std::basic_string<CharT>& text)
{
    for (auto& ch : text)
    {
        if (ch >= CharT('A') && ch <= CharT('Z'))
        {
            ch = static_cast<CharT>(ch - CharT('A') + CharT('a'));
        }
    }
}
} // namespace

template<typename CharT>
PromptFragmentFinder<CharT>::PromptFragmentFinder(const PromptEscapeOptions& options)
{
    const auto add = [this](const std::string& pattern, bool isTag) {
        auto text = ConvertString<std::basic_string<CharT>>(pattern);
        FoldCase(text);
        m_longest = std::max(m_longest, text.size());
        m_patterns.push_back({ std::move(text), isTag, 0 });
    };
    for (const auto& special : options.specialTokens)
    {
        if (!special.empty())
        {
            add(special, false);
        }
    }
    for (const auto& tag : options.tags)
    {
        if (!tag.empty())
        {
            add("<" + tag, true);
            add("</" + tag, true);
        }
    }
}

template<typename CharT>
auto PromptFragmentFinder<CharT>::Found(const Pattern& pattern, std::size_t offset) const -> Fragment
{
    return { ConvertString<std::string>(pattern.text), pattern.isTag, offset };
}

template<typename CharT>
auto PromptFragmentFinder<CharT>::TakeText() -> std::optional<Fragment>
{
    if (m_text.empty())
    {
        return std::nullopt;
    }
    FoldCase(m_text);
    const std::basic_string_view<CharT> written = m_text;
    for (auto& pattern : m_patterns)
    {
        const std::basic_string_view<CharT> text = pattern.text;
        std::size_t matched = 0;
        // The value before the text may have ended with any longer part of the pattern
        for (auto from = pattern.matched; from != 0 && from < text.size(); ++from)
        {
            const auto rest = text.substr(from);
            if (written.substr(0, rest.size()) == rest)
            {
                return Found(pattern, m_valueOffset);
            }
            if (matched == 0 && rest.substr(0, written.size()) == written)
            {
                matched = from + written.size();
            }
        }
        // Or the pattern starts in this text, whose end is then a shorter part of it
        const auto longest = std::min(text.size() - 1, written.size());
        for (std::size_t size = 1; size <= longest && (matched == 0 || size < matched); ++size)
        {
            if (written.substr(written.size() - size) == text.substr(0, size))
            {
                matched = size;
            }
        }
        pattern.matched = matched;
    }
    m_text.clear();
    return std::nullopt;
}

template<typename CharT>
auto PromptFragmentFinder<CharT>::AddValue(std::size_t offset) -> std::optional<Fragment>
{
    if (auto found = TakeText())
    {
        return found;
    }
    m_valueOffset = offset;
    const auto tag = std::find_if(m_patterns.begin(), m_patterns.end(), [](const Pattern& pattern) { return pattern.isTag && pattern.matched != 0; });
    if (tag == m_patterns.end())
    {
        return std::nullopt;
    }
    return Found(*tag, offset);
}

template<typename CharT>
auto PromptFragmentFinder<CharT>::Branch() const -> PromptFragmentFinder
{
    PromptFragmentFinder branch;
    branch.m_patterns = m_patterns;
    branch.m_longest = m_longest;
    branch.m_valueOffset = m_valueOffset;
    if (m_text.size() < m_longest)
    {
        branch.m_text = m_text;
        return branch;
    }
    // Only the end of a long text can be part of a pattern that goes on, so a branch costs no copy of all of it. A
    // pattern that an earlier value started has ended in it: that one is found when the conditional is added
    branch.m_text = m_text.substr(m_text.size() - m_longest);
    for (auto& pattern : branch.m_patterns)
    {
        pattern.matched = 0;
    }
    return branch;
}

template<typename CharT>
void PromptFragmentFinder<CharT>::Join(const PromptFragmentFinder& branch)
{
    if (!branch.m_text.empty())
    {
        return;
    }
    for (std::size_t index = 0; index != m_patterns.size(); ++index)
    {
        auto& matched = m_patterns[index].matched;
        const auto other = branch.m_patterns[index].matched;
        if (matched == 0 || (other != 0 && other < matched))
        {
            matched = other;
        }
    }
}

template<typename CharT>
auto PromptFragmentFinder<CharT>::Finish() -> std::optional<Fragment>
{
    auto found = TakeText();
    m_text.clear();
    for (auto& pattern : m_patterns)
    {
        pattern.matched = 0;
    }
    return found;
}

template class PromptFragmentFinder<char>;
template class PromptFragmentFinder<wchar_t>;
} // namespace detail
} // namespace v2
} // namespace jinja2
