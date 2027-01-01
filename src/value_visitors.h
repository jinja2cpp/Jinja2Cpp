#ifndef JINJA2CPP_SRC_VALUE_VISITORS_H
#define JINJA2CPP_SRC_VALUE_VISITORS_H

#include "contracts.h"
#include "big_int.h"
#include "decimal_number.h"
#include "expression_evaluator.h"
#include "host_object.h"
#include "internal_value.h"
#include "printed_address.h"
#include "loop_attr.h"
#include "recursion_guard.h"
#include "engine_errors.h"
#include "span.h"
#include "undefined.h"
#include "unicode_printable.h"

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/config.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/markup.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include "fmt_include.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace jinja2
{
inline namespace v2
{

namespace detail
{

// Python's a.lower() <=> b.lower(), comparing code points: -1, 0 or 1. The full Unicode
// mapping (string_converter_filter.cpp); CompareIgnoreCase calls it only for non-ASCII text
int CompareLowerUnicode(std::string_view left, std::string_view right);
int CompareLowerUnicode(std::wstring_view left, std::wstring_view right);
// str.lower() of UTF-8 text with a non-ASCII byte (string_converter_filter.cpp)
void LowerUtf8Unicode(std::string_view str, std::string& out);
// The same for wide text
void LowerWideUnicode(std::wstring_view str, std::wstring& out);

// Sets out to str.lower() of UTF-8 text, whose bytes then order as the code points of the
// lowered string. ASCII text is lowered inline, into a sized buffer: push_back with the
// non-ASCII check costs dictsort a third more per key (Render/dict_ops)
inline void LowerUtf8(std::string_view str, std::string& out)
{
    out.resize(str.size());
    uint32_t bits = 0;
    for (size_t idx = 0; idx != str.size(); ++idx)
    {
        const auto ch = str[idx];
        bits |= CodeUnit(ch);
        out[idx] = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch - 'A' + 'a') : ch;
    }
    if (bits >= 0x80)
    {
        LowerUtf8Unicode(str, out);
    }
}

// Case-insensitive three-way comparison as Jinja2's ignore_case does it (str.lower()). An
// ASCII prefix is compared inline: lowering a code point never looks at the ones after it,
// so the first ASCII difference decides, and only a non-ASCII unit takes the Unicode path
template<typename CharT>
int CompareIgnoreCase(std::basic_string_view<CharT> left, std::basic_string_view<CharT> right)
{
    const auto size = std::min(left.size(), right.size());
    for (size_t idx = 0; idx != size; ++idx)
    {
        auto l = CodeUnit(left[idx]);
        auto r = CodeUnit(right[idx]);
        if ((l | r) >= 0x80)
        {
            return CompareLowerUnicode(left, right);
        }
        l += (l >= 'A' && l <= 'Z') ? 'a' - 'A' : 0;
        r += (r >= 'A' && r <= 'Z') ? 'a' - 'A' : 0;
        if (l != r)
        {
            return l < r ? -1 : 1;
        }
    }
    if (left.size() == right.size())
    {
        return 0;
    }
    // Every code point lowers to at least one, so the longer string is greater, unless its
    // next unit is a stray continuation that belongs to the last character (malformed text)
    const auto next = CodeUnit(left.size() < right.size() ? right[size] : left[size]);
    if (next >= 0x80)
    {
        return CompareLowerUnicode(left, right);
    }
    return left.size() < right.size() ? -1 : 1;
}

template<typename V, size_t N>
struct RecursiveUnwrapper
{
    V* m_visitor{};
    // The objects of the visited values, which the list and map views a visitor receives
    // name as their owners (ListRef::ToAdapter)
    std::array<const ValueObject*, N> m_owners{};

    RecursiveUnwrapper(V* v, std::array<const ValueObject*, N> owners)
        : m_visitor(v)
        , m_owners(owners)
    {}

    template<typename T>
    static const T& UnwrapRecursive(const T& arg JINJA2CPP_LIFETIMEBOUND, const ValueObject* /*owner*/)
    {
        // An alternative std::visit holds for the call
        return arg; // NOLINT(bugprone-return-const-ref-from-parameter)
    }

    // What a value holds in place is visited as what it stands for: a string, a string
    // view, a list or map view, or the held object (docs/tasks/0140). A visitor receives a
    // short string as a std::basic_string, copied out of the value within the string's own
    // SSO buffer (SmallString::Capacity), so no visitor can keep a view into a value's bytes.
    // Any other text is a view: borrowed text, or the characters of the value's object
    // (docs/tasks/0151), which live as long as the value. A visitor that makes a value of a
    // view must copy it (InternalValue::FromText) unless the text is known to be borrowed
    template<typename CharT>
    static std::basic_string<CharT> UnwrapRecursive(const SmallString<CharT>& arg, const ValueObject* /*owner*/)
    {
        return std::basic_string<CharT>(arg.View());
    }
    template<typename CharT>
    static std::basic_string_view<CharT> UnwrapRecursive(const HeapString<CharT>& arg, const ValueObject* /*owner*/) noexcept
    {
        return arg.object->View();
    }
    template<typename CharT>
    static std::basic_string_view<CharT> UnwrapRecursive(const StringView<CharT>& arg, const ValueObject* /*owner*/) noexcept
    {
        return arg.View();
    }
    // An integer outside int64 is visited as a view of its object (docs/tasks/0270)
    static BigIntView UnwrapRecursive(const BigIntHandle& arg, const ValueObject* /*owner*/) noexcept { return BigIntView{ *arg.object }; }
    static ListRef UnwrapRecursive(const ListHandle& arg, const ValueObject* owner) noexcept { return ListRef(arg.accessor, owner, arg.isTuple); }
    static MapRef UnwrapRecursive(const MapHandle& arg, const ValueObject* owner) noexcept { return MapRef(arg.accessor, owner, arg.isHost); }
    template<typename T>
    static const T& UnwrapRecursive(const BoxHandle<T>& arg, const ValueObject* /*owner*/) noexcept
    {
        return *arg.value;
    }

    // The visitor gets every argument as a const lvalue, views included, so that an
    // overload taking `const ListRef&` beats a forwarding-reference template
    template<typename... Args>
    auto operator()(const Args&... args) const
    {
        static_assert(sizeof...(Args) == N);
        return Call(std::index_sequence_for<Args...>{}, args...);
    }

private:
    template<size_t... indices, typename... Args>
    [[nodiscard]] auto Call(std::index_sequence<indices...> /*sequence*/, const Args&... args) const
    {
        JINJA2CPP_ASSERT(m_visitor);
        return [this](const auto&... unwrapped) { return (*m_visitor)(unwrapped...); }(UnwrapRecursive(args, m_owners[indices])...);
    }
};

// A visitor that wants the two values Apply2 visits, and not only what they hold (BinaryMathOperation)
template<typename V, typename = void>
struct TakesOperands : std::false_type
{
};
template<typename V>
struct TakesOperands<V, std::void_t<decltype(std::declval<V&>().SetOperands(std::declval<const InternalValue&>(), std::declval<const InternalValue&>()))>> : std::true_type
{
};

} // namespace detail

// What a value holds is visited in place. A ValueRef (a host Value seen by reference, which
// nothing makes today) reaches the visitor as itself; visiting the Value's own variant
// instead instantiated every visitor for its alternatives too, and Apply2 for their
// products, which grew every unit that applies a visitor past GCC's inlining budget once
// Markup joined the Value (docs/tasks/0180)
template<typename V, typename... Args>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): args construct a visitor per alternative
auto Apply(const InternalValue& val, Args&&... args)
{
    auto v = V(args...);
    return std::visit(detail::RecursiveUnwrapper<V, 1>(&v, { detail::InternalValueAccess::Object(val) }), detail::InternalValueAccess::Data(val));
}

template<typename V, typename... Args>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): args construct a visitor per alternative
auto Apply2(const InternalValue& val1, const InternalValue& val2, Args&&... args)
{
    using detail::InternalValueAccess;
    auto v = V(args...);
    if constexpr (detail::TakesOperands<V>::value)
    {
        v.SetOperands(val1, val2);
    }
    return std::visit(detail::RecursiveUnwrapper<V, 2>(&v, { InternalValueAccess::Object(val1), InternalValueAccess::Object(val2) }),
                      InternalValueAccess::Data(val1),
                      InternalValueAccess::Data(val2));
}

bool ConvertToBool(const InternalValue& val);

// Whether every item of `items` is in the dict view `view`, a dict_keys or dict_items, as
// Python's comparisons of those views (all_contained_in) ask (docs/tasks/0489)
bool AllInDictView(const ListRef& items, const ListRef& view);
// `left - right` of two iterables one of which is a set (dict_keys, dict_items, set): the set of left's items not in
// right, as Python's (docs/tasks/0523); an unhashable item is a TypeError
InternalValue SetDifference(const ListRef& left, const ListRef& right);

namespace visitors
{
template<typename R = InternalValue>
struct BaseVisitor
{
    R operator()(const GenericMap&) const
    {
        JINJA2CPP_ASSERT(false);
        return R();
    }

    R operator()(const GenericList&) const
    {
        JINJA2CPP_ASSERT(false);
        return R();
    }

    R operator()(const ValueRef&) const
    {
        JINJA2CPP_ASSERT(false);
        return R();
    }

    // An integer outside int64 has no default: a visitor that can meet one says what it does,
    // or it does not compile (docs/tasks/0270)
    R operator()(const BigIntView&) const = delete;
    template<typename U>
    R operator()(const BigIntView&, U&&) const = delete;
    template<typename T>
    R operator()(T&&, const BigIntView&) const = delete;
    R operator()(const BigIntView&, const BigIntView&) const = delete;

    template<typename T>
    R operator()(T&&) const
    {
        return R();
    }

    template<typename T, typename U>
    R operator()(T&&, U&&) const
    {
        return R();
    }
};


// Formats a double the way Python repr() and str() do: shortest round-trip digits,
// exponent form outside [1e-4, 1e16), and ".0" on whole numbers. The text lives in the
// object, so writing a float allocates nothing
class PythonFloatText
{
public:
    explicit PythonFloatText(double val)
    {
        if (std::isnan(val))
        {
            m_text = "nan";
            return;
        }
        if (std::isinf(val))
        {
            m_text = val < 0 ? "-inf" : "inf";
            return;
        }
        // The longest shortest form, "-2.2250738585072014e-308", is 24 characters
        char* end = m_buffer;
        end = fmt::format_to(end, "{}", val);
        std::string_view digits(m_buffer, static_cast<size_t>(end - m_buffer));
        if (digits.find_first_of(".e") == std::string_view::npos)
        {
            *end++ = '.';
            *end++ = '0';
        }
        m_text = std::string_view(m_buffer, static_cast<size_t>(end - m_buffer));
    }
    // The view points into the object itself
    PythonFloatText(const PythonFloatText&) = delete;
    PythonFloatText& operator=(const PythonFloatText&) = delete;
    ~PythonFloatText() = default;

    [[nodiscard]] std::string_view View() const { return m_text; }

private:
    char m_buffer[32]{};
    std::string_view m_text;
};

inline std::string FormatPythonFloat(double val)
{
    return std::string(PythonFloatText(val).View());
}

template<typename CharT>
struct ValueRenderer;

// Writes a value the way Python str() does, or repr() when asRepr is set. Containers
// always print their items with repr(), as Python does.
template<typename CharT>
struct ValueRendererBase
{
    // Containers being printed, outermost first: a container that contains itself prints
    // as [...] or {...}, as in Python. Nesting deeper than the stack allows fails with
    // RecursionLimitError, as Python's repr raises RecursionError (docs/tasks/0093)
    using ContainerStack = std::vector<const void*>;

    ValueRendererBase(std::basic_string<CharT>& os, bool asRepr, ContainerStack* containers)
        : m_os(&os)
        , m_asRepr(asRepr)
        , m_containers(containers)
    {
    }

    template<typename T>
    void operator()(const T& val) const;
    void operator()(double val) const { AppendAscii(PythonFloatText(val).View()); }
    // Integers are the most common output of a table: format_int skips fmt's format string
    void operator()(int64_t val) const
    {
        const fmt::format_int text(val);
        AppendAscii({ text.data(), text.size() });
    }
    void operator()(bool val) const { AppendAscii(val ? "True" : "False"); }
    void operator()(const BigIntView& val) const { AppendAscii(CheckedDecimal(val)); }
    void operator()(const std::basic_string_view<CharT>& val) const { AppendString(val); }
    void operator()(const std::basic_string<CharT>& val) const { AppendString(val); }

    void operator()(const NoneValue&) const { AppendAscii("None"); }
    // Undefined prints as empty; inside a container, as Python's repr does, as Undefined
    void operator()(const UndefinedValue& val) const
    {
        if (m_asRepr)
        {
            AppendAscii("Undefined");
            return;
        }
        CheckStrictUndefined(val);
        if (val.info && val.info->policy == UndefinedPolicy::Debug)
        {
            AppendString(ConvertString<std::basic_string<CharT>>(DebugUndefinedText(*val.info)));
        }
    }
    void operator()(const ListRef& list) const;
    void operator()(const MapRef& map) const;
    void operator()(const KeyValuePair& pair) const;
    void operator()(const ValuesList& list) const { RenderConverted(list); }
    void operator()(const ValuesMap& map) const { RenderConverted(map); }
    void operator()(const GenericList& list) const { RenderConverted(list); }
    void operator()(const GenericMap& map) const { RenderConverted(map); }
    void operator()(const ValueRef&) const {}
    void operator()(const Callable& val) const;
    void operator()(const UserCallable&) const {}
    void operator()(const std::shared_ptr<IRendererBase>&) const {}
    template<typename T>
    void operator()(const RecWrapper<T>& val) const
    {
        (*this)(*val);
    }

    [[nodiscard]] auto GetOs() const { return std::back_inserter(*m_os); }

    void AppendAscii(std::string_view str) const
    {
        if constexpr (std::is_same_v<CharT, char>)
        {
            m_os->append(str.data(), str.size());
        }
        else
        {
            m_os->append(str.begin(), str.end());
        }
    }
    void AppendString(std::basic_string_view<CharT> str) const;
    void AppendCodePointEscape(uint32_t cp) const;
    template<typename T>
    void RenderConverted(const T& val) const;
    void RenderRepr(const InternalValue& val, ContainerStack* containers) const;
    // A container's items each fit the sequence cap, but shared items repeat in its repr:
    // [[s] * n] * n prints n * n copies of s. The repr of one container is a sequence
    // too, so its growth since `start` is held to the cap after each item; m_os may hold
    // output written before it, which does not count
    void CheckReprSize(size_t start) const { CheckSequenceSize(uint64_t{ m_os->size() - start }, "a repr"); }
    // Returns false (and prints the placeholder) when the container is already being printed
    bool EnterContainer(const void* id, ContainerStack& containers, const char* placeholder) const;

    std::basic_string<CharT>* m_os;
    bool m_asRepr = false;
    ContainerStack* m_containers = nullptr;
};

template<>
template<typename T>
void ValueRendererBase<char>::operator()(const T& val) const
{
    fmt::format_to(GetOs(), "{}", val);
}

template<>
template<typename T>
void ValueRendererBase<wchar_t>::operator()(const T& val) const
{
    fmt::format_to(GetOs(), L"{}", val);
}

template<typename CharT>
void ValueRendererBase<CharT>::AppendCodePointEscape(uint32_t cp) const
{
    if (cp < 0x100)
    {
        AppendAscii(fmt::format("\\x{:02x}", cp));
    }
    else if (cp < 0x10000)
    {
        AppendAscii(fmt::format("\\u{:04x}", cp));
    }
    else
    {
        AppendAscii(fmt::format("\\U{:08x}", cp));
    }
}

template<typename CharT>
void ValueRendererBase<CharT>::AppendString(std::basic_string_view<CharT> str) const
{
    if (!m_asRepr)
    {
        m_os->append(str.data(), str.size());
        return;
    }

    // Python picks single quotes unless the string has a single quote and no double one
    bool hasSingle = str.find(CharT('\'')) != str.npos;
    bool hasDouble = str.find(CharT('"')) != str.npos;
    CharT quote = hasSingle && !hasDouble ? CharT('"') : CharT('\'');

    m_os->push_back(quote);
    WorkMeter meter;
    for (size_t pos = 0; pos < str.size();)
    {
        meter.Count();
        uint32_t cp = 0;
        size_t len = detail::DecodeCodePoint(str, pos, cp);
        if (cp == static_cast<uint32_t>(quote) || cp == '\\')
        {
            m_os->push_back(CharT('\\'));
            m_os->push_back(str[pos]);
        }
        else if (cp == '\t')
        {
            AppendAscii("\\t");
        }
        else if (cp == '\n')
        {
            AppendAscii("\\n");
        }
        else if (cp == '\r')
        {
            AppendAscii("\\r");
        }
        else if (!jinja2::detail::IsPythonPrintable(cp))
        {
            AppendCodePointEscape(cp);
        }
        else
        {
            m_os->append(str.data() + pos, len);
        }
        pos += len;
    }
    m_os->push_back(quote);
}

struct InputValueConvertor
{
    // Every alternative of Value converts, so the result is never empty: a caller has
    // no fallback that could borrow from a value about to die (docs/tasks/0055).
    using result_t = InternalValue;

    InputValueConvertor(bool byValue, bool allowStringRef)
        : m_byValue(byValue)
        , m_allowStringRef(allowStringRef)
    {
    }

    template<typename ChT>
    result_t operator()(const std::basic_string<ChT>& val) const
    {
        if (m_allowStringRef)
        {
            return result_t(TargetStringView(std::basic_string_view<ChT>(val)));
        }

        return InternalValue::FromText(std::basic_string_view<ChT>(val));
    }

    template<typename ChT>
    result_t operator()(std::basic_string<ChT>& val) const
    {
        return InternalValue::FromText(std::basic_string_view<ChT>(val));
    }

    // A Markup converts as its text, flagged: the template does not escape it (include/jinja2cpp/markup.h)
    template<typename ChT>
    result_t operator()(const BasicMarkup<ChT>& val) const
    {
        auto result = this->operator()(val.str());
        result.SetMarkup();
        return result;
    }

    // As for a mutable std::string: the text is copied, never lent
    template<typename ChT>
    result_t operator()(BasicMarkup<ChT>& val) const
    {
        auto result = InternalValue::FromText(std::basic_string_view<ChT>(val.str()));
        result.SetMarkup();
        return result;
    }

    result_t operator()(const ValuesList& vals) const
    {
        if (m_byValue)
        {
            ValuesList newVals(vals);
            return result_t(InternalValue(ListAdapter::CreateAdapter(std::move(newVals))));
        }

        return result_t(InternalValue(ListAdapter::CreateAdapter(vals)));
    }

    result_t operator()(ValuesList& vals) const
    {
        return result_t(InternalValue(ListAdapter::CreateAdapter(std::move(vals))));
    }

    result_t operator()(const GenericList& vals) const
    {
        if (m_byValue)
        {
            GenericList newVals(vals);
            return result_t(InternalValue(ListAdapter::CreateAdapter(std::move(newVals))));
        }

        return result_t(InternalValue(ListAdapter::CreateAdapter(vals)));
    }

    result_t operator()(GenericList& vals) const
    {
        return result_t(InternalValue(ListAdapter::CreateAdapter(std::move(vals))));
    }

    result_t operator()(const ValuesMap& vals) const
    {
        if (m_byValue)
        {
            ValuesMap newVals(vals);
            return result_t(CreateMapAdapter(std::move(newVals)));
        }

        return result_t(CreateMapAdapter(vals));
    }

    result_t operator()(ValuesMap& vals) const { return result_t(CreateMapAdapter(std::move(vals))); }

    result_t operator()(const GenericMap& vals) const
    {
        if (m_byValue)
        {
            GenericMap newVals(vals);
            return MapValueOf(std::move(newVals));
        }

        return MapValueOf(vals);
    }

    result_t operator()(GenericMap& vals) const { return MapValueOf(std::move(vals)); }

    result_t operator()(const UserCallable& val) const { return ConvertUserCallable(val); }

    result_t operator()(UserCallable& val) const { return ConvertUserCallable(val); }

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

    result_t operator()(bool val) const
    {
        return result_t(InternalValue(val));
    }

    result_t operator()(int64_t val) const
    {
        return result_t(InternalValue(val));
    }

    result_t operator()(double val) const
    {
        return result_t(InternalValue(val));
    }

    // In a template a float is the Python float its digits name: 12.123f is 12.123 (docs/tasks/0039)
    result_t operator()(float val) const { return result_t(InternalValue(FloatAsDecimalDouble(val))); }

    // An integer outside int64 is a big integer; one that fits is an int (docs/tasks/0270)
    result_t operator()(const BigInt& val) const { return HostBigIntValue(val.ToString()); }

    template<typename T>
    result_t operator()(const T& val) const
    {
        return result_t(InternalValue(val));
    }

    static result_t ConvertUserCallable(const UserCallable& val);

    bool m_byValue{};
    bool m_allowStringRef{};
};

template<>
struct ValueRenderer<char> : ValueRendererBase<char>
{
    explicit ValueRenderer(std::string& os, bool asRepr = false, ContainerStack* containers = nullptr)
        : ValueRendererBase<char>::ValueRendererBase<char>(os, asRepr, containers)
    {
    }

    using ValueRendererBase<char>::operator();
    void operator()(const std::wstring& str) const { AppendString(ConvertString<std::string>(str)); }
    void operator()(const std::wstring_view& str) const { AppendString(ConvertString<std::string>(str)); }
};

template<>
struct ValueRenderer<wchar_t> : ValueRendererBase<wchar_t>
{
    explicit ValueRenderer(std::wstring& os, bool asRepr = false, ContainerStack* containers = nullptr)
        : ValueRendererBase<wchar_t>::ValueRendererBase<wchar_t>(os, asRepr, containers)
    {
    }

    using ValueRendererBase<wchar_t>::operator();
    void operator()(const std::string& str) const { AppendString(ConvertString<std::wstring>(str)); }
    void operator()(const std::string_view& str) const { AppendString(ConvertString<std::wstring>(str)); }
};

// Writes str(val), or repr(val) when asRepr is set: Markup's repr is Markup('...')
template<typename CharT>
void RenderValue(const InternalValue& val, std::basic_string<CharT>& os, bool asRepr, typename ValueRendererBase<CharT>::ContainerStack* containers = nullptr)
{
    const bool asMarkup = asRepr && val.IsMarkup() && IsStringValue(val);
    if (asMarkup)
    {
        os.append({ CharT('M'), CharT('a'), CharT('r'), CharT('k'), CharT('u'), CharT('p'), CharT('(') });
    }
    Apply<ValueRenderer<CharT>>(val, os, asRepr, containers);
    if (asMarkup)
    {
        os.push_back(CharT(')'));
    }
}

// Python's repr of a function or a method of a value, with the callable's identity for the
// address: <function generate_lorem_ipsum at 0x...>, <built-in method upper of str object at
// 0x...> (docs/tasks/0368); empty for a host callable
std::string FunctionRepr(const Callable& callable);

// A macro prints as Python's Macro: <Macro 'name'>, or <Macro anonymous> for a call block's
// caller; a class among the globals as the class (<class 'range'>) and a bound method with
// its object (<bound method LoopContext.cycle of <LoopContext 1/2>>, docs/tasks/0305), and
// lipsum or a value's method as Python's function (FunctionRepr). A host callable prints nothing
template<typename CharT>
void ValueRendererBase<CharT>::operator()(const Callable& val) const
{
    if (const char* repr = val.GetRepr())
    {
        AppendAscii(repr);
        return;
    }
    if (const auto& receiver = val.GetBoundReceiver())
    {
        AppendAscii("<bound method ");
        AppendAscii(receiver->GetClassName());
        AppendAscii(".");
        AppendAscii(val.GetBoundMethod());
        AppendAscii(" of ");
        AppendAscii(receiver->Repr());
        AppendAscii(">");
        return;
    }
    const auto& attributes = val.GetAttributes();
    if (val.GetKind() != Callable::Macro)
    {
        AppendAscii(FunctionRepr(val));
        return;
    }
    if (!attributes)
    {
        return;
    }
    const auto name = attributes->find("name");
    if (name == attributes->end() || !IsStringValue(name->second))
    {
        AppendAscii("<Macro anonymous>");
        return;
    }
    AppendAscii("<Macro ");
    RenderRepr(name->second, m_containers);
    AppendAscii(">");
}

template<typename CharT>
void ValueRendererBase<CharT>::RenderRepr(const InternalValue& val, ContainerStack* containers) const
{
    RenderValue(val, *m_os, true, containers);
}

template<typename CharT>
template<typename T>
void ValueRendererBase<CharT>::RenderConverted(const T& val) const
{
    Apply<ValueRenderer<CharT>>(InputValueConvertor(false, true)(val), *m_os, m_asRepr, m_containers);
}

template<typename CharT>
bool ValueRendererBase<CharT>::EnterContainer(const void* id, ContainerStack& containers, const char* placeholder) const
{
    CheckStack();
    if (std::find(containers.begin(), containers.end(), id) != containers.end())
    {
        AppendAscii(placeholder);
        return false;
    }
    containers.push_back(id);
    return true;
}

template<typename CharT>
void ValueRendererBase<CharT>::operator()(const ListRef& list) const
{
    // A generator or reversed() iterator prints as Python's repr of it, with the list's
    // identity for the address (docs/tasks/0387)
    if (const char* iterator = IteratorTypeName(list.GetIteratorKind()))
    {
        const char* function = GeneratorFunctionName(list.GetIteratorKind());
        AppendAscii(function ? fmt::format("<generator object {} at {}>", function, PrintedAddress(list.GetIdentity())).c_str()
                             : fmt::format("<{} object at {}>", iterator, PrintedAddress(list.GetIdentity())).c_str());
        return;
    }
    if (const auto* range = list.GetRangeInfo())
    {
        // Python prints a range by its arguments, the step only when it is not 1
        AppendAscii("range(" + std::to_string(range->start) + ", " + std::to_string(range->stop));
        if (range->step != 1)
        {
            AppendAscii(", " + std::to_string(range->step));
        }
        AppendAscii(")");
        return;
    }

    bool isTuple = list.IsTuple();
    ContainerStack ownContainers;
    auto& containers = m_containers ? *m_containers : ownContainers;
    // A dict view inside itself prints as ..., as Python's view repr (docs/tasks/0538)
    const char* placeholder = isTuple ? "(...)" : "[...]";
    if (list.GetViewMapping())
    {
        placeholder = "...";
    }
    if (!EnterContainer(list.GetIdentity(), containers, placeholder))
    {
        return;
    }

    const size_t start = m_os->size();
    // A set prints as {a, b}, an empty one as set() (docs/tasks/0523)
    const bool isSet = list.GetIteratorKind() == IteratorKind::Set;
    if (isSet && list.GetSize() == std::optional<size_t>(0))
    {
        AppendAscii("set()");
        containers.pop_back();
        return;
    }
    // A dict view prints its items as a list inside its type's name: dict_keys(['a']) (docs/tasks/0489)
    const char* view = isSet ? nullptr : DictViewTypeName(list.GetIteratorKind());
    if (view)
    {
        AppendAscii(view);
        AppendAscii("(");
    }
    std::string_view brackets = isTuple ? "()" : "[]";
    if (isSet)
    {
        brackets = "{}";
    }
    AppendAscii(brackets.substr(0, 1));
    size_t count = 0;
    for (const auto& item : list)
    {
        if (count++ != 0)
        {
            AppendAscii(", ");
        }
        RenderRepr(item, &containers);
        CheckReprSize(start);
    }
    if (isTuple && count == 1)
    {
        AppendAscii(",");
    }
    AppendAscii(brackets.substr(1));
    if (view)
    {
        AppendAscii(")");
    }
    containers.pop_back();
}

template<typename CharT>
void ValueRendererBase<CharT>::operator()(const MapRef& map) const // NOLINT(readability-function-cognitive-complexity): score 34, kept whole (task 0600)
{
    // An object of the host language prints as the host prints it: str(), repr() in a container
    if (const auto* host = map.GetHostObject())
    {
        const auto text = m_asRepr ? host->Repr() : host->Str();
        if constexpr (std::is_same_v<CharT, char>)
        {
            m_os->append(text);
        }
        else
        {
            m_os->append(ConvertString<std::basic_string<CharT>>(text));
        }
        return;
    }
    // A for loop's `loop` prints as Jinja2's LoopContext: <LoopContext index/length>
    InternalValue loopIndex;
    InternalValue loopLength;
    if (map.GetLoopAttr(LoopAttr::Index, loopIndex) && map.GetLoopAttr(LoopAttr::Length, loopLength))
    {
        AppendAscii(fmt::format("<LoopContext {}/{}>", *GetIf<int64_t>(&loopIndex), *GetIf<int64_t>(&loopLength)));
        return;
    }
    // A template module's str() is its output (docs/tasks/0309)
    if (const auto* str = m_asRepr ? nullptr : map.GetStrValue())
    {
        RenderValue(*str, *m_os, false);
        return;
    }
    // An object prints as Python's repr of it: <Namespace {...}> wraps its attributes, the
    // rest have the default <module.Class object at 0x...>
    const char* objectClass = map.GetObjectClass();
    if (const auto* reprArgument = objectClass ? map.GetReprArgument() : nullptr)
    {
        // A class (x.__class__, docs/tasks/0476) prints as <class 'str'>
        AppendAscii("<");
        AppendAscii(std::string_view(objectClass) == "type" ? "class" : objectClass);
        AppendAscii(" ");
        RenderRepr(*reprArgument, m_containers);
        AppendAscii(">");
        return;
    }
    // A namespace the host passes on is no namespace the render may set on, but prints as one (docs/tasks/0594)
    if (objectClass && !map.IsNamespace() && std::string_view(objectClass) != "Namespace")
    {
        AppendAscii("<jinja2.utils.");
        AppendAscii(objectClass);
        AppendAscii(" object at ");
        AppendAscii(fmt::format("{}", PrintedAddress(map.GetIdentity())));
        AppendAscii(">");
        return;
    }
    if (objectClass)
    {
        AppendAscii("<Namespace ");
    }
    // A mappingproxy's str() is its dict's, its repr mappingproxy({...}) (docs/tasks/0523)
    if (const auto* proxied = map.GetProxiedMapping())
    {
        if (m_asRepr)
        {
            AppendAscii("mappingproxy(");
        }
        RenderRepr(*proxied, m_containers);
        if (m_asRepr)
        {
            AppendAscii(")");
        }
        return;
    }

    ContainerStack ownContainers;
    auto& containers = m_containers ? *m_containers : ownContainers;
    if (!EnterContainer(map.GetIdentity(), containers, "{...}"))
    {
        if (objectClass)
        {
            AppendAscii(">");
        }
        return;
    }

    // Python prints dicts in their own order: ValuesMap and InternalDict keep insertion order, reflected
    // structs report sorted keys
    auto entries = map.GetEntries();

    const size_t start = m_os->size();
    AppendAscii("{");
    bool isFirst = true;
    for (auto& [key, value] : entries)
    {
        if (!isFirst)
        {
            AppendAscii(", ");
        }
        isFirst = false;
        RenderRepr(key, &containers);
        AppendAscii(": ");
        RenderRepr(value, &containers);
        CheckReprSize(start);
    }
    AppendAscii("}");
    if (objectClass)
    {
        AppendAscii(">");
    }
    containers.pop_back();
}

template<typename CharT>
void ValueRendererBase<CharT>::operator()(const KeyValuePair& pair) const
{
    // dict items are (key, value) tuples in Python
    AppendAscii("(");
    RenderRepr(pair.key, m_containers);
    AppendAscii(", ");
    RenderRepr(pair.value, m_containers);
    AppendAscii(")");
}

// Python's name for the type of a value, for error messages
inline const char* PythonTypeName(const NoneValue&)
{
    return "NoneType";
}
inline const char* PythonTypeName(const UndefinedValue&)
{
    return "Undefined";
}

inline const char* PythonTypeName(bool)
{
    return "bool";
}
inline const char* PythonTypeName(int64_t)
{
    return "int";
}
inline const char* PythonTypeName(double)
{
    return "float";
}
inline const char* PythonTypeName(const BigIntView&)
{
    return "int";
}
template<typename CharT>
const char* PythonTypeName(const std::basic_string<CharT>&)
{
    return "str";
}
template<typename CharT>
const char* PythonTypeName(const std::basic_string_view<CharT>&)
{
    return "str";
}
inline const char* PythonTypeName(const ListRef& list)
{
    if (const char* iterator = IteratorTypeName(list.GetIteratorKind()))
    {
        return iterator;
    }
    if (const char* view = DictViewTypeName(list.GetIteratorKind()))
    {
        return view;
    }
    if (list.GetRangeInfo())
    {
        return "range";
    }
    if (list.GetFieldNames())
    {
        return "_GroupTuple"; // a named tuple is groupby's group
    }
    return list.IsTuple() ? "tuple" : "list";
}
inline const char* PythonTypeName(const MapRef& map)
{
    const char* objectClass = map.GetObjectClass();
    if (objectClass)
    {
        return objectClass;
    }
    return map.GetProxiedMapping() ? "mappingproxy" : "dict";
}
inline const char* PythonTypeName(const KeyValuePair&)
{
    return "tuple";
}

// A dictsort pair as the 2-tuple (key, value) it stands for in Python
ListAdapter PairAsTuple(const KeyValuePair& pair);
// Python's type of a callable (docs/tasks/0368): a macro or a call block's caller is a Macro,
// a class among the globals (range, dict, cycler, ...) a type, a method of a value bound to
// it ('a'.upper) a builtin_function_or_method, a bound method of an engine object
// (loop.cycle) a method; the rest, lipsum and the host's callables, are functions
inline const char* PythonTypeName(const Callable& callable)
{
    if (callable.GetRepr())
    {
        return "type";
    }
    if (callable.GetKind() == Callable::Macro)
    {
        return "Macro";
    }
    if (callable.GetBoundReceiver())
    {
        return "method";
    }
    const auto& attributes = callable.GetAttributes();
    if (attributes && attributes->find("__self__") != attributes->end())
    {
        return "builtin_function_or_method";
    }
    return "function";
}
template<typename T>
const char* PythonTypeName(const T&)
{
    return "object";
}

struct PythonTypeNameGetter
{
    template<typename T>
    const char* operator()(const T& val) const
    {
        return PythonTypeName(val);
    }
};

// The class of a value, which knows whether a string is a Markup; what a visitor sees of one does not (docs/tasks/0720)
inline const char* PythonTypeName(const InternalValue& val)
{
    return val.IsMarkup() && IsStringValue(val) ? "Markup" : Apply<PythonTypeNameGetter>(val);
}

inline std::string FunctionRepr(const Callable& callable)
{
    const void* address = &callable.GetCallable();
    const auto& attributes = callable.GetAttributes();
    if (!attributes)
    {
        return std::string();
    }
    const auto self = attributes->find("__self__");
    if (const char* method = callable.GetBoundMethod())
    {
        if (self != attributes->end())
        {
            // Python names the address of the object the method is bound to
            if (const auto list = AsList(self->second))
            {
                address = list->GetIdentity();
            }
            else if (const auto map = AsMap(self->second))
            {
                address = map->GetIdentity();
            }
            return fmt::format("<built-in method {} of {} object at {}>", method, Apply<PythonTypeNameGetter>(self->second), PrintedAddress(address));
        }
    }
    // Python names a function by its qualified name (<function Cycler.next at 0x...>)
    auto name = attributes->find("__qualname__");
    if (name == attributes->end())
    {
        name = attributes->find("__name__");
    }
    if (name != attributes->end() && IsStringValue(name->second))
    {
        return fmt::format("<function {} at {}>", AsString(name->second), PrintedAddress(address));
    }
    // A host callable, or an engine function without a Python name, prints nothing: its
    // Python repr would be the host's, with an address that differs on each run
    return std::string();
}

template<typename T>
struct IsStringType : std::false_type
{
};
template<typename CharT>
struct IsStringType<std::basic_string<CharT>> : std::true_type
{
};
template<typename CharT>
struct IsStringType<std::basic_string_view<CharT>> : std::true_type
{
};
template<typename T>
inline constexpr bool IsStringType_v = IsStringType<T>::value;

// Overflow-checked int64 arithmetic. Python integers are unbounded; a result outside int64
// raises OverflowError until a big-integer backend computes it (docs/tasks/0271).
inline bool AddOverflows(int64_t a, int64_t b, int64_t& result)
{
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_add_overflow(a, b, &result);
#else
    if ((b > 0 && a > std::numeric_limits<int64_t>::max() - b) || (b < 0 && a < std::numeric_limits<int64_t>::min() - b))
    {
        return true;
    }
    result = a + b;
    return false;
#endif
}

inline bool SubOverflows(int64_t a, int64_t b, int64_t& result)
{
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_sub_overflow(a, b, &result);
#else
    if ((b < 0 && a > std::numeric_limits<int64_t>::max() + b) || (b > 0 && a < std::numeric_limits<int64_t>::min() + b))
    {
        return true;
    }
    result = a - b;
    return false;
#endif
}

inline bool MulOverflows(int64_t a, int64_t b, int64_t& result)
{
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_mul_overflow(a, b, &result);
#else
    const auto maxVal = std::numeric_limits<int64_t>::max();
    const auto minVal = std::numeric_limits<int64_t>::min();
    bool overflows = false;
    if (a > 0)
    {
        overflows = b > 0 ? a > maxVal / b : b < minVal / a;
    }
    else
    {
        overflows = b > 0 ? a < minVal / b : (a != 0 && b < maxVal / a);
    }
    if (overflows)
    {
        return true;
    }
    result = a * b;
    return false;
#endif
}

// An int64 result that overflowed, computed again as a big integer (docs/tasks/0271). Cold and
// out of line, so that the int64 paths keep the code they had
JINJA2CPP_COLD_INLINE InternalValue PromoteInts(BigIntOp op, int64_t left, int64_t right)
{
    return BigIntBinary(op, left, right);
}

// The same of what a visitor got: `value` is the value it was visited in, or null where the visitor does not have it
template<typename T>
const char* OperandTypeName(const T& operand, const InternalValue* value)
{
    if constexpr (IsStringType_v<T>)
    {
        if (value && value->IsMarkup())
        {
            return "Markup";
        }
    }
    return PythonTypeName(operand);
}

struct UnaryOperation : BaseVisitor<InternalValue>
{
    // `operand`: the value visited, which the TypeError names
    UnaryOperation(UnaryExpression::Operation oper, const InternalValue& operand)
        : m_oper(oper)
        , m_operand(&operand)
    {
    }

    InternalValue operator()(int64_t val) const
    {
        switch (m_oper)
        {
        case jinja2::UnaryExpression::LogicalNot:
            return val == 0;
        case jinja2::UnaryExpression::UnaryPlus:
            return val;
        case jinja2::UnaryExpression::UnaryMinus:
            if (val == std::numeric_limits<int64_t>::min())
            {
                // Python's int grows past 64 bits (docs/tasks/0271)
                return PromoteInts(BigIntOp::Subtract, int64_t{ 0 }, val);
            }
            return -val;
        }
        return InternalValue();
    }

    InternalValue operator()(double val) const
    {
        switch (m_oper)
        {
        case jinja2::UnaryExpression::LogicalNot:
            return val == 0.0;
        case jinja2::UnaryExpression::UnaryPlus:
            return val;
        case jinja2::UnaryExpression::UnaryMinus:
            return -val;
        }
        return InternalValue();
    }

    // An integer outside int64 (docs/tasks/0270) is never zero; -x may fit int64 again
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    InternalValue operator()(const BigIntView& val) const
    {
        switch (m_oper)
        {
        case jinja2::UnaryExpression::LogicalNot:
            return false;
        case jinja2::UnaryExpression::UnaryPlus:
            return BigIntValue(val);
        case jinja2::UnaryExpression::UnaryMinus:
            return NegateBigInt(val);
        }
        return InternalValue();
    }

    // bool is an int subclass: -True is -1
    InternalValue operator()(bool val) const
    {
        if (m_oper == jinja2::UnaryExpression::LogicalNot)
        {
            return !val;
        }
        return this->operator()(static_cast<int64_t>(val));
    }

    // -x and +x of a host object: its __neg__ or __pos__; the TypeError below when it has none (docs/tasks/0381)
    JINJA2CPP_COLD_INLINE InternalValue operator()(const MapRef& val) const
    {
        if (const auto* hostObject = val.GetHostObject(); hostObject && m_oper != jinja2::UnaryExpression::LogicalNot)
        {
            const auto op = m_oper == jinja2::UnaryExpression::UnaryMinus ? HostOperator::Negative : HostOperator::Positive;
            if (auto result = host::OperateUnary(op, *hostObject))
            {
                return std::move(*result);
            }
        }
        return this->operator()<MapRef>(val);
    }

    template<typename T>
    InternalValue operator()(const T& val) const
    {
        const char* oper = m_oper == jinja2::UnaryExpression::UnaryMinus ? "-" : "+";
        using namespace std::string_literals;
        throw TemplateRuntimeError("bad operand type for unary "s + oper + ": '" + OperandTypeName(val, m_operand) + "'");
    }

    UnaryExpression::Operation m_oper;
    const InternalValue* m_operand;
};

// A visited operand as a value again, for a host object's __eq__ (IEngineHostObject::Equals). Strings
// are copied, as the host may keep its argument; an operand no host compares with (a renderer)
// is undefined
template<typename T>
InternalValue HostOperand(const T& val)
{
    if constexpr (std::is_same_v<T, ListRef> || std::is_same_v<T, MapRef>)
    {
        return InternalValue(val.ToAdapter());
    }
    else if constexpr (std::is_same_v<T, BigIntView>)
    {
        return BigIntValue(val);
    }
    else if constexpr (IsStringType_v<T>)
    {
        return InternalValue::FromText(std::basic_string_view<typename T::value_type>(val));
    }
    else if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, int64_t> || std::is_same_v<T, double> || std::is_same_v<T, NoneValue> || std::is_same_v<T, UndefinedValue> || std::is_same_v<T, KeyValuePair> || std::is_same_v<T, Callable>)
    {
        return InternalValue(val);
    }
    else
    {
        return InternalValue();
    }
}

// Binary arithmetic and comparison with Python semantics: bool is an int, int op int stays
// an int (overflow raises), `/` is true division, `//` and `%` floor, operands of unrelated
// types compare unequal and raise TypeError for everything else.
struct BinaryMathOperation : BaseVisitor<>
{
    using ResultType = InternalValue;

    explicit BinaryMathOperation(BinaryExpression::Operation oper, BinaryExpression::CompareType compType = BinaryExpression::CaseSensitive)
        : m_oper(oper)
        , m_compType(compType)
    {
    }

    // The values the operands were visited in, which live as long as the visit: the TypeError names them (OperandTypeName)
    void SetOperands(const InternalValue& left, const InternalValue& right) noexcept
    {
        m_left = &left;
        m_right = &right;
    }

    [[nodiscard]] bool IsComparison() const
    {
        return m_oper >= BinaryExpression::LogicalEq && m_oper <= BinaryExpression::LogicalLe;
    }

    [[nodiscard]] bool IsOrdering() const
    {
        return m_oper == BinaryExpression::LogicalLt || m_oper == BinaryExpression::LogicalLe || m_oper == BinaryExpression::LogicalGt || m_oper == BinaryExpression::LogicalGe;
    }

    [[nodiscard]] const char* OperatorName() const
    {
        switch (m_oper)
        {
        case BinaryExpression::Plus:
            return "+";
        case BinaryExpression::Minus:
            return "-";
        case BinaryExpression::Mul:
            return "*";
        case BinaryExpression::Div:
            return "/";
        case BinaryExpression::DivInteger:
            return "//";
        case BinaryExpression::DivRemainder:
            return "%";
        case BinaryExpression::Pow:
            return "** or pow()";
        case BinaryExpression::LogicalLt:
            return "<";
        case BinaryExpression::LogicalLe:
            return "<=";
        case BinaryExpression::LogicalGt:
            return ">";
        case BinaryExpression::LogicalGe:
            return ">=";
        default:
            return "?";
        }
    }

    // A str, list or tuple: `seq * n` repeats it. A range and a generator do not repeat
    template<typename T>
    [[nodiscard]] static bool IsRepeatable(const T& val)
    {
        if constexpr (IsStringType_v<T> || std::is_same_v<T, KeyValuePair>)
        {
            return true;
        }
        else if constexpr (std::is_same_v<T, ListRef>)
        {
            return !val.GetRangeInfo() && val.GetIteratorKind() == IteratorKind::None;
        }
        else
        {
            return false;
        }
    }

    // The TypeError of an operand pair the operator does not take. The template only gathers what
    // the message needs from the two types; the message is built out of line, so the thousands of
    // (left, right) pairs the visitors instantiate share one copy of it (docs/tasks/0709)
    template<typename L, typename R>
    [[noreturn]] void ThrowUnsupported(const L& left, const R& right) const
    {
        // An undefined item of a list reaches its own operator, which raises UndefinedError (docs/tasks/0720)
        ThrowIfUndefined(left);
        ThrowIfUndefined(right);
        // A list or tuple on the left concatenates as Python's sq_concat says it (a host object that
        // declined `+`, task 0582)
        bool leftConcatenates = false;
        if constexpr (std::is_same_v<L, ListRef>)
        {
            leftConcatenates = !left.GetRangeInfo() && left.GetIteratorKind() == IteratorKind::None;
        }
        // Python tries the left operand's sequence repeat, then the right's (docs/tasks/0420); an
        // int beyond int64 is an OverflowError there
        constexpr bool hasBigInt = std::is_same_v<L, BigIntView> || std::is_same_v<R, BigIntView>;
        ThrowUnsupportedOperands(m_oper, OperandTypeName(left, m_left), OperandTypeName(right, m_right), leftConcatenates, !hasBigInt && IsRepeatable(left), !hasBigInt && IsRepeatable(right));
    }

    template<typename T>
    static void ThrowIfUndefined(const T& operand)
    {
        if constexpr (std::is_same_v<T, UndefinedValue>)
        {
            if (operand.info)
            {
                ThrowUndefined(*operand.info);
            }
        }
    }

    // list.__add__ or tuple.__add__ of a right operand of another class: a group is a tuple there
    [[noreturn]] static void ThrowConcatenation(const char* leftType, const char* rightType);

    [[noreturn]] static void ThrowUnsupportedOperands(BinaryExpression::Operation oper,
                                                      const char* leftType,
                                                      const char* rightType,
                                                      bool leftConcatenates,
                                                      bool leftRepeats,
                                                      bool rightRepeats);

    // An operand of a set's `-` that is no list but iterates: a str's characters, a dict's keys
    template<typename T>
    [[nodiscard]] static std::optional<ListAdapter> SetOperandItems(const T& val)
    {
        if constexpr (std::is_same_v<T, MapRef>)
        {
            if (const auto* hostObject = val.GetHostObject())
            {
                // A host's dict or other iterable: the items it iterates, as Python's `-` reads them
                return hostObject->Iterate();
            }
            if (!val.GetObjectClass())
            {
                return ListAdapter::CreateAdapter(val.GetKeyValues());
            }
        }
        else if constexpr (IsStringType_v<T>)
        {
            bool isConverted = false;
            auto chars = ConvertToList(InternalValue(std::basic_string<typename T::value_type>(val)), isConverted, false);
            if (isConverted)
            {
                return chars;
            }
        }
        return std::nullopt;
    }
    // `set - str`, `dict - dict_keys`: the set of the set operand's difference (docs/tasks/0523)
    template<typename L, typename R>
    [[nodiscard]] JINJA2CPP_COLD_INLINE std::optional<ResultType> SetMinusIterable(const L& left, const R& right) const
    {
        if constexpr (std::is_same_v<L, ListRef>)
        {
            if (IsKeysOrItemsView(left))
            {
                if (auto items = SetOperandItems(right))
                {
                    return SetDifference(left, items->Ref());
                }
            }
        }
        else if constexpr (std::is_same_v<R, ListRef>)
        {
            if (IsKeysOrItemsView(right))
            {
                if (auto items = SetOperandItems(left))
                {
                    return SetDifference(items->Ref(), right);
                }
            }
        }
        return std::nullopt;
    }

    // Operands that have no operation in common: unequal, anything else is a TypeError
    template<typename L, typename R>
    [[nodiscard]] ResultType Mismatch(const L& left, const R& right) const
    {
        if (m_oper == BinaryExpression::DivRemainder && IsStringType_v<L>)
        {
            return PercentFormat(left, right);
        }
        if constexpr (std::is_same_v<L, ListRef> || std::is_same_v<R, ListRef>)
        {
            if (m_oper == BinaryExpression::Minus)
            {
                if (auto result = SetMinusIterable(left, right))
                {
                    return std::move(*result);
                }
            }
        }
        if constexpr (std::is_same_v<L, MapRef> || std::is_same_v<R, MapRef>)
        {
            // One flag test on the way through; everything for a host object is out of line
            if (IsHostOperand(left) || IsHostOperand(right))
            {
                if (auto result = HostMismatch(left, right))
                {
                    return std::move(*result);
                }
            }
        }
        if (m_oper == BinaryExpression::LogicalEq)
        {
            return false;
        }
        if (m_oper == BinaryExpression::LogicalNe)
        {
            return true;
        }
        ThrowUnsupported(left, right);
    }

    // Whether an operand of == or != is a host object, which then decides (HostCompare)
    template<typename L, typename R>
    [[nodiscard]] bool HasHostOperand(const L& left, const R& right) const
    {
        if (m_oper != BinaryExpression::LogicalEq && m_oper != BinaryExpression::LogicalNe)
        {
            return false;
        }
        bool result = false;
        if constexpr (std::is_same_v<L, MapRef>)
        {
            result = left.IsHost();
        }
        if constexpr (std::is_same_v<R, MapRef>)
        {
            result = result || right.IsHost();
        }
        return result;
    }

    template<typename T>
    [[nodiscard]] static bool IsHostOperand(const T& val)
    {
        if constexpr (std::is_same_v<T, MapRef>)
        {
            return val.IsHost();
        }
        else
        {
            return false;
        }
    }

    // The operation of a host object with another operand, when one of them is a host object:
    // == and != (HostCompare), else the operation of a host list or tuple on the engine's own
    // list. Out of line and cold, as the operands of a hot loop are never hosts (docs/tasks/0353)
    template<typename L, typename R>
    [[nodiscard]] JINJA2CPP_COLD_INLINE std::optional<InternalValue> HostMismatch(const L& left, const R& right) const
    {
        if (m_oper == BinaryExpression::LogicalEq || m_oper == BinaryExpression::LogicalNe)
        {
            return HostCompare(left, right);
        }
        if (auto result = HostSequenceOperation(left, right))
        {
            return result;
        }
        return HostOperation(left, right);
    }

    // The host operator of an operation of the template, nullopt for one no host answers
    [[nodiscard]] std::optional<HostOperator> ToHostOperator() const
    {
        switch (m_oper)
        {
        case BinaryExpression::Plus:
            return HostOperator::Add;
        case BinaryExpression::Minus:
            return HostOperator::Subtract;
        case BinaryExpression::Mul:
            return HostOperator::Multiply;
        case BinaryExpression::Div:
            return HostOperator::TrueDivide;
        case BinaryExpression::DivInteger:
            return HostOperator::FloorDivide;
        case BinaryExpression::DivRemainder:
            return HostOperator::Remainder;
        case BinaryExpression::Pow:
            return HostOperator::Power;
        case BinaryExpression::LogicalLt:
            return HostOperator::Less;
        case BinaryExpression::LogicalLe:
            return HostOperator::LessEqual;
        case BinaryExpression::LogicalGt:
            return HostOperator::Greater;
        case BinaryExpression::LogicalGe:
            return HostOperator::GreaterEqual;
        default:
            return std::nullopt;
        }
    }

    // A string operand of an operation a host object answers: lowered under ignore_case, as Jinja2 hands the
    // host's __lt__ the str.lower() of a key
    template<typename T>
    [[nodiscard]] InternalValue HostOperationOperand(const T& val) const
    {
        if constexpr (IsStringType_v<T>)
        {
            if (m_compType != BinaryExpression::CaseSensitive)
            {
                using CharT = typename T::value_type;
                std::basic_string<CharT> lowered;
                if constexpr (std::is_same_v<CharT, char>)
                {
                    jinja2::detail::LowerUtf8(std::string_view(val), lowered);
                }
                else
                {
                    jinja2::detail::LowerWideUnicode(std::wstring_view(val), lowered);
                }
                return InternalValue(std::move(lowered));
            }
        }
        return HostOperand(val);
    }

    // `+ - * / // % **` and the orderings with a host object on either side: the left operand's method, then
    // the right operand's reflected one (host::Operate); nullopt when both decline, for the TypeError.
    // Out of line and cold like HostCompare
    template<typename L, typename R>
    [[nodiscard]] JINJA2CPP_COLD_INLINE std::optional<InternalValue> HostOperation(const L& left, const R& right) const
    {
        const auto op = ToHostOperator();
        if (!op)
        {
            return std::nullopt;
        }
        const IEngineHostObject* leftHost = nullptr;
        const IEngineHostObject* rightHost = nullptr;
        if constexpr (std::is_same_v<L, MapRef>)
        {
            leftHost = left.GetHostObject();
        }
        if constexpr (std::is_same_v<R, MapRef>)
        {
            rightHost = right.GetHostObject();
        }
        return host::Operate(*op, leftHost, HostOperationOperand(left), rightHost, HostOperationOperand(right));
    }

    // == or != with a host object on either side (host::Equal). Out of line and cold: inlined,
    // it grew every Mismatch past GCC's budget for the loops that compare (docs/tasks/0352)
    template<typename L, typename R>
    [[nodiscard]] JINJA2CPP_COLD_INLINE ResultType HostCompare(const L& left, const R& right) const
    {
        const IEngineHostObject* leftHost = nullptr;
        const IEngineHostObject* rightHost = nullptr;
        if constexpr (std::is_same_v<L, MapRef>)
        {
            leftHost = left.GetHostObject();
        }
        if constexpr (std::is_same_v<R, MapRef>)
        {
            rightHost = right.GetHostObject();
        }
        if (const auto viewEqual = HostViewEqual(left, right))
        {
            return (m_oper == BinaryExpression::LogicalEq) == *viewEqual;
        }
        const bool equal = host::Equal(leftHost, HostOperand(left), rightHost, HostOperand(right));
        return m_oper == BinaryExpression::LogicalEq ? equal : !equal;
    }

    // A host's dict_keys or dict_items (a Python module's dict) and a set-like view of the engine,
    // which goes to the host as a list: Python compares the two as sets, by length and then by
    // the lookup of each item of one in the other (docs/tasks/0496)
    template<typename L, typename R>
    [[nodiscard]] static std::optional<bool> HostViewEqual(const L& left, const R& right)
    {
        if constexpr (std::is_same_v<L, MapRef> && std::is_same_v<R, ListRef>)
        {
            return HostViewEqual(right, left);
        }
        else if constexpr (std::is_same_v<L, ListRef> && std::is_same_v<R, MapRef>)
        {
            const auto* host = right.GetHostObject();
            if (!host || !IsSetView(left))
            {
                return std::nullopt;
            }
            const std::string_view type = host->TypeName();
            if (type != "dict_keys" && type != "dict_items")
            {
                return std::nullopt;
            }
            if (host->Len() != left.GetSize())
            {
                return false;
            }
            // Each item of the engine's view in the host's, which looks it up as Python does
            for (const auto& item : left)
            {
                const auto found = host->Contains(item);
                if (!found)
                {
                    return std::nullopt;
                }
                if (!*found)
                {
                    return false;
                }
            }
            return true;
        }
        else
        {
            return std::nullopt;
        }
    }

    // A host list or tuple as a list of the engine (host::AsSequence); nullopt for every other operand
    template<typename T>
    [[nodiscard]] static std::optional<ListAdapter> HostSequence(const T& val)
    {
        if constexpr (std::is_same_v<T, MapRef>)
        {
            if (val.IsHost())
            {
                if (auto sequence = host::AsSequence(*val.GetHostObject()))
                {
                    return sequence;
                }
                // A host's dict_keys or dict_items takes the operations of the engine's own view (`-`)
                return host::AsSetView(*val.GetHostObject());
            }
        }
        return std::nullopt;
    }

    // An operation other than == and != with a host list or tuple on either side, as on the
    // engine's own list (IEngineHostObject::IsSequence); nullopt when neither operand is one
    template<typename L, typename R>
    [[nodiscard]] JINJA2CPP_COLD_INLINE std::optional<InternalValue> HostSequenceOperation(const L& left, const R& right) const
    {
        auto leftList = HostSequence(left);
        auto rightList = HostSequence(right);
        if (!leftList && !rightList)
        {
            return std::nullopt;
        }
        InternalValue leftValue = leftList ? InternalValue(std::move(*leftList)) : HostOperand(left);
        InternalValue rightValue = rightList ? InternalValue(std::move(*rightList)) : HostOperand(right);
        // A string operand is rebuilt from its text; the TypeError names a Markup
        leftValue.SetMarkup(!leftList && m_left && m_left->IsMarkup());
        rightValue.SetMarkup(!rightList && m_right && m_right->IsMarkup());
        return Apply2<BinaryMathOperation>(leftValue, rightValue, m_oper, m_compType);
    }

    // printf-style `str % args` is task 0020's; until it lands the result is empty
    template<typename L, typename R>
    [[nodiscard]] ResultType PercentFormat(const L& /*format*/, const R& /*args*/) const
    {
        return InternalValue();
    }

    // Maps a three-way comparison result (-1, 0, 1; 2 for unordered NaN) to the operator
    [[nodiscard]] ResultType FromCompare(int cmp) const
    {
        switch (m_oper)
        {
        case BinaryExpression::LogicalEq:
            return cmp == 0;
        case BinaryExpression::LogicalNe:
            return cmp != 0;
        case BinaryExpression::LogicalLt:
            return cmp == -1;
        case BinaryExpression::LogicalLe:
            return cmp == -1 || cmp == 0;
        case BinaryExpression::LogicalGt:
            return cmp == 1;
        case BinaryExpression::LogicalGe:
            return cmp == 1 || cmp == 0;
        default:
            return InternalValue();
        }
    }

    // Python compares int and float exactly, not by converting the int to a double
    static int CompareIntDouble(int64_t left, double right)
    {
        if (std::isnan(right))
        {
            return 2;
        }
        if (right >= 9223372036854775808.0)
        {
            return -1;
        }
        if (right < -9223372036854775808.0)
        {
            return 1;
        }
        double whole = 0;
        const double frac = std::modf(right, &whole);
        const auto rightWhole = static_cast<int64_t>(whole);
        if (left != rightWhole)
        {
            return left < rightWhole ? -1 : 1;
        }
        return frac > 0 ? -1 : (frac < 0 ? 1 : 0);
    }

    ResultType operator()(double left, double right) const
    {
        switch (m_oper)
        {
        case jinja2::BinaryExpression::Plus:
            return left + right;
        case jinja2::BinaryExpression::Minus:
            return left - right;
        case jinja2::BinaryExpression::Mul:
            return left * right;
        case jinja2::BinaryExpression::Div:
            if (right == 0.0)
            {
                throw TemplateRuntimeError("float division by zero");
            }
            return left / right;
        case jinja2::BinaryExpression::DivRemainder:
        {
            if (right == 0.0)
            {
                throw TemplateRuntimeError("float modulo by zero");
            }
            double mod = 0;
            FloatDivMod(left, right, mod);
            return mod;
        }
        case jinja2::BinaryExpression::DivInteger:
        {
            if (right == 0.0)
            {
                throw TemplateRuntimeError("float floor division by zero");
            }
            double mod = 0;
            return FloatDivMod(left, right, mod);
        }
        case jinja2::BinaryExpression::Pow:
        {
            if (left == 0.0 && right < 0)
            {
                throw TemplateRuntimeError("0.0 cannot be raised to a negative power");
            }
            // Python gives a complex number, which the engine has none of (docs/tasks/0745)
            if (left < 0 && std::isfinite(left) && std::isfinite(right) && right != std::trunc(right))
            {
                throw TemplateRuntimeError("a negative number cannot be raised to a fractional power: the result is a complex number");
            }
            const double result = std::pow(left, right);
            if (std::isinf(result) && std::isfinite(left) && std::isfinite(right))
            {
                throw TemplateRuntimeError("(34, 'Numerical result out of range')");
            }
            return result;
        }
        case jinja2::BinaryExpression::LogicalEq:
            return left == right;
        case jinja2::BinaryExpression::LogicalNe:
            return left != right;
        case jinja2::BinaryExpression::LogicalGt:
            return left > right;
        case jinja2::BinaryExpression::LogicalLt:
            return left < right;
        case jinja2::BinaryExpression::LogicalGe:
            return left >= right;
        case jinja2::BinaryExpression::LogicalLe:
            return left <= right;
        default:
            return InternalValue();
        }
    }

    // CPython's _float_div_mod: returns the floored quotient, stores the modulo (sign of the divisor)
    static double FloatDivMod(double left, double right, double& mod)
    {
        mod = std::fmod(left, right);
        double div = (left - mod) / right;
        if (mod != 0.0)
        {
            if ((right < 0) != (mod < 0))
            {
                mod += right;
                div -= 1.0;
            }
        }
        else
        {
            mod = std::copysign(0.0, right);
        }

        if (div == 0.0)
        {
            return std::copysign(0.0, left / right);
        }
        double floorDiv = std::floor(div);
        if (div - floorDiv > 0.5)
        {
            floorDiv += 1.0;
        }
        return floorDiv;
    }

    // int ** int is an int unless the exponent is negative
    static ResultType IntegerPow(int64_t base, int64_t exp)
    {
        if (exp < 0)
        {
            if (base == 0)
            {
                throw TemplateRuntimeError("0.0 cannot be raised to a negative power");
            }
            return std::pow(static_cast<double>(base), static_cast<double>(exp));
        }

        // Past int64 the result is a big integer, computed again from the start (docs/tasks/0271)
        const int64_t origBase = base;
        const int64_t origExp = exp;
        int64_t result = 1;
        while (exp != 0)
        {
            if ((exp & 1) != 0 && MulOverflows(result, base, result))
            {
                return PromoteInts(BigIntOp::Power, origBase, origExp);
            }
            exp >>= 1;
            // Squaring only matters while bits remain; once it overflows, so would the result
            if (exp != 0 && MulOverflows(base, base, base))
            {
                return PromoteInts(BigIntOp::Power, origBase, origExp);
            }
        }
        return result;
    }

    // Python's // on ints: the floored quotient
    static ResultType IntegerFloorDiv(int64_t left, int64_t right)
    {
        if (right == 0)
        {
            throw TemplateRuntimeError("integer division or modulo by zero");
        }
        if (right == -1 && left == std::numeric_limits<int64_t>::min())
        {
            return PromoteInts(BigIntOp::FloorDivide, left, right);
        }
        int64_t quot = left / right;
        if (left % right != 0 && (left < 0) != (right < 0))
        {
            --quot;
        }
        return quot;
    }

    // Python's % on ints
    static int64_t IntegerRemainder(int64_t left, int64_t right)
    {
        if (right == 0)
        {
            throw TemplateRuntimeError("integer modulo by zero");
        }
        if (right == -1)
        {
            return 0;
        }
        // Python's % takes the sign of the divisor
        int64_t rem = left % right;
        if (rem != 0 && (rem < 0) != (right < 0))
        {
            rem += right;
        }
        return rem;
    }

    // Forced inline too: an out-of-line copy from one translation unit served every visit (0318 cost +0.9% on int_arith)
    JINJA2CPP_HOT_INLINE ResultType operator()(int64_t left, int64_t right) const { return ApplyToInts(left, right); }

    // The int64_t overload, forced inline into ApplyToNumbers and BinaryExpression::ApplyInline (the fast path of every binary operator)
    [[nodiscard]] JINJA2CPP_HOT_INLINE ResultType ApplyToInts(int64_t left, int64_t right) const
    {
        int64_t result = 0;
        switch (m_oper)
        {
        case jinja2::BinaryExpression::Plus:
            if (AddOverflows(left, right, result))
            {
                return PromoteInts(BigIntOp::Add, left, right);
            }
            return result;
        case jinja2::BinaryExpression::Minus:
            if (SubOverflows(left, right, result))
            {
                return PromoteInts(BigIntOp::Subtract, left, right);
            }
            return result;
        case jinja2::BinaryExpression::Mul:
            if (MulOverflows(left, right, result))
            {
                return PromoteInts(BigIntOp::Multiply, left, right);
            }
            return result;
        case jinja2::BinaryExpression::DivInteger:
            return IntegerFloorDiv(left, right);
        case jinja2::BinaryExpression::DivRemainder:
            return IntegerRemainder(left, right);
        case jinja2::BinaryExpression::Pow:
            return IntegerPow(left, right);
        case jinja2::BinaryExpression::Div:
            if (right == 0)
            {
                throw TemplateRuntimeError("division by zero");
            }
            return static_cast<double>(left) / static_cast<double>(right);
        case jinja2::BinaryExpression::LogicalEq:
        case jinja2::BinaryExpression::LogicalNe:
        case jinja2::BinaryExpression::LogicalGt:
        case jinja2::BinaryExpression::LogicalLt:
        case jinja2::BinaryExpression::LogicalGe:
        case jinja2::BinaryExpression::LogicalLe:
            return FromCompare(left < right ? -1 : (left > right ? 1 : 0));
        default:
            return InternalValue();
        }
    }

    ResultType operator()(int64_t left, double right) const
    {
        if (IsComparison())
        {
            return FromCompare(CompareIntDouble(left, right));
        }
        return this->operator()(static_cast<double>(left), right);
    }

    ResultType operator()(double left, int64_t right) const
    {
        if (IsComparison())
        {
            // CompareIntDouble takes the integer first: swap, then negate the order
            const int cmp = CompareIntDouble(right, left); // NOLINT(readability-suspicious-call-argument)
            return FromCompare(cmp == 2 ? 2 : -cmp);
        }
        return this->operator()(left, static_cast<double>(right));
    }

    // An integer outside int64 (docs/tasks/0270). Comparisons are exact: a big integer is
    // outside int64, so against an int only its sign matters. `/` divides as floats, as int / int
    // does; any other arithmetic goes to the big-integer backend (BigIntBinary)
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    ResultType operator()(const BigIntView& left, const BigIntView& right) const
    {
        if (IsComparison())
        {
            return FromCompare(CompareBigInts(left, right));
        }
        return BigIntArithmetic(left, right, false);
    }
    ResultType operator()(const BigIntView& left, int64_t right) const
    {
        if (IsComparison())
        {
            return FromCompare(left.Sign());
        }
        return BigIntArithmetic(left, right, right == 0);
    }
    ResultType operator()(int64_t left, const BigIntView& right) const
    {
        if (IsComparison())
        {
            return FromCompare(-right.Sign());
        }
        return BigIntArithmetic(left, right, false);
    }
    ResultType operator()(const BigIntView& left, bool right) const { return this->operator()(left, static_cast<int64_t>(right)); }
    ResultType operator()(bool left, const BigIntView& right) const { return this->operator()(static_cast<int64_t>(left), right); }
    ResultType operator()(const BigIntView& left, double right) const
    {
        if (IsComparison())
        {
            return FromCompare(CompareBigIntDouble(left, right));
        }
        return this->operator()(BigIntToDouble(left), right);
    }
    ResultType operator()(double left, const BigIntView& right) const
    {
        if (IsComparison())
        {
            const int cmp = CompareBigIntDouble(right, left);
            return FromCompare(cmp == 2 ? 2 : -cmp);
        }
        return this->operator()(left, BigIntToDouble(right));
    }

    // int op int where an operand is outside int64; rightIsZero for the division errors
    template<typename L, typename R>
    [[nodiscard]] ResultType BigIntArithmetic(const L& left, const R& right, bool rightIsZero) const
    {
        switch (m_oper)
        {
        case jinja2::BinaryExpression::Div:
            if (rightIsZero)
            {
                throw TemplateRuntimeError("division by zero");
            }
            return ToDouble(left) / ToDouble(right);
        case jinja2::BinaryExpression::DivInteger:
            if (rightIsZero)
            {
                throw TemplateRuntimeError("integer division or modulo by zero");
            }
            return BigIntBinary(BigIntOp::FloorDivide, left, right);
        case jinja2::BinaryExpression::DivRemainder:
            if (rightIsZero)
            {
                throw TemplateRuntimeError("integer modulo by zero");
            }
            return BigIntBinary(BigIntOp::Remainder, left, right);
        case jinja2::BinaryExpression::Plus:
            return BigIntBinary(BigIntOp::Add, left, right);
        case jinja2::BinaryExpression::Minus:
            return BigIntBinary(BigIntOp::Subtract, left, right);
        case jinja2::BinaryExpression::Mul:
            return BigIntBinary(BigIntOp::Multiply, left, right);
        case jinja2::BinaryExpression::Pow:
            return BigIntBinary(BigIntOp::Power, left, right);
        default:
            ThrowUnsupported(left, right);
        }
    }

    static double ToDouble(int64_t val) { return static_cast<double>(val); }
    static double ToDouble(const BigIntView& val) { return BigIntToDouble(val); }

    // bool is an int subclass in Python: True + 1 == 2, True == 1
    ResultType operator()(bool left, bool right) const { return this->operator()(static_cast<int64_t>(left), static_cast<int64_t>(right)); }
    ResultType operator()(bool left, int64_t right) const { return this->operator()(static_cast<int64_t>(left), right); }
    ResultType operator()(int64_t left, bool right) const { return this->operator()(left, static_cast<int64_t>(right)); }
    ResultType operator()(bool left, double right) const { return this->operator()(static_cast<int64_t>(left), right); }
    ResultType operator()(double left, bool right) const { return this->operator()(left, static_cast<int64_t>(right)); }

    template<typename CharT>
    ResultType operator()(const std::basic_string<CharT>& left, const std::basic_string<CharT>& right) const
    {
        return ProcessStrings(std::basic_string_view<CharT>(left), std::basic_string_view<CharT>(right));
    }

    template<typename CharT1, typename CharT2>
    std::enable_if_t<!std::is_same_v<CharT1, CharT2>, ResultType> operator()(const std::basic_string<CharT1>& left, const std::basic_string<CharT2>& right) const
    {
        auto rightStr = ConvertString<std::basic_string<CharT1>>(right);
        return ProcessStrings(std::basic_string_view<CharT1>(left), std::basic_string_view<CharT1>(rightStr));
    }

    template<typename CharT>
    ResultType operator()(const std::basic_string_view<CharT>& left, const std::basic_string<CharT>& right) const
    {
        return ProcessStrings(left, std::basic_string_view<CharT>(right));
    }

    template<typename CharT1, typename CharT2>
    std::enable_if_t<!std::is_same_v<CharT1, CharT2>, ResultType> operator()(const std::basic_string_view<CharT1>& left, const std::basic_string<CharT2>& right) const
    {
        auto rightStr = ConvertString<std::basic_string<CharT1>>(right);
        return ProcessStrings(left, std::basic_string_view<CharT1>(rightStr));
    }

    template<typename CharT>
    ResultType operator()(const std::basic_string<CharT>& left, const std::basic_string_view<CharT>& right) const
    {
        return ProcessStrings(std::basic_string_view<CharT>(left), right);
    }

    template<typename CharT1, typename CharT2>
    std::enable_if_t<!std::is_same_v<CharT1, CharT2>, ResultType> operator()(const std::basic_string<CharT1>& left, const std::basic_string_view<CharT2>& right) const
    {
        auto rightStr = ConvertString<std::basic_string<CharT1>>(right);
        return ProcessStrings(std::basic_string_view<CharT1>(left), std::basic_string_view<CharT1>(rightStr));
    }

    template<typename CharT>
    ResultType operator()(const std::basic_string_view<CharT>& left, const std::basic_string_view<CharT>& right) const
    {
        return ProcessStrings(left, right);
    }

    template<typename CharT1, typename CharT2>
    std::enable_if_t<!std::is_same_v<CharT1, CharT2>, ResultType> operator()(const std::basic_string_view<CharT1>& left, const std::basic_string_view<CharT2>& right) const
    {
        auto rightStr = ConvertString<std::basic_string<CharT1>>(right);
        return ProcessStrings(left, std::basic_string_view<CharT1>(rightStr));
    }

    // str * int and int * str repeat the string
    template<typename S>
    std::enable_if_t<IsStringType_v<S>, ResultType> operator()(const S& left, int64_t right) const
    {
        return RepeatString(left, right, left, right);
    }
    template<typename S>
    std::enable_if_t<IsStringType_v<S>, ResultType> operator()(int64_t left, const S& right) const
    {
        return RepeatString(right, left, left, right);
    }
    template<typename S>
    std::enable_if_t<IsStringType_v<S>, ResultType> operator()(const S& left, bool right) const
    {
        return RepeatString(left, static_cast<int64_t>(right), left, right);
    }
    template<typename S>
    std::enable_if_t<IsStringType_v<S>, ResultType> operator()(bool left, const S& right) const
    {
        return RepeatString(right, static_cast<int64_t>(left), left, right);
    }

    // A repeat count outside int64 cannot be an index (Python's OverflowError)
    template<typename S>
    std::enable_if_t<IsStringType_v<S>, ResultType> operator()(const S& left, const BigIntView& right) const
    {
        return RepeatBig(left, right);
    }
    template<typename S>
    std::enable_if_t<IsStringType_v<S>, ResultType> operator()(const BigIntView& left, const S& right) const
    {
        return RepeatBig(left, right);
    }
    ResultType operator()(const ListRef& left, const BigIntView& right) const { return RepeatBig(left, right); }
    ResultType operator()(const BigIntView& left, const ListRef& right) const { return RepeatBig(left, right); }
    ResultType operator()(const KeyValuePair& left, const BigIntView& right) const { return RepeatBig(left, right); }
    ResultType operator()(const BigIntView& left, const KeyValuePair& right) const { return RepeatBig(left, right); }

    template<typename L, typename R>
    [[nodiscard]] ResultType RepeatBig(const L& left, const R& right) const
    {
        if (m_oper != jinja2::BinaryExpression::Mul)
        {
            return Mismatch(left, right);
        }
        ThrowIndexOverflow();
    }

    template<typename S, typename L, typename R>
    [[nodiscard]] ResultType RepeatString(const S& str, const int64_t count, const L& left, const R& right) const
    {
        if (m_oper != jinja2::BinaryExpression::Mul)
        {
            return Mismatch(left, right);
        }

        using CharT = typename S::value_type;
        const std::basic_string_view<CharT> text(str);
        if (count <= 0 || text.empty())
        {
            return InternalValue::FromText(std::basic_string_view<CharT>());
        }
        if (static_cast<uint64_t>(count) > jinja2::detail::t_renderLimits.maxSequenceSize / text.size())
        {
            if (jinja2::detail::t_renderLimits.maxSequenceSize == MaxSequenceSize)
            {
                throw ResourceLimitError("repeated string is too long");
            }
            // The length may not fit in 64 bits
            ThrowSequenceTooLong(static_cast<uint64_t>(count) > UINT64_MAX / text.size() ? UINT64_MAX : text.size() * static_cast<uint64_t>(count),
                                 "a repeated string");
        }
        // Copies the text once, then doubles what is written: log2(count) copies, not count
        return InternalValue::MakeText<CharT>(text.size() * static_cast<size_t>(count), [text](Span<CharT> chars) {
            std::copy(text.begin(), text.end(), chars.begin());
            for (size_t done = text.size(); done < chars.size();)
            {
                const auto n = std::min(done, chars.size() - done);
                std::copy_n(chars.begin(), n, chars.begin() + static_cast<std::ptrdiff_t>(done));
                done += n;
            }
        });
    }

    template<typename CharT>
    [[nodiscard]] ResultType ProcessStrings(const std::basic_string_view<CharT>& left, const std::basic_string_view<CharT>& right) const
    {
        ResultType result;

        switch (m_oper)
        {
        case jinja2::BinaryExpression::Plus:
            CheckSequenceSize(uint64_t{ left.size() } + right.size(), "a string");
            result = InternalValue::FromText<CharT>({ left, right });
            break;
        case jinja2::BinaryExpression::LogicalEq:
            result = m_compType == BinaryExpression::CaseSensitive ? left == right : jinja2::detail::CompareIgnoreCase(left, right) == 0;
            break;
        case jinja2::BinaryExpression::LogicalNe:
            result = m_compType == BinaryExpression::CaseSensitive ? left != right : jinja2::detail::CompareIgnoreCase(left, right) != 0;
            break;
        case jinja2::BinaryExpression::LogicalGt:
            result = m_compType == BinaryExpression::CaseSensitive ? left > right : jinja2::detail::CompareIgnoreCase(left, right) > 0;
            break;
        case jinja2::BinaryExpression::LogicalLt:
            result = m_compType == BinaryExpression::CaseSensitive ? left < right : jinja2::detail::CompareIgnoreCase(left, right) < 0;
            break;
        case jinja2::BinaryExpression::LogicalGe:
            result = m_compType == BinaryExpression::CaseSensitive ? left >= right : jinja2::detail::CompareIgnoreCase(left, right) >= 0;
            break;
        case jinja2::BinaryExpression::LogicalLe:
            result = m_compType == BinaryExpression::CaseSensitive ? left <= right : jinja2::detail::CompareIgnoreCase(left, right) <= 0;
            break;
        case jinja2::BinaryExpression::DivRemainder:
            result = PercentFormat(left, right);
            break;
        default:
            ThrowUnsupported(left, right);
        }

        // A comparison may have read both to the end of the shorter one; what makes a string counts it (StringObject::Make).
        // A short one is less than what a loop counts for the item it is made for. Counted last, where no operand is
        // kept for later
        constexpr std::size_t shortText = 64;
        if (right.size() > shortText)
        {
            CountWork(std::min(left.size(), right.size()));
        }
        return result;
    }

    // A dictsort pair compares, concatenates and repeats as the 2-tuple (key, value). Only the
    // operands a tuple has operations with get an overload: a template over every alternative
    // grows this visitor enough that GCC stops inlining int op int into the evaluator
    ResultType operator()(const KeyValuePair& left, const KeyValuePair& right) const
    {
        const auto leftTuple = PairAsTuple(left);
        const auto rightTuple = PairAsTuple(right);
        return this->operator()(static_cast<const ListRef&>(leftTuple.Ref()), static_cast<const ListRef&>(rightTuple.Ref()));
    }
    ResultType operator()(const KeyValuePair& left, const ListRef& right) const
    {
        const auto tuple = PairAsTuple(left);
        return this->operator()(static_cast<const ListRef&>(tuple.Ref()), right);
    }
    ResultType operator()(const ListRef& left, const KeyValuePair& right) const
    {
        const auto tuple = PairAsTuple(right);
        return this->operator()(left, static_cast<const ListRef&>(tuple.Ref()));
    }
    ResultType operator()(const KeyValuePair& left, int64_t right) const { return RepeatList(PairAsTuple(left).Ref(), right, left, right); }
    ResultType operator()(int64_t left, const KeyValuePair& right) const { return RepeatList(PairAsTuple(right).Ref(), left, left, right); }
    ResultType operator()(const KeyValuePair& left, bool right) const { return RepeatList(PairAsTuple(left).Ref(), static_cast<int64_t>(right), left, right); }
    ResultType operator()(bool left, const KeyValuePair& right) const { return RepeatList(PairAsTuple(right).Ref(), static_cast<int64_t>(left), left, right); }

    ResultType operator()(const ListRef& left, const ListRef& right) const // NOLINT(readability-function-cognitive-complexity): score 34, kept whole (task 0600)
    {
        if (left.GetIteratorKind() != IteratorKind::None || right.GetIteratorKind() != IteratorKind::None)
        {
            return IteratorOperands(left, right);
        }
        if (left.IsRange() || right.IsRange())
        {
            return RangeOperands(left, right);
        }
        // A list and a tuple are never equal and do not combine
        if (left.IsTuple() != right.IsTuple())
        {
            if (m_oper == jinja2::BinaryExpression::Plus)
            {
                ThrowConcatenation(PythonTypeName(left), PythonTypeName(right));
            }
            return Mismatch(left, right);
        }

        if (m_oper == jinja2::BinaryExpression::Plus)
        {
            InternalValueList values;
            ReserveHint(values, left.GetSize().value_or(0) + right.GetSize().value_or(0));
            for (const auto& v : left)
            {
                values.push_back(v);
            }
            for (const auto& v : right)
            {
                values.push_back(v);
            }
            auto result = ListAdapter::CreateAdapter(std::move(values));
            if (left.IsTuple())
            {
                result.MarkAsTuple();
            }
            return result;
        }

        if (!IsComparison())
        {
            ThrowUnsupported(left, right);
        }
        // Python compares an item with itself as equal without looking into it; nested lists
        // recurse once per level, so a deep one stops with RecursionLimitError
        if (left.GetIdentity() == right.GetIdentity())
        {
            return FromCompare(0);
        }
        CheckStack();
        // Lists of different lengths are unequal without their items being compared, as in
        // Python, which matters where an item refuses == (docs/tasks/0484)
        if (m_oper == BinaryExpression::LogicalEq || m_oper == BinaryExpression::LogicalNe)
        {
            const auto leftSize = left.GetSize();
            const auto rightSize = right.GetSize();
            if (leftSize && rightSize && *leftSize != *rightSize)
            {
                return m_oper == BinaryExpression::LogicalNe;
            }
        }

        // Lexicographic, as Python: the first differing item decides, else the length.
        // Case folding (the filters' case_sensitive=false) applies to a top-level string
        // only, as Jinja2's ignore_case: items inside lists and tuples compare as they are
        auto l = left.begin();
        auto r = right.begin();
        for (; l != left.end() && r != right.end(); ++l, ++r)
        {
            if (CheckItemsCompare(*l, *r) || ConvertToBool(Apply2<BinaryMathOperation>(*l, *r, BinaryExpression::LogicalEq)))
            {
                continue;
            }
            if (m_oper == BinaryExpression::LogicalEq)
            {
                return false;
            }
            if (m_oper == BinaryExpression::LogicalNe)
            {
                return true;
            }
            return Apply2<BinaryMathOperation>(*l, *r, m_oper);
        }
        const bool leftDone = l == left.end();
        const bool rightDone = r == right.end();
        return FromCompare(leftDone && rightDone ? 0 : (leftDone ? -1 : 1));
    }

    // list * int repeats the list
    ResultType operator()(const ListRef& left, int64_t right) const { return RepeatList(left, right, left, right); }
    ResultType operator()(int64_t left, const ListRef& right) const { return RepeatList(right, left, left, right); }
    ResultType operator()(const ListRef& left, bool right) const { return RepeatList(left, static_cast<int64_t>(right), left, right); }
    ResultType operator()(bool left, const ListRef& right) const { return RepeatList(right, static_cast<int64_t>(left), left, right); }

    // A generator or reversed() iterator (docs/tasks/0387) equals only itself and has no
    // other operation; a list or tuple on the left names itself, as list.__add__ does
    [[nodiscard]] ResultType IteratorOperands(const ListRef& left, const ListRef& right) const
    {
        if (IsSetView(left) && IsSetView(right))
        {
            return SetViewOperands(left, right);
        }
        // `-` of a dict_keys or dict_items view and any iterable is a set (docs/tasks/0523)
        if (m_oper == jinja2::BinaryExpression::Minus && (IsKeysOrItemsView(left) || IsKeysOrItemsView(right)))
        {
            return SetDifference(left, right);
        }
        // A dict_values view, too, equals only itself (docs/tasks/0489)
        if (m_oper == jinja2::BinaryExpression::LogicalEq || m_oper == jinja2::BinaryExpression::LogicalNe)
        {
            return (left.GetIdentity() == right.GetIdentity()) == (m_oper == jinja2::BinaryExpression::LogicalEq);
        }
        if (m_oper == jinja2::BinaryExpression::Plus && left.GetIteratorKind() == IteratorKind::None)
        {
            ThrowConcatenation(PythonTypeName(left), PythonTypeName(right));
        }
        ThrowUnsupported(left, right);
    }

    // dict_keys and dict_items are sets in Python: two of them compare as sets do, whatever
    // their kinds, by length and then by the lookup of one's items in the other (docs/tasks/0489)
    [[nodiscard]] static bool IsSetView(const ListRef& list) { return IsSetKind(list.GetIteratorKind()); }
    // A dict_keys or dict_items view, whose `-` takes any iterable; a set's takes only a set (docs/tasks/0523)
    [[nodiscard]] static bool IsKeysOrItemsView(const ListRef& list) { return IsSetView(list) && list.GetIteratorKind() != IteratorKind::Set; }
    [[nodiscard]] JINJA2CPP_COLD_INLINE ResultType SetViewOperands(const ListRef& left, const ListRef& right) const
    {
        // Views of views nest as deep as a template makes them: the item lookup compares values
        CheckStack();
        const auto leftSize = left.GetSize().value_or(0);
        const auto rightSize = right.GetSize().value_or(0);
        switch (m_oper)
        {
        case jinja2::BinaryExpression::LogicalEq:
            return leftSize == rightSize && AllInDictView(left, right);
        case jinja2::BinaryExpression::LogicalNe:
            return leftSize != rightSize || !AllInDictView(left, right);
        case jinja2::BinaryExpression::LogicalLt:
            return leftSize < rightSize && AllInDictView(left, right);
        case jinja2::BinaryExpression::LogicalLe:
            return leftSize <= rightSize && AllInDictView(left, right);
        case jinja2::BinaryExpression::LogicalGt:
            return leftSize > rightSize && AllInDictView(right, left);
        case jinja2::BinaryExpression::LogicalGe:
            return leftSize >= rightSize && AllInDictView(right, left);
        case jinja2::BinaryExpression::Minus:
            return SetDifference(left, right);
        default:
            ThrowUnsupported(left, right);
        }
    }

    // A range (docs/tasks/0401) equals only a range of the same items and has no other
    // operation; a list or tuple on the left names itself, as list.__add__ does
    [[nodiscard]] JINJA2CPP_COLD_INLINE ResultType RangeOperands(const ListRef& left, const ListRef& right) const
    {
        const auto* leftRange = left.GetRangeInfo();
        const auto* rightRange = right.GetRangeInfo();
        if (leftRange && rightRange && (m_oper == jinja2::BinaryExpression::LogicalEq || m_oper == jinja2::BinaryExpression::LogicalNe))
        {
            // range.__eq__ compares the items: by length, then the first item, then the step,
            // without walking them
            const auto length = left.GetSize().value_or(0);
            bool isEqual = length == right.GetSize().value_or(0);
            if (isEqual && length > 0)
            {
                isEqual = leftRange->start == rightRange->start && (length == 1 || leftRange->step == rightRange->step);
            }
            return isEqual == (m_oper == jinja2::BinaryExpression::LogicalEq);
        }
        if (m_oper == jinja2::BinaryExpression::Plus && !leftRange)
        {
            ThrowConcatenation(PythonTypeName(left), PythonTypeName(right));
        }
        return Mismatch(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]] ResultType RepeatList(const ListRef& list, int64_t count, const L& left, const R& right) const
    {
        if (m_oper != jinja2::BinaryExpression::Mul || list.GetIteratorKind() != IteratorKind::None || list.IsRange())
        {
            return Mismatch(left, right);
        }

        InternalValueList values;
        if (count > 0)
        {
            ReserveHint(values, list.GetSize().value_or(0));
            for (const auto& v : list)
            {
                values.push_back(v);
            }
        }
        const auto size = values.size();
        if (size != 0 && count > 0 && static_cast<uint64_t>(count) > static_cast<uint64_t>(std::numeric_limits<int64_t>::max()) / size)
        {
            throw ResourceLimitError("repeated list is too long");
        }
        // The result is lazy, but a template can still walk or copy it (docs/tasks/0263)
        CheckSequenceSize(size * static_cast<uint64_t>(count > 0 ? count : 0), "a repeated list");
        const auto listSize = size * static_cast<size_t>(count > 0 ? count : 0);
        auto result = ListAdapter::CreateAdapter(listSize, [size, values = CountedItems(std::move(values))](size_t idx) { return values[idx % size]; });
        if (list.IsTuple())
        {
            result.MarkAsTuple();
        }
        return result;
    }

    // Dicts are equal when they hold the same keys with equal values, whatever adapter backs them
    ResultType operator()(const MapRef& left, const MapRef& right) const
    {
        if (m_oper != BinaryExpression::LogicalEq && m_oper != BinaryExpression::LogicalNe)
        {
            return Mismatch(left, right);
        }
        if (HasHostOperand(left, right))
        {
            return HostCompare(left, right);
        }

        // An object (namespace(), cycler(), joiner()) equals only itself, as Python objects
        // without __eq__ do; a dict equals itself without its items being compared, and nested
        // ones recurse once per level
        bool equal = left.GetIdentity() == right.GetIdentity();
        if (!equal && !left.GetObjectClass() && !right.GetObjectClass() && left.GetSize() == right.GetSize())
        {
            CheckStack();
            equal = true;
            for (auto& [key, value] : left.GetEntries())
            {
                const auto other = right.FindItem(key);
                if (!other || (!CheckItemsCompare(value, *other) && !ConvertToBool(Apply2<BinaryMathOperation>(value, *other, BinaryExpression::LogicalEq))))
                {
                    equal = false;
                    break;
                }
            }
        }
        return m_oper == BinaryExpression::LogicalEq ? equal : !equal;
    }

    // None and undefined equal only themselves (undefined == undefined, as in Jinja2); mixed pairs go to Mismatch
    ResultType operator()(NoneValue left, NoneValue right) const
    {
        switch (m_oper)
        {
        case jinja2::BinaryExpression::LogicalEq:
            return true;
        case jinja2::BinaryExpression::LogicalNe:
            return false;
        default:
            ThrowUnsupported(left, right);
        }
    }

    ResultType operator()(const UndefinedValue& left, const UndefinedValue& right) const
    {
        switch (m_oper)
        {
        case jinja2::BinaryExpression::LogicalEq:
            return true;
        case jinja2::BinaryExpression::LogicalNe:
            return false;
        default:
            ThrowUnsupported(left, right);
        }
    }

    // Functions and macros equal only themselves
    ResultType operator()(const Callable& left, const Callable& right) const
    {
        if (m_oper != BinaryExpression::LogicalEq && m_oper != BinaryExpression::LogicalNe)
        {
            return Mismatch(left, right);
        }
        const bool same = left.IsEqual(right);
        return m_oper == BinaryExpression::LogicalEq ? same : !same;
    }

    template<typename L, typename R>
    ResultType operator()(const L& left, const R& right) const
    {
        return Mismatch(left, right);
    }

    BinaryExpression::Operation m_oper;
    BinaryExpression::CompareType m_compType;
    // Null for the visitor of two numbers, made without Apply2
    const InternalValue* m_left = nullptr;
    const InternalValue* m_right = nullptr;
};

struct BooleanEvaluator : BaseVisitor<bool>
{
    using BaseVisitor::operator();

    bool operator()(int64_t val) const
    {
        return val != 0;
    }

    bool operator()(double val) const
    {
        return val != 0.0;
    }

    bool operator()(bool val) const
    {
        return val;
    }

    // Never zero (docs/tasks/0270)
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    bool operator()(const BigIntView&) const
    {
        return true;
    }

    template<typename CharT>
    bool operator()(const std::basic_string<CharT>& str) const
    {
        return !str.empty();
    }

    template<typename CharT>
    bool operator()(const std::basic_string_view<CharT>& str) const
    {
        return !str.empty();
    }

    // An object (namespace(), cycler(), joiner()) is truthy, as Python objects without __bool__ are
    bool operator()(const MapRef& val) const
    {
        // An object of the host language answers itself, as Python calls __bool__
        if (const auto* host = val.GetHostObject())
        {
            return host->Truth();
        }
        return val.GetObjectClass() != nullptr || val.GetSize() != 0ULL;
    }

    bool operator()(const ListRef& val) const
    {
        // An iterator, a generator one included, has no len() in Python and so is true whatever
        // it holds (`[]|select` is true); a dict view has one (docs/tasks/0497)
        const auto kind = val.GetIteratorKind();
        if (kind != IteratorKind::None && kind < IteratorKind::DictKeys)
        {
            return true;
        }
        return val.GetSize() != 0ULL;
    }

    bool operator()(const NoneValue&) const
    {
        return false;
    }

    bool operator()(const UndefinedValue& val) const
    {
        CheckStrictUndefined(val);
        return false;
    }

    // A dictsort pair is a non-empty tuple
    bool operator()(const KeyValuePair&) const
    {
        return true;
    }

    // Functions and macros are truthy, as in Python
    bool operator()(const Callable&) const
    {
        return true;
    }
};

template<typename TargetType>
struct NumberEvaluator
{
    explicit NumberEvaluator(TargetType def = 0)
        : m_def(def)
    {}

    TargetType operator()(int64_t val) const
    {
        return static_cast<TargetType>(val);
    }
    TargetType operator()(double val) const
    {
        return FromDouble(val, std::is_integral<TargetType>());
    }
    TargetType operator()(bool val) const
    {
        return static_cast<TargetType>(val);
    }
    // An integer outside int64 is a float exactly as Python converts it; as an integer it
    // cannot be one (Python's OverflowError for an index-sized argument)
    TargetType operator()(const BigIntView& val) const
    {
        if constexpr (std::is_integral_v<TargetType>)
        {
            ThrowIndexOverflow();
        }
        else
        {
            return static_cast<TargetType>(BigIntToDouble(val));
        }
    }
    template<typename U>
    TargetType operator()(U&&) const
    {
        return m_def;
    }

    // An out-of-range double to integer cast is UB: saturate, and NaN gives the default
    [[nodiscard]] TargetType FromDouble(double val, std::true_type) const
    {
        if (std::isnan(val))
        {
            return m_def;
        }
        if (val >= static_cast<double>(std::numeric_limits<TargetType>::max()))
        {
            return std::numeric_limits<TargetType>::max();
        }
        if (val <= static_cast<double>(std::numeric_limits<TargetType>::min()))
        {
            return std::numeric_limits<TargetType>::min();
        }
        return static_cast<TargetType>(val);
    }
    [[nodiscard]] TargetType FromDouble(double val, std::false_type) const
    {
        return static_cast<TargetType>(val);
    }

    TargetType m_def;
};

using IntegerEvaluator = NumberEvaluator<int64_t>;
using DoubleEvaluator = NumberEvaluator<double>;


// Returns the value's string as a string of CharT, converting from the other character
// type, and nullopt for any other value. The result is built in place in the optional, so
// a string costs one copy and no move (docs/tasks/0376)
template<typename CharT>
struct SameStringGetter : public visitors::BaseVisitor<std::optional<std::basic_string<CharT>>>
{
    using ResultString = std::basic_string<CharT>;
    using OtherString = std::conditional_t<std::is_same_v<CharT, char>, std::wstring, std::string>;
    using ResultStringView = std::basic_string_view<CharT>;
    using OtherStringView = std::conditional_t<std::is_same_v<CharT, char>, std::wstring_view, std::string_view>;
    using Result = std::optional<ResultString>;
    using BaseVisitor<Result>::operator();

    Result operator()(const ResultString& str) const { return Result(std::in_place, str); }

    Result operator()(const ResultStringView& str) const { return Result(std::in_place, str.begin(), str.end()); }

    Result operator()(const OtherString& str) const { return Result(std::in_place, ConvertString<ResultString>(str)); }

    Result operator()(const OtherStringView& str) const { return Result(std::in_place, ConvertString<ResultString>(str)); }

    Result operator()(const BigIntView&) const { return Result(); }
};

} // namespace visitors

// The visitor lives in this frame, not in the caller's, which then needs no stack canary for it (docs/tasks/0454)
JINJA2CPP_OUTLINE_INLINE bool VisitToBool(const InternalValue& val)
{
    return Apply<visitors::BooleanEvaluator>(val);
}

inline bool ConvertToBool(const InternalValue& val)
{
    // What a comparison or a test gives
    if (const auto* flag = GetIf<bool>(&val))
    {
        return *flag;
    }
    return VisitToBool(val);
}

inline int64_t ConvertToInt(const InternalValue& val, int64_t def = 0)
{
    return Apply<visitors::IntegerEvaluator>(val, def);
}

inline double ConvertToDouble(const InternalValue& val, double def = 0)
{
    return Apply<visitors::DoubleEvaluator>(val, def);
}

// Calls `fn` with the text of a string value, as a std::string_view or std::wstring_view, and
// returns its result; any other value gives a default-constructed result. It reads the text in
// place instead of visiting the variant: a visit instantiated a dispatch stub per alternative for
// every `fn`, about 1500 stubs in all (docs/tasks/0699)
template<typename Fn>
auto ApplyStringConverter(const InternalValue& str, const Fn& fn)
{
    using R = decltype(fn(std::string_view()));
    if (const auto narrow = AsStringView<char>(str))
    {
        CountWork(narrow->size());
        return R(fn(*narrow));
    }
    if (const auto wide = AsStringView<wchar_t>(str))
    {
        CountWork(wide->size());
        return R(fn(*wide));
    }
    return R();
}

template<typename CharT>
std::optional<std::basic_string<CharT>> GetAsSameString(const std::basic_string<CharT>&, const InternalValue& val)
{
    return Apply<visitors::SameStringGetter<CharT>>(val);
}

template<typename CharT>
std::optional<std::basic_string<CharT>> GetAsSameString(const std::basic_string_view<CharT>&, const InternalValue& val)
{
    return Apply<visitors::SameStringGetter<CharT>>(val);
}

namespace visitors
{
// Whether a value holds a number: an int, a float or a bool
inline bool IsNumber(const InternalValue& value)
{
    return GetIf<int64_t>(&value) != nullptr || GetIf<double>(&value) != nullptr || GetIf<bool>(&value) != nullptr;
}

// Calls fn with the number a value holds; the value must hold one (IsNumber)
template<typename Fn>
inline auto VisitNumber(const InternalValue& value, Fn&& fn)
{
    if (const auto* intVal = GetIf<int64_t>(&value))
    {
        return std::forward<Fn>(fn)(*intVal);
    }
    if (const auto* doubleVal = GetIf<double>(&value))
    {
        return std::forward<Fn>(fn)(*doubleVal);
    }
    return std::forward<Fn>(fn)(*GetIf<bool>(&value));
}

// An arithmetic operator or comparison on two numbers (IsNumber): the overload of
// BinaryMathOperation that Apply2 would pick, called without its two variant dispatches.
// Two integers, the common case, are forced inline with no lambda between: GCC otherwise
// leaves the integer operation out of line in BinaryExpression::Apply (+3.5%
// Render/expressions, docs/tasks/0180)
JINJA2CPP_HOT_INLINE InternalValue ApplyToNumbers(const InternalValue& left, const InternalValue& right, BinaryExpression::Operation oper)
{
    const auto* leftInt = GetIf<int64_t>(&left);
    const auto* rightInt = GetIf<int64_t>(&right);
    if (leftInt && rightInt)
    {
        return visitors::BinaryMathOperation(oper).ApplyToInts(*leftInt, *rightInt);
    }
    return VisitNumber(left, [&](auto leftNum) {
        return VisitNumber(right, [&](auto rightNum) { return visitors::BinaryMathOperation(oper)(leftNum, rightNum); });
    });
}

} // namespace visitors

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_VALUE_VISITORS_H
