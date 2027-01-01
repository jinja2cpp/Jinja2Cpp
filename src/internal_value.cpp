#include "internal_value.h"
#include "printed_address.h"

#include "big_int.h"
#include "borrowed_cells.h"
#include "cycle_collector.h"
#include "engine_errors.h"
#include "expression_evaluator.h"
#include "generic_adapters.h"
#include "host_call_context.h"
#include "host_object.h"
#include "host_views.h"
#include "out_stream.h"
#include "public_host_object.h"
#include "intrusive_ptr.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "render_failure.h"
#include "render_suspension.h"
#include "set_index.h"
#include "shared_value.h"
#include "span.h"
#include "template_dict.h"
#include "undefined.h"
#include "value_visitors.h"

#include <jinja2cpp/exception.h>
#include <jinja2cpp/big_int.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/json_adapter.h>
#include <jinja2cpp/markup.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/value.h>
#include <jinja2cpp/value_ptr.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <typeinfo>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace jinja2
{
inline namespace v2
{
void ThrowSequenceTooLong(uint64_t size, const char* what)
{
    // Past the built-in cap, a render with a maxSequenceSize of its own reports its limit too
    if (size > MaxSequenceSize && detail::t_renderLimits.maxSequenceSize == MaxSequenceSize)
    {
        throw ResourceLimitError(std::string(what) + " of length " + std::to_string(size) + " is too long");
    }
    throw ResourceLimitError("maxSequenceSize",
                             std::string(what) + " of length " + std::to_string(size) + " is longer than " + std::to_string(detail::t_renderLimits.maxSequenceSize));
}

void visitors::BinaryMathOperation::ThrowConcatenation(const char* leftType, const char* rightType)
{
    const std::string name = std::strcmp(leftType, "_GroupTuple") == 0 ? "tuple" : leftType;
    throw TemplateRuntimeError("can only concatenate " + name + " (not \"" + rightType + "\") to " + name);
}

void visitors::BinaryMathOperation::ThrowUnsupportedOperands(BinaryExpression::Operation oper,
                                                             const char* leftType,
                                                             const char* rightType,
                                                             bool leftConcatenates,
                                                             bool leftRepeats,
                                                             bool rightRepeats)
{
    using namespace std::string_literals;
    const BinaryMathOperation op(oper);
    if (op.IsOrdering())
    {
        throw TemplateRuntimeError("'"s + op.OperatorName() + "' not supported between instances of '" + leftType + "' and '" + rightType + "'");
    }
    if (oper == BinaryExpression::Plus && std::strcmp(leftType, "str") == 0)
    {
        throw TemplateRuntimeError("can only concatenate str (not \""s + rightType + "\") to str");
    }
    if (oper == BinaryExpression::Plus && leftConcatenates)
    {
        ThrowConcatenation(leftType, rightType);
    }
    if (oper == BinaryExpression::Mul && (leftRepeats || rightRepeats))
    {
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "can't multiply sequence by non-int of type '"s + (leftRepeats ? rightType : leftType) + "'");
    }
    throw TemplateRuntimeError("unsupported operand type(s) for "s + op.OperatorName() + ": '" + leftType + "' and '" + rightType + "'");
}

namespace
{
// ValueObject's allocation function with a memory budget: allocates first, so that a failed allocation charges nothing
JINJA2CPP_NOINLINE void* NewChargedObject(std::size_t size)
{
    void* ptr = ::operator new(size);
    ChargeObjectMemory(size);
    return ptr;
}
} // namespace

void* ValueObject::operator new(std::size_t size)
{
    // Without a budget a jump to the global allocation function: charging after it would keep a frame across the call
    if (!RenderMemoryCounted())
    {
        return ::operator new(size);
    }
    return NewChargedObject(size);
}

void ValueObject::operator delete(void* ptr, std::size_t size) noexcept
{
    ReleaseRenderMemory(size);
    ::operator delete(ptr);
}

namespace detail
{
namespace
{
// Nested deletions past this depth wait on the thread's pending list. A level is an
// object's destructor and its container's: some hundred bytes of stack, more under ASan
constexpr unsigned MaxNestedDestroy = 64;

// The objects waiting to be deleted. Trivially destructible, so values that other
// thread_local objects release when the thread ends still find it
struct PendingDestroy
{
    unsigned depth;
    std::size_t size;
    std::size_t capacity;
    const ValueObject** items;
};
thread_local PendingDestroy t_pendingDestroy{};

// False when the list cannot grow: the caller deletes the object at once
bool DeferDestroy(PendingDestroy& pending, const ValueObject* obj) noexcept
{
    if (pending.size == pending.capacity)
    {
        const std::size_t capacity = pending.capacity == 0 ? 256 : pending.capacity * 2;
        // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory): no destructor, see PendingDestroy
        void* items = std::realloc(static_cast<void*>(pending.items), capacity * sizeof(*pending.items));
        if (!items)
        {
            return false;
        }
        pending.items = static_cast<const ValueObject**>(items);
        pending.capacity = capacity;
    }
    pending.items[pending.size++] = obj;
    return true;
}
} // namespace

void DestroyValueObject(const ValueObject* obj) noexcept
{
    auto& pending = t_pendingDestroy;
    if (pending.depth >= MaxNestedDestroy && DeferDestroy(pending, obj))
    {
        return;
    }
    ++pending.depth;
    delete obj; // NOLINT(cppcoreguidelines-owning-memory): its last reference went
    if (pending.depth == 1 && pending.items)
    {
        // Each of these may defer more of its own
        while (pending.size != 0)
        {
            delete pending.items[--pending.size]; // NOLINT(cppcoreguidelines-owning-memory)
        }
        std::free(static_cast<void*>(pending.items)); // NOLINT(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory)
        pending.items = nullptr;
        pending.capacity = 0;
    }
    --pending.depth;
}
} // namespace detail

namespace
{
// What SetParentData makes: the value's own object and the value it was taken from, kept
// alive together. The value keeps pointing into its own object, so readers never see this
class Anchor final : public ValueObject
{
public:
    Anchor(ValueObjectPtr inner, InternalValue parent)
        : m_inner(std::move(inner))
        , m_parent(std::move(parent))
    {
        SetAnchor();
        SetClonesOnCopy(m_inner && m_inner->ClonesOnCopy());
        SetTraversable();
    }

    void Traverse(const TraverseFn& fn) const override
    {
        if (m_inner)
        {
            fn(m_inner.get());
        }
        TraverseValue(m_parent, fn);
    }

    [[nodiscard]] const ValueObjectPtr& Inner() const noexcept { return m_inner; }
    [[nodiscard]] const InternalValue& Parent() const noexcept { return m_parent; }

private:
    ValueObjectPtr m_inner;
    InternalValue m_parent;
};

const Anchor* AsAnchor(const ValueObject* obj)
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): IsAnchor() names the dynamic type
    return obj && obj->IsAnchor() ? static_cast<const Anchor*>(obj) : nullptr;
}

// The object of a value without the anchor SetParentData gave it
ValueObjectPtr OwnObject(const ValueObjectPtr& obj)
{
    const auto* anchor = AsAnchor(obj.get());
    return anchor ? anchor->Inner() : obj;
}
} // namespace

ValueObjectPtr OwnObjectOf(const InternalValue& val)
{
    return OwnObject(detail::InternalValueAccess::ObjectPtr(val));
}

namespace
{
// Whether a value read from a container points into what the container owns. A number, bool,
// none, undefined, inline string or string whose text the value's own object holds does not: an
// anchor would only keep the container alive, and storing the value back into it would make a
// cycle the collector has to walk for (docs/tasks/0444, 0450)
bool NeedsParent(const detail::ValueStorage& imm, const ValueObject* inner)
{
    const auto index = imm.index();
    if (index < detail::IndexOf<detail::HeapString<char>>)
    {
        return inner != nullptr;
    }
    if (const auto* str = std::get_if<detail::HeapString<char>>(&imm))
    {
        return inner != str->object;
    }
    if (const auto* str = std::get_if<detail::HeapString<wchar_t>>(&imm))
    {
        return inner != str->object;
    }
    // A view that has an object of its own is kept by it (ViewOwner, docs/tasks/0670)
    if (std::holds_alternative<detail::StringView<char>>(imm) || std::holds_alternative<detail::StringView<wchar_t>>(imm))
    {
        return inner == nullptr;
    }
    return true;
}
} // namespace

void InternalValue::SetParentData(const InternalValue& val)
{
    ValueObjectPtr inner = OwnObject(m_obj);
    if (val.IsUndefined() || !NeedsParent(m_imm, inner.get()))
    {
        m_obj = std::move(inner);
        return;
    }
    // The parent is kept without its own parent, as the chain a.b.c needs only the last link
    InternalValue parent;
    parent.m_imm = val.m_imm;
    parent.m_obj = OwnObject(val.m_obj);
    m_obj = MakeRef<Anchor>(std::move(inner), std::move(parent));
}

InternalValue InternalValue::WithoutParentData() const
{
    InternalValue result;
    result.m_imm = m_imm;
    result.m_obj = OwnObject(m_obj);
    return result;
}

InternalValue::InternalValue(const UndefinedValue& val) noexcept
    : m_imm(UndefinedValue{ val.info, false })
    , m_obj(val.info)
{
}

InternalValue::InternalValue(detail::RendererPtr val)
    : InternalValue(RecursiveWrapper<detail::RendererPtr>(std::move(val)))
{
}

void InternalValue::CloneObject()
{
    // Only a list's accessor clones (a generator)
    const auto* list = std::get_if<detail::ListHandle>(&m_imm);
    if (!list || !list->accessor)
    {
        return;
    }
    auto clone = list->accessor->Clone();
    if (!clone)
    {
        return;
    }
    const auto* anchor = AsAnchor(m_obj.get());
    m_imm = detail::ListHandle{ clone.get(), list->isTuple };
    if (anchor)
    {
        m_obj = MakeRef<Anchor>(std::move(clone), anchor->Parent());
    }
    else
    {
        m_obj = std::move(clone);
    }
}

std::optional<TargetString> TakeString(InternalValue&& val) // NOLINT(cppcoreguidelines-rvalue-reference-param-not-moved): the signature says the caller gives the value up (task 0600)
{
    if (auto str = AsStringView<char>(val))
    {
        return TargetString(std::string(*str));
    }
    if (auto str = AsStringView<wchar_t>(val))
    {
        return TargetString(std::wstring(*str));
    }
    return std::nullopt;
}

ListRef::Iterator::Iterator() = default;

void ListRef::Iterator::Increment()
{
    CountWork();
    m_isFinished = !m_iterator || !(*m_iterator)->MoveNext();
    ++m_currentIndex;
    m_currentVal = m_isFinished || !m_iterator ? InternalValue() : (*m_iterator)->GetCurrent();
}

bool ListRef::Iterator::Equal(const Iterator& other) const
{
    if (!this->m_iterator)
    {
        return !other.m_iterator ? true : other.Equal(*this);
    }

    if (!other.m_iterator)
    {
        return this->m_isFinished;
    }
    return (*this->m_iterator)->GetCurrent() == (*other.m_iterator)->GetCurrent() && this->m_currentIndex == other.m_currentIndex;
}

std::atomic_uint64_t UserCallable::m_gen{};

bool Value::IsEqual(const Value& rhs) const
{
    return this->m_data == rhs.m_data;
}

bool operator==(const Value& lhs, const Value& rhs)
{
    return lhs.IsEqual(rhs);
}

bool operator!=(const Value& lhs, const Value& rhs)
{
    return !(lhs == rhs);
}

namespace
{
// The accessor whose default Find is bridging to its 1.x lookup on this thread: if that
// lookup is the default too, the accessor overrides neither and the defaults would recurse
thread_local const IMapItemAccessor* g_bridgingAccessor = nullptr;

class BridgeGuard
{
public:
    explicit BridgeGuard(const IMapItemAccessor* accessor)
        : m_previous(g_bridgingAccessor)
    {
        g_bridgingAccessor = accessor;
    }
    BridgeGuard(const BridgeGuard&) = delete;
    BridgeGuard& operator=(const BridgeGuard&) = delete;
    BridgeGuard(BridgeGuard&&) = delete;
    BridgeGuard& operator=(BridgeGuard&&) = delete;
    ~BridgeGuard() { g_bridgingAccessor = m_previous; }

private:
    const IMapItemAccessor* m_previous;
};

void CheckNotBridging(const IMapItemAccessor* accessor)
{
    if (g_bridgingAccessor == accessor)
    {
        throw std::logic_error("jinja2::IMapItemAccessor: override Find(std::string_view), or HasValue and GetValueByName");
    }
}
} // namespace

std::optional<Value> IMapItemAccessor::Find(std::string_view name) const
{
    BridgeGuard guard(this);
    std::string key(name);
    if (!HasValue(key))
    {
        return std::nullopt;
    }
    auto value = GetValueByName(key);
    // `key` dies here, and the implementation may have returned a view into it
    OwnViewsInto(value, key);
    return value;
}

bool IMapItemAccessor::Contains(std::string_view name) const
{
    return HasValue(std::string(name));
}

bool IMapItemAccessor::HasValue(const std::string& name) const
{
    CheckNotBridging(this);
    return Find(name).has_value();
}

Value IMapItemAccessor::GetValueByName(const std::string& name) const
{
    CheckNotBridging(this);
    auto value = Find(name);
    return value ? std::move(*value) : Value();
}

bool operator==(const GenericMap& lhs, const GenericMap& rhs)
{
    const auto* lhsAccessor = lhs.GetAccessor();
    const auto* rhsAccessor = rhs.GetAccessor();
    return lhsAccessor != nullptr && rhsAccessor != nullptr && lhsAccessor->IsEqual(*rhsAccessor);
}

bool operator!=(const GenericMap& lhs, const GenericMap& rhs)
{
    return !(lhs == rhs);
}

bool operator==(const UserCallable& lhs, const UserCallable& rhs)
{
    // TODO: rework
    return lhs.IsEqual(rhs);
}

bool operator!=(const UserCallable& lhs, const UserCallable& rhs)
{
    return !(lhs == rhs);
}

bool operator==(const types::ValuePtr<UserCallable>& lhs, const types::ValuePtr<UserCallable>& rhs)
{
    return *lhs == *rhs;
}

bool operator!=(const types::ValuePtr<UserCallable>& lhs, const types::ValuePtr<UserCallable>& rhs)
{
    return !(lhs == rhs);
}

bool operator==(const types::ValuePtr<ValuesMap>& lhs, const types::ValuePtr<ValuesMap>& rhs)
{
    return *lhs == *rhs;
}

bool operator!=(const types::ValuePtr<ValuesMap>& lhs, const types::ValuePtr<ValuesMap>& rhs)
{
    return !(lhs == rhs);
}

bool operator==(const types::ValuePtr<Value>& lhs, const types::ValuePtr<Value>& rhs)
{
    return *lhs == *rhs;
}

bool operator!=(const types::ValuePtr<Value>& lhs, const types::ValuePtr<Value>& rhs)
{
    return !(lhs == rhs);
}

bool operator==(const types::ValuePtr<std::vector<Value>>& lhs, const types::ValuePtr<std::vector<Value>>& rhs)
{
    return *lhs == *rhs;
}

bool operator!=(const types::ValuePtr<std::vector<Value>>& lhs, const types::ValuePtr<std::vector<Value>>& rhs)
{
    return !(lhs == rhs);
}

namespace
{
// Python's ==
bool IsEqualValue(const InternalValue& lhs, const InternalValue& rhs)
{
    return ConvertToBool(Apply2<visitors::BinaryMathOperation>(lhs, rhs, BinaryExpression::LogicalEq));
}
} // namespace

bool InternalValue::IsEqual(const InternalValue& other) const
{
    if (!IsEqualValue(*this, other))
    {
        return false;
    }
    const auto* anchor = AsAnchor(m_obj.get());
    const auto* otherAnchor = AsAnchor(other.m_obj.get());
    if (!anchor || !otherAnchor)
    {
        return anchor == nullptr && otherAnchor == nullptr;
    }
    return IsEqualValue(anchor->Parent(), otherAnchor->Parent());
}

InternalValue Value2IntValue(const Value& val);

bool IsEngineCallSlot(const MapRef& map, std::string_view name)
{
    if (name != "operator()")
    {
        return false;
    }
    const char* objectClass = map.GetObjectClass();
    return objectClass != nullptr && !map.IsHost() && std::string_view(objectClass) != "Namespace";
}

struct SubscriptionVisitor : public visitors::BaseVisitor<>
{
    using BaseVisitor<>::operator();

    template<typename CharT>
    InternalValue operator()(const MapRef& values, const std::basic_string<CharT>& fieldName) const
    {
        if constexpr (std::is_same_v<CharT, char>)
        {
            return GetStringItem(values, fieldName);
        }
        else
        {
            return GetStringItem(values, ConvertString<std::string>(fieldName));
        }
    }

    template<typename CharT>
    InternalValue operator()(const MapRef& values, const std::basic_string_view<CharT>& fieldName) const
    {
        if constexpr (std::is_same_v<CharT, char>)
        {
            return GetStringItem(values, std::string(fieldName));
        }
        else
        {
            return GetStringItem(values, ConvertString<std::string>(fieldName));
        }
    }

    // x['name']: an object of the host language looks among its items first, as Jinja2's
    // getitem does (HostObjectAccessor::FindItem); for every other map it is x.name
    [[nodiscard]] static InternalValue GetStringItem(const MapRef& values, const std::string& field)
    {
        CountWork(field.size());
        if (IsHiddenCallSlot(values, field))
        {
            return InternalValue();
        }
        return values.IsHost() ? FindKey(values, InternalValue(field)) : GetField(values, field);
    }

    // Undefined for a missing name; a user's accessor (IMapItemAccessor) is asked through
    // Find, which a 1.x accessor answers with HasValue first, as its contract allows
    [[nodiscard]] static InternalValue GetField(const MapRef& values, const std::string& field) { return values.GetValueByName(field); }

    // Python indexing: a negative index counts from the end
    static bool NormalizeIndex(int64_t& index, size_t size)
    {
        if (index < 0)
        {
            index += static_cast<int64_t>(size);
        }
        return index >= 0 && static_cast<size_t>(index) < size;
    }

    InternalValue operator()(const ListRef& values, int64_t index) const
    {
        auto size = values.GetSize();
        // An iterator (a lazy filter's generator) has no items: Jinja2 swallows the TypeError
        // (docs/tasks/0383)
        if (!size || !NormalizeIndex(index, *size) || values.GetIteratorKind() != IteratorKind::None)
        {
            return InternalValue();
        }

        return values.GetValueByIndex(index);
    }

    // A key that is not a string is a key of a dict the template owns (1, 1.5, True, none, a tuple);
    // other maps hold strings only, and an unhashable key reads as undefined, as Jinja2 swallows
    // the TypeError
    [[nodiscard]] static InternalValue FindKey(const MapRef& values, const InternalValue& key)
    {
        auto found = values.FindItem(key);
        return found ? std::move(*found) : InternalValue();
    }

    InternalValue operator()(const MapRef& values, int64_t key) const { return FindKey(values, InternalValue(key)); }
    InternalValue operator()(const MapRef& values, bool key) const { return FindKey(values, InternalValue(key)); }
    InternalValue operator()(const MapRef& values, double key) const { return FindKey(values, InternalValue(key)); }
    InternalValue operator()(const MapRef& values, NoneValue /*key*/) const { return FindKey(values, InternalValue(NoneValue{})); }
    InternalValue operator()(const MapRef& values, const KeyValuePair& key) const { return FindKey(values, InternalValue(key)); }
    // An integer outside int64 indexes no sequence (Python's IndexError, which reads as
    // undefined) and is a key like any int (docs/tasks/0270)
    InternalValue operator()(const MapRef& values, const BigIntView& key) const { return FindKey(values, BigIntValue(key)); }
    template<typename T>
    InternalValue operator()(const T& /*values*/, const BigIntView& /*index*/) const
    {
        return InternalValue();
    }
    template<typename T>
    InternalValue operator()(const BigIntView& /*values*/, const T& /*index*/) const
    {
        return InternalValue();
    }
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    InternalValue operator()(const BigIntView& /*values*/, const BigIntView& /*index*/) const { return InternalValue(); }

    // An object is a key by its identity (ObjectKey, template_dict.cpp): an object of the host
    // language, or one of the engine's (namespace(), cycler(), a reflected struct; docs/tasks/0212).
    // A host object's own __getitem__ takes any key, hashable or not
    InternalValue operator()(const MapRef& values, const MapRef& key) const
    {
        if (!values.IsHost() && !key.GetHostObject() && !key.GetObjectClass() && key.GetAttrPolicy() != MapAttrPolicy::KeysFirst)
        {
            return InternalValue();
        }
        return FindKey(values, InternalValue(key.ToAdapter()));
    }
    // The undefined key (docs/tasks/0212); a callable key is looked up before the visitor (Subscript)
    InternalValue operator()(const MapRef& values, const UndefinedValue& key) const { return FindKey(values, InternalValue(key)); }

    InternalValue operator()(const MapRef& values, const ListRef& key) const
    {
        // A generator and a dict_values view are keys by their identity (docs/tasks/0401, 0489); a list,
        // dict_keys and dict_items are none
        const auto kind = key.GetIteratorKind();
        if (!values.IsHost() && !key.IsTuple() && !key.GetRangeInfo() && !IteratorTypeName(kind) && kind != IteratorKind::DictValues)
        {
            return InternalValue();
        }
        return FindKey(values, InternalValue(key.ToAdapter()));
    }

    // A dictsort pair reads as the 2-tuple (key, value)
    InternalValue operator()(const KeyValuePair& pair, int64_t index) const
    {
        if (!NormalizeIndex(index, 2))
        {
            return InternalValue();
        }
        return index == 0 ? InternalValue(pair.key) : pair.value;
    }

    // The fields of a namedtuple
    template<typename CharT>
    InternalValue operator()(const ListRef& values, const std::basic_string<CharT>& fieldName) const
    {
        return SubscriptField(values, ConvertString<std::string>(fieldName));
    }

    template<typename CharT>
    InternalValue operator()(const ListRef& values, const std::basic_string_view<CharT>& fieldName) const
    {
        return SubscriptField(values, ConvertString<std::string>(fieldName));
    }

    [[nodiscard]] static InternalValue SubscriptField(const ListRef& values, const std::string& field)
    {
        const auto* fields = values.GetFieldNames();
        if (!fields)
        {
            // The data attributes of a range (docs/tasks/0420); Jinja2's getitem falls back to getattr
            const auto* range = values.GetRangeInfo();
            return range ? RangeAttribute(*range, field) : InternalValue();
        }
        auto p = std::find(fields->begin(), fields->end(), field);
        if (p == fields->end())
        {
            return InternalValue();
        }
        return values.GetValueByIndex(p - fields->begin());
    }

    [[nodiscard]] static InternalValue RangeAttribute(const RangeInfo& range, const std::string& field)
    {
        if (field == "start")
        {
            return InternalValue(range.start);
        }
        if (field == "stop")
        {
            return InternalValue(range.stop);
        }
        if (field == "step")
        {
            return InternalValue(range.step);
        }
        return InternalValue();
    }

    // A bool is an int: False and True index as 0 and 1
    InternalValue operator()(const ListRef& values, bool index) const { return (*this)(values, static_cast<int64_t>(index)); }
    InternalValue operator()(const KeyValuePair& pair, bool index) const { return (*this)(pair, static_cast<int64_t>(index)); }

    template<typename CharT>
    InternalValue operator()(const std::basic_string<CharT>& str, bool index) const
    {
        return StringItem(std::basic_string_view<CharT>(str), static_cast<int64_t>(index));
    }

    template<typename CharT>
    InternalValue operator()(const std::basic_string_view<CharT>& str, bool index) const
    {
        return StringItem(str, static_cast<int64_t>(index));
    }

    template<typename CharT>
    InternalValue operator()(const std::basic_string<CharT>& str, int64_t index) const
    {
        return StringItem(std::basic_string_view<CharT>(str), index);
    }

    template<typename CharT>
    InternalValue operator()(const std::basic_string_view<CharT>& str, int64_t index) const
    {
        return StringItem(str, index);
    }

    // Named apart from operator(): BaseVisitor's catch-all would take a temporary view
    template<typename CharT>
    static InternalValue StringItem(std::basic_string_view<CharT> str, int64_t index)
    {
        CountWork(str.size());
        if (!NormalizeIndex(index, CodePointCount(str)))
        {
            return InternalValue();
        }

        // Find the index-th character without splitting the whole string
        size_t start = 0;
        for (int64_t seen = 0; seen != index; ++seen)
        {
            start = NextCodePoint(str, start);
        }
        const auto end = NextCodePoint(str, start);
        return InternalValue::FromText(str.substr(start, end - start));
    }

    template<typename CharT>
    InternalValue operator()(const KeyValuePair& values, const std::basic_string<CharT>& fieldName) const
    {
        return SubscriptKvPair(values, ConvertString<std::string>(fieldName));
    }

    template<typename CharT>
    InternalValue operator()(const KeyValuePair& values, const std::basic_string_view<CharT>& fieldName) const
    {
        return SubscriptKvPair(values, ConvertString<std::string>(fieldName));
    }

    [[nodiscard]] static InternalValue SubscriptKvPair(const KeyValuePair& values, const std::string& field)
    {
        // std::cout << "operator() (const KeyValuePair& values, const std::string& field)" << ": field = " << field << std::endl;
        if (field == "key")
        {
            return InternalValue(values.key);
        }
        if (field == "value")
        {
            return values.value;
        }

        return InternalValue();
    }

    template<typename CharT>
    InternalValue operator()(const Callable& callable, const std::basic_string<CharT>& fieldName) const
    {
        return SubscriptCallable(callable, ConvertString<std::string>(fieldName));
    }

    template<typename CharT>
    InternalValue operator()(const Callable& callable, const std::basic_string_view<CharT>& fieldName) const
    {
        return SubscriptCallable(callable, ConvertString<std::string>(fieldName));
    }

    [[nodiscard]] static InternalValue SubscriptCallable(const Callable& callable, const std::string& field)
    {
        const auto& attributes = callable.GetAttributes();
        if (attributes)
        {
            auto p = attributes->find(field);
            if (p != attributes->end())
            {
                return p->second;
            }
        }
        // f.__call__ is the callable itself: m.__call__() calls the macro (docs/tasks/0214), unless the class has a
        // __call__ of its own (joiner.__call__, docs/tasks/0653)
        if (field == "__call__")
        {
            return InternalValue(callable);
        }
        if (field == "__self__")
        {
            return MethodSelf(callable);
        }
        if (field == "__func__" || field == "__doc__" || field == "__module__")
        {
            return MethodFunctionAttribute(callable, field);
        }
        if (field == "name" || field == "super")
        {
            return BlockReferenceAttribute(callable, field);
        }
        // A built-in method's __name__ and __qualname__ (tuple.count), from the name it keeps,
        // so that binding one allocates nothing more (docs/tasks/0571); a method bound through a
        // receiver (loop.cycle, cycler.next) takes the receiver's class (docs/tasks/0585)
        const char* method = callable.GetBoundMethod();
        if (!method || (field != "__name__" && field != "__qualname__"))
        {
            return InternalValue();
        }
        std::string className;
        if (const auto& receiver = callable.GetBoundReceiver())
        {
            className = receiver->GetClassName();
        }
        else if (attributes)
        {
            const auto self = attributes->find("__self__");
            if (self == attributes->end())
            {
                return InternalValue();
            }
            className = Apply<visitors::PythonTypeNameGetter>(self->second);
        }
        else
        {
            return InternalValue();
        }
        return InternalValue(field == "__name__" ? std::string(method) : className + "." + method);
    }

    // The __self__ of a bound method that holds none as an attribute: what a stored method was read from, or what its
    // receiver gives (docs/tasks/0653)
    [[nodiscard]] static InternalValue MethodSelf(const Callable& callable)
    {
        if (callable.GetType() == Callable::Type::Expression)
        {
            const auto* call = callable.GetExpressionCallable().target<BoundMethodCall>();
            if (call && !call->object.IsUndefined())
            {
                return call->object;
            }
        }
        const auto& receiver = callable.GetBoundReceiver();
        return receiver ? receiver->Self() : InternalValue();
    }

    // __func__ of a cycler's or joiner's method, the function of its class, whose __doc__ and __module__ are the
    // method's too; a LoopContext method has no class global, so none of them (docs/tasks/0653)
    [[nodiscard]] static InternalValue MethodFunctionAttribute(const Callable& callable, const std::string& field)
    {
        const auto& receiver = callable.GetBoundReceiver();
        if (!receiver)
        {
            return InternalValue();
        }
        auto function = ClassGlobalMethod(receiver->GetClassName(), callable.GetBoundMethod());
        if (!function)
        {
            return InternalValue();
        }
        if (field == "__func__")
        {
            return std::move(*function);
        }
        const auto* fn = GetIf<Callable>(&*function);
        if (!fn || !fn->GetAttributes())
        {
            return InternalValue();
        }
        const auto found = fn->GetAttributes()->find(field);
        return found != fn->GetAttributes()->end() ? found->second : InternalValue();
    }
};

namespace
{
// A map with a callable "value()" item stands for the value that callable returns; it
// replaces result in place
void ResolveMapCallOperator(InternalValue& result, MapRef map, RenderContext* values)
{
    static const std::string callOperName = "value()";

    // The 1.x reflected call operator: a host object has no such member, and asking it costs a lookup in the host
    // language for every object a subscript gives (a method read, `d.get`). Nor has a JSON object, where the lookup may
    // scan its members (docs/tasks/0732)
    if (map.IsHost() || map.IsJsonObject() || !map.HasValue(callOperName))
    {
        return;
    }

    auto callableVal = map.GetValueByName(callOperName);
    const auto* callable = GetIf<Callable>(&callableVal);
    if (!callable || callable->GetKind() == Callable::Macro || callable->GetType() == Callable::Type::Statement)
    {
        return;
    }

    CallParams callParams;
    result = callable->GetExpressionCallable()(callParams, *values);
}

// The common case, a result that is no map, stays inline and cheap
inline void ResolveCallOperator(InternalValue& result, RenderContext* values)
{
    if (!values)
    {
        return;
    }
    if (auto map = AsMap(result))
    {
        ResolveMapCallOperator(result, *map, values);
    }
}

} // namespace

void ResolveReadItem(InternalValue& result, const InternalValue& container, RenderContext& values)
{
    if (auto map = AsMap(result))
    {
        ResolveMapCallOperator(result, *map, &values);
        return;
    }
    NoteItemRead(result, container);
}

InternalValue Subscript(const InternalValue& val, const InternalValue& subscript, RenderContext* values)
{
    // A function or macro key (docs/tasks/0212): looked up as it is, as the visitor would box a copy
    const auto map = GetIf<Callable>(&subscript) ? AsMap(val) : std::nullopt;
    auto result = map ? map->FindItem(subscript).value_or(InternalValue()) : Apply2<SubscriptionVisitor>(val, subscript);
    ResolveCallOperator(result, values);
    return result;
}

void NoteBoundMethodRead(InternalValue& value, const InternalValue& container)
{
    const auto* callable = GetIf<Callable>(&value);
    const auto* box = detail::InternalValueAccess::Object(value);
    // A method made for this read (loop.cycle, a module's cycler) is a read already; one the object stores is copied as a
    // new read
    if (!callable || !callable->GetBoundReceiver() || !box || box->use_count() == 1)
    {
        return;
    }
    const void* object = callable->GetBoundReceiver()->StoringObject();
    const auto map = object ? AsMap(container) : std::nullopt;
    if (!map || map->GetIdentity() != object)
    {
        return;
    }
    // __self__ is the object the method was read from, which is not a copy (docs/tasks/0643): the read holds it, and the
    // object holds the stored method, not this read
    if (auto read = callable->NewReadCopy(container))
    {
        value = InternalValue(std::move(*read));
    }
}

InternalValue SubscriptRead(const InternalValue& val, const std::string& subscript, RenderContext& values)
{
    if (const auto map = AsMap(val))
    {
        return SubscriptRead(*map, val, subscript, values);
    }
    auto result = Subscript(val, InternalValue(subscript), &values);
    NoteItemRead(result, val);
    return result;
}

InternalValue Subscript(const InternalValue& val, const std::string& subscript, RenderContext* values)
{
    // x.name of a mapping, the common case, without making the name a value first
    if (auto map = AsMap(val))
    {
        auto result = SubscriptionVisitor::GetField(*map, subscript);
        ResolveCallOperator(result, values);
        return result;
    }
    return Subscript(val, InternalValue(subscript), values);
}

namespace
{
struct SliceVisitor : public visitors::BaseVisitor<>
{
    using BaseVisitor<>::operator();

    struct Indices
    {
        int64_t start = 0;
        int64_t step = 1;
        size_t count = 0;
        // The clipped stop index, which a slice of a range keeps (range(10)[1:6:2] is range(1, 6, 2))
        int64_t end = 0;
        // The step as given, which a slice of a range keeps: `step` is clamped to -INT64_MAX so that -step is defined
        int64_t givenStep = 1;

        // Stepping past the last index could overflow with a huge step, so index directly
        [[nodiscard]] size_t At(size_t n) const { return static_cast<size_t>(start + (static_cast<int64_t>(n) * step)); }
    };

    SliceVisitor(const InternalValue& start, const InternalValue& stop, const InternalValue& step)
        : m_start(start)
        , m_stop(stop)
        , m_step(step)
    {
    }

    InternalValue operator()(const ListRef& values) const
    {
        auto size = values.GetSize();
        InternalValueList items;
        if (!size)
        {
            // A generator: materialise it first
            items = values.ToValueList();
            size = items.size();
        }

        Indices indices;
        if (!GetIndices(*size, indices))
        {
            return InternalValue();
        }
        // A slice of a range is a range (docs/tasks/0420)
        if (const auto* range = values.GetRangeInfo())
        {
            if (auto sliced = SliceRange(*range, indices))
            {
                return std::move(*sliced);
            }
        }

        InternalValueList result;
        ReserveHint(result, indices.count);
        for (size_t n = 0; n != indices.count; ++n)
        {
            CountWork();
            const auto idx = indices.At(n);
            result.push_back(items.empty() ? values.GetValueByIndex(static_cast<int64_t>(idx)) : items[idx]);
        }

        auto list = ListAdapter::CreateAdapter(std::move(result));
        if (values.IsTuple())
        {
            list.MarkAsTuple();
        }
        return list;
    }

    // range(start + i * step, start + j * step, step * k), as Python computes it; none when a bound
    // leaves int64, where the items are copied as for a list
    static std::optional<InternalValue> SliceRange(const RangeInfo& range, const Indices& indices)
    {
        int64_t start = 0;
        int64_t stop = 0;
        int64_t step = 0;
        if (visitors::MulOverflows(indices.start, range.step, start) || visitors::AddOverflows(range.start, start, start) || visitors::MulOverflows(indices.end, range.step, stop) || visitors::AddOverflows(range.start, stop, stop) || visitors::MulOverflows(indices.givenStep, range.step, step))
        {
            return std::nullopt;
        }
        return InternalValue(ListAdapter::CreateRange(start, stop, step));
    }

    // An int does not slice
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    InternalValue operator()(const BigIntView& /*val*/) const { return InternalValue(); }

    // A dictsort pair slices as the 2-tuple (key, value)
    InternalValue operator()(const KeyValuePair& pair) const
    {
        const auto tuple = visitors::PairAsTuple(pair);
        // A const lvalue, or BaseVisitor's forwarding template would win over operator()(const ListRef&)
        const ListRef ref = tuple.Ref();
        return this->operator()(ref);
    }

    template<typename CharT>
    InternalValue operator()(const std::basic_string<CharT>& str) const
    {
        return SliceString(std::basic_string_view<CharT>(str));
    }

    template<typename CharT>
    InternalValue operator()(const std::basic_string_view<CharT>& str) const
    {
        return SliceString(str);
    }

    // Strings are sliced by code point, like string indexing
    template<typename CharT>
    [[nodiscard]] InternalValue SliceString(std::basic_string_view<CharT> str) const
    {
        CountWork(str.size());
        const auto length = CodePointCount(str);
        Indices indices;
        if (!GetIndices(length, indices))
        {
            return InternalValue();
        }

        if (length == str.size())
        {
            // One unit per character (ASCII, or no surrogate pair): index the units
            if (indices.step == 1)
            {
                return InternalValue::FromText(str.substr(static_cast<size_t>(indices.start), indices.count));
            }
            return InternalValue::MakeText<CharT>(indices.count, [&str, &indices](Span<CharT> chars) {
                auto out = chars.begin();
                for (size_t n = 0; n != indices.count; ++n)
                {
                    *out++ = str[indices.At(n)];
                }
            });
        }

        if (indices.step == 1)
        {
            // One walk to the first character and on to the end of the last
            size_t begin = 0;
            for (int64_t n = 0; n != indices.start; ++n)
            {
                begin = NextCodePoint(str, begin);
            }
            size_t end = begin;
            for (size_t n = 0; n != indices.count; ++n)
            {
                end = NextCodePoint(str, end);
            }
            return InternalValue::FromText(str.substr(begin, end - begin));
        }

        auto chars = SplitCodePoints(str);
        std::basic_string<CharT> result;
        for (size_t n = 0; n != indices.count; ++n)
        {
            auto ch = chars[indices.At(n)];
            result.append(ch.data(), ch.size());
        }
        return InternalValue(result);
    }

    static bool GetIndex(const InternalValue& val, std::optional<int64_t>& index)
    {
        if (IsEmpty(val))
        {
            return true;
        }
        if (const auto* intVal = GetIf<int64_t>(&val))
        {
            index = *intVal;
        }
        else if (const auto* boolVal = GetIf<bool>(&val))
        {
            index = *boolVal ? 1 : 0;
        }
        else if (const auto big = AsBigInt(val))
        {
            // Beyond any length: clipped by its sign, as Python clips it to the ssize_t range
            index = big->Sign() < 0 ? std::numeric_limits<int64_t>::min() : std::numeric_limits<int64_t>::max();
        }
        else
        {
            return false;
        }
        return true;
    }

    // One slice bound clipped to [lower, upper] after counting a negative one from the end;
    // def when it is None
    static int64_t AdjustIndex(std::optional<int64_t> index, int64_t def, int64_t length, int64_t lower, int64_t upper)
    {
        if (!index)
        {
            return def;
        }
        int64_t result = *index;
        if (result < 0)
        {
            result = result < -length ? lower : result + length;
        }
        return result < lower ? lower : (result > upper ? upper : result);
    }

    // The number of items from start towards end in steps of step
    static size_t SliceLength(int64_t start, int64_t end, int64_t step)
    {
        if (step < 0)
        {
            return end < start ? static_cast<size_t>(((start - end - 1) / -step) + 1) : 0;
        }
        return start < end ? static_cast<size_t>(((end - start - 1) / step) + 1) : 0;
    }

    // CPython's PySlice_AdjustIndices
    bool GetIndices(size_t size, Indices& indices) const
    {
        std::optional<int64_t> start;
        std::optional<int64_t> stop;
        std::optional<int64_t> step;
        if (!GetIndex(m_start, start) || !GetIndex(m_stop, stop) || !GetIndex(m_step, step))
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "slice indices must be integers or None or have an __index__ method");
        }
        indices.step = step.value_or(1);
        if (indices.step == 0)
        {
            throw TemplateRuntimeError("slice step cannot be zero");
        }
        indices.givenStep = indices.step;
        // Any step at least as long as the sequence takes one item; this keeps -step defined
        if (indices.step < -std::numeric_limits<int64_t>::max())
        {
            indices.step = -std::numeric_limits<int64_t>::max();
        }

        const auto length = static_cast<int64_t>(size);
        const int64_t lower = indices.step < 0 ? -1 : 0;
        const int64_t upper = indices.step < 0 ? length - 1 : length;

        indices.start = AdjustIndex(start, indices.step < 0 ? upper : lower, length, lower, upper);
        indices.end = AdjustIndex(stop, indices.step < 0 ? lower : upper, length, lower, upper);
        indices.count = SliceLength(indices.start, indices.end, indices.step);
        return true;
    }

    const InternalValue& m_start;
    const InternalValue& m_stop;
    const InternalValue& m_step;
};
} // namespace

namespace visitors
{
ListAdapter PairAsTuple(const KeyValuePair& pair)
{
    return ListAdapter::CreateAdapter(InternalValueList{ InternalValue(pair.key), pair.value }).MarkAsTuple();
}
} // namespace visitors

InternalValue Slice(const InternalValue& val, const InternalValue& start, const InternalValue& stop, const InternalValue& step)
{
    return Apply<SliceVisitor>(val, start, stop, step);
}

struct StringGetter : public visitors::BaseVisitor<std::string>
{
    using BaseVisitor::operator();

    std::string operator()(const std::string& str) const { return str; }
    std::string operator()(const std::string_view& str) const { return std::string(str.begin(), str.end()); }
    std::string operator()(const std::wstring& str) const { return Narrow(str); }
    std::string operator()(const std::wstring_view& str) const { return Narrow(str); }
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    std::string operator()(const BigIntView& /*val*/) const { return {}; }

private:
    static std::string Narrow(std::wstring_view str)
    {
        CountWork(str.size());
        return ConvertString<std::string>(str);
    }
};

namespace
{
// The copy of a narrow string's text, with std::string's construction inlined: in this unit GCC's inlining budget
// otherwise leaves it a call for each string (+0.8% on Render/chat_llama, docs/tasks/0508)
#ifdef __GNUC__
__attribute__((flatten))
#endif
std::string
CopyText(std::string_view text)
{
    return std::string(text);
}
} // namespace

std::string AsString(const InternalValue& val)
{
    // A narrow string, the common case, copied straight from its text rather than through the
    // visitor, whose code for it GCC does not always inline
    if (const auto text = AsStringView<char>(val))
    {
        CountWork(text->size());
        return CopyText(*text);
    }
    return Apply<StringGetter>(val);
}

struct ListConverter : public visitors::BaseVisitor<std::optional<ListAdapter>>
{
    using BaseVisitor::operator();

    using result_t = std::optional<ListAdapter>;

    bool strictConvertion;

    explicit ListConverter(bool strict)
        : strictConvertion(strict)
    {
    }

    result_t operator()(const ListRef& list) const { return list.ToAdapter(); }
    // A dictsort pair iterates as the 2-tuple (key, value)
    result_t operator()(const KeyValuePair& pair) const
    {
        return ListAdapter::CreateAdapter(InternalValueList{ InternalValue(pair.key), pair.value });
    }
    // An int is not iterable
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    result_t operator()(const BigIntView& /*val*/) const { return result_t(); }
    // Iterating undefined yields nothing, as in Python; StrictUndefined refuses
    result_t operator()(const UndefinedValue& val) const
    {
        CheckStrictUndefined(val);
        return ListAdapter::CreateAdapter(InternalValueList());
    }
    result_t operator()(const MapRef& map) const
    {
        if (strictConvertion)
        {
            return result_t();
        }
        // An object such as namespace() is not iterable, a loop's `loop` is
        if (ListAdapter items; map.GetIteration(items))
        {
            return items;
        }
        if (map.GetObjectClass())
        {
            return result_t();
        }

        InternalValueList list;
        for (auto& k : map.GetKeyValues())
        {
            CountWork();
            list.emplace_back(std::move(k));
        }

        return ListAdapter::CreateAdapter(std::move(list));
    }

    template<typename CharT>
    result_t operator()(const std::basic_string<CharT>& str) const
    {
        return FromString(std::basic_string_view<CharT>(str));
    }

    template<typename CharT>
    result_t operator()(const std::basic_string_view<CharT>& str) const
    {
        return FromString(str);
    }

    // Named apart from operator(): BaseVisitor's catch-all would take a temporary view
    template<typename CharT>
    [[nodiscard]] result_t FromString(std::basic_string_view<CharT> str) const
    {
        if (strictConvertion)
        {
            return result_t();
        }

        InternalValueList chars;
        ReserveHint(chars, CodePointCount(str));
        WorkMeter meter;
        ForEachCodePoint(str, [&chars, &meter](auto ch) {
            meter.Count();
            chars.push_back(InternalValue::FromText(ch));
        });
        return result_t(ListAdapter::CreateAdapter(std::move(chars)));
    }
};

InternalValue PairAsTuple(const InternalValue& val)
{
    if (const auto* pair = GetIf<KeyValuePair>(&val))
    {
        return InternalValue(visitors::PairAsTuple(*pair));
    }
    return val;
}

const InternalValue& PairAsTuple(const InternalValue& val, InternalValue& storage)
{
    if (const auto* pair = GetIf<KeyValuePair>(&val))
    {
        storage = InternalValue(visitors::PairAsTuple(*pair));
        return storage;
    }
    return val; // NOLINT(bugprone-return-const-ref-from-parameter): the caller's lvalue, read within its statement
}

ListAdapter ConvertToList(const InternalValue& val, bool& isConverted, bool strictConversion)
{
    // A list converts to a copy of itself, made in place
    if (auto list = AsList(val))
    {
        isConverted = true;
        return list->ToAdapter();
    }
    auto result = Apply<ListConverter>(val, strictConversion);
    if (!result)
    {
        isConverted = false;
        return ListAdapter();
    }
    isConverted = true;
    return *result;
}

ListAdapter ConvertToLoopList(const InternalValue& val, bool& isConverted)
{
    // A list, the common case, first: it is no map (docs/tasks/0578)
    if (auto list = AsList(val))
    {
        isConverted = true;
        return list->ToAdapter();
    }
    // A dict is walked through a keys view, live as Python's dict iterator (docs/tasks/0538): the host's too, whose
    // copy the template writes to is then read (docs/tasks/0688); an object stored as a map (namespace()) or one with
    // an iteration of its own (`loop`) converts as before
    if (const auto map = AsMap(val); map && !map->GetObjectClass())
    {
        isConverted = true;
        if (ListAdapter items; map->GetIteration(items))
        {
            return items;
        }
        return ListAdapter::CreateDictView(val, IteratorKind::DictKeys);
    }
    return ConvertToList(val, isConverted, false);
}

template<typename T>
class ByRef
{
public:
    explicit ByRef(const T& val)
        : m_val(&val)
    {
    }

    [[nodiscard]] const T& Get() const { return *m_val; }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): a mutable view of a value the owner holds non-const; ByRef takes it as const& (kept, task 0603)
    T& Get() { return *const_cast<T*>(m_val); }
    [[nodiscard]] bool ShouldExtendLifetime() const { return false; }
    bool operator==(const ByRef<T>& other) const
    {
        if (m_val && other.m_val && m_val != other.m_val)
        {
            return false;
        }
        if ((m_val && !other.m_val) || (!m_val && other.m_val))
        {
            return false;
        }
        return true;
    }
    bool operator!=(const ByRef<T>& other) const
    {
        return !(*this == other);
    }
private:
    const T* m_val{};
};

template<typename T>
class ByVal
{
public:
    explicit ByVal(T&& val)
        : m_val(std::move(val))
    {
    }
    ~ByVal() = default;

    [[nodiscard]] const T& Get() const { return m_val; }
    T& Get() { return m_val; }
    [[nodiscard]] bool ShouldExtendLifetime() const { return false; }
    bool operator==(const ByVal<T>& other) const
    {
        return m_val == other.m_val;
    }
    bool operator!=(const ByVal<T>& other) const
    {
        return !(*this == other);
    }
private:
    T m_val;
};

// Borrows data that `owner` keeps alive: an environment's global, whose map the thread's
// snapshot of the globals shares. A value made from it, kept by a host callable or in a value the
// template made, keeps the map when the global is replaced and the snapshot goes (docs/tasks/0318)
template<typename T>
class ByHeldRef
{
public:
    ByHeldRef(const T& val, std::shared_ptr<const void> owner)
        : m_val(&val)
        , m_owner(std::move(owner))
    {
    }

    [[nodiscard]] const T& Get() const { return *m_val; }
    [[nodiscard]] const std::shared_ptr<const void>& GetOwner() const { return m_owner; }
    [[nodiscard]] bool ShouldExtendLifetime() const { return false; }
    bool operator==(const ByHeldRef<T>& other) const { return m_val == other.m_val; }
    bool operator!=(const ByHeldRef<T>& other) const { return !(*this == other); }

private:
    const T* m_val;
    std::shared_ptr<const void> m_owner;
};

// Whether a holder lends the items of data the caller keeps for the whole render (as views)
template<template<typename> class Holder>
constexpr bool LendsViews = std::is_same_v<Holder<int>, ByRef<int>> || std::is_same_v<Holder<int>, ByHeldRef<int>>;

template<typename T>
class BySharedVal
{
public:
    explicit BySharedVal(T&& val)
        : m_val(std::make_shared<T>(std::move(val)))
    {
    }
    explicit BySharedVal(std::shared_ptr<T> val)
        : m_val(std::move(val))
    {
    }
    ~BySharedVal() = default;

    [[nodiscard]] const T& Get() const { return *m_val; }
    T& Get() { return *m_val; }
    [[nodiscard]] const std::shared_ptr<T>& GetOwner() const { return m_val; }
    [[nodiscard]] bool ShouldExtendLifetime() const { return true; }

    bool operator==(const BySharedVal<T>& other) const
    {
        return m_val == other.m_val;
    }
    bool operator!=(const BySharedVal<T>& other) const
    {
        return !(*this == other);
    }
private:
    std::shared_ptr<T> m_val;
};

// The storage of a container the template owns: shared by every copy of the value (as
// Python containers are) and self-contained, so its items need no parent to stay alive. The
// library counts its references (a ValueObject), so that IsUnique is an acquire load: the last
// other holder's reads happen before the in-place write or the collector's Clear that follows
// it, also when that holder let go on another thread (docs/tasks/0339)
template<typename T>
class BySharedMutable
{
public:
    explicit BySharedMutable(T&& val)
        : m_val(MakeRef<Storage>(std::move(val)))
    {
    }

    [[nodiscard]] T& Get() const { return m_val->items; }
    [[nodiscard]] bool ShouldExtendLifetime() const { return false; }
    // Whether this holder alone keeps the storage
    [[nodiscard]] bool IsUnique() const { return m_val->use_count() == 1; }
    // Whether a budget counted the storage when it was made
    [[nodiscard]] bool IsCharged() const { return m_val->IsCharged(); }
    // The set index beside a list's items, shared by every copy of the holder as the items are; null until a lookup
    // made it (docs/tasks/0593)
    [[nodiscard]] SetIndex* PeekSetIndex() const noexcept { return m_val->setIndex.get(); }
    template<typename Make>
    [[nodiscard]] SetIndex& EnsureSetIndex(const Make& make) const
    {
        if (!m_val->setIndex)
        {
            m_val->setIndex = make();
        }
        return *m_val->setIndex;
    }

    bool operator==(const BySharedMutable<T>& other) const { return Get() == other.Get(); }
    bool operator!=(const BySharedMutable<T>& other) const { return !(*this == other); }

private:
    struct Storage final : ValueObject
    {
        // Counted once, by the constructor (Bytes includes the object), and given back by the destructor only if it
        // was: not through ValueObject's own functions, which would credit the size of one that was never counted
        // (docs/tasks/0483)
        static void* operator new(std::size_t size) { return ::operator new(size); }
        static void operator delete(void* ptr, std::size_t /*size*/) noexcept { ::operator delete(ptr); }

        explicit Storage(T&& val)
            : items(std::move(val))
        {
            if (RenderMemoryCounted())
            {
                ChargeRenderMemory(Bytes());
                MarkCharged();
            }
        }
        Storage(const Storage&) = delete;
        Storage(Storage&&) = delete;
        Storage& operator=(const Storage&) = delete;
        Storage& operator=(Storage&&) = delete;
        // A storage made without a budget gives nothing back, and what a render grows it by stays counted
        // (docs/tasks/0483)
        ~Storage() override
        {
            if (IsCharged())
            {
                ReleaseRenderMemory(Bytes());
            }
        }

        // What the render's memory budget counts (docs/tasks/0459): the object, and a list's slots; a
        // dict counts its entries itself (TemplateDict)
        [[nodiscard]] std::uint64_t Bytes() const noexcept
        {
            if constexpr (std::is_same_v<T, InternalValueList>)
            {
                return sizeof(Storage) + (std::uint64_t{ items.capacity() } * sizeof(InternalValue));
            }
            else
            {
                return sizeof(Storage);
            }
        }

        mutable T items;
        // Used by a set's list only
        mutable IntrusivePtr<SetIndex> setIndex;
    };

    IntrusivePtr<const Storage> m_val;
};

// The owner of a generic container's storage when a value (a user callable's result) holds
// it, and null when the caller owns it for the whole render (ByRef)
template<template<typename> class Holder, typename T>
std::shared_ptr<const void> GenericOwner([[maybe_unused]] const Holder<T>& holder)
{
    if constexpr (std::is_same_v<Holder<T>, BySharedVal<T>>)
    {
        return holder.GetOwner();
    }
    else
    {
        return nullptr;
    }
}

namespace detail
{
namespace
{
// What a lent item kept, waiting to be let go of. The nested accessor goes first: it may read the owner
struct PendingRelease
{
    std::shared_ptr<const void> owner;
    std::shared_ptr<const void> nested;
    PendingRelease* next;
};
// Trivially destructible, as PendingDestroy. Empty at depth 0, and so at every Write of a suspendable render
// (SuspensionMarks)
struct PendingReleases
{
    unsigned depth;
    PendingRelease* first;
};
thread_local PendingReleases t_pendingReleases{};

// False when there is no memory for the list: the caller lets go at once
JINJA2CPP_NOINLINE bool DeferRelease(PendingReleases& pending, std::shared_ptr<const void>& owner, std::shared_ptr<const void> nested) noexcept
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): the list has no destructor, see PendingReleases
    auto* item = new (std::nothrow) PendingRelease{ nullptr, nullptr, pending.first };
    if (!item)
    {
        return false;
    }
    item->owner = std::move(owner);
    item->nested = std::move(nested);
    pending.first = item;
    return true;
}

JINJA2CPP_NOINLINE void ReleasePending(PendingReleases& pending) noexcept
{
    // Each of these may defer more of its own
    while (auto* item = pending.first)
    {
        pending.first = item->next;
        delete item; // NOLINT(cppcoreguidelines-owning-memory): made by DeferRelease
    }
}
} // namespace

} // namespace detail

// The holder is the deleter of a shared pointer that owns nothing: one allocation holds the owner and the
// nested container whose accessor it lends, as make_shared would, and std::get_deleter finds the holder from
// the item's aliasing accessor, so that a module's cell of the item asks the nested container whether the
// host can lend it again (AccessorHasOtherOwners, docs/tasks/0572). The deleter lives as long as a weak
// pointer to the item's accessor: it lets go of what it holds when the last owner goes, as an object
// make_shared made would. A template can walk a host's containers a level per loop step, and each level's owner is the
// one above it: past MaxNestedDestroy levels the rest wait on the thread's list, as DestroyValueObject's do, so that a
// long chain does not overflow the stack (docs/tasks/0670)
template<typename Container>
struct LentItemHolder
{
    std::shared_ptr<const void> owner;
    Container nested;

    void operator()(const void* /*nothing*/) noexcept
    {
        auto& pending = detail::t_pendingReleases;
        if (pending.depth >= detail::MaxNestedDestroy && detail::DeferRelease(pending, owner, detail::GenericAccessorAccess::Get(nested)))
        {
            // The list holds the accessor now
            nested = Container();
            return;
        }
        ++pending.depth;
        nested = Container();
        owner.reset();
        if (pending.depth == 1 && pending.first)
        {
            detail::ReleasePending(pending);
        }
        --pending.depth;
    }
};

// An item of a generic list or map: a nested container of reflected data reads its parent
// through raw pointers (Reflect of a field or an element), so once the item escapes the
// container (a loop target stored in a namespace, a sorted copy) its accessor must keep the
// owned root alive (docs/tasks/0125), as must a string view (docs/tasks/0670)
template<typename Container, typename Accessor>
Container WithOwnerImpl(std::shared_ptr<const void> owner, Container nested)
{
    const std::shared_ptr<const void> block(static_cast<const void*>(nullptr), LentItemHolder<Container>{ std::move(owner), std::move(nested) });
    const auto* holder = std::get_deleter<LentItemHolder<Container>>(block);
    return Container(std::shared_ptr<const Accessor>(block, holder->nested.GetAccessor()));
}

GenericList WithOwner(std::shared_ptr<const void> owner, GenericList&& nested)
{
    return WithOwnerImpl<GenericList, IListItemAccessor>(std::move(owner), std::move(nested));
}

GenericMap WithOwner(std::shared_ptr<const void> owner, GenericMap&& nested)
{
    return WithOwnerImpl<GenericMap, IMapItemAccessor>(std::move(owner), std::move(nested));
}

// The object of a string view that keeps alive the list or map the text was read from
class ViewOwner final : public ValueObject
{
public:
    explicit ViewOwner(std::shared_ptr<const void> owner) noexcept
        : m_owner(std::move(owner))
    {
    }

private:
    std::shared_ptr<const void> m_owner;
};

// A text the accessor of a generic list or map lent, which may go with the accessor: a short one is copied into the
// value itself, a longer one stays a view and keeps `owner`, so that a large text is never copied (docs/tasks/0670)
template<typename CharT>
InternalValue LendText(const std::shared_ptr<const void>& owner, std::basic_string_view<CharT> text)
{
    if (text.size() <= detail::SmallString<CharT>::Capacity)
    {
        return InternalValue::FromText(text);
    }
    InternalValue result(text);
    if (IsStringView(result))
    {
        detail::InternalValueAccess::ObjectPtr(result) = MakeRef<ViewOwner>(owner);
    }
    return result;
}

// Makes an item in a ValuesList or ValuesMap the accessor built outlive the accessor: a Value cannot keep the owner of
// a view, so the text is copied
void KeepNestedItem(const std::shared_ptr<const void>& owner, Value& item)
{
    if (auto* list = std::get_if<GenericList>(&item.GetData()); list && list->IsValid())
    {
        *list = WithOwner(owner, std::move(*list));
    }
    else if (auto* map = std::get_if<GenericMap>(&item.GetData()); map && map->GetAccessor() && !IsSelfOwningHostMap(*map->GetAccessor()))
    {
        *map = WithOwner(owner, std::move(*map));
    }
    else
    {
        OwnView(item);
    }
}

IListAccessorEnumerator::PairStep IListAccessorEnumerator::MoveNextPair(InternalValue& /*first*/, InternalValue& /*second*/)
{
    return PairStep::End;
}

InternalValue LendGenericItem(const std::shared_ptr<const void>& owner, Value&& item)
{
    // A number is no container: no owner to lend, and no visit to find that out
    if (const auto* number = std::get_if<int64_t>(&item.GetData()))
    {
        return InternalValue(*number);
    }
    if (!owner)
    {
        return Value2IntValue(std::move(item));
    }
    // One jump for all types: the item is read in every loop over reflected data
    using Data = Value::ValueData;
    switch (item.GetData().index())
    {
    // An invalid container stays invalid: a wrapper's provider would hand out a null accessor
    case detail::AlternativeIndex<GenericList, Data>::value:
        if (auto* list = std::get_if<GenericList>(&item.GetData()); list->IsValid())
        {
            *list = WithOwner(owner, std::move(*list));
        }
        break;
    case detail::AlternativeIndex<GenericMap, Data>::value:
        if (auto* map = std::get_if<GenericMap>(&item.GetData()); map->GetAccessor() && !IsSelfOwningHostMap(*map->GetAccessor()))
        {
            *map = WithOwner(owner, std::move(*map));
        }
        break;
    case detail::AlternativeIndex<std::string_view, Data>::value:
        return LendText(owner, *std::get_if<std::string_view>(&item.GetData()));
    case detail::AlternativeIndex<std::wstring_view, Data>::value:
        return LendText(owner, *std::get_if<std::wstring_view>(&item.GetData()));
    case detail::AlternativeIndex<RecWrapper<ValuesList>, Data>::value:
    case detail::AlternativeIndex<RecWrapper<ValuesMap>, Data>::value:
        ForEachItem(item, [&owner](Value& nested) { KeepNestedItem(owner, nested); });
        break;
    default:
        break;
    }
    return Value2IntValue(std::move(item));
}

// Whether the host's callable that runs keeps undefined values (defined with OutputValueConvertor)
extern thread_local bool t_keepUndefinedExport;

namespace
{
// What the host reads of the host's data the render hands it: a read-only view of the list or
// map, which neither finds nor attaches to a cell (docs/tasks/0331). An adapter of the host's
// data is the render's, and a write in its render attaches it to the render's cell; a view the
// host keeps may be read on another thread, during another render, so it must not change
// anything a render reads. It also holds no cache of item adapters (docs/tasks/0154): a nested
// list or map read is a new view. `owner` keeps the data alive where the adapter did: null for
// the caller's params (ByRef, which the host keeps alive), the globals map for a global's data
// (ByHeldRef), the shared list or map itself (BySharedVal)
Value ExportItem(const Value& item, const std::shared_ptr<const void>& owner);

class ExportListView final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    class Enumerator : public IndexedEnumeratorImpl<Enumerator, ExportListView, Value, IListEnumerator>
    {
    public:
        using BaseClass = IndexedEnumeratorImpl<Enumerator, ExportListView, Value, IListEnumerator>;
        using BaseClass::BaseClass;

        [[nodiscard]] Value GetCurrent() const override
        {
            if (!this->m_list || this->m_curItem >= this->CurrentSize())
            {
                return Value();
            }
            return this->m_list->GetItemByIndex(static_cast<int64_t>(this->m_curItem));
        }
        [[nodiscard]] ListEnumeratorPtr Clone() const override
        {
            auto result = MakeEnumerator<Enumerator>(this->m_list);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): the enumerator was made as an Enumerator two lines up
            static_cast<Enumerator&>(*result).m_curItem = this->m_curItem;
            return result;
        }
        ListEnumeratorPtr Move() override
        {
            auto result = Clone();
            this->m_list = nullptr;
            this->m_curItem = BaseClass::InvalidIndex;
            this->m_maxItems = 0;
            return result;
        }
    };

    ExportListView(const ValuesList& items, std::shared_ptr<const void> owner)
        : m_items(&items)
        , m_owner(std::move(owner))
    {
    }

    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items->size(); }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(this); }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        if (idx < 0 || static_cast<size_t>(idx) >= m_items->size())
        {
            return Value();
        }
        return ExportItem((*m_items)[static_cast<size_t>(idx)], m_owner);
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const ExportListView*>(&other);
        return view != nullptr && view->m_items == m_items;
    }

    // A GenericList of the view: the copy lives in it, as the adapters' exports do
    static GenericList Make(const ValuesList& items, std::shared_ptr<const void> owner)
    {
        return GenericList(std::make_shared<const ExportListView>(items, std::move(owner)));
    }

private:
    const ValuesList* m_items;
    std::shared_ptr<const void> m_owner;
};

class ExportMapView final : public IMapItemAccessor
{
public:
    ExportMapView(const ValuesMap& items, std::shared_ptr<const void> owner)
        : m_items(&items)
        , m_owner(std::move(owner))
    {
    }

    [[nodiscard]] size_t GetSize() const override { return m_items->size(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return m_items->count(name) != 0; }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        auto found = m_items->find(name);
        return found != m_items->end() ? ExportItem(found->second, m_owner) : Value();
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> result;
        result.reserve(m_items->size());
        for (const auto& [key, value] : *m_items)
        {
            result.push_back(key);
        }
        return result;
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const ExportMapView*>(&other);
        return view != nullptr && view->m_items == m_items;
    }

    static GenericMap Make(const ValuesMap& items, std::shared_ptr<const void> owner)
    {
        return GenericMap(std::make_shared<const ExportMapView>(items, std::move(owner)));
    }

private:
    const ValuesMap* m_items;
    std::shared_ptr<const void> m_owner;
};

Value ExportItem(const Value& item, const std::shared_ptr<const void>& owner)
{
    if (const auto* list = std::get_if<RecWrapper<ValuesList>>(&item.GetData()))
    {
        return Value(ExportListView::Make(**list, owner));
    }
    if (const auto* map = std::get_if<RecWrapper<ValuesMap>>(&item.GetData()))
    {
        return Value(ExportMapView::Make(**map, owner));
    }
    return item;
}

// An item of what a template module's call handed to the host (CallExports): the module's data
// reads through the call's exports, by the identity of the data, and never through an adapter's
// link, which a later call of the module changes; a list or dict the template owns is a view of
// the same kind, for the module's data in its items
Value CallExportItem(const CallExports& exports, const InternalValue& item);

// The host lets go of a view of the list or dict `container` that a template module's call made
// (CallListView, CallMapView): it may hold itself, or reach a container that does (docs/tasks/0480).
// `whileModuleLives` false: only once the module has gone, for the storage of a module's cell, which
// the module's own walk reaches while it lives
void LetGoOfExport(const CallExports& exports, InternalValue& container, bool whileModuleLives = true) noexcept;

class CallListView final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    class Enumerator : public IndexedEnumeratorImpl<Enumerator, CallListView, Value, IListEnumerator>
    {
    public:
        using BaseClass = IndexedEnumeratorImpl<Enumerator, CallListView, Value, IListEnumerator>;
        using BaseClass::BaseClass;

        [[nodiscard]] Value GetCurrent() const override
        {
            if (!this->m_list || this->m_curItem >= this->CurrentSize())
            {
                return Value();
            }
            return this->m_list->GetItemByIndex(static_cast<int64_t>(this->m_curItem));
        }
        [[nodiscard]] ListEnumeratorPtr Clone() const override
        {
            auto result = MakeEnumerator<Enumerator>(this->m_list);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): the enumerator was made as an Enumerator just above
            static_cast<Enumerator&>(*result).m_curItem = this->m_curItem;
            return result;
        }
        ListEnumeratorPtr Move() override
        {
            auto result = Clone();
            this->m_list = nullptr;
            this->m_curItem = BaseClass::InvalidIndex;
            this->m_maxItems = 0;
            return result;
        }
    };

    // The cell of `identity`, or, for a null identity, the template's list `container`
    // `keep` holds the exports when they are not in the allocation of this view
    CallListView(const CallExports& exports, std::shared_ptr<const CallExports> keep, const void* identity, InternalValue container)
        : m_exports(exports)
        , m_keep(std::move(keep))
        , m_identity(identity)
        , m_container(std::move(container))
    {
    }
    CallListView(const CallListView&) = delete;
    CallListView(CallListView&&) = delete;
    CallListView& operator=(const CallListView&) = delete;
    CallListView& operator=(CallListView&&) = delete;
    ~CallListView() override
    {
        // A view of a cell reads the module's storage, which CallExports pins
        if (!m_identity)
        {
            LetGoOfExport(m_exports, m_container);
        }
    }

    [[nodiscard]] std::optional<size_t> GetSize() const override
    {
        const auto* items = Items();
        if (!items)
        {
            return ReadHost([](const IListItemAccessor* host) { return host ? host->GetSize() : std::optional<size_t>(0); });
        }
        return items->size();
    }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(this); }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        const auto* items = Items();
        if (!items)
        {
            return ReadHost([idx](const IListItemAccessor* host) {
                const auto* indexer = host ? host->GetIndexer() : nullptr;
                return indexer ? indexer->GetItemByIndex(idx) : Value();
            });
        }
        if (idx < 0 || static_cast<size_t>(idx) >= items->size())
        {
            return Value();
        }
        return CallExportItem(m_exports, (*items)[static_cast<size_t>(idx)]);
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const CallListView*>(&other);
        return view != nullptr && view->Items() == Items() && (Items() != nullptr || view->m_identity == m_identity);
    }
    // A tuple the template made stays one (GenericList::IsTuple): a keepUndefined callable gets
    // a dictsort pair as a 2-tuple (docs/tasks/0347)
    [[nodiscard]] bool IsTuple() const override
    {
        const auto list = m_identity ? std::nullopt : AsList(m_container);
        return list && list->IsTuple();
    }
    // A dict view or set the template made stays one for the host (GenericList::GetViewClass)
    [[nodiscard]] const char* GetViewClass() const override
    {
        const auto list = m_identity ? std::nullopt : AsList(m_container);
        return list ? DictViewTypeName(list->GetIteratorKind()) : nullptr;
    }

private:
    [[nodiscard]] const InternalValueList* Items() const
    {
        const auto* storage = m_identity ? m_exports.Storage(m_identity, true) : &m_container;
        auto list = storage ? AsList(*storage) : std::nullopt;
        return list ? list->GetMutableItems() : nullptr;
    }
    // Calls `read` with the host's list a view of a cell reads when Items finds no storage: the
    // list the cell copied, made for the read from the source the exports kept when the call
    // failed at its end (CallExports::HostSource, docs/tasks/0361); null when there is none
    template<typename Read>
    [[nodiscard]] std::invoke_result_t<const Read&, const IListItemAccessor*> ReadHost(const Read& read) const
    {
        const auto* source = m_identity ? m_exports.HostSource(m_identity, true) : nullptr;
        const auto list = source ? AsList(*source) : std::nullopt;
        const auto* accessor = list ? list->GetAccessor() : nullptr;
        if (!accessor)
        {
            return read(nullptr);
        }
        const auto host = accessor->CreateHostGenericList();
        return read(host.GetAccessor());
    }

    const CallExports& m_exports;
    std::shared_ptr<const CallExports> m_keep;
    const void* m_identity;
    InternalValue m_container;
};

class CallMapView final : public IMapItemAccessor
{
public:
    CallMapView(const CallExports& exports, std::shared_ptr<const CallExports> keep, const void* identity, InternalValue container)
        : m_exports(exports)
        , m_keep(std::move(keep))
        , m_identity(identity)
        , m_container(std::move(container))
    {
    }
    CallMapView(const CallMapView&) = delete;
    CallMapView(CallMapView&&) = delete;
    CallMapView& operator=(const CallMapView&) = delete;
    CallMapView& operator=(CallMapView&&) = delete;
    ~CallMapView() override
    {
        // A view of a cell reads the module's storage, which CallExports pins
        if (!m_identity)
        {
            LetGoOfExport(m_exports, m_container);
        }
    }

    [[nodiscard]] size_t GetSize() const override
    {
        const auto* dict = Dict();
        if (!dict)
        {
            return ReadHost([](const IMapItemAccessor* host) { return host ? host->GetSize() : size_t{ 0 }; });
        }
        return dict->HasKeyValues() ? Snapshot(*dict).size() : dict->size();
    }
    [[nodiscard]] bool HasValue(const std::string& name) const override
    {
        const auto* dict = Dict();
        if (!dict)
        {
            return ReadHost([&name](const IMapItemAccessor* host) { return host != nullptr && host->HasValue(name); });
        }
        return dict->HasKeyValues() ? Snapshot(*dict).count(name) != 0 : dict->FindString(name) != dict->end();
    }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        const auto* dict = Dict();
        if (!dict)
        {
            return ReadHost([&name](const IMapItemAccessor* host) { return host ? host->GetValueByName(name) : Value(); });
        }
        if (dict->HasKeyValues())
        {
            auto snapshot = Snapshot(*dict);
            auto found = snapshot.find(name);
            return found != snapshot.end() ? std::move(found->second) : Value();
        }
        auto found = dict->FindString(name);
        return found != dict->end() ? CallExportItem(m_exports, found->second) : Value();
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> result;
        const auto* dict = Dict();
        if (!dict)
        {
            return ReadHost([&result](const IMapItemAccessor* host) { return host ? host->GetKeys() : std::move(result); });
        }
        if (dict->HasKeyValues())
        {
            for (auto& entry : Snapshot(*dict))
            {
                result.push_back(entry.first);
            }
            return result;
        }
        result.reserve(dict->size());
        for (const auto& entry : *dict)
        {
            result.push_back(DictKeyText(dict->KeyOf(entry.first)));
        }
        return result;
    }
    // In one walk: the default looks each key up, a scan of the members or a snapshot of the dict for each (docs/tasks/0732)
    [[nodiscard]] std::vector<std::pair<Value, Value>> GetItems() const override
    {
        std::vector<std::pair<Value, Value>> result;
        const auto* dict = Dict();
        if (!dict)
        {
            return ReadHost([&result](const IMapItemAccessor* host) { return host ? host->GetItems() : std::move(result); });
        }
        if (dict->HasKeyValues())
        {
            for (auto& [key, value] : Snapshot(*dict))
            {
                result.emplace_back(Value(key), std::move(value));
            }
            return result;
        }
        result.reserve(dict->size());
        for (const auto& entry : *dict)
        {
            result.emplace_back(Value(DictKeyText(dict->KeyOf(entry.first))), CallExportItem(m_exports, entry.second));
        }
        return result;
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const CallMapView*>(&other);
        return view != nullptr && view->Dict() == Dict() && (Dict() != nullptr || view->m_identity == m_identity);
    }
    // A namespace stays one to the host (GenericMap::GetObjectClass, docs/tasks/0347)
    [[nodiscard]] const char* GetObjectClass() const override
    {
        const auto map = m_identity ? std::nullopt : AsMap(m_container);
        const auto* accessor = map ? map->GetAccessor() : nullptr;
        return accessor ? accessor->GetObjectClass() : nullptr;
    }

private:
    [[nodiscard]] const TemplateDict* Dict() const
    {
        const auto* storage = m_identity ? m_exports.Storage(m_identity, false) : &m_container;
        auto map = storage ? AsMap(*storage) : std::nullopt;
        return map ? map->GetMutableItems() : nullptr;
    }
    // As CallListView's
    template<typename Read>
    [[nodiscard]] std::invoke_result_t<const Read&, const IMapItemAccessor*> ReadHost(const Read& read) const
    {
        const auto* source = m_identity ? m_exports.HostSource(m_identity, false) : nullptr;
        const auto map = source ? AsMap(*source) : std::nullopt;
        const auto* accessor = map ? map->GetAccessor() : nullptr;
        if (!accessor)
        {
            return read(nullptr);
        }
        const auto host = accessor->CreateHostGenericMap();
        return read(host.GetAccessor());
    }
    // A dict with a key that is not a string, spelled as SharedDictAdapter::CreateSnapshot does
    [[nodiscard]] ValuesMap Snapshot(const TemplateDict& dict) const
    {
        ValuesMap snapshot;
        for (const auto& entry : dict)
        {
            snapshot[DictKeyText(dict.KeyOf(entry.first))] = CallExportItem(m_exports, entry.second);
        }
        return snapshot;
    }

    const CallExports& m_exports;
    std::shared_ptr<const CallExports> m_keep;
    const void* m_identity;
    InternalValue m_container;
};

// The module's data, or the host's when the module has no cell of it; null for plain data
template<typename Accessor>
std::optional<Value> CallExportList(const CallExports& exports, const Accessor* accessor, const InternalValue& item)
{
    if (accessor->GetCellLink())
    {
        if (!accessor->IsGlobalData() && exports.Storage(accessor->GetIdentity(), true))
        {
            return Value(ExportCallList(exports.Share(), accessor->GetIdentity(), InternalValue()));
        }
        return Value(accessor->CreateHostGenericList());
    }
    if (accessor->GetMutableItems())
    {
        return Value(ExportCallList(exports.Share(), nullptr, item));
    }
    return std::nullopt;
}

template<typename Accessor>
std::optional<Value> CallExportMap(const CallExports& exports, const Accessor* accessor, const InternalValue& item)
{
    if (accessor->GetCellLink())
    {
        if (!accessor->IsGlobalData() && exports.Storage(accessor->GetIdentity(), false))
        {
            return Value(ExportCallMap(exports.Share(), accessor->GetIdentity(), InternalValue()));
        }
        return Value(accessor->CreateHostGenericMap());
    }
    if (accessor->GetMutableItems())
    {
        return Value(ExportCallMap(exports.Share(), nullptr, item));
    }
    return std::nullopt;
}

Value CallExportItem(const CallExports& exports, const InternalValue& item)
{
    std::optional<Value> exported;
    if (auto list = AsList(item))
    {
        if (const auto* accessor = list->GetAccessor())
        {
            exported = CallExportList(exports, accessor, item);
        }
    }
    else if (auto map = AsMap(item))
    {
        if (const auto* accessor = map->GetAccessor())
        {
            exported = CallExportMap(exports, accessor, item);
        }
    }
    else if (const auto* pair = GetIf<KeyValuePair>(&item))
    {
        // A dictsort or items() pair: its key and value are the module's data too (docs/tasks/0347),
        // spelled as IntValue2Value spells a pair
        if (t_keepUndefinedExport)
        {
            return CallExportItem(exports, InternalValue(visitors::PairAsTuple(*pair)));
        }
        return ValuesMap{ { "key", CallExportItem(exports, pair->key) }, { "value", CallExportItem(exports, pair->value) } };
    }
    return exported ? std::move(*exported) : IntValue2Value(item);
}

// The owner an export of data held by `holder` keeps (ExportListView)
template<typename T>
std::shared_ptr<const void> ExportOwner(const ByRef<T>& /*holder*/)
{
    return nullptr;
}
template<typename T>
std::shared_ptr<const void> ExportOwner(const ByHeldRef<T>& holder)
{
    return holder.GetOwner();
}
template<typename T>
std::shared_ptr<const void> ExportOwner(const BySharedVal<T>& holder)
{
    return holder.GetOwner();
}

// The owner of data that lives only as long as its adapters (a user callable's result, a module
// call's argument), which a module's cell of it checks (BorrowedCell::FindHolders); none for the
// data the host or a global keeps
template<typename Holder>
std::weak_ptr<const void> AdaptersOwner(const Holder& /*holder*/)
{
    return {};
}
template<typename T>
std::weak_ptr<const void> AdaptersOwner(const BySharedVal<T>& holder)
{
    return holder.GetOwner();
}

// What a module's cell of a generic container keeps as its source (BorrowedCell::FindHolders): the
// adapter that wrote it. An adapter that owns its copy of the container (BySharedVal) keeps the
// accessor alive itself, which holds what it reads (LendGenericItem's WithOwner), so the cell
// keeps none of the container it was read from: that container's copy shares the accessor, and
// would keep the cell from ever dropping as long as the cell kept it (docs/tasks/0365)
template<typename Holder>
InternalValue CellSource(const Holder& /*holder*/, const InternalValue& self)
{
    return self;
}
template<typename T>
InternalValue CellSource(const BySharedVal<T>& /*holder*/, const InternalValue& self)
{
    return self.WithoutParentData();
}

// Whether the container's accessor has an owner besides `container` and its copies' owner: the
// library makes its own accessors with std::make_shared (detail::OwnedAccessor), so the owners
// of the accessor's shared_ptr are all that can lend it again. Any other accessor may be reached
// some other way (an aliasing pointer over a holder, the 1.x callable form), so it may be lent
// again (docs/tasks/0336)
// Whether the container's accessor is not one the library made on its own: an aliasing pointer
// over a holder (WithOwner, an item of a generic list or map) or a host's accessor
template<typename Container>
bool AccessorIsLent(const Container& container) noexcept
{
    const auto& accessor = detail::GenericAccessorAccess::Get(container);
    // A reflected shared_ptr's accessor, kept by a holder only its owners reach (docs/tasks/0604)
    if (std::get_deleter<detail::LentOwnerDeleter>(accessor))
    {
        return false;
    }
    const auto* owned = dynamic_cast<const detail::OwnedAccessor*>(accessor.get());
    if (!owned)
    {
        return true;
    }
    // The container shares the control block that owns the accessor, not an aliasing pointer
    // over another object
    const auto self = owned->weak_from_this();
    return self.owner_before(accessor) || accessor.owner_before(self);
}

// Whether `accessor` has another owner. The answer only decides whether the module keeps its own cell of the items:
// nothing the other owners read is changed or freed on the strength of it, so the count needs no ordering. An accessor
// that goes with the cell goes by its own count
template<typename Accessor>
bool HasOtherOwners(const std::shared_ptr<const Accessor>& accessor) noexcept
{
    return accessor.use_count() != 1; // use_count: a hint that gives no right to write, see above
}

// An item of a generic container lent over a holder (WithOwner) is the holder's nested container: the copies
// of the item share the aliasing accessor, and the nested container's own accessor tells whether anything
// else can hand it out (docs/tasks/0572)
template<typename Container>
bool AccessorHasOtherOwners(const Container& container) noexcept
{
    // A loop: a host that hands back what it was handed adds a holder each time (docs/tasks/0723)
    const auto* current = &container;
    while (const auto* holder = std::get_deleter<LentItemHolder<Container>>(detail::GenericAccessorAccess::Get(*current)))
    {
        if (HasOtherOwners(detail::GenericAccessorAccess::Get(*current)))
        {
            return true;
        }
        current = &holder->nested;
    }
    return AccessorIsLent(*current) || HasOtherOwners(detail::GenericAccessorAccess::Get(*current));
}
} // namespace

namespace
{
template<typename View, typename Container>
Container ExportCallView(std::shared_ptr<const CallExports> exports, const void* identity, InternalValue&& container)
{
    const CallExports& ref = *exports;
    return Container(std::make_shared<const View>(ref, std::move(exports), identity, std::move(container)));
}

// The exports of a call and the first view of them, in one allocation: the view reads the
// exports it sits beside and holds no pointer of its own to keep them
template<typename View>
struct CallExportsWith
{
    CallExportsWith(const BorrowedCells& registry, const void* identity, InternalValue container)
        : exports(registry)
        , view(exports, nullptr, identity, std::move(container))
    {
    }

    CallExports exports;
    View view;
};

template<typename View, typename Container, typename Accessor>
Container ExportCallFirst(BorrowedCells& call, const void* identity, InternalValue&& container, bool isList)
{
    // The value first, then the note, then the commit: a step that cannot allocate changes
    // nothing (docs/tasks/0338, step D)
    if (const auto& exports = call.Exports())
    {
        std::shared_ptr<const CallExports> keep = exports;
        auto value = ExportCallView<View, Container>(std::move(keep), identity, std::move(container));
        BorrowedCells::NoteExport(*exports, identity, isList);
        return value;
    }
    auto block = std::make_shared<CallExportsWith<View>>(call, identity, std::move(container));
    const Accessor* view = &block->view;
    BorrowedCells::NoteExport(block->exports, identity, isList);
    call.AdoptExports(std::shared_ptr<CallExports>(block, &block->exports));
    return Container(std::shared_ptr<const Accessor>(std::move(block), view));
}

// The JSON node (IJsonNode, docs/tasks/0370 and 0212) a host map or list is, or null. A cross-cast
// costs tens of nanoseconds and every lent JSON item asks, so each thread keeps the answer for the
// last type found to be a JSON node, with the offset of its IJsonNode base, and for the last type
// found not to be. A type is the most-derived one of a complete object (the accessors are made by
// make_shared), so the offset from its accessor base to its IJsonNode base is fixed per type
template<typename Accessor>
const IJsonNode* JsonNodeOf(const Accessor* accessor) noexcept
{
    struct Cache
    {
        const std::type_info* json = nullptr;
        std::ptrdiff_t offset = 0;
        const std::type_info* other = nullptr;
    };
    thread_local Cache cache;
    if (!accessor)
    {
        return nullptr;
    }
    const std::type_info* type = &typeid(*accessor);
    // NOLINTBEGIN(cppcoreguidelines-pro-type-reinterpret-cast): the address of
    // the IJsonNode base of the same complete object, at the offset the cast found for its type
    const auto* base = reinterpret_cast<const char*>(accessor);
    if (type == cache.json)
    {
        return reinterpret_cast<const IJsonNode*>(base + cache.offset);
    }
    if (type == cache.other)
    {
        return nullptr;
    }
    const auto* node = dynamic_cast<const IJsonNode*>(accessor);
    if (node)
    {
        cache.json = type;
        cache.offset = reinterpret_cast<const char*>(node) - base;
    }
    // NOLINTEND(cppcoreguidelines-pro-type-reinterpret-cast)
    else
    {
        cache.other = type;
    }
    return node;
}

// `objectClass` when it is the class of a template's object a host may hold and pass on (a namespace, a cycler or a
// joiner: IMapItemAccessor::GetObjectClass, docs/tasks/0594), else null
const char* LiveObjectClass(const char* objectClass) noexcept
{
    if (!objectClass)
    {
        return nullptr;
    }
    const std::string_view name(objectClass);
    return name == "Namespace" || name == "Cycler" || name == "Joiner" ? objectClass : nullptr;
}

namespace
{
// The cycler or joiner of a template that a host passes on, which a method read from it is bound to, as the method's repr
// prints it: <bound method Cycler.next of <jinja2.utils.Cycler object at 0x...>>, as in the template's own render
// (global_functions.cpp's UtilsObjectReceiver, docs/tasks/0610)
struct LiveObjectReceiver final : IBoundReceiver
{
    LiveObjectReceiver(const char* name, const void* object)
        : className(name)
        , address(object)
    {
    }

    [[nodiscard]] const char* GetClassName() const override { return className; }
    [[nodiscard]] std::string Repr() const override { return fmt::format("<jinja2.utils.{} object at {}>", className, PrintedAddress(address)); }
    [[nodiscard]] const void* Identity() const noexcept { return address; }

    const char* className;
    const void* address;
};

// The receiver of the methods of a cycler or a joiner of class `objectClass` (LiveObjectClass) with the identity
// `object`; null for any other class, a namespace among them, which has no methods
std::shared_ptr<const LiveObjectReceiver> MakeLiveObjectReceiver(const char* objectClass, const void* object)
{
    if (!objectClass || std::string_view(objectClass) == "Namespace")
    {
        return nullptr;
    }
    return std::make_shared<const LiveObjectReceiver>(objectClass, object);
}

// The method `name` of the live object of class `objectClass` (LiveObjectClass) that `receiver` stands for, as a host
// callable `item` the host's view of the object gives for it: bound to the object again, so that it prints, compares and
// names itself as the method does in the template's render (docs/tasks/0610); any other item as it is
InternalValue BindLiveObjectMethod(InternalValue item, const char* objectClass, const std::string& name, const std::shared_ptr<const LiveObjectReceiver>& receiver)
{
    const auto* callable = GetIf<Callable>(&item);
    if (!callable || callable->GetBoundMethod())
    {
        return item;
    }
    const std::string_view cls(objectClass);
    const char* method = nullptr;
    if (cls == "Cycler" && name == "next")
    {
        method = "next";
    }
    else if (cls == "Cycler" && name == "reset")
    {
        method = "reset";
    }
    else if (cls == "Joiner" && name == "__call__")
    {
        method = "__call__";
    }
    if (!method)
    {
        return item;
    }
    // The copy shares the function (Callable's holder): only the bound method's name and object are its own, and it is
    // a read of its own (docs/tasks/0625)
    Callable bound(*callable);
    bound.SetBoundMethod(receiver->Identity(), method, receiver);
    bound.NewRead();
    return InternalValue(std::move(bound));
}
} // namespace

// The identity of a host container's views: for a JSON node, the document value it shows when the
// traits tell it, so that two reads of one value are one object (docs/tasks/0212); else the
// accessor, and each view is an object of its own
// A view that reads a frozen cell is that cell's generation of the value: once its call or render
// ended the host may have changed or freed the document, and its address may name another value
// by now, so the cell is the identity (Codex review of #778)
const void* HostIdentity(const IJsonNode* node, const void* accessor, const CellLink& link) noexcept
{
    const void* identity = node ? node->NodeIdentity() : nullptr;
    if (!identity)
    {
        return accessor;
    }
    const auto* cell = link.Current();
    return cell && cell->IsFrozen() ? static_cast<const void*>(cell) : identity;
}

// Whether a cell of the view keyed by HostIdentity lives for one call of a template module
// (CellLink::Adopt's unheldIdentity, BorrowedCells::FreezeCallScoped): the address of a borrowed
// document's value, which the host may change or free between two calls. A document the view owns
// or shares stays at its address while the cell's source lives (IJsonNode::KeepsDocument,
// docs/tasks/0402), so the cell of the document itself, lent by the host, lives across the calls
// and DropUnheld drops it once the host lets go. A nested value read through its parent (`d.a`) is
// lent through an aliasing accessor (WithOwner): its node identity outlives the lent item, as a
// later read of the parent names the same value, so whether the host lends the parent again
// decides, which the item's holder does not tell (docs/tasks/0572 asks the nested container only).
// Its cell stays call-scoped, as before 0402, unless it is a global's, which the module keeps
// anyway, so that a fresh document per call does not leave a cell per call (verifier of 0402)
template<typename Container>
bool HasUnheldIdentity(const IJsonNode* node, const Container& container, bool global) noexcept
{
    if (!node || !node->NodeIdentity())
    {
        return false;
    }
    return !node->KeepsDocument() || (!global && AccessorIsLent(container));
}
} // namespace

GenericList ExportCallList(BorrowedCells& call, const void* identity, InternalValue container)
{
    return ExportCallFirst<CallListView, GenericList, IListItemAccessor>(call, identity, std::move(container), true);
}

GenericMap ExportCallMap(BorrowedCells& call, const void* identity, InternalValue container)
{
    return ExportCallFirst<CallMapView, GenericMap, IMapItemAccessor>(call, identity, std::move(container), false);
}

GenericList ExportCallList(std::shared_ptr<const CallExports> exports, const void* identity, InternalValue container)
{
    return ExportCallView<CallListView, GenericList>(std::move(exports), identity, std::move(container));
}

GenericMap ExportCallMap(std::shared_ptr<const CallExports> exports, const void* identity, InternalValue container)
{
    return ExportCallView<CallMapView, GenericMap>(std::move(exports), identity, std::move(container));
}

template<template<typename> class Holder>
class GenericListAdapter : public IListAccessor
{
public:
    // An enumeration of the host's list that turns to the list's cell once the render made one
    // in the loop body (a pop() or an append() through another read of the list), at the index
    // it reached, as Python's list iterator does (docs/tasks/0212). An enumeration made after
    // the cell is a CellEnumerator
    struct Enumerator : public IListAccessorEnumerator
    {
        std::optional<ListEnumeratorPtr> m_enum;
        std::shared_ptr<const void> m_owner;
        // The list the enumeration reads: the loop holds it while the enumeration runs, as for
        // CellEnumerator
        const GenericListAdapter* m_list = nullptr;
        // A random-access list (a size and an indexer) is read by index, with no enumerator of the host's:
        // the size is read at each step, as the host's own enumerator would (m_enum is empty then)
        const IListItemAccessor* m_accessor = nullptr;
        const IIndexBasedAccessor* m_indexer = nullptr;
        // The index of the next item, and whether the enumeration reads the cell from it on
        size_t m_next = 0;
        bool m_onCell = false;
        // The pair MoveNextPair took apart last, held until the next step as a loop holds its item: a list the pair lent
        // keeps it (docs/tasks/0723), but a host object or a callable that shows a member of the pair does not
        std::optional<Value> m_pair;

        Enumerator(std::optional<ListEnumeratorPtr> e, std::shared_ptr<const void> owner, const GenericListAdapter* list)
            : m_enum(std::move(e))
            , m_owner(std::move(owner))
            , m_list(list)
        {
        }
        Enumerator(const IListItemAccessor* accessor, const IIndexBasedAccessor* indexer, std::shared_ptr<const void> owner, const GenericListAdapter* list)
            : m_owner(std::move(owner))
            , m_list(list)
            , m_accessor(accessor)
            , m_indexer(indexer)
        {
        }

        // Inherited via IListAccessorEnumerator
        void Reset() override
        {
            if (m_enum)
            {
                (*m_enum)->Reset();
            }
            m_next = 0;
            m_onCell = false;
        }
        // The host's step stays a tail call: one load and a compare of the epoch before it
        bool MoveNext() override
        {
            if (JINJA2CPP_CELL_UNLIKELY(m_onCell || m_list->m_link.MayHaveCell()))
            {
                return CellOrHostMoveNext();
            }
            // Counts the calls; a step past the end ends the enumeration, so the count is the
            // index of the next item while there is one
            ++m_next;
            if (m_indexer)
            {
                return m_next <= m_accessor->GetSize().value_or(0);
            }
            return m_enum && (*m_enum)->MoveNext();
        }
        [[nodiscard]] InternalValue GetCurrent() const override
        {
            if (JINJA2CPP_CELL_UNLIKELY(m_onCell))
            {
                return m_next == 0 ? InternalValue() : m_list->GetItem(static_cast<int64_t>(m_next - 1)).value_or(InternalValue());
            }
            if (m_indexer)
            {
                return m_next == 0 ? InternalValue() : LendGenericItem(m_owner, m_indexer->GetItemByIndex(static_cast<int64_t>(m_next - 1)));
            }
            return !m_enum ? InternalValue() : LendGenericItem(m_owner, (*m_enum)->GetCurrent());
        }
        // An iterator of the host's (a Python dict's items(), zip, enumerate): its pairs are host tuples, read where they
        // are instead of being made values of the engine first (docs/tasks/0713)
        [[nodiscard]] bool YieldsPairs() const override { return m_enum.has_value(); }
        PairStep MoveNextPair(InternalValue& first, InternalValue& second) override
        {
            // Let go of before the step: the host may use the object again for its next pair
            m_pair.reset();
            if (!MoveNext())
            {
                return PairStep::End;
            }
            if (JINJA2CPP_CELL_UNLIKELY(m_onCell || !m_enum))
            {
                first = GetCurrent();
                return PairStep::Item;
            }
            auto item = (*m_enum)->GetCurrent();
            if (UnpackHostPair(item, first, second))
            {
                m_pair.emplace(std::move(item));
                return PairStep::Pair;
            }
            first = LendGenericItem(m_owner, std::move(item));
            return PairStep::Item;
        }
        [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> Clone() const override
        {
            if (!m_enum && !m_indexer)
            {
                return {};
            }
            auto copy = m_enum ? Enumerator((*m_enum)->Clone(), m_owner, m_list) : Enumerator(m_accessor, m_indexer, m_owner, m_list);
            copy.m_next = m_next;
            copy.m_onCell = m_onCell;
            return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<Enumerator>{}, std::move(copy));
        }
        std::optional<ListAccessorEnumeratorPtr> Transfer() override
        {
            if (!m_enum && !m_indexer)
            {
                return {};
            }
            auto moved = m_enum ? Enumerator(std::move(m_enum), std::move(m_owner), m_list) : Enumerator(m_accessor, m_indexer, std::move(m_owner), m_list);
            moved.m_next = m_next;
            moved.m_onCell = m_onCell;
            if (m_pair)
            {
                moved.m_pair.emplace(std::move(*m_pair));
            }
            return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<Enumerator>{}, std::move(moved));
        }

        // A step once the list may have a cell: the cell's item at the index reached, its size read
        // at each step as CellEnumerator's
        JINJA2CPP_CELL_NOINLINE bool CellOrHostMoveNext()
        {
            if (!m_onCell && m_list->m_link.Get(*m_list))
            {
                m_onCell = true;
            }
            if (!m_onCell)
            {
                ++m_next;
                if (m_indexer)
                {
                    return m_next <= m_accessor->GetSize().value_or(0);
                }
                return m_enum && (*m_enum)->MoveNext();
            }
            if (m_next >= m_list->GetSize().value_or(0))
            {
                return false;
            }
            ++m_next;
            return true;
        }
        [[nodiscard]] bool IsEqual(const IComparable& other) const override
        {
            auto* val = dynamic_cast<const Enumerator*>(&other);
            if (!val)
            {
                return false;
            }
            if (m_list != val->m_list || m_next != val->m_next || m_onCell != val->m_onCell)
            {
                return false;
            }
            if (m_indexer != val->m_indexer)
            {
                return false;
            }
            if (m_enum && val->m_enum && !(*m_enum)->IsEqual(**val->m_enum))
            {
                return false;
            }
            if ((m_enum && !val->m_enum) || (!m_enum && val->m_enum))
            {
                return false;
            }
            return true;
        }
    };

    // Constrained: an unconstrained U&& would take a copy of a non-const adapter
    template<typename U, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, GenericListAdapter>>>
    explicit GenericListAdapter(U&& values)
        : m_values(std::forward<U>(values))
        , m_node(JsonNodeOf(m_values.Get().GetAccessor()))
    {
        // As OwnedAdapter
        this->SetTraversable();
        this->SetBorrowed();
    }
    void Traverse(const TraverseFn& fn) const override { m_link.TraverseFrozen(fn); }

    [[nodiscard]] std::optional<size_t> GetSize() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Items().size();
        }
        return m_values.Get().GetSize();
    }
    [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return CellItem(*cell, idx);
        }
        const IListItemAccessor* accessor = m_values.Get().GetAccessor();
        const auto* indexer = accessor->GetIndexer();
        if (!indexer)
        {
            return std::optional<InternalValue>();
        }

        return LendGenericItem(GenericOwner(m_values), indexer->GetItemByIndex(idx));
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_values.ShouldExtendLifetime(); }
    [[nodiscard]] InternalValue LifetimeAnchor(const InternalValue& self) const override
    {
        if constexpr (std::is_same_v<Holder<int>, BySharedVal<int>>)
        {
            return InternalValue(ListAdapter(MakeRef<GenericListAdapter>(m_values)));
        }
        else
        {
            return self;
        }
    }
    [[nodiscard]] const void* GetIdentity() const override { return HostIdentity(m_node, m_values.Get().GetAccessor(), m_link); }
    [[nodiscard]] InternalValueList* GetMutableItems() const override
    {
        const auto* cell = m_link.Get(*this);
        return cell ? cell->MutableItems() : nullptr;
    }
    [[nodiscard]] bool ItemsCharged() const override
    {
        const auto* cell = m_link.Get(*this);
        return cell && cell->List().ItemsCharged();
    }
    bool AdoptCopy(const InternalValue& self, const InternalValue& copy) const override
    {
        // A global's data is the host's, whatever holds it
        return m_link.Adopt(CellSource(m_values, self), GetIdentity(), true, copy, this->IsGlobalData(), this->IsInSnapshot(), this->IsGlobalData() ? std::weak_ptr<const void>() : AdaptersOwner(m_values),
                            HasUnheldIdentity(m_node, m_values.Get(), this->IsGlobalData()));
    }
    [[nodiscard]] bool MayBeLentAgain() const noexcept override { return AccessorHasOtherOwners(m_values.Get()); }
    // An enumeration of the list's cell that finds the cell's storage again at each step: a
    // module call the loop body makes can copy the cell on write (decision D8) and let go of the
    // storage the loop started on (Codex review)
    class CellEnumerator final : public IListAccessorEnumerator
    {
    public:
        explicit CellEnumerator(const GenericListAdapter* list)
            : m_list(list)
        {
        }

        void Reset() override { m_next = 0; }
        // The size is read at each step: an append in the loop body is seen, as in Python
        bool MoveNext() override
        {
            m_cur = m_next;
            if (m_cur >= m_list->GetSize().value_or(0))
            {
                return false;
            }
            ++m_next;
            return true;
        }
        [[nodiscard]] InternalValue GetCurrent() const override { return m_list->GetItem(static_cast<int64_t>(m_cur)).value_or(InternalValue()); }
        [[nodiscard]] bool IsEqual(const IComparable& other) const override
        {
            const auto* val = dynamic_cast<const CellEnumerator*>(&other);
            return val && m_list == val->m_list && m_next == val->m_next;
        }
        [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> Clone() const override
        {
            return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<CellEnumerator>{}, *this);
        }
        std::optional<ListAccessorEnumeratorPtr> Transfer() override
        {
            return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<CellEnumerator>{}, *this);
        }

    private:
        const GenericListAdapter* m_list;
        size_t m_cur = 0;
        size_t m_next = 0;
    };

    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override
    {
        if (m_link.Get(*this))
        {
            return ListAccessorEnumeratorPtr(types::in_place_type_t<CellEnumerator>{}, CellEnumerator(this));
        }
        const IListItemAccessor* accessor = m_values.Get().GetAccessor();
        if (!accessor)
        {
            return {};
        }
        // By index only where an index costs no step: a reflected std::set indexes by advancing, quadratic over a loop
        if (const auto* indexer = dynamic_cast<const IRandomAccessListItems*>(accessor) ? accessor->GetIndexer() : nullptr)
        {
            if (accessor->GetSize().has_value())
            {
                return ListAccessorEnumeratorPtr(Enumerator(accessor, indexer, GenericOwner(m_values), this));
            }
        }
        return ListAccessorEnumeratorPtr(Enumerator(accessor->CreateEnumerator(), GenericOwner(m_values), this));
    }
    [[nodiscard]] const CellLink* GetCellLink() const override { return &m_link; }
    [[nodiscard]] GenericList CreateGenericList() const override
    {
        // Without a lookup (docs/tasks/0331): the render's copy once this adapter is attached to
        // it, else the host's list. A global's adapter always gives the host's list, without a
        // look at its link, which the next render on the thread changes
        if (const auto* cell = this->IsGlobalData() ? nullptr : m_link.Current())
        {
            return cell->ExportList();
        }
        return CreateHostGenericList();
    }
    [[nodiscard]] GenericList CreateHostGenericList() const override
    {
        return m_values.Get();
    }

private:
    Holder<GenericList> m_values;
    // The accessor as a JSON array, which has the identity of the document value it shows
    // (docs/tasks/0212); null for any other host list. The accessor m_values holds owns it
    const IJsonNode* m_node;
    // The render's copy of the list once the render wrote to it (docs/tasks/0049)
    AutoCellLink m_link;
};

ListAdapter LendNestedList(std::shared_ptr<ValuesList> list);
MapAdapter LendNestedMap(std::shared_ptr<ValuesMap> map);

// An item of user data held by a value (a user callable's result) rather than by the caller
// for the whole render: nothing keeps the container alive once the item escapes it (a loop
// target stored in a namespace, a sorted copy), so strings are copied and nested containers
// share the ownership of the root
template<typename T>
InternalValue LendOwnedItem(const std::shared_ptr<T>& owner, const Value& item)
{
    if (const auto* list = std::get_if<RecWrapper<ValuesList>>(&item.GetData()))
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): the aliasing shared_ptr needs a non-const pointer into `owner`'s item; the lent view only reads it
        return InternalValue(LendNestedList(std::shared_ptr<ValuesList>(owner, const_cast<ValuesList*>(&**list))));
    }
    if (const auto* map = std::get_if<RecWrapper<ValuesMap>>(&item.GetData()))
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): the aliasing shared_ptr needs a non-const pointer into `owner`'s item; the lent view only reads it
        return InternalValue(LendNestedMap(std::shared_ptr<ValuesMap>(owner, const_cast<ValuesMap*>(&**map))));
    }
    return visit(visitors::InputValueConvertor(true, false), item.GetData());
}

// An item of a global: a list or map keeps the global's owner, anything else is copied (a
// generic container's copy shares its accessor); defined after the adapters
InternalValue LendHeldItem(const std::shared_ptr<const void>& owner, const Value& item, bool inSnapshot = false);

// A map item of the caller's data, as the convertor makes it, without the convertor's visit
// (Render/chat_llama); defined after the adapters
JINJA2CPP_CELL_NOINLINE void LendMapItem(InternalValue& result, const ValuesMap& map);

// Any item, put in `result` as LendMapItem does. A function that returns a value, or calls one that does, has a stack canary with
// GCC, so the reads of the usual items call none that does (docs/tasks/0454)
JINJA2CPP_NOINLINE void ConvertItem(InternalValue& result, const Value& item)
{
    result = Value2IntValue(item);
}

// Borrows the item when the caller owns the storage for the whole render (ByRef, ByHeldRef)
// Forced inline: a frame of its own would have a stack canary for every item (docs/tasks/0454)
template<template<typename> class Holder, typename T>
JINJA2CPP_HOT_INLINE InternalValue LendItem([[maybe_unused]] const Holder<T>& holder, const Value& item)
{
    if constexpr (std::is_same_v<Holder<T>, BySharedVal<T>>)
    {
        return LendOwnedItem(holder.GetOwner(), item);
    }
    else
    {
        if constexpr (std::is_same_v<Holder<T>, ByHeldRef<T>>)
        {
            return LendHeldItem(holder.GetOwner(), item);
        }
        else
        {
            // Scalars, the usual items of user data, skip the convertor's visit. The exact
            // std::get_if<std::string> leaves a Markup to the convertor: do not switch it to GetIf<std::string>
            if (const auto* s = std::get_if<std::string>(&item.GetData()))
            {
                // Not through a TargetStringView: a variant on the stack is a canary for every item (docs/tasks/0454)
                return InternalValue(std::string_view(*s));
            }
            if (const auto* i = std::get_if<int64_t>(&item.GetData()))
            {
                return InternalValue(*i);
            }
            if (const auto* map = std::get_if<RecWrapper<ValuesMap>>(&item.GetData()))
            {
                InternalValue result;
                LendMapItem(result, **map);
                return result;
            }
            InternalValue result;
            ConvertItem(result, item);
            return result;
        }
    }
}

// held: the items of a global (ByHeldRef), which keep its owner
template<bool held>
struct ItemAdapters;

// An item of the cell of a borrowed list: it can shrink while it is iterated (pop() in a loop body)
std::optional<InternalValue> CellItem(const BorrowedCell& cell, int64_t idx)
{
    const auto& items = cell.Items();
    if (idx < 0 || static_cast<size_t>(idx) >= items.size())
    {
        return std::nullopt;
    }
    return items[static_cast<size_t>(idx)];
}

// An adapter of the host's data on its own (MakeRef, the copy in a GenericList or GenericMap): it
// detaches from its cell when it goes. An item in a block of item adapters is the adapter itself,
// whose destructor does nothing, as the block releases its slots (ItemAdapters); one type for
// both keeps one copy of the adapter's code (Render/chat_llama)
template<typename Adapter>
class OwnedAdapter final : public Adapter
{
public:
    template<typename U, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, OwnedAdapter>>>
    explicit OwnedAdapter(U&& values)
        : Adapter(std::forward<U>(values))
    {
        // A link to a frozen cell is a reference the collector follows (docs/tasks/0331)
        this->SetTraversable();
    }
    OwnedAdapter(const OwnedAdapter&) = default;
    OwnedAdapter(OwnedAdapter&&) noexcept = default;
    OwnedAdapter& operator=(const OwnedAdapter&) = default;
    OwnedAdapter& operator=(OwnedAdapter&&) noexcept = default;
    ~OwnedAdapter() override { this->ReleaseLink(); }

    void Traverse(const TraverseFn& fn) const override { this->TraverseOwned(fn); }
};

template<template<typename> class Holder>
class ValuesListAdapter : public IndexedListAccessorImpl<ValuesListAdapter<Holder>>
{
public:
    // Constrained: an unconstrained U&& would take a copy of a non-const adapter
    template<typename U, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, ValuesListAdapter>>>
    explicit ValuesListAdapter(U&& values)
        : m_values(std::forward<U>(values))
    {
        this->SetBorrowed();
        if constexpr (std::is_same_v<Holder<int>, ByHeldRef<int>>)
        {
            this->MarkGlobalData();
        }
    }

    // Detaches the adapter from its cell: the block of item adapters calls it before it frees
    // the slot (ItemAdapters), as OwnedAdapter's destructor does
    void ReleaseLink() const noexcept { m_link.Release(); }
    // The snapshot no longer reaches the adapter (CellLink::LeaveSnapshot). Its items leave with
    // it: ItemAdapters::LeaveSnapshot walks the chain of blocks, as deep as the data, without
    // recursing
    void LeaveSnapshot() const noexcept
    {
        this->SetInSnapshot(false);
        m_link.LeaveSnapshot();
    }
    // The block of item adapters the adapter keeps while the snapshot reaches it
    [[nodiscard]] const auto* SnapshotItems() const noexcept { return this->IsInSnapshot() ? m_items.get() : nullptr; }
    // The collector's view of what the adapter alone holds: its frozen cell and its block of item
    // adapters, whose slots may hold frozen cells too (OwnedAdapter, ItemAdapters)
    void TraverseOwned(const TraverseFn& fn) const
    {
        m_link.TraverseFrozen(fn);
        if (m_items)
        {
            fn(m_items.get());
        }
    }

    [[nodiscard]] size_t GetItemsCountImpl() const
    {
        if (JINJA2CPP_CELL_UNLIKELY(m_link.MayHaveCell()))
        {
            return CellOrHostCount();
        }
        return m_values.Get().size();
    }
    [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override
    {
        if (JINJA2CPP_CELL_UNLIKELY(m_link.MayHaveCell()))
        {
            if (const auto* cell = m_link.Get(*this))
            {
                return CellItem(*cell, idx);
            }
        }
        return LendItem(m_values, m_values.Get()[static_cast<size_t>(idx)]);
    }
    // The item an enumeration reads
    [[nodiscard]] InternalValue GetCurrentItem(int64_t idx) const
    {
        if (JINJA2CPP_CELL_UNLIKELY(m_link.MayHaveCell()))
        {
            return CellOrHostCurrentItem(idx);
        }
        return HostCurrentItem(idx);
    }
    // The size of the list at a step of an enumeration, and the item it reads
    [[nodiscard]] size_t StepSize(CellStep& step) const
    {
        if (JINJA2CPP_CELL_UNLIKELY(!step.IsCurrent()))
        {
            return Restep(step);
        }
        return step.size;
    }
    [[nodiscard]] InternalValue StepItem(const CellStep& step, int64_t idx) const
    {
        if (JINJA2CPP_CELL_UNLIKELY(step.cell))
        {
            InternalValue result;
            StepCellItem(result, step, idx);
            return result;
        }
        return HostCurrentItem(idx);
    }
    // Out of line, as the other cell paths: its optional would give GetCurrent a stack canary (docs/tasks/0454)
    JINJA2CPP_CELL_NOINLINE void StepCellItem(InternalValue& result, const CellStep& step, int64_t idx) const { result = CellItem(*step.cell, idx).value_or(InternalValue()); }

    // Sets the step an enumeration starts with: the host's size, unless the list may have a
    // cell, which the first step then looks up (Restep). In place: a rebound enumerator keeps
    // its step, whose cell is most often already empty
    void FirstStep(CellStep& step) const
    {
        if (JINJA2CPP_CELL_UNLIKELY(step.cell))
        {
            step.cell = nullptr;
        }
        const auto epoch = detail::CellEpoch();
        if (m_link.MayHaveCell(epoch))
        {
            step.epoch = CellStep::Recheck;
            return;
        }
        step.epoch = epoch;
        step.size = m_values.Get().size();
    }

    // An enumeration that checks the epoch once a step (CellStep)
    class StepEnumerator final : public IndexedEnumeratorImpl<StepEnumerator, ValuesListAdapter, InternalValue, IListAccessorEnumerator>
    {
    public:
        using BaseClass = IndexedEnumeratorImpl<StepEnumerator, ValuesListAdapter, InternalValue, IListAccessorEnumerator>;

        explicit StepEnumerator(const ValuesListAdapter* list)
            : BaseClass(list)
        {
            list->FirstStep(m_step);
        }

        // Called by MoveNext before each item
        [[nodiscard]] size_t CurrentSize() const { return this->m_list->StepSize(m_step); }
        [[nodiscard]] InternalValue GetCurrent() const override { return this->m_list->StepItem(m_step, static_cast<int64_t>(this->m_curItem)); }
        bool Rebind(const IListAccessor* list) override
        {
            // Only a list of the same final type, an item in a block or one on its own: the
            // enumerator reads it through ValuesListAdapter
            if (list && typeid(*list) != typeid(ValuesListAdapter) && typeid(*list) != typeid(OwnedAdapter<ValuesListAdapter>))
            {
                return false;
            }
            const auto* values = static_cast<const ValuesListAdapter*>(list);
            this->m_list = values;
            this->m_curItem = this->InvalidIndex;
            if (!values)
            {
                m_step = CellStep();
                this->m_maxItems = 0;
                return true;
            }
            values->FirstStep(m_step);
            // The host's size when the first step has it; m_maxItems only tells two enumerators apart
            this->m_maxItems = m_step.epoch != CellStep::Recheck ? m_step.size : values->GetItemsCountImpl();
            return true;
        }
        [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> Clone() const override
        {
            auto result = std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<StepEnumerator>{}, *this);
            return result;
        }
        std::optional<ListAccessorEnumeratorPtr> Transfer() override
        {
            auto result = std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<StepEnumerator>{}, std::move(*this));
            this->m_list = nullptr;
            this->m_curItem = this->InvalidIndex;
            this->m_maxItems = 0;
            m_step = CellStep();
            return result;
        }

    private:
        mutable CellStep m_step;
    };

    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override
    {
        return ListAccessorEnumeratorPtr(types::in_place_type_t<StepEnumerator>{}, StepEnumerator(this));
    }
    void ForEach(IListAccessor::ItemVisitor fn) const override
    {
        CellStep step;
        // The size is read at each step: the list can get a cell, and the cell change, while fn runs
        for (size_t idx = 0; idx < StepSize(step); ++idx)
        {
            CountWork();
            if (!fn(StepItem(step, static_cast<int64_t>(idx))))
            {
                return;
            }
        }
    }

    [[nodiscard]] InternalValue HostCurrentItem(int64_t idx) const
    {
        const auto& item = m_values.Get()[static_cast<size_t>(idx)];
        if constexpr (LendsViews<Holder>)
        {
            // LendItem's scalars first, as there: a map is the less common item. As there, the
            // exact std::get_if<std::string> leaves a Markup to the convertor
            if (const auto* s = std::get_if<std::string>(&item.GetData()))
            {
                // A global's text is copied: a view kept in a value the template made, or by
                // the host, would not keep the globals map (docs/tasks/0318)
                if constexpr (std::is_same_v<Holder<ValuesList>, ByHeldRef<ValuesList>>)
                {
                    return InternalValue(*s);
                }
                else
                {
                    return InternalValue(std::string_view(*s));
                }
            }
            if (const auto* i = std::get_if<int64_t>(&item.GetData()))
            {
                return InternalValue(*i);
            }
            if (const auto* list = std::get_if<RecWrapper<ValuesList>>(&item.GetData()))
            {
                InternalValue result;
                LendNested(result, static_cast<size_t>(idx), **list);
                return result;
            }
            if (const auto* map = std::get_if<RecWrapper<ValuesMap>>(&item.GetData()))
            {
                InternalValue result;
                LendNested(result, static_cast<size_t>(idx), **map);
                return result;
            }
            InternalValue result;
            ConvertItem(result, item);
            return result;
        }
        else
        {
            return LendItem(m_values, item);
        }
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_values.ShouldExtendLifetime(); }
    [[nodiscard]] InternalValue LifetimeAnchor(const InternalValue& self) const override
    {
        if constexpr (std::is_same_v<Holder<int>, BySharedVal<int>>)
        {
            return InternalValue(ListAdapter(MakeRef<OwnedAdapter<ValuesListAdapter>>(m_values)));
        }
        else
        {
            return self;
        }
    }
    [[nodiscard]] const void* GetIdentity() const override { return &m_values.Get(); }
    [[nodiscard]] InternalValueList* GetMutableItems() const override
    {
        const auto* cell = m_link.Get(*this);
        return cell ? cell->MutableItems() : nullptr;
    }
    [[nodiscard]] bool ItemsCharged() const override
    {
        const auto* cell = m_link.Get(*this);
        return cell && cell->List().ItemsCharged();
    }
    bool AdoptCopy(const InternalValue& self, const InternalValue& copy) const override { return m_link.Adopt(self, GetIdentity(), true, copy, this->IsGlobalData(), this->IsInSnapshot(), AdaptersOwner(m_values)); }
    [[nodiscard]] const CellLink* GetCellLink() const override { return &m_link; }
    [[nodiscard]] GenericList CreateGenericList() const override
    {
        // Without a lookup (docs/tasks/0331): the render's copy once this adapter is attached to
        // it, else a view of the host's list. A global's adapter always gives the view, without
        // a look at its link, which the next render on the thread changes
        if constexpr (!std::is_same_v<Holder<int>, ByHeldRef<int>>)
        {
            if (const auto* cell = m_link.Current())
            {
                return cell->ExportList();
            }
        }
        return CreateHostGenericList();
    }
    [[nodiscard]] GenericList CreateHostGenericList() const override { return ExportListView::Make(m_values.Get(), ExportOwner(m_values)); }

private:
    JINJA2CPP_CELL_NOINLINE size_t CellOrHostCount() const
    {
        const auto* cell = m_link.Get(*this);
        return cell ? cell->Items().size() : m_values.Get().size();
    }
    // The size at a step whose epoch moved, or of a list with a cell
    JINJA2CPP_CELL_NOINLINE size_t Restep(CellStep& step) const
    {
        // Read first: a promotion after this read moves the epoch again
        const auto epoch = detail::CellEpoch();
        step.cell = IntrusivePtr<const BorrowedCell>(m_link.Get(*this));
        if (step.cell)
        {
            // The cell can change at any step: its size is read at each one
            step.epoch = CellStep::Recheck;
            return step.cell->Items().size();
        }
        step.epoch = epoch;
        step.size = m_values.Get().size();
        return step.size;
    }
    JINJA2CPP_CELL_NOINLINE InternalValue CellOrHostCurrentItem(int64_t idx) const
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return CellItem(*cell, idx).value_or(InternalValue());
        }
        return HostCurrentItem(idx);
    }

    // Puts a list or map item of the caller's list, lent from the block of adapters the list keeps, in `result`
    // (as ConvertItem)
    template<typename T>
    void LendNested(InternalValue& result, size_t idx, const T& container) const;

    Holder<ValuesList> m_values;
    // The render's copy of the list once the render wrote to it (docs/tasks/0049)
    CellLink m_link;
    // The adapters of the list and map items read lately, made in blocks of ItemAdapters::
    // BlockSize items, instead of an adapter allocated for each item each time it is read
    // (docs/tasks/0154). A list of the caller's data is converted for one render or held
    // by the thread's globals, so it is never read by two threads
    mutable IntrusivePtr<ItemAdapters<std::is_same_v<Holder<ValuesList>, ByHeldRef<ValuesList>>>> m_items;
};

const char* IteratorTypeName(IteratorKind kind) noexcept
{
    switch (kind)
    {
    case IteratorKind::Generator:
    case IteratorKind::SelectOrReject:
    case IteratorKind::MapGenerator:
    case IteratorKind::BatchGenerator:
    case IteratorKind::SliceGenerator:
    case IteratorKind::UniqueGenerator:
    case IteratorKind::ItemsGenerator:
        return "generator";
    case IteratorKind::ListReverse:
        return "list_reverseiterator";
    case IteratorKind::TupleReverse:
        return "reversed";
    case IteratorKind::RangeIterator:
        return "range_iterator";
    case IteratorKind::DictReverseKey:
        return "dict_reversekeyiterator";
    case IteratorKind::DictReverseValue:
        return "dict_reversevalueiterator";
    case IteratorKind::DictReverseItem:
        return "dict_reverseitemiterator";
    case IteratorKind::None:
    case IteratorKind::DictKeys:
    case IteratorKind::DictValues:
    case IteratorKind::DictItems:
    case IteratorKind::Set:
        break;
    }
    return nullptr;
}

const char* DictViewTypeName(IteratorKind kind) noexcept
{
    switch (kind)
    {
    case IteratorKind::DictKeys:
        return "dict_keys";
    case IteratorKind::DictValues:
        return "dict_values";
    case IteratorKind::DictItems:
        return "dict_items";
    case IteratorKind::Set:
        return "set";
    default:
        return nullptr;
    }
}

const char* GeneratorFunctionName(IteratorKind kind) noexcept
{
    switch (kind)
    {
    case IteratorKind::SelectOrReject:
        return "select_or_reject";
    case IteratorKind::MapGenerator:
        return "sync_do_map";
    case IteratorKind::BatchGenerator:
        return "do_batch";
    case IteratorKind::SliceGenerator:
        return "sync_do_slice";
    case IteratorKind::UniqueGenerator:
        return "sync_do_unique";
    case IteratorKind::ItemsGenerator:
        return "do_items";
    case IteratorKind::Generator:
        return "<genexpr>";
    default:
        return nullptr;
    }
}

namespace
{
// The object of `value` that a walk of the collector follows, appended to `roots`
void AddTraversable(const InternalValue& value, std::vector<ValueObjectPtr>& roots)
{
    if (auto object = OwnObjectOf(value); object && object->IsTraversable())
    {
        roots.push_back(std::move(object));
    }
}

void AddTraversableItems(const InternalValueList& items, std::vector<ValueObjectPtr>& roots)
{
    for (const auto& item : items)
    {
        AddTraversable(item, roots);
    }
}

void AddTraversableItems(const TemplateDict& items, std::vector<ValueObjectPtr>& roots)
{
    for (const auto& entry : items)
    {
        AddTraversable(entry.second, roots);
    }
    items.ForEachKeyValue([&roots](const InternalValue& key) { AddTraversable(key, roots); });
}

// Calls `fn` with each item of `container`, a list or dict the template owns, its keys too;
// false when it is no such container
template<typename Fn>
bool ForEachContainerItem(const InternalValue& container, const Fn& fn)
{
    if (const auto list = AsList(container))
    {
        const auto* items = list->GetMutableItems();
        if (items)
        {
            std::for_each(items->begin(), items->end(), fn);
        }
        return items != nullptr;
    }
    if (const auto map = AsMap(container))
    {
        const auto* items = map->GetMutableItems();
        if (items)
        {
            for (const auto& entry : *items)
            {
                fn(entry.second);
            }
            items->ForEachKeyValue(fn);
        }
        return items != nullptr;
    }
    return false;
}

// The traversable objects among the items of `container`, a list or dict the template owns, or
// false when it is no such container
bool AddContainerItems(const InternalValue& container, std::vector<ValueObjectPtr>& roots)
{
    if (const auto list = AsList(container))
    {
        const auto* items = list->GetMutableItems();
        if (items)
        {
            AddTraversableItems(*items, roots);
        }
        return items != nullptr;
    }
    if (const auto map = AsMap(container))
    {
        const auto* items = map->GetMutableItems();
        if (items)
        {
            AddTraversableItems(*items, roots);
        }
        return items != nullptr;
    }
    return false;
}

// The containers the host let go of, each walked once. A call that hands the host one list in a loop
// notes it at every turn, and the walk of all its items for each note took quadratic time and memory, after the
// render and past its limits (docs/tasks/0752)
class ItemsOnce
{
public:
    // Whether the items of `container`, a list or dict the template owns, were asked about before: another note of the
    // same container, whose adapter is its own but whose items are shared. Throws std::bad_alloc
    bool Seen(const InternalValue& container)
    {
        const void* items = nullptr;
        if (const auto list = AsList(container))
        {
            items = list->GetMutableItems();
        }
        else if (const auto map = AsMap(container))
        {
            items = map->GetMutableItems();
        }
        return items != nullptr && !m_items.insert(items).second;
    }

private:
    std::unordered_set<const void*> m_items;
};

// Whether `container`, whose object is `object`, is the only reference to that object and to the
// items: then nothing else reads or writes them
bool OwnsExportAlone(const InternalValue& container, const ValueObject& object)
{
    // Read first: OwnObjectOf takes a reference too
    if (object.use_count() != 1 || OwnObjectOf(container).get() != &object)
    {
        return false;
    }
    if (const auto list = AsList(container))
    {
        const auto* accessor = list->GetAccessor();
        return accessor != nullptr && accessor == &object && accessor->OwnsMutableItemsAlone();
    }
    const auto map = AsMap(container);
    const auto* accessor = map ? map->GetAccessor() : nullptr;
    return accessor != nullptr && accessor == &object && accessor->OwnsMutableItemsAlone();
}

void LetGoOfExport(const CallExports& exports, InternalValue& container, bool whileModuleLives) noexcept
{
    const auto* object = detail::InternalValueAccess::Object(container);
    if (!object || !object->IsTraversable())
    {
        return;
    }
    std::vector<ValueObjectPtr> roots;
    try
    {
        // Nothing but this view holds the container or its items, so that nothing else reads or
        // writes them: with no container among the items, it goes with the view, now
        if (OwnsExportAlone(container, *object) && AddContainerItems(container, roots) && roots.empty())
        {
            return;
        }
        roots.clear();
        auto dropped = exports.Dropped().lock();
        if (dropped)
        {
            // While the module lives, its later calls may write the container, on another thread:
            // its next call walks from it, or the module when it goes
            if (!whileModuleLives || dropped->Hand(container))
            {
                return;
            }
        }
        else if (!CycleCollector::IsToken(exports.Dropped()))
        {
            // Not a module's: nothing walks it
            return;
        }
        // A module that has gone writes nothing any more: as a render's host copy (HostCopy)
        AddContainerItems(container, roots);
    }
    catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the walk starts from the roots found; a cycle through the others leaks
    {
    }
    container = InternalValue();
    CycleCollector::CollectExport(std::move(roots));
}
} // namespace

CallExports::~CallExports()
{
    // The module's cell may hold itself through the storage the host's views read last, which
    // nothing walks once the module has gone; while it lives, its own walk reaches the cell. The
    // sources a failed call kept are the host's data (docs/tasks/0480)
    // Most calls end while their module lives: then nothing to do, at the cost of a load
    if (m_failed || m_pins.empty() || !m_dropped.expired())
    {
        return;
    }
    for (auto& pin : m_pins)
    {
        LetGoOfExport(*this, pin.storage, false);
    }
}

void NoteDroppedExports(std::vector<InternalValue> containers) noexcept
{
    // The items, not the containers: a view's container is a copy of the template's adapter that
    // shares its items, whose walk (Traverse) shows nothing while another adapter shares them.
    // Once the copy goes, the template's own adapter among the items owns them alone
    std::vector<InternalValue> items;
    try
    {
        ItemsOnce once;
        for (const auto& container : containers)
        {
            if (once.Seen(container))
            {
                continue;
            }
            const auto add = [&items](const InternalValue& item) {
                if (const auto* object = detail::InternalValueAccess::Object(item); object && object->IsTraversable())
                {
                    items.push_back(item);
                }
            };
            // An object that is no list or dict (a cycler, a kept `loop`) is itself the start
            if (!ForEachContainerItem(container, add))
            {
                add(container);
            }
        }
    }
    catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the walk starts from the items found; a cycle through the others leaks
    {
    }
    detail::g_cycleWalkSteps.fetch_add(items.size(), std::memory_order_relaxed);
    containers.clear();
    try
    {
        for (const auto& item : items)
        {
            CycleCollector::NoteStore(item);
        }
    }
    catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): a cycle through the items not noted leaks
    {
    }
}

void CollectDroppedExports(std::vector<InternalValue> containers) noexcept
{
    std::vector<ValueObjectPtr> roots;
    try
    {
        ItemsOnce once;
        for (const auto& container : containers)
        {
            if (!once.Seen(container) && !AddContainerItems(container, roots))
            {
                AddTraversable(container, roots);
            }
        }
    }
    catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the walk starts from the roots found; a cycle through the others leaks
    {
    }
    detail::g_cycleWalkSteps.fetch_add(roots.size(), std::memory_order_relaxed);
    containers.clear();
    CycleCollector::CollectExport(std::move(roots));
}

namespace detail
{
std::atomic<std::uint64_t> g_setIndexesMade{ 0 };
} // namespace detail

std::uint64_t SetIndexesMade() noexcept
{
    return detail::g_setIndexesMade.load(std::memory_order_relaxed);
}

std::uint64_t SetIndexSteps() noexcept
{
    return detail::t_setIndexSteps;
}

namespace
{

// The host's copy of a list, dict or namespace that a render made (CreateGenericList,
// CreateGenericMap), which shares the template's items. While the host holds it, the render's
// walk counts the items as held from outside; once the render has ended, nothing else walks
// them, so the host's last reference walks from them when it goes: a container that holds
// itself, held by nothing but its own items now, is freed as Python's collector frees it
// (docs/tasks/0424). Before the render has ended, its own walk does that. The token tells
// which (CycleCollector::ExportToken)
template<typename Adapter>
class HostCopy
{
public:
    HostCopy(const Adapter& adapter, std::weak_ptr<const void> token)
        : m_adapter(std::in_place, adapter)
        , m_token(std::move(token))
    {
    }
    HostCopy(const HostCopy&) = delete;
    HostCopy(HostCopy&&) = delete;
    HostCopy& operator=(const HostCopy&) = delete;
    HostCopy& operator=(HostCopy&&) = delete;
    ~HostCopy()
    {
        // Read only once no render writes them: a render that still runs, on another thread too,
        // walks them when it ends
        if (!CycleCollector::HasEnded(m_token))
        {
            return;
        }
        std::vector<ValueObjectPtr> roots;
        try
        {
            if (const auto* items = m_adapter ? m_adapter->GetMutableItems() : nullptr)
            {
                AddTraversableItems(*items, roots);
            }
        }
        catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the walk starts from the roots found; a cycle through the others leaks
        {
        }
        // The template's copy owns the items alone now, so that the walk follows them
        m_adapter.reset();
        CycleCollector::CollectExport(std::move(roots));
    }

    // NOLINTNEXTLINE(bugprone-unchecked-optional-access): set from construction until the destructor
    [[nodiscard]] const Adapter& Get() const noexcept { return *m_adapter; }

private:
    std::optional<Adapter> m_adapter;
    std::weak_ptr<const void> m_token;
};

// A copy of `adapter` for the host, a HostCopy when a render made it (CycleCollector::ExportToken)
template<typename Accessor, typename Adapter>
std::shared_ptr<const Accessor> MakeHostCopy(const Adapter& adapter)
{
    auto token = CycleCollector::ExportToken();
    if (!CycleCollector::IsToken(token))
    {
        return std::make_shared<const Adapter>(adapter);
    }
    // One allocation, as make_shared's: the accessor is the copy inside the holder
    auto holder = std::make_shared<const HostCopy<Adapter>>(adapter, std::move(token));
    return std::shared_ptr<const Accessor>(holder, &holder->Get());
}

IntrusivePtr<SetIndex> MakeSetIndex()
{
    auto index = MakeRef<SetIndex>();
    detail::g_setIndexesMade.fetch_add(1, std::memory_order_relaxed);
    return index;
}

// A list of `values`
ListAdapter CreateValuesAdapter(InternalValueList&& values, IteratorKind iteratorKind) // NOLINT(readability-function-cognitive-complexity): score 29, kept whole (task 0600)
{
    // The items are shared by every copy of the list, as a Python list is shared by its
    // names: an append() through one is seen through all, and `a is sameas b` holds
    class Adapter : public IndexedListAccessorImpl<Adapter>
    {
    public:
        Adapter(InternalValueList&& values, IteratorKind iteratorKind)
            : m_values(std::move(values))
            , m_isSet(iteratorKind == IteratorKind::Set)
        {
            SetTraversable();
            SetIteratorKind(iteratorKind);
        }

        // A set's slots that its methods erased stay until a read here, which closes them up (docs/tasks/0587)
        [[nodiscard]] InternalValueList& Values() const
        {
            auto& values = m_values.Get();
            if (auto* index = m_values.PeekSetIndex())
            {
                index->Compact(values);
            }
            return values;
        }
        [[nodiscard]] size_t GetItemsCountImpl() const
        {
            const auto& values = m_values.Get();
            auto* index = m_values.PeekSetIndex();
            return index ? index->LiveCount(values) : values.size();
        }
        // A set's walk fails at its next step once the set's size changed, as Python's does (docs/tasks/0561);
        // `startSize` is the set's size when the walk began
        void CheckStep(size_t startSize) const
        {
            if (m_isSet && GetItemsCountImpl() != startSize)
            {
                throw TemplateRuntimeError("Set changed size during iteration");
            }
        }
        [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override
        {
            // A list can shrink while it is iterated (pop() in a loop body)
            const auto& values = Values();
            if (idx < 0 || static_cast<size_t>(idx) >= values.size())
            {
                return std::optional<InternalValue>();
            }
            return values[static_cast<size_t>(idx)];
        }
        [[nodiscard]] InternalValue GetCurrentItem(int64_t idx) const
        {
            const auto& values = Values();
            if (idx < 0 || static_cast<size_t>(idx) >= values.size())
            {
                return InternalValue();
            }
            return values[static_cast<size_t>(idx)];
        }
        [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
        [[nodiscard]] const void* GetIdentity() const override { return &m_values.Get(); }
        [[nodiscard]] InternalValueList* GetMutableItems() const override { return &Values(); }
        [[nodiscard]] bool ItemsCharged() const override { return m_values.IsCharged(); }
        // Made by the first lookup, so that a set nothing looks up (a temporary) has none (docs/tasks/0593)
        [[nodiscard]] SetIndex* GetSetIndex() const override
        {
            return m_isSet ? &m_values.EnsureSetIndex([] { return MakeSetIndex(); }) : nullptr;
        }
        [[nodiscard]] InternalValueList* GetSetSlots() const override { return m_isSet ? &m_values.Get() : nullptr; }
        [[nodiscard]] bool OwnsMutableItemsAlone() const override { return m_values.IsUnique(); }
        // Without closing up a set's erased slots, as GetMutableItems would
        [[nodiscard]] bool HasLiveSize() const override { return true; }
        [[nodiscard]] bool HasMutableItems() const override { return true; }
        [[nodiscard]] GenericList CreateGenericList() const override
        {
            // In a template module's call, its items that are the module's data read what the
            // call left them (CallExports, docs/tasks/0332)
            if (auto* call = RunningModuleCall())
            {
                // A copy that shares the items, as the GenericList below holds
                return ExportCallList(*call, nullptr, InternalValue(ListAdapter(MakeRef<Adapter>(*this))));
            }
            return GenericList(MakeHostCopy<IListItemAccessor>(*this));
        }
        void Traverse(const TraverseFn& fn) const override
        {
            if (OwnsMutableItemsAlone())
            {
                // A set's erased slots hold nothing
                for (const auto& item : m_values.Get())
                {
                    TraverseValue(item, fn);
                }
            }
        }
        void Clear() const noexcept override
        {
            if (OwnsMutableItemsAlone())
            {
                m_values.Get().clear();
                if (auto* index = m_values.PeekSetIndex())
                {
                    index->Reset();
                }
            }
        }

    private:
        BySharedMutable<InternalValueList> m_values;
        // Whether the list is a set, whose index (made by the first lookup) is kept with the items, shared by the copies
        // of the adapter as the items are
        bool m_isSet;
    };

    // Not MakeRef, which GCC put out of line when the dict walk's step changed (docs/tasks/0673): the tuple a template
    // makes pays a call for it
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): owned by the intrusive pointer from here on
    return ListAdapter(IntrusivePtr<Adapter>(new Adapter(std::move(values), iteratorKind)));
}

// The view dict.keys(), values() or items() returns: it keeps its dict (docs/tasks/0496) and reads
// it live, as Python's does (0523), so that a view taken before a change sees the change. A walk
// (DictViewEnumerator) reads the dict live too and, as Python's, fails at the next step once the
// dict's size changed; a dict can lose and gain entries while it is walked, so the walk holds the
// token of its entry rather than a position in the dict
class DictView final : public IListAccessor
{
public:
    DictView(InternalValue mapping, IteratorKind kind)
        : m_mapping(std::move(mapping))
    {
        SetTraversable();
        SetIteratorKind(kind);
    }

    // The entries now, in the dict's order; a keys view reads no values
    [[nodiscard]] std::vector<KeyValuePair> Entries() const
    {
        const auto map = AsMap(m_mapping);
        if (!map)
        {
            return {};
        }
        if (GetIteratorKind() != IteratorKind::DictKeys)
        {
            return map->GetEntries();
        }
        // Sized up front, not appended: a second caller of the pair vector's append outlined it from every GetEntries
        auto keys = map->GetKeyValues();
        std::vector<KeyValuePair> result(keys.size());
        for (size_t idx = 0; idx < keys.size(); ++idx)
        {
            result[idx].key = std::move(keys[idx]);
        }
        return result;
    }
    // The items now, in the dict's order
    [[nodiscard]] InternalValueList Items() const
    {
        const auto map = AsMap(m_mapping);
        if (!map)
        {
            return InternalValueList();
        }
        const auto kind = GetIteratorKind();
        if (kind == IteratorKind::DictKeys)
        {
            return map->GetKeyValues();
        }
        InternalValueList result;
        auto entries = map->GetEntries();
        result.reserve(entries.size());
        for (auto& entry : entries)
        {
            result.push_back(Item(std::move(entry.key), std::move(entry.value)));
        }
        return result;
    }
    // The item of the entry key: value, as the view's kind makes it
    [[nodiscard]] InternalValue Item(InternalValue key, InternalValue value) const
    {
        switch (GetIteratorKind())
        {
        case IteratorKind::DictKeys:
            return key;
        case IteratorKind::DictValues:
            return value;
        default:
            return ListAdapter::CreateAdapter(InternalValueList{ std::move(key), std::move(value) }).MarkAsTuple();
        }
    }
    [[nodiscard]] size_t LiveSize() const
    {
        const auto map = AsMap(m_mapping);
        return map ? map->GetSize() : 0;
    }
    // The dict the template owns that the view reads, or null for a host mapping
    [[nodiscard]] const TemplateDict* OwnDict() const
    {
        const auto map = AsMap(m_mapping);
        return map ? map->GetMutableItems() : nullptr;
    }

    [[nodiscard]] std::optional<size_t> GetSize() const override
    {
        // A host mapping's size that it cannot calculate (IMapItemAccessor::GetSize) is none to the loop either
        const auto size = LiveSize();
        return size == std::numeric_limits<size_t>::max() ? std::optional<size_t>() : size;
    }
    [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override
    {
        // Not a sequence in Python: only the engine's own reads (first, last) index it. A dict the template owns is
        // walked to the entry from its nearer end, without the items being made
        if (const auto map = AsMap(m_mapping); map && idx >= 0)
        {
            if (const auto* dict = map->GetMutableItems())
            {
                const auto& entries = dict->Items();
                const auto pos = static_cast<size_t>(idx);
                if (pos >= entries.size())
                {
                    return std::optional<InternalValue>();
                }
                const auto at = pos < entries.size() / 2 ? std::next(entries.begin(), static_cast<std::ptrdiff_t>(idx)) : std::prev(entries.end(), static_cast<std::ptrdiff_t>(entries.size() - pos));
                return Item(dict->KeyOf(at->first), at->second);
            }
        }
        auto items = Items();
        if (idx < 0 || static_cast<size_t>(idx) >= items.size())
        {
            return std::optional<InternalValue>();
        }
        return std::move(items[static_cast<size_t>(idx)]);
    }
    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override;
    [[nodiscard]] GenericList CreateGenericList() const override
    {
        // The host gets the items as they are now, a list of the view's kind
        return CreateValuesAdapter(Items(), GetIteratorKind()).Ref().CreateGenericList();
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
    [[nodiscard]] bool HasLiveSize() const override { return true; }
    [[nodiscard]] const InternalValue* GetViewMapping() const override { return &m_mapping; }
    void Traverse(const TraverseFn& fn) const override { TraverseValue(m_mapping, fn); }

private:
    InternalValue m_mapping;
};

// A walk of a DictView. Over a dict the template owns it reads the dict live, as Python's dict iterator does
// (docs/tasks/0538): each step finds the entry it stopped at again by its token and goes on from it, so a value
// changed under a key, and a key added while it walks, are seen. Python fails a step once the dict's size changed,
// and once it finds an entry after it has given as many as the dict had when the walk started (keys replaced); an
// entry it stopped at that was erased (or erased and added again) leaves no position to go on from, and fails the
// same way. A host mapping cannot change during a render (a template that changes it changes a copy it makes): its
// items are read when the walk starts
class DictViewEnumerator final : public IListAccessorEnumerator
{
public:
    explicit DictViewEnumerator(const DictView* view)
        : m_view(view)
    {
    }

    void Reset() override
    {
        m_pos = InvalidPos;
        m_current = InternalValue();
    }
    bool MoveNext() override
    {
        return Step([this](InternalValue key, InternalValue value) { m_current = m_view->Item(std::move(key), std::move(value)); });
    }
    [[nodiscard]] bool YieldsPairs() const override
    {
        if (!m_view)
        {
            return false;
        }
        return m_view->GetIteratorKind() == IteratorKind::DictItems;
    }
    PairStep MoveNextPair(InternalValue& first, InternalValue& second) override
    {
        const bool hasNext = Step(PairEmit{ first, second });
        return hasNext ? PairStep::Pair : PairStep::End;
    }
    [[nodiscard]] InternalValue GetCurrent() const override { return m_current; }
    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> Clone() const override
    {
        return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<DictViewEnumerator>{}, *this);
    }
    std::optional<ListAccessorEnumeratorPtr> Transfer() override
    {
        auto result = std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<DictViewEnumerator>{}, std::move(*this));
        m_view = nullptr;
        m_pos = InvalidPos;
        return result;
    }
    bool Rebind(const IListAccessor* list) override
    {
        // Another view, or none: the items of the last walk go, their buffers stay. DictView is final and made only
        // by CreateDictView, so typeid tells it for a few instructions where dynamic_cast walked the hierarchy
        // (docs/tasks/0578)
        if (list && typeid(*list) != typeid(DictView))
        {
            return false;
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): typeid above says list is a DictView
        m_view = static_cast<const DictView*>(list);
        m_pos = InvalidPos;
        m_entries.clear();
        m_token.clear();
        m_current = InternalValue();
        return true;
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const DictViewEnumerator*>(&other);
        return val != nullptr && val->m_view == m_view && val->m_pos == m_pos;
    }

private:
    static constexpr size_t InvalidPos = std::numeric_limits<size_t>::max();
    // The size a host mapping reports when it cannot calculate it (GenericMap::GetSize)
    static constexpr size_t NoSize = std::numeric_limits<size_t>::max();

    // The entry's address, kept as a number: it tells whether the entry found by the token is the one the walk
    // stopped at, and is never used to reach an entry
    static std::uintptr_t NodeId(const InternalDict::value_type& entry) noexcept { return reinterpret_cast<std::uintptr_t>(&entry); } // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast)

    // MoveNextPair's: runs once per entry, and GCC kept a lambda out of line or not as the rest of the file changed
    struct PairEmit
    {
        InternalValue& first;
        InternalValue& second;

        JINJA2CPP_HOT_INLINE void operator()(InternalValue key, InternalValue value) const
        {
            first = std::move(key);
            second = std::move(value);
        }
    };

    // Moves to the next entry and hands its key and value to `emit`, which makes the walk's item of them (MoveNext) or
    // gives them as they are (MoveNextPair); false at the end
    template<typename Emit>
    bool Step(const Emit& emit)
    {
        if (!m_view)
        {
            return false;
        }
        const auto* dict = m_view->OwnDict();
        if (m_pos == InvalidPos)
        {
            m_startSize = m_view->LiveSize();
            m_pos = 0;
            m_done = false;
            m_live = dict != nullptr;
            if (!dict)
            {
                m_entries = m_view->Entries();
                return TakeEntry(emit);
            }
            return Take(*dict, dict->Items().begin(), emit);
        }
        if (m_done)
        {
            return false;
        }
        // A host mapping may report its size as not calculable, which then tells nothing (GoLive)
        if (m_startSize != NoSize && m_view->LiveSize() != m_startSize)
        {
            throw TemplateRuntimeError("dictionary changed size during iteration");
        }
        if (!m_live)
        {
            // A walk over a host mapping reads the entries it took at the start while the template has not written
            // to it; a template that writes to it writes to a copy the mapping adopts (docs/tasks/0049), which the
            // walk then goes on over live from the entry it stands at, found again by its key (docs/tasks/0688)
            if (!dict)
            {
                ++m_pos;
                return TakeEntry(emit);
            }
            return GoLive(*dict, emit);
        }
        if (!dict)
        {
            // A template's dict the view no longer reads (a frozen cell): nothing more to give
            m_current = InternalValue();
            m_done = true;
            return false;
        }
        const auto& entries = dict->Items();
        const auto at = entries.find(m_token);
        // The address alone cannot tell: an entry erased and added again can take the address it had (docs/tasks/0553)
        if (at == entries.end() || NodeId(*at) != m_node || (dict->EraseEpoch() != m_epoch && dict->AddedEpoch(at) > m_epoch))
        {
            throw TemplateRuntimeError("dictionary keys changed during iteration");
        }
        ++m_pos;
        return Take(*dict, std::next(at), emit);
    }

    // Stops at the host entry m_pos, or ends the walk after the last one.
    template<typename Emit>
    bool TakeEntry(const Emit& emit)
    {
        if (m_pos >= m_entries.size())
        {
            m_current = InternalValue();
            m_done = true;
            return false;
        }
        auto& entry = m_entries[m_pos];
        // The key stays, for GoLive
        emit(entry.key, std::move(entry.value));
        return true;
    }

    // Goes on over `dict`, the copy of the host's mapping the template made, after the entry the walk stands at
    template<typename Emit>
    bool GoLive(const TemplateDict& dict, const Emit& emit)
    {
        // A host mapping that did not tell its size had as many entries as the walk took: the copy has as many unless
        // the template changed its size
        if (m_startSize == NoSize)
        {
            m_startSize = m_entries.size();
            if (m_view->LiveSize() != m_startSize)
            {
                throw TemplateRuntimeError("dictionary changed size during iteration");
            }
        }
        const auto token = m_pos < m_entries.size() ? MakeDictKey(m_entries[m_pos].key) : std::nullopt;
        const auto& entries = dict.Items();
        const auto at = token ? entries.find(*token) : entries.end();
        // The copy's own entries were all added before its first erase (TemplateDict::AddedEpoch): one added since is the
        // key erased and added again, which Python's walk fails on as it does on a key replaced (docs/tasks/0553)
        if (at == entries.end() || dict.AddedEpoch(at) != 0)
        {
            throw TemplateRuntimeError("dictionary keys changed during iteration");
        }
        m_live = true;
        m_entries.clear();
        ++m_pos;
        return Take(dict, std::next(at), emit);
    }

    // Stops at `at`, or ends the walk at the end of the dict. Python gives at most as many entries as the dict had
    // when the walk started, and fails when it finds one more (a key replaced by another)
    template<typename Emit>
    bool Take(const TemplateDict& dict, InternalDict::const_iterator at, const Emit& emit)
    {
        if (at == dict.Items().end())
        {
            m_current = InternalValue();
            m_done = true;
            return false;
        }
        if (m_pos >= m_startSize)
        {
            throw TemplateRuntimeError("dictionary keys changed during iteration");
        }
        m_token = at->first;
        m_node = NodeId(*at);
        m_epoch = dict.EraseEpoch();
        emit(dict.KeyOf(at->first), at->second);
        return true;
    }

    const DictView* m_view;
    // A host mapping's entries, read when the walk started; each item is made when the walk reaches it
    std::vector<KeyValuePair> m_entries;
    // The entry of a template's dict the walk stopped at: its token, its address, the dict's erase epoch then
    // (docs/tasks/0553) and its item
    std::string m_token;
    std::uintptr_t m_node = 0;
    std::uint64_t m_epoch = 0;
    InternalValue m_current;
    size_t m_startSize = 0;
    // The number of entries given before the current one
    size_t m_pos = InvalidPos;
    bool m_live = false;
    bool m_done = false;
};

std::optional<ListAccessorEnumeratorPtr> DictView::CreateListAccessorEnumerator() const
{
    return ListAccessorEnumeratorPtr(types::in_place_type_t<DictViewEnumerator>{}, DictViewEnumerator(this));
}

// What the `items` filter gives: the pairs of a mapping as they were when the filter ran. A loop over two names takes each
// key and value as they are (docs/tasks/0722); the first read of anything else turns the pairs into a list of tuples, which
// this list then stands for. As the other filters' results, it can be read again (docs/tasks/0101)
class ItemsList final : public IndexedListAccessorImpl<ItemsList>
{
public:
    class PairEnumerator final : public Enumerator
    {
    public:
        explicit PairEnumerator(const ItemsList* list)
            : Enumerator(list)
        {
        }

        [[nodiscard]] bool YieldsPairs() const override { return true; }
        PairStep MoveNextPair(InternalValue& first, InternalValue& second) override
        {
            if (!MoveNext())
            {
                return PairStep::End;
            }
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): the enumerator is made for an ItemsList
            const auto& list = *static_cast<const ItemsList*>(m_list);
            if (list.m_tuples)
            {
                // The loop's body read the list as something else meanwhile
                first = list.GetItem(static_cast<int64_t>(m_curItem)).value_or(InternalValue());
                return PairStep::Item;
            }
            const auto& pair = list.m_pairs[m_curItem];
            first = pair.key;
            second = pair.value;
            return PairStep::Pair;
        }
    };

    explicit ItemsList(std::vector<KeyValuePair>&& pairs)
        : m_pairs(std::move(pairs))
        , m_isCharged(RenderMemoryCounted())
    {
        SetTraversable();
        SetIteratorKind(IteratorKind::ItemsGenerator);
        if (m_isCharged)
        {
            ChargeRenderMemory(Bytes());
        }
    }
    ItemsList(const ItemsList&) = delete;
    ItemsList(ItemsList&&) = delete;
    ItemsList& operator=(const ItemsList&) = delete;
    ItemsList& operator=(ItemsList&&) = delete;
    ~ItemsList() override { DropPairs(); }

    [[nodiscard]] size_t GetItemsCountImpl() const { return m_tuples ? m_tuples->GetSize().value_or(0) : m_pairs.size(); }
    [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override { return Tuples().GetItem(idx); }
    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override
    {
        return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<PairEnumerator>{}, this);
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
    [[nodiscard]] const void* GetIdentity() const override { return Tuples().GetIdentity(); }
    [[nodiscard]] InternalValueList* GetMutableItems() const override { return Tuples().GetMutableItems(); }
    [[nodiscard]] bool HasMutableItems() const override { return true; }
    [[nodiscard]] bool HasLiveSize() const override { return true; }
    [[nodiscard]] bool ItemsCharged() const override { return Tuples().ItemsCharged(); }
    [[nodiscard]] bool OwnsMutableItemsAlone() const override { return !m_tuples || m_tuples->OwnsMutableItemsAlone(); }
    [[nodiscard]] GenericList CreateGenericList() const override { return Tuples().CreateGenericList(); }
    void Traverse(const TraverseFn& fn) const override
    {
        for (const auto& pair : m_pairs)
        {
            TraverseValue(pair.key, fn);
            TraverseValue(pair.value, fn);
        }
        if (m_tuples)
        {
            fn(m_tuples.get());
        }
    }
    void Clear() const noexcept override
    {
        DropPairs();
        const auto tuples = std::exchange(m_tuples, nullptr);
    }

private:
    [[nodiscard]] std::uint64_t Bytes() const noexcept { return std::uint64_t{ m_pairs.capacity() } * sizeof(KeyValuePair); }
    void DropPairs() const noexcept
    {
        if (m_isCharged)
        {
            ReleaseRenderMemory(Bytes());
            m_isCharged = false;
        }
        // Emptied first: what goes with the pairs may lead back here
        const auto pairs = std::exchange(m_pairs, std::vector<KeyValuePair>());
    }
    // The list of tuples, made by the first read that needs one
    JINJA2CPP_NOINLINE const IListAccessor& Tuples() const
    {
        if (!m_tuples)
        {
            InternalValueList tuples;
            tuples.reserve(m_pairs.size());
            for (const auto& [key, value] : m_pairs)
            {
                tuples.emplace_back(ListAdapter::CreateAdapter(InternalValueList{ key, value }).MarkAsTuple());
            }
            const auto list = CreateValuesAdapter(std::move(tuples), IteratorKind::ItemsGenerator);
            m_tuples = IntrusivePtr<const IListAccessor>(list.GetAccessor());
            DropPairs();
        }
        return *m_tuples;
    }

    // The pairs, until `m_tuples` is made of them
    mutable std::vector<KeyValuePair> m_pairs;
    mutable IntrusivePtr<const IListAccessor> m_tuples;
    // Whether a budget counted the pairs' storage (docs/tasks/0483)
    mutable bool m_isCharged;
};
} // namespace

ListAdapter ListAdapter::CreateAdapter(InternalValueList&& values)
{
    return CreateValuesAdapter(std::move(values), IteratorKind::None);
}

ListAdapter ListAdapter::CreateIterator(InternalValueList&& values, IteratorKind kind)
{
    return CreateValuesAdapter(std::move(values), kind);
}

ListAdapter ListAdapter::CreateItems(std::vector<KeyValuePair>&& pairs)
{
    return ListAdapter(MakeRef<ItemsList>(std::move(pairs)));
}

ListAdapter ListAdapter::CreateDictView(InternalValue mapping, IteratorKind kind)
{
    return ListAdapter(MakeRef<DictView>(std::move(mapping), kind));
}

InternalValue IListAccessor::LifetimeAnchor(const InternalValue& self) const
{
    return self;
}

InternalValue IMapAccessor::LifetimeAnchor(const InternalValue& self) const
{
    return self;
}

// A host's tuple (GenericList::IsTuple) is one in the render too: it prints as (1, 2) and has a tuple's methods (docs/tasks/0610)
ListAdapter ListAdapter::CreateAdapter(const GenericList& values)
{
    ListAdapter result(MakeRef<GenericListAdapter<ByRef>>(values));
    if (values.IsTuple())
    {
        result.MarkAsTuple();
    }
    return result;
}

ListAdapter ListAdapter::CreateAdapter(const ValuesList& values)
{
    return ListAdapter(MakeRef<OwnedAdapter<ValuesListAdapter<ByRef>>>(values));
}

ListAdapter ListAdapter::CreateAdapter(GenericList&& values)
{
    const bool isTuple = values.IsTuple();
    ListAdapter result(MakeRef<GenericListAdapter<BySharedVal>>(std::move(values)));
    if (isTuple)
    {
        result.MarkAsTuple();
    }
    return result;
}

ListAdapter ListAdapter::CreateAdapter(ValuesList&& values)
{
    return ListAdapter(MakeRef<OwnedAdapter<ValuesListAdapter<BySharedVal>>>(std::move(values)));
}

ListAdapter ListAdapter::CreateAdapter(std::function<std::optional<InternalValue>()> fn)
{
    using GenFn = std::function<std::optional<InternalValue>()>;

    class Adapter : public IListAccessor
    {
    public:
        class Enumerator : public IListAccessorEnumerator
        {
        public:
            explicit Enumerator(const GenFn* fn)
                : m_fn(fn)
            {
                if (!fn)
                {
                    throw TemplateRuntimeError("List enumerator couldn't be created without element accessor function!");
                }
            }

            Enumerator(const Enumerator& other)
                : m_fn(other.m_fn)
                , m_current(other.m_current)
                , m_isFinished(other.m_isFinished)
            {}

            Enumerator(Enumerator&& other) noexcept
                : m_fn(other.m_fn)
                , m_current(std::move(other.m_current))
                , m_isFinished(other.m_isFinished)
            {}

            ~Enumerator() override = default;
            Enumerator& operator=(const Enumerator&) = delete;
            Enumerator& operator=(Enumerator&&) = delete;

            void Reset() override {}

            bool MoveNext() override
            {
                if (m_isFinished)
                {
                    return false;
                }

                auto res = (*m_fn)();
                if (!res)
                {
                    return false;
                }

                m_current = *res;

                return true;
            }

            [[nodiscard]] InternalValue GetCurrent() const override { return m_current; }

            [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> Clone() const override
            {
                return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<Enumerator>{}, *this);
            }

            std::optional<ListAccessorEnumeratorPtr> Transfer() override
            {
                return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<Enumerator>{}, std::move(*this));
            }

            [[nodiscard]] bool IsEqual(const IComparable& other) const override
            {
                const auto* val = dynamic_cast<const Enumerator*>(&other);
                if (!val)
                {
                    return false;
                }
                if (m_isFinished != val->m_isFinished)
                {
                    return false;
                }
                if (m_current != val->m_current)
                {
                    return false;
                }
                // TODO: compare fn?
                if (m_fn != val->m_fn)
                {
                    return false;
                }
                return true;
            }

        protected:
            const GenFn* m_fn{};
            InternalValue m_current;
            bool m_isFinished = false;
        };

        explicit Adapter(std::function<std::optional<InternalValue>()>&& fn)
            : m_fn(std::move(fn))
        {
            SetClonesOnCopy();
        }

        [[nodiscard]] std::optional<size_t> GetSize() const override { return std::optional<size_t>(); }
        [[nodiscard]] std::optional<InternalValue> GetItem(int64_t /*idx*/) const override { return std::optional<InternalValue>(); }
        [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
        [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override { return ListAccessorEnumeratorPtr(types::in_place_type_t<Enumerator>{}, Enumerator(&m_fn)); }

        [[nodiscard]] GenericList CreateGenericList() const override
        {
            return GenericList(); //  return GenericList([adapter = *this]() -> const ListItemAccessor* {return &adapter; });
        }
        // The generator function carries the iteration state: each copy of the list value
        // gets its own (SetClonesOnCopy), as each copy of the old std::function-held accessor did
        [[nodiscard]] IntrusivePtr<const IListAccessor> Clone() const override { return MakeRef<Adapter>(*this); }

    private:
        std::function<std::optional<InternalValue>()> m_fn;
    };

    return ListAdapter(MakeRef<Adapter>(std::move(fn)));
}

ListAdapter ListAdapter::CreateGenerator(InternalValue held, std::function<bool()> next, std::function<InternalValue(const InternalValue& held)> current)
{
    class Adapter final : public IListAccessor
    {
    public:
        class Enumerator final : public IListAccessorEnumerator
        {
        public:
            // The list outlives its enumerators, as the generic generator's does
            explicit Enumerator(const Adapter* list) noexcept
                : m_list(list)
            {
            }
            Enumerator(const Enumerator&) = default;
            Enumerator(Enumerator&&) noexcept = default;
            Enumerator& operator=(const Enumerator&) = delete;
            Enumerator& operator=(Enumerator&&) = delete;
            ~Enumerator() override = default;

            void Reset() override {}
            bool MoveNext() override { return m_list->m_next(); }
            // Made at each read rather than kept here, where the collector would not see what it holds
            [[nodiscard]] InternalValue GetCurrent() const override { return m_list->m_current(m_list->m_held); }
            [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> Clone() const override
            {
                return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<Enumerator>{}, *this);
            }
            std::optional<ListAccessorEnumeratorPtr> Transfer() override
            {
                return std::make_optional<ListAccessorEnumeratorPtr>(types::in_place_type_t<Enumerator>{}, std::move(*this));
            }
            [[nodiscard]] bool IsEqual(const IComparable& other) const override
            {
                const auto* val = dynamic_cast<const Enumerator*>(&other);
                if (!val)
                {
                    return false;
                }
                return m_list == val->m_list;
            }

        private:
            const Adapter* m_list;
        };

        Adapter(InternalValue&& held, std::function<bool()>&& next, std::function<InternalValue(const InternalValue&)>&& current)
            : m_held(std::move(held))
            , m_next(std::move(next))
            , m_current(std::move(current))
        {
            SetTraversable();
        }

        [[nodiscard]] std::optional<size_t> GetSize() const override { return std::nullopt; }
        [[nodiscard]] std::optional<InternalValue> GetItem(int64_t /*idx*/) const override { return std::nullopt; }
        [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
        [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override
        {
            return ListAccessorEnumeratorPtr(types::in_place_type_t<Enumerator>{}, Enumerator(this));
        }
        [[nodiscard]] GenericList CreateGenericList() const override { return GenericList(); }
        void Traverse(const TraverseFn& fn) const override { TraverseValue(m_held, fn); }

    private:
        InternalValue m_held;
        std::function<bool()> m_next;
        std::function<InternalValue(const InternalValue&)> m_current;
    };

    return ListAdapter(MakeRef<Adapter>(std::move(held), std::move(next), std::move(current)));
}

ListAdapter ListAdapter::CreateAdapter(size_t listSize, std::function<InternalValue(size_t idx)> fn)
{
    using GenFn = std::function<InternalValue(size_t idx)>;

    class Adapter final : public IndexedListAccessorImpl<Adapter>
    {
    public:
        explicit Adapter(size_t listSize, GenFn&& fn)
            : m_listSize(listSize)
            , m_fn(std::move(fn))
        {
        }

        [[nodiscard]] size_t GetItemsCountImpl() const { return m_listSize; }
        [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override { return m_fn(static_cast<size_t>(idx)); }
        [[nodiscard]] InternalValue GetCurrentItem(int64_t idx) const { return m_fn(static_cast<size_t>(idx)); }
        [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
        [[nodiscard]] GenericList CreateGenericList() const override
        {
            return GenericList(std::make_shared<const std::decay_t<decltype(*this)>>(*this));
        }

    private:
        size_t m_listSize;
        GenFn m_fn;
    };

    return ListAdapter(MakeRef<Adapter>(listSize, std::move(fn)));
}

ListAdapter ListAdapter::CreateRange(int64_t start, int64_t stop, int64_t step)
{
    class Adapter final : public IndexedListAccessorImpl<Adapter>
    {
    public:
        explicit Adapter(RangeInfo info)
            : m_info(info)
        {
            SetRange();
            // Unsigned arithmetic: stop - start overflows int64_t for the widest ranges
            auto distance = [](int64_t from, int64_t to) { return static_cast<uint64_t>(to) - static_cast<uint64_t>(from); };
            if (info.step > 0 && info.start < info.stop)
            {
                m_size = ((distance(info.start, info.stop) - 1) / static_cast<uint64_t>(info.step)) + 1;
            }
            else if (info.step < 0 && info.start > info.stop)
            {
                m_size = ((distance(info.stop, info.start) - 1) / (0 - static_cast<uint64_t>(info.step))) + 1;
            }
            // Python raises OverflowError for len() of such a range; lengths here are int64_t
            if (m_size > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))
            {
                throw TemplateRuntimeError("range() has more items than fit in a 64-bit integer");
            }
        }

        [[nodiscard]] size_t GetItemsCountImpl() const { return static_cast<size_t>(m_size); }
        [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override { return GetCurrentItem(idx); }
        [[nodiscard]] InternalValue GetCurrentItem(int64_t idx) const
        {
            auto value = static_cast<uint64_t>(m_info.start) + (static_cast<uint64_t>(m_info.step) * static_cast<uint64_t>(idx));
            return InternalValue(static_cast<int64_t>(value));
        }
        [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
        [[nodiscard]] const RangeInfo* GetRangeInfo() const override { return &m_info; }
        [[nodiscard]] GenericList CreateGenericList() const override
        {
            return GenericList(std::make_shared<const std::decay_t<decltype(*this)>>(*this));
        }

    private:
        RangeInfo m_info;
        uint64_t m_size = 0;
    };

    return ListAdapter(MakeRef<Adapter>(RangeInfo{ start, stop, step }));
}

InternalValueList ListRef::ToValueList() const
{
    InternalValueList result;
    if (!m_accessor)
    {
        return result;
    }
    const auto size = m_accessor->GetSize();
    if (size)
    {
        ReserveHint(result, *size);
    }
    // A generator tells no size up front: held to the cap as it grows. One visitor, so that
    // push_back stays inline
    const bool checkGrowth = !size;
    m_accessor->ForEach([&result, checkGrowth](InternalValue&& item) {
        if (checkGrowth)
        {
            CheckSequenceSize(result.size() + 1, "a list");
        }
        result.push_back(std::move(item));
        return true;
    });
    return result;
}

void ListRef::ForEach(IListAccessor::ItemVisitor fn) const
{
    if (m_accessor)
    {
        m_accessor->ForEach(fn);
    }
}

void ListAdapter::Clone()
{
    if (!m_accessor)
    {
        return;
    }
    if (auto clone = m_accessor->Clone())
    {
        m_accessor = clone.get();
        m_owner = std::move(clone);
    }
}

namespace
{
// A namedtuple's items, read through the list it was made from, and its field names
class NamedTupleAccessor final : public IListAccessor
{
public:
    NamedTupleAccessor(ListAdapter items, std::shared_ptr<const std::vector<std::string>> fieldNames)
        : m_items(std::move(items))
        , m_fieldNames(std::move(fieldNames))
    {
        SetTraversable();
        if (m_items.GetRangeInfo())
        {
            SetRange();
        }
    }

    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items.GetSize(); }
    [[nodiscard]] std::optional<InternalValue> GetItem(int64_t idx) const override { return Accessor()->GetItem(idx); }
    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const override { return m_items.GetEnumerator(); }
    void ForEach(ItemVisitor fn) const override { m_items.ForEach(fn); }
    [[nodiscard]] GenericList CreateGenericList() const override { return m_items.CreateGenericList(); }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_items.ShouldExtendLifetime(); }
    [[nodiscard]] const void* GetIdentity() const override { return m_items.GetIdentity(); }
    [[nodiscard]] const RangeInfo* GetRangeInfo() const override { return m_items.GetRangeInfo(); }
    [[nodiscard]] InternalValueList* GetMutableItems() const override { return m_items.GetMutableItems(); }
    [[nodiscard]] bool ItemsCharged() const override { return m_items.ItemsCharged(); }
    [[nodiscard]] const std::vector<std::string>* GetFieldNames() const override { return m_fieldNames.get(); }
    void Traverse(const TraverseFn& fn) const override
    {
        if (const auto* items = m_items.Ref().GetOwner())
        {
            fn(items);
        }
    }

private:
    [[nodiscard]] const IListAccessor* Accessor() const { return m_items.GetAccessor(); }

    ListAdapter m_items;
    std::shared_ptr<const std::vector<std::string>> m_fieldNames;
};
} // namespace

ListAdapter& ListAdapter::MarkAsNamedTuple(std::shared_ptr<const std::vector<std::string>> fieldNames)
{
    if (m_accessor)
    {
        *this = ListAdapter(MakeRef<NamedTupleAccessor>(std::move(*this), std::move(fieldNames)));
    }
    m_isTuple = true;
    return *this;
}

void IListAccessor::ForEach(ItemVisitor fn) const
{
    auto enumerator = CreateListAccessorEnumerator();
    if (!enumerator)
    {
        return;
    }
    while ((*enumerator)->MoveNext())
    {
        CountWork();
        if (!fn((*enumerator)->GetCurrent()))
        {
            return;
        }
    }
}

std::vector<KeyValuePair> IMapAccessor::GetItemEntries() const
{
    return GetEntries();
}

std::vector<KeyValuePair> IMapAccessor::GetEntries() const
{
    std::vector<KeyValuePair> result;
    auto keys = GetKeys();
    result.reserve(keys.size());
    for (auto& key : keys)
    {
        auto value = GetItem(key);
        result.push_back(KeyValuePair{ InternalValue(key), std::move(value) });
    }

    return result;
}

InternalValueList IMapAccessor::GetKeyValues() const
{
    InternalValueList result;
    auto keys = GetKeys();
    result.reserve(keys.size());
    for (auto& key : keys)
    {
        result.emplace_back(key);
    }

    return result;
}

std::optional<InternalValue> IMapAccessor::FindItem(const InternalValue& key) const
{
    if (IsStringValue(key))
    {
        const auto name = AsString(key);
        if (HasValue(name))
        {
            return GetItem(name);
        }
    }

    return std::nullopt;
}

template<template<typename> class Holder, bool canModify, typename Map = InternalValueMap>
class InternalValueMapAdapter : public MapAccessorImpl<InternalValueMapAdapter<Holder, canModify, Map>>
{
public:
    // Constrained: an unconstrained U&& would take a copy of a non-const adapter
    template<typename U, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, InternalValueMapAdapter>>>
    explicit InternalValueMapAdapter(U&& values)
        : m_values(std::forward<U>(values))
    {
        if constexpr (OwnsValues)
        {
            this->SetTraversable();
        }
    }

    // A copy (CreateGenericMap) copies values held ByVal: the adapter alone holds them
    void Traverse(const TraverseFn& fn) const override
    {
        if constexpr (OwnsValues)
        {
            for (const auto& entry : m_values.Get())
            {
                TraverseValue(entry.second, fn);
            }
        }
    }

    [[nodiscard]] size_t GetSize() const override { return m_values.Get().size(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return m_values.Get().count(name) != 0; }
    [[nodiscard]] InternalValue GetItem(const std::string& name) const override
    {
        auto& vals = m_values.Get();
        auto p = vals.find(name);
        if (p == vals.end())
        {
            return InternalValue();
        }

        return p->second;
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> result;

        for (const auto& [key, value] : m_values.Get())
        {
            result.push_back(key);
        }

        return result;
    }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const override
    {
        std::vector<KeyValuePair> result;
        result.reserve(m_values.Get().size());

        for (const auto& [key, value] : m_values.Get())
        {
            result.push_back(KeyValuePair{ InternalValue(key), value });
        }

        return result;
    }

    bool SetValue(std::string name, const InternalValue& val) const override
    {
        if constexpr (canModify)
        {
            m_values.Get()[name] = val;
            return true;
        }
        return false;
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_values.ShouldExtendLifetime(); }
    [[nodiscard]] GenericMap CreateGenericMap() const override
    {
        return GenericMap(std::make_shared<const std::decay_t<decltype(*this)>>(*this));
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        auto* val = dynamic_cast<const InternalValueMapAdapter*>(&other);
        if (!val)
        {
            return false;
        }
        return m_values == val->m_values;
    }
protected:
    static constexpr bool OwnsValues = std::is_same_v<Holder<Map>, ByVal<Map>>;

    // Mutable for SetValue, the one writer (IMapAccessor::SetValue)
    mutable Holder<Map> m_values;
};

namespace
{
// A tuple of the engine as the host reads it: the list CreateGenericList gives, marked as a tuple
// (IListItemAccessor::IsTuple). The items, the size and the identity are the list's
class TupleExportView final : public IListItemAccessor
{
public:
    explicit TupleExportView(GenericList items)
        : m_items(std::move(items))
    {
    }

    [[nodiscard]] const GenericList& Items() const noexcept { return m_items; }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return m_items.GetAccessor()->GetIndexer(); }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return m_items.GetAccessor()->CreateEnumerator(); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items.GetSize(); }
    [[nodiscard]] bool IsTuple() const override { return true; }
    [[nodiscard]] const void* GetIdentity() const override { return m_items.GetIdentity(); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const TupleExportView*>(&other);
        return view != nullptr && m_items.GetAccessor()->IsEqual(*view->m_items.GetAccessor());
    }

private:
    GenericList m_items;
};

// A tuple the host owns: the items by value, so nothing of it views the template or its params
class OwnedTupleList final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    class Enumerator : public IndexedEnumeratorImpl<Enumerator, OwnedTupleList, Value, IListEnumerator>
    {
    public:
        using BaseClass = IndexedEnumeratorImpl<Enumerator, OwnedTupleList, Value, IListEnumerator>;
        using BaseClass::BaseClass;

        [[nodiscard]] Value GetCurrent() const override
        {
            if (!this->m_list || this->m_curItem >= this->CurrentSize())
            {
                return Value();
            }
            return this->m_list->GetItemByIndex(static_cast<int64_t>(this->m_curItem));
        }
        [[nodiscard]] ListEnumeratorPtr Clone() const override
        {
            auto result = MakeEnumerator<Enumerator>(this->m_list);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): the enumerator was made as an Enumerator just above
            static_cast<Enumerator&>(*result).m_curItem = this->m_curItem;
            return result;
        }
        ListEnumeratorPtr Move() override
        {
            auto result = Clone();
            this->m_list = nullptr;
            this->m_curItem = BaseClass::InvalidIndex;
            this->m_maxItems = 0;
            return result;
        }
    };

    explicit OwnedTupleList(ValuesList items)
        : m_items(std::move(items))
    {
    }

    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items.size(); }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(this); }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        return idx < 0 || static_cast<size_t>(idx) >= m_items.size() ? Value() : m_items[static_cast<size_t>(idx)];
    }
    [[nodiscard]] bool IsTuple() const override { return true; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* list = dynamic_cast<const OwnedTupleList*>(&other);
        return list != nullptr && list->m_items == m_items;
    }

private:
    ValuesList m_items;
};

// A dict with keys that are not all strings, which the host owns (MakeOwnedKeyedMap)
class OwnedKeyedMap final : public IMapItemAccessor
{
public:
    OwnedKeyedMap(GenericMap snapshot, std::vector<std::pair<Value, Value>> items)
        : m_snapshot(std::move(snapshot))
        , m_items(std::move(items))
    {
    }

    [[nodiscard]] size_t GetSize() const override { return m_snapshot.GetAccessor()->GetSize(); }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override { return m_snapshot.GetAccessor()->Find(name); }
    [[nodiscard]] bool Contains(std::string_view name) const override { return m_snapshot.GetAccessor()->Contains(name); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return m_snapshot.GetAccessor()->HasValue(name); }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override { return m_snapshot.GetAccessor()->GetValueByName(name); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return m_snapshot.GetAccessor()->GetKeys(); }
    [[nodiscard]] std::vector<std::pair<Value, Value>> GetItems() const override { return m_items; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* map = dynamic_cast<const OwnedKeyedMap*>(&other);
        return map != nullptr && m_snapshot.GetAccessor()->IsEqual(*map->m_snapshot.GetAccessor());
    }

private:
    GenericMap m_snapshot;
    std::vector<std::pair<Value, Value>> m_items;
};
} // namespace

Value MakeOwnedTuple(ValuesList items)
{
    return Value(GenericList(std::make_shared<const OwnedTupleList>(std::move(items))));
}

Value MakeOwnedKeyedMap(ValuesMap snapshot, std::vector<std::pair<Value, Value>> items)
{
    return Value(GenericMap(std::make_shared<const OwnedKeyedMap>(CreateMapAdapter(std::move(snapshot)).CreateGenericMap(), std::move(items))));
}

namespace
{
// A dict view or set of the engine as the host reads it: the list CreateGenericList gives, marked with the view's
// Python type (IListItemAccessor::GetViewClass). The items, the size and the identity are the list's
class ViewExportView final : public IListItemAccessor
{
public:
    ViewExportView(GenericList items, const char* viewClass)
        : m_items(std::move(items))
        , m_viewClass(viewClass)
    {
    }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return m_items.GetAccessor()->GetIndexer(); }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return m_items.GetAccessor()->CreateEnumerator(); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items.GetSize(); }
    [[nodiscard]] const char* GetViewClass() const override { return m_viewClass; }
    [[nodiscard]] const void* GetIdentity() const override { return m_items.GetIdentity(); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const ViewExportView*>(&other);
        return view != nullptr && m_viewClass == view->m_viewClass && m_items.GetAccessor()->IsEqual(*view->m_items.GetAccessor());
    }

private:
    GenericList m_items;
    const char* m_viewClass;
};

// The public map of a template dict with keys that are not all strings: the string keyed copy
// (SharedDictAdapter::CreateSnapshot) for GetKeys and the lookups, and the entries under their own keys for
// GetItems. The identity is the dict's
class DictExportView final : public IMapItemAccessor
{
public:
    // `owner` holds the storage `identity` addresses, so that no other dict reuses the address while the view lives
    DictExportView(GenericMap snapshot, std::vector<std::pair<Value, Value>> items, IntrusivePtr<const IMapAccessor> owner, const void* identity)
        : m_snapshot(std::move(snapshot))
        , m_items(std::move(items))
        , m_owner(std::move(owner))
        , m_identity(identity)
        , m_token(CycleCollector::ExportToken())
    {
    }
    DictExportView(const DictExportView&) = delete;
    DictExportView(DictExportView&&) = delete;
    DictExportView& operator=(const DictExportView&) = delete;
    DictExportView& operator=(DictExportView&&) = delete;
    // The dict may hold itself, as the template's list a HostCopy shares (docs/tasks/0424)
    ~DictExportView() override
    {
        if (!CycleCollector::HasEnded(m_token))
        {
            return;
        }
        std::vector<ValueObjectPtr> roots;
        try
        {
            roots.emplace_back(m_owner);
        }
        catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): a cycle through the dict leaks
        {
        }
        m_owner = nullptr;
        CycleCollector::CollectExport(std::move(roots));
    }

    [[nodiscard]] size_t GetSize() const override { return m_snapshot.GetAccessor()->GetSize(); }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override { return m_snapshot.GetAccessor()->Find(name); }
    [[nodiscard]] bool Contains(std::string_view name) const override { return m_snapshot.GetAccessor()->Contains(name); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return m_snapshot.GetAccessor()->HasValue(name); }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override { return m_snapshot.GetAccessor()->GetValueByName(name); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return m_snapshot.GetAccessor()->GetKeys(); }
    [[nodiscard]] std::vector<std::pair<Value, Value>> GetItems() const override { return m_items; }
    [[nodiscard]] const void* GetIdentity() const override { return m_identity; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const DictExportView*>(&other);
        return view != nullptr && m_snapshot.GetAccessor()->IsEqual(*view->m_snapshot.GetAccessor());
    }

private:
    GenericMap m_snapshot;
    std::vector<std::pair<Value, Value>> m_items;
    IntrusivePtr<const IMapAccessor> m_owner;
    const void* m_identity;
    std::weak_ptr<const void> m_token;
};
} // namespace

// A dict the template owns (dict literals, kwargs, dict()): shared like a Python dict, and keyed
// like one (TemplateDict). A string key costs one lookup as in any other map
class SharedDictAdapter : public MapAccessorImpl<SharedDictAdapter>
{
public:
    explicit SharedDictAdapter(TemplateDict&& values)
        : m_values(std::move(values))
    {
        this->SetTraversable();
    }

    [[nodiscard]] size_t GetSize() const override { return m_values.Get().size(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return m_values.Get().FindString(name) != m_values.Get().end(); }
    [[nodiscard]] InternalValue GetItem(const std::string& name) const override
    {
        auto& vals = m_values.Get();
        auto p = vals.FindString(name);
        return p == vals.end() ? InternalValue() : p->second;
    }
    // The keys spelled as str(), so that a reader of the string keyed view never sees a token
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> result;
        auto& vals = m_values.Get();
        result.reserve(vals.size());
        for (const auto& [stored, value] : vals)
        {
            CountWork();
            result.push_back(DictKeyText(vals.KeyOf(stored)));
        }

        return result;
    }
    [[nodiscard]] InternalValueList GetKeyValues() const override
    {
        InternalValueList result;
        auto& vals = m_values.Get();
        result.reserve(vals.size());
        for (const auto& [stored, value] : vals)
        {
            CountWork();
            result.push_back(vals.KeyOf(stored));
        }

        return result;
    }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const override
    {
        std::vector<KeyValuePair> result;
        auto& vals = m_values.Get();
        result.reserve(vals.size());
        for (const auto& [stored, value] : vals)
        {
            CountWork();
            result.push_back(KeyValuePair{ vals.KeyOf(stored), value });
        }

        return result;
    }
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const override
    {
        auto& vals = m_values.Get();
        auto p = vals.Find(key);
        if (p == vals.end())
        {
            return std::nullopt;
        }
        return p->second;
    }

    bool SetValue(std::string name, const InternalValue& val) const override
    {
        m_values.Get().SetString(std::move(name), val);
        return true;
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_values.ShouldExtendLifetime(); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const SharedDictAdapter*>(&other);
        if (!val)
        {
            return false;
        }
        return m_values == val->m_values;
    }
    [[nodiscard]] const void* GetIdentity() const override { return &m_values.Get(); }
    [[nodiscard]] TemplateDict* GetMutableItems() const override { return &m_values.Get(); }
    [[nodiscard]] bool OwnsMutableItemsAlone() const override { return m_values.IsUnique(); }
    void Traverse(const TraverseFn& fn) const override
    {
        if (!OwnsMutableItemsAlone())
        {
            return;
        }
        const auto& vals = m_values.Get();
        for (const auto& entry : vals)
        {
            TraverseValue(entry.second, fn);
        }
        // A key that is not a string keeps its first spelling, a tuple that can hold a container
        vals.ForEachKeyValue([&fn](const InternalValue& key) { TraverseValue(key, fn); });
    }
    void Clear() const noexcept override
    {
        if (OwnsMutableItemsAlone())
        {
            m_values.Get().Clear();
        }
    }
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const override { return MapAttrPolicy::MethodsFirst; }
    [[nodiscard]] GenericMap CreateGenericMap() const override
    {
        if (auto snapshot = CreateSnapshot())
        {
            return std::move(*snapshot);
        }
        // As the template's list (ListAdapter::CreateAdapter)
        if (auto* call = RunningModuleCall())
        {
            return ExportCallMap(*call, nullptr, InternalValue(MapAdapter(MakeRef<SharedDictAdapter>(*this))));
        }
        return GenericMap(MakeHostCopy<IMapItemAccessor>(*this));
    }

protected:
    // The public map has string keys only (D13: docs/release-2.0.md, docs/tasks/0036). A dict
    // with a key that is not a string is handed over as a copy, not a live view, with the keys
    // spelled as str() does: {1: 'x', None: 'y'} has the keys "1" and "None". Keys that spell
    // alike ({1: 'x', '1': 'y'}) collapse, and the later value wins at the position of the first,
    // as Python's {str(k): v for k, v in d.items()} has it. A dict of string keys stays a live view
    [[nodiscard]] std::optional<GenericMap> CreateSnapshot() const
    {
        auto& vals = m_values.Get();
        if (!vals.HasKeyValues())
        {
            return std::nullopt;
        }
        // The copy converts the values, so a dict that holds itself recurses here: Python's
        // RecursionError where the stack runs out, never an overflow
        CheckStack();
        // GetItems gives the entries under their own keys, which the string keyed copy cannot hold
        ValuesMap snapshot;
        std::vector<std::pair<Value, Value>> items;
        items.reserve(vals.size());
        for (const auto& [stored, value] : vals)
        {
            auto key = vals.KeyOf(stored);
            auto exported = IntValue2Value(value);
            snapshot[DictKeyText(key)] = exported;
            items.emplace_back(IntValue2Value(key), std::move(exported));
        }
        return GenericMap(std::make_shared<const DictExportView>(CreateMapAdapter(std::move(snapshot)).CreateGenericMap(), std::move(items), IntrusivePtr<const IMapAccessor>(this), &vals));
    }

    // Mutable for SetValue, the one writer (IMapAccessor::SetValue)
    mutable BySharedMutable<TemplateDict> m_values;
};

// namespace(): shared like a dict, but an object with attributes rather than a dict to the
// template, so it exposes no dict methods
class NamespaceAdapter : public SharedDictAdapter
{
public:
    using SharedDictAdapter::SharedDictAdapter; // NOLINT(cppcoreguidelines-rvalue-reference-param-not-moved): inherited constructors (task 0600)

    // Its attributes are names: ns[1] is undefined, as in Python
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const override
    {
        return IsStringValue(key) ? SharedDictAdapter::FindItem(key) : std::nullopt;
    }
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const override { return MapAttrPolicy::KeysOnly; }
    [[nodiscard]] bool IsNamespace() const override { return true; }
    [[nodiscard]] const char* GetObjectClass() const override { return "Namespace"; }
    [[nodiscard]] GenericMap CreateGenericMap() const override
    {
        if (auto snapshot = CreateSnapshot())
        {
            return std::move(*snapshot);
        }
        // Its members that are the module's data read what the call left them, as a dict's do
        // (docs/tasks/0347)
        if (auto* call = RunningModuleCall())
        {
            return ExportCallMap(*call, nullptr, InternalValue(MapAdapter(MakeRef<NamespaceAdapter>(*this))));
        }
        return GenericMap(MakeHostCopy<IMapItemAccessor>(*this));
    }
};

// An object of a Python class whose attributes are kept as a map (cycler(), joiner(), `self`)
class ObjectMapAdapter : public InternalValueMapAdapter<ByVal, true>
{
public:
    ObjectMapAdapter(InternalValueMap&& values, const char* className, std::optional<InternalValue> reprArgument = {})
        : InternalValueMapAdapter(std::move(values))
        , m_className(className)
        , m_reprArgument(std::move(reprArgument))
    {
    }

    void Traverse(const TraverseFn& fn) const override
    {
        InternalValueMapAdapter::Traverse(fn);
        if (m_reprArgument)
        {
            TraverseValue(*m_reprArgument, fn);
        }
    }

    [[nodiscard]] const char* GetObjectClass() const override { return m_className; }
    [[nodiscard]] const InternalValue* GetReprArgument() const override { return m_reprArgument ? &*m_reprArgument : nullptr; }
    [[nodiscard]] const void* GetObjectItems() const override { return &m_values.Get(); }
    [[nodiscard]] const void* GetIdentity() const override { return m_identity ? m_identity.get() : IMapAccessor::GetIdentity(); }
    [[nodiscard]] GenericMap CreateGenericMap() const override
    {
        return GenericMap(std::make_shared<const std::decay_t<decltype(*this)>>(*this));
    }
    // Who the object is for `is` and ==, when not its map: one that copies of it rebuilt share (CreateObjectAdapter)
    void SetIdentity(std::shared_ptr<const void> identity) { m_identity = std::move(identity); }
    [[nodiscard]] const std::shared_ptr<const void>& ShareIdentity() const { return m_identity; }

private:
    const char* m_className;
    std::optional<InternalValue> m_reprArgument;
    std::shared_ptr<const void> m_identity;
};

// Python's mappingproxy (docs/tasks/0523): reads its dict live, as the view it came from does
class MappingProxyAdapter final : public IMapAccessor
{
public:
    explicit MappingProxyAdapter(InternalValue dict)
        : m_dict(std::move(dict))
    {
        SetTraversable();
    }

    [[nodiscard]] size_t GetSize() const override { return Dict().GetSize(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return Dict().HasValue(name); }
    [[nodiscard]] InternalValue GetItem(const std::string& name) const override { return Dict().GetValueByName(name); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        const auto* accessor = Dict().GetAccessor();
        return accessor ? accessor->GetKeys() : std::vector<std::string>();
    }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const override { return Dict().GetEntries(); }
    [[nodiscard]] std::vector<KeyValuePair> GetItemEntries() const override { return Dict().GetItemEntries(); }
    [[nodiscard]] InternalValueList GetKeyValues() const override { return Dict().GetKeyValues(); }
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const override { return Dict().FindItem(key); }
    [[nodiscard]] GenericMap CreateGenericMap() const override { return Dict().CreateGenericMap(); }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return false; }
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const override { return MapAttrPolicy::MethodsFirst; }
    [[nodiscard]] const InternalValue* GetProxiedMapping() const override { return &m_dict; }
    void Traverse(const TraverseFn& fn) const override { TraverseValue(m_dict, fn); }

private:
    [[nodiscard]] MapRef Dict() const
    {
        const auto map = AsMap(m_dict);
        return map ? *map : MapRef(nullptr, nullptr);
    }

    InternalValue m_dict;
};

MapAdapter CreateMappingProxy(InternalValue dict)
{
    return MapAdapter(MakeRef<MappingProxyAdapter>(std::move(dict)));
}

// Jinja2's TemplateModule: <TemplateModule 'name'> as repr, its template's output as str()
class ModuleMapAdapter final : public ObjectMapAdapter
{
public:
    ModuleMapAdapter(InternalValueMap&& values, InternalValue name, InternalValue output)
        : ObjectMapAdapter(std::move(values), "TemplateModule", std::move(name))
        , m_output(std::move(output))
    {
    }

    [[nodiscard]] const InternalValue* GetStrValue() const override { return &m_output; }
    [[nodiscard]] GenericMap CreateGenericMap() const override { return GenericMap(std::make_shared<const ModuleMapAdapter>(*this)); }

private:
    // A string, which holds no other value
    InternalValue m_output;
};

InternalValue Value2IntValue(const Value& val)
{
    return std::visit(visitors::InputValueConvertor(false, true), val.GetData());
}

// NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved): the convertor moves out of val.data()
InternalValue Value2IntValue(Value&& val)
{
    return std::visit(visitors::InputValueConvertor(true, false), val.GetData());
}

template<template<typename> class Holder>
class GenericMapAdapter : public MapAccessorImpl<GenericMapAdapter<Holder>>
{
public:
    // Constrained: an unconstrained U&& would take a copy of a non-const adapter
    template<typename U, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, GenericMapAdapter>>>
    explicit GenericMapAdapter(U&& values)
        : m_values(std::forward<U>(values))
        , m_node(JsonNodeOf(m_values.Get().GetAccessor()))
        , m_objectClass(m_node ? nullptr : LiveObjectClass(m_values.Get().GetObjectClass()))
        , m_receiver(MakeLiveObjectReceiver(m_objectClass, m_objectClass ? m_values.Get().GetAccessor()->GetIdentity() : nullptr))
    {
        // As OwnedAdapter
        this->SetTraversable();
    }
    void Traverse(const TraverseFn& fn) const override { m_link.TraverseFrozen(fn); }

    [[nodiscard]] size_t GetSize() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetSize();
        }
        return m_values.Get().GetSize();
    }
    [[nodiscard]] bool HasValue(const std::string& name) const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().HasValue(name);
        }
        return m_values.Get().HasValue(name);
    }
    // One lookup; an absent item reads as Undefined, and so does an empty Value unless the accessor
    // says an empty Value is a real null (JSON), which is None
    [[nodiscard]] InternalValue GetItem(const std::string& name) const override
    {
        if (JINJA2CPP_CELL_UNLIKELY(m_link.MayHaveCell()))
        {
            return CellOrHostItem(name);
        }
        if (JINJA2CPP_CELL_UNLIKELY(m_objectClass != nullptr))
        {
            return ObjectItem(name);
        }
        return HostItem(name);
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetKeys();
        }
        return m_values.Get().GetKeys();
    }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetEntries();
        }
        return m_node ? JsonEntries() : IMapAccessor::GetEntries();
    }
    [[nodiscard]] InternalValueList GetKeyValues() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetKeyValues();
        }
        return IMapAccessor::GetKeyValues();
    }
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().FindItem(key);
        }
        return IMapAccessor::FindItem(key);
    }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_values.ShouldExtendLifetime(); }
    [[nodiscard]] InternalValue LifetimeAnchor(const InternalValue& self) const override
    {
        if constexpr (std::is_same_v<Holder<int>, BySharedVal<int>>)
        {
            return InternalValue(MapAdapter(MakeRef<GenericMapAdapter>(m_values)));
        }
        else
        {
            return self;
        }
    }
    // A JSON object is a dict (IJsonNode, docs/tasks/0370); the names of any other host map, such as a
    // reflected struct, are its attributes
    [[nodiscard]] bool HasAttributes() const override { return m_node == nullptr; }
    [[nodiscard]] bool IsJsonObject() const override { return m_node != nullptr && !m_link.Get(*this); }
    // A namespace, a cycler or a joiner of a template that the host passes on (a module's live object,
    // ModuleExports::Objects, or one a callable was lent): that object to this render too, not a dict, though not a
    // namespace the render may set on (IsNamespace stays false). Its identity is the object's, which every read of it
    // shares, so that a namespace that holds itself prints {...} where it repeats (docs/tasks/0594)
    [[nodiscard]] const char* GetObjectClass() const override { return m_objectClass; }
    [[nodiscard]] const void* GetIdentity() const override
    {
        const auto* accessor = m_values.Get().GetAccessor();
        if (m_objectClass)
        {
            return accessor->GetIdentity();
        }
        return HostIdentity(m_node, accessor, m_link);
    }
    [[nodiscard]] TemplateDict* GetMutableItems() const override
    {
        const auto* cell = m_link.Get(*this);
        return cell ? cell->MutableDict() : nullptr;
    }
    bool AdoptCopy(const InternalValue& self, const InternalValue& copy) const override
    {
        // As GenericListAdapter's
        return m_link.Adopt(CellSource(m_values, self), GetIdentity(), false, copy, this->IsGlobalData(), this->IsInSnapshot(), this->IsGlobalData() ? std::weak_ptr<const void>() : AdaptersOwner(m_values),
                            HasUnheldIdentity(m_node, m_values.Get(), this->IsGlobalData()));
    }
    [[nodiscard]] bool MayBeLentAgain() const noexcept override { return AccessorHasOtherOwners(m_values.Get()); }
    // A namespace, a cycler or a joiner the host passes on has its attributes only, as the template's own (KeysOnly)
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const override
    {
        if (m_node)
        {
            return MapAttrPolicy::MethodsFirst;
        }
        return m_objectClass ? MapAttrPolicy::KeysOnly : MapAttrPolicy::KeysFirst;
    }
    [[nodiscard]] const CellLink* GetCellLink() const override { return &m_link; }
    [[nodiscard]] GenericMap CreateGenericMap() const override
    {
        // As GenericListAdapter's
        if (const auto* cell = this->IsGlobalData() ? nullptr : m_link.Current())
        {
            return cell->ExportMap();
        }
        return CreateHostGenericMap();
    }
    [[nodiscard]] GenericMap CreateHostGenericMap() const override
    {
        return m_values.Get();
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        auto* val = dynamic_cast<const GenericMapAdapter*>(&other);
        if (!val)
        {
            return false;
        }
        return m_values == val->m_values;
    }
private:
    [[nodiscard]] InternalValue HostItem(const std::string& name) const
    {
        auto val = m_values.Get().Find(name);
        if (!val)
        {
            return InternalValue();
        }
        // The name is a temporary of the read (`m["n" ~ i]`), and the host may have returned a view into it (docs/tasks/0665)
        OwnViewsInto(*val, name);
        if (val->IsNone())
        {
            const auto* accessor = m_values.Get().GetAccessor();
            return accessor && accessor->EmptyIsNone() ? InternalValue(NoneValue{}) : InternalValue();
        }

        return LendGenericItem(GenericOwner(m_values), std::move(*val));
    }
    // A JSON object's members in one walk of the document, not a lookup per key (docs/tasks/0727). Another host's map keeps
    // to GetKeys and Find: its GetItems may have keys that are not strings, which no lookup of the template would find
    JINJA2CPP_NOINLINE std::vector<KeyValuePair> JsonEntries() const
    {
        auto items = m_values.Get().GetItems();
        const auto owner = GenericOwner(m_values);
        const bool emptyIsNone = m_values.Get().GetAccessor()->EmptyIsNone();
        // Sized up front, not appended, as DictView::Entries: a second caller of the append outlined it from ValuesMapAdapter's
        std::vector<KeyValuePair> result(items.size());
        auto entry = result.begin();
        for (auto& [key, item] : items)
        {
            auto value = !item.IsNone() ? LendGenericItem(owner, std::move(item)) : emptyIsNone ? InternalValue(NoneValue{})
                                                                                                : InternalValue();
            *entry++ = KeyValuePair{ LendGenericItem(owner, std::move(key)), std::move(value) };
        }
        return result;
    }
    // The call operator of a joiner the host passes on is its `__call__`, the same method, which the host's view gives
    // where it hides the engine's call slot: `j()` calls it in its module (docs/tasks/0594)
    JINJA2CPP_CELL_NOINLINE InternalValue ObjectItem(const std::string& name) const
    {
        if (name == "operator()" && std::string_view(m_objectClass) == "Joiner")
        {
            return HostItem("__call__");
        }
        return m_receiver ? BindLiveObjectMethod(HostItem(name), m_objectClass, name, m_receiver) : HostItem(name);
    }
    JINJA2CPP_CELL_NOINLINE InternalValue CellOrHostItem(const std::string& name) const
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetItem(name);
        }
        return m_objectClass ? ObjectItem(name) : HostItem(name);
    }

    Holder<GenericMap> m_values;
    // The accessor as a JSON object, which looks names up as a dict (docs/tasks/0370) and has the
    // identity of the document value it shows (docs/tasks/0212); null for any other host map. The
    // accessor m_values holds owns it
    const IJsonNode* m_node;
    // The class of the template's object the accessor views, or null (GetObjectClass)
    const char* m_objectClass;
    // What the methods of a cycler or a joiner it views are bound to (BindLiveObjectMethod): one per view, so that a method
    // read in a loop allocates nothing more; null for any other map
    std::shared_ptr<const LiveObjectReceiver> m_receiver;
    // The render's copy of the map once the render wrote to it (docs/tasks/0049)
    AutoCellLink m_link;
};

// A key of user data as LendItem lends its string items: a view while the data outlives the
// render, so reading entries copies no key text (Render/dict_ops)
template<template<typename> class Holder, typename T>
InternalValue LendKey([[maybe_unused]] const Holder<T>& holder, const std::string& key)
{
    if constexpr (std::is_same_v<Holder<T>, ByRef<T>>)
    {
        return InternalValue(std::string_view(key));
    }
    else
    {
        return InternalValue(key);
    }
}

template<template<typename> class Holder>
class ValuesMapAdapter : public MapAccessorImpl<ValuesMapAdapter<Holder>>
{
public:
    // Constrained: an unconstrained U&& would take a copy of a non-const adapter
    template<typename U, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, ValuesMapAdapter>>>
    explicit ValuesMapAdapter(U&& values)
        : m_values(std::forward<U>(values))
    {
        if constexpr (std::is_same_v<Holder<int>, ByHeldRef<int>>)
        {
            this->MarkGlobalData();
        }
    }

    // Detaches the adapter from its cell: the block of item adapters calls it before it frees
    // the slot (ItemAdapters), as OwnedAdapter's destructor does
    void ReleaseLink() const noexcept { m_link.Release(); }
    // As ValuesListAdapter's: a map lends its items afresh, so it has no block to walk
    void LeaveSnapshot() const noexcept
    {
        this->SetInSnapshot(false);
        m_link.LeaveSnapshot();
    }
    // The collector's view of what the adapter alone holds: its frozen cell (OwnedAdapter, ItemAdapters)
    void TraverseOwned(const TraverseFn& fn) const { m_link.TraverseFrozen(fn); }

    [[nodiscard]] size_t GetSize() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetSize();
        }
        return m_values.Get().size();
    }
    [[nodiscard]] bool HasValue(const std::string& name) const override
    {
        if (JINJA2CPP_CELL_UNLIKELY(m_link.MayHaveCell()))
        {
            return CellOrHostHasValue(name);
        }
        return m_values.Get().count(name) != 0;
    }
    [[nodiscard]] InternalValue GetItem(const std::string& name) const override
    {
        if (JINJA2CPP_CELL_UNLIKELY(m_link.MayHaveCell()))
        {
            return CellOrHostItem(name);
        }
        return HostItem(name);
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetKeys();
        }
        std::vector<std::string> result;

        for (const auto& [key, value] : m_values.Get())
        {
            result.push_back(key);
        }

        return result;
    }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetEntries();
        }
        std::vector<KeyValuePair> result;
        result.reserve(m_values.Get().size());

        for (const auto& [key, value] : m_values.Get())
        {
            result.push_back(KeyValuePair{ LendKey(m_values, key), LendItem(m_values, value) });
        }

        return result;
    }
    [[nodiscard]] InternalValueList GetKeyValues() const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetKeyValues();
        }
        return IMapAccessor::GetKeyValues();
    }
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const override
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().FindItem(key);
        }
        return IMapAccessor::FindItem(key);
    }
    // A mapping passed in the context is a Python dict to the template
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const override { return MapAttrPolicy::MethodsFirst; }
    [[nodiscard]] bool ShouldExtendLifetime() const override { return m_values.ShouldExtendLifetime(); }
    [[nodiscard]] InternalValue LifetimeAnchor(const InternalValue& self) const override
    {
        if constexpr (std::is_same_v<Holder<int>, BySharedVal<int>>)
        {
            return InternalValue(MapAdapter(MakeRef<OwnedAdapter<ValuesMapAdapter>>(m_values)));
        }
        else
        {
            return self;
        }
    }
    [[nodiscard]] const void* GetIdentity() const override { return &m_values.Get(); }
    [[nodiscard]] TemplateDict* GetMutableItems() const override
    {
        const auto* cell = m_link.Get(*this);
        return cell ? cell->MutableDict() : nullptr;
    }
    bool AdoptCopy(const InternalValue& self, const InternalValue& copy) const override { return m_link.Adopt(self, GetIdentity(), false, copy, this->IsGlobalData(), this->IsInSnapshot(), AdaptersOwner(m_values)); }
    [[nodiscard]] const CellLink* GetCellLink() const override { return &m_link; }
    [[nodiscard]] GenericMap CreateGenericMap() const override
    {
        // As ValuesListAdapter's
        if constexpr (!std::is_same_v<Holder<int>, ByHeldRef<int>>)
        {
            if (const auto* cell = m_link.Current())
            {
                return cell->ExportMap();
            }
        }
        return CreateHostGenericMap();
    }
    [[nodiscard]] GenericMap CreateHostGenericMap() const override { return ExportMapView::Make(m_values.Get(), ExportOwner(m_values)); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        auto* val = dynamic_cast<const ValuesMapAdapter*>(&other);
        if (!val)
        {
            return false;
        }
        return m_values == val->m_values;
    }
private:
    [[nodiscard]] InternalValue HostItem(const std::string& name) const
    {
        auto& vals = m_values.Get();
        auto p = vals.find(name);
        if (p == vals.end())
        {
            return InternalValue();
        }

        return LendItem(m_values, p->second);
    }
    JINJA2CPP_CELL_NOINLINE InternalValue CellOrHostItem(const std::string& name) const
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().GetItem(name);
        }
        return HostItem(name);
    }
    JINJA2CPP_CELL_NOINLINE bool CellOrHostHasValue(const std::string& name) const
    {
        if (const auto* cell = m_link.Get(*this))
        {
            return cell->Map().HasValue(name);
        }
        return m_values.Get().count(name) != 0;
    }

    Holder<ValuesMap> m_values;
    // The render's copy of the map once the render wrote to it (docs/tasks/0049)
    CellLink m_link;
};

// One object for the block: a lent item's value shares it (docs/tasks/0154, 0140). The items of
// a global are a type of their own, so the larger held adapters do not widen every block (0318)
//
// The adapters in a block are not OwnedAdapter: their CellLink's destructor does nothing and the
// block releases the slots that have a cell, so that freeing an item without one calls nothing
// (Render/for_filter_if)
template<bool held>
struct ItemAdapters final : ValueObject
{
    using List = std::conditional_t<held, ValuesListAdapter<ByHeldRef>, ValuesListAdapter<ByRef>>;
    using Map = std::conditional_t<held, ValuesMapAdapter<ByHeldRef>, ValuesMapAdapter<ByRef>>;
    using Adapter = std::variant<std::monostate, List, Map>;
    // Items per block: the list keeps only the block of the items it reads now, so a long list
    // holds a bounded number of adapters; a block an item was kept from stays with that item
    static constexpr size_t BlockSize = 256;

    ItemAdapters(size_t firstItem, size_t count)
        // Default-initialised: value-initialising would zero each slot before its variant
        // sets the index (Render/for_filter_if)
        : adapters(new Adapter[count])
        , first(firstItem)
        , size(count)
        , quietEpoch(QuietEpoch())
    {
        // A slot's link to a frozen cell is a reference the collector follows (docs/tasks/0331)
        SetTraversable();
    }
    void Traverse(const TraverseFn& fn) const override
    {
        if (quietEpoch == detail::CellEpoch())
        {
            return;
        }
        for (size_t idx = 0; idx < size; ++idx)
        {
            if (const auto* map = std::get_if<Map>(&adapters[idx]))
            {
                map->TraverseOwned(fn);
            }
            else if (const auto* list = std::get_if<List>(&adapters[idx]))
            {
                list->TraverseOwned(fn);
            }
        }
    }
    ~ItemAdapters() override
    {
        // No slot can have a cell when no cell existed as the block was made and none was made
        // since, which would have moved the epoch
        if (quietEpoch == detail::CellEpoch())
        {
            return;
        }
        for (size_t idx = 0; idx < size; ++idx)
        {
            Release(adapters[idx]);
        }
    }
    ItemAdapters(const ItemAdapters&) = delete;
    ItemAdapters(ItemAdapters&&) = delete;
    ItemAdapters& operator=(const ItemAdapters&) = delete;
    ItemAdapters& operator=(ItemAdapters&&) = delete;

    // Detaches the adapter in `slot` from its cell, before the slot is freed or reused
    static void Release(const Adapter& slot) noexcept
    {
        if (const auto* map = std::get_if<Map>(&slot))
        {
            map->ReleaseLink();
        }
        else if (const auto* list = std::get_if<List>(&slot))
        {
            list->ReleaseLink();
        }
    }
    // The global's adapter lets go of the block: the thread's snapshot no longer reaches its
    // items, which a value of the template or of the host may still hold (docs/tasks/0346), nor
    // the blocks of their own items. The chain is as deep as the data, so it is collected without
    // recursion first, which may throw only before any link changed
    void LeaveSnapshot() const
    {
        std::vector<const ItemAdapters*> nested;
        CollectNested(*this, nested);
        for (size_t next = 0; next != nested.size(); ++next)
        {
            CollectNested(*nested[next], nested);
        }
        LeaveSlots();
        for (const auto* block : nested)
        {
            block->LeaveSlots();
        }
    }

    static void CollectNested(const ItemAdapters& block, std::vector<const ItemAdapters*>& nested)
    {
        for (size_t idx = 0; idx < block.size; ++idx)
        {
            if (const auto* list = std::get_if<List>(&block.adapters[idx]))
            {
                if (const auto* items = list->SnapshotItems())
                {
                    nested.push_back(items);
                }
            }
        }
    }
    void LeaveSlots() const noexcept
    {
        for (size_t idx = 0; idx < size; ++idx)
        {
            if (const auto* map = std::get_if<Map>(&adapters[idx]))
            {
                map->LeaveSnapshot();
            }
            else if (const auto* list = std::get_if<List>(&adapters[idx]))
            {
                list->LeaveSnapshot();
            }
        }
    }

    std::unique_ptr<Adapter[]> adapters;
    size_t first;
    size_t size;
    // The epoch as the block was made, or CellStep::Recheck if a cell existed then
    uint64_t quietEpoch;
};

template<template<typename> class Holder>
template<typename T>
void ValuesListAdapter<Holder>::LendNested(InternalValue& result, size_t idx, const T& container) const
{
    // A global's items keep its owner (ByHeldRef); the caller's params are borrowed (ByRef)
    using ItemHolder = std::conditional_t<std::is_same_v<Holder<T>, ByHeldRef<T>>, ByHeldRef<T>, ByRef<T>>;
    using Block = typename decltype(m_items)::element_type;
    using AdapterType = std::conditional_t<std::is_same_v<T, ValuesList>, typename Block::List, typename Block::Map>;
    using ResultType = std::conditional_t<std::is_same_v<T, ValuesList>, ListAdapter, MapAdapter>;
    if (!m_items || idx < m_items->first || idx - m_items->first >= m_items->size)
    {
        const auto first = idx - (idx % Block::BlockSize);
        auto block = MakeRef<Block>(first, std::min(Block::BlockSize, m_values.Get().size() - first));
        if constexpr (std::is_same_v<ItemHolder, ByHeldRef<T>>)
        {
            // The items of the block let go of may outlive it in a value: their links must not
            // stay listed once the snapshot no longer holds them (docs/tasks/0346)
            if (m_items && this->IsInSnapshot())
            {
                m_items->LeaveSnapshot();
            }
        }
        m_items = std::move(block);
    }
    auto& slot = m_items->adapters[idx - m_items->first];
    auto* adapter = std::get_if<AdapterType>(&slot);
    if (!adapter)
    {
        // A slot is only ever one kind of item, as the host's data does not change; released
        // all the same, as the block's destructor would
        Block::Release(slot);
        if constexpr (std::is_same_v<ItemHolder, ByRef<T>>)
        {
            adapter = &slot.template emplace<AdapterType>(ByRef<T>(container));
        }
        else
        {
            adapter = &slot.template emplace<AdapterType>(ByHeldRef<T>(container, m_values.GetOwner()));
            // An item of a block the snapshot reaches
            if (this->IsInSnapshot())
            {
                adapter->MarkInSnapshot();
            }
        }
    }
    // Owned by the block: the item outlives the list adapter if the template keeps it
    result = InternalValue(ResultType(adapter, ValueObjectPtr(m_items)));
}

ListAdapter LendNestedList(std::shared_ptr<ValuesList> list)
{
    return ListAdapter(MakeRef<OwnedAdapter<ValuesListAdapter<BySharedVal>>>(BySharedVal<ValuesList>(std::move(list))));
}

MapAdapter LendNestedMap(std::shared_ptr<ValuesMap> map)
{
    return MapAdapter(MakeRef<OwnedAdapter<ValuesMapAdapter<BySharedVal>>>(BySharedVal<ValuesMap>(std::move(map))));
}

JINJA2CPP_CELL_NOINLINE void LendMapItem(InternalValue& result, const ValuesMap& map)
{
    result = InternalValue(MapAdapter(MakeRef<OwnedAdapter<ValuesMapAdapter<ByRef>>>(map)));
}

// inSnapshot: the global's own adapter, which the thread's snapshot keeps; an item is lent afresh
// at each read and owns the cell it links to (docs/tasks/0346)
InternalValue LendHeldItem(const std::shared_ptr<const void>& owner, const Value& item, bool inSnapshot)
{
    if (const auto* text = std::get_if<std::string>(&item.GetData()))
    {
        return InternalValue(*text);
    }
    if (const auto* i = std::get_if<int64_t>(&item.GetData()))
    {
        return InternalValue(*i);
    }
    if (const auto* list = std::get_if<RecWrapper<ValuesList>>(&item.GetData()))
    {
        auto adapter = MakeRef<OwnedAdapter<ValuesListAdapter<ByHeldRef>>>(ByHeldRef<ValuesList>(**list, owner));
        if (inSnapshot)
        {
            adapter->MarkInSnapshot();
        }
        return InternalValue(ListAdapter(std::move(adapter)));
    }
    if (const auto* map = std::get_if<RecWrapper<ValuesMap>>(&item.GetData()))
    {
        auto adapter = MakeRef<OwnedAdapter<ValuesMapAdapter<ByHeldRef>>>(ByHeldRef<ValuesMap>(**map, owner));
        if (inSnapshot)
        {
            adapter->MarkInSnapshot();
        }
        return InternalValue(MapAdapter(std::move(adapter)));
    }
    // By value: a generic container's copy shares the host's accessor, not the global's storage,
    // and text is copied. A generic container's adapter is a global's as the ones above
    // (IsGlobalData), so that a write in a render never outlives it (docs/tasks/0331)
    if (const auto* list = std::get_if<GenericList>(&item.GetData()))
    {
        auto adapter = MakeRef<GenericListAdapter<BySharedVal>>(GenericList(*list));
        adapter->MarkGlobalData();
        if (inSnapshot)
        {
            adapter->MarkInSnapshot();
        }
        // A host's tuple, as ListAdapter::CreateAdapter's (docs/tasks/0610)
        ListAdapter result(std::move(adapter));
        if (list->IsTuple())
        {
            result.MarkAsTuple();
        }
        return InternalValue(std::move(result));
    }
    // A host object (MakeHostValue) is read as the object, as everywhere else it enters a render
    if (const auto* map = std::get_if<GenericMap>(&item.GetData()); map && !(map->GetAccessor() && map->GetAccessor()->AsHostObject()))
    {
        auto adapter = MakeRef<GenericMapAdapter<BySharedVal>>(GenericMap(*map));
        adapter->MarkGlobalData();
        if (inSnapshot)
        {
            adapter->MarkInSnapshot();
        }
        return InternalValue(MapAdapter(std::move(adapter)));
    }
    return visit(visitors::InputValueConvertor(true, false), item.GetData());
}

InternalValue LendGlobal(const Value& value, const std::shared_ptr<const void>& owner)
{
    return LendHeldItem(owner, value, true);
}

MapAdapter CreateMapAdapter(InternalValueMap&& values)
{
    return MapAdapter(MakeRef<InternalValueMapAdapter<ByVal, true>>(std::move(values)));
}

MapAdapter CreateMapAdapter(InternalDict&& values)
{
    return MapAdapter(MakeRef<SharedDictAdapter>(TemplateDict(std::move(values))));
}

MapAdapter CreateMapAdapter(TemplateDict&& values)
{
    return MapAdapter(MakeRef<SharedDictAdapter>(std::move(values)));
}

MapAdapter CreateNamespaceAdapter(TemplateDict&& values)
{
    return MapAdapter(MakeRef<NamespaceAdapter>(std::move(values)));
}

MapAdapter CreateNamespaceAdapter(InternalDict&& values)
{
    return MapAdapter(MakeRef<NamespaceAdapter>(TemplateDict(std::move(values))));
}

MapAdapter CreateObjectAdapter(InternalValueMap&& values, const char* className)
{
    return MapAdapter(MakeRef<ObjectMapAdapter>(std::move(values), className));
}

MapAdapter CreateObjectAdapter(InternalValueMap&& values, const char* className, InternalValue reprArgument, std::shared_ptr<const void> identity)
{
    auto adapter = MakeRef<ObjectMapAdapter>(std::move(values), className, std::move(reprArgument));
    adapter->SetIdentity(std::move(identity));
    return MapAdapter(std::move(adapter));
}

std::shared_ptr<const void> ObjectIdentityOf(const MapRef& map)
{
    const auto* object = dynamic_cast<const ObjectMapAdapter*>(map.GetAccessor());
    return object ? object->ShareIdentity() : nullptr;
}

MapAdapter CreateObjectAdapter(InternalValueMap&& values, const char* className, InternalValue reprArgument)
{
    return MapAdapter(MakeRef<ObjectMapAdapter>(std::move(values), className, std::move(reprArgument)));
}

MapAdapter CreateModuleAdapter(InternalValueMap&& values, InternalValue name, InternalValue output)
{
    return MapAdapter(MakeRef<ModuleMapAdapter>(std::move(values), std::move(name), std::move(output)));
}

namespace
{
// A Python class the engine's values have (docs/tasks/0476): its module and its name
struct PythonClass
{
    std::string_view module;
    std::string_view name;
};

constexpr std::string_view builtinsModule = "builtins";
constexpr std::string_view runtimeModule = "jinja2.runtime";
constexpr std::string_view utilsModule = "jinja2.utils";

// One entry per class, whose address is the class's identity: two reads of 'a'.__class__ are one object
constexpr PythonClass PythonClasses[] = {
    { builtinsModule, "NoneType" },
    { builtinsModule, "bool" },
    { builtinsModule, "builtin_function_or_method" },
    { builtinsModule, "dict" },
    { builtinsModule, "dict_items" },
    { builtinsModule, "dict_keys" },
    { builtinsModule, "dict_reverseitemiterator" },
    { builtinsModule, "dict_reversekeyiterator" },
    { builtinsModule, "dict_reversevalueiterator" },
    { builtinsModule, "dict_values" },
    { builtinsModule, "float" },
    { builtinsModule, "function" },
    { builtinsModule, "generator" },
    { builtinsModule, "int" },
    { builtinsModule, "object" },
    { builtinsModule, "list" },
    { builtinsModule, "list_reverseiterator" },
    { builtinsModule, "mappingproxy" },
    { builtinsModule, "method" },
    { builtinsModule, "range" },
    { builtinsModule, "range_iterator" },
    { builtinsModule, "reversed" },
    { builtinsModule, "set" },
    { builtinsModule, "str" },
    { builtinsModule, "tuple" },
    { builtinsModule, "type" },
    { "markupsafe", "Markup" },
    { runtimeModule, "ChainableUndefined" },
    { runtimeModule, "DebugUndefined" },
    { runtimeModule, "LoopContext" },
    { runtimeModule, "Macro" },
    { runtimeModule, "StrictUndefined" },
    { runtimeModule, "TemplateReference" },
    { runtimeModule, "Undefined" },
    { utilsModule, "Cycler" },
    { utilsModule, "Joiner" },
    { utilsModule, "Namespace" },
    { "jinja2.environment", "TemplateModule" },
    { runtimeModule, "BlockReference" },
    { "jinja2.filters", "_GroupTuple" },
};

const PythonClass* FindPythonClass(std::string_view name)
{
    const auto* found = std::find_if(std::begin(PythonClasses), std::end(PythonClasses), [name](const PythonClass& cls) { return cls.name == name; });
    return found == std::end(PythonClasses) ? nullptr : found;
}

// A class: <class 'str'>, with __name__, __qualname__ and __module__, which equals only itself: one per class
// (MakeNamedClassObject), whose identity is the class's entry
class ClassObjectAdapter final : public ObjectMapAdapter
{
public:
    explicit ClassObjectAdapter(const PythonClass& cls)
        : ObjectMapAdapter(Attributes(cls), "type", InternalValue(QualifiedName(cls)))
        , m_class(&cls)
    {
    }

    [[nodiscard]] const void* GetIdentity() const override { return m_class; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* cls = dynamic_cast<const ClassObjectAdapter*>(&other);
        return cls != nullptr && cls->m_class == m_class;
    }
    [[nodiscard]] GenericMap CreateGenericMap() const override { return GenericMap(std::make_shared<const ClassObjectAdapter>(*this)); }

private:
    static InternalValueMap Attributes(const PythonClass& cls)
    {
        InternalValueMap result;
        result.emplace("__name__", InternalValue(std::string(cls.name)));
        result.emplace("__qualname__", InternalValue(std::string(cls.name)));
        result.emplace("__module__", InternalValue(std::string(cls.module)));
        // Every class is callable (docs/tasks/0490): its constructor, or Python's refusal
        result.emplace("operator()", InternalValue(Callable(Callable::GlobalFunc, [name = cls.name](const CallParams& params, RenderContext& context) { return CallPythonClass(name, params, context); })));
        return result;
    }
    static std::string QualifiedName(const PythonClass& cls)
    {
        return cls.module == builtinsModule ? std::string(cls.name) : std::string(cls.module) + "." + std::string(cls.name);
    }

    // An entry of PythonClasses, which outlives every value
    const PythonClass* m_class;
};

// The name of the Python class of a value the engine made; empty for one whose class it does not know
std::string_view PythonClassName(const InternalValue& value)
{
    if (const auto* undefined = GetIf<UndefinedValue>(&value))
    {
        // An undefined value without its description is a host's null, not one of Jinja2's undefined objects
        return undefined->info ? UndefinedClassName(*undefined->info) : std::string_view();
    }
    if (IsStringValue(value))
    {
        return value.IsMarkup() ? "Markup" : "str";
    }
    if (const auto map = AsMap(value))
    {
        // A map whose keys come first (a reflected struct) is no dict of Python's
        if (map->GetAttrPolicy() == MapAttrPolicy::KeysFirst)
        {
            return {};
        }
    }
    // A named tuple is groupby's group
    if (const auto list = AsList(value); list && list->GetFieldNames())
    {
        return "_GroupTuple";
    }
    // A macro that has no arguments attribute is a block's reference: self.blk and super (docs/tasks/0490)
    if (const auto* callable = GetIf<Callable>(&value); callable && callable->GetKind() == Callable::Macro && (!callable->GetAttributes() || callable->GetAttributes()->count("arguments") == 0))
    {
        return "BlockReference";
    }
    return Apply<visitors::PythonTypeNameGetter>(value);
}
} // namespace

std::optional<InternalValue> MakeNamedClassObject(std::string_view className)
{
    const auto* cls = FindPythonClass(className);
    if (!cls)
    {
        return std::nullopt;
    }
    // A class that is a global (range, dict, cycler, ...) is that global
    if (auto global = ClassGlobalOf(cls->module, cls->name))
    {
        return global;
    }
    // Made once for every render, as the globals are: immutable (a method that changes it changes a copy, MakeMutable),
    // so that a read per item (map(attribute='__class__')) allocates nothing
    static const auto objects = [] {
        // Made once, maybe in a render with a memory budget, for every render after it
        const UncountedMemoryScope uncounted;
        std::vector<InternalValue> result;
        result.reserve(std::size(PythonClasses));
        for (const auto& entry : PythonClasses)
        {
            result.emplace_back(MapAdapter(MakeRef<ClassObjectAdapter>(entry)));
        }
        return result;
    }();
    return objects[static_cast<size_t>(cls - std::begin(PythonClasses))];
}

namespace
{
// The name of the class a class object stands for, or empty for any other value
std::string_view ClassObjectName(const InternalValue& value)
{
    if (const auto map = AsMap(value))
    {
        const auto* identity = map->GetIdentity();
        const auto* found = std::find_if(std::begin(PythonClasses), std::end(PythonClasses), [identity](const PythonClass& cls) { return &cls == identity; });
        return found == std::end(PythonClasses) ? std::string_view() : found->name;
    }
    // The classes that are globals (range, dict, cycler, ...) are callables that hold their names
    if (const auto* callable = GetIf<Callable>(&value); callable && callable->GetAttributes())
    {
        const auto& attributes = *callable->GetAttributes();
        const auto name = attributes.find("__name__");
        const auto module = attributes.find("__module__");
        if (name != attributes.end() && module != attributes.end() && IsStringValue(name->second) && IsStringValue(module->second))
        {
            if (ClassGlobalOf(AsString(module->second), AsString(name->second)))
            {
                const auto* cls = FindPythonClass(AsString(name->second));
                return cls ? cls->name : std::string_view();
            }
        }
    }
    return {};
}

// The base of a class in Python's hierarchy; empty for object
std::string_view ClassBaseName(std::string_view name)
{
    if (name == "object")
    {
        return {};
    }
    if (name == "bool")
    {
        return "int";
    }
    if (name == "Markup")
    {
        return "str";
    }
    if (name == "_GroupTuple")
    {
        return "tuple";
    }
    if (name == "StrictUndefined" || name == "ChainableUndefined" || name == "DebugUndefined")
    {
        return "Undefined";
    }
    return "object";
}
} // namespace

std::optional<InternalValue> ClassObjectAttribute(const InternalValue& value, std::string_view attr)
{
    if (attr != "__mro__" && attr != "__bases__" && attr != "mro")
    {
        return std::nullopt;
    }
    const auto name = ClassObjectName(value);
    if (name.empty())
    {
        return std::nullopt;
    }
    InternalValueList items;
    if (attr == "__bases__")
    {
        if (auto base = MakeNamedClassObject(ClassBaseName(name)))
        {
            items.push_back(std::move(*base));
        }
        return ListAdapter::CreateAdapter(std::move(items)).MarkAsTuple();
    }
    for (auto cls = name; !cls.empty(); cls = ClassBaseName(cls))
    {
        if (auto object = MakeNamedClassObject(cls))
        {
            items.push_back(std::move(*object));
        }
    }
    if (attr == "__mro__")
    {
        return ListAdapter::CreateAdapter(std::move(items)).MarkAsTuple();
    }
    // mro(): a new list of the same classes; type.mro takes no arguments, as CPython words its refusal
    Callable mro(Callable::GlobalFunc, [items = std::move(items), name](const CallParams& params, RenderContext&) {
        if (!params.kwParams.empty())
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, std::string(name) + ".mro() takes no keyword arguments");
        }
        if (!params.posParams.empty())
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, std::string(name) + ".mro() takes no arguments (" + std::to_string(params.posParams.size()) + " given)");
        }
        return ListAdapter::CreateAdapter(InternalValueList(items));
    });
    // Printed as Python's <built-in method mro of type object at 0x...>
    mro.SetBoundMethod(nullptr, "mro");
    mro.SetAttributes(SharedValue<InternalValueMap>(InternalValueMap{ { "__self__", value }, { "__name__", InternalValue(std::string("mro")) }, { "__qualname__", InternalValue(std::string(name) + ".mro") } }));
    return InternalValue(std::move(mro));
}

std::optional<InternalValue> MakeClassObject(const InternalValue& value)
{
    if (GetHostObject(value))
    {
        return std::nullopt;
    }
    return MakeNamedClassObject(PythonClassName(value));
}

MapAdapter CreateMapAdapter(const InternalValueMap* values)
{
    return MapAdapter(MakeRef<InternalValueMapAdapter<ByRef, false>>(*values));
}

MapAdapter CreateMapAdapter(std::shared_ptr<InternalValueMap> values)
{
    return MapAdapter(MakeRef<InternalValueMapAdapter<BySharedVal, false>>(std::move(values)));
}

MapAdapter CreateMapAdapter(const GenericMap& values)
{
    return MapAdapter(MakeRef<GenericMapAdapter<ByRef>>(values));
}

MapAdapter CreateMapAdapter(GenericMap&& values)
{
    return MapAdapter(MakeRef<GenericMapAdapter<BySharedVal>>(std::move(values)));
}

MapAdapter CreateMapAdapter(const ValuesMap& values)
{
    return MapAdapter(MakeRef<OwnedAdapter<ValuesMapAdapter<ByRef>>>(values));
}

MapAdapter CreateMapAdapter(ValuesMap&& values)
{
    return MapAdapter(MakeRef<OwnedAdapter<ValuesMapAdapter<BySharedVal>>>(std::move(values)));
}

// The host's own callable a Callable was made from (InputValueConvertor::ConvertUserCallable),
// which goes back as it came; an empty Value for a template callable. Defined below
Value HostCallableOf(const Callable& callable);

// Set while the host's callable that runs keeps undefined values (UserCallable::keepUndefined, KeepUndefinedScope): the
// values it reads in the containers it got, at any depth, are the template's own then, an undefined value as
// MakeUndefined's and a dictsort pair as a 2-tuple. Read only for those two kinds, so other values pay nothing
thread_local bool t_keepUndefinedExport = false;

struct OutputValueConvertor
{
    using result_t = Value;

    result_t operator()(const UndefinedValue& undefined) const { return t_keepUndefinedExport ? UndefinedToHost(undefined) : result_t(); }
    result_t operator()(const NoneValue&) const { return result_t(); }
    result_t operator()(const MapRef& adapter) const { return result_t(adapter.CreateGenericMap()); }
    result_t operator()(const ListRef& adapter) const
    {
        // A tuple is marked as one (IListItemAccessor::IsTuple); the list keeps its own identity
        if (adapter.IsTuple())
        {
            return result_t(GenericList(std::make_shared<const TupleExportView>(adapter.CreateGenericList())));
        }
        // A dict view or a set is marked with its Python type, which a host language may give its own type
        if (const char* viewClass = DictViewTypeName(adapter.GetIteratorKind()))
        {
            return result_t(GenericList(std::make_shared<const ViewExportView>(adapter.CreateGenericList(), viewClass)));
        }
        return result_t(adapter.CreateGenericList());
    }
    result_t operator()(const ValueRef& ref) const { return ref.get(); }
    result_t operator()(const KeyValuePair& pair) const
    {
        if (t_keepUndefinedExport)
        {
            return IntValue2Value(InternalValue(visitors::PairAsTuple(pair)));
        }
        return ValuesMap{ { "key", IntValue2Value(pair.key) }, { "value", IntValue2Value(pair.value) } };
    }
    result_t operator()(const Callable& callable) const { return HostCallableOf(callable); }
    result_t operator()(const UserCallable&) const { return result_t(); }
    result_t operator()(const std::shared_ptr<IRendererBase>&) const { return result_t(); }
    // A big integer leaves a render as a BigInt, never as the value's own object (docs/tasks/0270)
    result_t operator()(const BigIntView& val) const
    {
        BigInt result;
        // The text is canonical, so TryParse fails only when memory runs out, which it reports as false
        if (!WithDecimal(val, [&result](std::string_view decimal) { return BigInt::TryParse(decimal, result); }))
        {
            throw std::bad_alloc();
        }
        return result_t(std::move(result));
    }

    template<typename T>
    result_t operator()(const RecWrapper<T>& val) const
    {
        return this->operator()(const_cast<const T&>(*val));
    }

    template<typename T>
    result_t operator()(RecWrapper<T>& val) const
    {
        return this->operator()(*val);
    }

    template<typename T>
    result_t operator()(T&& val) const
    {
        return result_t(std::forward<T>(val));
    }

    bool m_byValue;
};

Value OptIntValue2Value(std::optional<InternalValue> val)
{
    if (val)
    {
        return IntValue2Value(*val);
    }

    return Value();
}

Value IntValue2Value(const InternalValue& val)
{
    // A string the value owns is visited as a view of its object (docs/tasks/0151): the Value
    // gets a copy. Only a view of host text stays a view
    // A Markup becomes a Markup, even when it only views host text: the flag has nowhere else to go
    if (IsStringValue(val) && (!IsStringView(val) || val.IsMarkup()))
    {
        const bool isMarkup = val.IsMarkup();
        if (auto text = AsStringView<char>(val))
        {
            return isMarkup ? Value(Markup(*text)) : Value(std::string(*text));
        }
        if (auto text = AsStringView<wchar_t>(val))
        {
            return isMarkup ? Value(WMarkup(*text)) : Value(std::wstring(*text));
        }
    }
    return Apply<OutputValueConvertor>(val);
}


namespace
{
struct HostCallScope;

// The template callables a host's call got as arguments, lent for the duration of that call
// (docs/tasks/0300): a macro or `caller` passed to a module's macro (Template::MakeModule) from
// another render, which runs in that render when the module calls it back. Made with the first
// such argument; the call ends it (LeaseEnd), and the host's later calls fail with
// TemplateExpired, as the render that owns the callable may be gone. The pointers are valid
// while the lease is: the call is running further down the thread's stack
struct CallableLease
{
    RenderContext* context;
    // The render's, which the callable's code notes its writes to
    CycleCollector* collector;
    std::thread::id thread;
    // The render's resource limits and what is left of its budgets: taken when the call starts,
    // run under by every call back (the host may have installed another render's limits, a
    // module's call does) and given back to the render when the call ends (LeaseEnd)
    detail::RenderLimits limits;
    // What the call was handed, which a call back's arguments are restored from
    const HostCallScope* scope = nullptr;
    bool isActive = true;
    bool calledBack = false;
};

// A container a host's call was handed (docs/tasks/0212): the accessor of the GenericMap or
// GenericList it was exported as, and the template's own value among the call's parsed
// arguments
struct HostCallExport
{
    const void* accessor;
    const InternalValue* original;
};

// One host's call (UserCallableBody): the lease of the template callables it was handed, and the
// parsed arguments with the host's form of each. What the host gives back during the call, as
// its result or as an argument of a call back, comes back as the template's own object when it
// is one of those, so Python's `ident(x) is x` holds within the call. An object the host keeps
// and gives back in a later call comes back as a view of what it was exported as; nothing is
// restored across calls, and so across renders (the design principle: no mutable object shared
// between renders). Both the parsed arguments and the host's parameters live until the call
// ends, so an accessor matched there is the export itself, not a reused address
struct HostCallScope
{
    std::shared_ptr<CallableLease> lease;
    const ParsedArguments* args = nullptr;
    const UserCallableParams* params = nullptr;
    // The context the call was given, expired when the call ends (ContextEnd)
    const IMapItemAccessor* contextMap = nullptr;
    // The host's callable asks for undefined arguments as undefined (UserCallable::keepUndefined)
    bool keepUndefined = false;

    // The value of the host's `value`, given back during the call made from `context`. A value
    // that cannot be a container or a callable it was handed converts as it always did, without
    // a call out of line
    [[nodiscard]] InternalValue ToInternal(Value&& value, const RenderContext& context) const
    {
        if (!MayBeRestored(value))
        {
            return Value2IntValue(std::move(value));
        }
        return Restore(std::move(value), context);
    }
    [[nodiscard]] InternalValue ToInternal(const Value& value, const RenderContext& context) const
    {
        if (!MayBeRestored(value))
        {
            return std::visit(visitors::InputValueConvertor(true, false), value.GetData());
        }
        return Restore(value, context);
    }

private:
    [[nodiscard]] const InternalValue* Original(const Value& value, const RenderContext& context) const;
    [[nodiscard]] const InternalValue* FindExport(const void* accessor) const;
    [[nodiscard]] std::optional<InternalValue> RestoreItems(const Value& value, const RenderContext& context) const;
    [[nodiscard]] InternalValue Restore(Value&& value, const RenderContext& context) const;
    [[nodiscard]] InternalValue Restore(const Value& value, const RenderContext& context) const;

    // A map, a list or a callable: what Restore may give back as an original
    [[nodiscard]] static bool MayBeRestored(const Value& value) noexcept
    {
        return value.GetIf<GenericMap>() != nullptr || value.GetIf<GenericList>() != nullptr || value.GetIf<ValuesList>() != nullptr || value.GetIf<UserCallable>() != nullptr;
    }

    // The containers the call was handed, ordered by accessor: made on the first lookup of a call
    // handed many, so that a list of them comes back in N log N
    mutable std::vector<HostCallExport> m_index;
    mutable bool m_indexed = false;
};

// What a host's call reads of the template's values while it runs (t_keepUndefinedExport); the outer call's again after
class KeepUndefinedScope
{
public:
    explicit KeepUndefinedScope(bool keep) noexcept
        : m_outer(std::exchange(t_keepUndefinedExport, keep))
    {
    }
    KeepUndefinedScope(const KeepUndefinedScope&) = delete;
    KeepUndefinedScope(KeepUndefinedScope&&) = delete;
    KeepUndefinedScope& operator=(const KeepUndefinedScope&) = delete;
    KeepUndefinedScope& operator=(KeepUndefinedScope&&) = delete;
    ~KeepUndefinedScope() { t_keepUndefinedExport = m_outer; }

private:
    bool m_outer;
};

// Expires the context a host's call was given when the call ends (host_call::EndContextMap)
class ContextEnd
{
public:
    explicit ContextEnd(const HostCallScope& scope) noexcept
        : m_scope(scope)
    {
    }
    ContextEnd(const ContextEnd&) = delete;
    ContextEnd(ContextEnd&&) = delete;
    ContextEnd& operator=(const ContextEnd&) = delete;
    ContextEnd& operator=(ContextEnd&&) = delete;
    ~ContextEnd()
    {
        host_call::EndContextMap(m_scope.contextMap);
    }

private:
    const HostCallScope& m_scope;
};

class LeaseEnd
{
public:
    explicit LeaseEnd(const std::shared_ptr<CallableLease>& lease)
        : m_lease(lease)
    {
    }
    LeaseEnd(const LeaseEnd&) = delete;
    LeaseEnd(LeaseEnd&&) = delete;
    LeaseEnd& operator=(const LeaseEnd&) = delete;
    LeaseEnd& operator=(LeaseEnd&&) = delete;
    ~LeaseEnd()
    {
        if (m_lease)
        {
            m_lease->isActive = false;
            if (m_lease->calledBack)
            {
                detail::InstallRenderLimits(m_lease->limits);
            }
        }
    }

private:
    const std::shared_ptr<CallableLease>& m_lease;
};

// A call back runs under the limits of the render that lent the callable, not of the host
// call's (a module's call installs its own), and keeps what it used of their budgets
class LentLimitsScope
{
public:
    explicit LentLimitsScope(CallableLease& lease)
        : m_lease(lease)
        , m_saved(detail::t_renderLimits)
    {
        lease.calledBack = true;
        detail::InstallRenderLimits(lease.limits);
    }
    LentLimitsScope(const LentLimitsScope&) = delete;
    LentLimitsScope(LentLimitsScope&&) = delete;
    LentLimitsScope& operator=(const LentLimitsScope&) = delete;
    LentLimitsScope& operator=(LentLimitsScope&&) = delete;
    ~LentLimitsScope()
    {
        m_lease.limits = detail::t_renderLimits;
        detail::InstallRenderLimits(m_saved);
    }

private:
    CallableLease& m_lease;
    detail::RenderLimits m_saved;
};

// The host's form of a lent template callable: called during the lease, on its thread, it runs
// the callable in the render that lent it, with its collector current; its result goes back as
// IntValue2Value gives it
struct LentCallable
{
    std::shared_ptr<CallableLease> lease;
    InternalValue callable;

    Value operator()(const UserCallableParams& params) const
    {
        // The thread first: it never changes, while another thread must not read isActive
        if (lease->thread != std::this_thread::get_id() || !lease->isActive)
        {
            ThrowExpired();
        }
        // Converted by value: the callable may keep an argument past the call (a namespace), so a view of the host's own
        // buffer is copied; what the host's call was handed comes back as itself
        const auto& scope = *lease->scope;
        const auto& lentContext = *lease->context;
        const auto own = [&scope, &lentContext](const Value& value) {
            if (auto text = OwnedTextOfView(value))
            {
                return std::move(*text);
            }
            if (value.GetIf<ValuesList>() || value.GetIf<ValuesMap>())
            {
                Value copy(value);
                OwnViews(copy);
                return scope.ToInternal(std::move(copy), lentContext);
            }
            return scope.ToInternal(value, lentContext);
        };
        CallParams callParams;
        for (const auto& [name, value] : params.args)
        {
            callParams.kwParams[name] = own(value);
        }
        if (const auto* posArgs = params.extraPosArgs.GetIf<ValuesList>())
        {
            for (const auto& arg : *posArgs)
            {
                callParams.posParams.push_back(own(arg));
            }
        }
        if (const auto* kwArgs = params.extraKwArgs.GetIf<ValuesMap>())
        {
            for (const auto& [name, arg] : *kwArgs)
            {
                callParams.kwParams[name] = own(arg);
            }
        }
        auto& context = *lease->context;
        const LentLimitsScope limits(*lease);
        const CycleCollector::Reentry collector(lease->collector);
        // A host may catch what the callable throws and go on: the scopes and views a failed
        // body left on the render's context go, as a HomeCall that switched would drop them
        const HomeCall::Restore restore(context);
        const auto& fn = *GetIf<Callable>(&callable);
        try
        {
            if (fn.GetType() == Callable::Type::Expression)
            {
                return IntValue2Value(fn.GetExpressionCallable()(callParams, context));
            }
            InternalValue result = RenderToString(context.GetRendererCallback(), [&](OutStream& stream) { fn.GetStatementCallable()(callParams, stream, context); });
            result.SetMarkup(ResultIsMarkup(fn, context));
            return IntValue2Value(result);
        }
        catch (...)
        {
            host_call::RethrowAsPublicError();
        }
    }

    [[noreturn]] static void ThrowExpired()
    {
        ErrorInfo::Data errorData;
        errorData.code = ErrorCode::TemplateExpired;
        errorData.srcLoc.line = 1;
        errorData.srcLoc.col = 1;
        errorData.extraParams.emplace_back(std::string("lent"));
        throw ErrorInfo(std::move(errorData));
    }
};

// The template callable `value` lent to a host's call made from `context` (CallableLease):
// out of line, as few calls pass one
JINJA2CPP_NOINLINE_INLINE Value LendToHost(const InternalValue& value, RenderContext& context, HostCallScope& scope)
{
    auto& lease = scope.lease;
    if (!lease)
    {
        lease = std::make_shared<CallableLease>(CallableLease{ &context, CycleCollector::Current(), std::this_thread::get_id(), detail::t_renderLimits, &scope });
    }
    return Value(UserCallable(LentCallable{ lease, value }, { ArgInfo(ArgInfo::VarArgs), ArgInfo(ArgInfo::VarKwArgs) }));
}

bool IsContainer(const InternalValue& value)
{
    const auto& data = detail::InternalValueAccess::Data(value);
    return std::holds_alternative<detail::MapHandle>(data) || std::holds_alternative<detail::ListHandle>(data);
}

// The members of a container a host's call was handed that are template callables (`loop.cycle`, a cycler's
// `next`, `ns.fn`, a macro in a dict or list) are lent under the call's lease, as the top-level arguments are. The
// container's export is wrapped by a view that reads through it with its frame current, so that converting a callable
// member lends it (HostCallableOf) instead of giving None. Only containers the template owns are wrapped: the host's
// own data holds no template callable. The frame holds the lease, which the call ends (LeaseEnd): a view the host
// keeps reads as an export does once the call is over
struct LendFrame
{
    std::shared_ptr<CallableLease> lease;
    HostCallScope* scope;
};

thread_local const LendFrame* t_lendFrame = nullptr;

// The read runs in the render that lent the container (docs/tasks/0407): its collector is the
// current one while the call runs, none once it ended. A template module's macro the host calls
// with the container, which reads it, does not take the render's data for the module's own: an
// export of the module's call would hold the render's list, and the module's copy of the
// container holding that export would hold the call's exports, which hold the copy
class LendFrameScope
{
public:
    explicit LendFrameScope(const LendFrame& frame)
        : m_saved(t_lendFrame)
        , m_frame(IsCurrent(frame) ? &frame : nullptr)
        , m_collector(m_frame ? frame.lease->collector : nullptr)
    {
        t_lendFrame = m_frame;
    }
    LendFrameScope(const LendFrameScope&) = delete;
    LendFrameScope(LendFrameScope&&) = delete;
    LendFrameScope& operator=(const LendFrameScope&) = delete;
    LendFrameScope& operator=(LendFrameScope&&) = delete;
    ~LendFrameScope() { t_lendFrame = m_saved; }

private:
    // The thread first: another thread must not read isActive
    static bool IsCurrent(const LendFrame& frame) noexcept { return frame.lease->thread == std::this_thread::get_id() && frame.lease->isActive; }

    const LendFrame* m_saved;
    const LendFrame* m_frame;
    CycleCollector::Reentry m_collector;
};

// `exported`, wrapped when it may hold template callables
Value LendMembers(Value&& exported, const LendFrame& frame);

class LendingMapView final : public IMapItemAccessor
{
public:
    LendingMapView(GenericMap inner, LendFrame frame)
        : m_inner(std::move(inner))
        , m_frame(std::move(frame))
    {
    }

    [[nodiscard]] size_t GetSize() const override { return Inner().GetSize(); }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override
    {
        const LendFrameScope scope(m_frame);
        auto value = Inner().Find(name);
        return value ? std::optional<Value>(LendMembers(std::move(*value), m_frame)) : std::nullopt;
    }
    [[nodiscard]] bool Contains(std::string_view name) const override { return Inner().Contains(name); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return Inner().HasValue(name); }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        auto value = Find(name);
        return value ? std::move(*value) : Value();
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return Inner().GetKeys(); }
    [[nodiscard]] bool EmptyIsNone() const override { return Inner().EmptyIsNone(); }
    [[nodiscard]] std::vector<std::pair<Value, Value>> GetItems() const override
    {
        const LendFrameScope scope(m_frame);
        auto items = Inner().GetItems();
        for (auto& item : items)
        {
            item.second = LendMembers(std::move(item.second), m_frame);
        }
        return items;
    }
    [[nodiscard]] const void* GetIdentity() const override { return Inner().GetIdentity(); }
    [[nodiscard]] const char* GetObjectClass() const override { return Inner().GetObjectClass(); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const LendingMapView*>(&other);
        return Inner().IsEqual(view ? view->Inner() : other);
    }

private:
    [[nodiscard]] const IMapItemAccessor& Inner() const { return *m_inner.GetAccessor(); }

    GenericMap m_inner;
    LendFrame m_frame;
};

class LendingEnumerator final : public IListEnumerator
{
public:
    LendingEnumerator(ListEnumeratorPtr inner, LendFrame frame)
        : m_inner(std::move(inner))
        , m_frame(std::move(frame))
    {
    }

    void Reset() override { m_inner->Reset(); }
    bool MoveNext() override { return m_inner->MoveNext(); }
    [[nodiscard]] Value GetCurrent() const override
    {
        const LendFrameScope scope(m_frame);
        return LendMembers(m_inner->GetCurrent(), m_frame);
    }
    [[nodiscard]] ListEnumeratorPtr Clone() const override
    {
        return IListItemAccessor::MakeEnumerator<LendingEnumerator>(m_inner->Clone(), m_frame);
    }
    ListEnumeratorPtr Move() override { return IListItemAccessor::MakeEnumerator<LendingEnumerator>(std::move(m_inner), m_frame); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* enumerator = dynamic_cast<const LendingEnumerator*>(&other);
        return enumerator != nullptr && m_inner->IsEqual(*enumerator->m_inner);
    }

private:
    ListEnumeratorPtr m_inner;
    LendFrame m_frame;
};

class LendingListView final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    LendingListView(GenericList inner, LendFrame frame)
        : m_inner(std::move(inner))
        , m_frame(std::move(frame))
    {
    }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return m_inner.GetAccessor()->GetIndexer() ? static_cast<const IIndexBasedAccessor*>(this) : nullptr; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override
    {
        auto inner = m_inner.GetAccessor()->CreateEnumerator();
        if (!inner)
        {
            return std::nullopt;
        }
        return IListItemAccessor::MakeEnumerator<LendingEnumerator>(std::move(*inner), m_frame);
    }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_inner.GetSize(); }
    [[nodiscard]] bool IsTuple() const override { return m_inner.IsTuple(); }
    [[nodiscard]] const char* GetViewClass() const override { return m_inner.GetViewClass(); }
    [[nodiscard]] const void* GetIdentity() const override { return m_inner.GetIdentity(); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* view = dynamic_cast<const LendingListView*>(&other);
        return m_inner.GetAccessor()->IsEqual(view ? *view->m_inner.GetAccessor() : other);
    }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        const LendFrameScope scope(m_frame);
        return LendMembers(m_inner.GetAccessor()->GetIndexer()->GetItemByIndex(idx), m_frame);
    }

private:
    GenericList m_inner;
    LendFrame m_frame;
};

// Whether the public view `map` or `list` is a template's own container, which may hold template callables
bool MayHoldTemplateCallables(const GenericMap& map)
{
    const auto* accessor = dynamic_cast<const IMapAccessor*>(map.GetAccessor());
    if (!accessor)
    {
        return false;
    }
    const bool isHost = accessor->GetHostObject() != nullptr;
    return !isHost && (accessor->GetObjectClass() != nullptr || accessor->GetMutableItems() != nullptr);
}

bool MayHoldTemplateCallables(const GenericList& list)
{
    const auto* view = dynamic_cast<const TupleExportView*>(list.GetAccessor());
    const auto* accessor = dynamic_cast<const IListAccessor*>(view ? view->Items().GetAccessor() : list.GetAccessor());
    return accessor != nullptr && !accessor->IsBorrowed() && accessor->GetRangeInfo() == nullptr;
}

// `exported` in a view that lends its callable members, whether or not it can hold any
Value WrapLending(Value&& exported, const LendFrame& frame)
{
    if (auto* map = exported.GetIf<GenericMap>(); map && map->GetAccessor())
    {
        return Value(GenericMap(std::make_shared<const LendingMapView>(std::move(*map), frame)));
    }
    if (auto* list = exported.GetIf<GenericList>(); list && list->IsValid())
    {
        return Value(GenericList(std::make_shared<const LendingListView>(std::move(*list), frame)));
    }
    return std::move(exported);
}

Value LendMembers(Value&& exported, const LendFrame& frame)
{
    const auto* map = exported.GetIf<GenericMap>();
    const auto* list = exported.GetIf<GenericList>();
    if ((map && map->GetAccessor() && MayHoldTemplateCallables(*map)) || (list && list->IsValid() && MayHoldTemplateCallables(*list)))
    {
        return WrapLending(std::move(exported), frame);
    }
    return std::move(exported);
}

// Whether a container argument is the template's own, which may hold template callables: decided on the
// engine's value, before any export is made. Inline: every container argument of a host's call asks it
bool MayHoldTemplateCallables(const InternalValue& container)
{
    if (const auto map = AsMap(container))
    {
        const auto* accessor = map->GetAccessor();
        return accessor != nullptr && !map->IsHost() && (accessor->GetObjectClass() != nullptr || accessor->GetMutableItems() != nullptr);
    }
    if (const auto list = AsList(container))
    {
        const auto* accessor = list->GetAccessor();
        return accessor != nullptr && !accessor->IsBorrowed() && !accessor->IsRange();
    }
    return false;
}

// An argument that is a container the template owns (MayHoldTemplateCallables), as the host gets it: its export,
// which lends its callable members. Out of line, as the host's own data takes none of it
JINJA2CPP_COLD_INLINE Value LendContainerToHost(const InternalValue& value, RenderContext& context, HostCallScope& scope)
{
    auto exported = scope.keepUndefined ? ToHostValue(value) : IntValue2Value(value);
    if (!scope.lease)
    {
        scope.lease = std::make_shared<CallableLease>(CallableLease{ &context, CycleCollector::Current(), std::this_thread::get_id(), detail::t_renderLimits, &scope });
    }
    return WrapLending(std::move(exported), LendFrame{ scope.lease, &scope });
}

// The host's form of an argument of a host's call made from `context`: a template callable is
// lent (LendToHost), the rest as IntValue2Value gives it
JINJA2CPP_HOT_INLINE Value ArgumentToHost(const InternalValue& value, RenderContext& context, HostCallScope& scope)
{
    if (const auto* callable = GetIf<Callable>(&value))
    {
        if (callable->GetKind() == Callable::UserCallable)
        {
            return IntValue2Value(value);
        }
        return LendToHost(value, context, scope);
    }
    if (MayHoldTemplateCallables(value))
    {
        return LendContainerToHost(value, context, scope);
    }
    if (scope.keepUndefined)
    {
        return ToHostValue(value);
    }
    return IntValue2Value(value);
}

// A template callable lent to a host's call that is still running on this thread for `context`
// (LentCallable): the callable itself, or null
const InternalValue* LentOriginal(const Value& value, const RenderContext& context)
{
    const auto* userCallable = value.GetIf<UserCallable>();
    if (!userCallable)
    {
        return nullptr;
    }
    const auto* lent = userCallable->callable.target<LentCallable>();
    // The thread first: another thread must not read isActive
    if (!lent || lent->lease->thread != std::this_thread::get_id() || !lent->lease->isActive || lent->lease->context != &context)
    {
        return nullptr;
    }
    return &lent->callable;
}

} // namespace

namespace host_call
{
const InternalValue* LentCallableOf(const UserCallable& callable) noexcept
{
    const auto* lent = callable.callable.target<LentCallable>();
    // The thread first: another thread must not read isActive
    if (!lent || lent->lease->thread != std::this_thread::get_id() || !lent->lease->isActive)
    {
        return nullptr;
    }
    return &lent->callable;
}
} // namespace host_call

namespace
{
const InternalValue* HostCallScope::Original(const Value& value, const RenderContext& context) const
{
    const void* accessor = nullptr;
    if (const auto* map = value.GetIf<GenericMap>())
    {
        accessor = detail::GenericAccessorAccess::Get(*map).get();
    }
    else if (const auto* list = value.GetIf<GenericList>())
    {
        accessor = detail::GenericAccessorAccess::Get(*list).get();
    }
    else
    {
        return LentOriginal(value, context);
    }
    return accessor ? FindExport(accessor) : nullptr;
}

// The accessor of the GenericMap or GenericList `value` holds, or null
const void* ExportedAccessor(const Value& value)
{
    if (const auto* map = value.GetIf<GenericMap>())
    {
        return detail::GenericAccessorAccess::Get(*map).get();
    }
    if (const auto* list = value.GetIf<GenericList>())
    {
        return detail::GenericAccessorAccess::Get(*list).get();
    }
    return nullptr;
}

// Calls `fn(accessor, original)` with each container among the parsed arguments `args` and the
// export of it in the host's parameters `params`
template<typename Fn>
void ForEachExport(const ParsedArguments& args, const UserCallableParams& params, const Fn& fn)
{
    for (const auto& [name, original] : args.args)
    {
        if (IsContainer(original))
        {
            auto exported = params.args.find(name);
            if (exported != params.args.end())
            {
                fn(ExportedAccessor(exported->second), &original);
            }
        }
    }
    if (const auto* kwArgs = params.extraKwArgs.GetIf<ValuesMap>())
    {
        for (const auto& [name, original] : args.extraKwArgs)
        {
            if (IsContainer(original))
            {
                auto exported = kwArgs->find(name);
                if (exported != kwArgs->end())
                {
                    fn(ExportedAccessor(exported->second), &original);
                }
            }
        }
    }
    if (const auto* posArgs = params.extraPosArgs.GetIf<ValuesList>(); posArgs && posArgs->size() == args.extraPosArgs.size())
    {
        for (size_t idx = 0; idx != posArgs->size(); ++idx)
        {
            if (IsContainer(args.extraPosArgs[idx]))
            {
                fn(ExportedAccessor((*posArgs)[idx]), &args.extraPosArgs[idx]);
            }
        }
    }
}

const InternalValue* HostCallScope::FindExport(const void* accessor) const
{
    if (!args || !params)
    {
        return nullptr;
    }
    // Few arguments: a scan, which costs nothing until a container comes back
    constexpr size_t scanLimit = 8;
    if (!m_indexed && args->args.size() + args->extraKwArgs.size() + args->extraPosArgs.size() <= scanLimit)
    {
        const InternalValue* found = nullptr;
        ForEachExport(*args, *params, [&](const void* exported, const InternalValue* original) {
            if (!found && exported == accessor)
            {
                found = original;
            }
        });
        return found;
    }
    if (!m_indexed)
    {
        ForEachExport(*args, *params, [&](const void* exported, const InternalValue* original) {
            if (exported)
            {
                m_index.push_back(HostCallExport{ exported, original });
            }
        });
        std::sort(m_index.begin(), m_index.end(), [](const HostCallExport& left, const HostCallExport& right) { return std::less<>()(left.accessor, right.accessor); });
        m_indexed = true;
    }
    const auto found = std::lower_bound(m_index.begin(), m_index.end(), accessor, [](const HostCallExport& item, const void* key) { return std::less<>()(item.accessor, key); });
    return found != m_index.end() && found->accessor == accessor ? found->original : nullptr;
}

// The template list of a list the host built of items it was handed, or null when none was
// (ident returning `[x]`): one level down, as nested exports are not recorded either
std::optional<InternalValue> HostCallScope::RestoreItems(const Value& value, const RenderContext& context) const
{
    const auto* list = value.GetIf<ValuesList>();
    if (!list || std::none_of(list->begin(), list->end(), [&](const Value& item) { return Original(item, context) != nullptr; }))
    {
        return {};
    }
    InternalValueList items;
    ReserveHint(items, list->size());
    for (const auto& item : *list)
    {
        const auto* original = Original(item, context);
        items.push_back(original ? *original : std::visit(visitors::InputValueConvertor(true, false), item.GetData()));
    }
    return InternalValue(ListAdapter::CreateAdapter(std::move(items)));
}

InternalValue HostCallScope::Restore(const Value& value, const RenderContext& context) const
{
    if (const auto* original = Original(value, context))
    {
        return *original;
    }
    if (auto items = RestoreItems(value, context))
    {
        return std::move(*items);
    }
    return std::visit(visitors::InputValueConvertor(true, false), value.GetData());
}

InternalValue HostCallScope::Restore(Value&& value, const RenderContext& context) const
{
    if (const auto* original = Original(value, context))
    {
        return *original;
    }
    if (auto items = RestoreItems(value, context))
    {
        return std::move(*items);
    }
    return Value2IntValue(std::move(value));
}

// The host's parameters of a call made from `context` with the arguments `args` parsed, which
// `scope` records point into
void PrepareUserCallableParams(const ParsedArguments& args, RenderContext& context, const std::vector<ArgumentInfo>& argsInfo, UserCallableParams& result, HostCallScope& scope, const host_call::CallSite* site)
{
    if (args.multipleValues)
    {
        // Python's TypeError; a missing argument still reaches the callable as paramsParsed == false
        throw TemplateRuntimeError("got multiple values for argument '" + args.multipleValues->name + "'");
    }
    if (!result.paramsParsed)
    {
        return;
    }

    bool asksForContext = false;
    for (const auto& argInfo : argsInfo)
    {
        if (argInfo.name.size() > 1 && argInfo.name[0] == '*')
        {
            asksForContext = asksForContext || argInfo.name == "*context";
            continue;
        }

        const auto* const p = args.args.find(argInfo.name);
        if (p == args.args.end())
        {
            result.args[argInfo.name] = IntValue2Value(argInfo.defaultVal);
            continue;
        }

        const auto& v = p->second;
        result.args[argInfo.name] = ArgumentToHost(v, context, scope);
    }

    ValuesMap extraKwArgs;
    for (const auto& [name, value] : args.extraKwArgs)
    {
        extraKwArgs[name] = ArgumentToHost(value, context, scope);
    }
    result.extraKwArgs = Value(std::move(extraKwArgs));

    ValuesList extraPosArgs;
    for (const auto& p : args.extraPosArgs)
    {
        extraPosArgs.push_back(ArgumentToHost(p, context, scope));
    }
    result.extraPosArgs = Value(std::move(extraPosArgs));
    auto contextMap = host_call::MakeContextMap(
        context, &scope,
        [](const InternalValue& value, RenderContext& ctx, void* callScope) { return ArgumentToHost(value, ctx, *static_cast<HostCallScope*>(callScope)); }, site);
    scope.contextMap = contextMap.handle;
    result.context = std::move(contextMap.map);
    if (asksForContext)
    {
        const auto* frame = context.GetTemplateFrame();
        result.site.templateName = frame ? frame->name : std::string_view();
        result.site.autoescape = context.IsAutoescape();
    }
}
} // namespace

namespace visitors
{

namespace
{
// The host's form of an engine global (PythonGlobal): converted back for a render it is the global, which the host's
// call cannot run outside one
struct PythonGlobalCall
{
    InternalValue global;
    std::string name;

    Value operator()(const UserCallableParams& /*params*/) const
    {
        ErrorInfo::Data errorData;
        errorData.code = ErrorCode::TemplateRuntimeError;
        errorData.srcLoc.line = 1;
        errorData.srcLoc.col = 1;
        errorData.extraParams.emplace_back("the engine's global " + name + " runs in a template only");
        errorData.extraParams.emplace_back(std::string("TypeError"));
        throw ErrorInfo(std::move(errorData));
    }
};

// The function of a callable converted from a jinja2::UserCallable, which Callable::IsSame
// reads the identity of
struct UserCallableBody
{
    UserCallable val;
    std::vector<ArgumentInfo> argsInfo;

    InternalValue operator()(const CallParams& params, RenderContext& context) const
    {
        HostCallScope scope;
        const LeaseEnd leaseEnd(scope.lease);
        scope.keepUndefined = val.keepUndefined;
        UserCallableParams ucParams;
        // Before ucParams goes: a context the host kept is expired while the call's own copy still holds it
        const ContextEnd contextEnd(scope);
        const KeepUndefinedScope keepUndefined(val.keepUndefined);
        // Kept for the call: the scope's records point into it
        const ParsedArguments args = helpers::ParseCallParams(argsInfo, params, ucParams.paramsParsed);
        PrepareUserCallableParams(args, context, argsInfo, ucParams, scope, host_call::SiteOf(params));
        scope.args = &args;
        scope.params = &ucParams;
        // Converted while the call's scope is live: what it was handed comes back as itself
        auto returned = CallHost(ucParams);
        InternalValue result;
        // A string view is copied once, into the engine's text: it may point into the call's arguments
        if (auto text = OwnedTextOfView(returned))
        {
            result = std::move(*text);
        }
        else
        {
            OwnViews(returned);
            result = scope.ToInternal(std::move(returned), context);
        }
        AfterHostCall();
        return result;
    }

    // The host's call: what it throws is a HostCallableFailure, unless the engine raised it (a
    // callable may call back into a template or a macro, which keeps its own error)
    [[nodiscard]] Value CallHost(const UserCallableParams& ucParams) const
    {
        try
        {
            return val.callable(ucParams);
        }
        catch (const std::bad_alloc&)
        {
            throw;
        }
        catch (const jinja2::detail::RenderFailure&)
        {
            throw;
        }
        catch (const jinja2::detail::HostCallableFailure&)
        {
            throw;
        }
        catch (const jinja2::Exception&)
        {
            throw;
        }
        catch (const UndefinedError&)
        {
            throw;
        }
        catch (const RecursionLimitError&)
        {
            throw;
        }
        catch (const ResourceLimitError&)
        {
            throw;
        }
        catch (const TemplateRuntimeError&)
        {
            throw;
        }
        catch (const IntegerOutOfRangeError&)
        {
            throw;
        }
        catch (const ErrorInfo&)
        {
            throw;
        }
        catch (const ErrorInfoW&)
        {
            throw;
        }
        // A failed call of a module's macro (Template::MakeModule): its error, located in the
        // module's template
        catch (const BadResultAccess<char>& failure)
        {
            throw ErrorInfo(failure.error());
        }
        catch (const BadResultAccess<wchar_t>& failure)
        {
            throw ErrorInfoW(failure.error());
        }
        catch (...)
        {
            throw jinja2::detail::HostCallableFailure(std::current_exception());
        }
    }
};
} // namespace

InputValueConvertor::result_t InputValueConvertor::ConvertUserCallable(const UserCallable& val)
{
    // The engine's own global a host named (PythonGlobal): the global itself
    if (const auto* global = val.callable.target<PythonGlobalCall>())
    {
        return global->global;
    }
    std::vector<ArgumentInfo> args;
    args.reserve(val.argsInfo.size());
    for (const auto& pi : val.argsInfo)
    {
        // By value: the default must not refer to val, which may not outlive the callable made here
        args.emplace_back(pi.paramName, pi.isMandatory, Value2IntValue(Value(pi.defValue)));
    }

    return InternalValue(Callable(Callable::UserCallable, UserCallableBody{ val, std::move(args) }));
}

} // namespace visitors

InternalValue MakeHostObjectCallable(std::function<Value(const UserCallableParams&)> call)
{
    // With the call site, which a host's callable that reads the context needs (Python's pass_context)
    UserCallable callable(std::move(call), { ArgInfo(ArgInfo::VarArgs), ArgInfo(ArgInfo::VarKwArgs), ArgInfo(ArgInfo::Context) });
    callable.keepUndefined = true;
    return visitors::InputValueConvertor::ConvertUserCallable(callable);
}

Value HostCallableOf(const Callable& callable)
{
    if (callable.GetKind() == Callable::UserCallable && callable.GetType() == Callable::Type::Expression)
    {
        if (const auto* body = callable.GetExpressionCallable().target<visitors::UserCallableBody>())
        {
            return Value(body->val);
        }
    }
    // A template callable met while the host reads a container its call was handed (LendMembers): lent
    if (const auto* frame = t_lendFrame; frame && callable.GetKind() != Callable::UserCallable)
    {
        return LendToHost(InternalValue(callable), *frame->lease->context, *frame->scope);
    }
    return Value();
}

std::optional<UserCallable> PythonGlobal(std::string_view pythonModule, std::string_view pythonQualname)
{
    auto global = PythonGlobalOf(pythonModule, pythonQualname);
    if (!global)
    {
        return std::nullopt;
    }
    return UserCallable(visitors::PythonGlobalCall{ std::move(*global), std::string(pythonQualname) }, { ArgInfo(ArgInfo::VarArgs), ArgInfo(ArgInfo::VarKwArgs) });
}

void TraverseBoxed(const KeyValuePair& pair, const TraverseFn& fn)
{
    TraverseValue(pair.key, fn);
    TraverseValue(pair.value, fn);
}

void TraverseBoxed(const Callable& callable, const TraverseFn& fn)
{
    // Another copy of the callable would hold them too, unseen; one the host let go of on another
    // thread has its reads ordered before ours: both counts are read with an acquire (docs/tasks/0339)
    if (callable.m_callable && callable.m_callable->use_count() == 1)
    {
        if (const auto* fnCall = std::get_if<Callable::ExpressionCallable>(&callable.GetCallable()))
        {
            if (const auto* bound = fnCall->target<BoundMethodCall>())
            {
                TraverseValue(bound->self, fn);
                TraverseValue(bound->object, fn);
            }
        }
    }
    if (callable.m_attributes.IsSole())
    {
        for (const auto& entry : *callable.m_attributes)
        {
            TraverseValue(entry.second, fn);
        }
    }
}

Callable::Identity Callable::GetIdentity() const
{
    if (m_boundSelf)
    {
        return { m_boundSelf, m_boundMethod, nullptr, 0 };
    }
    if (const auto* fnCall = std::get_if<ExpressionCallable>(&GetCallable()))
    {
        if (const auto* bound = fnCall->target<BoundMethodCall>())
        {
            return { nullptr, nullptr, bound, 0 };
        }
        if (m_kind == UserCallable)
        {
            if (const auto* body = fnCall->target<visitors::UserCallableBody>())
            {
                return { nullptr, nullptr, nullptr, detail::UserCallableAccess::Generation(body->val) };
            }
        }
    }
    return { m_callable.get(), nullptr, nullptr, 0 };
}

void Callable::NewRead() noexcept
{
    // Only uniqueness matters, so one counter per thread serves every render on it, a suspended one too (no
    // RenderThreadState entry); it wraps after 2^32 reads, and two reads that far apart, or two reads of a module's
    // method on two threads, may compare as one, which no template can observe in practice
    thread_local std::uint32_t reads = 0;
    m_read = ++reads;
}

std::optional<Callable> Callable::NewReadCopy(const InternalValue& object) const
{
    if (GetType() != Type::Expression)
    {
        return std::nullopt;
    }
    const auto* call = GetExpressionCallable().target<BoundMethodCall>();
    if (!call)
    {
        return std::nullopt;
    }
    // A holder shared by two boxes hides its receiver from the collector: a cycle through a stored `c.next` read would
    // outlive the render
    Callable read(*this);
    BoundMethodCall fresh(*call);
    fresh.object = object;
    read.m_callable = MakeHolder(ExpressionCallable(std::move(fresh)), 0);
    return read;
}

bool Callable::IsSame(const Callable& other) const
{
    if (m_boundSelf)
    {
        // One read of the method and its copies: a read makes the function anew (loop.cycle) or marks a stored one (NewRead)
        return m_callable == other.m_callable && m_read == other.m_read && m_boundSelf == other.m_boundSelf && m_boundMethod == other.m_boundMethod;
    }
    if (m_callable == other.m_callable)
    {
        return true;
    }
    // Each lookup of a user callable in the context may convert it anew
    if (m_kind != UserCallable || other.m_kind != UserCallable || GetType() != Type::Expression || other.GetType() != Type::Expression)
    {
        return false;
    }
    const auto* left = GetExpressionCallable().target<visitors::UserCallableBody>();
    const auto* right = other.GetExpressionCallable().target<visitors::UserCallableBody>();
    return left != nullptr && right != nullptr && left->val.IsEqual(right->val);
}

bool Callable::IsEqual(const Callable& other) const
{
    if (m_boundSelf)
    {
        // Each read of a method of one object equals the others, as Python's bound methods compare
        return m_boundSelf == other.m_boundSelf && m_boundMethod == other.m_boundMethod;
    }
    if (IsSame(other))
    {
        return true;
    }
    const auto left = GetIdentity();
    const auto right = other.GetIdentity();
    return left.call != nullptr && right.call != nullptr && left.call->invoke == right.call->invoke && SameMethodReceiver(left.call->self, right.call->self);
}

namespace detail
{
SuspensionMarks ValueSuspensionMarks() noexcept
{
    SuspensionMarks marks;
    marks.destroyDepth = t_pendingDestroy.depth;
    marks.pendingDestroy = t_pendingDestroy.size;
    marks.releaseDepth = t_pendingReleases.depth;
    marks.bridgingAccessor = g_bridgingAccessor;
    marks.lendFrame = t_lendFrame;
    marks.keepUndefinedExport = t_keepUndefinedExport;
    marks.callSite = host_call::CurrentSite();
    return marks;
}
} // namespace detail

namespace
{
std::atomic<bool> g_stableAddresses{ false };
} // namespace

const void* PrintedAddress(const void* address) noexcept
{
    static const char stable = 0;
    return g_stableAddresses.load(std::memory_order_relaxed) ? &stable : address;
}

void UseStableAddressesForTesting() noexcept
{
    g_stableAddresses.store(true, std::memory_order_relaxed);
}

} // namespace v2
} // namespace jinja2
