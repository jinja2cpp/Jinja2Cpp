#include "adapters.h"

#include "context.h"
#include "convert.h"
#include "errors.h"

#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <variant>
#include <vector>

namespace jinja2cpp_py
{
namespace
{
// Clears the pending Python error when it is one of `kinds` (Jinja2's "missing" errors) and
// says so; any other error stays pending
template<size_t N>
bool ClearIfMissing(PyObject* const (&kinds)[N])
{
    const bool missing = std::any_of(std::begin(kinds), std::end(kinds), [](PyObject* kind) { return PyErr_ExceptionMatches(kind) != 0; });
    if (missing)
    {
        PyErr_Clear();
    }
    return missing;
}

bool ClearAttributeError()
{
    PyObject* const kinds[] = { PyExc_AttributeError };
    return ClearIfMissing(kinds);
}

// Jinja2's getitem/getattr fall back on AttributeError, LookupError and TypeError
bool ClearItemError()
{
    PyObject* const kinds[] = { PyExc_LookupError, PyExc_TypeError, PyExc_AttributeError };
    return ClearIfMissing(kinds);
}

bool ClearTypeError()
{
    PyObject* const kinds[] = { PyExc_TypeError };
    return ClearIfMissing(kinds);
}

[[noreturn]] void ThrowPending()
{
    // A StopIteration out of a host object's attribute or item in a call the template makes gives undefined
    // (docs/tasks/0479)
    if (PyErr_ExceptionMatches(PyExc_StopIteration))
    {
        throw PyStopIteration(nb::python_error());
    }
    // A TypeError, which pprint's _safe_key falls back on (docs/tasks/0605)
    if (PyErr_ExceptionMatches(PyExc_TypeError))
    {
        throw PyTypeError(nb::python_error());
    }
    throw nb::python_error();
}

nb::object Steal(PyObject* object)
{
    if (!object)
    {
        ThrowPending();
    }
    return nb::steal(object);
}

// The attributes of a builtin type whose instances have no __dict__ (dict, list, tuple): a name
// outside them is no attribute, which spares getattr's AttributeError on every `d.key`
const std::set<std::string, std::less<>>& TypeAttributes(PyObject* type)
{
    static std::set<std::string, std::less<>> dictNames;
    static std::set<std::string, std::less<>> listNames;
    static std::set<std::string, std::less<>> tupleNames;
    auto& names = type == reinterpret_cast<PyObject*>(&PyDict_Type) ? dictNames : type == reinterpret_cast<PyObject*>(&PyList_Type) ? listNames
                                                                                                                                    : tupleNames;
    if (names.empty())
    {
        const auto dir = Steal(PyObject_Dir(type));
        for (auto name : dir)
        {
            names.insert(Utf8(name));
        }
    }
    return names;
}

PyHost::Kind KindOf(PyObject* object)
{
    if (PyDict_CheckExact(object))
    {
        return PyHost::Kind::Dict;
    }
    if (PyList_CheckExact(object))
    {
        return PyHost::Kind::List;
    }
    if (PyTuple_CheckExact(object))
    {
        return PyHost::Kind::Tuple;
    }
    return PyHost::Kind::Other;
}

// A Python key for the engine's key: a str made directly, the rest converted
nb::object KeyToPython(const jinja2::Value& key)
{
    if (const auto* text = key.GetIf<std::string>(); text && !key.IsMarkup())
    {
        return MakeStr(*text);
    }
    return ToPython(key);
}

// A tuple an iterator gave, as the host object MakeHostValue<PyHost> would make of it, in an object the iterator's walk uses
// again for its next tuple once nobody else holds this one (PyIteratorItems). A loop that takes each pair of
// `d.items()` apart, reading it where it is (IHostObject::ItemAtTo), then allocates nothing for it (docs/tasks/0713)
class HeldTuple final : public jinja2::IMapItemAccessor
{
public:
    void Hold(PyObject* tuple) { m_host.emplace(nb::handle(tuple), false); }
    void Release() { m_host.reset(); }

    [[nodiscard]] const jinja2::IHostObject* AsHostObject() const noexcept override { return m_host ? &*m_host : nullptr; }
    [[nodiscard]] size_t GetSize() const override { return m_host ? m_host->Len().value_or(0) : 0; }
    // The object's attributes: a tuple has no item of a str key
    [[nodiscard]] std::optional<jinja2::Value> Find(std::string_view name) const override { return m_host ? m_host->GetAttr(name) : std::nullopt; }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return {}; }
    [[nodiscard]] const void* GetIdentity() const override { return m_host ? m_host->Identity() : this; }
    [[nodiscard]] bool IsEqual(const jinja2::IComparable& other) const override { return this == &other; }

private:
    std::optional<PyHost> m_host;
};

// The items of a Python iterator, read once: every enumerator of the list steps the one iterator, as
// a second loop over a generator in Jinja2 sees what the first left
class PyIteratorItems final : public jinja2::IListItemAccessor
{
public:
    explicit PyIteratorItems(PyRef iterator)
        : m_iterator(std::move(iterator))
    {
    }

    [[nodiscard]] const jinja2::IIndexBasedAccessor* GetIndexer() const override { return nullptr; }
    [[nodiscard]] std::optional<jinja2::ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_iterator); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return std::nullopt; }
    [[nodiscard]] bool IsEqual(const jinja2::IComparable& other) const override { return this == &other; }

private:
    class Enumerator final : public jinja2::IListEnumerator
    {
    public:
        explicit Enumerator(PyRef iterator)
            : m_iterator(std::move(iterator))
        {
        }

        void Reset() override {}
        bool MoveNext() override
        {
            // Let go of first: the iterator of dict.items(), zip or enumerate, too, reuses a tuple nobody else holds
            m_current = PyRef();
            if (m_tuple)
            {
                if (m_tuple.use_count() == 1) // use_count: the fence below makes the check sound (0339), and no weak_ptr is made
                {
                    // Sees what the owners that let go did with it
                    std::atomic_thread_fence(std::memory_order_acquire);
                    m_tuple->Release();
                }
                else
                {
                    // The walk keeps its items (`for pair in d.items()`): from here on each is a value of its own
                    m_tuple.reset();
                    m_keepsItems = true;
                }
            }
            auto item = PyRef::Steal(PyIter_Next(m_iterator.Get()));
            if (!item)
            {
                if (PyErr_Occurred())
                {
                    ThrowPending();
                }
                m_tuple.reset();
                return false;
            }
            if (!m_keepsItems && PyTuple_CheckExact(item.Get()) && PyTuple_Size(item.Get()) == 2)
            {
                if (!m_tuple)
                {
                    m_tuple = std::make_shared<HeldTuple>();
                }
                m_tuple->Hold(item.Get());
                return true;
            }
            m_tuple.reset();
            m_current = std::move(item);
            return true;
        }
        // Converted where it is read: once a step, by the engine's walks
        [[nodiscard]] jinja2::Value GetCurrent() const override
        {
            if (m_tuple)
            {
                return jinja2::Value(jinja2::GenericMap(m_tuple));
            }
            return m_current ? ToEngine(m_current.Handle()) : jinja2::Value();
        }
        [[nodiscard]] jinja2::ListEnumeratorPtr Clone() const override
        {
            auto clone = MakeEnumerator<Enumerator>(m_iterator);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): the enumerator was made as an Enumerator just above
            auto& copy = static_cast<Enumerator&>(*clone);
            copy.m_tuple = m_tuple;
            copy.m_current = m_current;
            copy.m_keepsItems = m_keepsItems;
            return clone;
        }
        jinja2::ListEnumeratorPtr Move() override
        {
            auto moved = MakeEnumerator<Enumerator>(std::move(m_iterator));
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): the enumerator was made as an Enumerator just above
            auto& target = static_cast<Enumerator&>(*moved);
            target.m_tuple = std::move(m_tuple);
            target.m_current = std::move(m_current);
            target.m_keepsItems = m_keepsItems;
            return moved;
        }
        [[nodiscard]] bool IsEqual(const jinja2::IComparable& other) const override { return this == &other; }

    private:
        PyRef m_iterator;
        // The item of the last step, null before the first and after the last: a pair in `m_tuple` while the engine lets
        // go of each before the next, any other item in `m_current`
        std::shared_ptr<HeldTuple> m_tuple;
        PyRef m_current;
        bool m_keepsItems = false;
    };

    PyRef m_iterator;
};

jinja2::GenericList IteratorList(nb::object iterator)
{
    return jinja2::GenericList(std::make_shared<const PyIteratorItems>(PyRef::Steal(iterator.release().ptr())));
}

// Python's `object[key]` with Jinja2's missing errors cleared; null for a missing item
nb::object ItemOf(PyObject* object, PyHost::Kind kind, PyObject* key)
{
    if (kind == PyHost::Kind::Dict)
    {
        // Borrowed; no KeyError made for a missing key
        PyObject* item = PyDict_GetItemWithError(object, key);
        if (item)
        {
            return nb::borrow(item);
        }
        if (!PyErr_Occurred() || ClearItemError())
        {
            return {};
        }
        ThrowPending();
    }
    PyObject* item = PyObject_GetItem(object, key);
    if (!item)
    {
        if (ClearItemError())
        {
            return {};
        }
        ThrowPending();
    }
    return nb::steal(item);
}
} // namespace

PyHost::PyHost(nb::handle object, bool borrowed)
    : m_object(object.ptr())
    , m_borrowed(borrowed)
    , m_kind(KindOf(object.ptr()))
{
    if (!m_borrowed)
    {
        Py_INCREF(m_object);
    }
}

PyHost::~PyHost()
{
    if (!m_borrowed)
    {
        PyRef::Release(m_object);
    }
}

const char* PyHost::TypeName() const
{
    if (m_typeName.empty())
    {
        auto* type = reinterpret_cast<PyObject*>(Py_TYPE(m_object));
        m_typeName = Utf8(Steal(PyObject_GetAttrString(type, "__name__")));
    }
    return m_typeName.c_str();
}

std::string PyHost::Str() const
{
    return Utf8(Steal(PyObject_Str(m_object)));
}

std::string PyHost::Repr() const
{
    return Utf8(Steal(PyObject_Repr(m_object)));
}

// pprint dispatches on `type(x).__repr__`, compared by identity
jinja2::HostReprKind PyHost::ReprKind() const
{
    switch (m_kind)
    {
    case Kind::Dict:
        return jinja2::HostReprKind::Dict;
    case Kind::List:
        return jinja2::HostReprKind::List;
    case Kind::Tuple:
        return jinja2::HostReprKind::Tuple;
    case Kind::Other:
        break;
    }
    PyTypeObject* base = nullptr;
    auto kind = jinja2::HostReprKind::Own;
    if (PyList_Check(m_object))
    {
        base = &PyList_Type;
        kind = jinja2::HostReprKind::List;
    }
    else if (PyTuple_Check(m_object))
    {
        base = &PyTuple_Type;
        kind = jinja2::HostReprKind::Tuple;
    }
    else if (PyDict_Check(m_object))
    {
        base = &PyDict_Type;
        kind = jinja2::HostReprKind::Dict;
    }
    else
    {
        return kind;
    }
    const auto own = Steal(PyObject_GetAttrString(reinterpret_cast<PyObject*>(Py_TYPE(m_object)), "__repr__"));
    const auto builtin = Steal(PyObject_GetAttrString(reinterpret_cast<PyObject*>(base), "__repr__"));
    return own.is(builtin) ? kind : jinja2::HostReprKind::Own;
}

// `x[key] = value`, whose TypeError for an object without items is Python's own
bool PyHost::SetItem(const jinja2::Value& key, const jinja2::Value& value) const
{
    const auto pyKey = KeyToPython(key);
    const auto pyValue = ToPython(value);
    if (PyObject_SetItem(m_object, pyKey.ptr(), pyValue.ptr()) != 0)
    {
        ThrowPending();
    }
    return true;
}

namespace
{
// How PyHost::Items reads a mapping: 0 the engine's way, over the keys of iter(x) and x[key], 1 through x.items(), 2
// from the dict itself
int ReadsOwnItems(PyObject* object)
{
    auto* const type = reinterpret_cast<PyObject*>(Py_TYPE(object));
    const auto own = Steal(PyObject_GetAttrString(type, "items"));
    if (!own.is(Names().dictItems) && !own.is(Names().mappingItems))
    {
        return 1;
    }
    // `x.items = ...` set on the object itself
    const auto attributes = nb::steal(PyObject_GetAttrString(object, "__dict__"));
    if (!attributes && !ClearAttributeError())
    {
        ThrowPending();
    }
    if (attributes && PyDict_Check(attributes.ptr()) && PyDict_GetItemString(attributes.ptr(), "items"))
    {
        return 1;
    }
    if (!own.is(Names().dictItems) || !PyDict_Check(object))
    {
        return 0;
    }
    const auto getItem = Steal(PyObject_GetAttrString(type, "__getitem__"));
    const auto iter = Steal(PyObject_GetAttrString(type, "__iter__"));
    return getItem.is(Names().dictGetItem) && iter.is(Names().dictIter) ? 0 : 2;
}
} // namespace

namespace
{
// Whether the engine makes its value of `object` without running Python code of the object's
bool ConvertsInPlace(PyObject* object)
{
    return PyUnicode_CheckExact(object) || PyLong_CheckExact(object) || object == Py_None || PyFloat_CheckExact(object) || PyBool_Check(object) || KindOf(object) != PyHost::Kind::Other;
}

// The pairs of an exact dict, read in one pass rather than its keys and then each key's value (docs/tasks/0722). A key or
// value whose conversion can run Python, which could change the dict, is held and converted after the pass
std::vector<std::pair<jinja2::Value, jinja2::Value>> DictPairs(PyObject* dict)
{
    const auto size = static_cast<size_t>(PyDict_Size(dict));
    CheckSequenceSize(size);
    std::vector<std::pair<jinja2::Value, jinja2::Value>> pairs;
    pairs.reserve(size);
    std::vector<std::pair<jinja2::Value*, PyRef>> held;
    PyObject* key = nullptr;
    PyObject* value = nullptr;
    Py_ssize_t pos = 0;
    while (pairs.size() < size && PyDict_Next(dict, &pos, &key, &value))
    {
        auto& pair = pairs.emplace_back();
        const auto read = [&held](PyObject* object, jinja2::Value& target) {
            if (ConvertsInPlace(object))
            {
                target = ToEngine(object);
            }
            else
            {
                held.emplace_back(&target, PyRef::Borrow(object));
            }
        };
        read(key, pair.first);
        read(value, pair.second);
    }
    for (const auto& [target, object] : held)
    {
        *target = ToEngine(object.Handle());
    }
    return pairs;
}
} // namespace

// `x.items()` of a mapping (docs/tasks/0685, 0707): what Jinja2's dictsort, xmlattr, items, tojson, pprint and urlencode
// read, where the engine would take the keys of iter(x) and x[key]
std::optional<std::vector<std::pair<jinja2::Value, jinja2::Value>>> PyHost::Items() const
{
    if (m_kind == Kind::Dict)
    {
        return DictPairs(m_object);
    }
    if (m_kind != Kind::Other || !IsMapping())
    {
        return std::nullopt;
    }
    if (m_ownItems < 0)
    {
        m_ownItems = static_cast<signed char>(ReadsOwnItems(m_object));
    }
    if (m_ownItems == 0)
    {
        return std::nullopt;
    }
    // dict.items() reads the dict itself, past a subclass's __getitem__ and __iter__
    const auto items = m_ownItems == 1 ? Steal(PyObject_CallMethod(m_object, "items", nullptr)) : Steal(PyDict_Items(m_object));
    const auto iterator = Steal(PyObject_GetIter(items.ptr()));
    std::vector<std::pair<jinja2::Value, jinja2::Value>> pairs;
    while (const auto item = nb::steal(PyIter_Next(iterator.ptr())))
    {
        CheckSequenceSize(pairs.size() + 1);
        // `for k, v in value.items()` unpacks any iterable of two
        const auto pair = Steal(PySequence_Tuple(item.ptr()));
        if (PyTuple_Size(pair.ptr()) != 2)
        {
            PyErr_SetString(PyExc_ValueError, "items() must give pairs");
            ThrowPending();
        }
        pairs.emplace_back(ToEngine(nb::borrow(PyTuple_GetItem(pair.ptr(), 0))), ToEngine(nb::borrow(PyTuple_GetItem(pair.ptr(), 1))));
    }
    if (PyErr_Occurred())
    {
        ThrowPending();
    }
    return pairs;
}

// The layout pprint gives the types it has one for (docs/tasks/0686): its own PrettyPrinter, at the column the engine
// reached, so the result is what pformat writes there. As pprint does, by the type's __repr__ (docs/tasks/0708): a
// subclass that keeps it is laid out as its base, one that replaces it prints its repr
std::optional<std::string> PyHost::PrettyPrint(size_t indent, size_t allowance, size_t width, size_t level) const
{
    if (m_kind != Kind::Other)
    {
        return std::nullopt;
    }
    const auto repr = Steal(PyObject_GetAttrString(reinterpret_cast<PyObject*>(Py_TYPE(m_object)), "__repr__"));
    const int known = PySet_Contains(Names().layoutReprs.ptr(), repr.ptr());
    if (known < 0)
    {
        ThrowPending();
    }
    if (known == 0)
    {
        return std::nullopt;
    }
    const auto printer = Steal(PyObject_CallFunction(Names().prettyPrinterType.ptr(), "ii", 1, static_cast<int>(width)));
    const auto stream = Steal(PyObject_CallObject(Names().ioStringType.ptr(), nullptr));
    const auto context = Steal(PyDict_New());
    Steal(PyObject_CallMethod(printer.ptr(), "_format", "OOnnOn", m_object, stream.ptr(), static_cast<Py_ssize_t>(indent), static_cast<Py_ssize_t>(allowance), context.ptr(), static_cast<Py_ssize_t>(level)));
    return Utf8(Steal(PyObject_CallMethod(stream.ptr(), "getvalue", nullptr)));
}

nb::object PyHost::Attribute(std::string_view name) const
{
    if (m_kind != Kind::Other)
    {
        const auto& names = TypeAttributes(reinterpret_cast<PyObject*>(Py_TYPE(m_object)));
        if (names.find(name) == names.end())
        {
            return {};
        }
    }
    const auto pyName = MakeStr(name);
    PyObject* attr = PyObject_GetAttr(m_object, pyName.ptr());
    if (!attr)
    {
        if (ClearAttributeError())
        {
            return {};
        }
        ThrowPending();
    }
    auto value = nb::steal(attr);
    if (const auto* render = CurrentRender(); render && render->sandbox)
    {
        // The one checkpoint of the sandbox (0248 D8): every attribute a template reads of a Python
        // object, whatever syntax reads it (x.a, x[a], |attr, attribute=, a str.format field), comes
        // here. The environment's _sandbox_attribute asks is_safe_attribute and gives the value, a
        // wrapped str.format, or the unsafe undefined
        return Steal(PyObject_CallMethod(render->sandbox, "_sandbox_attribute", "OOO", m_object, pyName.ptr(), value.ptr()));
    }
    return value;
}

std::optional<jinja2::Value> PyHost::GetAttr(std::string_view name) const
{
    const auto value = Attribute(name);
    if (!value.is_valid())
    {
        return std::nullopt;
    }
    return ToEngine(value);
}

bool PyHost::GetAttrTo(std::string_view name, jinja2::HostResult& out) const
{
    const auto value = Attribute(name);
    if (!value.is_valid())
    {
        return false;
    }
    WriteToEngine(value, out);
    return true;
}

nb::object PyHost::ItemOfName(std::string_view key) const
{
    const auto pyKey = MakeStr(key);
    return ItemOf(m_object, m_kind, pyKey.ptr());
}

std::optional<jinja2::Value> PyHost::GetItem(const jinja2::Value& key) const
{
    const auto pyKey = KeyToPython(key);
    const auto item = ItemOf(m_object, m_kind, pyKey.ptr());
    if (!item.is_valid())
    {
        return std::nullopt;
    }
    return ToEngine(item);
}

bool PyHost::GetItemTo(std::string_view key, jinja2::HostResult& out) const
{
    const auto item = ItemOfName(key);
    if (!item.is_valid())
    {
        return false;
    }
    WriteToEngine(item, out);
    return true;
}

bool PyHost::ItemAtTo(size_t index, jinja2::HostResult& out) const
{
    const auto at = static_cast<Py_ssize_t>(index);
    PyObject* item = nullptr;
    if (m_kind == Kind::List)
    {
        item = PyList_GetItem(m_object, at);
    }
    else if (m_kind == Kind::Tuple)
    {
        item = PyTuple_GetItem(m_object, at);
    }
    else
    {
        // A list or tuple subclass: its own __getitem__
        PyObject* owned = PySequence_GetItem(m_object, at);
        if (!owned)
        {
            if (PyErr_ExceptionMatches(PyExc_IndexError))
            {
                PyErr_Clear();
                return false;
            }
            ThrowPending();
        }
        WriteToEngine(nb::steal(owned), out);
        return true;
    }
    if (!item)
    {
        // An index past the end the template shortened the list to
        PyErr_Clear();
        return false;
    }
    if (PyUnicode_CheckExact(item))
    {
        // The most common item, whose conversion runs no Python
        out.SetString(Utf8View(item));
        return true;
    }
    // A borrowed item: held while it is converted, which can run Python that drops it from the list
    WriteToEngine(nb::borrow(item), out);
    return true;
}

namespace
{
// An item the caller holds a reference to: the most common, a str, runs no Python and needs none
void WriteItem(PyObject* item, jinja2::HostResult& out)
{
    if (PyUnicode_CheckExact(item))
    {
        out.SetString(Utf8View(item));
        return;
    }
    WriteToEngine(item, out);
}
} // namespace

// The pair of a list of pairs, read where it is (docs/tasks/0722). A subclass, whose iteration is its own, and an item that
// is no list or tuple of two are the engine's to unpack
bool PyHost::PairAtTo(size_t index, jinja2::HostResult& first, jinja2::HostResult& second) const
{
    const auto at = static_cast<Py_ssize_t>(index);
    PyObject* const pair = m_kind == Kind::List ? PyList_GetItem(m_object, at) : m_kind == Kind::Tuple ? PyTuple_GetItem(m_object, at)
                                                                                                       : nullptr;
    if (!pair)
    {
        // An index past the end is ItemAtTo's to answer
        PyErr_Clear();
        return false;
    }
    PyObject* left = nullptr;
    PyObject* right = nullptr;
    if (PyTuple_CheckExact(pair) && PyTuple_Size(pair) == 2)
    {
        left = PyTuple_GetItem(pair, 0);
        right = PyTuple_GetItem(pair, 1);
    }
    else if (PyList_CheckExact(pair) && PyList_Size(pair) == 2)
    {
        left = PyList_GetItem(pair, 0);
        right = PyList_GetItem(pair, 1);
    }
    else
    {
        return false;
    }
    if (PyUnicode_CheckExact(left) && PyUnicode_CheckExact(right))
    {
        // Their conversion runs no Python, which could drop them from the pair
        first.SetString(Utf8View(left));
        second.SetString(Utf8View(right));
        return true;
    }
    const auto heldLeft = nb::borrow(left);
    const auto heldRight = nb::borrow(right);
    WriteItem(left, first);
    WriteItem(right, second);
    return true;
}

std::optional<jinja2::Value> PyHost::GetSlice(const jinja2::Value& start, const jinja2::Value& stop, const jinja2::Value& step) const
{
    if (m_kind == Kind::Other && !PySequence_Check(m_object) && !PyMapping_Check(m_object))
    {
        return std::nullopt;
    }
    // The engine passes None for an omitted bound; an undefined one stays an Undefined, which has no
    // __index__, so Python's slice raises TypeError as in Jinja2 (`l[missing:]`)
    const auto slice = Steal(PySlice_New(ToPython(start).ptr(), ToPython(stop).ptr(), ToPython(step).ptr()));
    return ToEngine(Steal(PyObject_GetItem(m_object, slice.ptr())));
}

bool PyHost::IsCallable() const
{
    return m_kind == Kind::Other && PyCallable_Check(m_object) != 0;
}

jinja2::Value PyHost::Call(const jinja2::UserCallableParams& params) const
{
    if (const auto* render = CurrentRender(); render && render->sandbox)
    {
        // SandboxedEnvironment.call: is_safe_callable, else a SecurityError
        const auto safe = Steal(PyObject_CallMethod(render->sandbox, "_sandbox_check_call", "O", m_object));
        (void)safe;
    }
    try
    {
        return CallPython(m_object, params);
    }
    catch (nb::python_error& error)
    {
        if (!error.matches(PyExc_StopIteration))
        {
            throw;
        }
    }
    // Jinja2's Context.call: a call that raises StopIteration gives the environment's undefined value
    const auto* render = CurrentRender();
    const nb::handle type = render && render->undefinedClass ? nb::handle(render->undefinedClass) : nb::handle(Names().undefinedType);
    return ToEngine(Steal(PyObject_CallFunction(type.ptr(), "s", "value was undefined because a callable raised a StopIteration exception")));
}

bool PyHost::IsIterable() const
{
    if (m_kind != Kind::Other)
    {
        return true;
    }
    // iter(x) works: a fresh iterator of a container, or the iterator itself, is not read
    PyObject* iterator = PyObject_GetIter(m_object);
    if (!iterator)
    {
        if (ClearTypeError())
        {
            return false;
        }
        ThrowPending();
    }
    Py_DECREF(iterator);
    return true;
}

std::optional<jinja2::GenericList> PyHost::Iterate() const
{
    // An exact list or tuple is read by index (Len and ItemAtTo); the rest, a subclass and a dict's keys, through iter()
    PyObject* iterator = PyObject_GetIter(m_object);
    if (!iterator)
    {
        if (ClearTypeError())
        {
            return std::nullopt;
        }
        ThrowPending();
    }
    return IteratorList(nb::steal(iterator));
}

std::optional<jinja2::GenericList> PyHost::Reversed() const
{
    PyObject* reversed = PyObject_CallFunctionObjArgs(Names().reversed.ptr(), m_object, nullptr);
    if (!reversed)
    {
        if (ClearTypeError())
        {
            return std::nullopt;
        }
        ThrowPending();
    }
    return IteratorList(nb::steal(reversed));
}

std::optional<bool> PyHost::Contains(const jinja2::Value& item) const
{
    const auto pyItem = KeyToPython(item);
    const int result = PySequence_Contains(m_object, pyItem.ptr());
    if (result < 0)
    {
        ThrowPending();
    }
    return result != 0;
}

std::optional<size_t> PyHost::Len() const
{
    if (m_kind == Kind::List)
    {
        return static_cast<size_t>(PyList_Size(m_object));
    }
    if (m_kind == Kind::Tuple)
    {
        return static_cast<size_t>(PyTuple_Size(m_object));
    }
    const Py_ssize_t size = PyObject_Size(m_object);
    if (size < 0)
    {
        if (ClearTypeError())
        {
            return std::nullopt;
        }
        ThrowPending();
    }
    return static_cast<size_t>(size);
}

bool PyHost::Truth() const
{
    const int result = PyObject_IsTrue(m_object);
    if (result < 0)
    {
        ThrowPending();
    }
    return result != 0;
}

std::optional<bool> PyHost::Equals(const jinja2::Value& other) const
{
    const auto pyOther = ToPython(other);
    // Python's ==: reflected operands and the identity fallback included
    const auto result = Steal(PyObject_RichCompare(m_object, pyOther.ptr(), Py_EQ));
    const int truth = PyObject_IsTrue(result.ptr());
    if (truth < 0)
    {
        ThrowPending();
    }
    return truth != 0;
}

std::optional<size_t> PyHost::Hash() const
{
    const Py_hash_t hash = PyObject_Hash(m_object);
    if (hash == -1 && PyErr_Occurred())
    {
        if (ClearTypeError())
        {
            return std::nullopt;
        }
        ThrowPending();
    }
    return static_cast<size_t>(hash);
}

bool PyHost::IsMapping() const
{
    if (m_mapping < 0)
    {
        int mapping = m_kind == Kind::Dict ? 1 : 0;
        if (m_kind == Kind::Other)
        {
            mapping = PyObject_IsInstance(m_object, Names().mappingType.ptr());
            if (mapping < 0)
            {
                ThrowPending();
            }
        }
        m_mapping = mapping != 0 ? 1 : 0;
    }
    return m_mapping != 0;
}

bool PyHost::IsDict() const
{
    return m_kind == Kind::Dict || PyDict_Check(m_object);
}

bool PyHost::IsSequence() const
{
    return m_kind == Kind::List || m_kind == Kind::Tuple || PyList_Check(m_object) || PyTuple_Check(m_object);
}

// Only an exact list or tuple is read by index. A subclass is iterated through iter(), as Python iterates it: its own
// __iter__ when it overrides it, else the base type's iterator, which reads the items without the subclass's
// __getitem__
bool PyHost::IteratesByIndex() const
{
    return m_kind == Kind::List || m_kind == Kind::Tuple;
}

bool PyHost::IsTuple() const
{
    return m_kind == Kind::Tuple || PyTuple_Check(m_object);
}

namespace
{
// Python's hasattr(): only an AttributeError says no, any other exception of the lookup is the template's
// (PyObject_HasAttrString would swallow it, a KeyboardInterrupt included)
bool HasAttribute(PyObject* object, const char* name)
{
    PyObject* const attribute = PyObject_GetAttrString(object, name);
    if (!attribute)
    {
        if (ClearAttributeError())
        {
            return false;
        }
        ThrowPending();
    }
    Py_DECREF(attribute);
    return true;
}
} // namespace

bool PyHost::IsMarkupLike() const
{
    if (m_markupLike < 0)
    {
        m_markupLike = m_kind == Kind::Other && HasAttribute(m_object, "__html__") ? 1 : 0;
    }
    return m_markupLike != 0;
}

std::string PyHost::Html() const
{
    return Utf8(Steal(PyObject_CallMethod(m_object, "__html__", nullptr)));
}

std::optional<std::string> PyHost::HtmlFormat(std::string_view spec) const
{
    if (m_kind != Kind::Other)
    {
        return std::nullopt;
    }
    if (!HasAttribute(m_object, "__html_format__") && !IsMarkupLike())
    {
        return std::nullopt;
    }
    // markupsafe's own formatter, so that its order (__html_format__, then __html__ without a spec) and its errors are
    // the ones Markup.format has
    static PyObject* const formatter = [] {
        const auto markupsafe = nb::module_::import_("markupsafe");
        return markupsafe.attr("EscapeFormatter")(markupsafe.attr("escape")).release().ptr();
    }();
    const auto text = Steal(PyUnicode_FromStringAndSize(spec.data(), static_cast<Py_ssize_t>(spec.size())));
    return Utf8(Steal(PyObject_CallMethod(formatter, "format_field", "OO", m_object, text.ptr())));
}

bool PyHost::IsNumber() const
{
    if (m_kind != Kind::Other)
    {
        return false;
    }
    const int number = PyObject_IsInstance(m_object, Names().numberType.ptr());
    if (number < 0)
    {
        ThrowPending();
    }
    return number != 0;
}

// int(x) and float(x) as Jinja2's do_int and do_float call them: a TypeError or ValueError is no value, any other
// exception is the template's. ToInt is the whole of do_int: int(x), then int(float(x)), where an OverflowError is
// also no value; an empty value tells the engine there is none, so it does not ask ToFloat again
std::optional<jinja2::Value> PyHost::ToInt() const
{
    if (m_kind != Kind::Other)
    {
        return std::nullopt;
    }
    const auto clearIf = [](bool overflowToo) {
        if (PyErr_ExceptionMatches(PyExc_TypeError) || PyErr_ExceptionMatches(PyExc_ValueError) || (overflowToo && PyErr_ExceptionMatches(PyExc_OverflowError)))
        {
            PyErr_Clear();
            return;
        }
        ThrowPending();
    };
    if (PyObject* const number = PyNumber_Long(m_object))
    {
        return ToEngine(nb::steal(number));
    }
    clearIf(false);
    PyObject* const asFloat = PyNumber_Float(m_object);
    if (!asFloat)
    {
        clearIf(true);
        return jinja2::Value();
    }
    PyObject* const number = PyNumber_Long(asFloat);
    Py_DECREF(asFloat);
    if (!number)
    {
        clearIf(true);
        return jinja2::Value();
    }
    return ToEngine(nb::steal(number));
}

std::optional<jinja2::Value> PyHost::ToFloat() const
{
    if (m_kind != Kind::Other)
    {
        return std::nullopt;
    }
    PyObject* const number = PyNumber_Float(m_object);
    if (!number)
    {
        if (PyErr_ExceptionMatches(PyExc_TypeError) || PyErr_ExceptionMatches(PyExc_ValueError))
        {
            PyErr_Clear();
            return std::nullopt;
        }
        ThrowPending();
    }
    return ToEngine(nb::steal(number));
}

namespace
{
// A sequence repeated by a count the way `bytes * n`, `bytearray * n`, `array * n` and `deque * n` repeat (Py_sq_repeat) is
// built by Python before the engine sees it: the length it would have counts against the sequence cap first

// len(x) of an object whose type has a length, nullopt for one without; an error __len__ raises propagates, so a
// guard never lets an operation through unchecked
std::optional<unsigned long long> LengthOf(PyObject* object)
{
    PyTypeObject* const type = Py_TYPE(object);
    if (!PyType_GetSlot(type, Py_sq_length) && !PyType_GetSlot(type, Py_mp_length))
    {
        return std::nullopt;
    }
    const Py_ssize_t length = PyObject_Size(object);
    if (length < 0)
    {
        ThrowPending();
    }
    return static_cast<unsigned long long>(length);
}

// The length a guard counts: the larger of len(x) and the length that the type providing the operation reads. A
// subclass of bytes, bytearray, array or deque that overrides __len__ still repeats and concatenates its storage (the
// inherited slot reads it), so the length slot of the furthest base that shares the operation's slot counts as well
std::optional<unsigned long long> GuardLength(PyObject* object, int operationSlot)
{
    auto length = LengthOf(object);
    PyTypeObject* const type = Py_TYPE(object);
    const void* const operation = PyType_GetSlot(type, operationSlot);
    PyTypeObject* provider = type;
    while (auto* base = static_cast<PyTypeObject*>(PyType_GetSlot(provider, Py_tp_base)))
    {
        if (PyType_GetSlot(base, operationSlot) != operation)
        {
            break;
        }
        provider = base;
    }
    if (provider == type)
    {
        return length;
    }
    auto* storageLength = reinterpret_cast<lenfunc>(PyType_GetSlot(provider, Py_sq_length));
    if (!storageLength)
    {
        storageLength = reinterpret_cast<lenfunc>(PyType_GetSlot(provider, Py_mp_length));
    }
    if (!storageLength)
    {
        return length;
    }
    const Py_ssize_t storage = storageLength(object);
    if (storage < 0)
    {
        ThrowPending();
    }
    const auto counted = static_cast<unsigned long long>(storage);
    return length && *length > counted ? *length : counted;
}

// The bytes a buffer holds (bytes, bytearray, memoryview, array, mmap): what a bytes or bytearray concatenation or
// a `%s`/`%b` conversion copies, whatever its length in items. nullopt for an object without a buffer
std::optional<unsigned long long> BufferBytes(PyObject* object)
{
    if (!PyObject_CheckBuffer(object))
    {
        return std::nullopt;
    }
    Py_buffer view{};
    if (PyObject_GetBuffer(object, &view, PyBUF_RECORDS_RO) < 0)
    {
        // A buffer it cannot export is Python's to report; anything else (KeyboardInterrupt) propagates
        if (!PyErr_ExceptionMatches(PyExc_TypeError) && !PyErr_ExceptionMatches(PyExc_ValueError) && !PyErr_ExceptionMatches(PyExc_BufferError))
        {
            ThrowPending();
        }
        PyErr_Clear();
        return std::nullopt;
    }
    const auto bytes = static_cast<unsigned long long>(view.len < 0 ? 0 : view.len);
    PyBuffer_Release(&view);
    return bytes;
}

// An upper bound of repr(bytes) without building it: b'' around the bytes, two characters for a backslash, a quote
// and \t \n \r, four for any other byte outside the printable ASCII range
unsigned long long ReprBound(PyObject* byteString)
{
    Py_buffer view{};
    if (PyObject_GetBuffer(byteString, &view, PyBUF_SIMPLE) < 0)
    {
        ThrowPending();
    }
    const auto* bytes = static_cast<const unsigned char*>(view.buf);
    unsigned long long length = 3;
    for (Py_ssize_t idx = 0; idx < view.len; ++idx)
    {
        const unsigned char byte = bytes[idx];
        if (byte == '\\' || byte == '\'' || byte == '"' || byte == '\t' || byte == '\n' || byte == '\r')
        {
            length += 2;
        }
        else
        {
            length += byte >= 32 && byte < 127 ? 1 : 4;
        }
    }
    PyBuffer_Release(&view);
    return length;
}

bool IsByteString(PyObject* object)
{
    return PyBytes_Check(object) || PyByteArray_Check(object);
}

// A deque with a maxlen keeps at most that many items of a repeat or a concatenation: the bound of its result
unsigned long long BoundByMaxlen(PyObject* sequence, unsigned long long length)
{
    const int isDeque = PyObject_IsInstance(sequence, Names().dequeType.ptr());
    if (isDeque < 0)
    {
        ThrowPending();
    }
    if (isDeque == 0)
    {
        return length;
    }
    // deque's own descriptor: a subclass cannot make the bound larger than the storage keeps
    const auto descriptor = Steal(PyObject_GetAttrString(Names().dequeType.ptr(), "maxlen"));
    const auto maxlen = Steal(PyObject_CallMethod(descriptor.ptr(), "__get__", "O", sequence));
    if (maxlen.ptr() == Py_None)
    {
        return length;
    }
    const Py_ssize_t most = PyLong_AsSsize_t(maxlen.ptr());
    if (most == -1 && PyErr_Occurred())
    {
        ThrowPending();
    }
    const auto kept = static_cast<unsigned long long>(most < 0 ? 0 : most);
    return length < kept ? length : kept;
}

// sequence * count of a type that repeats (bytes, bytearray, array, deque): the result's length against the cap,
// before Python allocates it
void CheckRepeatSize(PyObject* sequence, PyObject* count)
{
    if (!PyType_GetSlot(Py_TYPE(sequence), Py_sq_repeat) || !PyIndex_Check(count))
    {
        return;
    }
    const auto length = GuardLength(sequence, Py_sq_repeat);
    if (!length || *length == 0)
    {
        return;
    }
    // Clamps an int too large for Py_ssize_t instead of raising
    const Py_ssize_t times = PyNumber_AsSsize_t(count, nullptr);
    if (times == -1 && PyErr_Occurred())
    {
        // A count that is no index (numpy's ndarray has __index__ but refuses it) makes this no repeat: Python decides.
        // Any other error (an __index__ that raises) propagates
        if (!PyErr_ExceptionMatches(PyExc_TypeError))
        {
            ThrowPending();
        }
        PyErr_Clear();
        return;
    }
    if (times <= 0)
    {
        return;
    }
    const auto repeats = static_cast<unsigned long long>(times);
    constexpr unsigned long long most = ~0ULL;
    CheckSequenceSize(BoundByMaxlen(sequence, *length > most / repeats ? most : *length * repeats));
}

// left + right of a type that concatenates (bytes, bytearray, array, deque): the sum of the lengths against the cap,
// so a template loop that doubles a value stops at the cap as a str or list does. Python concatenates by the left
// operand's slot only (`n * b` repeats by either), and a left deque's maxlen bounds the result
void CheckConcatSize(PyObject* left, PyObject* right)
{
    if (!PyType_GetSlot(Py_TYPE(left), Py_sq_concat))
    {
        return;
    }
    const auto leftLength = GuardLength(left, Py_sq_concat);
    auto rightLength = GuardLength(right, Py_sq_concat);
    // bytes + memoryview copies the view's bytes, not its items
    if (IsByteString(left))
    {
        if (const auto bytes = BufferBytes(right); bytes && (!rightLength || *bytes > *rightLength))
        {
            rightLength = bytes;
        }
    }
    if (leftLength && rightLength)
    {
        CheckSequenceSize(BoundByMaxlen(left, *leftLength + *rightLength));
    }
}

// The padding a printf-style bytes format adds: a width, written in the format or taken by `*` from the arguments,
// makes a conversion that long, and a precision does for a number (`%.*d` pads zeros; a string conversion truncates).
// `b'%*s' % (10**9, b'x')` would build it before the engine sees it, so the sum counts against the cap first, with
// the format's own text and the bytes a `%s`, `%b`, `%r` or `%a` copies from a buffer (a loop of `fmt % (v, v)` doubles
// v). Another value's own conversion (`__bytes__`, a repr) is its own cost. A str format is the engine's own
// (PercentFormat); a format Python rejects is left to Python's own error
void CheckFormatSize(PyObject* format, PyObject* args) // NOLINT(readability-function-cognitive-complexity): score 132, kept whole (task 0602)
{
    const char* text = nullptr;
    Py_ssize_t size = 0;
    if (PyBytes_Check(format))
    {
        char* bytes = nullptr;
        if (PyBytes_AsStringAndSize(format, &bytes, &size) < 0)
        {
            ThrowPending();
        }
        text = bytes;
    }
    else if (PyByteArray_Check(format))
    {
        text = PyByteArray_AsString(format);
        size = PyByteArray_Size(format);
    }
    else
    {
        return;
    }
    const bool tuple = PyTuple_Check(args) != 0;
    const Py_ssize_t argCount = tuple ? PyTuple_Size(args) : 1;
    Py_ssize_t argIndex = 0;
    constexpr unsigned long long most = ~0ULL >> 2;
    auto total = static_cast<unsigned long long>(size);
    const auto add = [&](unsigned long long count) { total = total > most - count ? most : total + count; };
    // A star takes the next argument: an int, or Python raises
    const auto star = [&](bool width) -> unsigned long long {
        if (argIndex >= argCount)
        {
            return 0;
        }
        PyObject* const item = tuple ? PyTuple_GetItem(args, argIndex) : args;
        ++argIndex;
        if (!item || !PyLong_Check(item))
        {
            PyErr_Clear();
            return 0;
        }
        int overflow = 0;
        const long long value = PyLong_AsLongLongAndOverflow(item, &overflow);
        if (overflow != 0)
        {
            return overflow < 0 && !width ? 0 : most;
        }
        if (value == -1 && PyErr_Occurred())
        {
            ThrowPending();
        }
        if (value < 0)
        {
            // A negative width left-justifies to its magnitude
            return width ? static_cast<unsigned long long>(-(value + 1)) + 1 : 0;
        }
        return static_cast<unsigned long long>(value);
    };
    const auto digits = [&](Py_ssize_t& pos) {
        unsigned long long value = 0;
        while (pos < size && text[pos] >= '0' && text[pos] <= '9')
        {
            value = value > most / 10 ? most : (value * 10) + static_cast<unsigned long long>(text[pos] - '0');
            ++pos;
        }
        return value;
    };
    for (Py_ssize_t pos = 0; pos < size; ++pos)
    {
        if (text[pos] != '%')
        {
            continue;
        }
        ++pos;
        if (pos < size && text[pos] == '%')
        {
            continue;
        }
        // A mapping key, which may hold balanced parentheses: such a conversion takes args[key], not the next argument
        nb::object keyed;
        if (pos < size && text[pos] == '(')
        {
            int depth = 1;
            const Py_ssize_t keyStart = pos + 1;
            for (++pos; pos < size && depth > 0; ++pos)
            {
                depth += text[pos] == '(' ? 1 : (text[pos] == ')' ? -1 : 0);
            }
            if (depth == 0 && !tuple && PyMapping_Check(args))
            {
                const auto key = Steal(PyBytes_FromStringAndSize(text + keyStart, pos - 1 - keyStart));
                PyObject* const value = PyObject_GetItem(args, key.ptr());
                if (value)
                {
                    keyed = nb::steal(value);
                }
                else
                {
                    // A missing key is Python's KeyError, raised by the formatter itself; any other error propagates
                    if (!PyErr_ExceptionMatches(PyExc_LookupError))
                    {
                        ThrowPending();
                    }
                    PyErr_Clear();
                }
            }
        }
        while (pos < size && (text[pos] == '-' || text[pos] == '+' || text[pos] == ' ' || text[pos] == '#' || text[pos] == '0'))
        {
            ++pos;
        }
        unsigned long long padding = 0;
        if (pos < size && text[pos] == '*')
        {
            padding = star(true);
            ++pos;
        }
        else
        {
            padding = digits(pos);
        }
        unsigned long long precision = 0;
        const bool hasPrecision = pos < size && text[pos] == '.';
        if (hasPrecision)
        {
            ++pos;
            if (pos < size && text[pos] == '*')
            {
                // A negative precision is ignored
                precision = star(false);
                ++pos;
            }
            else
            {
                precision = digits(pos);
            }
        }
        while (pos < size && (text[pos] == 'h' || text[pos] == 'l' || text[pos] == 'L'))
        {
            ++pos;
        }
        // A string conversion truncates to its precision; a number is padded to the larger of the two
        const char conversion = pos < size ? text[pos] : '\0';
        const bool copies = conversion == 's' || conversion == 'b';
        const bool quotes = conversion == 'r' || conversion == 'a';
        const bool truncates = copies || quotes || conversion == 'c';
        if (!truncates && precision > padding)
        {
            padding = precision;
        }
        // The converted value: args[key], or the next argument; `pos` now stands on the conversion
        PyObject* value = keyed.ptr();
        if (!value && conversion != '%')
        {
            value = argIndex < argCount ? (tuple ? PyTuple_GetItem(args, argIndex) : args) : nullptr;
            ++argIndex;
        }
        // The conversion is padded to its width: the larger of the width and what it copies
        if (value && (copies || (quotes && IsByteString(value))))
        {
            if (auto bytes = BufferBytes(value))
            {
                // repr of bytes as Python escapes it; another buffer's repr (a memoryview's) is short
                unsigned long long copied = quotes ? ReprBound(value) : *bytes;
                if (hasPrecision && precision < copied)
                {
                    copied = precision;
                }
                padding = std::max(padding, copied);
            }
        }
        add(padding);
        if (total >= most)
        {
            break;
        }
    }
    CheckSequenceSize(total);
}
// A bytes, bytearray, array or deque an operation built: its length against the cap, so that growth the guards above
// cannot predict (a type's own conversion) stops at the next step, as a str or list does
void CheckResultSize(PyObject* result)
{
    if (!IsByteString(result))
    {
        const int sequence = PyObject_IsInstance(result, Names().arrayType.ptr());
        const int queue = sequence > 0 ? 0 : PyObject_IsInstance(result, Names().dequeType.ptr());
        if (sequence < 0 || queue < 0)
        {
            ThrowPending();
        }
        if (sequence == 0 && queue == 0)
        {
            return;
        }
    }
    if (const auto length = GuardLength(result, Py_sq_length))
    {
        CheckSequenceSize(*length);
    }
}
} // namespace

// The operators as Python runs them: PyNumber_* and PyObject_RichCompare try the reflected method, the subclass first
// rule and NotImplemented themselves, and a TypeError is Python's own. Only the exact dict, list and tuple decline: the
// engine reads those by its own rules
std::optional<jinja2::Value> PyHost::Operate(jinja2::HostOperator op, const jinja2::Value& other, jinja2::HostOperandSide side) const
{
    using jinja2::HostOperator;
    if (m_kind != Kind::Other)
    {
        return std::nullopt;
    }
    if (op == HostOperator::Negative)
    {
        return ToEngine(Steal(PyNumber_Negative(m_object)));
    }
    if (op == HostOperator::Positive)
    {
        return ToEngine(Steal(PyNumber_Positive(m_object)));
    }
    if (op == HostOperator::Absolute)
    {
        return ToEngine(Steal(PyNumber_Absolute(m_object)));
    }
    if (op == HostOperator::Round)
    {
        // round(x, n); an empty `other` is None, for which round() is round(x)
        const auto roundFunction = nb::module_::import_("builtins").attr("round");
        return ToEngine(Steal(PyObject_CallFunctionObjArgs(roundFunction.ptr(), m_object, ToPython(other).ptr(), nullptr)));
    }
    const auto pyOther = ToPython(other);
    PyObject* left = m_object;
    PyObject* right = pyOther.ptr();
    if (side == jinja2::HostOperandSide::Right)
    {
        std::swap(left, right);
    }
    PyObject* result = nullptr;
    switch (op)
    {
    case HostOperator::Add:
        CheckConcatSize(left, right);
        result = PyNumber_Add(left, right);
        break;
    case HostOperator::Subtract:
        result = PyNumber_Subtract(left, right);
        break;
    case HostOperator::Multiply:
        CheckRepeatSize(left, right);
        CheckRepeatSize(right, left);
        result = PyNumber_Multiply(left, right);
        break;
    case HostOperator::TrueDivide:
        result = PyNumber_TrueDivide(left, right);
        break;
    case HostOperator::FloorDivide:
        result = PyNumber_FloorDivide(left, right);
        break;
    case HostOperator::Remainder:
        CheckFormatSize(left, right);
        result = PyNumber_Remainder(left, right);
        break;
    case HostOperator::Power:
        result = PyNumber_Power(left, right, Py_None);
        break;
    case HostOperator::Less:
        result = PyObject_RichCompare(left, right, Py_LT);
        break;
    case HostOperator::LessEqual:
        result = PyObject_RichCompare(left, right, Py_LE);
        break;
    case HostOperator::Greater:
        result = PyObject_RichCompare(left, right, Py_GT);
        break;
    case HostOperator::GreaterEqual:
        result = PyObject_RichCompare(left, right, Py_GE);
        break;
    default:
        return std::nullopt;
    }
    auto owned = Steal(result);
    CheckResultSize(owned.ptr());
    return ToEngine(std::move(owned));
}

const PyHost* AsPyHost(const jinja2::Value& value)
{
    const auto* map = value.GetIf<jinja2::GenericMap>();
    if (!map || !map->GetAccessor())
    {
        return nullptr;
    }
    const auto* host = map->GetAccessor()->AsHostObject();
    // The module's objects are PyHost; an undefined value the module made (MakeUndefined) is another kind
    if (!host || typeid(*host) != typeid(PyHost))
    {
        return nullptr;
    }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): typeid just checked the dynamic type
    return static_cast<const PyHost*>(host);
}

namespace
{
// The class a value of the engine has in Jinja2, for an object that has no Python class here: loop, a macro, a cycler. Made
// once for each name and kept with the module: a loop under a custom is_safe_attribute asks for one at every step
// (docs/tasks/0442, 0426)
nb::object StubClass(const char* name)
{
    const auto& classes = Names().stubClasses;
    const auto key = MakeStr(name);
    if (PyObject* known = PyDict_GetItemWithError(classes.ptr(), key.ptr()))
    {
        return nb::borrow(known);
    }
    if (PyErr_Occurred())
    {
        ThrowPending();
    }
    // Where Jinja2's class is, which object_type_repr prints: `function` and a class are builtin ('function object')
    const std::string_view text(name);
    const bool isBuiltin = text == "function" || text == "type";
    const bool isUtility = text == "Namespace" || text == "Cycler" || text == "Joiner";
    const char* module = "jinja2.runtime";
    if (isBuiltin)
    {
        module = "builtins";
    }
    else if (isUtility)
    {
        module = "jinja2.utils";
    }
    else if (text == "TemplateModule")
    {
        module = "jinja2.environment";
    }
    auto made = Steal(PyObject_CallFunction(reinterpret_cast<PyObject*>(&PyType_Type), "s(O){s:s}", name, reinterpret_cast<PyObject*>(&PyBaseObject_Type), "__module__", module));
    // The first class made stays, so that the reference the lookup borrows above is never dropped by another thread's
    return classes.attr("setdefault")(key, made);
}

// Namespace scope: MSVC does not see a local constexpr in the generic lambda that uses it (C3493)
constexpr size_t kLongText = 4096;

nb::object Stub(const char* name)
{
    return Steal(PyObject_CallNoArgs(StubClass(name).ptr()));
}

// A Python object of the kind of `obj`, for is_safe_attribute to look at: the value itself when it is
// small, an empty container otherwise (the checks look at the type; converting a list for each refused
// name would cost its length). A macro or `caller` reaches the policy as an empty value (sandbox_policy.h),
// which is None here: is_safe_attribute judges None's attributes for it
nb::object Representative(const jinja2::Value& obj, bool& synthetic) // NOLINT(readability-function-cognitive-complexity): score 34, kept whole (task 0602)
{
    if (const auto* list = obj.GetIf<jinja2::GenericList>())
    {
        // A set and a dict view the template made are Python's own types for the policy (convert.cpp ViewToPython):
        // an empty one of the type, so that `add` of a set or `isdisjoint` of a view is asked about, not read unasked
        if (const char* viewClass = list->GetViewClass())
        {
            const std::string_view view(viewClass);
            if (view == "set")
            {
                return Steal(PySet_New(nullptr));
            }
            if (view == "dict_keys" || view == "dict_values" || view == "dict_items")
            {
                const auto source = Steal(PyDict_New());
                const std::string method(view.substr(5));
                return Steal(PyObject_CallMethod(source.ptr(), method.c_str(), nullptr));
            }
        }
        return list->IsTuple() ? Steal(PyTuple_New(0)) : Steal(PyList_New(0));
    }
    if (obj.GetIf<jinja2::ValuesList>())
    {
        return Steal(PyList_New(0));
    }
    if (const auto* map = obj.GetIf<jinja2::GenericMap>())
    {
        if (const char* objectClass = map->GetObjectClass())
        {
            // A range and a groupby group have attributes of their own, which the policy judges by name: a real range, and
            // an object of Jinja2's _GroupTuple class (whose value is None: the engine builds none for the question)
            if (std::string_view(objectClass) == "range")
            {
                return Steal(PyObject_CallFunction(reinterpret_cast<PyObject*>(&PyRange_Type), "i", 0));
            }
            if (std::string_view(objectClass) == "_GroupTuple")
            {
                const auto members = Steal(Py_BuildValue("{s:O,s:O}", "grouper", Py_None, "list", Py_None));
                const auto type = Steal(PyObject_CallFunction(reinterpret_cast<PyObject*>(&PyType_Type), "s(O)O", "_GroupTuple", reinterpret_cast<PyObject*>(&PyTuple_Type), members.ptr()));
                return Steal(PyObject_CallNoArgs(type.ptr()));
            }
            synthetic = true;
            if (std::string_view(objectClass) == "type")
            {
                // A class object (`dict`, `cycler`, `x.__class__`): a type for is_safe_attribute, which refuses `mro` of one
                return StubClass(objectClass);
            }
            return Stub(objectClass);
        }
        return nb::dict();
    }
    if (obj.GetIf<jinja2::ValuesMap>())
    {
        return nb::dict();
    }
    if (obj.GetIf<jinja2::UserCallable>())
    {
        synthetic = true;
        return Stub("function");
    }
    // A long string, likewise, is an empty one of its type (str or Markup): a refused name read in a loop would
    // otherwise copy it into Python each time. A custom is_safe_attribute sees the value itself up to this length
    auto empty = std::visit(
        [](const auto& data) -> std::optional<jinja2::Value> {
            using T = std::decay_t<decltype(data)>;
            if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view> || std::is_same_v<T, std::wstring> || std::is_same_v<T, std::wstring_view> || std::is_same_v<T, jinja2::Markup> || std::is_same_v<T, jinja2::WMarkup>)
            {
                if (data.size() > kLongText)
                {
                    return jinja2::Value(T{});
                }
            }
            return std::nullopt;
        },
        obj.GetData());
    return ToPython(empty ? *empty : obj);
}

// Whether the policy gets `obj` as the stand-in of a callable that is no class: a function (the sandbox's range, a
// global function, a host callable) or a macro
bool IsCallableStandIn(const jinja2::Value& obj)
{
    if (obj.GetIf<jinja2::UserCallable>())
    {
        return true;
    }
    const auto* map = obj.GetIf<jinja2::GenericMap>();
    const char* objectClass = map ? map->GetObjectClass() : nullptr;
    return objectClass != nullptr && (std::string_view(objectClass) == "function" || std::string_view(objectClass) == "Macro");
}

// The ISandboxPolicy of a SandboxedEnvironment: the environment's own is_safe_attribute and wrap_str_format, asked
// for the engine's values. It borrows the environment, which holds the engine environment that holds this
class PySandboxPolicy final : public jinja2::ISandboxPolicy
{
public:
    explicit PySandboxPolicy(PyObject* environment)
        : m_environment(environment)
    {
    }

    [[nodiscard]] std::optional<jinja2::Value> NativeAttribute(const jinja2::Value& obj, std::string_view name) const override
    {
        // Python's objects have attributes the engine's values have not: __class__, __init__, ...
        // A public name is the environment's to judge only when its is_safe_attribute is not Jinja2's, which
        // refuses private names and the methods of lists and dicts that change them (the engine does the latter)
        // `mro` is asked too: Jinja2 refuses it of a class, which only the stand-in of a class object shows
        const bool isPrivate = !name.empty() && name[0] == '_';
        if (!isPrivate && name != "mro" && !JudgesPublicNames())
        {
            return std::nullopt;
        }
        bool synthetic = false;
        const auto representative = Representative(obj, synthetic);
        const auto pyName = MakeStr(name);
        if (name == "mro" && IsCallableStandIn(obj))
        {
            // The engine's class objects have mro; a callable Python holds as no class (the sandbox's range is
            // safe_range, a function; a macro) has not, and Jinja2's getattr gives its undefined. Other objects
            // (namespace(), self, a module) may hold an item or macro named mro: the engine reads it
            const auto undefined = Steal(PyObject_GetAttrString(m_environment, "undefined"));
            const auto args = Steal(PyTuple_New(0));
            const auto kwargs = Steal(Py_BuildValue("{s:O,s:O}", "obj", representative.ptr(), "name", pyName.ptr()));
            return ToEngine(Steal(PyObject_Call(undefined.ptr(), args.ptr(), kwargs.ptr())));
        }
        nb::object owned = nb::none();
        // A real Python object has the attribute or has not. An object of the engine that is only
        // a stand-in (loop, a macro, self) is taken to have every name, private or public that a custom
        // is_safe_attribute judges: the refusal is the safe answer where Python's class might have it (its
        // mangled names). Its `value` is None: the engine does not build one for the question
        PyObject* value = synthetic ? nullptr : PyObject_GetAttr(representative.ptr(), pyName.ptr());
        if (!value && !synthetic)
        {
            if (ClearAttributeError())
            {
                return std::nullopt;
            }
            ThrowPending();
        }
        if (value)
        {
            owned = nb::steal(value);
        }
        // None: the engine reads the attribute itself; else (replacement,), what unsafe_undefined gave, an Undefined or not
        const auto checked = Steal(PyObject_CallMethod(m_environment, "_sandbox_native_attribute", "OOO", representative.ptr(), pyName.ptr(), owned.ptr()));
        if (checked.is_none())
        {
            return std::nullopt;
        }
        return ToEngine(nb::borrow(PyTuple_GetItem(checked.ptr(), 0)));
    }

    [[nodiscard]] std::optional<jinja2::Value> Format(const jinja2::Value& self, bool formatMap, const jinja2::UserCallableParams& params) const override
    {
        // str.format and str.format_map of the engine's strings: Python's, through the environment's wrap_str_format
        const auto text = ToPython(self);
        const auto method = Steal(PyObject_GetAttrString(text.ptr(), formatMap ? "format_map" : "format"));
        auto wrapped = Steal(PyObject_CallMethod(m_environment, "wrap_str_format", "O", method.ptr()));
        if (wrapped.is_none())
        {
            wrapped = method;
        }
        return CallPython(wrapped.ptr(), params);
    }

    [[nodiscard]] jinja2::SandboxOperatorSet InterceptedOperators() const override
    {
        // Jinja2's compiler asks `node.operator in self.environment.intercepted_binops`: a name that is no operator of
        // those sets is never asked for. A set that cannot be asked fails the load
        jinja2::SandboxOperatorSet intercepted = 0;
        for (const bool isUnary : { false, true })
        {
            const auto names = Steal(PyObject_GetAttrString(m_environment, isUnary ? "intercepted_unops" : "intercepted_binops"));
            for (const auto& [op, spelling] : OperatorSpellings)
            {
                if (IsUnaryOperator(op) != isUnary)
                {
                    continue;
                }
                const int found = PySequence_Contains(names.ptr(), MakeStr(spelling).ptr());
                if (found < 0)
                {
                    ThrowPending();
                }
                if (found != 0)
                {
                    intercepted |= jinja2::SandboxOperatorBit(op);
                }
            }
        }
        return intercepted;
    }

    // environment.call_binop(context, op, left, right), or call_unop(context, op, arg), as Jinja2's compiled code calls
    // it: the context as a pass_context callable gets it
    [[nodiscard]] std::optional<jinja2::Value> CallOperator(jinja2::SandboxOperator op, const jinja2::UserCallableParams& params) const override
    {
        std::string_view spelling;
        for (const auto& [candidate, text] : OperatorSpellings)
        {
            if (candidate == op)
            {
                spelling = text;
            }
        }
        // The stock call_binop with the stock table entry runs Python's plain operator: the engine applies its own then,
        // which keeps its caps (MaxSequenceSize) that Python's operator lacks (security review of 0412)
        const auto name = MakeStr(spelling);
        const auto stock = Steal(PyObject_CallMethod(m_environment, "_engine_applies_operator", "OO", name.ptr(), IsUnaryOperator(op) ? Py_True : Py_False));
        const int engineApplies = PyObject_IsTrue(stock.ptr());
        if (engineApplies < 0)
        {
            ThrowPending();
        }
        if (engineApplies != 0)
        {
            return std::nullopt;
        }
        const auto method = Steal(PyObject_GetAttrString(m_environment, IsUnaryOperator(op) ? "call_unop" : "call_binop"));
        return CallPythonOperator(method.ptr(), spelling, params);
    }

private:
    static constexpr std::array<std::pair<jinja2::SandboxOperator, std::string_view>, 9> OperatorSpellings{ {
        { jinja2::SandboxOperator::Add, "+" },
        { jinja2::SandboxOperator::Subtract, "-" },
        { jinja2::SandboxOperator::Multiply, "*" },
        { jinja2::SandboxOperator::Divide, "/" },
        { jinja2::SandboxOperator::FloorDivide, "//" },
        { jinja2::SandboxOperator::Power, "**" },
        { jinja2::SandboxOperator::Modulo, "%" },
        { jinja2::SandboxOperator::UnaryPlus, "+" },
        { jinja2::SandboxOperator::UnaryMinus, "-" },
    } };
    static constexpr bool IsUnaryOperator(jinja2::SandboxOperator op)
    {
        return op == jinja2::SandboxOperator::UnaryPlus || op == jinja2::SandboxOperator::UnaryMinus;
    }

    // What the entry into the render found, when this environment is the render's sandbox; else (an engine value of
    // another environment's render, a call outside a render) Python's answer now: refusing more is the safe error
    [[nodiscard]] bool JudgesPublicNames() const
    {
        if (const auto* render = CurrentRender(); render && render->sandbox == m_environment)
        {
            return render->sandboxAllNames;
        }
        return SandboxJudgesPublicNames(nb::handle(m_environment));
    }

    PyObject* m_environment;
};
} // namespace

bool SandboxJudgesPublicNames(nb::handle environment)
{
    const auto all = nb::steal(PyObject_CallMethod(environment.ptr(), "_sandbox_judges_public_names", nullptr));
    if (!all)
    {
        throw nb::python_error();
    }
    return PyObject_IsTrue(all.ptr()) != 0;
}

std::shared_ptr<const jinja2::ISandboxPolicy> MakePythonSandboxPolicy(nb::handle environment)
{
    return std::make_shared<PySandboxPolicy>(environment.ptr());
}

namespace
{
// `op` is the operator of an intercepted operation (call_binop and call_unop), passed after the context they always get
jinja2::Value CallPythonImpl(PyObject* callable, const jinja2::UserCallableParams& params, std::string_view op = {})
{
    const LeaseScope lease(params);
    // pass_context and its kin: the argument the callable asked for goes first
    const PassArg pass = op.empty() ? PassArgOf(callable) : PassArg::Context;
    const size_t prefix = pass != PassArg::None ? 1 : 0;
    const size_t extra = prefix + (op.empty() ? 0 : 1);
    const auto* posArgs = params.extraPosArgs.GetIf<jinja2::ValuesList>();
    const auto* kwArgs = params.extraKwArgs.GetIf<jinja2::ValuesMap>();
    const size_t positional = extra + (posArgs ? posArgs->size() : 0);
    const size_t keywords = kwArgs ? kwArgs->size() : 0;
    // The arguments live in `objects`; `args` has a free first slot for the vectorcall protocol
    std::vector<nb::object> objects;
    objects.reserve(positional + keywords);
    std::vector<PyObject*> args(1 + positional + keywords, nullptr);
    if (prefix != 0)
    {
        objects.push_back(MakePassArgument(pass));
        args[1] = objects.back().ptr();
    }
    if (!op.empty())
    {
        objects.push_back(MakeStr(op));
        args[1 + prefix] = objects.back().ptr();
    }
    for (size_t i = extra; i < positional; ++i)
    {
        objects.push_back(ToPython((*posArgs)[i - extra]));
        args[1 + i] = objects.back().ptr();
    }
    nb::object names;
    if (keywords != 0)
    {
        names = Steal(PyTuple_New(static_cast<Py_ssize_t>(keywords)));
        size_t i = 0;
        for (const auto& [name, value] : *kwArgs)
        {
            auto pyName = MakeStr(name);
            // PyTuple_SetItem steals the reference
            PyTuple_SetItem(names.ptr(), static_cast<Py_ssize_t>(i), pyName.release().ptr());
            objects.push_back(ToPython(value));
            args[1 + positional + i] = objects.back().ptr();
            ++i;
        }
    }
    const auto result = Steal(PyObject_Vectorcall(callable, args.data() + 1, positional | PY_VECTORCALL_ARGUMENTS_OFFSET, names.ptr()));
    return ToEngine(result);
}
} // namespace

namespace
{
// A KeyboardInterrupt or SystemExit is noted for the render, which raises it even where the engine absorbs a failed
// call (RenderState::abort)
void NoteAbort(const nb::python_error& error)
{
    if (!error.matches(PyExc_Exception))
    {
        if (auto* render = CurrentRender(); render && !render->abort)
        {
            // A copy: the error in flight may reach Python, which consumes it, before the render raises this one
            render->abort = std::make_exception_ptr(nb::python_error(error));
        }
    }
}
} // namespace

jinja2::Value CallPythonOperator(PyObject* method, std::string_view op, const jinja2::UserCallableParams& params)
{
    try
    {
        return CallPythonImpl(method, params, op);
    }
    catch (nb::python_error& error)
    {
        // A StopIteration propagates: Jinja2 calls call_binop itself, not through Context.call
        NoteAbort(error);
        throw;
    }
}

jinja2::Value CallPython(PyObject* callable, const jinja2::UserCallableParams& params)
{
    try
    {
        return CallPythonImpl(callable, params);
    }
    catch (nb::python_error& error)
    {
        if (error.matches(PyExc_StopIteration))
        {
            // Marked for the engine: a call the template makes it escapes gives undefined (docs/tasks/0479)
            throw PyStopIteration(std::move(error));
        }
        NoteAbort(error);
        throw;
    }
}

} // namespace jinja2cpp_py
