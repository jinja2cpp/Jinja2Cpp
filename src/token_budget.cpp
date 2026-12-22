// count_tokens, truncate_tokens and pack (docs/tasks/0359, docs/cpp-only-filters.md, "Prompt filters")
#include "token_budget.h"

#include "engine_errors.h"
#include "expression_evaluator.h"
#include "filters.h"
#include "function_base.h"
#include "internal_value.h"
#include "markup.h"
#include "render_context.h"
#include "undefined.h"
#include "value_visitors.h"

#include <jinja2cpp/prompt.h>
#include <jinja2cpp/string_helpers.h>

#include <algorithm>
#include <limits>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace
{
using namespace std::string_literals;

bool IsContinuation(char ch) noexcept
{
    return (static_cast<unsigned char>(ch) & 0xC0) == 0x80;
}

// The nearest start of a UTF-8 sequence at or before offset (the end of the text is one)
std::size_t RoundDown(std::string_view text, std::size_t offset) noexcept
{
    offset = std::min(offset, text.size());
    while (offset > 0 && offset < text.size() && IsContinuation(text[offset]))
    {
        --offset;
    }
    return offset;
}

std::size_t RoundUp(std::string_view text, std::size_t offset) noexcept
{
    while (offset < text.size() && IsContinuation(text[offset]))
    {
        ++offset;
    }
    return offset;
}

// ceil(bytes / 4), the "about four bytes per token" estimate
constexpr std::size_t EstimateTokens(std::uint64_t bytes) noexcept
{
    return static_cast<std::size_t>((bytes / 4) + (bytes % 4 != 0 ? 1 : 0));
}

std::uint64_t Utf8Size(std::wstring_view text) noexcept
{
    std::uint64_t size = 0;
    while (!text.empty())
    {
        char32_t cp = 0;
        text.remove_prefix(detail::DecodeWide(text, cp));
        size += cp < 0x80 ? 1 : cp < 0x800 ? 2
                            : cp < 0x10000 ? 3
                                           : 4;
    }
    return size;
}

// What a host callback raised leaves as the render's UserCallableException
template<typename Call>
auto CallHost(const Call& call) -> decltype(call())
{
    try
    {
        return call();
    }
    catch (const std::bad_alloc&)
    {
        throw;
    }
    catch (const detail::HostCallableFailure&)
    {
        throw;
    }
    catch (...)
    {
        throw detail::HostCallableFailure(std::current_exception());
    }
}
} // namespace

Tokenizer::Tokenizer(CountFunction count, PrefixFunction prefix)
    : Tokenizer(std::move(count), std::move(prefix), BatchCountFunction())
{
}

Tokenizer::Tokenizer(CountFunction count, PrefixFunction prefix, BatchCountFunction countBatch)
{
    if (!count)
    {
        if (prefix || countBatch)
        {
            throw std::invalid_argument("a Tokenizer needs a count function for its prefix and batch count functions");
        }
        return;
    }
    m_impl = std::make_shared<const detail::TokenizerImpl>(std::move(count), std::move(prefix), std::move(countBatch));
}

std::size_t Tokenizer::Count(std::string_view text) const
{
    if (text.empty())
    {
        return 0;
    }
    return m_impl ? m_impl->CountFunction()(text) : EstimateTokens(text.size());
}

namespace detail
{
std::size_t TokenMeter::CountUtf8(std::string_view text) const
{
    if (text.empty())
    {
        return 0;
    }
    if (!m_impl)
    {
        return EstimateTokens(text.size());
    }
    return CallHost([&] { return m_impl->CountFunction()(text); });
}

std::vector<std::size_t> TokenMeter::CountBatchUtf8(const std::vector<std::string_view>& texts) const
{
    std::vector<std::size_t> counts(texts.size(), 0);
    std::vector<std::string_view> nonEmpty;
    std::vector<std::size_t> positions;
    for (std::size_t n = 0; n != texts.size(); ++n)
    {
        if (!texts[n].empty())
        {
            nonEmpty.push_back(texts[n]);
            positions.push_back(n);
        }
    }
    if (nonEmpty.empty())
    {
        return counts;
    }
    const auto& countBatch = m_impl->BatchCountFunction();
    const auto result = CallHost([&] {
        auto hostCounts = countBatch(nonEmpty);
        if (hostCounts.size() != nonEmpty.size())
        {
            throw std::length_error("Tokenizer batch count returned " + std::to_string(hostCounts.size()) + " counts for " + std::to_string(nonEmpty.size()) + " texts");
        }
        return hostCounts;
    });
    for (std::size_t n = 0; n != positions.size(); ++n)
    {
        counts[positions[n]] = result[n];
    }
    return counts;
}

std::size_t TokenMeter::PrefixUtf8(std::string_view text, std::size_t maxTokens) const
{
    if (text.empty() || maxTokens == 0)
    {
        return 0;
    }
    if (!m_impl)
    {
        // count(prefix) <= maxTokens as 4 * maxTokens bytes are that many tokens at most
        return RoundDown(text, maxTokens > text.size() / 4 ? text.size() : maxTokens * 4);
    }
    if (const auto& prefix = m_impl->PrefixFunction())
    {
        // The host's result is not trusted: past the text it is the text, inside a sequence it is the sequence before
        return RoundDown(text, CallHost([&] { return prefix(text, maxTokens); }));
    }
    // The longest prefix that fits by a search on its length. Counts of BPE tokens do not grow with the text for sure,
    // so this is a prefix that fits and not always the longest. lo fits, hi does not; both start a code point
    std::size_t lo = 0;
    std::size_t hi = text.size();
    while (hi - lo > 1)
    {
        const std::size_t half = lo + ((hi - lo) / 2);
        std::size_t mid = RoundDown(text, half);
        if (mid <= lo)
        {
            mid = RoundUp(text, half);
            if (mid >= hi)
            {
                break;
            }
        }
        if (CountUtf8(text.substr(0, mid)) <= maxTokens)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }
    return lo;
}

template<>
std::size_t TokenMeter::Count<char>(std::string_view text) const
{
    return CountUtf8(text);
}

template<>
std::size_t TokenMeter::Count<wchar_t>(std::wstring_view text) const
{
    if (text.empty())
    {
        return 0;
    }
    if (!m_impl)
    {
        return EstimateTokens(Utf8Size(text));
    }
    return CountUtf8(ConvertString<std::string>(text));
}

template<>
std::size_t TokenMeter::PrefixSize<char>(std::string_view text, std::size_t maxTokens) const
{
    return PrefixUtf8(text, maxTokens);
}

template<>
std::size_t TokenMeter::PrefixSize<wchar_t>(std::wstring_view text, std::size_t maxTokens) const
{
    const auto utf8 = ConvertString<std::string>(text);
    const std::size_t bytes = PrefixUtf8(utf8, maxTokens);
    // The same number of code points of the wide text: the conversion keeps one per code point
    auto codePoints = static_cast<std::size_t>(std::count_if(utf8.begin(), utf8.begin() + static_cast<std::ptrdiff_t>(bytes), [](char ch) { return !IsContinuation(ch); }));
    std::size_t units = 0;
    while (codePoints > 0 && units < text.size())
    {
        char32_t cp = 0;
        units += DecodeWide(text.substr(units), cp);
        --codePoints;
    }
    return units;
}
} // namespace detail

namespace filters
{
namespace
{
using detail::TokenMeter;

int64_t IntegerArgument(const InternalValue& val, const char* filter, const char* argument)
{
    CheckUndefinedUse(val, UndefinedUse::Arithmetic);
    const auto* number = GetIf<int64_t>(&val);
    if (!number)
    {
        throw TemplateRuntimeError(std::string(filter) + "(): " + argument + " must be an integer");
    }
    return *number;
}

// The tokens of str(val), in the template's character type
std::size_t CountValue(const TokenMeter& meter, const InternalValue& val, IRendererCallback* callback)
{
    // str() of an undefined value is empty, which StrictUndefined refuses
    CheckUndefinedUse(val, UndefinedUse::Operator);
    const InternalValue text = TextValue(val, callback);
    if (callback->IsWideTarget())
    {
        const auto view = AsStringView<wchar_t>(text);
        return view ? meter.Count<wchar_t>(*view) : 0;
    }
    const auto view = AsStringView<char>(text);
    return view ? meter.Count<char>(*view) : 0;
}

template<typename CharT>
InternalValue TruncateText(const TokenMeter& meter, const InternalValue& value, const InternalValue& endVal, int64_t length, IRendererCallback* callback)
{
    using String = std::basic_string<CharT>;
    InternalValue text = TextValue(value, callback);
    const auto view = AsStringView<CharT>(text);
    if (!view)
    {
        return text;
    }
    if (length >= 0 && meter.Count<CharT>(*view) <= static_cast<std::uint64_t>(length))
    {
        // The string itself, sharing its text
        text.SetMarkup(value.IsMarkup());
        return text;
    }
    const String end = GetAsSameString(String(), endVal).value_or(String());
    const std::uint64_t endTokens = meter.Count<CharT>(end);
    if (length < 0 || static_cast<std::uint64_t>(length) < endTokens)
    {
        throw TemplateRuntimeError("truncate_tokens(): expected n >= "s + std::to_string(endTokens) + " (the tokens of end), got " + std::to_string(length));
    }

    // The prefix of m tokens and end make at most length tokens, unless the tokens merge across the join: then m drops
    // by the excess. A merging tokenizer settles in a pass or two; one whose counts do not follow the text could take a
    // pass per token of length, which the template sets, so past a few passes m also halves (docs/tasks/0409)
    constexpr int excessPasses = 4;
    auto budget = static_cast<std::size_t>(static_cast<std::uint64_t>(length) - endTokens);
    for (int pass = 1;; ++pass)
    {
        const std::size_t prefixSize = meter.PrefixSize<CharT>(*view, budget);
        // Host text may exceed the cap, and a token budget does not bound characters
        CheckSequenceSize(static_cast<std::uint64_t>(prefixSize) + end.size(), "a truncated string");
        String result(view->substr(0, prefixSize));
        result.append(end);
        const std::size_t tokens = budget == 0 ? 0 : meter.Count<CharT>(result);
        if (budget == 0 || tokens <= static_cast<std::uint64_t>(length))
        {
            return InternalValue(std::move(result));
        }
        const std::size_t excess = tokens - static_cast<std::size_t>(length);
        const std::size_t lowered = budget > excess ? budget - excess : 0;
        budget = pass < excessPasses ? lowered : std::min(lowered, budget / 2);
    }
}
// The order pack considers the items in: that of sort(attribute=by, reverse=reverse), or their own, the last first with
// reverse
std::vector<std::size_t> ConsiderationOrder(const InternalValueList& items, bool byGiven, const InternalValue& by, bool reverse, RenderContext& context)
{
    if (byGiven)
    {
        return SortedOrderByPaths(items, AttributeSortPaths(by, true), reverse ? BinaryExpression::LogicalGt : BinaryExpression::LogicalLt, BinaryExpression::CaseInsensitive, context);
    }
    std::vector<std::size_t> order(items.size());
    for (std::size_t n = 0; n != order.size(); ++n)
    {
        order[n] = reverse ? order.size() - 1 - n : n;
    }
    return order;
}

// The UTF-8 texts of one batch call, a wide text converted
class ChunkTexts
{
public:
    explicit ChunkTexts(bool wide) noexcept
        : m_wide(wide)
    {
    }

    [[nodiscard]] std::size_t Size() const noexcept { return m_texts.size() + m_converted.size(); }
    [[nodiscard]] std::uint64_t Bytes() const noexcept { return m_bytes; }

    void Add(InternalValue text)
    {
        if (m_wide)
        {
            const auto view = AsStringView<wchar_t>(text);
            m_converted.push_back(view ? ConvertString<std::string>(*view) : std::string());
            m_bytes += m_converted.back().size();
            return;
        }
        const auto view = AsStringView<char>(text);
        m_bytes += view ? view->size() : 0;
        m_texts.push_back(std::move(text));
    }

    // Taken once the texts no longer move
    [[nodiscard]] std::vector<std::string_view> Views() const
    {
        if (m_wide)
        {
            return { m_converted.begin(), m_converted.end() };
        }
        std::vector<std::string_view> views;
        views.reserve(m_texts.size());
        for (const auto& text : m_texts)
        {
            const auto view = AsStringView<char>(text);
            views.push_back(view ? *view : std::string_view());
        }
        return views;
    }

private:
    bool m_wide;
    InternalValueList m_texts;
    std::vector<std::string> m_converted;
    std::uint64_t m_bytes = 0;
};

// In a handler of an item's data error: rethrown for the first item of a call, else kept for when packing reaches it
void KeepDataError(bool first, std::exception_ptr& failure)
{
    if (first)
    {
        throw;
    }
    failure = std::current_exception();
}

// The tokens of the items of order from first on, in one host call (docs/tasks/0396). A call takes at most
// maxChunkItems texts and stops after the one that reaches maxChunkBytes of UTF-8, so a batch keeps at most that much
// text alive past what the per-item path keeps. The first item's error leaves as the per-item path raises it; a later
// item whose text fails as template data does (an undefined value, a runtime error) ends the call before it, and the error
// is kept in failure for when packing reaches that item. Every other error (a limit, a cancel, a host's) leaves at once
std::vector<std::size_t> CountChunk(const TokenMeter& meter, const InternalValueList& items, const std::vector<std::size_t>& order, std::size_t first, const InternalValueList* path, RenderContext& context, std::exception_ptr& failure)
{
    constexpr std::size_t maxChunkItems = 1024;
    constexpr std::uint64_t maxChunkBytes = std::uint64_t{ 256 } * 1024;
    auto* callback = context.GetRendererCallback();
    const auto textOf = [&](const InternalValue& value) {
        // str() of an undefined value is empty, which StrictUndefined refuses (as CountValue)
        CheckUndefinedUse(value, UndefinedUse::Operator);
        return TextValue(value, callback);
    };
    ChunkTexts texts(callback->IsWideTarget());
    for (std::size_t position = first; position != order.size() && texts.Size() < maxChunkItems && texts.Bytes() < maxChunkBytes; ++position)
    {
        InternalValue text;
        try
        {
            const InternalValue& item = items[order[position]];
            text = path ? textOf(ItemAttribute(item, *path, context)) : textOf(item);
        }
        catch (const UndefinedError&)
        {
            KeepDataError(position == first, failure);
            break;
        }
        catch (const TemplateRuntimeError&)
        {
            KeepDataError(position == first, failure);
            break;
        }
        texts.Add(std::move(text));
    }
    return meter.CountBatchUtf8(texts.Views());
}

// The tokens of pack's items by their position in the consideration order, each measured once: one at a time, or with a
// batch count function in calls over the next items, made when packing reaches an item not yet measured
class ItemMeter
{
public:
    ItemMeter(const TokenMeter& meter, const InternalValueList& items, const std::vector<std::size_t>& order, const InternalValueList* path, RenderContext& context)
        : m_meter(meter)
        , m_items(items)
        , m_order(order)
        , m_path(path)
        , m_context(context)
    {
    }

    std::size_t Tokens(std::size_t position)
    {
        if (!m_meter.CountsBatches())
        {
            const InternalValue& item = m_items[m_order[position]];
            auto* callback = m_context.GetRendererCallback();
            return m_path ? CountValue(m_meter, ItemAttribute(item, *m_path, m_context), callback) : CountValue(m_meter, item, callback);
        }
        if (position == m_chunkStart + m_counts.size())
        {
            // The previous call ended before this item as its text failed
            if (m_failure)
            {
                std::rethrow_exception(m_failure);
            }
            m_chunkStart = position;
            m_counts = CountChunk(m_meter, m_items, m_order, position, m_path, m_context, m_failure);
        }
        return m_counts[position - m_chunkStart];
    }

private:
    const TokenMeter& m_meter;
    const InternalValueList& m_items;
    const std::vector<std::size_t>& m_order;
    const InternalValueList* m_path;
    RenderContext& m_context;
    std::vector<std::size_t> m_counts;
    std::size_t m_chunkStart = 0;
    std::exception_ptr m_failure;
};
} // namespace

TokenBudget::TokenBudget(const FilterParams& params, Mode mode)
    : m_mode(mode)
{
    switch (m_mode)
    {
    case CountMode:
    {
        static const auto args = MakeArgumentsTable({});
        ParseParams(args, params);
        break;
    }
    case TruncateMode:
    {
        static const auto args = MakeArgumentsTable({ { "n", true }, { "end", false, "..."s } });
        ParseParams(args, params);
        break;
    }
    case PackMode:
    {
        static const auto args = MakeArgumentsTable({ { "budget", true },
                                                      { "attribute", false },
                                                      { "by", false },
                                                      { "reverse", false, InternalValue(false) },
                                                      { "reserve", false, InternalValue(int64_t{ 0 }) },
                                                      { "stop", false, InternalValue(false) } });
        ParseParams(args, params);
        break;
    }
    }
}

InternalValue TokenBudget::Filter(const InternalValue& baseVal, RenderContext& context)
{
    switch (m_mode)
    {
    case CountMode:
    {
        auto* callback = context.GetRendererCallback();
        const TokenMeter meter(callback->GetSettings().tokenizer);
        // A host count above the int range saturates rather than wrapping negative
        const std::size_t count = CountValue(meter, baseVal, callback);
        return InternalValue(static_cast<int64_t>(std::min<std::size_t>(count, static_cast<std::size_t>(std::numeric_limits<int64_t>::max()))));
    }
    case TruncateMode:
        return Truncate(baseVal, context);
    case PackMode:
        return Pack(baseVal, context);
    }
    return InternalValue();
}

InternalValue TokenBudget::Truncate(const InternalValue& baseVal, RenderContext& context)
{
    auto* callback = context.GetRendererCallback();
    const auto length = IntegerArgument(GetArgumentValue("n", context), "truncate_tokens", "n");
    const auto endVal = GetArgumentValue("end", context);
    // end is joined to the text, which an undefined one refuses under StrictUndefined
    CheckUndefinedUse(endVal, UndefinedUse::Operator);
    if (!IsStringValue(endVal) && !endVal.IsUndefined())
    {
        throw TemplateRuntimeError("truncate_tokens(): end must be a string");
    }
    CheckUndefinedUse(baseVal, UndefinedUse::Operator);
    const TokenMeter meter(callback->GetSettings().tokenizer);
    return callback->IsWideTarget() ? TruncateText<wchar_t>(meter, baseVal, endVal, length, callback)
                                    : TruncateText<char>(meter, baseVal, endVal, length, callback);
}

InternalValue TokenBudget::Pack(const InternalValue& baseVal, RenderContext& context)
{
    auto* callback = context.GetRendererCallback();
    bool attributeGiven = false;
    bool byGiven = false;
    const auto budgetVal = GetArgumentValue("budget", context);
    const auto attribute = GetArgumentValue("attribute", context, attributeGiven);
    const auto by = GetArgumentValue("by", context, byGiven);
    const auto reverse = ConvertToBool(GetArgumentValue("reverse", context));
    const auto reserveVal = GetArgumentValue("reserve", context);
    const auto stop = ConvertToBool(GetArgumentValue("stop", context));
    attributeGiven = IsArgumentSet(attribute, attributeGiven);
    byGiven = IsArgumentSet(by, byGiven);

    const auto budget = IntegerArgument(budgetVal, "pack", "budget");
    const auto reserve = IntegerArgument(reserveVal, "pack", "reserve");
    if (budget < 0 || reserve < 0)
    {
        throw TemplateRuntimeError("pack(): budget and reserve must not be negative");
    }

    bool isConverted = false;
    const ListAdapter source = ConvertToList(baseVal, isConverted, false);
    if (!isConverted)
    {
        if (IsNotIterableValue(baseVal))
        {
            ThrowNotIterableValue(baseVal);
        }
        // An undefined value is an empty sequence, which StrictUndefined refuses
        CheckUndefinedUse(baseVal, UndefinedUse::Operator);
        return ListAdapter::CreateAdapter(InternalValueList());
    }
    // Iterated once and kept as owned values, as `list` and `sort` copy them: a generator is consumed and a lent item
    // does not outlive its statement. A generator is held to the sequence cap as it grows
    InternalValueList items = source.ToValueList();
    // Nothing is left of the budget to put an item in
    if (reserve > budget)
    {
        return ListAdapter::CreateAdapter(InternalValueList());
    }

    const auto order = ConsiderationOrder(items, byGiven, by, reverse, context);

    const InternalValueList path = attributeGiven ? AttributePathOf(attribute) : InternalValueList();
    const TokenMeter meter(callback->GetSettings().tokenizer);
    auto remaining = static_cast<std::uint64_t>(budget) - static_cast<std::uint64_t>(reserve);
    std::vector<bool> kept(items.size(), false);
    ItemMeter itemMeter(meter, items, order, attributeGiven ? &path : nullptr, context);
    // An item is measured when it is considered, at most once, and none once the budget is spent
    for (std::size_t position = 0; position != order.size(); ++position)
    {
        if (remaining == 0)
        {
            break;
        }
        const std::size_t tokens = itemMeter.Tokens(position);
        if (tokens <= remaining)
        {
            kept[order[position]] = true;
            remaining -= tokens;
        }
        else if (stop)
        {
            break;
        }
    }

    InternalValueList result;
    for (std::size_t index = 0; index != items.size(); ++index)
    {
        if (kept[index])
        {
            result.push_back(std::move(items[index]));
        }
    }
    return ListAdapter::CreateAdapter(std::move(result));
}

} // namespace filters
} // namespace v2
} // namespace jinja2
