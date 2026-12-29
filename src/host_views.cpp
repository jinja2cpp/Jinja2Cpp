#include "host_views.h"

#include "internal_value.h"
#include "public_host_object.h"
#include "render_context.h"

#include <jinja2cpp/value.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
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
bool HasItems(const Value& value)
{
    return value.GetIf<ValuesList>() != nullptr || value.GetIf<ValuesMap>() != nullptr;
}

// Every view, of either character type
struct AnyView
{
    JINJA2CPP_ALWAYS_INLINE void operator()(Value& value) const
    {
        // Several items may view one argument: the sequence cap bounds each copy
        if (const auto* view = value.GetIf<std::string_view>())
        {
            CheckSequenceSize(view->size(), "a string a host's call returned");
            value = std::string(*view);
        }
        else if (const auto* wideView = value.GetIf<std::wstring_view>())
        {
            CheckSequenceSize(wideView->size(), "a string a host's call returned");
            value = std::wstring(*wideView);
        }
    }
};

struct ViewInto
{
    std::string_view text;

    void operator()(Value& value) const
    {
        if (const auto* view = value.GetIf<std::string_view>(); view && detail::IsViewInto(*view, text))
        {
            CheckSequenceSize(view->size(), "a string a host's call returned");
            value = std::string(*view);
        }
    }
};

// Calls `own` for the items of `container`, a list or a map; those that are lists or maps themselves go to `pending`
template<typename Own>
void OwnItems(Value& container, std::vector<Value*>& pending, const Own& own)
{
    const auto ownItem = [&pending, &own](Value& item) {
        own(item);
        if (HasItems(item))
        {
            pending.push_back(&item);
        }
    };
    if (auto* list = container.GetIf<ValuesList>())
    {
        std::for_each(list->begin(), list->end(), ownItem);
    }
    else if (auto* map = container.GetIf<ValuesMap>())
    {
        for (auto& entry : *map)
        {
            ownItem(entry.second);
        }
    }
}

// Iterative: the nesting of what the host built is unbounded. A list or a map with no list or map in it allocates nothing
template<typename Own>
void OwnAllItems(Value& container, const Own& own)
{
    std::vector<Value*> pending;
    OwnItems(container, pending, own);
    while (!pending.empty())
    {
        auto* next = pending.back();
        pending.pop_back();
        OwnItems(*next, pending, own);
    }
}
} // namespace

void OwnView(Value& value)
{
    AnyView{}(value);
}

void ForEachItem(Value& container, const std::function<void(Value&)>& fn)
{
    OwnAllItems(container, fn);
}

void OwnViews(Value& value)
{
    if (HasItems(value))
    {
        OwnAllItems(value, AnyView{});
        return;
    }
    AnyView{}(value);
}

void LendContainers(Value& value, const std::shared_ptr<const void>& owner)
{
    const auto lend = [&owner](Value& item) {
        if (auto* list = item.GetIf<GenericList>(); list && list->IsValid())
        {
            *list = WithOwner(owner, std::move(*list));
        }
        else if (auto* map = item.GetIf<GenericMap>(); map && map->GetAccessor() && !IsSelfOwningHostMap(*map->GetAccessor()))
        {
            *map = WithOwner(owner, std::move(*map));
        }
    };
    if (HasItems(value))
    {
        OwnAllItems(value, lend);
        return;
    }
    lend(value);
}

InternalValue HostResultToInternal(Value&& value)
{
    if (auto text = OwnedTextOfView(value))
    {
        return std::move(*text);
    }
    if (HasItems(value))
    {
        OwnAllItems(value, AnyView{});
    }
    return Value2IntValue(std::move(value));
}

void detail::OwnItemViewsInto(Value& container, std::string_view text)
{
    OwnAllItems(container, ViewInto{ text });
}
} // namespace v2
} // namespace jinja2
