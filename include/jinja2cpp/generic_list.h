#ifndef JINJA2CPP_GENERIC_LIST_H
#define JINJA2CPP_GENERIC_LIST_H

#include <jinja2cpp/fwd.h> // IWYU pragma: export
#include <jinja2cpp/config.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/value_ptr.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator> // IWYU pragma: keep (public header: user code may rely on it)
#include <memory>   // IWYU pragma: keep (public header: user code may rely on it)
#include <optional>
#include <type_traits>
#include <utility>

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN

namespace jinja2
{
inline namespace v2
{
namespace detail
{
/*!
 * \brief Base of the library's own list and map accessors, which only the `std::shared_ptr` the library makes them with owns
 *
 * Internal. It lets the library find the accessor's owners from the accessor (`weak_from_this`): when a \ref GenericList or
 * \ref GenericMap a template module's call wrote is the accessor's only owner, nothing can lend the accessor to a later
 * call, and the module lets go of the call's copy of its items when the call ends (docs/tasks/0336). An accessor made any
 * other way keeps that copy until the module goes.
 */
struct JINJA2CPP_EXPORT OwnedAccessor : std::enable_shared_from_this<OwnedAccessor>
{
};
/*!
 * \brief Internal: the deleter of the pointer that owns a reflected `std::shared_ptr`'s accessor
 *
 * The accessor of a reflected `std::shared_ptr` lives in a holder beside the pointer, so it is not one `std::make_shared`
 * made, and the library could not tell that only the pointer's owners reach it. The holder is the deleter of a
 * `std::shared_ptr` that owns nothing, which the accessor's pointer aliases: the library finds it with `std::get_deleter`
 * and lets the accessor's own owners decide whether the host can lend it again (docs/tasks/0604). Exported, so that the
 * type has one identity across a shared library and the code that made the pointer, which `std::get_deleter` compares; its
 * destructor is the key function that makes the library emit that identity once.
 */
JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN
struct JINJA2CPP_EXPORT LentOwnerDeleter
{
    explicit LentOwnerDeleter(std::shared_ptr<const void> holder) noexcept
        : held(std::move(holder))
    {
    }
    LentOwnerDeleter(const LentOwnerDeleter&) = default;
    LentOwnerDeleter(LentOwnerDeleter&&) noexcept = default;
    LentOwnerDeleter& operator=(const LentOwnerDeleter&) = default;
    LentOwnerDeleter& operator=(LentOwnerDeleter&&) noexcept = default;
    // Out of line, in the library: the key function, so the type's type_info is the library's one definition, which
    // libc++ compares by address (an inline type_info, hidden in a static library, differs from the host's copy)
    virtual ~LentOwnerDeleter();

    void operator()(const void* /*nothing*/) noexcept { held.reset(); }

    std::shared_ptr<const void> held;
};
JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

//! Internal: the library's view of the accessor a \ref GenericList or \ref GenericMap holds
struct GenericAccessorAccess;
struct UserCallableAccess;
} // namespace detail

/*!
 * \brief Interface for accessing items in list by the indexes
 *
 * This interface should provided by the particular list implementation in case of support index-based access to the items.
 */
struct JINJA2CPP_EXPORT IIndexBasedAccessor : virtual IComparable
{
    ~IIndexBasedAccessor() override = default;
    /*!
     * \brief This method is called to get the item by the specified index
     *
     * @param idx Index of item to get
     *
     * @return requested item; a string view must point into data that lives, unchanged, as long as the list's own
     */
    [[nodiscard]] virtual Value GetItemByIndex(int64_t idx) const = 0;
};

struct IListEnumerator;
//! Owns an \ref IListEnumerator
using ListEnumeratorPtr = types::ValuePtr<IListEnumerator>;

/*!
 * \brief Generic list enumerator interface
 *
 * This interface should be implemented by the lists of any type. Interface is used to enumerate the list contents item by item.
 *
 * Implementation notes: Initial state of the enumerator should be "before the first item". So, the first call of \ref MoveNext method either moves the
 * enumerator to the first element end returns `true` or moves enumerator to the end and returns `false` in case of empty list. Each call of \ref GetCurrent
 * method should return the current enumerable item.
 */
struct JINJA2CPP_EXPORT IListEnumerator : virtual IComparable
{
    //! Destructor
    ~IListEnumerator() override = default;

    /*!
     * \brief Method is called to reset enumerator to the initial state ('before the first element') if applicable.
     *
     * For the sequences which allow multi-pass iteration this method should reset enumerator to the initial state. For the single-pass sequences method
     * can do nothing.
     */
    virtual void Reset() = 0;

    /*!
     * \brief Method is called to move the enumerator to the next item (if any)
     *
     * @return `true` if enumerator successfully moved and `false` if enumerator reaches the end of the sequence.
     */
    virtual bool MoveNext() = 0;

    /*!
     * \brief Method is called to get the current item value. Can be called multiply times
     *
     * @return Value of the item if the current item is valid item and empty value otherwise. A string view must point into
     * data that lives, unchanged, as long as the list's own: a template may keep the item past the next \ref MoveNext and
     * past the enumerator, so an item built in the enumerator's buffer is returned as a `std::string`
     */
    [[nodiscard]] virtual Value GetCurrent() const = 0;

    /*!
     * \brief Method is called to make a deep **copy** of the current enumerator state if possible
     *
     * @return New enumerator object with copy of the current enumerator state or empty pointer if copying is not applicable to the enumerator
     */
    [[nodiscard]] virtual ListEnumeratorPtr Clone() const = 0;

    /*!
     * \brief Method is called to transfer current enumerator state to the new object
     *
     * State of the enumerator after successful creation of the new object is unspecified by there is a guarantee that there will no calls to the 'moved'
     * enumerator. Destruction of the moved enumerator shouldn't affect the newly created object.
     *
     * @return New enumerator object which holds and owns the current enumerator state
     */
    virtual ListEnumeratorPtr Move() = 0;
};

/*!
 * \brief Generic list implementation interface
 *
 * Every list implementation should implement this interface for providing access to the items of the list. There are several types of lists and implementation
 * notes for every of them:
 * - **Single-pass sequences** . For instance, input-stream iterators, generator-based sequences. This type of generic lists should provide no size and no indexer. Enumerator of such sequence supports should be moveable but non-copyable and non-resetable.
 * - **Forward sequences** . For instance, single-linked lists. This type of lists should provide no size and indexer. Enumerator should be moveable, copyable and resetable.
 * - **Bidirectional sequences**. Have got the same implementation requirements as forward sequences.
 * - **Random-access sequences**. Such as arrays or vectors. Should provide valid size (number of stored items), valid indexer implementation and moveable,
 *   copyable and resetable enumerator.
 *
 *   It's assumed that indexer interface is a part of list implementation.
 */
struct JINJA2CPP_EXPORT IListItemAccessor : virtual IComparable
{
    ~IListItemAccessor() override = default;

    /*!
     * \brief Called to get pointer to indexer interface implementation (if applicable)
     *
     * See implementation notes for the interface. This method should return pointer to the valid indexer interface if (and only if) list implementation
     * supports random access to the items.
     *
     * Method can be called several times from the different threads.
     *
     * @return Pointer to the indexer interface implementation or null if indexing isn't supported for the list
     */
    [[nodiscard]] virtual const IIndexBasedAccessor* GetIndexer() const = 0;

    /*!
     * \brief Called to get enumerator of the particular list
     *
     * See implementation notes for the interface. This method should return unique pointer (with custom deleter) to the ListEnumerator interface implementation. Enumerator implementation should follow the requirements for the particular list type implementation.
     *
     * Method can be called several times from the different threads.
     *
     * @return Pointer to the enumerator of the list
     */
    [[nodiscard]] virtual std::optional<ListEnumeratorPtr> CreateEnumerator() const = 0;

    /*!
     * \brief Called to get size of the list if applicable.
     *
     * See implementation notes for the interface. This method should return valid (non-empty) size only for random-access sequences. In other cases this
     * method should return empty optional.
     *
     * Method can be called several times from the different threads.
     *
     * @return Non-empty optional with the valid size of the list or empty optional in case of non-random sequence implementation
     */
    [[nodiscard]] virtual std::optional<size_t> GetSize() const = 0;

    /*!
     * \brief Tells whether the list is a tuple (Python's `tuple`, a template's `(1, 2)`)
     *
     * A tuple prints as `(1, 2)` and reaches a host language as its tuple type. The default is false.
     */
    [[nodiscard]] virtual bool IsTuple() const { return false; }

    /*!
     * \brief The Python type of a list that is a view of a dict or a set, null for any other list
     *
     * `"dict_keys"`, `"dict_values"`, `"dict_items"` or `"set"`: the engine's own view of a dict or its difference of two, which
     * a host language may give its own type. The list holds the items as they were when the host got it. The string is valid as long as the
     * accessor. The default is null.
     */
    [[nodiscard]] virtual const char* GetViewClass() const { return nullptr; }

    /*!
     * \brief The list behind this accessor
     *
     * Two accessors that view one list return the same address: an engine list exported twice gives two accessors with
     * one identity, so a host can recognise a list it has seen (a cycle, `x is y`). The default is `this`.
     */
    [[nodiscard]] virtual const void* GetIdentity() const { return this; }

    /*!
     * \brief Helper factory method of particular enumerator implementation
     *
     * @tparam T Type of enumerator to create
     * @tparam Args Type of enumerator construct args
     * @param args Actual enumerator constructor args
     * @return Unique pointer to the enumerator
     */
    template<typename T, typename... Args>
    static ListEnumeratorPtr MakeEnumerator(Args&&... args);
};


namespace detail
{
class GenericListIterator;

//! Callables the 1.x containers' constructors can get empty: a `std::function` and a function pointer. Others are not tested, so a
//! captureless lambda is not converted to a function pointer to test it
template<typename Fn>
struct IsNullableCallable : std::is_pointer<Fn>
{
};

template<typename R, typename... Args>
struct IsNullableCallable<std::function<R(Args...)>> : std::true_type
{
};
} // namespace detail

/*!
 * \brief Facade class for generic lists
 *
 * This class holds the implementation of particular generic list interface and provides friendly access to it's method. Also this class is used to hold
 * the particular list. The interface implementation is held by a `std::shared_ptr<const IListItemAccessor>`, so copies of a GenericList share one accessor (and its state).
 *
 * You can use \ref MakeGenericList method (`jinja2cpp/make_generic_list.h`) to create instances of the GenericList:
 * ```
 * std::array<int, 9> sampleList{10, 20, 30, 40, 50, 60, 70, 80, 90};
 *
 * ValuesMap params = {
 *     {"input", jinja2::MakeGenericList(begin(sampleList), end(sampleList)) }
 * };
 * ```
 *
 * Iterating the list (`begin()`, `end()`, range-for) needs the iterator definition from
 * `jinja2cpp/generic_list_iterator.h`, which `jinja2cpp/value.h` includes at its end.
 */
class JINJA2CPP_EXPORT GenericList
{
public:
    //! Input iterator over the list items, defined in `jinja2cpp/generic_list_iterator.h`
    using iterator = detail::GenericListIterator;
    //! Same as \ref iterator; the items are read-only
    using const_iterator = detail::GenericListIterator;

    //! Default constructor
    GenericList() = default;

    /*!
     * \brief Initializing constructor
     *
     * Holds `accessor` and shares it with every copy of the list. The pointer can point into a larger object that owns the accessor
     * (the aliasing constructor of `std::shared_ptr`):
     *
     * ```
     * auto MakeGeneratedList(ListGenerator&& fn)
     * {
     *     return GenericList(std::make_shared<GeneratedListAccessor>(std::move(fn)));
     * }
     * ```
     *
     * @param accessor Shared pointer to the particular generic list implementation
     */
    explicit GenericList(std::shared_ptr<const IListItemAccessor> accessor) noexcept
        : m_accessor(std::move(accessor))
    {
    }

    /*!
     * \brief Initializing constructor from a callable (1.x form)
     *
     * `fn` is stored in one shared allocation and called once, here; the accessor it returns must stay valid as long as `fn` lives. An empty
     * `std::function` or a callable that returns nullptr gives an invalid list.
     *
     * @param fn Callable which returns a pointer to the particular generic list implementation
     */
    template<typename Fn, std::enable_if_t<!std::is_same_v<std::decay_t<Fn>, GenericList> && std::is_invocable_r_v<const IListItemAccessor*, std::decay_t<Fn>&>, int> = 0>
    explicit GenericList(Fn&& fn)
    {
        auto holder = std::make_shared<std::decay_t<Fn>>(std::forward<Fn>(fn));
        if constexpr (detail::IsNullableCallable<std::decay_t<Fn>>::value)
        {
            if (!static_cast<bool>(*holder))
            {
                return;
            }
        }
        const IListItemAccessor* raw = (*holder)();
        if (raw)
        {
            m_accessor = std::shared_ptr<const IListItemAccessor>(std::move(holder), raw);
        }
    }

    /*!
     * \brief Get size of the list
     *
     * @return Actual size of the generic list or empty optional object if not applicable
     */
    [[nodiscard]] std::optional<size_t> GetSize() const
    {
        return m_accessor ? m_accessor->GetSize() : std::optional<size_t>();
    }

    /*!
     * \brief Get pointer to the list accessor interface implementation
     *
     * @return Pointer to the list accessor interface or nullptr in case of non-initialized GenericList object
     */
    [[nodiscard]] const IListItemAccessor* GetAccessor() const noexcept
    {
        return m_accessor.get();
    }

    //! Whether the list is a tuple (\ref IListItemAccessor::IsTuple); false for an invalid list
    [[nodiscard]] bool IsTuple() const { return m_accessor ? m_accessor->IsTuple() : false; }

    //! The Python type of a dict view or set (\ref IListItemAccessor::GetViewClass); null for any other list and for an invalid list
    [[nodiscard]] const char* GetViewClass() const { return m_accessor ? m_accessor->GetViewClass() : nullptr; }

    //! The list's identity (\ref IListItemAccessor::GetIdentity); null for an invalid list
    [[nodiscard]] const void* GetIdentity() const { return m_accessor ? m_accessor->GetIdentity() : nullptr; }

    /*!
     * \brief Check the GenericList object state
     *
     * @return true if GenericList object is valid (initialize) or false otherwize
     */
    [[nodiscard]] bool IsValid() const noexcept
    {
        return m_accessor != nullptr;
    }

    /*!
     * \brief Get interator to the first element of the list
     *
     * @return Iterator to the first element of the generic list or iterator equal to the `end()` if list is empty or not initialized
     */
    [[nodiscard]] iterator begin() const;
    /*!
     * \brief Get the end iterator
     *
     * @return 'end' iterator of the generic list
     */
    [[nodiscard]] iterator end() const; // NOLINT(readability-convert-member-functions-to-static): container API

    /*!
     * \brief Get interator to the first element of the list
     *
     * @return Iterator to the first element of the generic list or iterator equal to the `end()` if list is empty or not initialized
     */
    [[nodiscard]] const_iterator cbegin() const;
    /*!
     * \brief Get the end iterator
     *
     * @return 'end' iterator of the generic list
     */
    [[nodiscard]] const_iterator cend() const;

    /*!
     * \brief Compares with the objects of same type
     *
     * @return true if equal
     */
    [[nodiscard]] bool IsEqual(const GenericList& rhs) const;

private:
    friend struct detail::GenericAccessorAccess;

    std::shared_ptr<const IListItemAccessor> m_accessor;
};

//! \name Comparison of lists
///@{
//! Comparison of lists
JINJA2CPP_EXPORT bool operator==(const GenericList& lhs, const GenericList& rhs);
JINJA2CPP_EXPORT bool operator!=(const GenericList& lhs, const GenericList& rhs);
///@}

template<typename T, typename... Args>
inline ListEnumeratorPtr IListItemAccessor::MakeEnumerator(Args&&... args)
{
    return ListEnumeratorPtr{ types::in_place_type_t<T>{}, std::forward<Args&&>(args)... };
}
} // namespace v2
} // namespace jinja2

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END


#endif // JINJA2CPP_GENERIC_LIST_H
