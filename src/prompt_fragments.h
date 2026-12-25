#ifndef JINJA2CPP_SRC_PROMPT_FRAGMENTS_H
#define JINJA2CPP_SRC_PROMPT_FRAGMENTS_H

// The Load-time check of Settings::promptFragments (docs/tasks/0393, docs/cpp-only-filters.md)

#include <jinja2cpp/prompt.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace detail
{
// Follows the output of a template as it is parsed, a sequence of trusted text and of values, and finds where a value
// that is neutralized on its own can still complete a pattern with the text around it:
// - a special token that starts in one text and ends in a later one, with a value in between (`<|{{ role }}|>`). One
//   that a value starts or ends is safe: the edge separators break it (docs/cpp-only-filters.md, `neutralize`, rule 3);
// - a tag that starts in the text before a value (`</{{ name }}`): no separator is added at the end of a tag.
// A value may be any text, so only its place counts. Letters match in either case, as the escaper matches them
template<typename CharT>
class PromptFragmentFinder
{
public:
    struct Fragment
    {
        // What the value can complete, in UTF-8: `<|im_start|>`, `</document`
        std::string pattern;
        bool isTag = false;
        // The offset given for the value
        std::size_t valueOffset = 0;
    };

    explicit PromptFragmentFinder(const PromptEscapeOptions& options);

    // Text the template writes next. Texts with nothing in between are one text
    void AddText(std::basic_string_view<CharT> text) { m_text.append(text); }
    // A value the template writes next, `offset` where the source writes it
    [[nodiscard]] std::optional<Fragment> AddValue(std::size_t offset);
    // A finder for one branch of a conditional, `{{ a if test else b }}`, which goes on after what is written so far
    [[nodiscard]] PromptFragmentFinder Branch() const;
    // Takes what a branch can leave open for the text after the conditional, once the conditional itself was added as a
    // value. What only the last text of a branch starts is left out: no value of the branch is in it
    void Join(const PromptFragmentFinder& branch);
    // The end of the sequence (a statement, the end of the template): what follows is not next to it
    [[nodiscard]] std::optional<Fragment> Finish();

private:
    PromptFragmentFinder() = default;

    struct Pattern
    {
        std::basic_string<CharT> text; // ASCII letters in lower case
        bool isTag = false;
    };

    // Reads the text written since the last value; the first pattern it completes
    [[nodiscard]] std::optional<Fragment> TakeText();
    [[nodiscard]] Fragment Found(const Pattern& pattern, std::size_t offset) const;

    // One list for the finder and its branches
    std::shared_ptr<const std::vector<Pattern>> m_patterns;
    // For each pattern, the least number of its characters that what is written so far can end with, 0 for none. After
    // a value every greater number is possible too
    std::vector<std::size_t> m_matched;
    // The size of the longest pattern
    std::size_t m_longest = 0;
    std::basic_string<CharT> m_text;
    std::size_t m_valueOffset = 0;
};

extern template class PromptFragmentFinder<char>;
extern template class PromptFragmentFinder<wchar_t>;
} // namespace detail
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_PROMPT_FRAGMENTS_H
