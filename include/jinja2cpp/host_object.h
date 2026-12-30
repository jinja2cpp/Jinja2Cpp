#ifndef JINJA2CPP_HOST_OBJECT_H
#define JINJA2CPP_HOST_OBJECT_H

#include <jinja2cpp/config.h>
#include <jinja2cpp/fwd.h> // IWYU pragma: export
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/value.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new> // IWYU pragma: keep (placement new)
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN

namespace jinja2
{
inline namespace v2
{
namespace detail
{
struct HostResultAccess;
} // namespace detail

/*!
 * \brief Where a host object writes the value of a read the engine asks for
 *
 * The fast forms of \ref IHostObject (\ref IHostObject::GetAttrTo, \ref IHostObject::GetItemTo, \ref
 * IHostObject::ItemAtTo) write their result here instead of returning a \ref Value: a scalar or a string goes
 * straight into the engine's own storage, with no \ref Value made and converted. Only the library makes one, for
 * the duration of one call; the object writes it at most once per call, and the last write wins. A read that returns
 * true without writing gives `None`.
 */
class JINJA2CPP_EXPORT HostResult
{
public:
    HostResult(const HostResult&) = delete;
    HostResult(HostResult&&) = delete;
    HostResult& operator=(const HostResult&) = delete;
    HostResult& operator=(HostResult&&) = delete;
    ~HostResult() = default;

    //! `None`
    void SetNone();
    //! A `bool`
    void Set(bool value);
    //! An `int` within int64
    void Set(int64_t value);
    //! Any other integer type, as an `int`; one outside int64 (an unsigned value above `INT64_MAX`) as the big `int` a
    //! \ref Value of it holds, never wrapped (docs/tasks/0249)
    template<typename T, typename = std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, int64_t>>>
    void Set(T value)
    {
        if constexpr (detail::CanExceedInt64<T>)
        {
            Set(Value(value));
        }
        else
        {
            Set(static_cast<int64_t>(value));
        }
    }
    //! A `float`
    void Set(double value);
    //! A `str`, UTF-8; the text is copied
    void SetString(std::string_view text);
    //! A `Markup` (printed unescaped under autoescape), UTF-8; the text is copied
    void SetMarkup(std::string_view text);
    //! Any value, as \ref IHostObject::GetAttr would return it; the text of a string view in it is copied
    void Set(Value value);
    //! A pointer is not a `bool`: use \ref SetString for text
    void Set(const char*) = delete;
    /*!
     * \brief A host object, as `Set(MakeHostValue(object))` would write it
     *
     * The engine reads the object as \ref IHostObject describes, with no \ref Value or \ref GenericMap made on the way:
     * a nested object of the host (a member that is itself a dict, a list or any other object) costs one bridge
     * allocation. The object lives as long as the engine or the host holds the value. Two reads that write objects with
     * one \ref IHostObject::Identity are `sameas`.
     *
     * @param object The object; must not be null
     */
    void SetHostObject(std::shared_ptr<const IHostObject> object);
    /*!
     * \brief A new host object of type `T`, made from `args`, as `Set(MakeHostValue<T>(args...))` would write it
     *
     * The object is constructed in the engine's own allocation, as \ref MakeHostValue<T> constructs it: one
     * allocation holds the object and the engine's bridge, and nothing else is made. An object more aligned than `new`
     * guarantees is made in an allocation of its own.
     */
    template<typename T, typename... Args>
    void SetHostObject(Args&&... args);

private:
    friend struct detail::HostResultAccess;
    explicit HostResult(void* target) noexcept;
    // SetHostObject<T>: `construct` places the object at `where`, as detail::MakeHostValueInPlace's does. Frozen ABI
    // with it (docs/api-2.0.md, section 7 item 10)
    void SetHostObjectInPlace(size_t size, size_t align, const IHostObject* (*construct)(void* where, void* context), void* context);

    // The engine's value the result goes to
    void* m_target;
};

/*!
 * \brief The operators \ref IHostObject::Operate answers: Python's arithmetic, ordering and unary operators
 *
 * Append-only: a value is never reused or renumbered (docs/tasks/0381)
 */
enum class HostOperator : unsigned char
{
    Add,          //!< `+`: `__add__`, `__radd__`
    Subtract,     //!< `-`
    Multiply,     //!< `*`
    TrueDivide,   //!< `/`
    FloorDivide,  //!< `//`
    Remainder,    //!< `%`
    Power,        //!< `**`
    Less,         //!< `<`: `__lt__`
    LessEqual,    //!< `<=`
    Greater,      //!< `>`
    GreaterEqual, //!< `>=`
    Negative,     //!< unary `-`
    Positive,     //!< unary `+`
    Absolute,     //!< `abs(x)`, for the `abs` filter: `__abs__`; `other` is None and the side Left, as for the unary operators
    Round         //!< `round(x, n)`, for the `round` filter with method `common`: `__round__`; `other` is the precision `n`, an empty
                  //!< \ref Value for `round(x)` (`|round(none)`); the filter passes 0 when the template gives none
};

//! Which operand of a binary operator the object is, for \ref IHostObject::Operate
enum class HostOperandSide : unsigned char
{
    Left, //!< `self op other`
    Right //!< `other op self`
};

/*!
 * \brief Which built-in container's `repr` an object prints with, for \ref jinja2::v2::IHostObject::ReprKind "IHostObject::ReprKind"
 *
 * Append-only: a value is never reused or renumbered (docs/tasks/0453)
 */
enum class HostReprKind : unsigned char
{
    Own,   //!< A `repr` of its own, or no container: the object prints as \ref IHostObject::Repr
    List,  //!< `type(x).__repr__ is list.__repr__`
    Tuple, //!< `type(x).__repr__ is tuple.__repr__`
    Dict   //!< `type(x).__repr__ is dict.__repr__`
};

/*!
 * \brief An object of a host language that templates read as that language reads it
 *
 * A host object is an opaque value: a Python object, a scripting-language object or a C++ object that keeps its own
 * identity and its own rules for attributes, items, printing and calls (docs/tasks/0357, B1). It is not a third
 * container type: \ref MakeHostValue gives a \ref Value holding a \ref GenericMap whose accessor carries the object,
 * and the engine recognises it through \ref IMapItemAccessor::AsHostObject where the value enters a render. Native
 * maps and lists never call into this interface.
 *
 * The template asks the object where Python asks the object:
 * - printing: \ref Str, and \ref Repr inside a container; \ref Html under autoescape when \ref IsMarkupLike
 * - `pprint`: \ref Repr, or the items laid out as Python lays out the container \ref ReprKind names
 * - `x.name`: \ref GetAttrTo, then \ref GetItemTo with the name (Jinja2's `Environment.getattr`)
 * - `x[key]`: \ref GetItemTo for a string key, else \ref GetItem; then \ref GetAttrTo for a string key (Jinja2's
 *   `Environment.getitem`)
 * - `x[start:stop:step]`: \ref GetSlice, with no fallback
 * - `x(...)`: \ref Call, when \ref IsCallable
 * - iteration (`for`, `list`, `in` without \ref Contains): \ref Len and \ref ItemAtTo for a \ref IsSequence object
 *   with a length, else \ref Iterate
 * - `reversed`: \ref Reversed
 * - `len`: \ref Len; truth: \ref Truth
 * - `==`, `!=`: \ref Equals of the left operand, then of the right one, then \ref Identity
 * - a dict key: \ref Hash tells whether it is hashable; the key is the object's \ref Identity
 * - `is sameas`: \ref Identity
 * - `is number`: \ref IsNumber
 * - `int`: \ref ToInt, then (when it gives nullopt) \ref ToFloat truncated, then the default; `float`: \ref ToFloat, then the default
 * - `is mapping`, `dictsort`, `items`, `tojson`, `xmlattr`: a \ref IsMapping object is read as a map whose keys
 *   \ref Iterate gives and whose values \ref GetItem gives
 * - `urlencode`: a \ref IsDict object is read as its items, any other one iterated
 * - `+ - * / // % **`, `< <= > >=`, unary `-` and `+`, `is odd`, `is even`, `sum`, and the order `sort`, `min`, `max`,
 *   `dictsort` and `groupby` use: \ref Operate of the left operand, then of the right one (`__lt__` and `__add__`, then the
 *   reflected `__gt__` and `__radd__`)
 * - `abs`, and `round` with the method `common`: \ref Operate with \ref HostOperator::Absolute and \ref HostOperator::Round
 *   (`ceil` and `floor` are not asked)
 * - `+ * < <= > >=`, `str % x`, tojson arrays: a \ref IsSequence object is read as the list \ref Iterate gives,
 *   printed as a tuple when \ref IsTuple
 *
 * Values the engine passes in (a key, an operand, call arguments) hold the template's own values: another host object
 * arrives as itself (\ref GenericMap::AsHostObject), an undefined value as \ref MakeUndefined describes it (\ref
 * UndefinedOf), a template callable as a callable lent for the duration of the call.
 *
 * A value an operation returns may point into its arguments, which the engine frees when the call returns: a
 * `std::string_view` or `std::wstring_view`, alone or in a \ref ValuesList or \ref ValuesMap the object built, is copied
 * into an owned string when the call returns (docs/tasks/0665). A \ref GenericList or \ref GenericMap is the object's
 * own data and stays borrowed, so it must not refer to the arguments; the string views its items give follow the rule
 * of \ref IListItemAccessor's and \ref IMapItemAccessor's lookups. The engine keeps the object alive as long as such a
 * list or map, so `Reflect(&m_member)` is safe also when nothing else holds the object (docs/tasks/0723); an object that
 * stores one it is handed back holds itself, and should store a copy. A \ref UserCallable, and a host object that shows a
 * part of this one, must own or share what they read: one that holds `this` or a pointer to a member does not keep the object.
 *
 * One operation writes, and only for an object that implements it: \ref SetItem, for a block set into an attribute
 * (`{% set d.v %}...{% endset %}`). Any other write a template asks for reaches the object through its own method
 * (`{% do d.update(...) %}`, which is \ref GetAttr and \ref Call).
 *
 * An implementation reports an error by throwing; the render reports it as any other exception. The engine treats the
 * object as immutable, \ref SetItem aside, and may call it from any render that holds it, on that render's thread.
 *
 * Growth: this interface is frozen at the 2.0 API freeze. Operations added in 2.x go to a derived `IHostObject2`,
 * which the engine looks for once, when the object enters a render (docs/api-2.0.md, section 7 item 10).
 */
class JINJA2CPP_EXPORT IHostObject
{
public:
    IHostObject() = default;
    IHostObject(const IHostObject&) = default;
    IHostObject(IHostObject&&) = default;
    IHostObject& operator=(const IHostObject&) = default;
    IHostObject& operator=(IHostObject&&) = default;
    virtual ~IHostObject();

    //! `type(x).__name__` for error messages: never null, null-terminated, valid as long as the object
    [[nodiscard]] virtual const char* TypeName() const = 0;
    //! `str(x)`, UTF-8
    [[nodiscard]] virtual std::string Str() const = 0;
    //! `repr(x)`, UTF-8: how the object prints inside a printed container
    [[nodiscard]] virtual std::string Repr() const = 0;
    //! `getattr(x, name)`; empty when there is no such attribute
    [[nodiscard]] virtual std::optional<Value> GetAttr(std::string_view name) const = 0;
    //! `x[key]`; empty when there is no such item or the object has no items
    [[nodiscard]] virtual std::optional<Value> GetItem(const Value& key) const;
    /*!
     * \brief \ref GetAttr, with the value written to `out`
     *
     * The engine reads `x.name` (and `x[key]`'s fallback) through this form only. The default forwards to \ref
     * GetAttr; an object whose attributes are often scalars or strings overrides it to skip the \ref Value.
     *
     * @return false when there is no such attribute (\ref GetAttr's empty result); `out` is then not read
     */
    [[nodiscard]] virtual bool GetAttrTo(std::string_view name, HostResult& out) const;
    /*!
     * \brief \ref GetItem of a string key, with the value written to `out`
     *
     * The engine reads `x["key"]` (and `x.name`'s fallback) through this form only; a key of any other type goes to
     * \ref GetItem. `key` may hold any byte, NUL included. The default forwards to \ref GetItem with
     * `Value(std::string(key))`.
     *
     * @return false when there is no such item; `out` is then not read
     */
    [[nodiscard]] virtual bool GetItemTo(std::string_view key, HostResult& out) const;
    /*!
     * \brief Item `index` of a \ref IsSequence object, with the value written to `out`
     *
     * The engine iterates an \ref IsSequence object that has a \ref Len and \ref IteratesByIndex by index: it asks \ref Len before every step
     * (a list the template shortens or extends while it loops ends where Python's list iterator ends), then this for
     * the item, so one iteration step is two calls and no \ref GenericList. `index` is below the \ref Len the
     * engine just read, unless the object changed in between.
     *
     * The default reads \ref Iterate: by index when its list has an indexer and a size, else by stepping an
     * enumerator `index + 1` times. It is correct for any object, but makes a list per item; a sequence with
     * random access should override it.
     *
     * @return false past the end (`IndexError`), or for an object that is no sequence; `out` is then not read
     */
    [[nodiscard]] virtual bool ItemAtTo(size_t index, HostResult& out) const;
    /*!
     * \brief The two items of item `index`, when that item is a list or tuple of two
     *
     * `{% for a, b in x %}` over an object the engine iterates by index (\ref ItemAtTo) asks this at each step, after \ref
     * Len, so that no value is made of a pair the loop only takes apart. Any other item answers false, and the engine
     * reads it with \ref ItemAtTo and unpacks it. An answer of true must give what that would give.
     *
     * @return false, the default, to have the item read with \ref ItemAtTo; `first` and `second` are then not read
     */
    [[nodiscard]] virtual bool PairAtTo(size_t index, HostResult& first, HostResult& second) const;
    /*!
     * \brief `x[slice(start, stop, step)]`
     *
     * An omitted bound is `None`. Empty for an object without items, which the engine reports as Python's
     * `TypeError`; an object with items that takes no slice throws its own error.
     */
    [[nodiscard]] virtual std::optional<Value> GetSlice(const Value& start, const Value& stop, const Value& step) const;
    //! `callable(x)`
    [[nodiscard]] virtual bool IsCallable() const;
    /*!
     * \brief `x(*params.extraPosArgs, **params.extraKwArgs)`
     *
     * \ref UserCallableParams::extraPosArgs holds a \ref ValuesList and \ref UserCallableParams::extraKwArgs a \ref
     * ValuesMap, as for a \ref UserCallable declared with \ref ArgInfo::VarArgs and \ref ArgInfo::VarKwArgs. The
     * default throws Python's `TypeError` ("object is not callable").
     */
    [[nodiscard]] virtual Value Call(const UserCallableParams& params) const;
    //! Whether `iter(x)` works, asked without iterating
    [[nodiscard]] virtual bool IsIterable() const;
    //! The items `iter(x)` gives; the list may be single-pass (no size, no indexer). Empty when \ref IsIterable is false
    [[nodiscard]] virtual std::optional<GenericList> Iterate() const;
    //! `reversed(x)`; empty where `reversed()` raises `TypeError`
    [[nodiscard]] virtual std::optional<GenericList> Reversed() const;
    //! `item in x` (`__contains__`); empty makes the engine iterate, as Python does without `__contains__`
    [[nodiscard]] virtual std::optional<bool> Contains(const Value& item) const;
    //! `len(x)`; empty for an object without a length
    [[nodiscard]] virtual std::optional<size_t> Len() const;
    //! `bool(x)`; the default is Python's without `__bool__`: false only for a length of zero
    [[nodiscard]] virtual bool Truth() const;
    //! `x == other`; empty is `NotImplemented`, and the engine asks the other operand, then compares identities
    [[nodiscard]] virtual std::optional<bool> Equals(const Value& other) const;
    //! `hash(x)`; empty for an unhashable object. The default hashes \ref Identity
    [[nodiscard]] virtual std::optional<size_t> Hash() const;
    //! The object behind this interface: the same for two interfaces of one host object. The default is `this`
    [[nodiscard]] virtual const void* Identity() const;
    //! `isinstance(x, collections.abc.Mapping)`
    [[nodiscard]] virtual bool IsMapping() const;
    /*!
     * \brief `isinstance(x, dict)`, for a \ref IsMapping object
     *
     * Where Jinja2 takes only a `dict` as a mapping and iterates any other one (`urlencode`, which gives the keys of
     * a `Mapping` that is no `dict` as the pairs to unpack). The default is \ref IsMapping: a host mapping reads as a dict
     */
    [[nodiscard]] virtual bool IsDict() const;
    //! `isinstance(x, (list, tuple))`
    [[nodiscard]] virtual bool IsSequence() const;
    /*!
     * \brief Whether the engine iterates this \ref IsSequence object by index
     *
     * True by default: a loop over a sequence with a \ref Len reads \ref Len and \ref ItemAtTo at each step. A sequence whose `iter(x)` does not give its items by index, such as a Python `list` subclass that
     * overrides `__iter__`, answers false, and the engine iterates it through \ref Iterate instead. A loop's
     * `loop.length` is still \ref Len, read when the template first asks for it, and the operations of a list (`+`, `*`,
     * comparisons, `str % x`) still read the items by index, as Python's do.
     */
    [[nodiscard]] virtual bool IteratesByIndex() const;
    //! `isinstance(x, tuple)`, a namedtuple too
    [[nodiscard]] virtual bool IsTuple() const;
    //! `hasattr(x, '__html__')`: the object prints as \ref Html under autoescape and is `escaped`
    [[nodiscard]] virtual bool IsMarkupLike() const;
    //! `x.__html__()`, UTF-8; the default is \ref Str
    [[nodiscard]] virtual std::string Html() const;
    /*!
     * \brief What `Markup.format` makes of the object as a replacement field, as markupsafe's EscapeFormatter does
     *
     * Given the format spec: `x.__html_format__(spec)` when the object has it, else `x.__html__()` (a non-empty spec
     * then fails, as markupsafe's ValueError does), escaped as `markupsafe.escape` does. The result is already
     * escaped and taken as it is. Nullopt, the default, when the object has neither: the engine formats it as it
     * does any other value and escapes that
     */
    [[nodiscard]] virtual std::optional<std::string> HtmlFormat(std::string_view spec) const;
    //! `isinstance(x, numbers.Number)`, for `is number`; false by default
    [[nodiscard]] virtual bool IsNumber() const;
    /*!
     * \brief `int(x)`, for the `int` filter
     *
     * @return An integer value (int64 or big int); nullopt when the object has no integer value (Python's TypeError
     * or ValueError), which is the default, and the filter then asks \ref ToFloat. Any other value means the
     * object has no integer value and the filter takes its default without asking \ref ToFloat
     */
    [[nodiscard]] virtual std::optional<Value> ToInt() const;
    //! `float(x)`, for the `int` and `float` filters; nullopt when the object has no float value, which is the default
    [[nodiscard]] virtual std::optional<Value> ToFloat() const;
    /*!
     * \brief The arithmetic, ordering and unary operators: `__add__`, `__radd__`, `__lt__` and the rest
     *
     * With side \ref HostOperandSide::Left the call is `self op other`; with \ref HostOperandSide::Right it is
     * `other op self`, the reflected method (`__radd__`, `__rsub__`). The engine passes the operator the template
     * wrote, so for a comparison `1 > x` arrives as (Greater, 1, Right): the object maps it to its swapped method,
     * `x.__lt__(1)`, as Python does. A unary operator gets None as `other` and side Left.
     *
     * The result is a value, not a bool: a comparison may give anything (a host object, a string). Nullopt, the
     * default, is `NotImplemented`: the engine asks the other operand when it is a host object too, then raises the
     * TypeError it raises for any unsupported operands. A host object of an arithmetic or ordering template
     * expression is asked only when an operand is one; native numbers, strings and lists never reach it.
     *
     * Notes. `==` and `!=` are \ref Equals, `in` is \ref Contains, `~` is \ref Str. Python skips the reflected method
     * when both operands have one type; the engine cannot see the type, so for two host objects the right one is
     * asked with side Right whenever the left declined. An undefined operand fails before the object is asked. A wide
     * template hands a string operand over as a `std::wstring`. A result may be any value, a host object included; it
     * owns what it keeps. A list or map operand the template made is an owning copy; one that is a render parameter
     * is the caller's own container, valid while the caller keeps it, as for \ref Equals. A \ref IsSequence object is
     * not asked: `+ * < <= > >=` read it as the list it iterates (the bullet list above).
     */
    [[nodiscard]] virtual std::optional<Value> Operate(HostOperator op, const Value& other, HostOperandSide side) const;
    /*!
     * \brief Which container's `repr` the object prints with, for `pprint`
     *
     * Python's `pprint` lays out a list, tuple or dict itself (one item a line past 80 columns, dict keys sorted) when
     * the type kept the `repr` of `list`, `tuple` or `dict`, and prints any other object as its `repr`. The default,
     * \ref HostReprKind::Own, prints `Repr`: an object that hides its items there must answer it. The other answers
     * make `pprint` read the items (\ref Iterate, and \ref GetItem of each key of a dict) and never \ref Repr. One that
     * the object contradicts counts as Own: List needs \ref IsSequence without \ref IsTuple, Tuple needs both, Dict
     * needs \ref IsMapping and \ref IsDict.
     */
    [[nodiscard]] virtual HostReprKind ReprKind() const;
    /*!
     * \brief `x[key] = value`: the write of a block set into an attribute, `{% set x.key %}...{% endset %}`
     *
     * Jinja2 compiles that statement to an item assignment, so it changes the caller's object, past the render that
     * ran it (docs/tasks/0672). The default refuses: a host object is read-only to templates unless it implements this.
     * `{% set x.key = value %}` never comes here: it assigns attributes of `namespace()` only. Under
     * \ref Settings::immutableContainers the engine refuses the write with ErrorCode::SecurityError and does not ask.
     *
     * The method is const as every other: the engine holds the object through a pointer to const. An object that renders
     * on several threads share must do its own locking. `value` is what a call argument is (see above): an owned
     * string for a plain block, anything for one with a filter. An object that keeps it copies it; a template callable is lent for the call and
     * cannot be kept.
     *
     * @param key    The attribute's name, a `std::string`
     * @param value  The rendered block
     * @return false when the object takes no item: the engine reports Python's `TypeError` ("object does not support
     * item assignment"). An object that refuses this key or value throws
     */
    [[nodiscard]] virtual bool SetItem(const Value& key, const Value& value) const;
    /*!
     * \brief The pairs of `x.items()`, when the object's own `items` is not the container's
     *
     * Jinja2's `items`, `dictsort`, `xmlattr`, `tojson`, `pprint` and, for a dict, `urlencode` call `x.items()`, where the
     * engine reads a mapping's entries as the keys \ref Iterate gives, each with \ref GetItem (docs/tasks/0685). A dict
     * subclass that overrides `items` has to say what it gives: return the pairs in order, a key and its value each. The
     * default, nullopt, keeps the engine's reading. Only an object with \ref IsMapping is asked.
     */
    [[nodiscard]] virtual std::optional<std::vector<std::pair<Value, Value>>> Items() const;
    /*!
     * \brief The text of `pprint.pformat` for this object, when its layout is not a list's, a tuple's or a dict's
     *
     * Python's `pprint` has a layout of its own for `UserDict`, `OrderedDict`, `defaultdict`, `Counter`, `ChainMap`, `deque`
     * and others, which \ref ReprKind cannot name (docs/tasks/0686). The engine asks an object that is too wide for its
     * line, the one it counts from `indent` columns in with `allowance` more reserved at the end of the last line; the answer
     * is what `PrettyPrinter(width=width)._format(x, stream, indent, allowance, {}, level)` writes, `level` counting the containers around the object (0 at the top; `UserString` parenthesizes its text
     * at 1), whose first line starts at the
     * current column and whose other lines carry their own `indent` spaces. nullopt, the default, prints \ref Repr.
     */
    [[nodiscard]] virtual std::optional<std::string> PrettyPrint(size_t indent, size_t allowance, size_t width, size_t level) const;
};

/*!
 * \brief A value that carries a host object
 *
 * The value holds a \ref GenericMap whose \ref GenericMap::AsHostObject gives `object` back, and the engine reads it as
 * \ref IHostObject describes. Two values made from one object, and every value the engine hands back for it, compare
 * equal and are `sameas` (\ref IHostObject::Identity).
 *
 * @param object The object; must not be null
 * @return The value
 */
JINJA2CPP_EXPORT Value MakeHostValue(std::shared_ptr<const IHostObject> object);

namespace detail
{
/*!
 * \brief \ref MakeHostValue of an object the library constructs in its own allocation
 *
 * `construct` places the object at `where` (`size` bytes aligned to `align`, not above the default `new` alignment)
 * and returns it; `context` is passed through. The object is destroyed through its virtual destructor and freed
 * with the value's last reference. One allocation holds the object, the engine's bridge and the ownership.
 */
JINJA2CPP_EXPORT Value MakeHostValueInPlace(size_t size, size_t align, const IHostObject* (*construct)(void* where, void* context), void* context);
} // namespace detail

namespace detail
{
// Whether the library can place a `T` in a block of its own (MakeHostValueInPlace)
template<typename T>
constexpr bool HostObjectFitsInPlace = alignof(T) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__ && std::is_base_of_v<IHostObject, T>;

// The `construct` of MakeHostValueInPlace for a `T` made from the arguments `context` (a `Pack`) forwards
template<typename T, typename Pack>
const IHostObject* PlaceHostObject(void* where, void* context)
{
    return std::apply([where](auto&&... a) -> const IHostObject* { return ::new (where) T(std::forward<decltype(a)>(a)...); }, std::move(*static_cast<Pack*>(context)));
}
} // namespace detail

//! \ref MakeHostValue of a new object of type `T`, made from `args`
template<typename T, typename... Args>
Value MakeHostValue(Args&&... args)
{
    if constexpr (detail::HostObjectFitsInPlace<T>)
    {
        auto pack = std::forward_as_tuple(std::forward<Args>(args)...);
        return detail::MakeHostValueInPlace(sizeof(T), alignof(T), &detail::PlaceHostObject<T, decltype(pack)>, &pack);
    }
    else
    {
        return MakeHostValue(std::shared_ptr<const IHostObject>(std::make_shared<const T>(std::forward<Args>(args)...)));
    }
}

template<typename T, typename... Args>
void HostResult::SetHostObject(Args&&... args)
{
    if constexpr (detail::HostObjectFitsInPlace<T>)
    {
        auto pack = std::forward_as_tuple(std::forward<Args>(args)...);
        SetHostObjectInPlace(sizeof(T), alignof(T), &detail::PlaceHostObject<T, decltype(pack)>, &pack);
    }
    else
    {
        SetHostObject(std::shared_ptr<const IHostObject>(std::make_shared<const T>(std::forward<Args>(args)...)));
    }
}

/*!
 * \brief What an undefined value says about the name it was looked up by
 *
 * The fields mirror Jinja2's `Undefined`: `_undefined_name`, `_undefined_obj` (as its type's repr), `_undefined_hint`.
 */
struct UndefinedDescription
{
    //! How the value behaves (Jinja2's `Undefined` class)
    UndefinedPolicy policy{};
    //! The variable or attribute name; for a non-string item key, its repr
    std::string name;
    //! Python's `object_type_repr` of the object the attribute or item is missing from ("dict object"); empty for a
    //! missing variable
    std::string objType;
    //! A string key, reported as a missing attribute rather than a missing item
    bool isAttr = true;
    //! Replaces the message built from the fields above when not empty
    std::string hint;
    //! A sandbox refused the attribute (Jinja2's `unsafe_undefined`): a use that fails reports
    //! ErrorCode::SecurityError instead of ErrorCode::UndefinedError (\ref ISandboxPolicy)
    bool security = false;
};

/*!
 * \brief An undefined value, as a host passes one into a render
 *
 * A filter, global or host object that returns it, or a parameter that holds it, is undefined to the template, with
 * the description's behaviour and error message.
 */
JINJA2CPP_EXPORT Value MakeUndefined(UndefinedDescription description);

/*!
 * \brief The description of an undefined value the engine handed to the host
 *
 * The engine hands undefined values to an \ref IHostObject and to a \ref UserCallable with \ref
 * UserCallable::keepUndefined set; every other callable gets `None` for them.
 *
 * @return The description, or empty for any other value
 */
JINJA2CPP_EXPORT std::optional<UndefinedDescription> UndefinedOf(const Value& value);
} // namespace v2
} // namespace jinja2

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

#endif // JINJA2CPP_HOST_OBJECT_H
