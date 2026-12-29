#ifndef JINJA2CPP_SRC_HOST_VIEWS_H
#define JINJA2CPP_SRC_HOST_VIEWS_H

#include "internal_value.h"
#include "public_host_object.h"

#include <jinja2cpp/value.h>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The string views host code hands back to the engine (docs/tasks/0661, 0665). What the engine passes to a host's
// callable, object, map or sandbox policy is often a temporary of that call, and a std::string_view the host returns may
// point into it, so the engine copies such a view before the call's arguments go. Reflected data (GenericList,
// GenericMap) in a result is the host's own and stays borrowed; what a host object returns keeps the object
// (LendContainers)

namespace jinja2
{
inline namespace v2
{
// The text of a string view `value` holds, copied once into the engine's own; empty for any other value. The copy is
// the engine's allocation, which the sequence cap bounds
inline std::optional<InternalValue> OwnedTextOfView(const Value& value)
{
    if (const auto* view = value.GetIf<std::string_view>())
    {
        CheckSequenceSize(view->size(), "a string a host's call returned");
        return InternalValue::FromText(*view);
    }
    if (const auto* wideView = value.GetIf<std::wstring_view>())
    {
        CheckSequenceSize(wideView->size(), "a string a host's call returned");
        return InternalValue::FromText(*wideView);
    }
    return std::nullopt;
}

// Makes `value` own its text if it is a string view
void OwnView(Value& value);

// Calls `fn` for each item of `container`, a ValuesList or a ValuesMap, and of the lists and maps in it at any depth
void ForEachItem(Value& container, const std::function<void(Value&)>& fn);

// Makes every string view in `value`, alone or in a ValuesList or ValuesMap at any depth, own its text
void OwnViews(Value& value);

// Makes every GenericList and GenericMap in `value`, alone or in a ValuesList or ValuesMap at any depth, keep `owner`: the
// host object that returned it, whose own data it may refer to (docs/tasks/0723). A host object in it keeps itself
void LendContainers(Value& value, const std::shared_ptr<const void>& owner);

// Whether LendContainers may have something to do for `value`: asked before the owner is made, which may allocate
inline bool MayLendContainers(const Value& value)
{
    if (const auto* map = value.GetIf<GenericMap>())
    {
        const auto* accessor = map->GetAccessor();
        return accessor ? !IsSelfOwningHostMap(*accessor) : false;
    }
    return value.GetIf<GenericList>() != nullptr || value.GetIf<ValuesList>() != nullptr || value.GetIf<ValuesMap>() != nullptr;
}

// What a host's call returned as a value of the engine that refers to none of the call's arguments
InternalValue HostResultToInternal(Value&& value);

namespace detail
{
// Whether `view` points into `text`: std::less orders any two pointers
inline bool IsViewInto(std::string_view view, std::string_view text) noexcept
{
    const std::less<> less;
    return !less(view.data(), text.data()) && less(view.data(), text.data() + text.size());
}
void OwnItemViewsInto(Value& container, std::string_view text);
} // namespace detail

// As OwnViews, for the views that point into `text` only: the name a map was asked for. Any other view is of the map's
// own data and stays borrowed, so that a reflected string is read without a copy
inline void OwnViewsInto(Value& value, std::string_view text)
{
    if (const auto* view = value.GetIf<std::string_view>())
    {
        if (detail::IsViewInto(*view, text))
        {
            CheckSequenceSize(view->size(), "a string a host's call returned");
            value = std::string(*view);
        }
    }
    else if (value.GetIf<ValuesList>() || value.GetIf<ValuesMap>())
    {
        detail::OwnItemViewsInto(value, text);
    }
}
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_HOST_VIEWS_H
