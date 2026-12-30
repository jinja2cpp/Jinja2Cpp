#ifndef JINJA2CPP_SRC_NODE_ARENA_H
#define JINJA2CPP_SRC_NODE_ARENA_H

#include "contracts.h"
#include "small_vector.h"
#include "span.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

#ifdef _MSC_VER
#define JINJA2CPP_ARENA_INLINE __forceinline
#else
#define JINJA2CPP_ARENA_INLINE __attribute__((always_inline))
#endif

// The handles a parse tree is linked with (docs/design/0118-parse-tree-arena-plan.md).
//
// Every node of a template's tree belongs to the template's arena, and nodes refer to each
// other by NodeRef and ArenaSpan: 32-bit offsets, never pointers. A handle is resolved only
// through the arena that made it: NodeArena while the template is parsed, ArenaView
// (RenderContext::Nodes) during a render.
//
// The parse bump-allocates nodes and lists from a few blocks, and a handle is the number
// of bytes allocated before its object. Seal then moves everything into one buffer of
// exactly that size, where each object lands at its handle's offset: no handle changes,
// and the template keeps no slack (phase P4).

#ifndef JINJA2CPP_NODEREF_CHECKS_LEVEL
#error "JINJA2CPP_NODEREF_CHECKS_LEVEL comes with the jinja2cpp target (CMake option JINJA2CPP_NODEREF_CHECKS)"
#endif

namespace jinja2
{
inline namespace v2
{
// How much a handle is checked before it is followed (CMake JINJA2CPP_NODEREF_CHECKS):
// 0 (OFF): never. 1 (ON, the Release default): Seal checks every handle of the tree, and
// a render checks the ones that cross into another template. 2 (FULL, Debug, sanitizer and
// fuzz builds): every access too
constexpr int NodeRefChecks = JINJA2CPP_NODEREF_CHECKS_LEVEL;
static_assert(NodeRefChecks >= 0 && NodeRefChecks <= 2, "JINJA2CPP_NODEREF_CHECKS_LEVEL is 0, 1 or 2");

// A handle that does not point at a node of its type: a bug, never a template's fault
class InvalidNodeRef : public std::logic_error
{
public:
    InvalidNodeRef()
        : std::logic_error("invalid node reference")
    {
    }
};

// What a node is, stored in its header: checks a downcast without RTTI
enum class NodeKind : std::uint8_t
{
    None, // not made by a NodeArena
    // Expressions
    FullExpr,
    NameRef,
    SelfRef,
    SubscriptExpr,
    LoopAttrExpr,
    FilteredExpr,
    ConstantExpr,
    ScalarConstantExpr,
    TupleExpr,
    DictExpr,
    UnaryExpr,
    IsExpr,
    BinaryExpr,
    OperatorChainExpr,
    InLiteralExpr,
    ConstFormatExpr,
    CompareExpr,
    ConcatExpr,
    SliceExpr,
    TupleSliceExpr,
    InterceptedExpr,
    CallExpr,
    FilterChain,
    IfExpr,
    // Renderers
    ComposedBody,
    RawText,
    ExprRenderer,
    FinalizedExprRenderer,
    StaticExprRenderer,
    FoldedExprRenderer,
    FoldedByChoiceExprRenderer,
    FinalizedText,
    TemplateRoot,
    ForStmt,
    IfStmt,
    ElseBranchStmt,
    SetLineStmt,
    SetRawBlockStmt,
    SetFilteredBlockStmt,
    BlockStmt,
    ExtendsStmt,
    IncludeStmt,
    ImportStmt,
    MacroStmt,
    MacroCallStmt,
    DoStmt,
    TransStmt,
    LoopControlStmt,
    WithStmt,
    GenerationStmt,
    FilterStmt,
    AutoescapeStmt,
    BindUndefinedStmt,
    ChainAliasesStmt,
    OutputCheckStmt,
    // Objects the arena moves through their own vptr (ArenaObjectBase)
    FilterObject,
    TesterObject,
};
// The number of kinds, None included
constexpr std::uint8_t NodeKindCount = static_cast<std::uint8_t>(NodeKind::TesterObject) + 1;

// The kinds of a class family: a root class that has subclasses of many kinds says which
// with a static Family, and names itself as its FamilyOwner, so that a class between it
// and its subclasses does not claim the whole family
struct KindRange
{
    NodeKind first;
    NodeKind last;

    [[nodiscard]] constexpr bool Contains(NodeKind kind) const { return kind >= first && kind <= last; }
};

// The header every arena node starts with, after its vptr
class ArenaNode
{
public:
    [[nodiscard]] NodeKind GetKind() const { return m_kind; }

private:
    friend class NodeArena;
    NodeKind m_kind = NodeKind::None;
};

// The base of a class family the arena does not list class by class, filters and tests: an
// object of it moves itself when the arena seals. One made on the heap never moves
class ArenaObjectBase : public ArenaNode
{
public:
    virtual ~ArenaObjectBase() = default;

    // Moves the object to where the arena keeps its header at `to`
    virtual void RelocateTo(std::byte* /*to*/) { std::terminate(); }

protected:
    ArenaObjectBase() = default;
    ArenaObjectBase(const ArenaObjectBase&) = default;
    ArenaObjectBase(ArenaObjectBase&&) = default;
    ArenaObjectBase& operator=(const ArenaObjectBase&) = default;
    ArenaObjectBase& operator=(ArenaObjectBase&&) = default;
};

class ArenaView;
class NodeArena;
class SealedArena;

namespace detail
{
template<typename Derived>
class ArenaAccess;
// Makes handles from raw offsets and reaches a sealed tree's bytes: defined by the tests only
struct ArenaTestAccess;
class RefChecker;
// render_failure.h
struct TemplateOrigin;
using TemplateOriginPtr = const TemplateOrigin*;
} // namespace detail

// A link to a node of T, or a null link: the node's offset in its arena
template<typename T>
class NodeRef
{
public:
    NodeRef() = default;
    // To a base of T
    template<typename U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
    NodeRef(NodeRef<U> other) // NOLINT(google-explicit-constructor)
        : m_offset(other.m_offset)
    {
        // The offset of a node is also the offset of its base only when both start the
        // same way: nodes derive singly, so a base starts at the node unless one of them
        // has a vptr and the other has not
        static_assert(std::is_polymorphic_v<T> == std::is_polymorphic_v<U>, "a base that starts inside the node");
    }

    explicit operator bool() const { return m_offset != 0; }

private:
    friend class ArenaView;
    friend class NodeArena;
    friend struct detail::ArenaTestAccess;
    friend class detail::RefChecker;
    template<typename U>
    friend class NodeRef;
    template<typename Derived>
    friend class detail::ArenaAccess;

    explicit NodeRef(std::uint32_t offset)
        : m_offset(offset)
    {
    }

    std::uint32_t m_offset = 0;
};

// A list the arena holds: a statement body, the items of a literal, the branches of an `if`
template<typename T>
class ArenaSpan
{
public:
    static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>, "an arena list holds handles");

    ArenaSpan() = default;

    [[nodiscard]] bool empty() const { return m_size == 0; }
    [[nodiscard]] std::size_t size() const { return m_size; }

private:
    friend class ArenaView;
    friend class NodeArena;
    friend struct detail::ArenaTestAccess;
    friend class detail::RefChecker;

    ArenaSpan(std::uint32_t offset, std::uint32_t size)
        : m_offset(offset)
        , m_size(size)
    {
    }

    std::uint32_t m_offset = 0;
    std::uint32_t m_size = 0;
};

// Characters the tree keeps: a variable name, a message. Not NUL-terminated. Nothing that
// can outlive the template may keep a view of them: copy them at that boundary (0118 P5b)
using ArenaText = ArenaSpan<char>;

// A name the tree keeps once, however many expressions use it (0118 phase 6): its text, the
// hash the scopes find it by, and the lookup cache entry its uses share
struct ArenaSymbol
{
    ArenaText text;
    std::size_t hash = 0;
    std::uint32_t cacheSlot = 0;
};

namespace detail
{
template<typename T, typename = void>
struct HasKindMatch : std::false_type
{
};
template<typename T>
struct HasKindMatch<T, std::void_t<decltype(T::MatchesKind(NodeKind::None))>> : std::true_type
{
};
template<typename T, typename = void>
struct HasKind : HasKindMatch<T>
{
};
template<typename T>
struct HasKind<T, std::void_t<decltype(T::Kind)>> : std::true_type
{
};
template<typename T, typename = void>
struct OwnsFamily : std::false_type
{
};
template<typename T>
struct OwnsFamily<T, std::void_t<decltype(T::Family), typename T::FamilyOwner>> : std::is_same<typename T::FamilyOwner, T>
{
};
// Whether a node's kind tells if it is a T
template<typename T>
constexpr bool HasKindCheck = HasKind<T>::value || OwnsFamily<T>::value;

// True if a node of this kind is a T. A class with subclasses in the tree says which kinds
// it covers with a static MatchesKind(NodeKind); its subclasses inherit that, so each of
// them declares its own
template<typename T>
[[nodiscard]] constexpr bool KindIs(NodeKind kind)
{
    static_assert(HasKindCheck<T>, "a class whose kinds the arena does not know");
    if constexpr (HasKindMatch<T>::value)
    {
        return T::MatchesKind(kind);
    }
    else if constexpr (HasKind<T>::value)
    {
        return kind == T::Kind;
    }
    else
    {
        return T::Family.Contains(kind);
    }
}

// Kind checks and downcasts, for the arena while it is built and for a view of it
template<typename Derived>
class ArenaAccess
{
public:
    // True if the node is a T. A class with subclasses in the tree says which kinds it
    // covers with a static MatchesKind(NodeKind); its subclasses inherit that, so each
    // of them declares its own
    template<typename T, typename U>
    [[nodiscard]] bool Is(NodeRef<U> ref) const
    {
        if (!ref)
        {
            return false;
        }
        return KindIs<T>(Self()[ref].GetKind());
    }

    // True if a node of this kind is a T
    template<typename T>
    [[nodiscard]] static bool KindIs(NodeKind kind)
    {
        return detail::KindIs<T>(kind);
    }

    // The node as a T, or a null link if it is not one
    template<typename T, typename U>
    [[nodiscard]] NodeRef<T> As(NodeRef<U> ref) const
    {
        static_assert(std::is_base_of_v<U, T>, "a downcast");
        static_assert(std::is_polymorphic_v<T> == std::is_polymorphic_v<U>, "a node that starts inside its base");
        return Is<T>(ref) ? NodeRef<T>(ref.m_offset) : NodeRef<T>();
    }

    // The node, which is a T
    template<typename T, typename U>
    [[nodiscard]] T& Get(NodeRef<U> ref) const
    {
        const auto node = As<T>(ref);
        JINJA2CPP_ASSERT(node);
        return Self()[node];
    }

    // The characters of a text
    [[nodiscard]] std::string_view Text(ArenaText text) const
    {
        const auto chars = Self()[text];
        return { chars.data(), chars.size() };
    }

private:
    [[nodiscard]] const Derived& Self() const { return static_cast<const Derived&>(*this); }
};

class RefChecker;

// How the arena moves and destroys a node of one kind
struct NodeOps
{
    // Moves the node to where the arena keeps its header at `to`, leaving the original to
    // be destroyed; then checks the handles of the moved node, unless refs is null
    void (*relocate)(ArenaNode& from, std::byte* to, RefChecker* refs);
    // Null for a node whose destructor does nothing: the arena leaves it undestroyed
    void (*destroy)(ArenaNode& node) noexcept;
};

// Where the ArenaNode header of a T lies in it, known without an object: after the vptr
// of a polymorphic class, whose bases list the node's own root first. Checked against
// HeaderOffset on every Make in FULL
template<typename T>
constexpr std::uint32_t HeaderOffsetOf = std::is_polymorphic_v<T> ? sizeof(void*) : 0;

// Where the ArenaNode header of a T lies in it
template<typename T>
std::ptrdiff_t HeaderOffset(T& node)
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
    return reinterpret_cast<std::byte*>(&static_cast<ArenaNode&>(node)) - reinterpret_cast<std::byte*>(&node);
}

// Bitmaps over a tree's bytes, a bit per granule: where the nodes' headers start, and in
// FULL which nodes and lists Seal reached. A header lies at a node's offset or one pointer
// past it, both multiples of the granule
constexpr std::uint32_t BitGranule = sizeof(void*) >= 8 ? 8 : 4;

inline std::size_t BitWords(std::uint32_t bytes)
{
    return ((std::size_t{ bytes } / BitGranule) + 63) / 64;
}

inline bool TestBit(const std::uint64_t* bits, std::uint32_t offset)
{
    const std::size_t idx = offset / BitGranule;
    return ((bits[idx / 64] >> (idx % 64)) & 1U) != 0;
}

inline void SetBit(std::uint64_t* bits, std::uint32_t offset)
{
    const std::size_t idx = offset / BitGranule;
    bits[idx / 64] |= std::uint64_t{ 1 } << (idx % 64);
}

template<typename T>
struct IsNodeRef : std::false_type
{
};
template<typename T>
struct IsNodeRef<NodeRef<T>> : std::true_type
{
};

// Checks the handles of a tree as Seal moves its nodes: each one points inside the tree, at
// the start of a node of its type, and each list lies inside it. Each node class lists its
// handles with `void VisitRefs(RefChecker&) const`, the handles in the heap containers it
// owns included. Never throws: Seal runs it where it cannot unwind, and throws after
class RefChecker final
{
public:
    // starts: the bit of every node's header; validated, in FULL: where to mark what the
    // checks reach
    RefChecker(const std::byte* base, std::uint32_t size, const std::uint64_t* starts, std::uint64_t* validated) noexcept
        : m_base(base)
        , m_size(size)
        , m_nodesSize(size - std::uint32_t{ sizeof(std::uint64_t) })
        , m_starts(starts)
        , m_validated(validated)
    {
    }

    template<typename T>
    void operator()(NodeRef<T> ref) noexcept
    {
        const std::uint32_t offset = ref.m_offset;
        if (offset == 0)
        {
            return;
        }
        // A header is at the node's offset or one pointer past it, both in the granule
        constexpr std::uint32_t alignMask = static_cast<std::uint32_t>(std::max<std::size_t>(alignof(T), BitGranule) - 1);
        const std::uint32_t header = offset + HeaderOffsetOf<T>;
        // In range first, so that the bit and the kind byte are inside the tree. An offset
        // inside the arena's header wraps below it and fails the same compare
        if ((offset & alignMask) != 0 || std::uint64_t{ offset - sizeof(std::uint64_t) } + sizeof(T) > m_nodesSize || !TestBit(m_starts, header))
        {
            m_ok = false;
            return;
        }
        if constexpr (HasKindCheck<T>)
        {
            // The kind byte starts the header; Seal copied every node's bytes first
            if (!KindIs<T>(static_cast<NodeKind>(m_base[header])))
            {
                m_ok = false;
            }
        }
        if constexpr (NodeRefChecks >= 2)
        {
            SetBit(m_validated, header);
        }
    }

    // A list: of handles, each checked too; of other items, only where the list lies
    template<typename T>
    void operator()(ArenaSpan<T> list) noexcept
    {
        if (!CheckSpan(list))
        {
            return;
        }
        if constexpr (IsNodeRef<T>::value)
        {
            All(Items(list));
        }
    }

    // A list of structs: visitItem(checker, item) checks the handles of each
    template<typename T, typename F>
    void operator()(ArenaSpan<T> list, const F& visitItem) noexcept
    {
        if (CheckSpan(list))
        {
            All(Items(list), visitItem);
        }
    }

    // Handles, or pairs with a handle second, in a heap container a node owns
    template<typename Range>
    void All(const Range& items) noexcept
    {
        for (const auto& item : items)
        {
            if constexpr (IsNodeRef<std::decay_t<decltype(item)>>::value)
            {
                (*this)(item);
            }
            else
            {
                (*this)(item.second);
            }
        }
    }

    template<typename Range, typename F>
    void All(const Range& items, const F& visitItem) noexcept
    {
        for (const auto& item : items)
        {
            visitItem(*this, item);
        }
    }

    [[nodiscard]] bool Ok() const noexcept { return m_ok; }

private:
    [[nodiscard]] bool InRange(std::uint32_t offset, std::size_t bytes) const noexcept
    {
        return offset >= sizeof(std::uint64_t) && offset <= m_size && bytes <= m_size - offset;
    }

    template<typename T>
    bool CheckSpan(ArenaSpan<T> list) noexcept
    {
        if (list.empty())
        {
            if (list.m_offset != 0)
            {
                m_ok = false;
            }
            return false;
        }
        if (!InRange(list.m_offset, std::size_t{ list.m_size } * sizeof(T)) || list.m_offset % BitGranule != 0)
        {
            m_ok = false;
            return false;
        }
        if constexpr (NodeRefChecks >= 2)
        {
            SetBit(m_validated, list.m_offset);
        }
        return true;
    }

    template<typename T>
    [[nodiscard]] Span<const T> Items(ArenaSpan<T> list) const noexcept
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return { std::launder(reinterpret_cast<const T*>(m_base + list.m_offset)), list.m_size };
    }

    const std::byte* m_base;
    std::uint32_t m_size;
    // The bytes after the arena's header
    std::uint32_t m_nodesSize;
    const std::uint64_t* m_starts;
    std::uint64_t* m_validated;
    bool m_ok = true;
};

template<typename T>
void Relocate(ArenaNode& from, std::byte* to, RefChecker* refs)
{
    auto& node = static_cast<T&>(from);
    if constexpr (std::is_base_of_v<ArenaObjectBase, T>)
    {
        // An interface: the object knows its class
        node.RelocateTo(to);
    }
    else
    {
        new (to - HeaderOffset(node)) T(std::move(node));
    }
    // Seal passes the checker unless the checks are OFF
    if constexpr (NodeRefChecks >= 1)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        static_cast<const T&>(*std::launder(reinterpret_cast<ArenaNode*>(to))).VisitRefs(*refs);
    }
}

// An F the arena made: moves itself as an F
template<typename F>
class ArenaObject final : public F
{
public:
    using F::F;

    void RelocateTo(std::byte* to) override { new (to - HeaderOffset(*this)) ArenaObject(std::move(*this)); }
};

template<typename T>
void Destroy(ArenaNode& node) noexcept
{
    static_cast<T&>(node).~T();
}

// Whether a node's destructor does nothing, so that the arena never runs it (0118 P5b). A
// class with subclasses keeps its destructor protected, which the standard trait reads as
// not destructible: such a class is probed through a final subclass of it. A class with a
// virtual destructor, the interfaces of filters and tests among them, is never trivial
template<typename T>
constexpr bool TriviallyDestructibleNode()
{
    if constexpr (std::is_final_v<T> || !std::is_polymorphic_v<T> || std::has_virtual_destructor_v<T>)
    {
        return std::is_trivially_destructible_v<T>;
    }
    else
    {
        static_assert(!std::is_abstract_v<T>, "a node kind is a class the arena makes");
        struct Probe final : T
        {
            using T::T;
        };
        return std::is_trivially_destructible_v<Probe>;
    }
}
template<typename T>
constexpr bool IsTriviallyDestructibleNode = TriviallyDestructibleNode<T>();

template<typename T>
constexpr auto DestroyFor() -> decltype(NodeOps::destroy)
{
    if constexpr (IsTriviallyDestructibleNode<T>)
    {
        return nullptr;
    }
    else
    {
        return &Destroy<T>;
    }
}

// The operations of a node kind: one class per kind (node_arena.cpp)
const NodeOps& OpsOf(NodeKind kind);

// The offsets of the nodes an arena made, in the order it made them. Small templates fit
// in the inline part; the list is not movable, as the arena that holds it
class OffsetList // NOLINT(cppcoreguidelines-pro-type-member-init): m_inline is raw storage, filled as nodes are made
{
public:
    OffsetList() = default; // NOLINT(cppcoreguidelines-pro-type-member-init): m_inline is raw storage
    OffsetList(const OffsetList&) = delete;
    OffsetList(OffsetList&&) = delete;
    OffsetList& operator=(const OffsetList&) = delete;
    OffsetList& operator=(OffsetList&&) = delete;
    ~OffsetList() = default;

    // Makes room for one more offset, so that Push cannot fail
    void Reserve()
    {
        if (m_size == m_capacity)
        {
            Grow();
        }
    }
    void Push(std::uint32_t offset) noexcept
    {
        assert(m_size < m_capacity);
        m_data[m_size++] = offset;
    }
    void Clear() noexcept { m_size = 0; }

    [[nodiscard]] std::size_t size() const noexcept { return m_size; }
    [[nodiscard]] const std::uint32_t* data() const noexcept { return m_data; }
    std::uint32_t operator[](std::size_t idx) const noexcept { return m_data[idx]; }

private:
    void Grow();

    static constexpr std::size_t InlineCapacity = 32;
    // Left uninitialized: only the first m_size offsets are read
    std::array<std::uint32_t, InlineCapacity> m_inline; // NOLINT(cppcoreguidelines-pro-type-member-init)
    std::unique_ptr<std::uint32_t[]> m_heap;
    std::uint32_t* m_data = m_inline.data();
    std::size_t m_size = 0;
    std::size_t m_capacity = InlineCapacity;
};

// The start of an arena's buffer, before its first object: an offset of 0 is a null link
struct ArenaHeader
{
    // Bytes of objects and lists, the header included
    std::uint32_t size;
    // Objects to destroy, whose header offsets end the buffer
    std::uint32_t objects;
};
static_assert(sizeof(ArenaHeader) == sizeof(std::uint64_t), "RefChecker starts the tree after the header");

// The header offsets of the objects a sealed tree destroys, at the end of its buffer: read
// and written by memcpy
class OffsetTable
{
public:
    OffsetTable(std::byte* data, std::size_t size) noexcept
        : m_data(data)
        , m_size(size)
    {
    }

    [[nodiscard]] std::size_t size() const noexcept { return m_size; }
    std::uint32_t operator[](std::size_t idx) const noexcept
    {
        std::uint32_t offset = 0;
        std::memcpy(&offset, m_data + ByteOffset(idx), sizeof(offset));
        return offset;
    }
    void Set(std::size_t idx, std::uint32_t offset) const noexcept { std::memcpy(m_data + ByteOffset(idx), &offset, sizeof(offset)); }

private:
    // Where the entry starts: m_data is a byte pointer
    static std::size_t ByteOffset(std::size_t idx) noexcept { return idx * sizeof(std::uint32_t); }

    std::byte* m_data;
    std::size_t m_size;
};

// What a sealed tree keeps after its nodes, each part aligned for its words: the bitmap of
// where the nodes' headers start (unless the checks are OFF), in FULL the bitmap of the
// nodes and lists Seal reached, then the table of the objects to destroy and the template the
// tree comes from (SealedArena::SetOrigin)
struct SealedLayout
{
    std::size_t starts;
    std::size_t validated;
    std::size_t cleanup;
    std::size_t origin;
    std::size_t end;
};
inline SealedLayout LayoutOf(std::uint32_t size, std::uint32_t objects)
{
    // The arena rounds every allocation up to 8 bytes
    JINJA2CPP_ASSERT(size % sizeof(std::uint64_t) == 0);
    const std::size_t words = NodeRefChecks >= 1 ? BitWords(size) : 0;
    SealedLayout layout{};
    layout.starts = size;
    layout.validated = layout.starts + (words * sizeof(std::uint64_t));
    layout.cleanup = layout.validated + (NodeRefChecks >= 2 ? words * sizeof(std::uint64_t) : 0);
    layout.origin = layout.cleanup + (std::size_t{ objects } * sizeof(std::uint32_t));
    layout.end = layout.origin + sizeof(TemplateOriginPtr);
    return layout;
}

// A handle Seal checks although no node holds it: the template's root, or what a test reads
struct RootRef
{
    void (*check)(RefChecker& refs, std::uint32_t offset, std::uint32_t size);
    std::uint32_t offset;
    std::uint32_t size;
};
} // namespace detail

// Resolves the handles of one template's sealed tree. A render holds the view of the
// template whose code runs (RenderContext::Nodes) and switches it where it crosses into
// another template's tree
class ArenaView : public detail::ArenaAccess<ArenaView>
{
public:
    ArenaView() = default;

    template<typename T>
    T& operator[](NodeRef<T> ref) const
    {
        if constexpr (NodeRefChecks >= 2)
        {
            CheckRef(ref);
        }
        JINJA2CPP_ASSERT(ref && InRange(ref.m_offset, sizeof(T)));
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return *std::launder(reinterpret_cast<T*>(m_base + ref.m_offset));
    }

    template<typename T>
    Span<const T> operator[](ArenaSpan<T> list) const
    {
        if constexpr (NodeRefChecks >= 2)
        {
            CheckSpan(list);
        }
        // An empty list has offset 0, which is still inside the buffer: no branch
        JINJA2CPP_ASSERT(list.empty() ? list.m_offset == 0 : InRange(list.m_offset, list.m_size * sizeof(T)));
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return Span<const T>(std::launder(reinterpret_cast<const T*>(m_base + list.m_offset)), list.m_size);
    }

    // The node, after checking that the handle points at the start of a node of its type:
    // for a handle that crosses into this tree from another template's, at every level
    // but OFF. Throws InvalidNodeRef
    template<typename T>
    [[nodiscard]] T& Checked(NodeRef<T> ref) const
    {
        CheckRef(ref);
        if constexpr (NodeRefChecks >= 1)
        {
            if (!IsObjectStart(ref.m_offset + detail::HeaderOffsetOf<T>))
            {
                throw InvalidNodeRef();
            }
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return *std::launder(reinterpret_cast<T*>(m_base + ref.m_offset));
    }

    // The same for every view of one tree, and different from any other tree's while it lives
    [[nodiscard]] const void* Id() const { return m_base; }
    // The same for every use of one symbol of this tree (NodeArena::Intern), and different from
    // any other symbol's and any other live tree's. Never read through
    [[nodiscard]] const void* KeyOf(ArenaText symbol) const { return m_base + symbol.m_offset; }

    // Whether `node` is in this tree
    [[nodiscard]] bool Holds(const void* node) const
    {
        if (!m_base)
        {
            return false;
        }
        const auto* p = static_cast<const std::byte*>(node);
        return std::less_equal<>()(m_base, p) && std::less<>()(p, m_base + m_size);
    }
    // The template the tree comes from, if its owner set it. Read on an error only
    [[nodiscard]] const detail::TemplateOrigin* Origin() const
    {
        if (!m_base)
        {
            return nullptr;
        }
        detail::ArenaHeader header{};
        std::memcpy(&header, m_base, sizeof(header));
        detail::TemplateOriginPtr origin = nullptr;
        std::memcpy(static_cast<void*>(&origin), m_base + detail::LayoutOf(m_size, header.objects).origin, sizeof(detail::TemplateOriginPtr));
        return origin;
    }

    // Views of the same tree
    friend bool operator==(const ArenaView& lhs, const ArenaView& rhs) { return lhs.m_base == rhs.m_base; }
    friend bool operator!=(const ArenaView& lhs, const ArenaView& rhs) { return !(lhs == rhs); }

private:
    friend class NodeArena;
    friend struct detail::ArenaTestAccess;
    friend class SealedArena;

    ArenaView(std::byte* base, std::uint32_t size)
        : m_base(base)
        , m_size(size)
    {
    }

    [[nodiscard]] bool InRange(std::uint32_t offset, std::size_t bytes) const
    {
        return offset >= sizeof(detail::ArenaHeader) && offset <= m_size && bytes <= m_size - offset;
    }

    // Range, alignment and kind
    template<typename T>
    void CheckRef(NodeRef<T> ref) const
    {
        if (!ref || !InRange(ref.m_offset, sizeof(T)) || ref.m_offset % alignof(T) != 0)
        {
            throw InvalidNodeRef();
        }
        if constexpr (detail::HasKindCheck<T>)
        {
            // The kind byte starts the header
            const auto kind = static_cast<NodeKind>(m_base[ref.m_offset + detail::HeaderOffsetOf<T>]);
            if (!KindIs<T>(kind))
            {
                throw InvalidNodeRef();
            }
        }
        // A node Seal did not reach: a handle VisitRefs does not list, or a stray one
        if constexpr (NodeRefChecks >= 2)
        {
            if (!IsValidated(ref.m_offset + detail::HeaderOffsetOf<T>))
            {
                throw InvalidNodeRef();
            }
        }
    }

    template<typename T>
    void CheckSpan(ArenaSpan<T> list) const
    {
        if (list.empty())
        {
            if (list.m_offset != 0)
            {
                throw InvalidNodeRef();
            }
            return;
        }
        if (!InRange(list.m_offset, std::size_t{ list.m_size } * sizeof(T)) || list.m_offset % alignof(T) != 0 || !IsValidated(list.m_offset))
        {
            throw InvalidNodeRef();
        }
    }

    // FULL: whether Seal reached the node whose header, or the list that, starts at `offset`
    [[nodiscard]] bool IsValidated(std::uint32_t offset) const
    {
        if (offset % detail::BitGranule != 0)
        {
            return false;
        }
        return TestSealedBit(detail::LayoutOf(m_size, 0).validated, offset);
    }

    // Whether a node's header starts at `offset`, inside the tree
    [[nodiscard]] bool IsObjectStart(std::uint32_t offset) const
    {
        return offset % detail::BitGranule == 0 && TestSealedBit(detail::LayoutOf(m_size, 0).starts, offset);
    }

    // The bit of `offset` in the bitmap at `bitsAt`, read by memcpy as Seal wrote it
    [[nodiscard]] bool TestSealedBit(std::size_t bitsAt, std::uint32_t offset) const
    {
        const std::size_t idx = offset / detail::BitGranule;
        std::uint64_t word = 0;
        // A byte offset: m_base is a byte pointer
        const std::size_t wordAt = bitsAt + (idx / 64 * sizeof(word));
        std::memcpy(&word, m_base + wordAt, sizeof(word));
        return ((word >> (idx % 64)) & 1U) != 0;
    }

    std::byte* m_base = nullptr;
    std::uint32_t m_size = 0;
};

// A template's tree after the parse: one buffer, immutable, so concurrent renders read it
// without locks. Destroys its nodes
class SealedArena
{
public:
    SealedArena() = default;
    SealedArena(const SealedArena&) = delete;
    SealedArena(SealedArena&& other) noexcept
        : m_buffer(std::move(other.m_buffer))
        , m_view(std::exchange(other.m_view, ArenaView()))
    {
    }
    SealedArena& operator=(const SealedArena&) = delete;
    SealedArena& operator=(SealedArena&& other) noexcept
    {
        if (this != &other)
        {
            DestroyNodes();
            m_buffer = std::move(other.m_buffer);
            m_view = std::exchange(other.m_view, ArenaView());
        }
        return *this;
    }
    ~SealedArena()
    {
        // Most trees own nothing (TrivialNodes): freeing the buffer is all their destruction takes
        if (m_buffer && Header().objects != 0)
        {
            DestroyNodes();
        }
    }

    // Read on every render, so kept rather than read from the buffer's header
    [[nodiscard]] const ArenaView& View() const { return m_view; }
    // The bytes of the tree's nodes (docs/tasks/0492)
    [[nodiscard]] std::size_t Bytes() const { return m_view.m_size; }
    template<typename T>
    T& operator[](NodeRef<T> ref) const
    {
        return View()[ref];
    }
    template<typename T>
    Span<const T> operator[](ArenaSpan<T> list) const
    {
        return View()[list];
    }

private:
    friend class NodeArena;
    friend struct detail::ArenaTestAccess;

    explicit SealedArena(std::unique_ptr<std::byte[]> buffer)
        : m_buffer(std::move(buffer))
        , m_view(m_buffer.get(), Header().size)
    {
    }

    [[nodiscard]] detail::ArenaHeader Header() const
    {
        detail::ArenaHeader header{};
        std::memcpy(&header, m_buffer.get(), sizeof(header));
        return header;
    }

    void DestroyNodes() noexcept;

    std::unique_ptr<std::byte[]> m_buffer;
    ArenaView m_view;
};

// Makes the nodes of one template while it is parsed. Nodes are made during the parse
// only; Seal moves them into the template's SealedArena
namespace detail
{
// The kinds whose nodes never read the render context by name nor hand it to anything that
// may (a callable, a filter, a test, another template): constants, operators, conditionals,
// text and output. Not attribute access, which calls the "value()" callable of a mapping.
// Conservative: a kind missing here only costs a macro its fast call
// (MacroStatement::ReadsSlotsOnly)
constexpr bool NeedsNoContext(NodeKind kind)
{
    switch (kind)
    {
    case NodeKind::FullExpr:
    case NodeKind::ConstantExpr:
    case NodeKind::ScalarConstantExpr:
    case NodeKind::TupleExpr:
    case NodeKind::DictExpr:
    case NodeKind::UnaryExpr:
    case NodeKind::BinaryExpr:
    case NodeKind::OperatorChainExpr:
    case NodeKind::InLiteralExpr:
    case NodeKind::ConstFormatExpr:
    case NodeKind::CompareExpr:
    case NodeKind::ConcatExpr:
    case NodeKind::SliceExpr:
    case NodeKind::IfExpr:
    case NodeKind::ComposedBody:
    case NodeKind::RawText:
    case NodeKind::ExprRenderer:
    case NodeKind::StaticExprRenderer:
    case NodeKind::FoldedExprRenderer:
    case NodeKind::FoldedByChoiceExprRenderer:
    case NodeKind::IfStmt:
    case NodeKind::ElseBranchStmt:
        return true;
    default:
        return false;
    }
}
} // namespace detail

class NodeArena : public detail::ArenaAccess<NodeArena>
{
public:
    NodeArena() // NOLINT(cppcoreguidelines-pro-type-member-init): m_inline and m_inlineSymbols are raw storage
    {
        m_blocks.push_back({ m_inline.data(), m_used, nullptr });
    }
    // Handles point into the inline block
    NodeArena(const NodeArena&) = delete;
    NodeArena(NodeArena&&) = delete;
    NodeArena& operator=(const NodeArena&) = delete;
    NodeArena& operator=(NodeArena&&) = delete;
    ~NodeArena()
    {
        // Seal took the nodes of every Load that succeeded
        if (m_objects.size() != 0)
        {
            DestroyNodes();
        }
    }

    // Counts the nodes made so far that may read the render context: name references, and
    // every other kind but the ones detail::NeedsNoContext lists. Two marks taken around a
    // macro's body tell whether it can read a name otherwise than from a slot
    struct ContextMarks
    {
        std::uint32_t nameRefs = 0;
        std::uint32_t contextNodes = 0;
        // The references to the name `loop` (NoteLoopRead): a for loop's body reads it or not
        std::uint32_t loopReads = 0;
    };
    [[nodiscard]] ContextMarks Marks() const { return { m_nameRefs, m_contextNodes, m_loopReads }; }
    void NoteLoopRead() { ++m_loopReads; }
    // The references to the name `super`: a block whose body has none needs no super() that outlives its call
    void NoteSuperRead(bool escapes)
    {
        ++m_superReads;
        m_superEscapes += escapes ? 1U : 0U;
    }
    [[nodiscard]] std::uint32_t SuperReads() const { return m_superReads; }
    // The `super` reads that may outlive the block's call: not called on the spot, or read in a closure (docs/tasks/0645)
    [[nodiscard]] std::uint32_t SuperEscapes() const { return m_superEscapes; }
    // `count` of the reads of `loop` lie in the body of an outermost for loop, where the loop's own `loop` is read
    void NoteLoopReadsInFor(std::uint32_t count) { m_loopReadsInFor += count; }
    // The reads of `loop` outside every for loop's body: those of the `loop` somebody else binds
    [[nodiscard]] bool ReadsOuterLoop() const { return m_loopReads != m_loopReadsInFor; }
    // Which comes first in the body of a block or of the template, outside the blocks in it: a
    // read of `self` or a store of the name. Jinja2 gives the body a `self` of its own only for
    // a read (find_undeclared); after a store, `self` is the context's (docs/tasks/0211)
    enum class SelfUse : std::uint8_t
    {
        None,
        Read,
        Store
    };
    void NoteSelfUse(SelfUse use)
    {
        if (m_selfUse == SelfUse::None)
        {
            m_selfUse = use;
        }
    }
    [[nodiscard]] SelfUse FirstSelfUse() const { return m_selfUse; }
    // Starts another body (a block's) with `use`; returns the enclosing body's, to put back
    SelfUse ExchangeSelfUse(SelfUse use) { return std::exchange(m_selfUse, use); }

    template<typename T, typename... Args>
    NodeRef<T> Make(Args&&... args)
    {
        return MakeSized<T>(sizeof(T), std::forward<Args>(args)...);
    }

    // An F, seen through its interface I: a class of a family the arena moves through the
    // object's vptr (ArenaObjectBase)
    template<typename I, typename F, typename... Args>
    NodeRef<I> MakeObject(Args&&... args)
    {
        static_assert(std::is_base_of_v<ArenaObjectBase, I> && std::is_base_of_v<I, F>, "an object of a family the arena moves");
        using Object = detail::ArenaObject<F>;
        const auto ref = MakeSized<Object>(sizeof(Object), std::forward<Args>(args)...);
        // The interface may not start the object, wherever the compiler puts the bases
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        auto& object = *std::launder(reinterpret_cast<Object*>(Locate(ref.m_offset)));
        auto& face = static_cast<I&>(object);
        if constexpr (NodeRefChecks >= 2)
        {
            if (detail::HeaderOffset(face) != std::ptrdiff_t{ detail::HeaderOffsetOf<I> })
            {
                throw std::logic_error("an arena interface whose header is not after its vptr");
            }
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        const auto delta = reinterpret_cast<std::byte*>(&face) - reinterpret_cast<std::byte*>(&object);
        return NodeRef<I>(ref.m_offset + static_cast<std::uint32_t>(delta));
    }

    // A node followed by a copy of items in the same allocation, wherever the node goes: T
    // is constructed from the item count and reads the items right after itself
    template<typename T, typename Item>
    NodeRef<T> MakeWithItems(Span<const Item> items)
    {
        return MakeWithItems<T, Item, Item>(items.size(), [items](Item* to, Item* /*extras*/) { std::uninitialized_copy(items.begin(), items.end(), to); }, false);
    }
    // The same for `count` items, and as many extras after them when `withExtras`: fill(items,
    // extras) writes them
    template<typename T, typename Item, typename Extra, typename Fill>
    NodeRef<T> MakeWithItems(std::size_t count, const Fill& fill, bool withExtras)
    {
        static_assert(std::is_final_v<T>, "the items follow the most derived object");
        static_assert(std::is_trivially_copyable_v<Item> && std::is_trivially_destructible_v<Item>, "Seal copies the items with the node's bytes");
        static_assert(std::is_trivially_copyable_v<Extra> && std::is_trivially_destructible_v<Extra>, "Seal copies the extras with the node's bytes");
        static_assert(sizeof(T) % alignof(Item) == 0, "the items are aligned right after the node");
        static_assert(sizeof(Item) % alignof(Extra) == 0, "the extras are aligned right after the items");
        const std::size_t itemSize = sizeof(Item) + (withExtras ? sizeof(Extra) : 0);
        if (count > (std::numeric_limits<std::uint32_t>::max() - sizeof(T)) / itemSize)
        {
            ThrowTooLarge("a template list too long");
        }
        const auto ref = MakeSized<T>(sizeof(T) + (count * itemSize), static_cast<std::uint32_t>(count));
        // Right after the node: one past it, in the same allocation
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        T* const node = std::launder(reinterpret_cast<T*>(Locate(ref.m_offset)));
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        auto* const items = reinterpret_cast<Item*>(node + 1);
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        fill(items, withExtras ? reinterpret_cast<Extra*>(items + count) : nullptr);
        return ref;
    }

    // A copy of items the arena keeps
    template<typename T>
    ArenaSpan<T> MakeSpan(Span<const T> items)
    {
        JINJA2CPP_ASSERT(!m_sealed);
        if (items.empty())
        {
            return {};
        }
        static_assert(alignof(T) <= Alignment, "the arena aligns lists to 8 bytes");
        if (items.size() > std::numeric_limits<std::uint32_t>::max() / sizeof(T))
        {
            ThrowTooLarge("a template list too long");
        }
        std::uint32_t offset = 0;
        T* data = static_cast<T*>(Allocate(items.size_bytes(), offset));
        std::uninitialized_copy(items.begin(), items.end(), data);
        return ArenaSpan<T>(offset, static_cast<std::uint32_t>(items.size()));
    }
    // A list as the offset of its first item and a count, for a node that keeps no more than that of a list
    template<typename T>
    static std::uint32_t OffsetOf(ArenaSpan<T> list)
    {
        return list.m_offset;
    }
    template<typename T>
    static ArenaSpan<T> SpanAt(std::uint32_t offset, std::size_t count)
    {
        return count == 0 ? ArenaSpan<T>() : ArenaSpan<T>(offset, static_cast<std::uint32_t>(count));
    }
    // The first `count` items of a list the arena keeps, which share its storage
    template<typename T>
    static ArenaSpan<T> Prefix(ArenaSpan<T> list, std::size_t count)
    {
        JINJA2CPP_ASSERT(count <= list.m_size);
        return ArenaSpan<T>(list.m_offset, static_cast<std::uint32_t>(count));
    }
    // A copy of characters the arena keeps
    ArenaText MakeText(std::string_view text) { return MakeSpan(Span<const char>(text.data(), text.size())); }
    // The symbol of `name`, whose hash is `hash`: made on its first use, with the cache slot
    // newSlot() gives, and the same for every later use. Two names with one hash (which a
    // 64-bit hash makes rare) get two symbols: the second one is not kept
    template<typename NewSlot>
    ArenaSymbol Intern(std::string_view name, std::size_t hash, const NewSlot& newSlot)
    {
        // The table points into the blocks, which Seal frees
        JINJA2CPP_ASSERT(!m_sealed);
        if (name.empty())
        {
            return { ArenaText(), hash, newSlot() };
        }
        SymbolEntry* entry = nullptr;
        if (!m_heapSymbols)
        {
            // Few names: a search of the ones in place, which need no clearing
            // Pointers, not iterators: the offset is a size_t whichever library's iterator type this is
            SymbolEntry* const inlineBegin = m_inlineSymbols.data();
            SymbolEntry* const inlineEnd = inlineBegin + m_symbolCount;
            auto* const found = std::find_if(inlineBegin, inlineEnd, [hash](const SymbolEntry& e) { return e.hash == hash; });
            entry = found != inlineEnd ? found : nullptr;
        }
        else
        {
            entry = FindSymbol(hash);
            entry = entry->chars ? entry : nullptr;
        }
        if (entry)
        {
            if (std::string_view(entry->chars, entry->size) == name)
            {
                return { ArenaText(entry->offset, entry->size), hash, entry->cacheSlot };
            }
            return { MakeText(name), hash, newSlot() };
        }

        if (name.size() > std::numeric_limits<std::uint32_t>::max())
        {
            ThrowTooLarge("a template list too long");
        }
        std::uint32_t offset = 0;
        // Blocks stay where they are until the tree is sealed, so the entry keeps the pointer
        auto* chars = static_cast<char*>(Allocate(name.size(), offset));
        std::copy(name.begin(), name.end(), chars);
        const ArenaSymbol symbol{ ArenaText(offset, static_cast<std::uint32_t>(name.size())), hash, newSlot() };
        const SymbolEntry added{ chars, hash, offset, symbol.text.m_size, symbol.cacheSlot };
        if (!m_heapSymbols && m_symbolCount < InlineSymbols)
        {
            m_inlineSymbols[m_symbolCount] = added;
        }
        else
        {
            if (!m_heapSymbols || m_symbolCount + 1 > m_heapSymbolsCapacity / 2)
            {
                GrowSymbols();
            }
            *FindSymbol(hash) = added;
        }
        ++m_symbolCount;
        return symbol;
    }
    template<typename Container>
    auto MakeSpan(const Container& items)
    {
        using T = typename Container::value_type;
        return MakeSpan(Span<const T>(items.data(), items.size()));
    }

    template<typename T>
    T& operator[](NodeRef<T> ref) const
    {
        if constexpr (NodeRefChecks >= 2)
        {
            if (!ref || ref.m_offset < sizeof(detail::ArenaHeader) || ref.m_offset > m_used || sizeof(T) > m_used - ref.m_offset)
            {
                throw InvalidNodeRef();
            }
            if constexpr (detail::HasKindCheck<T>)
            {
                if (!KindIs<T>(static_cast<NodeKind>(*(Locate(ref.m_offset) + detail::HeaderOffsetOf<T>))))
                {
                    throw InvalidNodeRef();
                }
            }
        }
        JINJA2CPP_ASSERT(ref);
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return *std::launder(reinterpret_cast<T*>(Locate(ref.m_offset)));
    }
    template<typename T>
    Span<const T> operator[](ArenaSpan<T> list) const
    {
        if (list.empty())
        {
            return {};
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return Span<const T>(std::launder(reinterpret_cast<const T*>(Locate(list.m_offset))), list.m_size);
    }
    // The items of a list the arena keeps, to change before the tree is sealed (NameResolver::Resolve)
    template<typename T>
    Span<T> Edit(ArenaSpan<T> list)
    {
        JINJA2CPP_ASSERT(!m_sealed);
        if (list.empty())
        {
            return {};
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
        return Span<T>(std::launder(reinterpret_cast<T*>(Locate(list.m_offset))), list.m_size);
    }

    // The parse is over: moves every node and list into one buffer of the size they take,
    // at the offsets their handles hold. Nothing is made after this. Unless NodeRefChecks
    // is OFF, checks every handle the nodes hold and the roots, the handles held outside
    // the tree, and throws InvalidNodeRef if one does not point at a node of its type
    template<typename... Roots>
    SealedArena Seal(Roots... roots)
    {
        const std::array<detail::RootRef, sizeof...(Roots)> list{ RootOf(roots)... };
        return SealWith(Span<const detail::RootRef>(list.data(), list.size()));
    }
    // The template the sealed tree comes from, for the locations of render errors: `origin`
    // must outlive the tree. Set before Seal
    void SetOrigin(detail::TemplateOriginPtr origin) noexcept { m_origin = origin; }

private:
    struct Block
    {
        std::byte* data = nullptr;
        // The offset of the block's first byte
        std::uint32_t start = 0;
        std::unique_ptr<std::byte[]> owned;
    };

    template<typename T>
    static detail::RootRef RootOf(NodeRef<T> ref)
    {
        return { [](detail::RefChecker& refs, std::uint32_t offset, std::uint32_t /*size*/) { refs(NodeRef<T>(offset)); }, ref.m_offset, 0 };
    }
    template<typename T>
    static detail::RootRef RootOf(ArenaSpan<T> list)
    {
        return { [](detail::RefChecker& refs, std::uint32_t offset, std::uint32_t size) { refs(ArenaSpan<T>(offset, size)); }, list.m_offset, list.m_size };
    }

    SealedArena SealWith(Span<const detail::RootRef> roots);
    // Moves the nodes over their copies in `base`, checking their handles when refs is set.
    // Writes the header offsets of the nodes that own something to `cleanup`
    void MoveNodes(std::byte* base, detail::RefChecker* refs, std::byte* cleanup) const;

    // A node in `size` bytes, sizeof(T) or more
    template<typename T, typename... Args>
    NodeRef<T> MakeSized(std::size_t size, Args&&... args)
    {
        static_assert(std::is_base_of_v<ArenaNode, T>, "an arena node starts with the ArenaNode header");
        static_assert(alignof(T) <= Alignment, "the arena aligns nodes to 8 bytes");
        JINJA2CPP_ASSERT(!m_sealed);
        // Only what owns something is destroyed: the other nodes are left as they are
        constexpr bool owns = !detail::IsTriviallyDestructibleNode<T>;
        if constexpr (!std::is_base_of_v<ArenaObjectBase, T>)
        {
            JINJA2CPP_ASSERT(detail::OpsOf(T::Kind).relocate == &detail::Relocate<T>);
        }
        // Room for the records first, so that they cannot fail once the node exists; a node
        // that throws from its constructor leaves only unused bytes behind
        m_objects.Reserve();
        std::uint32_t offset = 0;
        // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): placement new into the arena's own storage, which the arena owns
        T* node = new (Allocate(size, offset)) T(std::forward<Args>(args)...);
        auto& header = static_cast<ArenaNode&>(*node);
        header.m_kind = T::Kind;
        const auto headerAt = offset + static_cast<std::uint32_t>(detail::HeaderOffset(*node));
        m_objects.Push(headerAt);
        if constexpr (owns)
        {
            ++m_owners;
        }
        if constexpr (T::Kind == NodeKind::NameRef)
        {
            ++m_nameRefs;
        }
        else if constexpr (!detail::NeedsNoContext(T::Kind))
        {
            ++m_contextNodes;
        }
        // Recorded, so that the arena destroys it after the throw
        if constexpr (NodeRefChecks >= 2 && !std::is_base_of_v<ArenaObjectBase, T>)
        {
            if (detail::HeaderOffset(*node) != std::ptrdiff_t{ detail::HeaderOffsetOf<T> })
            {
                throw std::logic_error("an arena node whose header is not where its handles look for it");
            }
        }
        return NodeRef<T>(offset);
    }

    // Raw storage from the current block, or from a new one twice as large. Every size is
    // rounded up to Alignment, so every result stays aligned to it. An object never spans
    // two blocks, so a handle resolves within one. Always inline: GCC outlined it from the
    // parser's hottest functions once they grew (PR #865), a call for every node
    JINJA2CPP_ARENA_INLINE void* Allocate(std::size_t size, std::uint32_t& offset)
    {
        size = (size + Alignment - 1) & ~(Alignment - 1);
        if (size > std::numeric_limits<std::uint32_t>::max() - m_used)
        {
            ThrowTooLarge("a template too large for its arena");
        }
        if (size > m_left)
        {
            AddBlock(size);
        }
        void* ptr = m_free;
        offset = m_used;
        m_free += size;
        m_left -= size;
        m_used += static_cast<std::uint32_t>(size);
        return ptr;
    }

    // Out of line, so the common path of Allocate stays small: a new block of at least `size`
    // bytes becomes the current one
    void AddBlock(std::size_t size);
    // Throws ResourceLimitError; out of line so no caller builds its message string
    [[noreturn]] static void ThrowTooLarge(const char* what);

    // Where the object at `offset` is while the arena is built
    [[nodiscard]] std::byte* Locate(std::uint32_t offset) const
    {
        JINJA2CPP_ASSERT(offset >= sizeof(detail::ArenaHeader) && offset < m_used);
        const auto& last = m_blocks.back();
        if (offset >= last.start)
        {
            return last.data + (offset - last.start);
        }
        // An offset not in the last block is most often in the one before: a test of that one first, as a
        // binary search of the few blocks costs more (docs/tasks/0634)
        if (const auto& previous = *(m_blocks.end() - 2); offset >= previous.start)
        {
            return previous.data + (offset - previous.start);
        }
        const auto* const next = std::upper_bound(m_blocks.begin(), m_blocks.end() - 2, offset, [](std::uint32_t value, const Block& block) { return value < block.start; });
        const auto& block = *(next - 1);
        return block.data + (offset - block.start);
    }

    // Calls f(node, offset) for every node of a list of header offsets in the order the
    // nodes were made, newest first, walking the blocks once
    template<typename List, typename F>
    void ForEachNodeNewestFirst(const List& list, const F& f) noexcept
    {
        auto* block = m_blocks.end() - 1;
        for (auto idx = list.size(); idx != 0; --idx)
        {
            const auto offset = list[idx - 1];
            while (offset < block->start)
            {
                --block;
            }
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the arena's storage is a byte buffer: nodes and tables live in it at offsets, where the type is what the offset was made for
            f(*std::launder(reinterpret_cast<ArenaNode*>(block->data + (offset - block->start))), offset);
        }
    }

    void DestroyNodes() noexcept;

    // Enough for any node, also on 32-bit targets where pointers align to 4 but an
    // InternalValue to 8; new[] gives every block at least this
    static constexpr std::size_t Alignment = 8;
    static_assert(sizeof(detail::ArenaHeader) % Alignment == 0);
    // Small templates fit in it and allocate no block while parsed
    static constexpr std::size_t InlineSize = 512;
    static constexpr std::size_t MaxBlockSize = std::size_t{ 64 } * 1024;

    // Left uninitialized: Seal copies only the bytes the nodes and lists took
    alignas(Alignment) std::array<std::byte, InlineSize> m_inline; // NOLINT(cppcoreguidelines-pro-type-member-init)
    SmallVector<Block, 4> m_blocks;
    std::byte* m_free = m_inline.data();
    std::size_t m_left = InlineSize;
    std::size_t m_nextBlock = InlineSize * 2;
    // Offsets start after the header the sealed buffer begins with
    std::uint32_t m_used = sizeof(detail::ArenaHeader);
    // The header offsets of the nodes, in the order they were made
    detail::OffsetList m_objects;
    // How many of them own something and are destroyed
    std::uint32_t m_owners = 0;
    // How many name references, and nodes that may reach the context otherwise, were made
    // (NodeArena::ContextMarks)
    std::uint32_t m_nameRefs = 0;
    std::uint32_t m_contextNodes = 0;
    std::uint32_t m_loopReads = 0;
    std::uint32_t m_loopReadsInFor = 0;
    std::uint32_t m_superReads = 0;
    std::uint32_t m_superEscapes = 0;
    SelfUse m_selfUse = SelfUse::None;
    bool m_sealed = false;
    detail::TemplateOriginPtr m_origin = nullptr;
    // The symbols of the names, while the tree is parsed: a list in place for the first few,
    // then an open-addressed table by the hash of the name
    // Trivial, so that the table in place costs nothing until the first name
    struct SymbolEntry
    {
        // The characters while the tree is parsed; null in a free entry
        const char* chars;
        std::size_t hash;
        std::uint32_t offset;
        std::uint32_t size;
        std::uint32_t cacheSlot;
    };
    static constexpr std::size_t InlineSymbols = 16;
    // The entry of `hash` in the hashed table, or the free entry where it goes
    SymbolEntry* FindSymbol(std::size_t hash)
    {
        const auto mask = m_heapSymbolsCapacity - 1;
        for (auto idx = hash & mask;; idx = (idx + 1) & mask)
        {
            auto& entry = m_heapSymbols[idx];
            if (!entry.chars || entry.hash == hash)
            {
                return &entry;
            }
        }
    }
    // Moves the symbols to a hashed table twice the size, or four times the names in place
    void GrowSymbols()
    {
        const bool isInline = !m_heapSymbols;
        const auto capacity = isInline ? InlineSymbols * 4 : m_heapSymbolsCapacity * 2;
        // Value-initialized: every entry free
        auto table = std::make_unique<SymbolEntry[]>(capacity);
        std::swap(table, m_heapSymbols);
        const auto oldCapacity = isInline ? m_symbolCount : m_heapSymbolsCapacity;
        m_heapSymbolsCapacity = capacity;
        const auto* oldData = isInline ? m_inlineSymbols.data() : table.get();
        for (std::size_t old = 0; old != oldCapacity; ++old)
        {
            if (oldData[old].chars)
            {
                *FindSymbol(oldData[old].hash) = oldData[old];
            }
        }
    }
    // The first names, in the order they came; only m_symbolCount of them are set
    std::array<SymbolEntry, InlineSymbols> m_inlineSymbols; // NOLINT(cppcoreguidelines-pro-type-member-init)
    std::unique_ptr<SymbolEntry[]> m_heapSymbols;
    std::size_t m_heapSymbolsCapacity = 0;
    std::size_t m_symbolCount = 0;
};

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_NODE_ARENA_H
