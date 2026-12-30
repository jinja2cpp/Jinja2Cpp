#ifndef JINJA2CPP_UTILS_ORDERED_MAP_H
#define JINJA2CPP_UTILS_ORDERED_MAP_H

#include <jinja2cpp/config.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace jinja2
{
inline namespace v2
{

/*!
 * \brief A hash map that iterates in insertion order, like a Python dict
 *
 * It is the base of \ref ValuesMap and of the library's own dicts (docs/tasks/0031, 0043).
 */
// The entries live in a std::list and, once there are more than a few of them, an unordered
// index maps each key to its list node; small maps (most dict literals and kwargs) are
// searched linearly and allocate one node per entry. The index refers to the key stored in
// the node, so a lookup allocates nothing, and references and iterators to entries stay
// valid until the entry itself is erased. Assigning
// to an existing key keeps its position; erasing an entry keeps the order of the others.
// Equality ignores the order, as Python dict equality does.
template<typename K, typename V, typename Hash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
class OrderedMap
{
public:
    //! \name Member types, as in std::unordered_map
    ///@{
    //! Member types, as in std::unordered_map
    using key_type = K;
    using mapped_type = V;
    using value_type = std::pair<const K, V>;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;
    ///@}

private:
    using List = std::list<value_type>;

public:
    //! \name Iterator types; iteration follows insertion order
    ///@{
    //! Iterator types; iteration follows insertion order
    using iterator = typename List::iterator;
    using const_iterator = typename List::const_iterator;
    using reverse_iterator = typename List::reverse_iterator;
    using const_reverse_iterator = typename List::const_reverse_iterator;
    ///@}

    //! \name Construction and destruction, as in std::unordered_map (of equal keys the first is kept)
    ///@{
    //! Construction and destruction, as in std::unordered_map (of equal keys the first is kept)
    OrderedMap() = default;
    OrderedMap(std::initializer_list<value_type> init) { insert(init.begin(), init.end()); }
    template<typename InputIt>
    OrderedMap(InputIt first, InputIt last)
    {
        insert(first, last);
    }
    OrderedMap(const OrderedMap& other)
        : m_items(other.m_items)
    {
        Reindex();
    }
    // swap() keeps iterators valid on every standard library, a move constructor only since LWG 2321.
    // MSVC's list and unordered_map allocate in their default constructors, so a move there can throw
    OrderedMap(OrderedMap&& other) noexcept(NothrowDefault) { swap(other); }
    ~OrderedMap() = default;
    ///@}

    //! \name Assignment
    ///@{
    //! Assignment
    OrderedMap& operator=(const OrderedMap& other)
    {
        if (this != &other)
        {
            OrderedMap tmp(other);
            swap(tmp);
        }
        return *this;
    }
    OrderedMap& operator=(OrderedMap&& other) noexcept(NothrowDefault)
    {
        if (this != &other)
        {
            OrderedMap tmp(std::move(other));
            swap(tmp);
        }
        return *this;
    }
    OrderedMap& operator=(std::initializer_list<value_type> init)
    {
        OrderedMap tmp(init);
        swap(tmp);
        return *this;
    }
    ///@}

    //! \name Iteration, in insertion order
    ///@{
    //! Iteration, in insertion order
    iterator begin() noexcept { return m_items.begin(); }
    const_iterator begin() const noexcept { return m_items.begin(); }
    const_iterator cbegin() const noexcept { return m_items.cbegin(); }
    iterator end() noexcept { return m_items.end(); }
    const_iterator end() const noexcept { return m_items.end(); }
    const_iterator cend() const noexcept { return m_items.cend(); }
    reverse_iterator rbegin() noexcept { return m_items.rbegin(); }
    const_reverse_iterator rbegin() const noexcept { return m_items.rbegin(); }
    reverse_iterator rend() noexcept { return m_items.rend(); }
    const_reverse_iterator rend() const noexcept { return m_items.rend(); }
    ///@}

    //! \name Capacity
    ///@{
    //! Capacity
    [[nodiscard]] bool empty() const noexcept { return m_items.empty(); }
    [[nodiscard]] size_type size() const noexcept { return m_items.size(); }
    [[nodiscard]] size_type max_size() const noexcept { return m_index.max_size(); }
    ///@}

    //! Erases every entry
    void clear() noexcept
    {
        m_items.clear();
        m_index.clear();
    }
    //! Reserves room in the hash index for `count` entries
    void reserve(size_type count) { m_index.reserve(count); }
    //! Exchanges the contents with `other`
    void swap(OrderedMap& other) noexcept
    {
        m_items.swap(other.m_items);
        m_index.swap(other.m_index);
    }

    //! \name Lookup, as in std::unordered_map; `find` also takes a `std::string_view` for string keys
    ///@{
    //! Lookup, as in std::unordered_map; `find` also takes a `std::string_view` for string keys
    iterator find(const K& key)
    {
        if (!IsIndexed())
        {
            return FindLinear(m_items, key);
        }
        auto p = m_index.find(KeyRef{ &key });
        return p == m_index.end() ? m_items.end() : FromSlot<iterator>(m_items, p->second);
    }
    const_iterator find(const K& key) const
    {
        if (!IsIndexed())
        {
            return FindLinear(m_items, key);
        }
        auto p = m_index.find(KeyRef{ &key });
        return p == m_index.end() ? m_items.end() : FromSlot<const_iterator>(m_items, p->second);
    }
    // Finds a string key by its characters. A small map compares them in place; an indexed
    // one makes the key, so that the index hashes it as it hashes the keys it holds
    template<typename Text, typename = std::enable_if_t<std::is_same_v<Text, std::string_view> && std::is_same_v<K, std::string> && std::is_same_v<KeyEqual, std::equal_to<std::string>>>>
    const_iterator find(Text key) const
    {
        if (IsIndexed())
        {
            return find(K(key));
        }
        auto p = m_items.begin();
        for (; p != m_items.end(); ++p)
        {
            if (std::string_view(p->first) == key)
            {
                break;
            }
        }
        return p;
    }
    size_type count(const K& key) const { return find(key) == end() ? 0 : 1; }
    bool contains(const K& key) const { return count(key) != 0; }
    std::pair<iterator, iterator> equal_range(const K& key)
    {
        auto p = find(key);
        return { p, p == end() ? p : std::next(p) };
    }
    std::pair<const_iterator, const_iterator> equal_range(const K& key) const
    {
        auto p = find(key);
        return { p, p == end() ? p : std::next(p) };
    }
    ///@}

    //! \name Element access: `at` throws std::out_of_range for a missing key, `operator[]` inserts a default value
    ///@{
    //! Element access: `at` throws std::out_of_range for a missing key, `operator[]` inserts a default value
    V& at(const K& key)
    {
        auto p = find(key);
        if (p == end())
        {
            throw std::out_of_range("OrderedMap::at");
        }
        return p->second;
    }
    const V& at(const K& key) const
    {
        auto p = find(key);
        if (p == end())
        {
            throw std::out_of_range("OrderedMap::at");
        }
        return p->second;
    }
    V& operator[](const K& key) { return try_emplace(key).first->second; }
    V& operator[](K&& key) { return try_emplace(std::move(key)).first->second; }
    ///@}

    //! \name Insertion: an existing key keeps its position, and its value except with `insert_or_assign`; hints are ignored
    ///@{
    //! Insertion: an existing key keeps its position, and its value except with `insert_or_assign`; hints are ignored

    template<typename... Args>
    std::pair<iterator, bool> try_emplace(const K& key, Args&&... args)
    {
        auto p = find(key);
        if (p != end())
        {
            return { p, false };
        }
        m_items.emplace_back(std::piecewise_construct, std::forward_as_tuple(key), std::forward_as_tuple(std::forward<Args>(args)...));
        return { IndexLast(), true };
    }
    template<typename... Args>
    std::pair<iterator, bool> try_emplace(K&& key, Args&&... args)
    {
        auto p = find(key);
        if (p != end())
        {
            return { p, false };
        }
        m_items.emplace_back(std::piecewise_construct, std::forward_as_tuple(std::move(key)), std::forward_as_tuple(std::forward<Args>(args)...));
        return { IndexLast(), true };
    }
    template<typename... Args>
    iterator try_emplace(const_iterator /*hint*/, const K& key, Args&&... args)
    {
        return try_emplace(key, std::forward<Args>(args)...).first;
    }
    template<typename... Args>
    iterator try_emplace(const_iterator /*hint*/, K&& key, Args&&... args)
    {
        return try_emplace(std::move(key), std::forward<Args>(args)...).first;
    }

    template<typename... Args>
    std::pair<iterator, bool> emplace(Args&&... args)
    {
        List node;
        node.emplace_back(std::forward<Args>(args)...);
        auto p = find(node.front().first);
        if (p != end())
        {
            return { p, false };
        }
        m_items.splice(m_items.end(), node);
        return { IndexLast(), true };
    }
    template<typename... Args>
    iterator emplace_hint(const_iterator /*hint*/, Args&&... args)
    {
        return emplace(std::forward<Args>(args)...).first;
    }

    std::pair<iterator, bool> insert(const value_type& value) { return try_emplace(value.first, value.second); }
    template<typename P, typename = std::enable_if_t<std::is_constructible_v<value_type, P&&>>>
    std::pair<iterator, bool> insert(P&& value)
    {
        return emplace(std::forward<P>(value));
    }
    iterator insert(const_iterator /*hint*/, const value_type& value) { return insert(value).first; }
    template<typename P, typename = std::enable_if_t<std::is_constructible_v<value_type, P&&>>>
    iterator insert(const_iterator /*hint*/, P&& value)
    {
        return emplace(std::forward<P>(value)).first;
    }
    template<typename InputIt>
    void insert(InputIt first, InputIt last)
    {
        for (; first != last; ++first)
        {
            emplace(*first);
        }
    }
    void insert(std::initializer_list<value_type> init) { insert(init.begin(), init.end()); }

    template<typename M>
    std::pair<iterator, bool> insert_or_assign(const K& key, M&& obj)
    {
        auto p = find(key);
        if (p != end())
        {
            p->second = std::forward<M>(obj);
            return { p, false };
        }
        return try_emplace(key, std::forward<M>(obj));
    }
    template<typename M>
    std::pair<iterator, bool> insert_or_assign(K&& key, M&& obj)
    {
        auto p = find(key);
        if (p != end())
        {
            p->second = std::forward<M>(obj);
            return { p, false };
        }
        return try_emplace(std::move(key), std::forward<M>(obj));
    }
    ///@}

    //! \name Erasure; the other entries keep their order
    ///@{
    //! Erasure; the other entries keep their order

    iterator erase(const_iterator pos)
    {
        if (IsIndexed())
        {
            m_index.erase(KeyRef{ &pos->first });
        }
        return m_items.erase(pos);
    }
    iterator erase(iterator pos) { return erase(const_iterator(pos)); }
    iterator erase(const_iterator first, const_iterator last)
    {
        while (first != last)
        {
            first = erase(first);
        }
        return m_items.erase(last, last);
    }
    size_type erase(const K& key)
    {
        auto p = find(key);
        if (p == end())
        {
            return 0;
        }
        erase(p);
        return 1;
    }
    ///@}

    //! \name Comparison, which ignores the order as Python dict equality does
    ///@{
    //! Comparison, which ignores the order as Python dict equality does

    friend bool operator==(const OrderedMap& lhs, const OrderedMap& rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }
        return std::all_of(lhs.begin(), lhs.end(), [&rhs](const auto& item) {
            auto p = rhs.find(item.first);
            return p != rhs.end() && p->second == item.second;
        });
    }
    friend bool operator!=(const OrderedMap& lhs, const OrderedMap& rhs) { return !(lhs == rhs); }
    ///@}
    //! Exchanges the contents of `lhs` and `rhs`
    friend void swap(OrderedMap& lhs, OrderedMap& rhs) noexcept { lhs.swap(rhs); }

private:
// MSVC's checked iterators (_ITERATOR_DEBUG_LEVEL 2, the default of a Debug build) register every list iterator in a
// chain of the list. With one held per entry, each erase() walked the whole chain, and so did each iterator of the index
// that died before the list, so erasing or destroying n entries took O(n^2) (docs/tasks/0565, 0726). The index holds the
// STL's untracked iterator there, and a tracked one is made again from it on the way out
#if defined(_MSVC_STL_VERSION) && _ITERATOR_DEBUG_LEVEL == 2
    using Slot = decltype(std::declval<const iterator&>()._Unwrapped());
    static Slot ToSlot(const iterator& p) noexcept { return p._Unwrapped(); }
    template<typename It, typename Items>
    static It FromSlot(Items& items, const Slot& slot) noexcept
    {
        It p = items.end();
        p._Seek_to(slot);
        return p;
    }
#else
    using Slot = iterator;
    static Slot ToSlot(const iterator& p) noexcept { return p; }
    template<typename It, typename Items>
    static It FromSlot(Items& /*items*/, const Slot& slot) noexcept
    {
        return slot;
    }
#endif

    struct KeyRef
    {
        const K* key;
    };
    struct KeyRefHash
    {
        std::size_t operator()(const KeyRef& ref) const { return Hash()(*ref.key); }
    };
    struct KeyRefEqual
    {
        bool operator()(const KeyRef& lhs, const KeyRef& rhs) const { return KeyEqual()(*lhs.key, *rhs.key); }
    };

    // Up to this size a linear search beats hashing and saves an index node per entry
    static constexpr size_type IndexThreshold = 8;

    // The index is either empty or holds every entry; an empty index means a linear search
    [[nodiscard]] bool IsIndexed() const noexcept { return !m_index.empty(); }

    template<typename Items>
    static auto FindLinear(Items& items JINJA2CPP_LIFETIMEBOUND, const K& key) -> decltype(items.begin())
    {
        KeyEqual equal;
        auto p = items.begin();
        for (; p != items.end(); ++p)
        {
            if (equal(p->first, key))
            {
                break;
            }
        }
        return p;
    }

    // Indexes the entry just appended to m_items, dropping it again if indexing throws
    iterator IndexLast()
    {
        auto item = std::prev(m_items.end());
        try
        {
            if (IsIndexed())
            {
                m_index.emplace(KeyRef{ &item->first }, ToSlot(item));
            }
            else if (m_items.size() > IndexThreshold)
            {
                Reindex();
            }
        }
        catch (...)
        {
            // Without the index lookups fall back to the linear search, which is always correct
            m_index.clear();
            m_items.pop_back();
            throw;
        }
        return item;
    }

    void Reindex()
    {
        m_index.clear();
        if (m_items.size() <= IndexThreshold)
        {
            return;
        }
        m_index.reserve(m_items.size());
        for (auto p = m_items.begin(); p != m_items.end(); ++p)
        {
            m_index.emplace(KeyRef{ &p->first }, ToSlot(p));
        }
    }

    using Index = std::unordered_map<KeyRef, Slot, KeyRefHash, KeyRefEqual>;
    static constexpr bool NothrowDefault = std::is_nothrow_default_constructible_v<List> && std::is_nothrow_default_constructible_v<Index>;

    List m_items;
    Index m_index;
};

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_UTILS_ORDERED_MAP_H
