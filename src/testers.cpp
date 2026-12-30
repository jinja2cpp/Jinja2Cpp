#include "testers.h"

#include "engine_errors.h"
#include "big_int.h"
#include "case_mapping.h"
#include "expression_evaluator.h"
#include "filters.h"
#include "function_base.h"
#include "host_object.h"
#include "markup.h"
#include "internal_value.h"
#include "python_format.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "set_index.h"
#include "template_dict.h"
#include "text_search.h"
#include "undefined.h"
#include "value_visitors.h"

#include <jinja2cpp/value.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std::string_literals;

namespace jinja2
{
inline namespace v2
{
namespace testers
{

Comparator::Comparator(const TesterParams& params, BinaryExpression::Operation op)
    : m_op(op)
{
    static const auto args = MakeArgumentsTable({ { "b", true } });
    ParseParams(args, params);
    // Python's operator.eq and friends take their arguments by position only
    if (params.KwCount() != 0)
    {
        SetArgumentsError("takes no keyword arguments");
    }
}

namespace
{
// Out of line, so that the tests that fit their call pay only the check
[[noreturn]] JINJA2CPP_NOINLINE_INLINE void ThrowArgumentsError(const std::string& error)
{
    throw TemplateRuntimeError(error);
}
} // namespace

bool Comparator::Test(const InternalValue& baseVal, RenderContext& context)
{
    if (const auto& error = GetArgumentsError(); !error.empty())
    {
        ThrowArgumentsError(error);
    }
    auto b = GetArgumentValue("b", context);

    // operator.eq and the others, which StrictUndefined refuses with no identity shortcut, and
    // every undefined value refuses for an ordering (docs/tasks/0495)
    const auto use = m_op == BinaryExpression::LogicalEq || m_op == BinaryExpression::LogicalNe ? UndefinedUse::Operator : UndefinedUse::Arithmetic;
    CheckUndefinedUse(baseVal, use);
    CheckUndefinedUse(b, use);
    auto cmpRes = Apply2<visitors::BinaryMathOperation>(baseVal, b, m_op);
    return ConvertToBool(cmpRes);
}

StartsWith::StartsWith(const TesterParams& params)
{
    static const auto args = MakeArgumentsTable({ { "str", true } });
    ParseParams(args, params);
}

bool StartsWith::Test(const InternalValue& baseVal, RenderContext& context)
{
    if (const auto& error = GetArgumentsError(); !error.empty())
    {
        ThrowArgumentsError(error);
    }
    InternalValue val = GetArgumentValue("str", context);
    std::string baseStr = AsString(baseVal);
    std::string str = AsString(val);
    return baseStr.compare(0, str.size(), str) == 0;
}

ValueTester::ValueTester(const TesterParams& params, ValueTester::Mode mode)
    : m_mode(mode)
{
    switch (m_mode)
    {
    case IsDivisibleByMode:
    {
        static const auto args = MakeArgumentsTable({ { "num", true } });
        ParseParams(args, params);
        break;
    }
    case IsInMode:
    {
        static const auto args = MakeArgumentsTable({ { "seq", true } });
        ParseParams(args, params);
        break;
    }
    case IsSameAsMode:
    {
        static const auto args = MakeArgumentsTable({ { "other", true } });
        ParseParams(args, params);
        break;
    }
    default:
        // The other tests take no argument beyond the tested value
        ParseParams(NoArguments(), params);
        break;
    }
}

enum class TestKind
{
    // First, so the BaseVisitor fallback reads as undefined
    Undefined,
    Empty,
    Boolean,
    String,
    Integer,
    Double,
    List,
    Map,
    // An object stored as a map (namespace(), cycler()): not a mapping, not iterable
    Object,
    KVPair,
    Callable,
    Renderer
};

struct ValueKindGetter : visitors::BaseVisitor<TestKind>
{
    using visitors::BaseVisitor<TestKind>::operator();

    TestKind operator()(const UndefinedValue&) const
    {
        return TestKind::Undefined;
    }
    TestKind operator()(const NoneValue&) const
    {
        return TestKind::Empty;
    }
    TestKind operator()(bool) const
    {
        return TestKind::Boolean;
    }
    template<typename CharT>
    TestKind operator()(const std::basic_string<CharT>&) const
    {
        return TestKind::String;
    }
    template<typename CharT>
    TestKind operator()(const std::basic_string_view<CharT>&) const
    {
        return TestKind::String;
    }
    TestKind operator()(int64_t) const
    {
        return TestKind::Integer;
    }
    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    TestKind operator()(const BigIntView&) const
    {
        return TestKind::Integer;
    }
    TestKind operator()(double) const
    {
        return TestKind::Double;
    }
    TestKind operator()(const ListRef&) const
    {
        return TestKind::List;
    }
    TestKind operator()(const MapRef& map) const
    {
        return map.GetObjectClass() ? TestKind::Object : TestKind::Map;
    }
    TestKind operator()(const KeyValuePair&) const
    {
        return TestKind::KVPair;
    }
    TestKind operator()(const Callable&) const
    {
        return TestKind::Callable;
    }
    TestKind operator()(IRendererBase*) const
    {
        return TestKind::Renderer;
    }
};

namespace
{

// `name` resolves to a callable the user registered, which filters and tests fall back to
bool IsUserCallableName(const std::string& name, RenderContext& context)
{
    if (!context.UserCallablesAsFilters())
    {
        return false;
    }
    const auto value = context.FindValue(name);
    if (!value)
    {
        return false;
    }
    const auto* callable = GetIf<Callable>(&*value);
    return callable != nullptr && callable->GetKind() == Callable::UserCallable;
}

bool IsFilterName(const std::string& name, RenderContext& context)
{
    // CreateFilter falls back to UserDefinedFilter for names it does not know
    FilterPtr filter;
    try
    {
        filter = CreateFilter(name, CallParamsInfo());
    }
    catch (const std::bad_alloc&)
    {
        throw;
    }
    catch (...)
    {
        // A builtin that rejects an empty argument list still exists
        return true;
    }
    if (!dynamic_cast<filters::UserDefinedFilter*>(filter.get()))
    {
        return true;
    }
    auto* env = context.GetEnv();
    return (env != nullptr && env->FindFilter(name)) || IsUserCallableName(name, context);
}

bool IsTestName(const std::string& name, RenderContext& context)
{
    auto* env = context.GetEnv();
    return IsBuiltinTester(name) || (env != nullptr && env->FindTest(name)) || IsUserCallableName(name, context);
}

// Python's `is`: one object. Scalars have no identity here, so equal values of one
// kind count as the same object (CPython caches small ints and interns literals);
// lists and mappings compare by the container they view, pairs by their box.
bool IsSameObject(const InternalValue& left, const InternalValue& right)
{
    auto kind = Apply<ValueKindGetter>(left);
    if (kind != Apply<ValueKindGetter>(right))
    {
        return false;
    }
    switch (kind)
    {
    case TestKind::Undefined:
        // Each lookup of a missing name makes another undefined object, which its copies share
        // (docs/tasks/0495)
        return GetUndefinedInfo(left) == GetUndefinedInfo(right);
    case TestKind::Empty:
        return true;
    case TestKind::Boolean:
    case TestKind::String:
    case TestKind::Integer:
    case TestKind::Double:
        return ConvertToBool(Apply2<visitors::BinaryMathOperation>(left, right, BinaryExpression::LogicalEq));
    case TestKind::List:
    {
        auto leftList = AsList(left);
        auto rightList = AsList(right);
        return leftList && rightList && leftList->GetIdentity() == rightList->GetIdentity();
    }
    case TestKind::Map:
    case TestKind::Object:
    {
        auto leftMap = AsMap(left);
        auto rightMap = AsMap(right);
        return leftMap && rightMap && leftMap->GetIdentity() == rightMap->GetIdentity();
    }
    case TestKind::KVPair:
    {
        // A pair lives in a box its copies share: the box is its identity
        const auto* leftPair = GetIf<KeyValuePair>(&left);
        const auto* rightPair = GetIf<KeyValuePair>(&right);
        return leftPair != nullptr && leftPair == rightPair;
    }
    case TestKind::Callable:
    {
        const auto* leftCallable = GetIf<Callable>(&left);
        const auto* rightCallable = GetIf<Callable>(&right);
        return leftCallable != nullptr && rightCallable != nullptr && leftCallable->IsSame(*rightCallable);
    }
    default:
        return false;
    }
}

// value % 2 of a value that is no number, which is never 0 or 1: str formats 2, Undefined fails
// under every policy, and anything else has no `%` (a host object that has one is asked before, task 0381)
[[noreturn]] void ThrowNoRemainder(const InternalValue& val)
{
    throw TemplateRuntimeError("unsupported operand type(s) for %: '"s + Apply<visitors::PythonTypeNameGetter>(val) + "' and 'int'");
}

bool NotANumberIsEvenOrOdd(const InternalValue& val)
{
    CheckUndefinedUse(val, UndefinedUse::Arithmetic);
    if (!IsStringValue(val))
    {
        ThrowNoRemainder(val);
    }
    // "%d" % 2 is the string "2"; a format that takes no argument, or two, is a TypeError
    const InternalValue two(int64_t{ 2 });
    if (const auto narrow = AsStringView<char>(val))
    {
        static_cast<void>(PythonPercentFormat(*narrow, two));
    }
    else
    {
        static_cast<void>(PythonPercentFormat(ApplyStringConverter(val, [](auto str) { return ConvertString<std::string>(str); }), two));
    }
    return false;
}

// Python's value % 2 == 0 (`even`) or == 1
bool IsEvenOrOdd(const InternalValue& val, TestKind valKind, bool even)
{
    bool result = false;
    // bool is an int in Python, so `false is even` holds
    if (const auto big = AsBigInt(val))
    {
        result = IsOdd(*big) != even;
    }
    else if (valKind == TestKind::Integer || valKind == TestKind::Boolean)
    {
        auto intVal = ConvertToInt(val);
        result = (intVal & 1) == (even ? 0 : 1);
    }
    else if (valKind == TestKind::Double)
    {
        // Python's value % 2 == 0 (or 1): no conversion to an integer, which a float
        // outside int64_t's range would overflow; inf and nan are neither
        auto remainder = std::fabs(std::fmod(ConvertToDouble(val), 2.0));
        result = remainder == (even ? 0.0 : 1.0);
    }
    else if (GetHostObject(val))
    {
        // `x % 2 == 1` through the object's __mod__; ThrowUnsupported's TypeError when it has none (task 0381)
        const auto remainder = Apply2<visitors::BinaryMathOperation>(val, InternalValue(int64_t{ 2 }), BinaryExpression::DivRemainder);
        result = ConvertToBool(Apply2<visitors::BinaryMathOperation>(remainder, InternalValue(int64_t{ even ? 0 : 1 }), BinaryExpression::LogicalEq));
    }
    else
    {
        result = NotANumberIsEvenOrOdd(val);
    }
    return result;
}

// str.islower() (upper false) or str.isupper() of the string `val`
bool IsCaseOnlyString(const InternalValue& val, bool upper)
{
    return ApplyStringConverter(val, [upper](const auto& str) {
        using CharT = typename std::decay_t<decltype(str)>::value_type;
        return IsCaseOnly(std::basic_string_view<CharT>(str), upper);
    });
}

} // namespace

namespace
{
// Out of line, so that the int comparison below needs no frame of its own (docs/tasks/0286)
JINJA2CPP_NOINLINE_INLINE bool IsInEqualByValue(const InternalValue& item, const InternalValue& value)
{
    // Python's `in` compares with ==, which a StrictUndefined refuses (docs/tasks/0484)
    if (CheckItemsCompare(item, value))
    {
        return true;
    }
    if (visitors::IsNumber(item) && visitors::IsNumber(value))
    {
        return ConvertToBool(visitors::ApplyToNumbers(item, value, BinaryExpression::LogicalEq));
    }
    return ConvertToBool(Apply2<visitors::BinaryMathOperation>(item, value, BinaryExpression::LogicalEq));
}

bool IsInEqual(const InternalValue& item, const InternalValue& value)
{
    // Two ints, the usual `i in [1, 2, 3]`, compare without the number visitor
    const auto* itemInt = GetIf<int64_t>(&item);
    const auto* valueInt = itemInt ? GetIf<int64_t>(&value) : nullptr;
    if (valueInt)
    {
        return *itemInt == *valueInt;
    }
    return IsInEqualByValue(item, value);
}
// `in` of a dict_keys or dict_items view, as Python's: a lookup of the item's key in the view's
// dict, so an unhashable key is a TypeError and a StrictUndefined one refuses its hash; an item of
// dict_items that is no 2-tuple is in no view (docs/tasks/0496)
JINJA2CPP_COLD_INLINE bool IsValueInDictView(const InternalValue& item, const InternalValue& mapping, bool isItems)
{
    if (!isItems)
    {
        return IsValueIn(item, mapping);
    }
    InternalValue key;
    InternalValue value;
    if (const auto* pair = GetIf<KeyValuePair>(&item))
    {
        key = pair->key;
        value = pair->value;
    }
    else if (const auto tuple = AsList(item); tuple && tuple->IsTuple() && tuple->GetSize() == std::optional<size_t>(2))
    {
        key = tuple->GetValueByIndex(0);
        value = tuple->GetValueByIndex(1);
    }
    else
    {
        return false;
    }
    CheckUndefinedUse(key, UndefinedUse::Operator);
    if (const char* type = UnhashableType(key))
    {
        ThrowUnhashable(type);
    }
    const auto map = AsMap(mapping);
    const auto found = map ? map->FindItem(key) : std::nullopt;
    return found && IsInEqualByValue(*found, value);
}

// `value in list`: a list the template owns is compared in place, any other through one
// enumerator (ListAdapter::Iterator clones its enumerator on every copy)
bool IsValueInListValue(const InternalValue& baseVal, const InternalValue& seq)
{
    auto list = AsList(seq);
    bool isConverted = false;
    ListAdapter converted;
    if (!list)
    {
        converted = ConvertToList(seq, isConverted);
        if (!isConverted)
        {
            return false;
        }
        list = converted.Ref();
    }

    if (const auto kind = list->GetIteratorKind(); kind == IteratorKind::DictKeys || kind == IteratorKind::DictItems)
    {
        if (const auto* mapping = list->GetViewMapping())
        {
            return IsValueInDictView(baseVal, *mapping, kind == IteratorKind::DictItems);
        }
    }
    else if (kind == IteratorKind::Set)
    {
        // A set hashes the item before it looks (docs/tasks/0523)
        CheckUndefinedUse(baseVal, UndefinedUse::Operator);
        // A set looked up is made a frozenset first, which no set holds (docs/tasks/0538)
        if (const auto probe = AsList(baseVal); probe && probe->GetIteratorKind() == IteratorKind::Set)
        {
            return false;
        }
        const char* unhashable = nullptr;
        const auto token = MakeDictKey(baseVal, &unhashable);
        if (!token)
        {
            ThrowUnhashable(unhashable);
        }
        // Through the index beside the set's items (docs/tasks/0561)
        if (auto* index = list->GetSetIndex(); index && list->GetSetSlots())
        {
            return index->Find(*list->GetSetSlots(), *token, [&baseVal](const InternalValue& item) { return IsInEqual(item, baseVal); }) != SetIndex::NotFound;
        }
    }
    if (const auto* items = list->GetMutableItems())
    {
        return IsValueInList(baseVal, *items);
    }
    auto enumerator = list->GetEnumerator();
    if (!enumerator)
    {
        return false;
    }
    WorkMeter meter;
    while ((*enumerator)->MoveNext())
    {
        meter.Count();
        if (IsInEqual((*enumerator)->GetCurrent(), baseVal))
        {
            return true;
        }
    }
    return false;
}

} // namespace

bool IsValueInList(const InternalValue& baseVal, const InternalValueList& items)
{
    if (CountsWork())
    {
        return std::any_of(items.begin(), items.end(), [&baseVal](const InternalValue& item) {
            CountWork();
            return IsInEqual(item, baseVal);
        });
    }
    return std::any_of(items.begin(), items.end(), [&baseVal](const InternalValue& item) { return IsInEqual(item, baseVal); });
}

// `in` on an object that iterates (`loop`) takes the items it passes, as Python's `in` on an
// iterator does; false for an object that does not iterate. Out of line, so that `in` on
// a list or a map makes no adapter
JINJA2CPP_COLD_INLINE std::optional<bool> IsValueInIteration(const InternalValue& baseVal, const InternalValue& seq)
{
    const auto object = AsMap(seq);
    ListAdapter iteration;
    if (!object || !object->GetIteration(iteration))
    {
        return std::nullopt;
    }
    return IsValueInListValue(baseVal, InternalValue(std::move(iteration)));
}

// `value in seq`, Python's containment test
bool IsValueIn(const InternalValue& baseVal, const InternalValue& seq) // NOLINT(readability-function-cognitive-complexity): score 26, kept whole (task 0600)
{
    bool result = false;
    CheckUndefinedUse(seq, UndefinedUse::Operator);
    auto seqKind = Apply<ValueKindGetter>(seq);
    if (seqKind == TestKind::List || seqKind == TestKind::KVPair)
    {
        result = IsValueInListValue(baseVal, seq);
    }
    else if (seqKind == TestKind::Map)
    {
        // `key in dict` tests the keys: any hashable value for a dict the template owns, strings
        // for every other map. A host's mapping answers through its __contains__. The key is hashed
        // first, which StrictUndefined refuses (docs/tasks/0495)
        CheckUndefinedUse(baseVal, UndefinedUse::Operator);
        auto map = AsMap(seq);
        if (const auto* host = map ? map->GetHostObject() : nullptr)
        {
            if (const auto found = host->Contains(baseVal))
            {
                return *found;
            }
        }
        if (map && Apply<ValueKindGetter>(baseVal) == TestKind::String)
        {
            result = map->HasValue(AsString(baseVal));
        }
        else if (map)
        {
            if (const char* type = UnhashableType(baseVal))
            {
                ThrowUnhashable(type);
            }
            result = map->FindItem(baseVal).has_value();
        }
    }
    else if (seqKind == TestKind::String)
    {
        if (Apply<ValueKindGetter>(baseVal) != TestKind::String)
        {
            throw TemplateRuntimeError("'in <string>' requires string as left operand, not "s + Apply<visitors::PythonTypeNameGetter>(baseVal));
        }
        result = ApplyStringConverter(baseVal, [&](const auto& srcStr) {
            std::decay_t<decltype(srcStr)> emptyStrView;
            using CharT = typename decltype(emptyStrView)::value_type;
            std::basic_string<CharT> emptyStr;

            auto substring = std::basic_string(srcStr);
            auto seqStr = GetAsSameString(srcStr, seq).value_or(emptyStr);

            return FindText<CharT>(seqStr, substring) != std::string::npos;
        });
    }
    // None and the callables are not containers either: `x in none` is a TypeError (docs/tasks/0297)
    else if (seqKind == TestKind::Integer || seqKind == TestKind::Double || seqKind == TestKind::Boolean || seqKind == TestKind::Object || seqKind == TestKind::Empty || seqKind == TestKind::Callable)
    {
        // An object of the host language answers through its __contains__ first
        const auto* host = seqKind == TestKind::Object ? GetHostObject(seq) : nullptr;
        if (const auto found = host ? host->Contains(baseVal) : std::nullopt)
        {
            return *found;
        }
        if (const auto found = seqKind == TestKind::Object ? IsValueInIteration(baseVal, seq) : std::nullopt)
        {
            return *found;
        }
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "argument of type '"s + Apply<visitors::PythonTypeNameGetter>(seq) + "' is not iterable");
    }
    return result;
}

bool ValueTester::Test(const InternalValue& baseVal, RenderContext& context) // NOLINT(readability-function-cognitive-complexity): score 50, kept whole (task 0600)
{
    // divisibleby, in and sameas take exactly one argument, the others none, as in Jinja2
    if (const auto& error = GetArgumentsError(); !error.empty())
    {
        ThrowArgumentsError(error);
    }
    bool result = false;
    auto valKind = Apply<ValueKindGetter>(baseVal);

    switch (m_mode)
    {
    case IsBooleanMode:
        result = valKind == TestKind::Boolean;
        break;
    case IsCallableMode:
        // Python's Undefined defines __call__ (that fails). A plain undefined may be a host's
        // null (task 0047), so only a missing name counts
        result = valKind == TestKind::Callable || GetUndefinedInfo(baseVal) != nullptr;
        if (valKind == TestKind::Map || valKind == TestKind::Object)
        {
            // An object stored as a map that defines a call (joiner(), a recursive loop)
            auto map = AsMap(baseVal);
            const auto* host = map ? map->GetHostObject() : nullptr;
            result = host ? host->IsCallable() : map && map->GetAttrPolicy() == MapAttrPolicy::KeysOnly && map->HasValue("operator()");
        }
        break;
    case IsEscapedMode:
        // Python checks for __html__, which Markup, a template module and an object of the host
        // language may have
        result = HasHtml(baseVal);
        break;
    case IsFalseMode:
        result = valKind == TestKind::Boolean && !ConvertToBool(baseVal);
        break;
    case IsTrueMode:
        result = valKind == TestKind::Boolean && ConvertToBool(baseVal);
        break;
    case IsFloatMode:
        result = valKind == TestKind::Double;
        break;
    case IsIntegerMode:
        // bool is a separate kind here, so `true is integer` is false as in Jinja2
        result = valKind == TestKind::Integer;
        break;
    case IsDivisibleByMode:
    {
        // Jinja2: value % num == 0, with Python's errors for zero and non-numbers
        auto num = GetArgumentValue("num", context);
        if (IsStringValue(baseVal))
        {
            // str % num is printf-style formatting, which raises Python's TypeErrors; what it
            // makes is a str, never equal to 0
            if (const auto narrow = AsStringView<char>(baseVal))
            {
                PythonPercentFormat(*narrow, num, baseVal.IsMarkup());
            }
            else
            {
                PythonPercentFormat(ApplyStringConverter(baseVal, [](auto str) { return ConvertString<std::string>(str); }), num, baseVal.IsMarkup());
            }
            result = false;
            break;
        }
        auto rem = Apply2<visitors::BinaryMathOperation>(baseVal, num, BinaryExpression::DivRemainder);
        result = ConvertToBool(Apply2<visitors::BinaryMathOperation>(rem, InternalValue(static_cast<int64_t>(0)), BinaryExpression::LogicalEq));
        break;
    }
    case IsSameAsMode:
        result = IsSameObject(baseVal, GetArgumentValue("other", context));
        break;
    case IsFilterMode:
        result = valKind == TestKind::String && IsFilterName(AsString(baseVal), context);
        break;
    case IsTestMode:
        result = valKind == TestKind::String && IsTestName(AsString(baseVal), context);
        break;
    case IsIterableMode:
        result = valKind == TestKind::List || valKind == TestKind::KVPair || valKind == TestKind::Map || valKind == TestKind::String;
        // iter() of an undefined value is empty; StrictUndefined refuses it (docs/tasks/0495)
        if (valKind == TestKind::Undefined)
        {
            CheckUndefinedUse(baseVal, UndefinedUse::Operator);
            result = true;
        }
        // Of the objects, only `self` and `loop` are: Jinja2's TemplateReference has
        // __getitem__, LoopContext __iter__
        if (valKind == TestKind::Object)
        {
            auto map = AsMap(baseVal);
            result = map && (std::string_view(map->GetObjectClass()) == "TemplateReference" || map->Iterates());
        }
        break;
    case IsMappingMode:
        // A dictsort pair is a 2-tuple, not a mapping, and neither is an object stored as a
        // map (loop, an imported template)
        if (valKind == TestKind::Map)
        {
            auto map = AsMap(baseVal);
            result = map && map->GetAttrPolicy() != MapAttrPolicy::KeysOnly;
        }
        break;
    case IsNumberMode:
        // Python's numbers.Number, which bool belongs to
        result = valKind == TestKind::Integer || valKind == TestKind::Double || valKind == TestKind::Boolean;
        // A host's object answers for itself (isinstance(x, numbers.Number))
        if (const auto* host = valKind == TestKind::Map || valKind == TestKind::Object ? GetHostObject(baseVal) : nullptr)
        {
            result = host->IsNumber();
        }
        break;
    case IsSequenceMode:
        // A dict is a sequence in Python (len and __getitem__), a reflected object is not
        result = valKind == TestKind::List || valKind == TestKind::KVPair || valKind == TestKind::String;
        // An iterator (a lazy filter's generator) has no len() (docs/tasks/0383)
        if (const auto list = valKind == TestKind::List ? AsList(baseVal) : std::nullopt; list && list->GetIteratorKind() != IteratorKind::None)
        {
            result = false;
        }
        if (valKind == TestKind::Map)
        {
            auto map = AsMap(baseVal);
            // Dicts only: a reflected object, loop and namespace() are not
            result = map && map->GetAttrPolicy() == MapAttrPolicy::MethodsFirst;
        }
        // A host's object: Jinja2's test calls len(x) and reads x.__getitem__
        if (const auto* host = valKind == TestKind::Map || valKind == TestKind::Object ? GetHostObject(baseVal) : nullptr)
        {
            result = host->Len().has_value() && host->GetAttr("__getitem__").has_value();
        }
        break;
    case IsStringMode:
        result = valKind == TestKind::String;
        break;
    case IsDefinedMode:
        result = valKind != TestKind::Undefined;
        break;
    case IsUndefinedMode:
        result = valKind == TestKind::Undefined;
        break;
    case IsNoneMode:
        result = valKind == TestKind::Empty;
        break;
    case IsInMode:
        result = IsValueIn(baseVal, GetArgumentValue("seq", context));
        break;
    case IsEvenMode:
        result = IsEvenOrOdd(baseVal, valKind, true);
        break;
    case IsOddMode:
        result = IsEvenOrOdd(baseVal, valKind, false);
        break;
    case IsLowerMode:
        result = valKind == TestKind::String && IsCaseOnlyString(baseVal, false);
        break;
    case IsUpperMode:
        result = valKind == TestKind::String && IsCaseOnlyString(baseVal, true);
        break;
    }
    return result;
}

UserDefinedTester::UserDefinedTester(std::string testerName, const TesterParams& params, InternalValue callable)
    : m_testerName(std::move(testerName))
    , m_callable(std::move(callable))
{
    static const auto args = MakeArgumentsTable({ { "*args" }, { "**kwargs" } });
    ParseParams(args, params, ExtraArgs::Reject, &m_callParams);
}

bool UserDefinedTester::Test(const InternalValue& baseVal, RenderContext& context)
{
    const Callable* callable = GetIf<Callable>(&m_callable);
    if (!callable && context.UserCallablesAsFilters())
    {
        const auto testerVal = context.FindValue(m_testerName);
        callable = testerVal ? GetIf<Callable>(&*testerVal) : nullptr;
    }
    // Neither built in nor added to the environment: Jinja2 has checked the name at load
    // unless it is in an `if`. Settings::userCallablesAsFilters looks it up among the values
    if (!callable || callable->GetKind() != Callable::UserCallable)
    {
        throw TemplateRuntimeError("No test named '" + m_testerName + "' found.");
    }

    CallParams tmpCallParams = m_callParams.Evaluate(context);
    CallParams callParams;
    callParams.kwParams = std::move(tmpCallParams.kwParams);
    callParams.posParams.reserve(tmpCallParams.posParams.size() + 1);
    callParams.posParams.push_back(baseVal);
    for (auto& p : tmpCallParams.posParams)
    {
        callParams.posParams.push_back(std::move(p));
    }

    InternalValue result;
    if (callable->GetType() != Callable::Type::Expression)
    {
        return false;
    }

    return ConvertToBool(callable->GetExpressionCallable()(callParams, context));
}
} // namespace testers
} // namespace v2
} // namespace jinja2
