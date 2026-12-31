#ifndef JINJA2CPP_SRC_INTERNAL_VALUE_H
#define JINJA2CPP_SRC_INTERNAL_VALUE_H

#include "intrusive_ptr.h"
#include "loop_attr.h"
#include "recursion_guard.h"
#include "span.h"

#include <jinja2cpp/config.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/utils/ordered_map.h>
#include <jinja2cpp/value.h>
#include <jinja2cpp/value_ptr.h>


#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <string>
#include <utility>

#include "hash_map.h"

#include <optional>
#include <string_view>
#include <type_traits>
#include <variant>

#include <algorithm>
#include <array>
#include <atomic>
#include <functional>
#include <initializer_list>
#include <vector>

namespace jinja2
{
inline namespace v2
{

template<class T>
class ReferenceWrapper
{
public:
    using type = T;

    ReferenceWrapper(T& ref JINJA2CPP_LIFETIMEBOUND) noexcept // NOLINT(google-explicit-constructor)
        : m_ptr(std::addressof(ref))
    {
    }

    ReferenceWrapper(T&&) = delete;
    ReferenceWrapper(const ReferenceWrapper&) noexcept = default;
    ReferenceWrapper(ReferenceWrapper&&) noexcept = default;
    ~ReferenceWrapper() = default;

    // assignment
    ReferenceWrapper& operator=(const ReferenceWrapper& x) noexcept = default;
    ReferenceWrapper& operator=(ReferenceWrapper&& x) noexcept = default;

    // access
    [[nodiscard]] T& get() const noexcept
    {
        return *m_ptr;
    }

private:
    T* m_ptr;
};

class ValueObject;
class CellLink;

template<typename Fn>
class FunctionRef;
// Called with each object an object holds a reference to (ValueObject::Traverse)
using TraverseFn = FunctionRef<void(const ValueObject*)>;

namespace detail
{
// Deletes an object whose last reference went. A value nested as deep as a loop iterates
// would otherwise be deleted by as many nested destructors and overflow the stack
// (docs/tasks/0093): past a fixed depth the object waits on a per-thread list, which the
// outermost deletion empties in a loop, as CPython's "trashcan" does.
// Exported: intrusive_ptr_release calls it from code outside a shared library.
JINJA2CPP_EXPORT void DestroyValueObject(const ValueObject* obj) noexcept;

// The shared_ptr a generic container holds its accessor by, which the library reads to tell
// whether the container is the accessor's only owner (docs/tasks/0336)
struct GenericAccessorAccess
{
    static const std::shared_ptr<const IListItemAccessor>& Get(const GenericList& list) noexcept { return list.m_accessor; }
    static const std::shared_ptr<const IMapItemAccessor>& Get(const GenericMap& map) noexcept { return map.m_accessor; }
    // The accessor, which `map` no longer holds
    static std::shared_ptr<const IMapItemAccessor> Take(GenericMap& map) noexcept { return std::move(map.m_accessor); }
};

// The generation of a jinja2::UserCallable, which its copies share: UserCallable::IsEqual as a
// number, for a dict key (Callable::GetIdentity, docs/tasks/0212)
struct UserCallableAccess
{
    static uint64_t Generation(const UserCallable& callable) noexcept { return callable.m_counter; }
};
} // namespace detail

// A list value that is a Python iterator, not a sequence: the generator a lazy filter returns
// (map, select, batch, ...) or what reversed() makes of a sequence. It iterates as a list does
// but has no len(), reversed(), slices or list methods (docs/tasks/0383)
enum class IteratorKind : uint8_t
{
    None,
    Generator,
    ListReverse,
    TupleReverse,
    RangeIterator,
    DictReverseKey,
    // Generators named by the Jinja2 function that makes them, which their repr prints
    // (<generator object select_or_reject at 0x...>, docs/tasks/0387)
    SelectOrReject,
    MapGenerator,
    BatchGenerator,
    SliceGenerator,
    UniqueGenerator,
    ItemsGenerator,
    // Not iterators: the views dict.keys(), values() and items() return (docs/tasks/0489). They
    // have len(), `in` and reversed() but, as an iterator, no items, slices, list methods or
    // `+` and `*`; they print as dict_keys([...]) and compare as their own kind does. Last:
    // the kinds before them are iterators, true whatever they hold (BooleanEvaluator)
    DictKeys,
    DictValues,
    DictItems,
    // reversed() of dict_values and dict_items (docs/tasks/0496); of dict_keys, DictReverseKey
    DictReverseValue,
    DictReverseItem,
    // A Python set: what `-` of a dict_keys or dict_items view gives (docs/tasks/0523). A list of
    // distinct items, unordered to Python, that prints as {a, b} and behaves as the views do
    Set
};

// The base of every object a value owns: a long string, a list or map accessor, a pair, a
// callable, the info of an undefined value. Values share such objects through one
// IntrusivePtr (docs/tasks/0140), so the rest of a value is trivially copyable and
// copying it is a memcpy plus, for an owning value, one reference count increment. The
// objects are immutable once shared, apart from state their classes mark mutable; the count
// is atomic, as templates and their constants are shared by concurrent renders.
class ValueObject
{
public:
    ValueObject() = default;
    // A copy is a new object: its count starts at zero, and it is not charged, whatever the original was
    ValueObject(const ValueObject& other) noexcept
        : m_flags(other.m_flags)
        , m_bits(static_cast<uint8_t>(other.m_bits & CopiedBits))
    {
    }
    ValueObject(ValueObject&& other) noexcept
        : m_flags(other.m_flags)
        , m_bits(static_cast<uint8_t>(other.m_bits & CopiedBits))
    {
    }
    ValueObject& operator=(const ValueObject& other) noexcept
    {
        m_flags = other.m_flags;
        SetCopiedBits(static_cast<uint8_t>(other.m_bits & CopiedBits));
        return *this;
    }
    ValueObject& operator=(ValueObject&& other) noexcept
    {
        m_flags = other.m_flags;
        SetCopiedBits(static_cast<uint8_t>(other.m_bits & CopiedBits));
        return *this;
    }
    virtual ~ValueObject() = default;

    // Every object a render makes counts against its memory budget (maxRenderMemory, docs/tasks/0478): the loops,
    // callables, generators, anchors and undefined values a template keeps take more than the slot that holds them.
    // The size is the object's own, without what it allocates apart; StringObject and BigIntObject count their
    // characters themselves. An allocation function throws nothing but std::bad_alloc, so a render past its budget
    // fails at its next step. Never inlined: GCC's -Wmismatched-new-delete takes ::operator new inlined into a
    // new-expression for a mismatch with this operator delete.
    // Exported, as code outside a shared library makes and frees objects
    JINJA2CPP_EXPORT JINJA2CPP_NOINLINE static void* operator new(std::size_t size);
    JINJA2CPP_EXPORT JINJA2CPP_NOINLINE static void operator delete(void* ptr, std::size_t size) noexcept;

    // NOLINTNEXTLINE(readability-identifier-naming): the name boost::intrusive_ref_counter uses
    [[nodiscard]] unsigned use_count() const noexcept { return m_refCount.load(std::memory_order_acquire); }

    // An object with state of its own that each copy of the value must not share (a
    // generator's iteration): copying the value clones it (IListAccessor::Clone)
    [[nodiscard]] bool ClonesOnCopy() const noexcept { return (m_flags & CloneFlag) != 0; }
    // The object InternalValue::SetParentData makes: it keeps the value's own object and the
    // value it was taken from alive
    [[nodiscard]] bool IsAnchor() const noexcept { return (m_flags & AnchorFlag) != 0; }
    // Whether Traverse may visit something: the cycle collector skips the other objects
    // (strings, numbers, host adapters) without a call
    [[nodiscard]] bool IsTraversable() const noexcept { return (m_flags & TraverseFlag) != 0; }
    // An adapter of an environment's global, which the thread's snapshot of the globals keeps
    // across renders: a render's write to it never outlives the render (docs/tasks/0211, 0331)
    [[nodiscard]] bool IsGlobalData() const noexcept { return (m_bits & GlobalBit) != 0; }
    // Marks the object as IsGlobalData says, before anything else shares it
    void MarkGlobalData() noexcept { m_bits |= GlobalBit; }
    // The kind of a list accessor that is a Python iterator (ListAdapter::CreateIterator), None for others;
    // kept in the flags so that indexing a list reads it without a virtual call
    [[nodiscard]] IteratorKind GetIteratorKind() const noexcept { return static_cast<IteratorKind>((m_flags & IteratorMask) >> IteratorShift); }
    // Whether the object is the list accessor of a range() (IListAccessor::GetRangeInfo), so that
    // an operator on two lists tells a range without a virtual call (docs/tasks/0401)
    [[nodiscard]] bool IsRange() const noexcept { return (m_bits & RangeBit) != 0; }
    // Whether the object is a list adapter of the host's data (IListAccessor::IsBorrowed), so that a host's call tells
    // the host's list from the template's own without a virtual call
    [[nodiscard]] bool IsBorrowedList() const noexcept { return (m_bits & BorrowedBit) != 0; }
    // Whether the maker counted the object's variable part against a render's memory budget, so that freeing it gives
    // the bytes back (docs/tasks/0483): a string, a big integer or a list's storage made while a budget was active
    // (MarkCharged), not one made without a budget or under UncountedMemoryScope. Never copied, and no constructor
    // reads the budget: the maker marks the object where it charges
    [[nodiscard]] bool IsCharged() const noexcept { return (m_bits & ChargedBit) != 0; }
    // The thread's snapshot of the globals reaches the object: a global's own adapter, or an item
    // in the block of item adapters such an adapter reads now, whose link to a cell is listed in
    // the cell (CellLink, docs/tasks/0346). Set before the object is shared; cleared on the
    // render's thread when the block is let go of. Not copied: a copy is another adapter
    [[nodiscard]] bool IsInSnapshot() const noexcept { return m_inSnapshot; }
    void MarkInSnapshot() noexcept { m_inSnapshot = true; }

    // The cycle collector's view of the object (docs/tasks/0251), as CPython's tp_traverse
    // and tp_clear: Traverse passes fn each object this one holds a reference to, once per
    // reference, and only the references the object alone holds: one that another object
    // shares unseen (a std::function capture, storage another accessor shares) is left
    // out, so that what it reaches counts as held from outside. Clear drops the values of
    // an object that owns mutable storage alone (a list, dict or namespace the template
    // made), which breaks a cycle through it; the other objects keep theirs. Both run at
    // the end of a render, with no other code using the objects
    virtual void Traverse(const TraverseFn& /*fn*/) const {}
    virtual void Clear() const noexcept {}

    // IntrusivePtr's hooks
    // NOLINTNEXTLINE(readability-identifier-naming)
    friend void intrusive_ptr_add_ref(const ValueObject* obj) noexcept { obj->m_refCount.fetch_add(1, std::memory_order_relaxed); }
    // A reference to an object that another thread may be letting go of, which the caller knows not to be freed yet
    // (KeptLoops): false when the last reference has gone, and then none is taken
    [[nodiscard]] bool TryAddRef() const noexcept
    {
        auto count = m_refCount.load(std::memory_order_relaxed);
        while (count != 0)
        {
            if (m_refCount.compare_exchange_weak(count, count + 1, std::memory_order_acquire, std::memory_order_relaxed))
            {
                return true;
            }
        }
        return false;
    }
    // NOLINTNEXTLINE(readability-identifier-naming)
    friend void intrusive_ptr_release(const ValueObject* obj) noexcept
    {
        if (obj->m_refCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            detail::DestroyValueObject(obj);
        }
    }

protected:
    void SetClonesOnCopy(bool clones = true) noexcept { m_flags = clones ? static_cast<uint8_t>(m_flags | CloneFlag) : static_cast<uint8_t>(m_flags & ~CloneFlag); }
    void SetAnchor() noexcept { m_flags |= AnchorFlag; }
    // Set by the constructor of a class whose Traverse visits something
    void SetTraversable() noexcept { m_flags |= TraverseFlag; }
    void SetInSnapshot(bool inSnapshot) const noexcept { m_inSnapshot = inSnapshot; }
    // Set by the constructor, before anything shares the object
    void SetIteratorKind(IteratorKind kind) noexcept { m_flags = static_cast<uint8_t>((m_flags & ~IteratorMask) | (static_cast<uint8_t>(kind) << IteratorShift)); }
    // Set by the constructor of a range()'s accessor
    void SetRange() noexcept { m_bits |= RangeBit; }
    // Set by the constructor of a list adapter of the host's data
    void SetBorrowed() noexcept { m_bits |= BorrowedBit; }
    // Set by the maker, in the branch that charged the object's memory (docs/tasks/0483)
    void MarkCharged() noexcept { m_bits |= ChargedBit; }
    // Gives up the claim to credit the object's bytes when it is freed, for an owner that credited them itself
    // (BigIntObject::ForgetCharge)
    void ClearCharged() noexcept { m_bits = static_cast<uint8_t>(m_bits & ~ChargedBit); }

private:
    static constexpr uint8_t CloneFlag = 1;
    static constexpr uint8_t AnchorFlag = 2;
    static constexpr uint8_t TraverseFlag = 4;
    // Five bits: the dict views and their reverse iterators took the sixteenth kind (docs/tasks/0496)
    static constexpr uint8_t IteratorShift = 3;
    static constexpr uint8_t IteratorMask = 0xF8;
    static constexpr uint8_t RangeBit = 1;
    static constexpr uint8_t BorrowedBit = 2;
    static constexpr uint8_t ChargedBit = 4;
    // In m_bits, which has room, so that the iterator kind takes five bits of m_flags
    static constexpr uint8_t GlobalBit = 8;
    // What a copy of the object keeps: m_flags whole and these bits
    static constexpr uint8_t CopiedBits = BorrowedBit | GlobalBit;
    void SetCopiedBits(uint8_t bits) noexcept { m_bits = static_cast<uint8_t>((m_bits & ~CopiedBits) | bits); }
    mutable std::atomic<unsigned> m_refCount{ 0 };
    uint8_t m_flags = 0;
    // In the padding after m_flags, so that the object keeps its size
    mutable bool m_inSnapshot = false;
    // RangeBit, BorrowedBit, ChargedBit and GlobalBit
    uint8_t m_bits = 0;
};
// The flags and bits share the padding after the count: every value's object stays this size
static_assert(sizeof(ValueObject) <= sizeof(void*) + sizeof(unsigned) + 4, "ValueObject grew");

using ValueObjectPtr = IntrusivePtr<const ValueObject>;

// Makes a refcounted object: no call site writes `new`
template<typename T, typename... Args>
IntrusivePtr<T> MakeRef(Args&&... args)
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): owned by the intrusive pointer from here on
    return IntrusivePtr<T>(new T(std::forward<Args>(args)...));
}

struct KeyValuePair;
class Callable;

// What a boxed pair or callable holds, for ValueBox::Traverse (internal_value.cpp)
void TraverseBoxed(const KeyValuePair& pair, const TraverseFn& fn);
void TraverseBoxed(const Callable& callable, const TraverseFn& fn);

// An object of a type a value holds by reference (a pair, a callable, a renderer)
template<typename T>
class ValueBox final : public ValueObject
{
public:
    explicit ValueBox(T&& value)
        : m_value(std::move(value))
    {
        if constexpr (IsTraversed)
        {
            SetTraversable();
        }
    }

    [[nodiscard]] const T& Get() const noexcept { return m_value; }

    void Traverse(const TraverseFn& fn) const override
    {
        if constexpr (IsTraversed)
        {
            TraverseBoxed(m_value, fn);
        }
    }

private:
    // A renderer holds no template value
    static constexpr bool IsTraversed = std::is_same_v<T, KeyValuePair> || std::is_same_v<T, Callable>;

    T m_value;
};

#ifdef _MSC_VER
#define JINJA2CPP_COLD_INLINE __declspec(noinline) inline
#define JINJA2CPP_OUTLINE_INLINE __declspec(noinline) inline
#define JINJA2CPP_HOT_INLINE __forceinline
#else
#define JINJA2CPP_COLD_INLINE __attribute__((noinline, cold)) inline
#define JINJA2CPP_OUTLINE_INLINE __attribute__((noinline)) inline
#define JINJA2CPP_HOT_INLINE inline __attribute__((always_inline))
#endif

// Holds a value whose type is incomplete where InternalValue is declared (a pair or a
// callable), in the box a value of it then shares: copying or moving it never allocates
template<typename T>
class RecursiveWrapper
{
public:
    RecursiveWrapper(const T& value) // NOLINT(google-explicit-constructor)
        : m_data(Make(T(value)))
    {}

    RecursiveWrapper(T&& value) // NOLINT(google-explicit-constructor)
        : m_data(Make(std::move(value)))
    {}

    [[nodiscard]] const T& GetValue() const { return m_data->Get(); }
    [[nodiscard]] const IntrusivePtr<const ValueBox<T>>& GetBox() const& noexcept { return m_data; }
    [[nodiscard]] IntrusivePtr<const ValueBox<T>> GetBox() && noexcept { return std::move(m_data); }

private:
    // Out of line: making a pair or callable is rare on hot paths, and inlining the
    // allocation into every function that returns one (loop attributes, filters) pushes
    // those functions past the inliner's budget
    static JINJA2CPP_COLD_INLINE IntrusivePtr<const ValueBox<T>> Make(T&& value) { return MakeRef<ValueBox<T>>(std::move(value)); }

    IntrusivePtr<const ValueBox<T>> m_data;
};

template<typename T>
auto MakeWrapped(T&& val)
{
    return RecursiveWrapper<std::decay_t<T>>(std::forward<T>(val));
}

using ValueRef = ReferenceWrapper<const Value>;
using TargetString = std::variant<std::string, std::wstring>;
using TargetStringView = std::variant<std::string_view, std::wstring_view>;

class ListAdapter;
class MapAdapter;
class RenderContext;
class OutStream;
struct CallParams;
class IRendererBase;

// What a missing name, attribute or item evaluates to (Python's Undefined). It is the
// default alternative, so every lookup miss and error path that returns InternalValue()
// is undefined, while NoneValue is Python's None. A named lookup miss carries info
// (src/undefined.h): what was missing and the undefined policy that decides how its uses
// fail. Without info (internal error paths) it behaves like Python's default Undefined
// that is only printed or tested.
struct UndefinedInfo;
// The info is owned by the value, which shares it (UndefinedInfo is a ValueObject)
struct UndefinedValue
{
    const UndefinedInfo* info = nullptr;
    // Set only in a Slot that holds no value (slot_frame.h)
    bool unbound = false;
    // Bound by a frame as it starts, for a name it stores later (BindUndefinedStatement): a
    // block, or a template included or imported with context, passes over it to the value
    // outside, as Jinja2 hands those only the names already stored (docs/tasks/0201)
    bool atEntry = false;
    // The low bits of the hash of the name it is bound to, so that a copy stored under another
    // name, which Jinja2 sees undefined, is not passed over
    std::uint32_t entryHash = 0;
};

inline bool operator==(const UndefinedValue&, const UndefinedValue&)
{
    return true;
}

inline bool operator!=(const UndefinedValue&, const UndefinedValue&)
{
    return false;
}

class InternalValue;

// What a value is, whatever represents it: code outside internal_value.* tells values apart
// by it rather than by the alternatives of the value's storage (docs/tasks/0140)
enum class ValueKind : uint8_t
{
    Undefined,
    None,
    Bool,
    // Narrow or wide, owned or viewed
    String,
    Int,
    Double,
    // A host value the template reads without converting it
    HostValue,
    List,
    Map,
    KeyValuePair,
    Callable,
    Renderer,
    // An int outside int64, as Python's int (docs/tasks/0270): never one that fits int64
    BigInt
};

struct IListAccessor;
struct IMapAccessor;

namespace detail
{
// What a value holds in place (docs/tasks/0140): every alternative is trivially copyable, so
// copying a value never dispatches on its kind. A value that owns something holds a typed
// pointer to it here and shares the object (InternalValue::m_obj), which keeps it alive.

// The flag of a string value marked as Python's Markup, in the last byte of each string kind
inline constexpr uint8_t MarkupFlag = 0x80;

// A string short enough to keep in place: 15 narrow characters, as many as std::string keeps
// without allocating, or 3 (7 on Windows) wide ones
template<typename CharT>
struct SmallString
{
    static constexpr size_t Capacity = 15 / sizeof(CharT);
    std::array<CharT, Capacity> chars;
    // The size in the low bits, MarkupFlag in the top one
    uint8_t meta;

    [[nodiscard]] std::basic_string_view<CharT> View() const noexcept { return { chars.data(), static_cast<size_t>(meta & 0x0F) }; }
};

// A string the value owns in a StringObject
template<typename CharT>
struct StringObject;

template<typename CharT>
struct HeapString
{
    const StringObject<CharT>* object;
    std::array<uint8_t, 7> pad;
    uint8_t meta;
};

// Text the value does not own (an item of a host list or map read in place). Views longer
// than 2^32-1 characters are stored as owned strings instead
template<typename CharT>
struct StringView
{
    const CharT* data;
    uint32_t size;
    std::array<uint8_t, 3> pad;
    uint8_t meta;

    [[nodiscard]] std::basic_string_view<CharT> View() const noexcept { return { data, size }; }
};

// A list or a map: the accessor, which the value's object keeps alive (it is that object, or
// part of it)
struct ListHandle
{
    const IListAccessor* accessor;
    bool isTuple;
};

struct MapHandle
{
    const IMapAccessor* accessor;
    // The accessor is a host object's (host_object.h): in the value, so that a native map
    // tells it is none without a virtual call
    bool isHost;
};

// A pair, a callable or a renderer, in a ValueBox
template<typename T>
struct BoxHandle
{
    const T* value;
};

using RendererPtr = std::shared_ptr<IRendererBase>;

// An integer outside int64, in a BigIntObject (docs/tasks/0270)
struct BigIntObject;

struct BigIntHandle
{
    const BigIntObject* object;
};

using ValueStorage = std::variant<
    UndefinedValue,
    NoneValue,
    bool,
    int64_t,
    double,
    SmallString<char>,
    SmallString<wchar_t>,
    HeapString<char>,
    HeapString<wchar_t>,
    StringView<char>,
    StringView<wchar_t>,
    ValueRef,
    ListHandle,
    MapHandle,
    BoxHandle<KeyValuePair>,
    BoxHandle<Callable>,
    BoxHandle<RendererPtr>,
    BigIntHandle>;

static_assert(std::is_trivially_copyable_v<ValueStorage>, "copying a value must not dispatch on its kind");
static_assert(sizeof(ValueStorage) <= 24);
} // namespace detail

// CPython's limit on converting an integer to or from decimal text (sys.get_int_max_str_digits())
constexpr size_t MaxIntStrDigits = 4300;
// The widest integer that is not huge (docs/tasks/0543): a huge integer, of more bits, keeps its
// magnitude in binary words, as it has more than MaxIntStrDigits digits and so no printable
// decimal form. At most 14285 bits is at most 4301 digits, and more is always past 4300
constexpr size_t HugeBigIntBits = 14285;

// What a visitor receives for an integer outside int64 (docs/tasks/0270): a view of a value's
// BigIntObject, which the value keeps alive, or of decimal text with no object (FromText).
// Read it only through its accessors: a huge integer (docs/tasks/0543) keeps a binary form
// and may have no decimal one, so code that needs the decimal of any integer uses WithDecimal
// (big_int.h)
class BigIntView
{
public:
    // A view of a value's object; defined after BigIntObject
    explicit BigIntView(const detail::BigIntObject& object) noexcept;
    // A view of decimal text ("-" and digits, no leading zero, outside int64) that the caller
    // keeps alive, with no object. Never a huge integer: a precondition caps it at
    // MaxIntStrDigits digits (docs/tasks/0543 B2)
    [[nodiscard]] JINJA2CPP_EXPORT static BigIntView FromText(std::string_view decimal);

    // The value's object, which a copy of the integer may share; null for a view of text
    [[nodiscard]] const detail::BigIntObject* Object() const noexcept { return m_object; }
    // -1 or 1: a big integer is never zero
    [[nodiscard]] int Sign() const noexcept { return m_negative ? -1 : 1; }
    // Whether the integer has more than HugeBigIntBits bits, and so binary words; defined after BigIntObject
    [[nodiscard]] bool IsHuge() const noexcept;
    // The magnitude of a huge integer in base 2^32, least significant word first, the top word
    // not zero; empty for an integer that is not huge. Defined after BigIntObject
    [[nodiscard]] Span<const uint32_t> Words() const noexcept;
    // The canonical decimal form the integer keeps ("-" and digits), for the operations that
    // read the digits of an integer that is not huge; empty for a huge integer made from its
    // binary form, which keeps none
    [[nodiscard]] std::string_view InlineDecimal() const noexcept { return m_decimal; }

private:
    BigIntView(const detail::BigIntObject* object, std::string_view decimal, bool negative) noexcept
        : m_object(object)
        , m_decimal(decimal)
        , m_negative(negative)
    {
    }

    const detail::BigIntObject* m_object;
    std::string_view m_decimal;
    bool m_negative;
};

using InternalValueRef = ReferenceWrapper<InternalValue>;
using InternalValueList = std::vector<InternalValue>;

// The most items a list, or characters a string, may hold when an operation builds it in
// one go. range() reports up to 2^64 items without storing them, and reserving that many
// asks for terabytes, which ASan aborts on (docs/tasks/0097). Python fails such a list with
// MemoryError; Jinja2C++ reports it before allocating. 2^26 list items take 2 GB, which is
// what the fuzz jobs' memory limit allows in one allocation (docs/tasks/0185).
constexpr size_t MaxSequenceSize = size_t{ 1 } << 26;

static_assert(detail::RenderLimits{}.maxSequenceSize == MaxSequenceSize);

[[noreturn]] void ThrowSequenceTooLong(uint64_t size, const char* what);

// Throws ResourceLimitError when an operation is about to build a sequence longer than
// MaxSequenceSize, or than the render's Settings::Limits::maxSequenceSize when that is lower
// (then naming the field)
inline void CheckSequenceSize(uint64_t size, const char* what)
{
    if (size > detail::t_renderLimits.maxSequenceSize)
    {
        ThrowSequenceTooLong(size, what);
    }
}

// A template so that reserve() is instantiated where it is called, with InternalValue complete
template<typename List>
void ReserveHint(List& list, size_t size)
{
    CheckSequenceSize(size, "a list");
    CheckRenderMemoryFits(std::uint64_t{ size } * sizeof(typename List::value_type));
    list.reserve(size);
}

// Makes room for `size` items in a list the template owns and counts the slots it adds against the
// render's memory budget (docs/tasks/0459), before they are allocated; grows as push_back does
template<typename List>
void ReserveCounted(List& list, size_t size)
{
    const auto capacity = list.capacity();
    if (size <= capacity)
    {
        return;
    }
    const auto newCapacity = std::max(size, capacity * 2);
    ChargeRenderMemory(std::uint64_t{ newCapacity - capacity } * sizeof(typename List::value_type));
    list.reserve(newCapacity);
}

// Mappings a template can iterate (dict literals, kwargs) keep insertion order, as Python
// dicts do; scopes and other lookup-only maps stay InternalValueMap (docs/tasks/0031)
using InternalDict = OrderedMap<std::string, InternalValue>;

// A dict with Python's keys: any hashable value, over the string keys of InternalDict (template_dict.h)
class TemplateDict;


struct IListAccessor;
struct IListAccessorEnumerator;
using ListAccessorEnumeratorPtr = types::ValuePtr<IListAccessorEnumerator>;
struct IListAccessorEnumerator : virtual IComparable
{
    ~IListAccessorEnumerator() override = default;

    virtual void Reset() = 0;

    virtual bool MoveNext() = 0;
    [[nodiscard]] virtual InternalValue GetCurrent() const = 0;
    // What a step of MoveNextPair gave
    enum class PairStep : unsigned char
    {
        End,  // no item is left
        Pair, // the two items of a pair
        Item  // an item that is no pair the walk can take apart, in `first`: the loop unpacks it as any other
    };
    // Whether MoveNextPair can step the walk: its items are pairs, as an item of dict.items() is, or may be, as those of a
    // host's iterator are, which a loop over two names takes apart without the pair being made (docs/tasks/0673, 0713)
    [[nodiscard]] virtual bool YieldsPairs() const { return false; }
    // Moves to the next item and gives its two items, the item itself not made. Only for a walk that YieldsPairs, and
    // stepped by MoveNextPair alone: GetCurrent has no item after it
    virtual PairStep MoveNextPair(InternalValue& first, InternalValue& second);

    [[nodiscard]] virtual std::optional<ListAccessorEnumeratorPtr> Clone() const = 0;
    virtual std::optional<ListAccessorEnumeratorPtr> Transfer() = 0;
    // Points the enumerator at the start of `list`, so that a loop entered again reuses it
    // instead of allocating another (docs/tasks/0133); null lets go of the list it was
    // on. False when it cannot enumerate that list: the caller makes a new one
    virtual bool Rebind(const IListAccessor* /*list*/) { return false; }
    /*
    struct Cloner
    {
        Cloner() = default;

        IListAccessorEnumerator* operator()(const IListAccessorEnumerator &x) const
        {
            return x.Clone();
        }

        IListAccessorEnumerator* operator()(IListAccessorEnumerator &&x) const
        {
            return x.Transfer();
        }
    };
    */
};

using ListAccessorEnumeratorPtr = types::ValuePtr<IListAccessorEnumerator>;

static_assert(static_cast<uint8_t>(IteratorKind::Set) < 32, "IteratorKind fits five bits of ValueObject's flags");

// The Python type of an iterator (generator, list_reverseiterator, ...), null for None and a dict view
const char* IteratorTypeName(IteratorKind kind) noexcept;
// The Python type of a dict view (dict_keys, dict_values, dict_items) or a set, null for the other kinds
const char* DictViewTypeName(IteratorKind kind) noexcept;
// Whether lists of `kind` are Python sets: dict_keys, dict_items and set compare as sets and have `-` (docs/tasks/0523)
constexpr bool IsSetKind(IteratorKind kind) noexcept
{
    return kind == IteratorKind::DictKeys || kind == IteratorKind::DictItems || kind == IteratorKind::Set;
}
// The function a generator's repr names (select_or_reject); null for the other kinds
const char* GeneratorFunctionName(IteratorKind kind) noexcept;

// The arguments of a range() call, kept so that the range prints as range(0, 3)
struct RangeInfo
{
    int64_t start;
    int64_t stop;
    int64_t step;
};

// A non-owning reference to a callable: a callback that does not outlive the call, without
// the allocation and indirection of std::function (declared above ValueObject)
template<typename R, typename... Args>
class FunctionRef<R(Args...)>
{
public:
    template<typename F, typename = std::enable_if_t<!std::is_same_v<std::decay_t<F>, FunctionRef>>>
    // NOLINTNEXTLINE(google-explicit-constructor,bugprone-forwarding-reference-overload,cppcoreguidelines-missing-std-forward): binds like a function parameter, keeps only the address
    FunctionRef(F&& fn JINJA2CPP_LIFETIMEBOUND) noexcept
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): restored by the cast in m_call
        : m_obj(const_cast<void*>(static_cast<const void*>(std::addressof(fn))))
        , m_call([](void* obj, Args... args) -> R { return (*static_cast<std::remove_reference_t<F>*>(obj))(std::forward<Args>(args)...); })
    {
    }

    R operator()(Args... args) const { return m_call(m_obj, std::forward<Args>(args)...); }

private:
    using Thunk = R (*)(void*, Args...);
    void* m_obj;
    Thunk m_call;
};

class SetIndex;

struct IListAccessor : ValueObject
{

    [[nodiscard]] virtual std::optional<size_t> GetSize() const = 0;
    [[nodiscard]] virtual std::optional<InternalValue> GetItem(int64_t idx) const = 0;
    [[nodiscard]] virtual std::optional<ListAccessorEnumeratorPtr> CreateListAccessorEnumerator() const = 0;
    // Passes the items to fn in order until it returns false. By default through an
    // enumerator; an indexed list reads its items directly
    using ItemVisitor = FunctionRef<bool(InternalValue&&)>;
    virtual void ForEach(ItemVisitor fn) const;
    [[nodiscard]] virtual GenericList CreateGenericList() const = 0;
    [[nodiscard]] virtual bool ShouldExtendLifetime() const = 0;
    // The object behind the list: the same for two accessors that share their data, so
    // printing can tell a list that contains itself
    [[nodiscard]] virtual const void* GetIdentity() const { return this; }
    // Set only for the lists made by range()
    [[nodiscard]] virtual const RangeInfo* GetRangeInfo() const { return nullptr; }
    // The items of a list the template owns (shared by every copy of the value, as a
    // Python list is), so that methods like append() can change them; null for borrowed
    // and computed lists (docs/tasks/0020)
    [[nodiscard]] virtual InternalValueList* GetMutableItems() const { return nullptr; }
    // Whether a budget counted the storage GetMutableItems returns when it was made, so that its buffer is given back
    // when it is replaced (docs/tasks/0483)
    [[nodiscard]] virtual bool ItemsCharged() const { return false; }
    // The hash index beside the items of the engine's set (IteratorKind::Set, set_index.h, docs/tasks/0561); null for
    // every other list
    [[nodiscard]] virtual SetIndex* GetSetIndex() const { return nullptr; }
    // A set's items as its methods change them, with the slots they erased, which the index counts and every other
    // read closes up first (GetMutableItems, docs/tasks/0587); null for every other list
    [[nodiscard]] virtual InternalValueList* GetSetSlots() const { return nullptr; }
    // Whether GetMutableItems gives items, without what giving them costs (a set's close-up of its erased slots)
    [[nodiscard]] virtual bool HasMutableItems() const { return GetMutableItems() != nullptr; }
    // Whether len() can change while the render runs: a list the template owns (GetMutableItems),
    // or a host's list that the template changes through the host's own methods (a Python
    // list's append). Then loop.length is len() at its first read, as Jinja2's (docs/tasks/0390)
    [[nodiscard]] virtual bool HasLiveSize() const { return GetMutableItems() != nullptr; }
    // Whether this accessor alone holds the items GetMutableItems returns, so that releasing
    // them through it cannot change a list anything else sees (CycleCollector, docs/tasks/0110)
    [[nodiscard]] virtual bool OwnsMutableItemsAlone() const { return false; }
    // A list of the host's data takes `copy`, the template's copy of its items, as the render's
    // cell that every adapter of the same data reads and writes from now on, and GetMutableItems
    // gives its items; false for the other lists, and outside a render (docs/tasks/0049).
    // `self` is the value whose accessor this is
    virtual bool AdoptCopy(const InternalValue& /*self*/, const InternalValue& /*copy*/) const { return false; }
    // Whether the list is the host's data, which a write in the render changes for every name of
    // it (AdoptCopy), so that list() must copy it
    [[nodiscard]] bool IsBorrowed() const noexcept { return IsBorrowedList(); }
    // The link of an adapter of the host's data to the render's copy of it (borrowed_cells.h);
    // null for the other lists
    [[nodiscard]] virtual const CellLink* GetCellLink() const { return nullptr; }
    // Whether something besides the adapter's own copy of the data can lend it to a later call of
    // a template module, which must then see what this call wrote: the host's copy of a generic
    // container (docs/tasks/0336). Asked of the data an adapter owns (BorrowedCell::FindHolders)
    [[nodiscard]] virtual bool MayBeLentAgain() const noexcept { return false; }
    // The host's data an adapter of it lends, as the host sees it, without a look at the link
    // (a value a template module's call handed out, CallExports); CreateGenericList for the
    // other lists
    [[nodiscard]] virtual GenericList CreateHostGenericList() const { return CreateGenericList(); }
    // What the items of a copy of the list keep alive when the list says ShouldExtendLifetime:
    // `self`, or, for an adapter of the host's data, another adapter of the same data, as the
    // copy may become this adapter's cell, which the items would then hold in a cycle
    // (docs/tasks/0331)
    [[nodiscard]] virtual InternalValue LifetimeAnchor(const InternalValue& self) const;
    // An accessor with iteration state of its own (a generator, which says so with
    // SetClonesOnCopy) is copied with the list value, so that copies iterate independently;
    // every other accessor is shared
    [[nodiscard]] virtual IntrusivePtr<const IListAccessor> Clone() const { return nullptr; }
    // The field names of a namedtuple, read by x.name; null for other lists
    [[nodiscard]] virtual const std::vector<std::string>* GetFieldNames() const { return nullptr; }
    // The dict a view of dict.keys(), values() or items() was taken from, which its `mapping` gives; null for other
    // lists (docs/tasks/0496)
    [[nodiscard]] virtual const InternalValue* GetViewMapping() const { return nullptr; }
};

// How x.name looks a name up on a map (docs/tasks/0020)
enum class MapAttrPolicy
{
    // An object stored as a map (loop, cycler, self, imported namespaces): keys only
    KeysOnly,
    // A Python dict (dict literals, kwargs, context mappings): dict methods first, as
    // Python's getattr finds them before the items
    MethodsFirst,
    // A host object (reflected structs; a JSON view is a dict, MethodsFirst): its keys, then dict methods
    KeysFirst,
    // An object of a host language (IMapAccessor::GetHostObject, host_object.h): the object's
    // own attributes, then its items, as Python's getattr; the engine adds no methods
    Host
};

class IEngineHostObject;

struct IMapAccessor : ValueObject
{
    [[nodiscard]] virtual size_t GetSize() const = 0;
    [[nodiscard]] virtual bool HasValue(const std::string& name) const = 0;
    [[nodiscard]] virtual InternalValue GetItem(const std::string& name) const = 0;
    [[nodiscard]] virtual std::vector<std::string> GetKeys() const = 0;
    // The pairs in GetKeys() order. The default looks every key up again; adapters that
    // own a map read its entries directly
    [[nodiscard]] virtual std::vector<KeyValuePair> GetEntries() const;
    // The pairs of Python's `x.items()`, which Jinja2's items, dictsort, xmlattr, tojson, pprint and urlencode read. The
    // same as GetEntries, except for a host mapping whose own `items` differs (docs/tasks/0685)
    [[nodiscard]] virtual std::vector<KeyValuePair> GetItemEntries() const;
    // The keys as template values, in GetKeys() order. The default turns each string into a value
    [[nodiscard]] virtual InternalValueList GetKeyValues() const;
    // The value under `key`, if there is one. The default answers a string key through
    // HasValue/GetItem and has no other key, as host maps hold only strings
    [[nodiscard]] virtual std::optional<InternalValue> FindItem(const InternalValue& key) const;
    // Const as reading is, so that a value can hold its accessor as a const object; the
    // accessor changes its own mutable state (docs/tasks/0140). By value: overrides store
    // the key. `set ns.attr = ...` has no use for the result.
    // NOLINTNEXTLINE(performance-unnecessary-value-param,modernize-use-nodiscard)
    virtual bool SetValue(std::string, const InternalValue&) const { return false; }
    [[nodiscard]] virtual GenericMap CreateGenericMap() const = 0;
    [[nodiscard]] virtual bool ShouldExtendLifetime() const = 0;
    // Whether the names are attributes of an object (a user-provided map, such as a reflected
    // struct) rather than the keys of a dict, which Python's getattr does not see
    [[nodiscard]] virtual bool HasAttributes() const { return false; }
    // A JSON document's object the template has not changed: its items are data, never callables
    [[nodiscard]] virtual bool IsJsonObject() const { return false; }
    // See IListAccessor::GetIdentity
    [[nodiscard]] virtual const void* GetIdentity() const { return this; }
    // See IListAccessor::GetMutableItems
    [[nodiscard]] virtual TemplateDict* GetMutableItems() const { return nullptr; }
    // See IListAccessor::OwnsMutableItemsAlone
    [[nodiscard]] virtual bool OwnsMutableItemsAlone() const { return false; }
    // See IListAccessor::AdoptCopy
    virtual bool AdoptCopy(const InternalValue& /*self*/, const InternalValue& /*copy*/) const { return false; }
    // See IListAccessor::GetCellLink
    [[nodiscard]] virtual const CellLink* GetCellLink() const { return nullptr; }
    // See IListAccessor::MayBeLentAgain
    [[nodiscard]] virtual bool MayBeLentAgain() const noexcept { return false; }
    // See IListAccessor::CreateHostGenericList
    [[nodiscard]] virtual GenericMap CreateHostGenericMap() const { return CreateGenericMap(); }
    // See IListAccessor::LifetimeAnchor
    [[nodiscard]] virtual InternalValue LifetimeAnchor(const InternalValue& self) const;
    // How x.name resolves against Python's dict methods (items, get, ...)
    [[nodiscard]] virtual MapAttrPolicy GetAttrPolicy() const { return MapAttrPolicy::KeysOnly; }
    // A namespace() object, the only one `set obj.attr = ...` can change
    [[nodiscard]] virtual bool IsNamespace() const { return false; }
    // The Python class of an object stored as a map (namespace(), cycler(), joiner()); null
    // for a mapping. Such an object is neither a mapping nor iterable, and prints as itself
    [[nodiscard]] virtual const char* GetObjectClass() const { return nullptr; }
    // The value an object prints with as <Class value> (`self`, <TemplateReference 'name'>);
    // null for one that prints as <module.Class object at 0x...>
    [[nodiscard]] virtual const InternalValue* GetReprArgument() const { return nullptr; }
    // The attributes of such an object made of a map it owns (CreateObjectAdapter), read in place: an InternalValueMap,
    // which is declared below (ObjectItemsOf); null for the others
    [[nodiscard]] virtual const void* GetObjectItems() const { return nullptr; }
    // The text str() of an object prints when it is not its repr (a template module's output,
    // which is also its __html__); null for the others
    [[nodiscard]] virtual const InternalValue* GetStrValue() const { return nullptr; }
    // A for loop's `loop` object puts the attribute `attr` in `value` and returns true when
    // it can be read without the generic lookup (`loop.index`, 0117 P1); others return false
    virtual bool GetLoopAttr(LoopAttr /*attr*/, InternalValue& /*value*/) const { return false; }
    // An object that iterates otherwise than over keys, a for loop's `loop` (Jinja2's
    // LoopContext, docs/tasks/0219), puts the rest of its items in `items` and returns true
    virtual bool GetIteration(ListAdapter& /*items*/) const { return false; }
    // Whether GetIteration gives items, asked without making them
    [[nodiscard]] virtual bool Iterates() const { return false; }
    // The object of a host language this map stands for (host_object.h); null for the others
    [[nodiscard]] virtual const IEngineHostObject* GetHostObject() const { return nullptr; }
    // The dict a read-only mappingproxy (a dict view's `mapping`, docs/tasks/0523) reads; null for the others
    [[nodiscard]] virtual const InternalValue* GetProxiedMapping() const { return nullptr; }
    // The names whose values are known already. A `loop` leaves out those it would fetch items for, which runs code of the
    // template (its filter, a generator) earlier than the loop itself does
    [[nodiscard]] virtual std::vector<std::string> GetKnownKeys() const { return GetKeys(); }
};

// A non-owning view of a list: code outside internal_value.* reads list values through it,
// whatever stores them (docs/tasks/0140). It lives no longer than the value or adapter it was
// taken from. ToAdapter() makes an owning copy for a site that keeps the list; the view itself
// never copies the list, so reading a generator through it cannot iterate a copy of it.
class ListRef
{
public:
    ListRef(const IListAccessor* accessor, const ValueObject* owner, bool isTuple) noexcept
        : m_accessor(accessor)
        , m_owner(owner)
        , m_isTuple(isTuple)
    {
    }

    [[nodiscard]] std::optional<size_t> GetSize() const
    {
        if (m_accessor)
        {
            return m_accessor->GetSize();
        }
        return 0;
    }
    [[nodiscard]] InternalValue GetValueByIndex(int64_t idx) const;
    [[nodiscard]] bool ShouldExtendLifetime() const { return m_accessor != nullptr && m_accessor->ShouldExtendLifetime(); }
    [[nodiscard]] InternalValueList ToValueList() const;
    // Passes the items to fn in order until it returns false, without an iterator
    void ForEach(IListAccessor::ItemVisitor fn) const;
    [[nodiscard]] const void* GetIdentity() const { return m_accessor ? m_accessor->GetIdentity() : nullptr; }
    [[nodiscard]] const RangeInfo* GetRangeInfo() const { return m_accessor ? m_accessor->GetRangeInfo() : nullptr; }
    [[nodiscard]] bool IsRange() const noexcept { return m_accessor != nullptr && m_accessor->IsRange(); }
    [[nodiscard]] IteratorKind GetIteratorKind() const { return m_accessor ? m_accessor->GetIteratorKind() : IteratorKind::None; }
    [[nodiscard]] InternalValueList* GetMutableItems() const { return m_accessor ? m_accessor->GetMutableItems() : nullptr; }
    [[nodiscard]] bool ItemsCharged() const { return m_accessor != nullptr && m_accessor->ItemsCharged(); }
    [[nodiscard]] SetIndex* GetSetIndex() const { return m_accessor ? m_accessor->GetSetIndex() : nullptr; }
    [[nodiscard]] InternalValueList* GetSetSlots() const { return m_accessor ? m_accessor->GetSetSlots() : nullptr; }
    [[nodiscard]] bool HasMutableItems() const { return m_accessor != nullptr && m_accessor->HasMutableItems(); }
    [[nodiscard]] bool HasLiveSize() const { return m_accessor != nullptr && m_accessor->HasLiveSize(); }
    [[nodiscard]] GenericList CreateGenericList() const { return m_accessor ? m_accessor->CreateGenericList() : GenericList(); }
    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> GetEnumerator() const;
    // Sets `enumerator` to the start of this list, reusing the one it holds when that can
    // enumerate this list (IListAccessorEnumerator::Rebind)
    void RebindEnumerator(std::optional<ListAccessorEnumeratorPtr>& enumerator) const;

    class Iterator;

    [[nodiscard]] Iterator begin() const;
    [[nodiscard]] Iterator end() const; // NOLINT(readability-convert-member-functions-to-static): container API

    // Tuples are lists that print as (a, b) instead of [a, b]
    [[nodiscard]] bool IsTuple() const { return m_isTuple; }
    [[nodiscard]] const std::vector<std::string>* GetFieldNames() const { return m_accessor ? m_accessor->GetFieldNames() : nullptr; }
    [[nodiscard]] const InternalValue* GetViewMapping() const { return m_accessor ? m_accessor->GetViewMapping() : nullptr; }

    // An owning copy, which shares the items (or clones a generator) as copying the value does
    [[nodiscard]] ListAdapter ToAdapter() const;

    [[nodiscard]] const IListAccessor* GetAccessor() const noexcept { return m_accessor; }
    [[nodiscard]] const ValueObject* GetOwner() const noexcept { return m_owner; }

private:
    const IListAccessor* m_accessor;
    const ValueObject* m_owner;
    bool m_isTuple;
};

// A list and what keeps it alive: an owning list, for code that builds or keeps one. A value
// holds the same parts (the accessor in place, the owner as its object), so converting between
// the two moves two pointers
class ListAdapter
{
public:
    using Iterator = ListRef::Iterator;

    ListAdapter() = default;
    // Copies of the list share the accessor, as names share a Python list, unless it has
    // iteration state of its own (IListAccessor::Clone)
    explicit ListAdapter(IntrusivePtr<const IListAccessor> accessor) noexcept
        : m_accessor(accessor.get())
        , m_owner(std::move(accessor))
    {
    }
    // An accessor that is part of a bigger object, which owner keeps alive
    ListAdapter(const IListAccessor* accessor, ValueObjectPtr owner, bool isTuple = false) noexcept
        : m_accessor(accessor)
        , m_owner(std::move(owner))
        , m_isTuple(isTuple)
    {
    }
    ListAdapter(const ListAdapter& other)
        : m_accessor(other.m_accessor)
        , m_owner(other.m_owner)
        , m_isTuple(other.m_isTuple)
    {
        if (m_owner && m_owner->ClonesOnCopy())
        {
            Clone();
        }
    }
    ListAdapter(ListAdapter&& other) noexcept
        : m_accessor(std::exchange(other.m_accessor, nullptr))
        , m_owner(std::move(other.m_owner))
        , m_isTuple(other.m_isTuple)
    {
    }

    static ListAdapter CreateAdapter(InternalValueList&& values);
    // A list of these items that is a Python iterator of this kind, not a sequence: a lazy
    // filter's generator, reversed() of a sequence (docs/tasks/0383)
    static ListAdapter CreateIterator(InternalValueList&& values, IteratorKind kind);
    // What the `items` filter gives of `pairs`, each a tuple where it is read as an item (docs/tasks/0722)
    static ListAdapter CreateItems(std::vector<KeyValuePair>&& pairs);
    // A view of `mapping` (dict.keys(), values(), items()) of `kind`, which reads the dict live
    // (docs/tasks/0523) and keeps it for its `mapping` (0496)
    static ListAdapter CreateDictView(InternalValue mapping, IteratorKind kind);
    static ListAdapter CreateAdapter(const GenericList& values);
    static ListAdapter CreateAdapter(const ValuesList& values);
    static ListAdapter CreateAdapter(GenericList&& values);
    static ListAdapter CreateAdapter(ValuesList&& values);
    static ListAdapter CreateAdapter(std::function<std::optional<InternalValue>()> fn);
    // A generator whose state lives elsewhere: `next` moves to the next item and tells whether
    // there is one, `current` makes the current item from `held`, which the list keeps where the
    // cycle collector sees it (the `loop` object of `for a in loop`, docs/tasks/0400). Copies of
    // the list share the generator
    static ListAdapter CreateGenerator(InternalValue held, std::function<bool()> next, std::function<InternalValue(const InternalValue& held)> current);
    static ListAdapter CreateAdapter(size_t listSize, std::function<InternalValue(size_t idx)> fn);
    // The lazy list of range(start, stop, step), as in Python; step must not be zero
    static ListAdapter CreateRange(int64_t start, int64_t stop, int64_t step);

    ListAdapter& operator=(const ListAdapter& other)
    {
        if (this != &other)
        {
            *this = ListAdapter(other);
        }
        return *this;
    }
    ListAdapter& operator=(ListAdapter&& other) noexcept
    {
        if (this != &other)
        {
            m_accessor = std::exchange(other.m_accessor, nullptr);
            m_owner = std::move(other.m_owner);
            m_isTuple = other.m_isTuple;
        }
        return *this;
    }
    ~ListAdapter() = default;

    [[nodiscard]] ListRef Ref() const noexcept { return ListRef(m_accessor, m_owner.get(), m_isTuple); }

    [[nodiscard]] std::optional<size_t> GetSize() const { return Ref().GetSize(); }
    [[nodiscard]] InternalValue GetValueByIndex(int64_t idx) const;
    [[nodiscard]] bool ShouldExtendLifetime() const { return Ref().ShouldExtendLifetime(); }
    [[nodiscard]] InternalValueList ToValueList() const;
    // Passes the items to fn in order until it returns false, without an iterator
    void ForEach(IListAccessor::ItemVisitor fn) const { Ref().ForEach(fn); }
    [[nodiscard]] const void* GetIdentity() const { return Ref().GetIdentity(); }
    [[nodiscard]] const RangeInfo* GetRangeInfo() const { return Ref().GetRangeInfo(); }
    [[nodiscard]] bool IsRange() const noexcept { return Ref().IsRange(); }
    [[nodiscard]] IteratorKind GetIteratorKind() const { return Ref().GetIteratorKind(); }
    [[nodiscard]] InternalValueList* GetMutableItems() const { return Ref().GetMutableItems(); }
    [[nodiscard]] bool ItemsCharged() const { return Ref().ItemsCharged(); }
    [[nodiscard]] SetIndex* GetSetIndex() const { return Ref().GetSetIndex(); }
    [[nodiscard]] InternalValueList* GetSetSlots() const { return Ref().GetSetSlots(); }
    [[nodiscard]] bool HasMutableItems() const { return Ref().HasMutableItems(); }
    [[nodiscard]] GenericList CreateGenericList() const { return Ref().CreateGenericList(); }
    [[nodiscard]] std::optional<ListAccessorEnumeratorPtr> GetEnumerator() const { return Ref().GetEnumerator(); }
    void RebindEnumerator(std::optional<ListAccessorEnumeratorPtr>& enumerator) const { Ref().RebindEnumerator(enumerator); }

    [[nodiscard]] Iterator begin() const;
    [[nodiscard]] Iterator end() const; // NOLINT(readability-convert-member-functions-to-static): container API

    [[nodiscard]] bool IsTuple() const { return m_isTuple; }
    ListAdapter& MarkAsTuple()
    {
        m_isTuple = true;
        return *this;
    }
    // A namedtuple: a tuple whose items can also be read by field name, like groupby's (grouper, list)
    ListAdapter& MarkAsNamedTuple(std::shared_ptr<const std::vector<std::string>> fieldNames);
    [[nodiscard]] const std::vector<std::string>* GetFieldNames() const { return Ref().GetFieldNames(); }

    [[nodiscard]] const IListAccessor* GetAccessor() const noexcept { return m_accessor; }

private:
    friend class InternalValue;

    // Gives this copy its own accessor (a generator's, IListAccessor::Clone)
    void Clone();

    const IListAccessor* m_accessor = nullptr;
    ValueObjectPtr m_owner;
    bool m_isTuple = false;
};

// A non-owning view of a map, as ListRef is of a list
class MapRef
{
public:
    MapRef(const IMapAccessor* accessor, const ValueObject* owner, bool isHost = false) noexcept
        : m_accessor(accessor)
        , m_owner(owner)
        , m_isHost(isHost)
    {
    }

    [[nodiscard]] size_t GetSize() const { return m_accessor ? m_accessor->GetSize() : 0; }
    [[nodiscard]] bool HasValue(const std::string& name) const { return m_accessor != nullptr && m_accessor->HasValue(name); }
    [[nodiscard]] InternalValue GetValueByName(const std::string& name) const;
    [[nodiscard]] const void* GetIdentity() const { return m_accessor ? m_accessor->GetIdentity() : nullptr; }
    [[nodiscard]] bool HasAttributes() const { return m_accessor != nullptr && m_accessor->HasAttributes(); }
    [[nodiscard]] bool IsJsonObject() const { return m_accessor != nullptr && m_accessor->IsJsonObject(); }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const;
    [[nodiscard]] std::vector<KeyValuePair> GetItemEntries() const;
    [[nodiscard]] InternalValueList GetKeyValues() const;
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const;
    [[nodiscard]] TemplateDict* GetMutableItems() const { return m_accessor ? m_accessor->GetMutableItems() : nullptr; }
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const { return m_accessor ? m_accessor->GetAttrPolicy() : MapAttrPolicy::KeysOnly; }
    [[nodiscard]] bool IsNamespace() const { return m_accessor != nullptr && m_accessor->IsNamespace(); }
    [[nodiscard]] const char* GetObjectClass() const { return m_accessor ? m_accessor->GetObjectClass() : nullptr; }
    [[nodiscard]] const InternalValue* GetReprArgument() const { return m_accessor ? m_accessor->GetReprArgument() : nullptr; }
    [[nodiscard]] const void* GetObjectItems() const { return m_accessor ? m_accessor->GetObjectItems() : nullptr; }
    [[nodiscard]] const InternalValue* GetStrValue() const { return m_accessor ? m_accessor->GetStrValue() : nullptr; }
    [[nodiscard]] const InternalValue* GetProxiedMapping() const { return m_accessor ? m_accessor->GetProxiedMapping() : nullptr; }
    // NOLINTNEXTLINE(modernize-use-nodiscard): see IMapAccessor::SetValue
    bool SetValue(std::string name, const InternalValue& val) const { return m_accessor != nullptr && m_accessor->SetValue(std::move(name), val); }
    [[nodiscard]] bool ShouldExtendLifetime() const { return m_accessor != nullptr && m_accessor->ShouldExtendLifetime(); }
    [[nodiscard]] GenericMap CreateGenericMap() const { return m_accessor ? m_accessor->CreateGenericMap() : GenericMap(); }
    // See IMapAccessor::GetLoopAttr
    bool GetLoopAttr(LoopAttr attr, InternalValue& value) const { return m_accessor != nullptr && m_accessor->GetLoopAttr(attr, value); }
    // See IMapAccessor::GetIteration
    bool GetIteration(ListAdapter& items) const { return m_accessor != nullptr && m_accessor->GetIteration(items); }
    [[nodiscard]] bool Iterates() const { return m_accessor != nullptr && m_accessor->Iterates(); }
    // The object of a host language this map stands for (host_object.h); null for the others,
    // which IsHost tells without asking the accessor
    [[nodiscard]] bool IsHost() const noexcept { return m_isHost; }
    [[nodiscard]] const IEngineHostObject* GetHostObject() const { return m_isHost ? m_accessor->GetHostObject() : nullptr; }

    // An owning copy, which shares the map as copying the value does
    [[nodiscard]] MapAdapter ToAdapter() const;

    [[nodiscard]] const IMapAccessor* GetAccessor() const noexcept { return m_accessor; }
    [[nodiscard]] const ValueObject* GetOwner() const noexcept { return m_owner; }

private:
    const IMapAccessor* m_accessor;
    const ValueObject* m_owner;
    bool m_isHost;
};

// A map and what keeps it alive, as ListAdapter is for a list
class MapAdapter
{
public:
    MapAdapter() = default;
    // Copies of the map share the accessor, as names share a Python dict
    explicit MapAdapter(IntrusivePtr<const IMapAccessor> accessor) noexcept
        : m_accessor(accessor.get())
        , m_owner(std::move(accessor))
    {
    }
    // An accessor that is part of a bigger object, which owner keeps alive
    MapAdapter(const IMapAccessor* accessor, ValueObjectPtr owner) noexcept
        : m_accessor(accessor)
        , m_owner(std::move(owner))
    {
    }

    [[nodiscard]] MapRef Ref() const noexcept { return MapRef(m_accessor, m_owner.get(), m_isHost); }

    [[nodiscard]] size_t GetSize() const { return Ref().GetSize(); }
    [[nodiscard]] bool HasValue(const std::string& name) const { return Ref().HasValue(name); }
    [[nodiscard]] InternalValue GetValueByName(const std::string& name) const;
    [[nodiscard]] const void* GetIdentity() const { return Ref().GetIdentity(); }
    [[nodiscard]] bool HasAttributes() const { return Ref().HasAttributes(); }
    [[nodiscard]] std::vector<KeyValuePair> GetEntries() const;
    [[nodiscard]] std::vector<KeyValuePair> GetItemEntries() const;
    [[nodiscard]] InternalValueList GetKeyValues() const;
    [[nodiscard]] std::optional<InternalValue> FindItem(const InternalValue& key) const;
    [[nodiscard]] TemplateDict* GetMutableItems() const { return Ref().GetMutableItems(); }
    [[nodiscard]] MapAttrPolicy GetAttrPolicy() const { return Ref().GetAttrPolicy(); }
    [[nodiscard]] bool IsNamespace() const { return Ref().IsNamespace(); }
    [[nodiscard]] const char* GetObjectClass() const { return Ref().GetObjectClass(); }
    // NOLINTNEXTLINE(modernize-use-nodiscard): see IMapAccessor::SetValue
    bool SetValue(std::string name, const InternalValue& val) const { return Ref().SetValue(std::move(name), val); }
    [[nodiscard]] bool ShouldExtendLifetime() const { return Ref().ShouldExtendLifetime(); }
    [[nodiscard]] GenericMap CreateGenericMap() const { return Ref().CreateGenericMap(); }
    // See IMapAccessor::GetLoopAttr
    bool GetLoopAttr(LoopAttr attr, InternalValue& value) const { return Ref().GetLoopAttr(attr, value); }
    // Marks the accessor as a host object's (src/public_host_object.cpp)
    MapAdapter& MarkAsHost() noexcept
    {
        m_isHost = true;
        return *this;
    }

private:
    friend class InternalValue;

    const IMapAccessor* m_accessor = nullptr;
    ValueObjectPtr m_owner;
    bool m_isHost = false;
};


namespace detail
{
// The one way into InternalValue's representation, for internal_value.* and the visitor
// machinery in value_visitors.h; everything else goes through GetIf, AsList, AsMap,
// AsStringView, TakeString, Kind() and Apply (docs/tasks/0140)
struct InternalValueAccess;

template<typename CharT>
struct StringObject final : ValueObject
{
    // An object of `size` characters, which follow it in the same allocation (docs/tasks/0151).
    // The caller writes them before it shares the object
    static IntrusivePtr<StringObject> Make(size_t size)
    {
        // Who asked for the object writes `size` characters next
        CountWork(size);
        const bool counted = RenderMemoryCounted();
        if (counted)
        {
            ChargeRenderMemory(Bytes(size));
        }
        // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): owned by the intrusive pointer from here on
        IntrusivePtr<StringObject> obj(new (CharCount{ size }) StringObject(size));
        if (counted)
        {
            obj->MarkCharged();
        }
        return obj;
    }

    // The room the characters take after the object
    struct CharCount
    {
        size_t count;
    };
    static void* operator new(size_t objectSize, CharCount chars) { return ::operator new(objectSize + (chars.count * sizeof(CharT))); }
    // Frees the block if the constructor throws (it does not)
    static void operator delete(void* ptr, CharCount /*chars*/) noexcept { ::operator delete(ptr); }
    // Frees the block: the deleting destructor calls this. Its operator new is the one above
    static void operator delete(void* ptr) noexcept { ::operator delete(ptr); } // NOLINT(misc-new-delete-overloads)

    // NOLINTBEGIN(cppcoreguidelines-pro-type-reinterpret-cast): the characters follow the object, as
    // bytes counted from its start (a char pointer, so that the offset is not scaled)
    [[nodiscard]] Span<CharT> Chars() noexcept { return { reinterpret_cast<CharT*>(reinterpret_cast<unsigned char*>(this) + sizeof(StringObject)), m_size }; }
    [[nodiscard]] std::basic_string_view<CharT> View() const noexcept
    {
        return { reinterpret_cast<const CharT*>(reinterpret_cast<const unsigned char*>(this) + sizeof(StringObject)), m_size };
    }
    // NOLINTEND(cppcoreguidelines-pro-type-reinterpret-cast)

    StringObject(const StringObject&) = delete;
    StringObject(StringObject&&) = delete;
    StringObject& operator=(const StringObject&) = delete;
    StringObject& operator=(StringObject&&) = delete;
    // Counted by Make when a budget was active, which marked the object charged
    ~StringObject() override
    {
        if (IsCharged())
        {
            ReleaseRenderMemory(Bytes(m_size));
        }
    }

private:
    explicit StringObject(size_t size) noexcept
        : m_size(size)
    {
    }

    // What the render's memory budget counts for it (docs/tasks/0459)
    static constexpr std::uint64_t Bytes(size_t size) noexcept { return sizeof(StringObject) + (std::uint64_t{ size } * sizeof(CharT)); }

    size_t m_size;
};

// The object of an integer outside int64 (docs/tasks/0270, 0543). Its parts follow it in the
// same allocation, as a StringObject's characters do: first the binary words of a huge integer
// (more than HugeBigIntBits bits; none for any other), then its canonical decimal form ("-" and
// digits, no leading zero), which a huge integer made from its binary form does not keep. Made only through MakeBigIntValue and the other makers in big_int.h,
// which keep a value that fits int64 an int and give an integer words exactly when it is huge
struct BigIntObject final : ValueObject
{
    // `words` as BigIntView::Words has them, empty unless the integer is huge; `decimal` its
    // canonical decimal form, whose sign is `negative`, or empty for a huge integer
    static IntrusivePtr<BigIntObject> Make(bool negative, Span<const uint32_t> words, std::string_view decimal);

    struct CharCount
    {
        size_t count;
    };
    static void* operator new(size_t objectSize, CharCount chars) { return ::operator new(objectSize + chars.count); }
    static void operator delete(void* ptr, CharCount /*chars*/) noexcept { ::operator delete(ptr); }
    static void operator delete(void* ptr) noexcept { ::operator delete(ptr); } // NOLINT(misc-new-delete-overloads)

    [[nodiscard]] bool IsNegative() const noexcept { return m_negative; }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the words follow the object
    [[nodiscard]] Span<const uint32_t> Words() const noexcept { return { reinterpret_cast<const uint32_t*>(Parts()), m_words }; }
    [[nodiscard]] std::string_view Decimal() const noexcept { return { Parts() + WordBytes(m_words), m_digits }; }
    // The bytes of `words` words
    [[nodiscard]] static constexpr std::size_t WordBytes(std::size_t words) noexcept { return words * sizeof(uint32_t); }
    // Where the parts start: right after the object, in its allocation
    [[nodiscard]] const char* Parts() const noexcept
    {
        const std::size_t headerBytes = sizeof(BigIntObject);
        return reinterpret_cast<const char*>(this) + headerBytes; // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast): the parts follow the object
    }

    BigIntObject(const BigIntObject&) = delete;
    BigIntObject(BigIntObject&&) = delete;
    BigIntObject& operator=(const BigIntObject&) = delete;
    BigIntObject& operator=(BigIntObject&&) = delete;
    // Make counted the object, its words and its digits against the render's memory budget (docs/tasks/0478)
    ~BigIntObject() override
    {
        if (IsCharged())
        {
            ReleaseRenderMemory(Bytes(m_words, m_digits));
        }
    }

    [[nodiscard]] static constexpr std::uint64_t Bytes(size_t words, size_t digits) noexcept { return std::uint64_t{ sizeof(BigIntObject) } + (std::uint64_t{ words } * sizeof(uint32_t)) + digits; }
    // What the render's memory budget counts for this object
    [[nodiscard]] std::uint64_t ChargedBytes() const noexcept { return Bytes(m_words, m_digits); }
    // For the owner that holds the only reference and credits ChargedBytes itself (HugeHostInts): the destructor then
    // credits nothing (docs/tasks/0566)
    void ForgetCharge() noexcept { ClearCharged(); }

private:
    // The parts for Make to fill
    [[nodiscard]] char* Parts() noexcept
    {
        const std::size_t headerBytes = sizeof(BigIntObject);
        return reinterpret_cast<char*>(this) + headerBytes; // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast): the parts follow the object
    }

    BigIntObject(uint32_t words, uint32_t digits, bool negative) noexcept
        : m_words(words)
        , m_digits(digits)
        , m_negative(negative)
    {
    }

    uint32_t m_words;
    uint32_t m_digits;
    bool m_negative;
};
// The words start right after the object
static_assert(sizeof(BigIntObject) % alignof(uint32_t) == 0);
} // namespace detail

inline BigIntView::BigIntView(const detail::BigIntObject& object) noexcept
    : BigIntView(&object, object.Decimal(), object.IsNegative())
{
}

inline Span<const uint32_t> BigIntView::Words() const noexcept
{
    return m_object ? m_object->Words() : Span<const uint32_t>();
}

inline bool BigIntView::IsHuge() const noexcept
{
    if (!m_object)
    {
        return false;
    }
    return !m_object->Words().empty();
}

namespace detail
{
// The index of T among the alternatives of ValueStorage
template<typename T, typename Variant>
struct AlternativeIndex;

template<typename T, typename... Ts>
struct AlternativeIndex<T, std::variant<Ts...>>
{
    static constexpr size_t value = []() { // NOLINT(readability-identifier-naming): as std::integral_constant
        constexpr std::array<bool, sizeof...(Ts)> matches{ std::is_same_v<T, Ts>... };
        for (size_t idx = 0; idx != matches.size(); ++idx)
        {
            if (matches[idx])
            {
                return idx;
            }
        }
        return matches.size();
    }();
};

template<typename T>
inline constexpr size_t IndexOf = AlternativeIndex<T, ValueStorage>::value;

// The types a value holds in a ValueBox
template<typename T>
inline constexpr bool IsBoxed = std::is_same_v<T, KeyValuePair> || std::is_same_v<T, Callable> || std::is_same_v<T, RendererPtr>;
} // namespace detail

// A template value: 32 bytes, a trivially copyable ValueStorage (scalars, short strings,
// views, and typed pointers to what the value owns) plus the one pointer that owns it
// (docs/tasks/0140)
class InternalValue
{
public:
    InternalValue() noexcept = default;

    InternalValue(bool val) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(val)
    {
    }
    // A string literal would otherwise convert to bool: say which string it is
    InternalValue(const char*) = delete;
    InternalValue(const wchar_t*) = delete;

    template<typename T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
    InternalValue(T val) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(static_cast<int64_t>(val))
    {
    }

    template<typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
    InternalValue(T val) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(static_cast<double>(val))
    {
    }

    InternalValue(NoneValue /*val*/) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(NoneValue{})
    {
    }

    // Shares the info of val (undefined.h)
    InternalValue(const UndefinedValue& val) noexcept; // NOLINT(google-explicit-constructor)

    InternalValue(const std::string& val) { InitString(std::string_view(val)); }   // NOLINT(google-explicit-constructor)
    InternalValue(const std::wstring& val) { InitString(std::wstring_view(val)); } // NOLINT(google-explicit-constructor)
    // The text is borrowed: the caller keeps it alive for as long as the value lives
    InternalValue(std::string_view val) { InitView(val); }  // NOLINT(google-explicit-constructor)
    InternalValue(std::wstring_view val) { InitView(val); } // NOLINT(google-explicit-constructor)

    // A string value of `size` characters that `write(Span<CharT>)` fills: in the value itself
    // when short, else in its object, allocated once (docs/tasks/0151)
    template<typename CharT, typename Fn>
    static InternalValue MakeText(size_t size, const Fn& write)
    {
        InternalValue result;
        if (size <= detail::SmallString<CharT>::Capacity)
        {
            detail::SmallString<CharT> small{};
            write(Span<CharT>(small.chars.data(), size));
            small.meta = static_cast<uint8_t>(size);
            result.m_imm = small;
        }
        else
        {
            result.InitHeapString<CharT>(size, write);
        }
        return result;
    }

    // A string value of its own holding a copy of the parts, one after another; unlike the
    // view constructors it does not borrow them
    template<typename CharT>
    static InternalValue FromText(std::initializer_list<std::basic_string_view<CharT>> parts)
    {
        size_t size = 0;
        for (const auto& part : parts)
        {
            size += part.size();
        }
        return MakeText<CharT>(size, [parts](Span<CharT> chars) {
            auto out = chars.begin();
            for (const auto& part : parts)
            {
                out = std::copy(part.begin(), part.end(), out);
            }
        });
    }
    static InternalValue FromText(std::string_view text) { return FromText<char>({ text }); }
    static InternalValue FromText(std::wstring_view text) { return FromText<wchar_t>({ text }); }

    // A string of either character type is stored as itself
    InternalValue(const TargetString& val) // NOLINT(google-explicit-constructor)
    {
        std::visit([this](const auto& str) { InitString(std::basic_string_view<typename std::decay_t<decltype(str)>::value_type>(str)); }, val);
    }

    InternalValue(TargetStringView val) // NOLINT(google-explicit-constructor)
    {
        std::visit([this](auto view) { InitView(view); }, val);
    }

    // Explicit: a direct-initialised InternalValue(value) of a host Value would otherwise make
    // a ValueRef through ReferenceWrapper's implicit constructor (nothing makes one, 0278)
    explicit InternalValue(ValueRef val) noexcept
        : m_imm(val)
    {
    }

    // NOLINTNEXTLINE(google-explicit-constructor,cppcoreguidelines-rvalue-reference-param-not-moved): takes its parts
    InternalValue(ListAdapter&& val) noexcept
        : m_imm(detail::ListHandle{ std::exchange(val.m_accessor, nullptr), val.m_isTuple })
        , m_obj(std::move(val.m_owner))
    {
    }

    InternalValue(const ListAdapter& val) // NOLINT(google-explicit-constructor)
        : InternalValue(ListAdapter(val))
    {
    }

    // NOLINTNEXTLINE(google-explicit-constructor,cppcoreguidelines-rvalue-reference-param-not-moved): takes its parts
    InternalValue(MapAdapter&& val) noexcept
        : m_imm(detail::MapHandle{ std::exchange(val.m_accessor, nullptr), val.m_isHost })
        , m_obj(std::move(val.m_owner))
    {
    }

    InternalValue(const MapAdapter& val) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(detail::MapHandle{ val.m_accessor, val.m_isHost })
        , m_obj(val.m_owner)
    {
    }

    template<typename T, std::enable_if_t<detail::IsBoxed<T>, int> = 0>
    InternalValue(RecursiveWrapper<T>&& val) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(detail::BoxHandle<T>{ &val.GetValue() })
        , m_obj(std::move(val).GetBox())
    {
    }

    template<typename T, std::enable_if_t<detail::IsBoxed<T>, int> = 0>
    InternalValue(const RecursiveWrapper<T>& val) noexcept // NOLINT(google-explicit-constructor)
        : m_imm(detail::BoxHandle<T>{ &val.GetValue() })
        , m_obj(val.GetBox())
    {
    }

    InternalValue(KeyValuePair&& val);      // NOLINT(google-explicit-constructor)
    InternalValue(const KeyValuePair& val); // NOLINT(google-explicit-constructor)
    InternalValue(Callable&& val);          // NOLINT(google-explicit-constructor)
    InternalValue(const Callable& val);     // NOLINT(google-explicit-constructor)
    InternalValue(detail::RendererPtr val); // NOLINT(google-explicit-constructor)

    InternalValue(const InternalValue& other)
        : m_imm(other.m_imm)
        , m_obj(other.m_obj)
    {
        if (m_obj && m_obj->ClonesOnCopy())
        {
            CloneObject();
        }
    }

    InternalValue(InternalValue&& other) noexcept
        : m_imm(other.m_imm)
        , m_obj(std::move(other.m_obj))
    {
        other.m_imm = detail::ValueStorage();
    }

    // Both assignments read everything from other before letting go of what this value
    // held, which may own other (x = x[0])
    InternalValue& operator=(const InternalValue& other)
    {
        CopyFrom(other);
        return *this;
    }

    // The copy assignment, forced inline for the hot call sites that bind loop and slot
    // values (Slot::Bind). GCC flipped operator= in and out of line in RenderLoopInSlots as
    // statements.cpp grew; forcing operator= itself inline grows the argument binding in
    // ParseCallParams past GCC's limits (docs/tasks/0330 item 0)
    JINJA2CPP_HOT_INLINE void CopyFrom(const InternalValue& other)
    {
        if (this == &other)
        {
            return;
        }
        if (other.m_obj && other.m_obj->ClonesOnCopy())
        {
            *this = InternalValue(other);
            return;
        }
        ValueObjectPtr obj = other.m_obj;
        m_imm = other.m_imm;
        m_obj.swap(obj);
    }

    // Forced inline: GCC moved it out of line in RenderLoopInSlots when the hash map changed (0231)
    JINJA2CPP_HOT_INLINE InternalValue& operator=(InternalValue&& other) noexcept
    {
        if (this != &other)
        {
            const auto imm = other.m_imm;
            ValueObjectPtr obj = std::move(other.m_obj);
            other.m_imm = detail::ValueStorage();
            m_imm = imm;
            m_obj.swap(obj);
        }
        return *this;
    }

    ~InternalValue() = default;

    // Replaces the value with a number or a bool, written in place rather than moved from a
    // temporary: for the hot attribute reads of LoopAccessor::GetLoopAttr (docs/tasks/0391)
    template<typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
    JINJA2CPP_HOT_INLINE void SetImmediate(T val) noexcept
    {
        ValueObjectPtr old;
        old.swap(m_obj);
        m_imm = InternalValue(val).m_imm;
    }

    void SetParentData(const InternalValue& val);
    // The value without the anchor SetParentData gave it: it keeps its own object alive, and
    // nothing of the container it was read from
    [[nodiscard]] InternalValue WithoutParentData() const;

    [[nodiscard]] bool ShouldExtendLifetime() const
    {
        if (m_obj && m_obj->IsAnchor())
        {
            return true;
        }
        if (const auto* list = std::get_if<detail::ListHandle>(&m_imm))
        {
            return list->accessor != nullptr && list->accessor->ShouldExtendLifetime();
        }
        if (const auto* map = std::get_if<detail::MapHandle>(&m_imm))
        {
            return map->accessor != nullptr && map->accessor->ShouldExtendLifetime();
        }
        return false;
    }

    [[nodiscard]] ValueKind Kind() const noexcept
    {
        // In the order of ValueStorage's alternatives
        static constexpr std::array kinds{ ValueKind::Undefined, ValueKind::None, ValueKind::Bool, ValueKind::Int, ValueKind::Double,
                                           ValueKind::String, ValueKind::String, ValueKind::String, ValueKind::String, ValueKind::String,
                                           ValueKind::String, ValueKind::HostValue, ValueKind::List, ValueKind::Map, ValueKind::KeyValuePair,
                                           ValueKind::Callable, ValueKind::Renderer, ValueKind::BigInt };
        static_assert(kinds.size() == std::variant_size_v<detail::ValueStorage>);
        const auto index = m_imm.index();
        return index < kinds.size() ? kinds[index] : ValueKind::Undefined;
    }

    [[nodiscard]] bool IsUndefined() const noexcept { return m_imm.index() == detail::IndexOf<UndefinedValue>; }
    [[nodiscard]] bool IsNone() const noexcept { return m_imm.index() == detail::IndexOf<NoneValue>; }

    [[nodiscard]] bool IsEqual(const InternalValue& other) const;

    //! Python's Markup: a string already safe for HTML output. Autoescape leaves it as is.
    //! Only strings are Markup: marking any other value does nothing
    [[nodiscard]] bool IsMarkup() const noexcept
    {
        const auto* meta = StringMeta(m_imm);
        return meta != nullptr && (*meta & detail::MarkupFlag) != 0;
    }
    InternalValue& SetMarkup(bool isMarkup = true) noexcept
    {
        if (auto* meta = StringMeta(m_imm))
        {
            *meta = isMarkup ? static_cast<uint8_t>(*meta | detail::MarkupFlag) : static_cast<uint8_t>(*meta & ~detail::MarkupFlag);
        }
        return *this;
    }

private:
    // The meta byte of a string alternative, null for any other
    template<typename Storage, typename Meta = std::conditional_t<std::is_const_v<Storage>, const uint8_t, uint8_t>>
    static Meta* StringMeta(Storage& imm) noexcept
    {
        switch (imm.index())
        {
        case detail::IndexOf<detail::SmallString<char>>:
            return static_cast<Meta*>(&std::get_if<detail::SmallString<char>>(&imm)->meta);
        case detail::IndexOf<detail::SmallString<wchar_t>>:
            return static_cast<Meta*>(&std::get_if<detail::SmallString<wchar_t>>(&imm)->meta);
        case detail::IndexOf<detail::HeapString<char>>:
            return static_cast<Meta*>(&std::get_if<detail::HeapString<char>>(&imm)->meta);
        case detail::IndexOf<detail::HeapString<wchar_t>>:
            return static_cast<Meta*>(&std::get_if<detail::HeapString<wchar_t>>(&imm)->meta);
        case detail::IndexOf<detail::StringView<char>>:
            return static_cast<Meta*>(&std::get_if<detail::StringView<char>>(&imm)->meta);
        case detail::IndexOf<detail::StringView<wchar_t>>:
            return static_cast<Meta*>(&std::get_if<detail::StringView<wchar_t>>(&imm)->meta);
        default:
            return static_cast<Meta*>(nullptr);
        }
    }

    // A string is copied into the value (or its object) whether it is moved in or not
    template<typename CharT>
    void InitString(std::basic_string_view<CharT> str)
    {
        if (str.size() <= detail::SmallString<CharT>::Capacity)
        {
            InitSmall(str);
            return;
        }
        InitHeapString(str);
    }

    template<typename CharT>
    void InitSmall(std::basic_string_view<CharT> str) noexcept
    {
        detail::SmallString<CharT> small{};
        std::copy(str.begin(), str.end(), small.chars.begin());
        small.meta = static_cast<uint8_t>(str.size());
        m_imm = small;
    }

    template<typename CharT>
    void InitView(std::basic_string_view<CharT> str)
    {
        if (str.size() > std::numeric_limits<uint32_t>::max())
        {
            InitHeapString(str);
            return;
        }
        m_imm = detail::StringView<CharT>{ str.data(), static_cast<uint32_t>(str.size()), {}, 0 };
    }

    // Out of line: the allocation would otherwise be inlined into every function that makes a string
    template<typename CharT>
    JINJA2CPP_OUTLINE_INLINE void InitHeapString(std::basic_string_view<CharT> str)
    {
        InitHeapString<CharT>(str.size(), [str](Span<CharT> chars) { std::copy(str.begin(), str.end(), chars.begin()); });
    }

    template<typename CharT, typename Fn>
    JINJA2CPP_OUTLINE_INLINE void InitHeapString(size_t size, const Fn& write)
    {
        auto obj = detail::StringObject<CharT>::Make(size);
        write(obj->Chars());
        m_imm = detail::HeapString<CharT>{ obj.get(), {}, 0 };
        m_obj = std::move(obj);
    }

    // Gives this value its own copy of the object (a generator, IListAccessor::Clone).
    // Exported: the inline copy constructor calls it from code outside a shared library
    JINJA2CPP_EXPORT void CloneObject();

    detail::ValueStorage m_imm;
    // Owns what m_imm points to; null for the values that own nothing
    ValueObjectPtr m_obj;

    friend class Slot;
    friend struct detail::InternalValueAccess;
};

static_assert(sizeof(InternalValue) == 32, "docs/tasks/0140");

// The items a generated list reads (a lambda's capture, ListAdapter::CreateAdapter(size, fn)), counted against the
// render's memory budget as a list's storage is (docs/tasks/0459): each copy is counted, and a move leaves none behind.
// Carries no flag, to keep its size (docs/tasks/0483): a generated list is made and freed by renders, and one made
// without a budget that a counted render frees credits its items once
class CountedItems
{
public:
    explicit CountedItems(InternalValueList&& items)
        : m_items(std::move(items))
    {
        ChargeRenderMemory(Bytes());
    }
    CountedItems(const CountedItems& other)
        : m_items(other.m_items)
    {
        ChargeRenderMemory(Bytes());
    }
    // A moved vector is left empty, with no storage
    CountedItems(CountedItems&& other) noexcept = default;
    CountedItems& operator=(const CountedItems&) = delete;
    CountedItems& operator=(CountedItems&&) = delete;
    ~CountedItems() { ReleaseRenderMemory(Bytes()); }

    [[nodiscard]] const InternalValue& operator[](size_t idx) const { return m_items[idx]; }

private:
    [[nodiscard]] std::uint64_t Bytes() const noexcept { return std::uint64_t{ m_items.capacity() } * sizeof(InternalValue); }

    InternalValueList m_items;
};

namespace detail
{
struct InternalValueAccess
{
    static const ValueStorage& Data(const InternalValue& val) noexcept { return val.m_imm; }
    static ValueStorage& Data(InternalValue& val) noexcept { return val.m_imm; }
    static const ValueObject* Object(const InternalValue& val) noexcept { return val.m_obj.get(); }
    static const ValueObjectPtr& ObjectPtr(const InternalValue& val) noexcept { return val.m_obj; }
    static ValueObjectPtr& ObjectPtr(InternalValue& val) noexcept { return val.m_obj; }
};
} // namespace detail

// Passes fn the object `val` holds a reference to, if any (ValueObject::Traverse)
inline void TraverseValue(const InternalValue& val, const TraverseFn& fn)
{
    if (const auto* obj = detail::InternalValueAccess::Object(val))
    {
        fn(obj);
    }
}

// The object `val` owns, without the anchor SetParentData gave it: the container a write
// changes (CycleCollector::NoteStore)
ValueObjectPtr OwnObjectOf(const InternalValue& val);

inline bool operator==(const InternalValue& lhs, const InternalValue& rhs)
{
    return lhs.IsEqual(rhs);
}
inline bool operator!=(const InternalValue& lhs, const InternalValue& rhs)
{
    return !(lhs == rhs);
}

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN
class JINJA2CPP_EXPORT ListRef::Iterator
{
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = InternalValue;
    using difference_type = std::ptrdiff_t;
    using pointer = const InternalValue*;
    using reference = const InternalValue&;

    Iterator();

    explicit Iterator(std::optional<ListAccessorEnumeratorPtr>&& iter)
        : m_iterator(std::move(iter))
        , m_isFinished(m_iterator ? !(*m_iterator)->MoveNext() : true)
        , m_currentVal(m_isFinished || !m_iterator ? InternalValue() : (*m_iterator)->GetCurrent())
    {}

    reference operator*() const { return m_currentVal; }
    pointer operator->() const { return &m_currentVal; }

    Iterator& operator++()
    {
        Increment();
        return *this;
    }
    Iterator operator++(int)
    {
        Iterator prev(*this);
        Increment();
        return prev;
    }

    friend bool operator==(const Iterator& lhs, const Iterator& rhs) { return lhs.Equal(rhs); }
    friend bool operator!=(const Iterator& lhs, const Iterator& rhs) { return !lhs.Equal(rhs); }

private:
    void Increment();

    bool Equal(const Iterator& other) const;

    std::optional<ListAccessorEnumeratorPtr> m_iterator;
    bool m_isFinished = true;
    mutable uint64_t m_currentIndex = 0;
    mutable InternalValue m_currentVal;
};
JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

// A variable name with its hash, computed once when the template is parsed, so that a
// lookup through several scopes hashes nothing
struct HashedName
{
    std::string_view name;
    size_t hash;

    static size_t Hash(std::string_view name) noexcept { return detail::HashName(name.data(), name.size()); }
    // The key a scope keeps for the name (ScopeRef)
    explicit operator std::string() const { return std::string(name); }
};

struct NameHash
{
    using is_transparent = void;
    using is_avalanching = void;
    size_t operator()(const std::string& name) const noexcept { return HashedName::Hash(name); }
    size_t operator()(const HashedName& name) const noexcept { return name.hash; }
};

struct NameEqual
{
    using is_transparent = void;
    bool operator()(const std::string& lhs, const std::string& rhs) const noexcept { return lhs == rhs; }
    bool operator()(const std::string& lhs, const HashedName& rhs) const noexcept { return Equal(lhs, rhs.name); }
    bool operator()(const HashedName& lhs, const std::string& rhs) const noexcept { return Equal(lhs.name, rhs); }

    // Variable names are short: up to 16 bytes they compare as two overlapping words
    // instead of a call to memcmp (docs/tasks/0100)
    static bool Equal(std::string_view lhs, std::string_view rhs) noexcept
    {
        const auto size = lhs.size();
        if (size != rhs.size())
        {
            return false;
        }
        if (size >= 8 && size <= 16)
        {
            return Load<uint64_t>(lhs, 0) == Load<uint64_t>(rhs, 0) && Load<uint64_t>(lhs, size - 8) == Load<uint64_t>(rhs, size - 8);
        }
        if (size >= 4 && size < 8)
        {
            return Load<uint32_t>(lhs, 0) == Load<uint32_t>(rhs, 0) && Load<uint32_t>(lhs, size - 4) == Load<uint32_t>(rhs, size - 4);
        }
        if (size < 4)
        {
            // Covers every byte of 1-3 byte names
            return size == 0 || (lhs[0] == rhs[0] && lhs[size / 2] == rhs[size / 2] && lhs[size - 1] == rhs[size - 1]);
        }
        return std::memcmp(lhs.data(), rhs.data(), size) == 0;
    }

private:
    // sizeof(T) bytes of str from offset, which the caller keeps in range
    template<typename T>
    static T Load(std::string_view str, size_t offset) noexcept
    {
        T result;
        std::memcpy(&result, &str[offset], sizeof(T));
        return result;
    }
};

// Its storage counts against the memory budget of the render that allocates it (CountedAllocator, docs/tasks/0508)
using InternalValueMap = detail::StableMap<std::string, InternalValue, NameHash, NameEqual, CountedAllocator<std::pair<std::string, InternalValue>>>;

// The attributes of `map` when it is an object made of a map it owns (CreateObjectAdapter), read in place; else null
inline const InternalValueMap* ObjectItemsOf(const MapRef& map)
{
    return static_cast<const InternalValueMap*>(map.GetObjectItems());
}

MapAdapter CreateMapAdapter(InternalValueMap&& values);
MapAdapter CreateMapAdapter(InternalDict&& values);
MapAdapter CreateMapAdapter(TemplateDict&& values);
// Jinja2's namespace(): a shared mapping whose attributes `set ns.attr = ...` assigns
MapAdapter CreateNamespaceAdapter(InternalDict&& values);
MapAdapter CreateNamespaceAdapter(TemplateDict&& values);
// An object of the Python class `className` (a string literal) whose attributes are `values`:
// cycler() and joiner()
MapAdapter CreateObjectAdapter(InternalValueMap&& values, const char* className);
// An object of `className` that prints as <className repr(reprArgument)>
MapAdapter CreateObjectAdapter(InternalValueMap&& values, const char* className, InternalValue reprArgument);
// As above, the object being `identity` for `is` and ==: the copies of one object that a frame's copy rebuilds with other
// values stay the same object (docs/tasks/0529)
MapAdapter CreateObjectAdapter(InternalValueMap&& values, const char* className, InternalValue reprArgument, std::shared_ptr<const void> identity);
// The `identity` such an object was made with, else null
std::shared_ptr<const void> ObjectIdentityOf(const MapRef& map);
// Python's read-only mappingproxy of `dict`, a dict view's `mapping` (docs/tasks/0523): it reads the dict live and
// has only the dict's reading methods
MapAdapter CreateMappingProxy(InternalValue dict);
// x.__class__ of a value the engine made (docs/tasks/0476): the Python class it stands for, as a read-only object
// that prints as <class 'str'> and equals only itself; nullopt for a host object or a value whose class the engine
// does not know
std::optional<InternalValue> MakeClassObject(const InternalValue& value);
// The class named `className` (str, Markup, StrictUndefined, ...), as MakeClassObject gives it; nullopt for a name
// it does not know
std::optional<InternalValue> MakeNamedClassObject(std::string_view className);
// `__mro__`, `__bases__` and `mro` of a class object (docs/tasks/0490); nullopt for any other name or value
std::optional<InternalValue> ClassObjectAttribute(const InternalValue& value, std::string_view attr);
// The global that is the class `name` of `module` in Jinja2 (range, dict, cycler, joiner, namespace), the same object
// for every render (global_functions.cpp); nullopt for another class
std::optional<InternalValue> ClassGlobalOf(std::string_view module, std::string_view name);
// The function `name` of the class global `className` (Cycler.next, Joiner.__call__), a method's __func__; nullopt for
// a class without one (docs/tasks/0653)
std::optional<InternalValue> ClassGlobalMethod(std::string_view className, std::string_view name);
// The global Python Jinja2 has as `module.qualname`: the class globals and `lipsum` (jinja2.utils.generate_lorem_ipsum),
// one object for every render (\ref PythonGlobal); nullopt for any other name
std::optional<InternalValue> PythonGlobalOf(std::string_view module, std::string_view qualname);
// What calling the class `className` does (`(1).__class__('5')`, docs/tasks/0490): Python's constructor for the classes the
// engine has one for, the error Python gives for the rest (global_functions.cpp)
InternalValue CallPythonClass(std::string_view className, const CallParams& params, RenderContext& context);
// The callable of an oldstyle `{% trans %}` block: Markup of its argument under autoescape (Jinja2 MarkSafeIfAutoescape)
const InternalValue& MarkSafeIfAutoescapeFunction();
// Jinja2's TemplateModule of an imported template named `name`: `values` are its exports,
// `output` the text str() prints (docs/tasks/0309)
MapAdapter CreateModuleAdapter(InternalValueMap&& values, InternalValue name, InternalValue output);
MapAdapter CreateMapAdapter(const InternalValueMap* values);
// Shares the map: the adapter keeps it alive (a loop object kept past its loop)
MapAdapter CreateMapAdapter(std::shared_ptr<InternalValueMap> values);
MapAdapter CreateMapAdapter(const GenericMap& values);
MapAdapter CreateMapAdapter(GenericMap&& values);
// The value of a host's map: a map over its accessor, or, where the accessor carries a host object
// (IMapItemAccessor::AsHostObject, public_host_object.h), the object as the engine reads it. The
// one virtual call is all a native map pays for the check
// The engine's value of a GenericMap that carries a host object (IMapItemAccessor::AsHostObject is not null): a host
// map over the bridge, or undefined where the object is MakeUndefined's carrier. Out of line in public_host_object.cpp,
// as few maps carry one
InternalValue HostMapToInternal(const GenericMap& map);
inline InternalValue MapValueOf(const GenericMap& values)
{
    if (const auto* accessor = values.GetAccessor(); accessor && accessor->AsHostObject())
    {
        return HostMapToInternal(values);
    }
    return InternalValue(CreateMapAdapter(values));
}
inline InternalValue MapValueOf(GenericMap&& values)
{
    if (const auto* accessor = values.GetAccessor(); accessor && accessor->AsHostObject())
    {
        return HostMapToInternal(values);
    }
    return InternalValue(CreateMapAdapter(std::move(values)));
}
MapAdapter CreateMapAdapter(const ValuesMap& values);
MapAdapter CreateMapAdapter(ValuesMap&& values);

// The scalar, host value reference or held object of type T in val, if it holds one
template<typename T>
auto GetIf(const InternalValue* val)
{
    const auto& data = detail::InternalValueAccess::Data(*val);
    if constexpr (detail::IsBoxed<T>)
    {
        const auto* box = std::get_if<detail::BoxHandle<T>>(&data);
        return box ? box->value : static_cast<const T*>(nullptr);
    }
    else
    {
        return std::get_if<T>(&data);
    }
}

template<typename T>
auto GetIf(InternalValue* val)
{
    if constexpr (detail::IsBoxed<T>)
    {
        return GetIf<T>(static_cast<const InternalValue*>(val));
    }
    else
    {
        return std::get_if<T>(&detail::InternalValueAccess::Data(*val));
    }
}

inline InternalValue ListRef::GetValueByIndex(int64_t idx) const
{
    if (m_accessor)
    {
        if (auto val = m_accessor->GetItem(idx))
        {
            return std::move(*val);
        }
    }
    return InternalValue();
}

inline InternalValue ListAdapter::GetValueByIndex(int64_t idx) const
{
    return Ref().GetValueByIndex(idx);
}

inline InternalValue MapRef::GetValueByName(const std::string& name) const
{
    return m_accessor ? m_accessor->GetItem(name) : InternalValue();
}

inline InternalValue MapAdapter::GetValueByName(const std::string& name) const
{
    return Ref().GetValueByName(name);
}

inline std::optional<ListAccessorEnumeratorPtr> ListRef::GetEnumerator() const
{
    return m_accessor ? m_accessor->CreateListAccessorEnumerator() : std::optional<ListAccessorEnumeratorPtr>();
}
inline void ListRef::RebindEnumerator(std::optional<ListAccessorEnumeratorPtr>& enumerator) const
{
    if (enumerator && m_accessor && (*enumerator)->Rebind(m_accessor))
    {
        return;
    }
    enumerator = GetEnumerator();
}
inline ListRef::Iterator ListRef::begin() const
{
    return m_accessor ? Iterator(m_accessor->CreateListAccessorEnumerator()) : Iterator();
}
inline ListRef::Iterator ListRef::end() const { return Iterator(); } // NOLINT(readability-convert-member-functions-to-static): container API
inline InternalValueList ListAdapter::ToValueList() const
{
    return Ref().ToValueList();
}

inline ListAdapter::Iterator ListAdapter::begin() const
{
    return Ref().begin();
}
inline ListAdapter::Iterator ListAdapter::end() const { return Iterator(); } // NOLINT(readability-convert-member-functions-to-static): container API

inline ListAdapter ListRef::ToAdapter() const
{
    // A generator through the copy constructor, which clones it; any other list is made in place, with one owner
    // reference and one construction (docs/tasks/0635)
    if (m_owner && m_owner->ClonesOnCopy())
    {
        const ListAdapter shared(m_accessor, ValueObjectPtr(m_owner), m_isTuple);
        return ListAdapter(shared);
    }
    return { m_accessor, ValueObjectPtr(m_owner), m_isTuple };
}

inline MapAdapter MapRef::ToAdapter() const
{
    auto adapter = MapAdapter(m_accessor, ValueObjectPtr(m_owner));
    if (m_isHost)
    {
        adapter.MarkAsHost();
    }
    return adapter;
}

struct KeyValuePair
{
    InternalValue key;
    InternalValue value;
};

inline InternalValue::InternalValue(KeyValuePair&& val)
    : InternalValue(RecursiveWrapper<KeyValuePair>(std::move(val)))
{
}

inline InternalValue::InternalValue(const KeyValuePair& val)
    : InternalValue(RecursiveWrapper<KeyValuePair>(val))
{
}

inline std::vector<KeyValuePair> MapRef::GetEntries() const
{
    return m_accessor ? m_accessor->GetEntries() : std::vector<KeyValuePair>();
}

inline std::vector<KeyValuePair> MapAdapter::GetEntries() const
{
    return Ref().GetEntries();
}

inline std::vector<KeyValuePair> MapRef::GetItemEntries() const
{
    return m_accessor ? m_accessor->GetItemEntries() : std::vector<KeyValuePair>();
}

inline std::vector<KeyValuePair> MapAdapter::GetItemEntries() const
{
    return Ref().GetItemEntries();
}

inline InternalValueList MapRef::GetKeyValues() const
{
    return m_accessor ? m_accessor->GetKeyValues() : InternalValueList();
}

inline InternalValueList MapAdapter::GetKeyValues() const
{
    return Ref().GetKeyValues();
}

inline std::optional<InternalValue> MapRef::FindItem(const InternalValue& key) const
{
    return m_accessor ? m_accessor->FindItem(key) : std::nullopt;
}

inline std::optional<InternalValue> MapAdapter::FindItem(const InternalValue& key) const
{
    return Ref().FindItem(key);
}

// The list or map a value holds, if it holds one: `if (auto list = AsList(val)) list->GetSize()`.
// Not for temporaries, which the view would outlive
inline std::optional<ListRef> AsList(const InternalValue& val)
{
    if (const auto* list = std::get_if<detail::ListHandle>(&detail::InternalValueAccess::Data(val)))
    {
        return ListRef(list->accessor, detail::InternalValueAccess::Object(val), list->isTuple);
    }
    return std::nullopt;
}
std::optional<ListRef> AsList(const InternalValue&&) = delete;

inline std::optional<MapRef> AsMap(const InternalValue& val)
{
    if (const auto* map = std::get_if<detail::MapHandle>(&detail::InternalValueAccess::Data(val)))
    {
        return MapRef(map->accessor, detail::InternalValueAccess::Object(val), map->isHost);
    }
    return std::nullopt;
}
std::optional<MapRef> AsMap(const InternalValue&&) = delete;

// The text of a string value of character type CharT, stored or viewed. None for any other
// value, a string of the other character type and a reference to a host string included.
// A short string is stored in the value itself: the view lives no longer than the value
template<typename CharT>
std::optional<std::basic_string_view<CharT>> AsStringView(const InternalValue& val)
{
    const auto& data = detail::InternalValueAccess::Data(val);
    if (const auto* str = std::get_if<detail::SmallString<CharT>>(&data))
    {
        return str->View();
    }
    if (const auto* str = std::get_if<detail::HeapString<CharT>>(&data))
    {
        return str->object->View();
    }
    if (const auto* str = std::get_if<detail::StringView<CharT>>(&data))
    {
        return str->View();
    }
    return std::nullopt;
}
template<typename CharT>
std::optional<std::basic_string_view<CharT>> AsStringView(const InternalValue&&) = delete;

// The integer outside int64 a value holds, if it holds one. Not for temporaries, which the view would outlive
inline std::optional<BigIntView> AsBigInt(const InternalValue& val)
{
    if (const auto* big = std::get_if<detail::BigIntHandle>(&detail::InternalValueAccess::Data(val)))
    {
        return BigIntView{ *big->object };
    }
    return std::nullopt;
}
std::optional<BigIntView> AsBigInt(const InternalValue&&) = delete;

// The text of a string value as a string of its own, for code that edits it (a value keeps its
// characters in its object, so they are always copied). None for any other value
std::optional<TargetString> TakeString(InternalValue&& val);

// A string value of either character type, Markup included; not a reference to a host string
inline bool IsStringValue(const InternalValue& val)
{
    return val.Kind() == ValueKind::String;
}

// A string value that views text it does not own (an item of a host list or map read in place)
inline bool IsStringView(const InternalValue& val)
{
    const auto index = detail::InternalValueAccess::Data(val).index();
    return index == detail::IndexOf<detail::StringView<char>> || index == detail::IndexOf<detail::StringView<wchar_t>>;
}


// The object a bound method is bound to, as the method's repr prints it. It holds no
// template value, so the cycle collector need not see it
class IBoundReceiver
{
public:
    IBoundReceiver() = default;
    IBoundReceiver(const IBoundReceiver&) = delete;
    IBoundReceiver(IBoundReceiver&&) = delete;
    IBoundReceiver& operator=(const IBoundReceiver&) = delete;
    IBoundReceiver& operator=(IBoundReceiver&&) = delete;
    virtual ~IBoundReceiver() = default;

    // The Python class of the object (LoopContext)
    [[nodiscard]] virtual const char* GetClassName() const = 0;
    // The repr of the object (<LoopContext 1/2>)
    [[nodiscard]] virtual std::string Repr() const = 0;
    // The identity of the object (IMapAccessor::GetIdentity) that stores the method and gives a new one on each read of
    // the attribute, as a cycler's `next` (NoteItemRead); null when each read makes the method anew (loop.cycle)
    [[nodiscard]] virtual const void* StoringObject() const noexcept { return nullptr; }
    // The object as a value, the method's __self__, when the receiver can give it (loop.cycle's loop while its frame
    // holds it, docs/tasks/0653); undefined otherwise
    [[nodiscard]] virtual InternalValue Self() const { return {}; }
};

struct BoundMethodCall;

class Callable
{
public:
    enum Kind : std::uint8_t
    {
        GlobalFunc,
        SpecialFunc,
        Macro,
        UserCallable
    };
    using ExpressionCallable = std::function<InternalValue(const CallParams&, RenderContext&)>;
    using StatementCallable = std::function<void(const CallParams&, OutStream&, RenderContext&)>;

    using CallableHolder = std::variant<ExpressionCallable, StatementCallable>;

    enum class Type
    {
        Expression,
        Statement
    };

    // The function is shared by the copies: a callable is copied each time its name is looked
    // up for a call, and copying a std::function copies everything it captured
    Callable(Kind kind, ExpressionCallable&& callable)
        : m_kind(kind)
        , m_callable(MakeHolder(std::move(callable), 0))
    {
    }

    // `functorBytes`: the size of the functor `callable` holds when std::function keeps it on the heap (a macro's
    // body), which counts against the memory budget with the holder, and is given back when the last copy goes
    // (docs/tasks/0530)
    Callable(Kind kind, StatementCallable&& callable, std::size_t functorBytes = 0)
        : m_kind(kind)
        , m_callable(MakeHolder(std::move(callable), functorBytes))
    {
    }

    [[nodiscard]] auto GetType() const
    {
        return m_callable->index() == 0 ? Type::Expression : Type::Statement;
    }

    [[nodiscard]] auto GetKind() const
    {
        return m_kind;
    }

    [[nodiscard]] const CallableHolder& GetCallable() const
    {
        return *m_callable;
    }

    [[nodiscard]] auto& GetExpressionCallable() const
    {
        return std::get<ExpressionCallable>(*m_callable);
    }

    [[nodiscard]] auto& GetStatementCallable() const
    {
        return std::get<StatementCallable>(*m_callable);
    }

    // A macro that is a block's reference, `self.b` or super() (Jinja2's BlockReference): its result is Markup under
    // another setting than a macro's (ResultIsMarkup)
    void SetBlockReference() { m_isBlockReference = true; }
    [[nodiscard]] bool IsBlockReference() const { return m_isBlockReference; }

    void SetKeepAlive(std::shared_ptr<const void> keepAlive) { m_keepAlive = std::move(keepAlive); }
    [[nodiscard]] const void* GetKeepAlive() const { return m_keepAlive.get(); }
    [[nodiscard]] std::shared_ptr<const void> ShareKeepAlive() const { return m_keepAlive; }
    // Whether another Callable shares the body, as `f.__call__` does (docs/tasks/0312)
    [[nodiscard]] bool SharesBody() const noexcept { return m_callable && m_callable.use_count() != 1; } // use_count: read on the thread that runs the module's calls, which holds its lock

    // Attributes visible through `callable.name` (macro.name, macro.arguments, ...)
    void SetAttributes(std::shared_ptr<const InternalValueMap> attributes)
    {
        m_attributes = std::move(attributes);
    }

    [[nodiscard]] const std::shared_ptr<const InternalValueMap>& GetAttributes() const
    {
        return m_attributes;
    }

    // A bound method made anew on each read (loop.cycle): equal to another read of the same
    // method of the same object, as Python's bound methods compare. `self` must stay valid
    // while the callable lives (it captures the object); `method` is a static name
    void SetBoundMethod(const void* self, const char* method)
    {
        m_boundSelf = self;
        m_boundMethod = method;
    }
    // As above, with the object the method is bound to, which its repr prints:
    // <bound method LoopContext.cycle of <LoopContext 1/2>> (docs/tasks/0305)
    void SetBoundMethod(const void* self, const char* method, std::shared_ptr<const IBoundReceiver> receiver)
    {
        SetBoundMethod(self, method);
        m_boundReceiver = std::move(receiver);
    }
    // The object of a bound method's repr; null for other callables
    [[nodiscard]] const std::shared_ptr<const IBoundReceiver>& GetBoundReceiver() const { return m_boundReceiver; }
    // Marks this copy of a bound method as another read of it, which Python makes a new object: not `sameas` an earlier
    // read whose function it shares (a cycler's stored `next`), still == to it (docs/tasks/0625)
    void NewRead() noexcept;
    // A new read of a bound method its object stores, as a method bound to a value (BoundMethodCall): a copy with a
    // function of its own, so that each holder stays the sole owner of the receiver it holds and the cycle collector
    // still follows it (TraverseBoxed); nullopt for any other callable (docs/tasks/0625)
    // `object` is what the method was read from, its __self__ (BoundMethodCall::object)
    [[nodiscard]] std::optional<Callable> NewReadCopy(const InternalValue& object) const;
    // The name of a bound method; null for other callables
    [[nodiscard]] const char* GetBoundMethod() const { return m_boundMethod; }

    // The str() and repr() of a callable whose Python counterpart prints without an address,
    // such as the classes among the globals (<class 'range'>); a static text, not an
    // attribute, so range.name stays undefined (docs/tasks/0305)
    void SetRepr(const char* repr) { m_repr = repr; }
    [[nodiscard]] const char* GetRepr() const { return m_repr; }

    // Who the callable is, as Python hashes and compares (==) a function or a method: dict keys
    // (MakeDictKey) and IsEqual both read it, so the two cannot disagree (docs/tasks/0212)
    struct Identity
    {
        // The function the copies share; for a bound method (SetBoundMethod), the object
        const void* object = nullptr;
        // A bound method's name (SetBoundMethod); null otherwise
        const char* method = nullptr;
        // A method bound to a value (BoundMethodCall): the function and the receiver decide
        const BoundMethodCall* call = nullptr;
        // A user callable: the generation of its jinja2::UserCallable, as each read of one from a
        // host container converts it anew (object is null then)
        uint64_t userCallable = 0;
    };
    [[nodiscard]] Identity GetIdentity() const;

    // Python's ==: functions and macros equal themselves (the copies of one callable share its
    // function), a user callable converted from the same jinja2::UserCallable is the same, and
    // two reads of a method equal each other when their receivers are the same (l.append)
    [[nodiscard]] bool IsEqual(const Callable& other) const;
    // Python's `is` (sameas): as IsEqual, except that two reads of a method bound to a value
    // are two objects, made anew on each read
    [[nodiscard]] bool IsSame(const Callable& other) const;

private:
    // Visits the receiver of a bound method and the attributes, when this callable alone holds them
    friend void TraverseBoxed(const Callable& callable, const TraverseFn& fn);

    // The shared function and what it charged to the render's memory budget beyond its own block
    struct CountedHolder : CallableHolder
    {
        template<typename F>
        CountedHolder(F&& function, std::uint64_t functorBytes)
            : CallableHolder(std::forward<F>(function))
        {
            // Charged as a counted block's header-less part; released only when it was charged (docs/tasks/0483)
            if (functorBytes != 0 && RenderMemoryCounted())
            {
                m_charged = functorBytes;
                ChargeObjectMemory(m_charged);
            }
        }
        CountedHolder(const CountedHolder&) = delete;
        CountedHolder& operator=(const CountedHolder&) = delete;
        ~CountedHolder()
        {
            if (m_charged != 0)
            {
                ReleaseRenderMemory(m_charged);
            }
        }
        std::uint64_t m_charged = 0;
    };

    // The holder and its control block come from CountedAllocator, so they count against the render's memory budget
    template<typename F>
    static std::shared_ptr<const CallableHolder> MakeHolder(F&& function, std::size_t functorBytes)
    {
        return std::allocate_shared<const CountedHolder>(CountedAllocator<CountedHolder>(), std::forward<F>(function), functorBytes);
    }

    Kind m_kind;
    bool m_isBlockReference = false;
    // Which read of a bound method this copy is (NewRead); 0 for a callable read as it was made. In the padding after m_kind
    std::uint32_t m_read = 0;
    std::shared_ptr<const CallableHolder> m_callable;
    std::shared_ptr<const InternalValueMap> m_attributes;
    const void* m_boundSelf = nullptr;
    const char* m_boundMethod = nullptr;
    std::shared_ptr<const IBoundReceiver> m_boundReceiver;
    const char* m_repr = nullptr;
    // What this copy of the callable keeps alive (MacroStatement::MakeCallable: the copy of
    // the frames a macro was defined in, ClosureCapture). Apart from the shared function, so
    // that a copy may drop it and stay the same callable (MacroStatement::WeakenCapture)
    std::shared_ptr<const void> m_keepAlive;
};

// The function of a method bound to its receiver (methods::MakeBoundMethod): a type of its
// own, so that the cycle collector finds the receiver it holds (TraverseBoxed)
struct BoundMethodCall
{
    using Method = InternalValue (*)(const InternalValue& self, const CallParams& params, RenderContext& context);

    BoundMethodCall(InternalValue receiver, Method method)
        : self(std::move(receiver))
        , invoke(method)
    {
    }

    InternalValue operator()(const CallParams& params, RenderContext& context) const { return invoke(self, params, context); }

    InternalValue self;
    Method invoke;
    // The object a new read of a stored method was read from (Callable::NewReadCopy), its __self__ where `self` is the
    // state the method works on rather than that object (a cycler's `next`); undefined otherwise. Kept here, not as an
    // attribute, so that a read allocates no map (docs/tasks/0653)
    InternalValue object;
};


inline InternalValue::InternalValue(Callable&& val)
    : InternalValue(RecursiveWrapper<Callable>(std::move(val)))
{
}

inline InternalValue::InternalValue(const Callable& val)
    : InternalValue(RecursiveWrapper<Callable>(val))
{
}

inline bool IsEmpty(const InternalValue& val)
{
    return val.IsUndefined() || val.IsNone();
}

class RenderContext;

template<typename Fn>
auto MakeDynamicProperty(Fn&& fn)
{
    return CreateMapAdapter(InternalValueMap{
        { "value()", Callable(Callable::GlobalFunc, std::forward<Fn>(fn)) } });
}

// A "character" of a template string is a Unicode code point, as in Python: narrow strings
// are read as UTF-8, wide ones as UTF-16 or UTF-32 depending on the size of wchar_t. Malformed
// input never fails: a stray continuation unit stays with the code point before it.
inline bool IsCodePointTail(char ch)
{
    return (static_cast<unsigned char>(ch) & 0xC0) == 0x80;
}

// A code unit as a number, without sign extension: char is signed on most platforms, and
// wchar_t is signed on Linux and unsigned on Windows
inline uint32_t CodeUnit(char ch)
{
    return static_cast<unsigned char>(ch);
}

inline uint32_t CodeUnit(wchar_t ch)
{
    return static_cast<uint32_t>(static_cast<std::make_unsigned_t<wchar_t>>(ch));
}

namespace detail
{
// Decodes one code point from UTF-8 (char) or UTF-16/UTF-32 (wchar_t) starting at pos and
// returns the number of code units it takes. Malformed input yields one unit as is.
inline size_t DecodeCodePoint(std::string_view str, size_t pos, uint32_t& cp)
{
    auto unit = [&str](size_t idx) { return static_cast<uint32_t>(static_cast<unsigned char>(str[idx])); };
    uint32_t lead = unit(pos);
    size_t len = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2
                               : (lead >> 4) == 0xe   ? 3
                               : (lead >> 3) == 0x1e  ? 4
                                                      : 0;
    cp = lead;
    if (len <= 1 || pos + len > str.size())
    {
        return 1;
    }

    uint32_t result = lead & (0xff >> (len + 1));
    for (size_t idx = 1; idx != len; ++idx)
    {
        uint32_t next = unit(pos + idx);
        if ((next & 0xc0) != 0x80)
        {
            return 1;
        }
        result = (result << 6) | (next & 0x3f);
    }
    static const uint32_t minValue[] = { 0, 0, 0x80, 0x800, 0x10000 };
    if (result < minValue[len] || result > 0x10ffff || (result >= 0xd800 && result <= 0xdfff))
    {
        return 1;
    }
    cp = result;
    return len;
}

inline size_t DecodeCodePoint(std::wstring_view str, size_t pos, uint32_t& cp)
{
    cp = CodeUnit(str[pos]);
    if (sizeof(wchar_t) == 2 && cp >= 0xd800 && cp <= 0xdbff && pos + 1 < str.size())
    {
        auto low = CodeUnit(str[pos + 1]);
        if (low >= 0xdc00 && low <= 0xdfff)
        {
            cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
            return 2;
        }
    }
    return 1;
}
} // namespace detail

inline bool IsCodePointTail(wchar_t ch)
{
    if constexpr (sizeof(wchar_t) != 2)
    {
        return false;
    }
    const auto unit = CodeUnit(ch);
    return unit >= 0xDC00 && unit <= 0xDFFF;
}

template<typename CharT>
size_t CodePointCount(std::basic_string_view<CharT> str)
{
    // A leading continuation unit still starts a character (see SplitCodePoints)
    auto starts = std::count_if(str.begin(), str.end(), [](CharT ch) { return !IsCodePointTail(ch); });
    return static_cast<size_t>(starts) + (!str.empty() && IsCodePointTail(str[0]) ? 1 : 0);
}

// The offset of the character after the one starting at pos (pos < str.size())
template<typename CharT>
size_t NextCodePoint(std::basic_string_view<CharT> str, size_t pos)
{
    ++pos;
    while (pos < str.size() && IsCodePointTail(str[pos]))
    {
        ++pos;
    }
    return pos;
}

// Calls fn with each character of str in order, as SplitCodePoints splits them
template<typename CharT, typename Fn>
void ForEachCodePoint(std::basic_string_view<CharT> str, const Fn& fn)
{
    for (size_t start = 0; start != str.size();)
    {
        const auto end = NextCodePoint(str, start);
        fn(str.substr(start, end - start));
        start = end;
    }
}

template<typename CharT>
std::vector<std::basic_string_view<CharT>> SplitCodePoints(std::basic_string_view<CharT> str)
{
    std::vector<std::basic_string_view<CharT>> result;
    if (CountsWork())
    {
        ForEachCodePoint(str, [&result](auto ch) {
            CountWork();
            result.push_back(ch);
        });
        return result;
    }
    ForEachCodePoint(str, [&result](auto ch) { result.push_back(ch); });
    return result;
}

InternalValue Subscript(const InternalValue& val, const InternalValue& subscript, RenderContext* values);
InternalValue Subscript(const InternalValue& val, const std::string& subscript, RenderContext* values);
// `value`, an attribute or item a template read from `container` (x.name, x[key]), as a new read of it: a method of the
// object that stores it, such as a cycler's `next`, becomes another object for `is sameas`, as Python makes one per
// read; a method stored in a list or another object's attribute stays the object it was (docs/tasks/0625)
void NoteBoundMethodRead(InternalValue& value, const InternalValue& container);
inline void NoteItemRead(InternalValue& value, const InternalValue& container)
{
    if (GetIf<Callable>(&value))
    {
        NoteBoundMethodRead(value, container);
    }
}
// Subscript(val, name, &values) for a template's read of x.name, which also notes the read (NoteItemRead)
InternalValue SubscriptRead(const InternalValue& val, const std::string& subscript, RenderContext& values);
// As ResolveCallOperator, for a map or callable a template reads from `container` (NoteItemRead)
void ResolveReadItem(InternalValue& result, const InternalValue& container, RenderContext& values);
// SubscriptRead of `map`, which `container` holds. Inline: a frame of its own would have a stack canary, as every
// frame that calls for a value has with GCC (docs/tasks/0454)
inline InternalValue SubscriptRead(const MapRef& map, const InternalValue& container, const std::string& subscript, RenderContext& values)
{
    auto result = map.GetValueByName(subscript);
    // One comparison for the usual scalars and strings
    if (detail::InternalValueAccess::Data(result).index() >= detail::IndexOf<detail::MapHandle>)
    {
        ResolveReadItem(result, container, values);
    }
    return result;
}
// The call operator of an engine object (joiner(), loop) is the engine's slot, which the call path
// reads with Subscript(fn, "operator()"); x['operator()'] does not see it, as Python's objects
// have no such item. A namespace's attributes are its own (docs/tasks/0420)
bool IsEngineCallSlot(const MapRef& map, std::string_view name);
// The size precheck keeps the call off every other subscript. A namespace's `__class__` is hidden as well: Python reads
// the class of the object, whatever `{% set ns.__class__ = 5 %}` stored (docs/tasks/0490)
inline bool IsHiddenCallSlot(const MapRef& map, std::string_view name)
{
    if (name.size() == std::string_view("operator()").size())
    {
        return IsEngineCallSlot(map, name);
    }
    return name.size() == std::string_view("__class__").size() && name == "__class__" && map.IsNamespace();
}
// Python's val[start:stop:step] on lists and strings; an empty start, stop or step is omitted
InternalValue Slice(const InternalValue& val, const InternalValue& start, const InternalValue& stop, const InternalValue& step);
std::string AsString(const InternalValue& val);
ListAdapter ConvertToList(const InternalValue& val, bool& isConverted, bool strictConversion = true);
// A dictsort or items pair (a KeyValuePair) as the two-item tuple Python has, for a consumer that reads a tuple through
// AsList (docs/tasks/0689); the value itself where it is no pair
InternalValue PairAsTuple(const InternalValue& val);
// The same without a copy of a non-pair: `val` itself, or for a pair the tuple, kept in `storage`
const InternalValue& PairAsTuple(const InternalValue& val, InternalValue& storage);
// What a `for` loop walks: ConvertToList(val, isConverted, false), but a dict the template owns as a live keys view
ListAdapter ConvertToLoopList(const InternalValue& val, bool& isConverted);

// Containers of values (lists, call arguments, slots) move them when they grow only if the
// move cannot throw; otherwise they copy every item (docs/tasks/0140)
static_assert(std::is_nothrow_move_constructible_v<InternalValue>);
static_assert(std::is_nothrow_move_assignable_v<InternalValue>);
Value IntValue2Value(const InternalValue& val);
// An environment's global for the snapshot of the globals (template_impl.h): a list or map borrows
// the global's storage and keeps `owner`, the globals map, alive; a string is copied (docs/tasks/0318)
InternalValue LendGlobal(const Value& value, const std::shared_ptr<const void>& owner);
Value OptIntValue2Value(std::optional<InternalValue> val);
// A tuple the host owns, as the public form of the engine's tuple (IListItemAccessor::IsTuple): it holds `items`, which
// own their strings, and has an identity of its own
Value MakeOwnedTuple(ValuesList items);
// A dict with keys that are not all strings, which the host owns: `snapshot` has the entries under the keys' str()
// spelling, for the lookups and GetKeys, and `items` under their own keys, for GetItems. It has an identity of its own
Value MakeOwnedKeyedMap(ValuesMap snapshot, std::vector<std::pair<Value, Value>> items);

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_INTERNAL_VALUE_H
