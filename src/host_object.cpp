#include "host_object.h"

#include "engine_errors.h"
#include "expression_evaluator.h"
#include "internal_value.h"
#include "intrusive_ptr.h"

#include <jinja2cpp/host_object.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/value.h>

#include <cstddef>
#include <cstdint>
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
// The public view of a host object handed to the host's API (a GenericMap): its attributes by
// name, as the template reads them
class HostObjectView final : public IMapItemAccessor
{
public:
    explicit HostObjectView(IntrusivePtr<const HostObjectAccessor> accessor) noexcept
        : m_accessor(std::move(accessor))
    {
    }

    [[nodiscard]] size_t GetSize() const override { return m_accessor->GetSize(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return m_accessor->HasValue(name); }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override { return IntValue2Value(m_accessor->GetItem(name)); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return {}; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const HostObjectView*>(&other);
        return view != nullptr && view->m_accessor->GetIdentity() == m_accessor->GetIdentity();
    }

private:
    IntrusivePtr<const HostObjectAccessor> m_accessor;
};

// x.name, as Jinja2's Environment.getattr: the attribute, else the item under the name
std::optional<InternalValue> AttrThenItem(const IEngineHostObject& host, const std::string& name)
{
    if (auto attr = host.GetAttr(name))
    {
        return attr;
    }
    return host.GetItemByName(name);
}
} // namespace

InternalValue IEngineHostObject::Call(const CallParams& /*params*/, RenderContext& /*context*/) const
{
    throw TemplateRuntimeError(std::string("'") + TypeName() + "' object is not callable");
}

bool IEngineHostObject::Truth() const
{
    const auto length = Len();
    return !length || *length != 0;
}

std::optional<size_t> IEngineHostObject::Hash() const
{
    return std::hash<const void*>()(Identity());
}

std::vector<std::string> HostObjectAccessor::GetKeys() const
{
    std::vector<std::string> keys;
    for (auto& key : GetKeyValues())
    {
        if (IsStringValue(key))
        {
            keys.push_back(AsString(key));
        }
    }
    return keys;
}

// A mapping's items: its keys, as iter(x) gives them, with x[key]
std::vector<KeyValuePair> HostObjectAccessor::GetEntries() const
{
    std::vector<KeyValuePair> entries;
    const auto* host = GetHostObject();
    for (auto& key : GetKeyValues())
    {
        auto value = host->GetItem(key);
        entries.push_back(KeyValuePair{ std::move(key), value ? std::move(*value) : InternalValue() });
    }
    return entries;
}

// x.items(): the host's own pairs where its `items` is not the container's, else the entries above
std::vector<KeyValuePair> HostObjectAccessor::GetItemEntries() const
{
    const auto* host = GetHostObject();
    if (host->IsMapping())
    {
        if (auto items = host->Items())
        {
            return std::move(*items);
        }
    }
    return GetEntries();
}

InternalValueList HostObjectAccessor::GetKeyValues() const
{
    const auto* host = GetHostObject();
    if (!host->IsMapping())
    {
        return {};
    }
    const auto keys = host->Iterate();
    return keys ? keys->ToValueList() : InternalValueList();
}

bool HostObjectAccessor::ShouldExtendLifetime() const
{
    return false;
}

bool HostObjectAccessor::HasAttributes() const
{
    return true;
}

const void* HostObjectAccessor::GetIdentity() const
{
    return GetHostObject()->Identity();
}

MapAttrPolicy HostObjectAccessor::GetAttrPolicy() const
{
    return MapAttrPolicy::Host;
}

const char* HostObjectAccessor::GetObjectClass() const
{
    // A mapping is a map to the engine's generic code; any other object is an object
    const auto* host = GetHostObject();
    return host->IsMapping() ? nullptr : host->TypeName();
}

bool HostObjectAccessor::Iterates() const
{
    return GetHostObject()->IsIterable();
}

size_t HostObjectAccessor::GetSize() const
{
    return GetHostObject()->Len().value_or(0);
}

bool HostObjectAccessor::HasValue(const std::string& name) const
{
    return AttrThenItem(*GetHostObject(), name).has_value();
}

InternalValue HostObjectAccessor::GetItem(const std::string& name) const
{
    auto value = AttrThenItem(*GetHostObject(), name);
    return value ? std::move(*value) : InternalValue();
}

// x[key], as Jinja2's Environment.getitem: the item, else the attribute named by a string key
std::optional<InternalValue> HostObjectAccessor::FindItem(const InternalValue& key) const
{
    const auto* host = GetHostObject();
    if (auto item = host->GetItem(key))
    {
        return item;
    }
    if (IsStringValue(key))
    {
        return host->GetAttr(AsString(key));
    }
    return std::nullopt;
}

GenericMap HostObjectAccessor::CreateGenericMap() const
{
    return GenericMap(std::make_shared<const HostObjectView>(IntrusivePtr<const HostObjectAccessor>(this)));
}

bool HostObjectAccessor::GetIteration(ListAdapter& items) const
{
    auto iteration = GetHostObject()->Iterate();
    if (!iteration)
    {
        return false;
    }
    items = std::move(*iteration);
    return true;
}

namespace host
{
Callable MakeCall(const InternalValue& object, const IEngineHostObject& host)
{
    if (!host.IsCallable())
    {
        throw TemplateRuntimeError(std::string("'") + host.TypeName() + "' object is not callable");
    }
    // The callable holds the value, which keeps the object alive while the callable lives
    return Callable(Callable::GlobalFunc, [object](const CallParams& params, RenderContext& context) { return GetHostObject(object)->Call(params, context); });
}

InternalValue Html(const IEngineHostObject& host, bool wideTarget)
{
    const auto html = host.Html();
    auto result = wideTarget ? InternalValue(ConvertString<std::wstring>(html)) : InternalValue(html);
    result.SetMarkup();
    return result;
}

int64_t Len(const IEngineHostObject& host)
{
    const auto length = host.Len();
    if (!length)
    {
        throw TemplateRuntimeError(std::string("object of type '") + host.TypeName() + "' has no len()");
    }
    return static_cast<int64_t>(*length);
}

InternalValue Slice(const IEngineHostObject& host, const InternalValue& start, const InternalValue& stop, const InternalValue& step)
{
    auto result = host.GetSlice(start, stop, step);
    if (!result)
    {
        throw TemplateRuntimeError(std::string("'") + host.TypeName() + "' object is not subscriptable");
    }
    return std::move(*result);
}

ListAdapter Reversed(const IEngineHostObject& host)
{
    auto result = host.Reversed();
    if (!result)
    {
        throw TemplateRuntimeError(std::string("'") + host.TypeName() + "' object is not reversible");
    }
    return std::move(*result);
}

std::optional<ListAdapter> AsSequence(const IEngineHostObject& host)
{
    if (!host.IsSequence())
    {
        return std::nullopt;
    }
    auto items = host.SequenceItems();
    if (items && host.IsTuple())
    {
        items->MarkAsTuple();
    }
    return items;
}

std::optional<ListAdapter> AsSetView(const IEngineHostObject& host)
{
    const std::string_view type = host.TypeName();
    if (type != "dict_keys" && type != "dict_items")
    {
        return std::nullopt;
    }
    auto items = host.Iterate();
    if (!items)
    {
        return std::nullopt;
    }
    auto values = items->ToValueList();
    if (type == "dict_items")
    {
        // The pairs of the engine's own dict_items, which compare with a template's tuple and an engine view's items
        for (auto& value : values)
        {
            const auto* pair = GetHostObject(value);
            auto parts = pair && pair->IsTuple() ? pair->Iterate() : std::nullopt;
            if (parts && parts->GetSize() == 2)
            {
                auto both = parts->ToValueList();
                value = InternalValue(KeyValuePair{ std::move(both[0]), std::move(both[1]) });
            }
        }
    }
    return ListAdapter::CreateIterator(std::move(values), type == "dict_keys" ? IteratorKind::DictKeys : IteratorKind::DictItems);
}

bool Equal(const IEngineHostObject* left, const InternalValue& leftValue, const IEngineHostObject* right, const InternalValue& rightValue)
{
    if (left)
    {
        if (auto result = left->Equals(rightValue))
        {
            return *result;
        }
    }
    if (right)
    {
        if (auto result = right->Equals(leftValue))
        {
            return *result;
        }
    }
    // Python's default __eq__: the same object
    return left != nullptr && right != nullptr && left->Identity() == right->Identity();
}
namespace
{
// Per thread, not per render (detail::RenderThreadState): the scope spans only DropDuplicates' sort, which runs no
// sink write and so never suspends. A host callback inside it that renders another template sees it too: that
// render's host orderings decline for the duration (task 0582 tracks it)
thread_local bool t_nativeOrderOnly = false;

bool IsOrderingOperator(HostOperator op)
{
    return op >= HostOperator::Less && op <= HostOperator::GreaterEqual;
}
} // namespace

NativeOrderScope::NativeOrderScope()
    : m_previous(t_nativeOrderOnly)
{
    t_nativeOrderOnly = true;
}

NativeOrderScope::~NativeOrderScope()
{
    t_nativeOrderOnly = m_previous;
}

std::optional<InternalValue> Operate(HostOperator op, const IEngineHostObject* left, const InternalValue& leftValue, const IEngineHostObject* right, const InternalValue& rightValue)
{
    if (t_nativeOrderOnly && IsOrderingOperator(op))
    {
        return std::nullopt;
    }
    if (left)
    {
        if (auto result = left->Operate(op, rightValue, HostOperandSide::Left))
        {
            return result;
        }
    }
    if (right)
    {
        return right->Operate(op, leftValue, HostOperandSide::Right);
    }
    return std::nullopt;
}

std::optional<InternalValue> OperateUnary(HostOperator op, const IEngineHostObject& object)
{
    return object.Operate(op, InternalValue(NoneValue()), HostOperandSide::Left);
}

namespace
{
bool HasListOrTupleRepr(const IEngineHostObject& host)
{
    const auto kind = host.ReprKind();
    return (kind == HostReprKind::List || kind == HostReprKind::Tuple) && host.IsSequence() && host.IsTuple() == (kind == HostReprKind::Tuple);
}
} // namespace

const IEngineHostObject* PlainContainer(const InternalValue& value)
{
    const auto* host = GetHostObject(value);
    return host && (HasListOrTupleRepr(*host) || HasDictRepr(*host)) ? host : nullptr;
}

std::optional<ListAdapter> PlainListOrTuple(const InternalValue& value)
{
    const auto* host = GetHostObject(value);
    if (!host || !HasListOrTupleRepr(*host))
    {
        return std::nullopt;
    }
    auto items = host->Iterate();
    if (items && host->IsTuple())
    {
        items->MarkAsTuple();
    }
    return items;
}

std::optional<InternalValue> PlainListOrTupleValue(const InternalValue& value)
{
    auto items = PlainListOrTuple(value);
    if (!items)
    {
        return std::nullopt;
    }
    return InternalValue(std::move(*items));
}

bool HasDictRepr(const IEngineHostObject& host)
{
    return host.ReprKind() == HostReprKind::Dict && host.IsMapping() && host.IsDict();
}

void SetItem(const IEngineHostObject& host, const InternalValue& key, const InternalValue& value)
{
    if (!host.SetItem(key, value))
    {
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "'" + std::string(host.TypeName()) + "' object does not support item assignment");
    }
}
} // namespace host

} // namespace v2
} // namespace jinja2
