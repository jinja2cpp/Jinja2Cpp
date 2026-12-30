#ifndef JINJA2CPP_JSON_ADAPTER_H
#define JINJA2CPP_JSON_ADAPTER_H

// The contract between Jinja2C++ and a JSON library (docs/tasks/0311). It includes no JSON library: a binding
// (jinja2cpp/binding/<library>.h, or the user's own) specialises JsonTraits, and Reflect and ToValue then work for
// that library's value type.

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/config.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/value.h>
#include <jinja2cpp/value_ptr.h>

#include <nonstd/expected.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <new>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// GCC and Clang each say it their own way (ReleasedSharedDoc, as src/shared_owner.h)
#ifdef __SANITIZE_THREAD__
#define JINJA2CPP_JSON_ADAPTER_TSAN 1
#endif
#ifdef __has_feature
#if __has_feature(thread_sanitizer)
#define JINJA2CPP_JSON_ADAPTER_TSAN 1
#endif
#endif

namespace jinja2
{
inline namespace v2
{
//! The kinds of JSON value a binding reports; BigInt is an integer outside `int64_t` and `uint64_t`, given as text
enum class JsonKind : std::uint8_t
{
    Null,
    Bool,
    Int,  //!< fits `int64_t`
    UInt, //!< read with `AsUInt`; values above INT64_MAX become \ref BigInt
    Double,
    String,
    Array,
    Object,
    BigInt, //!< any other integer, read with `AsBigIntText`
};

//! What a function of forward-only traits returns when the walk can fail partway through the document
template<typename T>
using JsonResult = nonstd::expected<T, std::string>;

/*!
 * \brief Describes a JSON library to Jinja2C++; specialise it for the library's value type
 *
 * Every member is static. `Node` is a cheap, copyable handle of one value of the document.
 *
 * Required by both \ref Reflect (a view of the document) and \ref ToValue (a copy of it):
 * ```c++
 * using Node = ...;
 * static Node Root(const Json& doc);              // Json& for a parser that consumes the document
 * static JsonKind Kind(Node);
 * static bool AsBool(Node);
 * static std::int64_t AsInt(Node);
 * static double AsDouble(Node);
 * static S AsString(Node);                        // S: std::string_view, std::string, std::wstring(_view)
 * template<class F> static R ForEachMember(Node, F f);  // calls f(key, Node) -> bool for each member of an
 *                                                 // object in the library's order and stops when it returns false;
 *                                                 // key: std::string_view or std::string, valid during the call;
 *                                                 // Reflect keeps the Node: valid while the document lives
 * ```
 * Optional:
 * ```c++
 * static std::uint64_t AsUInt(Node);              // when Kind can return UInt
 * static std::string_view AsBigIntText(Node);     // when Kind can return BigInt: [-]digits
 * template<class F> static R ForEachElement(Node, F f); // f(Node) -> bool per item of an array; built from
 *                                                 // Size and At when absent
 * static std::optional<std::uint64_t> Location(Node);     // byte offset of the value in the input, for errors
 * static bool SameNode(Node, Node);               // identity, for IComparable; operator== when absent
 * static const void* Identity(Node);             // the value's address, equal for two nodes of one value while the
 *                                                 // document lives (IJsonNode::NodeIdentity); null identity when absent
 * static constexpr bool IsHandle = true;          // Json does not own its storage: Reflect(Json) borrows it
 * static void Release(Json& doc) noexcept;        // empties a document the view owns before its destructor runs
 * static void Copy(const Json& from, Json& to);   // the copy Reflect makes of a non-const lvalue, with Release
 * ```
 * `Release` is for a library whose destructor allocates in a `noexcept` path, where running out of memory ends the
 * process (nlohmann::json, docs/tasks/0487). The view calls it on a document it owns (from an rvalue, a copied
 * lvalue, or a `std::shared_ptr` the view holds the last reference to) just before destroying it, and on the copy
 * of a document that ran out of memory; it must not allocate, and it leaves `doc` a document whose destructor does
 * not allocate (it may stop short on a pathological document, to bound its work). `Copy` builds `to` (default-constructed) from `from`; when it throws, `to` holds part of the copy,
 * which `Release` then empties. Without `Copy`, the view copy-assigns. A view of a `std::shared_ptr` empties the
 * document when the last `Value` drops while the view holds the last reference to it: do not lock a
 * `std::weak_ptr` to such a document while that happens. Such a pointer must own the document: one with a no-op
 * deleter or an aliasing one, over a document owned elsewhere, would empty that document; reflect it by
 * `const Json*` or by const reference, which the view never empties.
 * Random access, which \ref Reflect needs and \ref ToValue does not:
 * ```c++
 * static std::size_t Size(Node);                  // items of an array or members of an object
 * static Node At(Node, std::size_t i);            // item i < Size(node) of an array, O(1)
 * static std::optional<Node> Find(Node, std::string_view key);  // must not keep `key`
 * static std::pair<std::string_view, Node> MemberAt(Node, std::size_t i);  // optional: member i < Size(node) of an
 *                                                 // object in ForEachMember's order, O(1); the key lives as the Node
 * ```
 * Give `MemberAt`, with `Identity`, for a library whose `Find` reads the members one by one, as `nlohmann::ordered_json`
 * does: a large object is then indexed after its first few lookups, so that reading every key does not take time
 * quadratic in their number. A library that finds a key fast needs none. `Find` must give the first of a repeated key. The
 * value \ref Reflect returns keeps the indexes for all views read from it, of up to 1024 objects with 64 members or more:
 * 4 bytes for each member, which `RenderLimits::maxRenderMemory` does not count; a callable that hands out one document
 * should return one such value, not reflect it anew. An object of a borrowed document that changed is indexed again, 8
 * times at most. A key that is not there is looked up with `Find` each time, as the document may have changed. A change
 * that repeats a key in an indexed object, and keeps its size, may give a later member of that key until the object is
 * indexed again: only reading all members would show it.
 * Forward-only traits (a parser that reads the input as it goes) may return `JsonResult<T>` instead of `T` from any
 * function, and `JsonResult<void>` from `ForEach*`; \ref ToValue reports the message as `ErrorCode::DataReadError`.
 * Such traits support only \ref ToValue; the view has no way to report an error, so traits whose `Kind` or `At`
 * return `JsonResult` are not viewable. Strings and keys are copied before the next call. The functions may be
 * called from several threads at once for one document, as concurrent renders do.
 *
 * `Tag` allows partial specialisation with `std::enable_if_t`.
 */
template<typename Json, typename Tag = void>
struct JsonTraits
{
};

/*!
 * \brief A base for the traits of a DOM library, whose values have stable addresses
 *
 * `Node` refers to a value of the document; two nodes are the same when they refer to the same value.
 */
template<typename Json>
struct DomJsonTraits
{
    //! A reference to one value of the document
    using Node = std::reference_wrapper<const Json>;
    //! \name The handle members \ref JsonTraits asks for, identity being the value's address
    ///@{
    //! The handle members \ref JsonTraits asks for, identity being the value's address
    static Node Root(const Json& doc) { return std::cref(doc); }
    static bool SameNode(Node a, Node b) { return &a.get() == &b.get(); }
    static const void* Identity(Node n) { return &n.get(); }
    ///@}
};

//! The built-in cap on the items of one array or object and the characters of one string (the engine's own cap)
inline constexpr std::uint64_t JsonDefaultMaxSequenceSize = std::uint64_t{ 1 } << 26;

//! The ceiling of JsonCopyLimits::maxDepth: the copy recurses once per level (several frames, about 1 KB of stack in
//! a debug build), and this keeps it well inside a 1 MB thread stack whatever the host configures
inline constexpr std::size_t JsonMaxCopyDepth = 512;

//! Bounds of \ref ToValue, for documents that may be untrusted
struct JsonCopyLimits
{
    //! Arrays and objects open at once; a larger value than JsonMaxCopyDepth is lowered to it
    std::size_t maxDepth = 128;
    //! Items of one array, members of one object, code units of one string; 0 means JsonDefaultMaxSequenceSize,
    //! and a larger value is lowered to it
    std::uint64_t maxSequenceSize = 0;
};

/*!
 * \brief Marks the accessors of the JSON views that \ref Reflect makes (docs/tasks/0370)
 *
 * The engine tells a JSON object from a reflected struct by this base: a JSON object is a dict to the template, as
 * Python's `json.loads` gives one (`d.items` is the dict method even with a key `items`, `attr()` does not see the
 * keys, `is sequence` holds), while the fields of a reflected struct are its attributes. The accessors of
 * \ref Reflect for a type with \ref JsonTraits derive from it; other accessors do not need to.
 */
struct JINJA2CPP_EXPORT IJsonNode
{
    /*!
     * \brief The document value this view shows (docs/tasks/0212)
     *
     * Two views of one value of a document return the same address while the document lives, so the engine can
     * treat them as one object. Null when the traits have no `Identity` hook: each view is then an object of its own.
     */
    [[nodiscard]] virtual const void* NodeIdentity() const noexcept = 0;

    /*!
     * \brief Whether this view keeps its document alive and unchanged (docs/tasks/0402)
     *
     * True for a document the view owns or shares (\ref Reflect of an rvalue, of a copied non-const lvalue or of a
     * `std::shared_ptr`, \ref ReflectJson with an owner): \ref NodeIdentity then names the same value for as long as
     * the view lives, so a view the host lends to several calls of a template module keeps the writes made through
     * it (`d.update(...)`, `d.a.append(...)`) across the calls, as Python's dict would; a nested value the module
     * holds under a name of its own (`{% set a = d.a %}`, a loop item) is written for the call only (docs/tasks/0572).
     * False for a borrowed document (a const reference, a pointer, a handle without an owner), which the
     * host may change or free between two calls: each call then starts from the host's data. A view that does not
     * override it is taken as borrowed.
     */
    [[nodiscard]] virtual bool KeepsDocument() const noexcept { return false; }

protected:
    //! \name Construction and assignment, for accessors only
    ///@{
    //! Construction and assignment, for accessors only
    IJsonNode() = default;
    IJsonNode(const IJsonNode&) = default;
    IJsonNode(IJsonNode&&) = default;
    IJsonNode& operator=(const IJsonNode&) = default;
    IJsonNode& operator=(IJsonNode&&) = default;
    ///@}
    // Not deleted through this base: the accessors are owned as themselves
    ~IJsonNode() = default;
};

namespace detail::json
{
template<typename T>
struct IsResult : std::false_type
{
};
template<typename T>
struct IsResult<nonstd::expected<T, std::string>> : std::true_type
{
};
template<typename R>
struct ResultValue
{
    using type = R;
};
template<typename T>
struct ResultValue<nonstd::expected<T, std::string>>
{
    using type = T;
};

template<typename J>
using Traits = JsonTraits<std::remove_cv_t<std::remove_reference_t<J>>>;
template<typename J>
using NodeOf = typename Traits<J>::Node;

struct ElementProbe
{
    template<typename N>
    bool operator()(N&&) const
    {
        return true;
    }
};
struct MemberProbe
{
    template<typename K, typename N>
    bool operator()(K&&, N&&) const
    {
        return true;
    }
};

template<typename J, typename = void>
struct HasCore : std::false_type
{
};
template<typename J>
struct HasCore<J,
               std::void_t<NodeOf<J>,
                           decltype(Traits<J>::Kind(std::declval<NodeOf<J>>())),
                           decltype(Traits<J>::AsBool(std::declval<NodeOf<J>>())),
                           decltype(Traits<J>::AsInt(std::declval<NodeOf<J>>())),
                           decltype(Traits<J>::AsDouble(std::declval<NodeOf<J>>())),
                           decltype(Traits<J>::AsString(std::declval<NodeOf<J>>())),
                           decltype(Traits<J>::ForEachMember(std::declval<NodeOf<J>>(), std::declval<MemberProbe>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasSizeAt : std::false_type
{
};
template<typename J>
struct HasSizeAt<J, std::void_t<decltype(Traits<J>::Size(std::declval<NodeOf<J>>())), decltype(Traits<J>::At(std::declval<NodeOf<J>>(), std::size_t{}))>>
    : std::bool_constant<!IsResult<decltype(Traits<J>::Size(std::declval<NodeOf<J>>()))>::value && !IsResult<decltype(Traits<J>::At(std::declval<NodeOf<J>>(), std::size_t{}))>::value>
{
};

template<typename J, typename = void>
struct HasFind : std::false_type
{
};
template<typename J>
struct HasFind<J, std::void_t<decltype(Traits<J>::Find(std::declval<NodeOf<J>>(), std::string_view{}))>>
    : std::is_same<decltype(Traits<J>::Find(std::declval<NodeOf<J>>(), std::string_view{})), std::optional<NodeOf<J>>>
{
};

template<typename J, typename = void>
struct HasMemberAt : std::false_type
{
};
template<typename J>
struct HasMemberAt<J, std::void_t<decltype(Traits<J>::MemberAt(std::declval<NodeOf<J>>(), std::size_t{}))>> : std::true_type
{
};

// The view calls every function without an error channel
template<typename J, typename = void>
struct HasPlainScalars : std::false_type
{
};
template<typename J>
struct HasPlainScalars<J, std::enable_if_t<HasCore<J>::value>>
    : std::bool_constant<!IsResult<decltype(Traits<J>::Kind(std::declval<NodeOf<J>>()))>::value && !IsResult<decltype(Traits<J>::AsBool(std::declval<NodeOf<J>>()))>::value && !IsResult<decltype(Traits<J>::AsInt(std::declval<NodeOf<J>>()))>::value && !IsResult<decltype(Traits<J>::AsDouble(std::declval<NodeOf<J>>()))>::value && !IsResult<decltype(Traits<J>::AsString(std::declval<NodeOf<J>>()))>::value && !IsResult<decltype(Traits<J>::ForEachMember(std::declval<NodeOf<J>>(), std::declval<MemberProbe>()))>::value>
{
};

template<typename J, typename = void>
struct HasForEachElement : std::false_type
{
};
template<typename J>
struct HasForEachElement<J, std::void_t<decltype(Traits<J>::ForEachElement(std::declval<NodeOf<J>>(), std::declval<ElementProbe>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasAsUInt : std::false_type
{
};
template<typename J>
struct HasAsUInt<J, std::void_t<decltype(Traits<J>::AsUInt(std::declval<NodeOf<J>>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasBigIntText : std::false_type
{
};
template<typename J>
struct HasBigIntText<J, std::void_t<decltype(Traits<J>::AsBigIntText(std::declval<NodeOf<J>>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasLocation : std::false_type
{
};
template<typename J>
struct HasLocation<J, std::void_t<decltype(Traits<J>::Location(std::declval<NodeOf<J>>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasSameNode : std::false_type
{
};
template<typename J>
struct HasSameNode<J, std::void_t<decltype(Traits<J>::SameNode(std::declval<NodeOf<J>>(), std::declval<NodeOf<J>>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasIdentity : std::false_type
{
};
template<typename J>
struct HasIdentity<J, std::void_t<decltype(Traits<J>::Identity(std::declval<NodeOf<J>>()))>> : std::true_type
{
};

template<typename J, typename = void>
struct HasRelease : std::false_type
{
};
template<typename J>
struct HasRelease<J, std::void_t<decltype(Traits<J>::Release(std::declval<J&>()))>> : std::bool_constant<noexcept(Traits<J>::Release(std::declval<J&>()))>
{
};

template<typename J, typename = void>
struct HasCopy : std::false_type
{
};
template<typename J>
struct HasCopy<J, std::void_t<decltype(Traits<J>::Copy(std::declval<const J&>(), std::declval<J&>()))>> : std::true_type
{
};

//! A document the view owns, emptied by JsonTraits::Release before its destructor runs (docs/tasks/0487)
template<typename J>
struct ReleasedDoc
{
    ReleasedDoc() = default;
    ReleasedDoc(const ReleasedDoc&) = delete;
    ReleasedDoc(ReleasedDoc&&) = delete;
    ReleasedDoc& operator=(const ReleasedDoc&) = delete;
    ReleasedDoc& operator=(ReleasedDoc&&) = delete;
    ~ReleasedDoc() { Traits<J>::Release(doc); }

    J doc;
};

//! A shared document the view holds; emptied by JsonTraits::Release when the view drops the last reference to it
template<typename J>
struct ReleasedSharedDoc
{
    explicit ReleasedSharedDoc(std::shared_ptr<J> shared) noexcept
        : doc(std::move(shared))
    {
    }
    ReleasedSharedDoc(const ReleasedSharedDoc&) = delete;
    ReleasedSharedDoc(ReleasedSharedDoc&&) = delete;
    ReleasedSharedDoc& operator=(const ReleasedSharedDoc&) = delete;
    ReleasedSharedDoc& operator=(ReleasedSharedDoc&&) = delete;
    ~ReleasedSharedDoc() { ReleaseIfLast(doc); }

    static void ReleaseIfLast(const std::shared_ptr<J>& shared) noexcept
    {
        if (!shared || shared.use_count() != 1) // use_count: a relaxed load, ordered by the fence below
        {
            return;
        }
        // The last other owner's drop is a release decrement; the acquire fence orders its reads before the drain,
        // as src/shared_owner.h does (docs/tasks/0339). TSan does not model fences: drop a copy instead, an acq_rel
        // decrement of the same count
#ifdef JINJA2CPP_JSON_ADAPTER_TSAN
        std::shared_ptr<J>(shared).reset();
#else
        std::atomic_thread_fence(std::memory_order_acquire);
#endif
        Traits<J>::Release(*shared);
    }

    std::shared_ptr<J> doc;
};

template<typename J, typename = void>
struct IsHandle : std::false_type
{
};
template<typename J>
struct IsHandle<J, std::enable_if_t<Traits<J>::IsHandle>> : std::true_type
{
};
} // namespace detail::json

//! JsonTraits<Json> support \ref Reflect, a view that reads the document in place
template<typename Json>
inline constexpr bool IsJsonViewable = detail::json::HasCore<Json>::value && detail::json::HasPlainScalars<Json>::value && detail::json::HasSizeAt<Json>::value && detail::json::HasFind<Json>::value;

//! JsonTraits<Json> support \ref ToValue, a copy of the document into \ref ValuesMap and \ref ValuesList
template<typename Json>
inline constexpr bool IsJsonCopyable = detail::json::HasCore<Json>::value && (detail::json::HasForEachElement<Json>::value || detail::json::HasSizeAt<Json>::value);

/*!
 * \brief Copies a JSON document into \ref ValuesMap, \ref ValuesList and scalars, in one pass
 *
 * The copy owns its data and outlives the document. Integers outside `int64_t` become \ref BigInt. Keys keep the
 * library's order, and a repeated key keeps its first position and its last value, as Python's `json.loads` does.
 * A JSON null becomes an empty \ref Value (`none`). Errors:
 *  - `ErrorCode::ResourceLimitExceeded` past `limits`: ExtraParams are the message, the limit's name (`"maxDepth"`
 *    or `"maxSequenceSize"`) and the JSON path of the value;
 *  - `ErrorCode::DataReadError` when forward-only traits report an error: ExtraParams are the traits' message and the
 *    JSON path.
 *
 * The path, such as `$.items[3]["a b"]`, names the value where the copy stopped; `GetLocationDescr()` is `JSON`
 * followed by the path, and by `(char N)` when the traits report byte offsets (`JsonTraits::Location`). Exceptions
 * from the traits propagate.
 *
 * @param doc    The document; forward-only traits may take it by non-const reference and consume it
 * @param limits Bounds of the copy
 */
template<typename Json>
nonstd::expected<Value, ErrorInfo> ToValue(Json&& doc, const JsonCopyLimits& limits = {});

/*!
 * \brief A view of `node` that keeps `owner` alive
 *
 * For a subtree of a document held by a shared pointer, or a handle type (`JsonTraits::IsHandle`) whose storage
 * another object owns. Every item the view hands out shares `owner`, which must keep the document alive and
 * unchanged: a template module keeps the cells of such a view across its calls (IJsonNode::KeepsDocument).
 */
template<typename Json>
Value ReflectJson(std::shared_ptr<const void> owner, const Json& node);

namespace detail::json
{
//! A node, and the owner that keeps its document alive (empty when the caller does). For traits with `MemberAt` the
//! owner is a SharedIndexes, which holds the document's own (RootRef)
template<typename J>
struct Ref
{
    NodeOf<J> node;
    std::shared_ptr<const void> owner;
};

/*!
 * \brief The indexes of a document's large objects, for traits with `MemberAt`, whose `Find` scans (docs/tasks/0732)
 *
 * One for each value \ref Reflect gives, shared by every view read from it, so that `d.big[key]` finds the index an
 * earlier `d.big` had built. An index is made once and kept as long as the views are: for one such
 * value they are bounded by the document, whatever a template reads and keeps. An object is indexed once lookups have read its members
 * several times over, so the sort costs no more than a constant times the scans. An index holds the members' positions
 * in the order of their keys, and every answer is read from the document: one that changed since can make the index miss
 * a key, not give a member of another key.
 *
 * Threads share it without a lock: what is published here is only ever added to, and freed with the last view.
 */
template<typename J>
class SharedIndexes
{
public:
    //! Smaller objects are scanned
    static constexpr std::size_t MinSize = 64;

    explicit SharedIndexes(std::shared_ptr<const void> docOwner)
        : owner(std::move(docOwner))
    {
    }
    SharedIndexes(const SharedIndexes&) = delete;
    SharedIndexes(SharedIndexes&&) = delete;
    SharedIndexes& operator=(const SharedIndexes&) = delete;
    SharedIndexes& operator=(SharedIndexes&&) = delete;
    ~SharedIndexes()
    {
        for (auto& bucket : m_buckets)
        {
            for (std::unique_ptr<Entry> entry(bucket.load(std::memory_order_acquire)); entry;)
            {
                const std::unique_ptr<const Order> order(entry->order.load(std::memory_order_acquire));
                entry.reset(entry->next);
            }
        }
    }

    //! `Traits::Find` of an object of `size` members
    [[nodiscard]] std::optional<NodeOf<J>> Find(const NodeOf<J>& node, std::size_t size, std::string_view name) const
    {
        // A borrowed document may have another value at the address by now
        if (size > UINT32_MAX || Traits<J>::Kind(node) != JsonKind::Object)
        {
            return Traits<J>::Find(node, name);
        }
        const void* identity = Traits<J>::Identity(node);
        Entry* entry = FindEntry(BucketOf(identity).load(std::memory_order_acquire), nullptr, identity);
        const Order* order = entry ? entry->order.load(std::memory_order_acquire) : nullptr;
        if (!order || order->stale.load(std::memory_order_relaxed))
        {
            return Scan(node, entry, size, name);
        }
        if (order->positions.size() == size)
        {
            if (auto found = Search(node, order->positions, name))
            {
                return found;
            }
        }
        auto found = Traits<J>::Find(node, name);
        if (found || order->positions.size() != size)
        {
            order->stale.store(true, std::memory_order_relaxed); // the document changed
        }
        return found;
    }

    const std::shared_ptr<const void> owner; //!< keeps the document alive; empty for a borrowed one

private:
    using Positions = std::vector<std::uint32_t>;
    struct Order
    {
        Positions positions;
        std::unique_ptr<const Order> previous; // of the document before it changed: another thread may be reading it
        std::uint32_t generation = 0;
        mutable std::atomic<bool> stale{ false };
    };
    struct Entry
    {
        const void* identity = nullptr;
        Entry* next = nullptr;
        std::atomic<std::uint64_t> membersRead{ 0 }; // by the scans since the last index
        std::atomic<const Order*> order{ nullptr };
    };
    // The members the scans read before an index is made, in sizes of the object: about what the sort costs
    static constexpr std::uint64_t ScansBeforeIndex = 8;
    // A shorter scan is as cheap as a small object's and is not counted: many objects read once each need no entries
    static constexpr std::size_t MinCountedScan = 32;
    // The objects of a document that are indexed; the others are scanned
    static constexpr std::uint32_t MaxEntries = 1024;
    // The times an object of a borrowed document is indexed anew after changes; then it is scanned
    static constexpr std::uint32_t MaxGenerations = 8;

    //! Shorter keys first: most keys then compare by their length alone
    static int CompareKeys(std::string_view lhs, std::string_view rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return lhs.size() < rhs.size() ? -1 : 1;
        }
        return lhs.compare(rhs);
    }

    //! The member under `name` by a binary search. Not std::lower_bound: the positions of a document that changed may be
    //! in no order, which its checked builds refuse
    [[nodiscard]] static std::optional<NodeOf<J>> Search(const NodeOf<J>& node, const Positions& positions, std::string_view name)
    {
        std::size_t first = 0;
        std::size_t last = positions.size();
        while (first < last)
        {
            const std::size_t middle = first + ((last - first) / 2);
            if (CompareKeys(Traits<J>::MemberAt(node, positions[middle]).first, name) < 0)
            {
                first = middle + 1;
            }
            else
            {
                last = middle;
            }
        }
        if (first < positions.size())
        {
            auto member = Traits<J>::MemberAt(node, positions[first]);
            if (member.first == name)
            {
                return std::move(member.second);
            }
        }
        return std::nullopt;
    }

    //! Reads the members up to the one under `name`, and indexes the object once that has been done often enough
    [[nodiscard]] std::optional<NodeOf<J>> Scan(const NodeOf<J>& node, Entry* entry, std::size_t size, std::string_view name) const
    {
        std::optional<NodeOf<J>> found;
        std::size_t membersRead = 0;
        while (membersRead < size && !found)
        {
            auto member = Traits<J>::MemberAt(node, membersRead);
            ++membersRead;
            if (member.first == name)
            {
                found.emplace(std::move(member.second));
            }
        }
        if (membersRead < MinCountedScan)
        {
            return found;
        }
        if (!entry)
        {
            entry = AddEntry(Traits<J>::Identity(node));
        }
        if (entry && entry->membersRead.fetch_add(membersRead, std::memory_order_relaxed) + membersRead >= ScansBeforeIndex * size)
        {
            // The other threads go on scanning until the index is there, or until it is due again if making it fails
            entry->membersRead.store(0, std::memory_order_relaxed);
            MakeOrder(node, *entry, size);
        }
        return found;
    }

    static void MakeOrder(const NodeOf<J>& node, Entry& entry, std::size_t size)
    {
        const Order* previous = entry.order.load(std::memory_order_acquire);
        if (previous && (!previous->stale.load(std::memory_order_relaxed) || previous->generation == MaxGenerations))
        {
            return;
        }
        auto order = std::make_unique<Order>();
        order->positions.resize(size);
        std::iota(order->positions.begin(), order->positions.end(), std::uint32_t{ 0 });
        // A repeated key: the first member, as Find gives
        std::sort(order->positions.begin(), order->positions.end(), [&node](std::uint32_t lhs, std::uint32_t rhs) {
            const int cmp = CompareKeys(Traits<J>::MemberAt(node, lhs).first, Traits<J>::MemberAt(node, rhs).first);
            return cmp != 0 ? cmp < 0 : lhs < rhs;
        });
        order->generation = previous ? previous->generation + 1 : 0;
        order->previous.reset(previous);
        const Order* expected = previous;
        if (entry.order.compare_exchange_strong(expected, order.get(), std::memory_order_acq_rel, std::memory_order_acquire))
        {
            static_cast<void>(order.release()); // the entry owns it
        }
        else
        {
            static_cast<void>(order->previous.release()); // another thread was first, and its index owns that one
        }
    }

    [[nodiscard]] std::atomic<Entry*>& BucketOf(const void* identity) const
    {
        // The low bits of an address are its alignment, and near objects differ in the next ones
        const auto address = reinterpret_cast<std::uintptr_t>(identity); // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast): hashed, never read
        return m_buckets[((address >> 4) ^ (address >> 9) ^ (address >> 14)) % m_buckets.size()];
    }

    //! The entry of the object at `identity`, made now unless another thread did; null when there are too many
    [[nodiscard]] Entry* AddEntry(const void* identity) const
    {
        if (m_entries.load(std::memory_order_relaxed) >= MaxEntries)
        {
            return nullptr;
        }
        auto& bucket = BucketOf(identity);
        auto entry = std::make_unique<Entry>();
        entry->identity = identity;
        // Another thread may have added this object's since the caller looked
        const Entry* searched = nullptr;
        entry->next = bucket.load(std::memory_order_acquire);
        do
        {
            if (Entry* added = FindEntry(entry->next, searched, identity))
            {
                return added;
            }
            searched = entry->next;
        } while (!bucket.compare_exchange_weak(entry->next, entry.get(), std::memory_order_acq_rel, std::memory_order_acquire));
        m_entries.fetch_add(1, std::memory_order_relaxed);
        return entry.release();
    }

    [[nodiscard]] static Entry* FindEntry(Entry* first, const Entry* last, const void* identity)
    {
        while (first != last && first->identity != identity)
        {
            first = first->next;
        }
        return first != last ? first : nullptr;
    }

    mutable std::array<std::atomic<Entry*>, 32> m_buckets{};
    mutable std::atomic<std::uint32_t> m_entries{ 0 };
};

//! The indexes a view of traits with `MemberAt` shares
template<typename J>
const SharedIndexes<J>& IndexesOf(const Ref<J>& ref)
{
    return *static_cast<const SharedIndexes<J>*>(ref.owner.get());
}

//! The reference \ref Reflect starts from; the views read from it copy its owner
template<typename J>
Ref<J> RootRef(NodeOf<J> node, std::shared_ptr<const void> owner)
{
    if constexpr (HasMemberAt<J>::value)
    {
        static_assert(HasIdentity<J>::value, "JsonTraits<Json>::MemberAt needs JsonTraits<Json>::Identity");
        static_assert(std::is_same_v<decltype(Traits<J>::MemberAt(node, std::size_t{})), std::pair<std::string_view, NodeOf<J>>>,
                      "JsonTraits<Json>::MemberAt returns std::pair<std::string_view, Node>");
        const JsonKind kind = Traits<J>::Kind(node);
        if (kind == JsonKind::Object || kind == JsonKind::Array)
        {
            owner = std::make_shared<const SharedIndexes<J>>(std::move(owner));
        }
    }
    return Ref<J>{ std::move(node), std::move(owner) };
}

//! IJsonNode::KeepsDocument of a view
template<typename J>
bool KeepsDocumentOf(const Ref<J>& ref) noexcept
{
    if constexpr (HasMemberAt<J>::value)
    {
        return static_cast<bool>(IndexesOf<J>(ref).owner);
    }
    else
    {
        return static_cast<bool>(ref.owner);
    }
}

//! The value of a node: only that of an array or an object copies the owner, whose count all threads share
template<typename J>
Value MakeValue(const NodeOf<J>& node, const std::shared_ptr<const void>& owner);
template<typename J>
Value MakeValue(const Ref<J>& ref)
{
    return MakeValue<J>(ref.node, ref.owner);
}

template<typename N, typename = void>
struct IsEqualityComparable : std::false_type
{
};
template<typename N>
struct IsEqualityComparable<N, std::enable_if_t<std::is_same_v<decltype(std::declval<const N&>() == std::declval<const N&>()), bool>>> : std::true_type
{
};

template<typename J>
bool SameNode(const NodeOf<J>& a, const NodeOf<J>& b)
{
    static_assert(std::disjunction_v<HasSameNode<J>, IsEqualityComparable<NodeOf<J>>>, "JsonTraits<Json>::Node needs operator== or JsonTraits<Json>::SameNode");
    if constexpr (HasSameNode<J>::value)
    {
        return Traits<J>::SameNode(a, b);
    }
    else
    {
        return a == b;
    }
}

template<typename J>
const void* NodeIdentityOf(const NodeOf<J>& node) noexcept
{
    if constexpr (HasIdentity<J>::value)
    {
        return Traits<J>::Identity(node);
    }
    else
    {
        return nullptr;
    }
}

template<typename S>
Value StringValue(S&& str)
{
    using D = std::decay_t<S>;
    if constexpr (std::is_same_v<D, std::string> || std::is_same_v<D, std::wstring>)
    {
        return Value(std::forward<S>(str));
    }
    else if constexpr (std::is_convertible_v<const D&, std::wstring_view>)
    {
        return Value(std::wstring(std::wstring_view(str)));
    }
    else
    {
        return Value(std::string(std::string_view(str)));
    }
}

template<typename S>
std::size_t StringLength(const S& str)
{
    if constexpr (std::is_convertible_v<const S&, std::wstring_view>)
    {
        return std::wstring_view(str).size();
    }
    else
    {
        return std::string_view(str).size();
    }
}

//! A JsonKind::BigInt from its text; an integer that fits `int64_t` is stored as one. The value is
//! empty when the text is not `[-]digits`; throws std::bad_alloc when there is no memory for a valid one
inline std::optional<Value> BigIntValue(std::string_view text)
{
    const std::string_view digits = !text.empty() && text.front() == '-' ? text.substr(1) : text;
    if (digits.empty() || !std::all_of(digits.begin(), digits.end(), [](char ch) { return ch >= '0' && ch <= '9'; }))
    {
        return std::nullopt;
    }
    BigInt big;
    if (!BigInt::TryParse(text, big))
    {
        throw std::bad_alloc(); // TryParse is noexcept and fails a valid text only when out of memory
    }
    int64_t small = 0;
    if (big.ToInt64(small))
    {
        return Value(small);
    }
    return Value(std::move(big));
}

template<typename J>
class ObjectAccessor final : public IMapItemAccessor
    , public detail::OwnedAccessor
    , public IJsonNode
{
public:
    explicit ObjectAccessor(Ref<J> ref)
        : m_ref(std::move(ref))
    {
    }

    [[nodiscard]] size_t GetSize() const override { return Traits<J>::Size(m_ref.node); }
    [[nodiscard]] bool Contains(std::string_view name) const override { return FindMember(name).has_value(); }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override
    {
        auto child = FindMember(name);
        if (!child)
        {
            return std::nullopt;
        }
        return MakeValue<J>(*child, m_ref.owner);
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> keys;
        keys.reserve(Traits<J>::Size(m_ref.node));
        Traits<J>::ForEachMember(m_ref.node, [&keys](auto&& key, auto&&) {
            keys.emplace_back(std::string_view(key));
            return true;
        });
        return keys;
    }
    // In one walk: Find of each key is a scan of the members for a library that keeps them in a vector
    // (nlohmann::ordered_json), which made a loop over the items quadratic (docs/tasks/0727)
    [[nodiscard]] std::vector<std::pair<Value, Value>> GetItems() const override
    {
        std::vector<std::pair<Value, Value>> items;
        items.reserve(Traits<J>::Size(m_ref.node));
        Traits<J>::ForEachMember(m_ref.node, [this, &items](auto&& key, auto&& child) {
            items.emplace_back(Value(std::string(std::string_view(key))), MakeValue<J>(child, m_ref.owner));
            return true;
        });
        return items;
    }
    // A null member is none and a missing key undefined, as in Python
    [[nodiscard]] bool EmptyIsNone() const override { return true; }
    [[nodiscard]] const void* NodeIdentity() const noexcept override { return NodeIdentityOf<J>(m_ref.node); }
    [[nodiscard]] bool KeepsDocument() const noexcept override { return KeepsDocumentOf(m_ref); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const ObjectAccessor*>(&other);
        return val && SameNode<J>(m_ref.node, val->m_ref.node);
    }

private:
    [[nodiscard]] std::optional<NodeOf<J>> FindMember(std::string_view name) const
    {
        if constexpr (HasMemberAt<J>::value)
        {
            if (const std::size_t size = Traits<J>::Size(m_ref.node); size >= SharedIndexes<J>::MinSize)
            {
                return IndexesOf<J>(m_ref).Find(m_ref.node, size, name);
            }
        }
        return Traits<J>::Find(m_ref.node, name);
    }

    Ref<J> m_ref;
};

template<typename J>
class ArrayEnumerator final : public IListEnumerator
{
public:
    explicit ArrayEnumerator(Ref<J> ref)
        : m_ref(std::move(ref))
        , m_size(Traits<J>::Size(m_ref.node))
    {
    }

    void Reset() override
    {
        m_next = 0;
        m_cur = m_size;
    }
    bool MoveNext() override
    {
        if (m_next >= m_size)
        {
            m_cur = m_size;
            return false;
        }
        m_cur = m_next++;
        return true;
    }
    [[nodiscard]] Value GetCurrent() const override
    {
        if (m_cur >= m_size)
        {
            return Value();
        }
        return MakeValue<J>(Traits<J>::At(m_ref.node, m_cur), m_ref.owner);
    }
    [[nodiscard]] ListEnumeratorPtr Clone() const override { return ListEnumeratorPtr(types::in_place_type_t<ArrayEnumerator>{}, *this); }
    ListEnumeratorPtr Move() override { return ListEnumeratorPtr(types::in_place_type_t<ArrayEnumerator>{}, std::move(*this)); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const ArrayEnumerator*>(&other);
        return val && SameNode<J>(m_ref.node, val->m_ref.node) && m_cur == val->m_cur && m_next == val->m_next;
    }

private:
    Ref<J> m_ref; // keeps an owned document alive after the list is gone
    std::size_t m_size;
    std::size_t m_next = 0;
    std::size_t m_cur = m_size;
};

template<typename J>
class ArrayAccessor final : public IListItemAccessor
    , public IIndexBasedAccessor
    , public detail::OwnedAccessor
    , public IJsonNode
{
public:
    explicit ArrayAccessor(Ref<J> ref)
        : m_ref(std::move(ref))
    {
    }

    [[nodiscard]] std::optional<size_t> GetSize() const override { return Traits<J>::Size(m_ref.node); }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override
    {
        return ListEnumeratorPtr(types::in_place_type_t<ArrayEnumerator<J>>{}, m_ref);
    }
    // Bounds-checked: C++ callers reach it directly, not only through the engine
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        if (idx < 0 || static_cast<std::uint64_t>(idx) >= Traits<J>::Size(m_ref.node))
        {
            return Value();
        }
        return MakeValue<J>(Traits<J>::At(m_ref.node, static_cast<std::size_t>(idx)), m_ref.owner);
    }
    [[nodiscard]] const void* NodeIdentity() const noexcept override { return NodeIdentityOf<J>(m_ref.node); }
    [[nodiscard]] bool KeepsDocument() const noexcept override { return KeepsDocumentOf(m_ref); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const ArrayAccessor*>(&other);
        return val && SameNode<J>(m_ref.node, val->m_ref.node);
    }

private:
    Ref<J> m_ref;
};

template<typename J>
Value MakeValue(const NodeOf<J>& node, const std::shared_ptr<const void>& owner)
{
    using T = Traits<J>;
    switch (T::Kind(node))
    {
    case JsonKind::Null:
        return Value();
    case JsonKind::Bool:
        return Value(T::AsBool(node));
    case JsonKind::Int:
        return Value(static_cast<int64_t>(T::AsInt(node)));
    case JsonKind::UInt:
        if constexpr (HasAsUInt<J>::value)
        {
            return Value(static_cast<std::uint64_t>(T::AsUInt(node))); // a BigInt above INT64_MAX
        }
        else
        {
            return Value();
        }
    case JsonKind::Double:
        return Value(static_cast<double>(T::AsDouble(node)));
    case JsonKind::String:
        return StringValue(T::AsString(node));
    case JsonKind::BigInt:
        if constexpr (HasBigIntText<J>::value)
        {
            return BigIntValue(T::AsBigIntText(node)).value_or(Value());
        }
        else
        {
            return Value();
        }
    case JsonKind::Array:
        return Value(GenericList(std::make_shared<const ArrayAccessor<J>>(Ref<J>{ node, owner })));
    case JsonKind::Object:
        return Value(GenericMap(std::make_shared<const ObjectAccessor<J>>(Ref<J>{ node, owner })));
    }
    return Value();
}

//! A step of the path to the value where ToValue stopped
struct PathStep
{
    std::string key;
    std::size_t index = 0;
    bool isKey = false;
};

//! The path in JSONPath notation: `$`, `.name` for an identifier key, `["a b"]` for another key, `[3]` for an index
inline std::string FormatPath(const std::vector<PathStep>& innermostFirst)
{
    std::string result = "$";
    for (auto step = innermostFirst.rbegin(); step != innermostFirst.rend(); ++step)
    {
        if (!step->isKey)
        {
            result += '[';
            result += std::to_string(step->index);
            result += ']';
            continue;
        }
        auto isAlpha = [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_'; };
        bool identifier = !step->key.empty() && isAlpha(step->key.front()) && std::all_of(step->key.begin(), step->key.end(), [&](char ch) { return isAlpha(ch) || (ch >= '0' && ch <= '9'); });
        if (identifier)
        {
            result += '.';
            result += step->key;
            continue;
        }
        result += "[\"";
        for (char ch : step->key)
        {
            if (ch == '"' || ch == '\\')
            {
                result += '\\';
                result += ch;
            }
            else if (static_cast<unsigned char>(ch) < 0x20)
            {
                constexpr std::string_view hex = "0123456789abcdef";
                result += "\\u00";
                result += hex[(static_cast<unsigned char>(ch) >> 4) & 0xF];
                result += hex[static_cast<unsigned char>(ch) & 0xF];
            }
            else
            {
                result += ch;
            }
        }
        result += "\"]";
    }
    return result;
}

// One forward pass over the document. A failure is recorded once; the frames between it and the root add their step
// of the path while they return, so a successful copy never builds a path
template<typename J>
class Copier
{
    using T = Traits<J>;
    using Node = NodeOf<J>;

public:
    explicit Copier(const JsonCopyLimits& limits)
        : m_cap(limits.maxSequenceSize != 0 ? std::min(limits.maxSequenceSize, JsonDefaultMaxSequenceSize) : JsonDefaultMaxSequenceSize)
        , m_maxDepth(std::min(limits.maxDepth, JsonMaxCopyDepth))
    {
    }

    nonstd::expected<Value, ErrorInfo> Run(Node root)
    {
        Value result = Copy(root, 0);
        if (!m_failed)
        {
            return result;
        }
        std::string path = FormatPath(m_path);
        ErrorInfo::Data data;
        data.code = m_limit ? ErrorCode::ResourceLimitExceeded : ErrorCode::DataReadError;
        data.extraParams.emplace_back(std::move(m_message));
        if (m_limit)
        {
            data.extraParams.emplace_back(std::string(m_limit));
        }
        data.locationDescr = "JSON " + path;
        if (m_location)
        {
            data.locationDescr += " (char " + std::to_string(*m_location) + ")";
        }
        data.extraParams.emplace_back(std::move(path));
        return nonstd::make_unexpected(ErrorInfo(std::move(data)));
    }

private:
    void Fail([[maybe_unused]] const Node& node, std::string message, const char* limit)
    {
        if (m_failed)
        {
            return;
        }
        m_failed = true;
        m_message = std::move(message);
        m_limit = limit;
        if constexpr (HasLocation<J>::value)
        {
            m_location = T::Location(node);
        }
    }

    // Stores the value of a traits call returning `T` or `JsonResult<T>`; false after a failure
    template<typename R, typename V>
    bool Load(R&& result, V& out, [[maybe_unused]] const Node& node)
    {
        if constexpr (IsResult<std::decay_t<R>>::value)
        {
            if (!result)
            {
                Fail(node, std::move(result.error()), nullptr);
                return false;
            }
            out = std::move(*result);
        }
        else
        {
            out = std::forward<R>(result);
        }
        return true;
    }

    // Runs a ForEach* call returning void, bool or JsonResult<void>
    template<typename Fn>
    void Iterate(const Node& node, const Fn& fn)
    {
        using R = decltype(fn());
        if constexpr (IsResult<R>::value)
        {
            auto result = fn();
            if (!result)
            {
                Fail(node, std::move(result.error()), nullptr);
            }
        }
        else
        {
            fn();
        }
    }

    template<typename F>
    void ForEachElement(const Node& node, const F& onItem)
    {
        if constexpr (HasForEachElement<J>::value)
        {
            Iterate(node, [&] { return T::ForEachElement(node, onItem); });
        }
        else
        {
            const std::size_t size = T::Size(node);
            for (std::size_t idx = 0; idx < size; ++idx)
            {
                if (!onItem(T::At(node, idx)))
                {
                    break;
                }
            }
        }
    }

    Value CopyArray(const Node& node, std::size_t depth)
    {
        ValuesList list;
        ForEachElement(node, [&](auto&& child) {
            if (list.size() >= m_cap)
            {
                Fail(node, "a JSON array has more items than maxSequenceSize (" + std::to_string(m_cap) + ")", "maxSequenceSize");
                return false;
            }
            const std::size_t idx = list.size();
            list.push_back(Copy(child, depth + 1));
            if (m_failed)
            {
                m_path.push_back(PathStep{ {}, idx, false });
                return false;
            }
            return true;
        });
        return Value(std::move(list));
    }

    Value CopyObject(const Node& node, std::size_t depth)
    {
        ValuesMap map;
        std::uint64_t members = 0;
        Iterate(node, [&] {
            return T::ForEachMember(node, [&](auto&& key, auto&& child) {
                if (m_failed)
                {
                    return false; // the traits went on after a stop
                }
                if (++members > m_cap)
                {
                    Fail(node, "a JSON object has more members than maxSequenceSize (" + std::to_string(m_cap) + ")", "maxSequenceSize");
                    return false;
                }
                const std::string_view keyText(key);
                if (keyText.size() > m_cap)
                {
                    Fail(node, "a JSON object key is longer than maxSequenceSize (" + std::to_string(m_cap) + ")", "maxSequenceSize");
                    return false;
                }
                std::string name{ keyText };
                Value item = Copy(child, depth + 1);
                if (m_failed)
                {
                    m_path.push_back(PathStep{ std::move(name), 0, true });
                    return false;
                }
                map[std::move(name)] = std::move(item); // a repeated key: first position, last value
                return true;
            });
        });
        return Value(std::move(map));
    }

    Value Copy(const Node& node, std::size_t depth)
    {
        typename ResultValue<decltype(T::Kind(node))>::type kind{};
        if (!Load(T::Kind(node), kind, node))
        {
            return Value();
        }
        switch (kind)
        {
        case JsonKind::Array:
        case JsonKind::Object:
            if (depth >= m_maxDepth)
            {
                Fail(node, "JSON nests deeper than maxDepth (" + std::to_string(m_maxDepth) + ")", "maxDepth");
                return Value();
            }
            return kind == JsonKind::Array ? CopyArray(node, depth) : CopyObject(node, depth);
        default:
            return CopyScalar(node, kind);
        }
    }

    Value CopyScalar(const Node& node, JsonKind kind)
    {
        switch (kind)
        {
        case JsonKind::Null:
            return Value();
        case JsonKind::Bool:
        {
            bool val = false;
            return Load(T::AsBool(node), val, node) ? Value(val) : Value();
        }
        case JsonKind::Int:
        {
            std::int64_t val = 0;
            return Load(T::AsInt(node), val, node) ? Value(static_cast<int64_t>(val)) : Value();
        }
        case JsonKind::UInt:
            if constexpr (HasAsUInt<J>::value)
            {
                std::uint64_t val = 0;
                return Load(T::AsUInt(node), val, node) ? Value(val) : Value();
            }
            else
            {
                Fail(node, "the JSON traits report an unsigned integer and have no AsUInt", nullptr);
                return Value();
            }
        case JsonKind::Double:
        {
            double val = 0;
            return Load(T::AsDouble(node), val, node) ? Value(val) : Value();
        }
        case JsonKind::String:
            return CopyString(node);
        case JsonKind::BigInt:
            return CopyBigInt(node);
        default:
            break;
        }
        Fail(node, "the JSON traits report an unknown kind of value", nullptr);
        return Value();
    }

    Value CopyString(const Node& node)
    {
        typename ResultValue<decltype(T::AsString(node))>::type str{};
        if (!Load(T::AsString(node), str, node))
        {
            return Value();
        }
        if (StringLength(str) > m_cap)
        {
            Fail(node, "a JSON string is longer than maxSequenceSize (" + std::to_string(m_cap) + ")", "maxSequenceSize");
            return Value();
        }
        return StringValue(std::move(str));
    }

    Value CopyBigInt(const Node& node)
    {
        if constexpr (HasBigIntText<J>::value)
        {
            std::string_view text;
            if (!Load(T::AsBigIntText(node), text, node))
            {
                return Value();
            }
            if (text.size() > m_cap)
            {
                Fail(node, "a JSON integer is longer than maxSequenceSize (" + std::to_string(m_cap) + ")", "maxSequenceSize");
                return Value();
            }
            auto val = BigIntValue(text);
            if (!val)
            {
                Fail(node, "the JSON traits gave an integer that is not [-]digits", nullptr);
                return Value();
            }
            return std::move(*val);
        }
        else
        {
            Fail(node, "the JSON traits report a big integer and have no AsBigIntText", nullptr);
            return Value();
        }
    }

    std::uint64_t m_cap;
    std::size_t m_maxDepth;
    bool m_failed = false;
    std::string m_message;
    const char* m_limit = nullptr; // the limit passed, or null for a traits error
    std::optional<std::uint64_t> m_location;
    std::vector<PathStep> m_path; // innermost step first
};

template<typename Json>
using EnableReflector = std::enable_if_t<!std::is_reference_v<Json> && !std::is_const_v<Json> && HasCore<Json>::value>;
} // namespace detail::json

namespace detail
{

/*!
 * \brief Reflect for every type with JsonTraits
 *
 * A document taken by value or as an rvalue is owned by the view and shared by every copy of the \ref Value and
 * every item it hands out (a non-const lvalue is copied first); a const reference or a pointer borrows it, so the
 * caller keeps it alive; a `std::shared_ptr` shares it. A scalar document is copied out at once. A handle type
 * (`JsonTraits::IsHandle`) is always borrowed: use \ref ReflectJson to give it an owner. A const document cannot be
 * moved in and `std::shared_ptr<const Json>` is not accepted: reflect it by const reference, or share a non-const one. References and const types
 * are excluded: `Reflector<T&>` and `Reflector<const T&>` route here through `Reflector<T>`.
 *
 * In a template module, a view the host lends to several calls keeps the module's writes across them when the view
 * owns or shares its document (IJsonNode::KeepsDocument), and starts from the host's data in each call when it
 * borrows it (docs/tasks/0402). The host does not change a shared document while a Value reads it.
 */
template<typename Json>
struct Reflector<Json, json::EnableReflector<Json>>
{
    static_assert(IsJsonViewable<Json>,
                  "jinja2::Reflect needs JsonTraits<Json>::Size, At and Find, and every function returning a plain value; "
                  "this JSON type supports only jinja2::ToValue (a copy)");

    // A copy of a non-const lvalue
    static Value Create(const Json& doc)
    {
        using T = json::Traits<Json>;
        if (IsBorrowed(doc))
        {
            return json::MakeValue<Json>(json::RootRef<Json>(T::Root(doc), nullptr));
        }
        if constexpr (json::HasRelease<Json>::value)
        {
            // The partial copy of a copy that runs out of memory stays in `owned`, which empties it
            auto owned = std::make_shared<json::ReleasedDoc<Json>>();
            if constexpr (json::HasCopy<Json>::value)
            {
                T::Copy(doc, owned->doc);
            }
            else
            {
                owned->doc = doc;
            }
            return Own(std::move(owned));
        }
        else
        {
            return Own(std::make_shared<const Json>(doc));
        }
    }

    static Value Create(Json&& doc)
    {
        using T = json::Traits<Json>;
        if (IsBorrowed(doc))
        {
            return json::MakeValue<Json>(json::RootRef<Json>(T::Root(doc), nullptr));
        }
        if constexpr (json::HasRelease<Json>::value)
        {
            // Allocated before the move, so running out of memory leaves `doc` as it was
            auto owned = std::make_shared<json::ReleasedDoc<Json>>();
            owned->doc = std::move(doc);
            return Own(std::move(owned));
        }
        else
        {
            return Own(std::make_shared<const Json>(std::move(doc)));
        }
    }

    static Value CreateFromPtr(const Json* doc)
    {
        if (!doc)
        {
            return Value();
        }
        return json::MakeValue<Json>(json::RootRef<Json>(json::Traits<Json>::Root(*doc), nullptr));
    }

    template<typename U, typename = std::enable_if_t<std::is_same_v<std::remove_const_t<U>, Json>>>
    static Value CreateFromPtr(std::shared_ptr<U> doc)
    {
        if (!doc)
        {
            return Value();
        }
        if constexpr (json::HasRelease<Json>::value && !std::is_const_v<U>)
        {
            // A scalar or a handle needs no holder: destroying it does not allocate
            if (!IsBorrowed(*doc))
            {
                std::shared_ptr<json::ReleasedSharedDoc<Json>> owned;
                try
                {
                    owned = std::make_shared<json::ReleasedSharedDoc<Json>>(nullptr);
                }
                catch (...)
                {
                    // `doc` drops while this unwinds; empty it first when it is the last reference
                    json::ReleasedSharedDoc<Json>::ReleaseIfLast(doc);
                    throw;
                }
                owned->doc = std::move(doc);
                const Json& root = *owned->doc;
                return json::MakeValue<Json>(json::RootRef<Json>(json::Traits<Json>::Root(root), std::shared_ptr<const void>(std::move(owned))));
            }
        }
        const Json& root = *doc;
        return json::MakeValue<Json>(json::RootRef<Json>(json::Traits<Json>::Root(root), std::shared_ptr<const void>(std::move(doc))));
    }

private:
    // A handle and a scalar document are not owned by the view: a handle borrows its storage, a scalar is read at once
    static bool IsBorrowed(const Json& doc)
    {
        using T = json::Traits<Json>;
        if constexpr (json::IsHandle<Json>::value)
        {
            return true;
        }
        else
        {
            const JsonKind kind = T::Kind(T::Root(doc));
            return kind != JsonKind::Array && kind != JsonKind::Object;
        }
    }

    template<typename Owned>
    static Value Own(std::shared_ptr<Owned> owned)
    {
        const Json* root = nullptr;
        if constexpr (std::is_same_v<std::remove_const_t<Owned>, Json>)
        {
            root = owned.get();
        }
        else
        {
            root = &owned->doc;
        }
        return json::MakeValue<Json>(json::RootRef<Json>(json::Traits<Json>::Root(*root), std::shared_ptr<const void>(std::move(owned))));
    }
};
} // namespace detail

// Root takes the document by reference (non-const for forward-only traits), so it is not forwarded
template<typename Json>
nonstd::expected<Value, ErrorInfo> ToValue(Json&& doc, const JsonCopyLimits& limits) // NOLINT(cppcoreguidelines-missing-std-forward)
{
    static_assert(IsJsonCopyable<Json>, "jinja2::ToValue needs JsonTraits<Json> with Kind, the As* getters, ForEachMember, and ForEachElement or Size and At");
    detail::json::Copier<Json> copier(limits);
    return copier.Run(detail::json::Traits<Json>::Root(doc));
}

template<typename Json>
Value ReflectJson(std::shared_ptr<const void> owner, const Json& node)
{
    static_assert(IsJsonViewable<Json>, "jinja2::ReflectJson needs JsonTraits<Json> that support the view (IsJsonViewable)");
    return detail::json::MakeValue<Json>(detail::json::RootRef<Json>(detail::json::Traits<Json>::Root(node), std::move(owner)));
}
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_JSON_ADAPTER_H
