#include "gtest/gtest.h"

#include <jinja2cpp/exception.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/generic_list_iterator.h> // IWYU pragma: keep (GenericList::iterator is only declared in generic_list.h)
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/markup.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>
#include <jinja2cpp/value_ptr.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

using namespace jinja2;

// The public host object interface (docs/tasks/0357 B1, B2) through public headers only: a toy object of a "host
// language" written in C++, with each operation of IHostObject switchable, read by templates. The engine's own host
// seam (IEngineHostObject, src/host_object.h) is tested through this bridge (src/public_host_object.cpp), its only
// implementation
namespace
{
// NOLINTNEXTLINE(clang-analyzer-optin.performance.Padding): a test's spec, read for clarity, not size
struct ToySpec
{
    std::string str = "Тоу";
    std::string repr = "<Toy>";
    std::map<std::string, Value> attrs;
    std::map<std::string, Value> items;
    std::map<int64_t, Value> intItems;
    bool callable = false;
    std::optional<std::vector<Value>> iteration;
    // Whether iteration gives a list with a size and an indexer, rather than a single-pass one
    bool indexable = false;
    std::optional<std::vector<std::string>> contains;
    std::optional<size_t> len;
    std::optional<bool> truth;
    std::optional<int64_t> equalsInt;
    bool hashable = true;
    std::optional<std::string> html;
    // __getitem__ answers every other key with the type of the key
    bool typeKeys = false;
    // A sequence: __getitem__ takes a slice of it, and __reversed__ gives it last first
    std::optional<std::vector<int64_t>> sequence;
    // What a call returns instead of describing its arguments
    std::optional<Value> callResult;
    bool mapping = false;
    bool listOrTuple = false;
    bool tuple = false;
    bool number = false;
    const char* typeName = "Toy";
    // Whose repr it kept, for pprint (task 0453)
    HostReprKind reprKind = HostReprKind::Own;
    // Its own items() (task 0685), and the layout pprint takes from it past one line (task 0686); the columns it was asked for
    std::optional<std::vector<std::pair<Value, Value>>> pairs;
    std::optional<std::string> layout;
    std::shared_ptr<std::vector<size_t>> layoutAsked = std::make_shared<std::vector<size_t>>();
    // Its __setitem__ stores here (task 0672); no item assignment when null. A key "bad" makes it throw
    std::shared_ptr<std::map<std::string, Value>> stored;
    std::optional<Value> toInt;
    std::optional<Value> toFloat;
    // An object with Python's __add__, __radd__ (an int, giving a new object), __mod__ (an int, giving an int), __mul__ (a
    // string, giving a string) and __lt__ (another such object): the object of task 0381, printed as T<value>
    std::optional<int64_t> value;
    // Its __add__ keeps whatever it is given in the result, as the attribute `other`
    bool keepOperand = false;
    // How often the engine asked it to operate
    mutable int operations = 0;
    // A call keeps the template callable it was handed as `caller`, for a later call to try
    mutable std::optional<UserCallable> kept;
    mutable std::string keptResult;
    // What the object saw of its last item key, operand and call arguments
    mutable std::vector<Value> seen;
};

class ListOf final : public IListItemAccessor
    , private IIndexBasedAccessor
{
public:
    ListOf(std::vector<Value> items, bool indexable)
        : m_items(std::move(items))
        , m_indexable(indexable)
    {
    }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return m_indexable ? this : nullptr; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_items); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_indexable ? std::optional<size_t>(m_items.size()) : std::nullopt; }

private:
    class Enumerator final : public IListEnumerator
    {
    public:
        explicit Enumerator(const std::vector<Value>& items)
            : m_items(items)
        {
        }
        void Reset() override { m_next = 0; }
        bool MoveNext() override
        {
            if (m_next == m_items.size())
            {
                return false;
            }
            m_current = m_next++;
            return true;
        }
        [[nodiscard]] Value GetCurrent() const override { return m_items[m_current]; }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(m_items); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(m_items); }

    private:
        const std::vector<Value>& m_items;
        size_t m_next = 0;
        size_t m_current = 0;
    };

    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override { return m_items[static_cast<size_t>(idx)]; }

    std::vector<Value> m_items;
    bool m_indexable;
};

GenericList MakeList(std::vector<Value> items, bool indexable = true)
{
    return GenericList(std::make_shared<const ListOf>(std::move(items), indexable));
}

// A host-built tuple: the same items as ListOf, but IsTuple() answers true (docs/tasks/0421)
class TupleOf final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    explicit TupleOf(std::vector<Value> items)
        : m_items(std::move(items))
    {
    }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_items); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items.size(); }
    [[nodiscard]] bool IsTuple() const override { return true; }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override { return m_items[static_cast<size_t>(idx)]; }

private:
    class Enumerator final : public IListEnumerator
    {
    public:
        explicit Enumerator(const std::vector<Value>& items)
            : m_items(items)
        {
        }
        void Reset() override { m_next = 0; }
        bool MoveNext() override
        {
            if (m_next == m_items.size())
            {
                return false;
            }
            m_current = m_next++;
            return true;
        }
        [[nodiscard]] Value GetCurrent() const override { return m_items[m_current]; }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(m_items); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(m_items); }

    private:
        const std::vector<Value>& m_items;
        size_t m_next = 0;
        size_t m_current = 0;
    };

    std::vector<Value> m_items;
};

GenericList MakeTuple(std::vector<Value> items)
{
    return GenericList(std::make_shared<const TupleOf>(std::move(items)));
}

class ToyObject final : public IHostObject
{
public:
    explicit ToyObject(std::shared_ptr<const ToySpec> spec)
        : m_spec(std::move(spec))
    {
    }

    [[nodiscard]] const char* TypeName() const override { return m_spec->typeName; }
    [[nodiscard]] std::string Str() const override { return m_spec->str; }
    [[nodiscard]] std::string Repr() const override { return m_spec->repr; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override { return Find(m_spec->attrs, std::string(name)); }
    [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override
    {
        m_spec->seen = { key };
        if (key.IsString())
        {
            return Find(m_spec->items, key.AsString());
        }
        if (key.IsInt())
        {
            return Find(m_spec->intItems, key.AsInt());
        }
        if (m_spec->typeKeys)
        {
            const char* kind = key.IsList() ? "list" : "other";
            return Value(std::string(key.IsMap() ? "map" : kind) + "-key");
        }
        return std::nullopt;
    }
    [[nodiscard]] std::optional<Value> GetSlice(const Value& start, const Value& stop, const Value& step) const override
    {
        m_spec->seen = { start, stop, step };
        if (!m_spec->sequence)
        {
            return std::nullopt;
        }
        // Python's slice holds None for an omitted bound
        const auto& seq = *m_spec->sequence;
        const auto size = static_cast<int64_t>(seq.size());
        const int64_t stride = step.IsInt() ? step.AsInt() : 1;
        int64_t from = start.IsInt() ? start.AsInt() : (stride > 0 ? 0 : size - 1);
        int64_t to = stop.IsInt() ? stop.AsInt() : (stride > 0 ? size : -1);
        if (start.IsInt() && from < 0)
        {
            from += size;
        }
        if (stop.IsInt() && to < 0)
        {
            to += size;
        }
        ValuesList result;
        for (int64_t i = from; stride > 0 ? i < std::min(to, size) : i > to && i < size; i += stride)
        {
            result.emplace_back(seq[static_cast<size_t>(i)]);
        }
        return Value(std::move(result));
    }
    [[nodiscard]] std::optional<GenericList> Reversed() const override
    {
        if (!m_spec->sequence)
        {
            return std::nullopt;
        }
        std::vector<Value> items;
        for (auto it = m_spec->sequence->rbegin(); it != m_spec->sequence->rend(); ++it)
        {
            items.emplace_back(*it);
        }
        return MakeList(std::move(items));
    }
    [[nodiscard]] bool IsCallable() const override { return m_spec->callable; }
    [[nodiscard]] Value Call(const UserCallableParams& params) const override
    {
        if (!m_spec->callable)
        {
            return IHostObject::Call(params);
        }
        const auto* positional = params.extraPosArgs.GetIf<ValuesList>();
        const auto* keywords = params.extraKwArgs.GetIf<ValuesMap>();
        m_spec->seen = positional ? *positional : ValuesList();
        if (keywords)
        {
            for (const auto& [name, value] : *keywords)
            {
                m_spec->seen.push_back(value);
            }
        }
        if (keywords)
        {
            if (const auto caller = keywords->find("caller"); caller != keywords->end() && caller->second.IsCallable())
            {
                m_spec->kept = *caller->second.GetIf<UserCallable>();
                UserCallableParams none;
                none.paramsParsed = true;
                m_spec->keptResult = ToString(m_spec->kept->callable(none));
            }
        }
        if (m_spec->callResult)
        {
            return *m_spec->callResult;
        }
        std::string result = "called(" + std::to_string(positional ? positional->size() : 0);
        if (keywords)
        {
            for (const auto& [name, value] : *keywords)
            {
                result += "," + name + "=" + (value.IsString() ? value.AsString() : std::string("<callable>"));
            }
        }
        return Value(result + ")");
    }
    [[nodiscard]] bool IsIterable() const override { return m_spec->iteration.has_value(); }
    [[nodiscard]] std::optional<GenericList> Iterate() const override
    {
        if (!m_spec->iteration)
        {
            return std::nullopt;
        }
        // Single pass, as a Python iterator, unless it is a sequence
        return MakeList(*m_spec->iteration, m_spec->indexable);
    }
    [[nodiscard]] std::optional<bool> Contains(const Value& item) const override
    {
        if (!m_spec->contains)
        {
            return std::nullopt;
        }
        const auto& names = *m_spec->contains;
        return item.IsString() && std::find(names.begin(), names.end(), item.AsString()) != names.end();
    }
    [[nodiscard]] std::optional<size_t> Len() const override { return m_spec->len; }
    [[nodiscard]] bool Truth() const override { return m_spec->truth ? *m_spec->truth : IHostObject::Truth(); }
    [[nodiscard]] std::optional<bool> Equals(const Value& other) const override
    {
        m_spec->seen = { other };
        if (!m_spec->equalsInt || !other.IsInt())
        {
            return std::nullopt;
        }
        return other.AsInt() == *m_spec->equalsInt;
    }
    [[nodiscard]] std::optional<size_t> Hash() const override { return m_spec->hashable ? IHostObject::Hash() : std::nullopt; }
    // Every view of one spec is one object, as two proxies of one PyObject are
    [[nodiscard]] const void* Identity() const override { return m_spec.get(); }
    [[nodiscard]] bool IsMapping() const override { return m_spec->mapping; }
    [[nodiscard]] HostReprKind ReprKind() const override { return m_spec->reprKind; }
    [[nodiscard]] std::optional<std::vector<std::pair<Value, Value>>> Items() const override { return m_spec->pairs; }
    [[nodiscard]] std::optional<std::string> PrettyPrint(size_t indent, size_t allowance, size_t width, size_t level) const override
    {
        *m_spec->layoutAsked = { indent, allowance, width, level };
        return m_spec->layout;
    }
    [[nodiscard]] bool SetItem(const Value& key, const Value& value) const override
    {
        if (!m_spec->stored)
        {
            return IHostObject::SetItem(key, value);
        }
        if (key.AsString() == "bad")
        {
            throw std::runtime_error("bad key");
        }
        (*m_spec->stored)[key.AsString()] = value;
        return true;
    }
    [[nodiscard]] bool IsSequence() const override { return m_spec->listOrTuple; }
    [[nodiscard]] bool IsTuple() const override { return m_spec->tuple; }
    [[nodiscard]] bool IsMarkupLike() const override { return m_spec->html.has_value(); }
    [[nodiscard]] std::string Html() const override { return m_spec->html.value_or(""); }
    [[nodiscard]] bool IsNumber() const override { return m_spec->number; }
    [[nodiscard]] std::optional<Value> ToInt() const override { return m_spec->toInt; }
    [[nodiscard]] std::optional<Value> ToFloat() const override { return m_spec->toFloat; }
    [[nodiscard]] std::optional<Value> Operate(HostOperator op, const Value& other, HostOperandSide side) const override
    {
        if (!m_spec->value)
        {
            return IHostObject::Operate(op, other, side);
        }
        m_spec->seen = { other };
        ++m_spec->operations;
        const int64_t mine = *m_spec->value;
        switch (op)
        {
        case HostOperator::Add:
            // __add__ and __radd__ alike
            if (m_spec->keepOperand)
            {
                ToySpec kept;
                kept.str = "K";
                kept.attrs = { { "other", other } };
                return MakeHostValue<ToyObject>(std::make_shared<const ToySpec>(std::move(kept)));
            }
            if (other.IsInt())
            {
                return WithValue(mine + other.AsInt());
            }
            return std::nullopt;
        case HostOperator::Remainder:
            if (side == HostOperandSide::Left && other.IsInt() && other.AsInt() != 0)
            {
                return Value(mine % other.AsInt());
            }
            return std::nullopt;
        case HostOperator::Multiply:
            if (side == HostOperandSide::Left && other.IsString())
            {
                return Value("mul:" + other.AsString());
            }
            if (side == HostOperandSide::Left && other.IsWString())
            {
                return Value("mul:" + ConvertString<std::string>(other.AsWString()));
            }
            return std::nullopt;
        case HostOperator::Less:
            // self < other is __lt__; other < self would be __gt__, which the object has not
            if (const auto theirs = ValueOf(other); side == HostOperandSide::Left && theirs)
            {
                return Value(mine < *theirs);
            }
            return std::nullopt;
        case HostOperator::Greater:
            // other > self is self.__lt__(other)
            if (const auto theirs = ValueOf(other); side == HostOperandSide::Right && theirs)
            {
                return Value(mine < *theirs);
            }
            return std::nullopt;
        case HostOperator::Absolute:
            return WithValue(mine < 0 ? -mine : mine);
        case HostOperator::Round:
            // __round__(n), or __round__() for round(x, none)
            return Value(other.IsInt() ? "round:" + std::to_string(other.AsInt()) : std::string("round:none"));
        default:
            return std::nullopt;
        }
    }

private:
    [[nodiscard]] Value WithValue(int64_t value) const
    {
        ToySpec next = *m_spec;
        next.value = value;
        next.str = "T" + std::to_string(value);
        next.repr = "T(" + std::to_string(value) + ")";
        return MakeHostValue<ToyObject>(std::make_shared<const ToySpec>(std::move(next)));
    }
    // The value of another such object
    static std::optional<int64_t> ValueOf(const Value& other)
    {
        const auto* map = other.GetIf<GenericMap>();
        const auto* object = map ? dynamic_cast<const ToyObject*>(map->AsHostObject().get()) : nullptr;
        return object ? object->m_spec->value : std::nullopt;
    }

    template<typename Map, typename Key>
    static std::optional<Value> Find(const Map& map, const Key& key)
    {
        auto pos = map.find(key);
        return pos == map.end() ? std::nullopt : std::make_optional(pos->second);
    }

    std::shared_ptr<const ToySpec> m_spec;
};

Value MakeToy(const std::shared_ptr<const ToySpec>& spec)
{
    return MakeHostValue<ToyObject>(spec);
}

Value MakeToy(ToySpec spec = {})
{
    return MakeToy(std::make_shared<const ToySpec>(std::move(spec)));
}

struct Options
{
    UndefinedPolicy policy = UndefinedPolicy::Default;
    bool autoescape = false;
};

template<typename CharT>
std::basic_string<CharT> Render(const std::basic_string<CharT>& source, const ValuesMap& params, const Options& options = {})
{
    TemplateEnv env;
    env.GetSettings().undefinedPolicy = options.policy;
    env.GetSettings().autoescape = options.autoescape;
    env.GetSettings().extensions.doStatement = true;
    BasicTemplate<CharT> tpl(&env);
    auto loaded = tpl.Load(source);
    if (!loaded)
    {
        return ConvertString<std::basic_string<CharT>>(std::string("load error: ")) + loaded.error().ToString();
    }
    auto rendered = tpl.RenderAsString(params);
    if (!rendered)
    {
        return ConvertString<std::basic_string<CharT>>(std::string("error: ")) + rendered.error().ToString();
    }
    return *rendered;
}

std::string Render(const std::string& source, const ValuesMap& params, const Options& options = {})
{
    return Render<char>(source, params, options);
}

std::wstring RenderW(const std::wstring& source, const ValuesMap& params)
{
    return Render<wchar_t>(source, params);
}

// The object of ToySpec::value, which prints as the oracle's Python class does: T3 and T(3)
ToySpec Numbered(int64_t value)
{
    ToySpec spec;
    spec.value = value;
    spec.str = "T" + std::to_string(value);
    spec.repr = "T(" + std::to_string(value) + ")";
    return spec;
}

// A narrow template and its wide twin render alike
void ExpectBoth(const std::string& expected, const std::string& source, const ValuesMap& params)
{
    EXPECT_EQ(expected, Render(source, params)) << source;
    EXPECT_EQ(ConvertString<std::wstring>(expected), RenderW(ConvertString<std::wstring>(source), params)) << source;
}

// The template's error contains `message`, narrow and wide
void ExpectBothError(const std::string& message, const std::string& source, const ValuesMap& params)
{
    EXPECT_NE(std::string::npos, Render(source, params).find(message)) << source;
    EXPECT_NE(std::wstring::npos, RenderW(ConvertString<std::wstring>(source), params).find(ConvertString<std::wstring>(message))) << source;
}

ToySpec Rich()
{
    ToySpec spec;
    spec.attrs = { { "name", Value("attr-name") }, { "both", Value("attr-both") } };
    spec.items = { { "key", Value("item-key") }, { "both", Value("item-both") } };
    spec.intItems = { { 1, Value("item-1") } };
    return spec;
}

// A callable of the host that gives its first argument back
UserCallable Ident()
{
    return UserCallable([](const UserCallableParams& params) { return params["x"]; }, { ArgInfo("x", true) });
}

// A callable that hands every argument to `fn`
UserCallable Probe(std::function<Value(const UserCallableParams&)> fn)
{
    return UserCallable(std::move(fn), { ArgInfo("x", true) });
}

template<typename Fn>
bool Throws(const Fn& fn, ErrorCode code)
{
    try
    {
        fn();
    }
    catch (const ErrorInfo& error)
    {
        return error.GetCode() == code;
    }
    return false;
}
} // namespace

TEST(PublicHostObjectTest, StrPrintsAndReprInsideContainers)
{
    const ValuesMap params{ { "x", MakeToy() } };
    EXPECT_EQ("Тоу [<Toy>] Тоу|Тоу {'k': <Toy>} (<Toy>, 1)", Render("{{ x }} {{ [x] }} {{ x ~ '|' ~ x|string }} {{ {'k': x} }} {{ (x, 1) }}", params));
    EXPECT_EQ(L"Тоу [<Toy>] Тоу", RenderW(L"{{ x }} {{ [x] }} {{ x|string }}", params));
}

TEST(PublicHostObjectTest, AttributeBeforeItemAndItemBeforeAttribute)
{
    const ValuesMap params{ { "x", MakeToy(Rich()) } };
    // x.name is getattr, then getitem; x['name'] is getitem, then getattr, as in Jinja2
    EXPECT_EQ("attr-name item-key attr-both|item-key attr-name item-both|item-1|", Render("{{ x.name }} {{ x.key }} {{ x.both }}|{{ x['key'] }} {{ x['name'] }} {{ x['both'] }}|{{ x[1] }}|{{ x[2] }}", params));
    EXPECT_EQ("True False", Render("{{ x.missing is undefined }} {{ x.name is undefined }}", params));
    EXPECT_EQ("attr-both - attr-name", Render("{{ x|attr('both') }} {{ x|attr('key') or '-' }} {{ x|attr('name') }}", params));
    // No dict methods are added to a host object: a missing one is undefined
    EXPECT_EQ("True", Render("{{ x.items is undefined }}", params));
    EXPECT_EQ(L"attr-name item-key", RenderW(L"{{ x.name }} {{ x['key'] }}", params));

    // __getitem__ takes any key, hashable or not
    ToySpec typed;
    typed.typeKeys = true;
    const ValuesMap typedParams{ { "k", MakeToy(typed) } };
    EXPECT_EQ("list-key map-key list-key", Render("{{ k[[1]] }} {{ k[{}] }} {{ k[(1,)] }}", typedParams));
    EXPECT_EQ(L"list-key map-key", RenderW(L"{{ k[[1]] }} {{ k[{}] }}", typedParams));
    // A native dict takes none of these keys
    EXPECT_EQ("True", Render("{{ {}[[1]] is undefined }}", {}));
}

TEST(PublicHostObjectTest, SliceAsksTheObject)
{
    ToySpec sequence;
    sequence.sequence = std::vector<int64_t>{ 1, 2, 3 };
    auto spec = std::make_shared<const ToySpec>(sequence);
    const ValuesMap params{ { "x", MakeToy(spec) }, { "o", MakeToy(Rich()) } };
    EXPECT_EQ("[1, 2]|[2, 3]|[3, 2, 1]|[2]", Render("{{ x[0:2:1] }}|{{ x[1:] }}|{{ x[::-1] }}|{{ x[1:2] }}", params));
    // An omitted bound is None, not undefined
    Render("{{ x[1:] }}", params);
    ASSERT_EQ(3u, spec->seen.size());
    EXPECT_TRUE(spec->seen[0].IsInt());
    EXPECT_TRUE(spec->seen[1].IsNone());
    EXPECT_TRUE(spec->seen[2].IsNone());
    EXPECT_EQ(L"[2, 3]", RenderW(L"{{ x[1:] }}", params));
    // An object without items: Jinja2 passes the slice to __getitem__ without getitem's fallback
    EXPECT_NE(std::string::npos, Render("{{ o[1:2] }}", params).find("'Toy' object is not subscriptable"));
}

TEST(PublicHostObjectTest, TupleAndListPrintAndOperate)
{
    auto items = [](std::vector<Value> values, bool tuple) {
        ToySpec spec;
        spec.listOrTuple = true;
        spec.tuple = tuple;
        spec.len = values.size();
        spec.iteration = std::move(values);
        spec.indexable = true;
        return MakeToy(spec);
    };
    const ValuesMap params{ { "l", items({ Value(1) }, false) }, { "m", items({ Value(2) }, false) }, { "t", items({ Value(1), Value(2) }, true) }, { "u", items({ Value(1) }, true) } };
    EXPECT_EQ("[1, 2] [1, 3] (1, 2, 1, 2) (1, 1) True", Render("{{ l + m }} {{ l + [3] }} {{ t * 2 }} {{ 2 * u }} {{ l < m }}", params));
    EXPECT_EQ("[1, \"b\"]", Render("{{ [1, 'b']|tojson }}", {}));
    EXPECT_EQ("[1, 2]", Render("{{ t|tojson }}", params));
    EXPECT_EQ(L"(1, 2, 1, 2)", RenderW(L"{{ t * 2 }}", params));
}

TEST(PublicHostObjectTest, MarkupLikeObjectUnderAutoescape)
{
    ToySpec markupLike;
    markupLike.str = "<plain>";
    markupLike.html = "<b>Тоу</b>";
    ToySpec plain;
    plain.str = "<plain>";
    const ValuesMap params{ { "m", MakeToy(markupLike) }, { "p", MakeToy(plain) } };
    // str() without autoescape, __html__() with it, as markupsafe.escape has it
    EXPECT_EQ("<plain> <b>Тоу</b> &lt;plain&gt;|True False", Render("{{ m }} {% autoescape true %}{{ m }} {{ p }}{% endautoescape %}|{{ m is escaped }} {{ p is escaped }}", params));
    EXPECT_EQ("<b>Тоу</b> &lt;plain&gt;", Render("{{ m }} {{ p }}", params, { UndefinedPolicy::Default, true }));
    EXPECT_EQ(L"<b>Тоу</b> &lt;plain&gt;", RenderW(L"{% autoescape true %}{{ m }} {{ p }}{% endautoescape %}", params));
    EXPECT_EQ("<b>Тоу</b>|Тоу|&lt;b&gt;Тоу&lt;/b&gt;|<plain>", Render("{{ m|safe }}|{{ m|striptags }}|{{ m|forceescape }}|{{ m|string }}", params));
    EXPECT_EQ(L"<b>Тоу</b>|Тоу", RenderW(L"{{ m|safe }}|{{ m|striptags }}", params));
    // join escapes the rest when an item has __html__; a delimiter with it, and the operands of
    // `~`, are converted with str() first, so they do not
    EXPECT_EQ("<b>Тоу</b>&lt;i&gt;|&lt;i&gt;&lt;plain&gt;&lt;plain&gt;|&lt;plain&gt;&lt;i&gt;|&lt;i&gt;&lt;plain&gt;&lt;plain&gt;|<plain><i>",
              Render("{% autoescape true %}{{ [m, '<i>']|join }}|{{ ['<i>', p]|join(m) }}|{{ m ~ '<i>' }}|{{ '<i>' ~ p ~ m }}{% endautoescape %}|{{ m ~ '<i>' }}", params));
    EXPECT_EQ(L"<b>Тоу</b>&lt;i&gt;", RenderW(L"{% autoescape true %}{{ [m, '<i>']|join }}{% endautoescape %}", params));
    // xmlattr takes escape() of each value, which is __html__() of one that has it (docs/tasks/0367)
    EXPECT_EQ(R"( a="<b>Тоу</b>" b="&lt;plain&gt;")", Render("{{ dict(a=m, b=p)|xmlattr }}", params));
    EXPECT_EQ(LR"( a="<b>Тоу</b>" b="&lt;plain&gt;")", RenderW(L"{% autoescape true %}{{ dict(a=m, b=p)|xmlattr }}{% endautoescape %}", params));
}

TEST(PublicHostObjectTest, NumbersOfAnObject)
{
    ToySpec intOnly;
    intOnly.number = true;
    intOnly.toInt = Value(static_cast<int64_t>(42));
    ToySpec floatOnly;
    floatOnly.toFloat = Value(3.75);
    ToySpec both;
    both.number = true;
    both.toInt = Value(static_cast<int64_t>(7));
    both.toFloat = Value(2.5);
    ToySpec neither;
    const ValuesMap params{ { "i", MakeToy(intOnly) }, { "f", MakeToy(floatOnly) }, { "b", MakeToy(both) }, { "n", MakeToy(neither) } };
    EXPECT_EQ("True False True False", Render("{{ i is number }} {{ f is number }} {{ b is number }} {{ n is number }}", params));
    // int(x), then int(float(x)), then the default
    EXPECT_EQ("42 3 7 0 7", Render("{{ i|int }} {{ f|int }} {{ b|int }} {{ n|int }} {{ n|int(default=7) }}", params));
    // float(x), then the default
    EXPECT_EQ("0.0 3.75 2.5 0.0 1.5", Render("{{ i|float }} {{ f|float }} {{ b|float }} {{ n|float }} {{ n|float(default=1.5) }}", params));
    EXPECT_EQ(L"42 3 7 0 7", RenderW(L"{{ i|int }} {{ f|int }} {{ b|int }} {{ n|int }} {{ n|int(default=7) }}", params));
    EXPECT_EQ(L"True False", RenderW(L"{{ i is number }} {{ n is number }}", params));
    // An answer from ToInt that is not an integer is no int, and ToFloat is not asked
    ToySpec noInt;
    noInt.toInt = Value();
    noInt.toFloat = Value(2.5);
    EXPECT_EQ("0 7 2.5", Render("{{ x|int }} {{ x|int(default=7) }} {{ x|float }}", { { "x", MakeToy(noInt) } }));
}

TEST(PublicHostObjectTest, IdentityHoldsAcrossCalls)
{
    auto spec = std::make_shared<const ToySpec>();
    const auto object = MakeToy(spec);
    std::vector<Value> kept;
    auto keep = Probe([&kept](const UserCallableParams& params) {
        kept.emplace_back(params["x"]);
        return params["x"];
    });
    const ValuesMap params{ { "ident", Ident() }, { "keep", std::move(keep) }, { "o", object }, { "o2", MakeToy(spec) }, { "other", MakeToy() } };
    // Two calls, each handing the object back: one key, one object
    EXPECT_EQ("True|1|True|True", Render("{% set k = ident(o) %}{% set k2 = ident(o) %}{{ k is sameas k2 }}|{{ {ident(o): 1}[o] }}|{{ ident(o) is sameas o }}|{{ ident(o) == o2 }}", params));
    EXPECT_EQ("False|2", Render("{{ ident(o) is sameas other }}|{{ {o: 1, other: 2, ident(other): 2}|length }}", params));
    // The value the host sees is the host's own object, and so is what it gives back
    Render("{{ keep(o) }}{{ keep(ident(o)) }}", params);
    ASSERT_EQ(2u, kept.size());
    const auto* map = kept[0].GetIf<GenericMap>();
    ASSERT_NE(nullptr, map);
    const auto original = object.GetIf<GenericMap>()->AsHostObject();
    ASSERT_NE(nullptr, original);
    EXPECT_EQ(original.get(), map->AsHostObject().get());
    EXPECT_EQ(original.get(), kept[1].GetIf<GenericMap>()->AsHostObject().get());
    EXPECT_EQ(*object.GetIf<GenericMap>(), *map);
    // An object with an identity of its own is the key
    EXPECT_EQ("2 one two|True False", Render("{% set d = {o: 'one', other: 'two'} %}{{ d|length }} {{ d[o2] }} {{ d[other] }}|{{ o in d }} {{ 1 in d }}", params));
    // Two views of one object are one key; another object is another key
    EXPECT_EQ("2 one two|True False|[<Toy>, <Toy>]", Render("{% set d = {o: 'one', other: 'two'} %}{% set d2 = {o: 'x', o2: 'one'} %}{{ d|length }} {{ d2[o] }} {{ d[other] }}|{{ o in d }} {{ 1 in d }}|{{ [o, o2, other]|unique|list }}", params));
    ToySpec unhashable;
    unhashable.hashable = false;
    EXPECT_NE(std::string::npos, Render("{{ {u: 1} }}", { { "u", MakeToy(unhashable) } }).find("unhashable type: 'Toy'"));
    // What an object saw can hold the object itself: a cycle the test breaks
    spec->seen.clear();
}

TEST(PublicHostObjectTest, MappingReadsAsAMap)
{
    ToySpec spec;
    spec.mapping = true;
    spec.iteration = std::vector<Value>{ Value("b"), Value("a") };
    spec.indexable = true;
    spec.items = { { "a", Value(1) }, { "b", Value("x") } };
    spec.attrs = { { "keys", Value("attr-keys") } };
    spec.contains = std::vector<std::string>{ "a", "b" };
    spec.len = 2;
    const ValuesMap params{ { "m", MakeToy(spec) }, { "o", MakeToy(Rich()) } };
    EXPECT_EQ("True False|[('a', 1), ('b', 'x')]|[('b', 'x'), ('a', 1)]|{\"a\": 1, \"b\": \"x\"}| b=\"x\" a=\"1\"", Render("{{ m is mapping }} {{ o is mapping }}|{{ m|dictsort }}|{{ m|items|list }}|{{ m|tojson }}|{{ m|xmlattr }}", params));
    EXPECT_EQ("True False attr-keys 1 ['b', 'a'] 2 Тоу", Render("{{ 'a' in m }} {{ 'keys' in m }} {{ m.keys }} {{ m.a }} {{ m|list }} {{ m|length }} {{ m }}", params));
    EXPECT_EQ(L"[('a', 1), ('b', 'x')]", RenderW(L"{{ m|dictsort }}", params));
    EXPECT_NE(std::string::npos, Render("{{ o|dictsort }}", params).find("'Toy' object has no attribute 'items'"));
    // A C++ reader of the value gets the keys and items as the template does
    const auto* map = params.at("m").GetIf<GenericMap>();
    ASSERT_NE(nullptr, map);
    const auto items = map->GetItems();
    ASSERT_EQ(2u, items.size());
    EXPECT_EQ("b", items[0].first.AsString());
    EXPECT_EQ("x", items[0].second.AsString());
    EXPECT_EQ("a", items[1].first.AsString());
}

TEST(PublicHostObjectTest, LengthTruthAndIteration)
{
    ToySpec sized;
    sized.len = 3;
    ToySpec empty;
    empty.len = 0;
    ToySpec falsy;
    falsy.truth = false;
    ToySpec iterator;
    iterator.iteration = std::vector<Value>{ Value(1), Value("b"), MakeToy() };
    const ValuesMap params{ { "s", MakeToy(sized) }, { "e", MakeToy(empty) }, { "f", MakeToy(falsy) }, { "o", MakeToy() }, { "it", MakeToy(iterator) } };
    EXPECT_EQ("3 0|yes no no yes|False", Render("{{ s|length }} {{ e|count }}|{{ s and 'yes' or 'no' }} {{ e and 'yes' or 'no' }} {{ 'yes' if f else 'no' }} {{ 'yes' if o else 'no' }}|{{ not o }}", params));
    EXPECT_NE(std::string::npos, Render("{{ o|length }}", params).find("object of type 'Toy' has no len()"));
    // A single-pass list stays single-pass: no length, one trip
    EXPECT_EQ("1,b,Тоу,|[1, 'b', <Toy>]|1-b-Тоу|True False", Render("{% for i in it %}{{ i }},{% endfor %}|{{ it|list }}|{{ it|join('-') }}|{{ it is iterable }} {{ o is iterable }}", params));
    EXPECT_EQ(L"1,b,Тоу,", RenderW(L"{% for i in it %}{{ i }},{% endfor %}", params));
    EXPECT_NE(std::string::npos, Render("{% for i in o %}{% endfor %}", params).find("'Toy' object is not iterable"));
    // A sequence has a length of its own and is read twice
    ToySpec sequence;
    sequence.iteration = std::vector<Value>{ Value(1), Value(2) };
    sequence.indexable = true;
    sequence.len = 2;
    EXPECT_EQ("2|1,2,|1,2,|2", Render("{{ q|length }}|{% for i in q %}{{ i }},{% endfor %}|{% for i in q %}{{ i }},{% endfor %}|{{ q|list|length }}", { { "q", MakeToy(sequence) } }));
}

namespace
{
// A list that is walked once: no size, no indexer, and its enumerator can neither be copied nor rewound
class OnePass final : public IListItemAccessor
{
public:
    OnePass(std::vector<Value> items, std::shared_ptr<int> moves)
        : m_items(std::move(items))
        , m_moves(std::move(moves))
    {
    }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return nullptr; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_items, m_moves); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return std::nullopt; }

private:
    class Enumerator final : public IListEnumerator
    {
    public:
        Enumerator(std::vector<Value> items, std::shared_ptr<int> moves)
            : m_items(std::move(items))
            , m_moves(std::move(moves))
        {
        }
        void Reset() override { throw std::logic_error("a single-pass list was rewound"); }
        bool MoveNext() override
        {
            if (m_next == m_items.size())
            {
                return false;
            }
            ++*m_moves;
            ++m_next;
            return true;
        }
        [[nodiscard]] Value GetCurrent() const override { return m_items[m_next - 1]; }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { throw std::logic_error("a single-pass list was copied"); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(std::move(m_items), m_moves); }

    private:
        std::vector<Value> m_items;
        std::shared_ptr<int> m_moves;
        size_t m_next = 0;
    };

    std::vector<Value> m_items;
    std::shared_ptr<int> m_moves;
};

class OnePassObject final : public IHostObject
{
public:
    explicit OnePassObject(std::shared_ptr<int> moves)
        : m_moves(std::move(moves))
    {
    }

    [[nodiscard]] const char* TypeName() const override { return "Gen"; }
    [[nodiscard]] std::string Str() const override { return "gen"; }
    [[nodiscard]] std::string Repr() const override { return "<gen>"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] std::optional<GenericList> Iterate() const override
    {
        return GenericList(std::make_shared<const OnePass>(std::vector<Value>{ Value(1), Value(2), Value(3) }, m_moves));
    }

private:
    std::shared_ptr<int> m_moves;
};
} // namespace

TEST(PublicHostObjectTest, SinglePassIterationIsLazyAndNeverRewound)
{
    auto moves = std::make_shared<int>(0);
    const ValuesMap params{ { "it", MakeHostValue<OnePassObject>(moves) } };
    // Asking whether it iterates, and making the list, take no step
    EXPECT_EQ("True", Render("{{ it is iterable }}", params));
    EXPECT_EQ(0, *moves);
    EXPECT_EQ("1,2,3,", Render("{% for i in it %}{{ i }},{% endfor %}", params));
    EXPECT_EQ(3, *moves);
    *moves = 0;
    EXPECT_EQ("[1, 2, 3]|1-2-3|1|True", Render("{{ it|list }}|{{ it|join('-') }}|{{ it|first }}|{{ 2 in it }}", params));
    EXPECT_EQ(L"1,2,3,", RenderW(L"{% for i in it %}{{ i }},{% endfor %}", params));
}

namespace
{
// A sequence whose iter() differs from its items by index, as a Python list subclass that overrides __iter__
class OwnIterationSequence final : public IHostObject
{
public:
    explicit OwnIterationSequence(bool byIndex)
        : m_byIndex(byIndex)
    {
    }

    [[nodiscard]] const char* TypeName() const override { return "L"; }
    [[nodiscard]] std::string Str() const override { return "l"; }
    [[nodiscard]] std::string Repr() const override { return "<L>"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] bool IteratesByIndex() const override { return m_byIndex; }
    [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override
    {
        if (!key.IsInt() || key.AsInt() < 0 || key.AsInt() >= 3)
        {
            return std::nullopt;
        }
        return Value(key.AsInt() + 1);
    }
    [[nodiscard]] std::optional<size_t> Len() const override { return 3; }
    [[nodiscard]] bool ItemAtTo(size_t index, HostResult& out) const override
    {
        if (index >= 3)
        {
            return false;
        }
        out.Set(static_cast<int64_t>(index + 1));
        return true;
    }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] std::optional<GenericList> Iterate() const override { return MakeList({ Value("x"), Value("y") }); }

private:
    bool m_byIndex;
};
} // namespace

TEST(PublicHostObjectTest, SequenceThatIteratesByItsOwnIterate)
{
    const ValuesMap params{ { "own", MakeHostValue<OwnIterationSequence>(false) }, { "indexed", MakeHostValue<OwnIterationSequence>(true) } };
    EXPECT_EQ("xy|123", Render("{% for i in own %}{{ i }}{% endfor %}|{% for i in indexed %}{{ i }}{% endfor %}", params));
    // The loop's length is the object's Len, as Jinja2's is len(iterable); `last` is where its iteration ends
    EXPECT_EQ("x-y|['x', 'y']|3True", Render("{{ own|join('-') }}|{{ own|list }}|{% for i in own %}{{ loop.length if loop.last }}{{ loop.last if loop.last }}{% endfor %}", params));
    // Its items by index stay its own, and so do the operators of a list
    EXPECT_EQ("2|3|[1, 2, 3, 0]|[1, 2, 3, 1, 2, 3]", Render("{{ own[1] }}|{{ own|length }}|{{ own + [0] }}|{{ own * 2 }}", params));
    EXPECT_EQ(L"xy", RenderW(L"{% for i in own %}{{ i }}{% endfor %}", params));
}

TEST(PublicHostObjectTest, ContainsThenIterationAndReversed)
{
    ToySpec withContains;
    withContains.contains = std::vector<std::string>{ "a" };
    ToySpec withIteration;
    withIteration.iteration = std::vector<Value>{ Value(1), Value(2) };
    ToySpec sequence;
    sequence.sequence = std::vector<int64_t>{ 1, 2, 3 };
    const ValuesMap params{ { "c", MakeToy(withContains) }, { "i", MakeToy(withIteration) }, { "o", MakeToy() }, { "x", MakeToy(sequence) } };
    EXPECT_EQ("True False True False", Render("{{ 'a' in c }} {{ 'b' in c }} {{ 2 in i }} {{ 3 in i }}", params));
    EXPECT_NE(std::string::npos, Render("{{ 1 in o }}", params).find("argument of type 'Toy' is not iterable"));
    // A host object in a list is found by its __eq__
    ToySpec equalsTwo;
    equalsTwo.equalsInt = 2;
    EXPECT_EQ("True False", Render("{{ 2 in [x] }} {{ 3 in [x] }}", { { "x", MakeToy(equalsTwo) } }));
    EXPECT_EQ("3|[3, 2, 1]", Render("{{ x|last }}|{{ x|reverse|list }}", params));
    EXPECT_NE(std::string::npos, Render("{{ o|last }}", params).find("'Toy' object is not reversible"));
}

TEST(PublicHostObjectTest, EqualityAsksEitherOperandThenIdentity)
{
    ToySpec equalsTwo;
    equalsTwo.equalsInt = 2;
    auto shared = std::make_shared<const ToySpec>();
    const ValuesMap params{ { "two", MakeToy(equalsTwo) }, { "a", MakeToy(shared) }, { "a2", MakeToy(shared) }, { "b", MakeToy() } };
    EXPECT_EQ("True True False True|True True False True|True True", Render("{{ two == 2 }} {{ 2 == two }} {{ two == 3 }} {{ two != 3 }}|{{ a == a }} {{ a == a2 }} {{ a == b }} {{ a != b }}|{{ a is sameas a2 }} {{ a == a2 and not (a is sameas b) }}", params));
    EXPECT_EQ("False False", Render("{{ a == 'Тоу' }} {{ a == none }}", params));
    EXPECT_NE(std::string::npos, Render("{{ a < 1 }}", params).find("'<' not supported between instances of 'Toy' and 'int'"));
    // The other operand reaches the object as the template's own value
    auto spec = std::make_shared<const ToySpec>();
    Render("{{ x == m }}", { { "x", MakeToy(spec) }, { "m", MakeToy(shared) } });
    ASSERT_EQ(1u, spec->seen.size());
    EXPECT_EQ(shared.get(), spec->seen[0].GetIf<GenericMap>()->AsHostObject()->Identity());
    // What an object saw can hold the object itself: a cycle the test breaks
    spec->seen.clear();
    shared->seen.clear();
}

TEST(PublicHostObjectTest, CallsWithPositionalAndKeywordArguments)
{
    ToySpec spec;
    spec.callable = true;
    spec.attrs = { { "method", MakeToy(spec) } };
    const ValuesMap params{ { "f", MakeToy(spec) }, { "o", MakeToy() } };
    EXPECT_EQ("called(2,k=v) called(0) True False", Render("{{ f(1, 2, k='v') }} {{ f.method() }} {{ f is callable }} {{ o is callable }}", params));
    EXPECT_EQ(L"called(1)", RenderW(L"{{ f(1) }}", params));
    // A call block passes caller=, as to any callable
    EXPECT_EQ("called(1,caller=<callable>)", Render("{% call f(1) %}body{% endcall %}", params));
    EXPECT_NE(std::string::npos, Render("{{ o() }}", params).find("'Toy' object is not callable"));
}

TEST(PublicHostObjectTest, TemplateCallableIsLentForTheCall)
{
    auto spec = std::make_shared<ToySpec>();
    spec->callable = true;
    const ValuesMap params{ { "f", MakeToy(std::shared_ptr<const ToySpec>(spec)) } };
    EXPECT_EQ("called(1,k=<callable>)", Render("{% macro m() %}M{% endmacro %}{{ f(1, k=m) }}", params));
    // A call block passes caller=; the object called it during the call
    EXPECT_EQ("called(0,caller=<callable>)", Render("{% call f() %}body{% endcall %}", params));
    EXPECT_EQ("body", spec->keptResult);
    // Called after the call it was lent for, the macro has expired
    ASSERT_TRUE(spec->kept.has_value());
    UserCallableParams none;
    none.paramsParsed = true;
    EXPECT_TRUE(Throws([&] { spec->kept->callable(none); }, ErrorCode::TemplateExpired));
}

TEST(PublicHostObjectTest, UndefinedReachesTheObjectDescribed)
{
    auto spec = std::make_shared<ToySpec>();
    spec->callable = true;
    spec->attrs = { { "u", MakeUndefined({ UndefinedPolicy::Strict, "u", "Toy object", true, "" }) } };
    const ValuesMap params{ { "f", MakeToy(std::shared_ptr<const ToySpec>(spec)) } };

    for (const auto policy : { UndefinedPolicy::Default, UndefinedPolicy::Strict, UndefinedPolicy::Chainable, UndefinedPolicy::Debug })
    {
        Render("{{ f(nope) }}", params, { policy });
        ASSERT_EQ(1u, spec->seen.size());
        const auto described = UndefinedOf(spec->seen[0]);
        ASSERT_TRUE(described.has_value());
        EXPECT_EQ(policy, described.value().policy);
        EXPECT_EQ("nope", described.value().name);
        EXPECT_EQ("", described.value().objType);
        EXPECT_FALSE(UndefinedOf(Value(1)).has_value());
    }
    // A missing attribute and an item key
    Render("{{ f(f.missing) }}", params);
    auto described = UndefinedOf(spec->seen[0]);
    ASSERT_TRUE(described.has_value());
    EXPECT_EQ("missing", described.value().name);
    EXPECT_EQ("Toy object", described.value().objType);
    EXPECT_TRUE(described.value().isAttr);
    // An undefined key reaches GetItem described as well
    auto keyed = std::make_shared<const ToySpec>(Rich());
    Render("{{ k[nope] }}", { { "k", MakeToy(keyed) } });
    ASSERT_EQ(1u, keyed->seen.size());
    ASSERT_TRUE(UndefinedOf(keyed->seen[0]).has_value());
    EXPECT_EQ("nope", UndefinedOf(keyed->seen[0]).value().name);
}

TEST(PublicHostObjectTest, UndefinedComesBackAsUndefined)
{
    ToySpec spec;
    spec.attrs = { { "strict", MakeUndefined({ UndefinedPolicy::Strict, "strict", "", true, "" }) },
                   { "plain", MakeUndefined({ UndefinedPolicy::Default, "plain", "", true, "" }) },
                   { "hinted", MakeUndefined({ UndefinedPolicy::Strict, "hinted", "", true, "no such thing here" }) },
                   { "debug", MakeUndefined({ UndefinedPolicy::Debug, "debug", "", true, "" }) } };
    const ValuesMap params{ { "o", MakeToy(spec) } };
    EXPECT_EQ("True|True|[]|", Render("{{ o.plain is undefined }}|{{ o.strict is undefined }}|{{ [o.plain]|reject('undefined')|list }}|{{ o.plain }}", params));
    // The policy and the message are the description's
    EXPECT_NE(std::string::npos, Render("{{ o.strict }}", params).find("'strict' is undefined"));
    EXPECT_NE(std::string::npos, Render("{{ o.hinted }}", params).find("no such thing here"));
    EXPECT_EQ("{{ debug }}", Render("{{ o.debug }}", params));
    EXPECT_EQ("", Render("{{ o.plain }}", params));
    EXPECT_NE(std::string::npos, Render("{{ o.plain.x }}", params).find("'plain' is undefined"));

    // A host callable that returns it
    auto make = [](const UndefinedDescription& description) {
        return UserCallable([description](const UserCallableParams&) { return MakeUndefined(description); }, {});
    };
    const ValuesMap callables{ { "plain", make({ UndefinedPolicy::Default, "p", "", true, "" }) }, { "strict", make({ UndefinedPolicy::Strict, "s", "", true, "strict hint" }) } };
    EXPECT_EQ("True|True|", Render("{{ plain() is undefined }}|{{ strict() is undefined }}|{{ plain() }}", callables));
    const auto printed = Render("{{ strict() }}", callables);
    EXPECT_NE(std::string::npos, printed.find("strict hint"));
    EXPECT_EQ(0u, printed.find("error:"));
    EXPECT_NE(std::string::npos, Render("{{ strict() }}", callables, { UndefinedPolicy::Default }).find("strict hint"));
    // A description with no name or hint keeps its policy: strict still fails to print, debug prints
    const ValuesMap unnamed{ { "strict", make({ UndefinedPolicy::Strict, "", "", true, "" }) }, { "debug", make({ UndefinedPolicy::Debug, "", "", true, "" }) } };
    EXPECT_EQ(0u, Render("{{ strict() }}", unnamed).find("error:"));
    EXPECT_EQ("True", Render("{{ strict() is undefined }}", unnamed));
}

TEST(PublicHostObjectTest, KeepUndefinedGivesCallablesUndefined)
{
    std::vector<Value> seen;
    auto record = [&seen](const UserCallableParams& params) {
        seen.clear();
        seen.emplace_back(params["x"]);
        if (const auto* positional = params.extraPosArgs.GetIf<ValuesList>())
        {
            seen.insert(seen.end(), positional->begin(), positional->end());
        }
        if (const auto* keywords = params.extraKwArgs.GetIf<ValuesMap>())
        {
            for (const auto& [name, value] : *keywords)
            {
                seen.push_back(value);
            }
        }
        return Value(1);
    };
    UserCallable plain({ record }, { ArgInfo("x"), ArgInfo(ArgInfo::VarArgs), ArgInfo(ArgInfo::VarKwArgs) });
    UserCallable keeping = plain;
    keeping.keepUndefined = true;
    // A copy and a move carry the flag
    UserCallable moved{ UserCallable(keeping) };
    UserCallable assigned;
    assigned = keeping;
    EXPECT_TRUE(moved.keepUndefined);
    EXPECT_TRUE(assigned.keepUndefined);
    const ValuesMap params{ { "plain", plain }, { "keeping", keeping }, { "moved", moved }, { "assigned", assigned } };

    // Without the flag an undefined argument is None, as before
    Render("{{ plain(a, b, k=c) }}", params);
    ASSERT_EQ(3u, seen.size());
    for (const auto& value : seen)
    {
        EXPECT_TRUE(value.IsNone());
        EXPECT_FALSE(UndefinedOf(value).has_value());
    }
    for (const char* name : { "keeping", "moved", "assigned" })
    {
        Render(std::string("{{ ") + name + "(a, b, k=c) }}", params);
        ASSERT_EQ(3u, seen.size()) << name;
        const std::vector<std::string> expected{ "a", "b", "c" };
        for (size_t i = 0; i != seen.size(); ++i)
        {
            const auto described = UndefinedOf(seen[i]);
            ASSERT_TRUE(described.has_value()) << name << i;
            EXPECT_EQ(expected[i], described.value().name);
        }
    }
    // A defined value is untouched, a missing attribute is described as one
    Render("{{ keeping(1, {}.nope, k=[]) }}", params);
    ASSERT_EQ(3u, seen.size());
    EXPECT_TRUE(seen[0].IsInt());
    const auto described = UndefinedOf(seen[1]);
    ASSERT_TRUE(described.has_value());
    EXPECT_EQ("nope", described.value().name);
    EXPECT_EQ("dict object", described.value().objType);
    EXPECT_TRUE(seen[2].IsList());
    // And it goes back: the template sees undefined, with the policy it had
    // Without the flag it comes back as None
    EXPECT_EQ("False", Render("{{ echo(a) is undefined }}", { { "echo", UserCallable([](const UserCallableParams& p) { return p["x"]; }, { ArgInfo("x") }) } }));
    UserCallable echo([](const UserCallableParams& p) { return p["x"]; }, { ArgInfo("x") });
    echo.keepUndefined = true;
    const auto text = Render("{{ echo(nope) is undefined }} {{ echo(nope) }}", { { "echo", echo } }, { UndefinedPolicy::Strict });
    EXPECT_EQ(0u, text.find("error:"));
    EXPECT_NE(std::string::npos, text.find("'nope' is undefined"));
    EXPECT_EQ("True ", Render("{{ echo(nope) is undefined }} {{ echo(nope) }}", { { "echo", echo } }));
}

TEST(PublicHostObjectTest, ExportedEngineValuesKeepTupleIdentityAndKeys)
{
    std::vector<Value> seen;
    auto probe = Probe([&seen](const UserCallableParams& params) {
        seen.emplace_back(params["x"]);
        return Value(1);
    });
    const ValuesMap params{ { "probe", std::move(probe) } };

    // 7a: a tuple is a tuple, nested too, and a list is not
    Render("{{ probe((1, [2, (3,)])) }}{{ probe([1, 2]) }}{{ probe(1, 2) }}", params);
    ASSERT_GE(seen.size(), 2u);
    const auto* tuple = seen[0].GetIf<GenericList>();
    ASSERT_NE(nullptr, tuple);
    EXPECT_TRUE(tuple->IsTuple());
    ASSERT_EQ(2u, tuple->GetSize().value_or(0));
    std::vector<Value> inner;
    for (auto it = tuple->begin(); it != tuple->end(); ++it)
    {
        inner.push_back(*it);
    }
    ASSERT_EQ(2u, inner.size());
    const auto* nestedList = inner[1].GetIf<GenericList>();
    ASSERT_NE(nullptr, nestedList);
    EXPECT_FALSE(nestedList->IsTuple());
    std::vector<Value> nested;
    for (auto it = nestedList->begin(); it != nestedList->end(); ++it)
    {
        nested.push_back(*it);
    }
    ASSERT_EQ(2u, nested.size());
    ASSERT_NE(nullptr, nested[1].GetIf<GenericList>());
    EXPECT_TRUE(nested[1].GetIf<GenericList>()->IsTuple());
    EXPECT_FALSE(seen[1].GetIf<GenericList>()->IsTuple());

    // 7c: the keys of a dict are its own, not strings that spell alike
    seen.clear();
    Render("{{ probe({1: 'a', '1': 'b', (1, 2): 'c'}) }}", params);
    ASSERT_EQ(1u, seen.size());
    const auto* dict = seen[0].GetIf<GenericMap>();
    ASSERT_NE(nullptr, dict);
    const auto items = dict->GetItems();
    ASSERT_EQ(3u, items.size());
    EXPECT_TRUE(items[0].first.IsInt());
    EXPECT_EQ(1, items[0].first.AsInt());
    EXPECT_EQ("a", items[0].second.AsString());
    EXPECT_TRUE(items[1].first.IsString());
    EXPECT_EQ("1", items[1].first.AsString());
    EXPECT_EQ("b", items[1].second.AsString());
    ASSERT_NE(nullptr, items[2].first.GetIf<GenericList>());
    EXPECT_TRUE(items[2].first.GetIf<GenericList>()->IsTuple());
    // A dict with string keys is unchanged
    seen.clear();
    Render("{{ probe({'a': 1, 'b': 2}) }}", params);
    const auto plain = seen[0].GetIf<GenericMap>()->GetItems();
    ASSERT_EQ(2u, plain.size());
    EXPECT_EQ("a", plain[0].first.AsString());
    EXPECT_EQ(2, plain[1].second.AsInt());
}

namespace
{
// Walks a value the way a binding converts one, stopping at a list or dict it has seen: the memo is the identity
struct Walker
{
    std::set<const void*> seen;
    int visited = 0;
    int repeats = 0;

    void Walk(const Value& value)
    {
        if (const auto* list = value.GetIf<GenericList>())
        {
            if (!seen.insert(list->GetIdentity()).second)
            {
                ++repeats;
                return;
            }
            for (auto it = list->begin(); it != list->end(); ++it)
            {
                Walk(*it);
            }
        }
        else if (const auto* map = value.GetIf<GenericMap>())
        {
            if (!seen.insert(map->GetIdentity()).second)
            {
                ++repeats;
                return;
            }
            for (const auto& [key, item] : map->GetItems())
            {
                Walk(item);
            }
        }
        ++visited;
    }
};
} // namespace

TEST(PublicHostObjectTest, ExportedEngineContainersHaveAStableIdentity)
{
    Walker walker;
    auto walk = Probe([&walker](const UserCallableParams& params) {
        walker.Walk(params["x"]);
        return Value(walker.repeats);
    });
    std::vector<Value> seen;
    auto probe = Probe([&seen](const UserCallableParams& params) {
        seen.emplace_back(params["x"]);
        return Value(1);
    });
    const ValuesMap params{ { "walk", std::move(walk) }, { "probe", std::move(probe) } };
    // A list that contains itself ends the walk on the repeated identity
    EXPECT_EQ("1", Render("{% set xs = [] %}{% do xs.append(xs) %}{{ walk(xs) }}", params));
    EXPECT_EQ(1, walker.repeats);
    EXPECT_EQ(0, walker.visited - 1);
    walker = {};
    EXPECT_EQ("1", Render("{% set d = {} %}{% do d.update(self=d) %}{{ walk(d) }}", params));
    walker = {};
    EXPECT_EQ("1", Render("{% set d = {'k': []} %}{% do d['k'].append(d) %}{{ walk(d) }}", params));
    // A dict with a key that is not a string goes out as a copy (CreateSnapshot), so one that
    // holds itself is RecursionError, never a stack overflow
    for (const std::string source : { "{% set d = {1: 'a'} %}{% do d.update(self=d) %}{{ walk(d) }}", "{% set d = {1: 'a'} %}{% do d.update({(1, 2): d}) %}{{ walk(d) }}" })
    {
        walker = {};
        const auto result = Render(source, params);
        EXPECT_NE(std::string::npos, result.find("Maximum recursion depth exceeded")) << result;
    }

    // Two exports of one list, one dict, one tuple: one identity; another list another
    Render("{% set xs = [1] %}{% set d = {'a': 1} %}{% set t = (1,) %}{{ probe(xs) }}{{ probe(xs) }}{{ probe(d) }}{{ probe(d) }}{{ probe(t) }}{{ probe(t) }}{{ probe([1]) }}", params);
    ASSERT_EQ(7u, seen.size());
    EXPECT_EQ(seen[0].GetIf<GenericList>()->GetIdentity(), seen[1].GetIf<GenericList>()->GetIdentity());
    EXPECT_EQ(seen[2].GetIf<GenericMap>()->GetIdentity(), seen[3].GetIf<GenericMap>()->GetIdentity());
    EXPECT_EQ(seen[4].GetIf<GenericList>()->GetIdentity(), seen[5].GetIf<GenericList>()->GetIdentity());
    EXPECT_NE(seen[0].GetIf<GenericList>()->GetIdentity(), seen[6].GetIf<GenericList>()->GetIdentity());
    EXPECT_NE(nullptr, seen[0].GetIf<GenericList>()->GetIdentity());

    // A dict with a key that is not a string goes out as a copy; the copy keeps the dict's storage, so a later dict
    // never shares the identity of one a host still holds
    seen.clear();
    Render("{{ probe({1: 'a'}) }}", params);
    Render("{{ probe({2: 'b'}) }}", params);
    ASSERT_EQ(2u, seen.size());
    EXPECT_NE(seen[0].GetIf<GenericMap>()->GetIdentity(), seen[1].GetIf<GenericMap>()->GetIdentity());
}

TEST(PublicHostObjectTest, MembersOfTemplateObjectsAreLentForTheCall)
{
    std::vector<Value> kept;
    std::vector<std::string> results;
    auto call = [&](const Value& callable, ValuesList args) {
        const auto* fn = callable.GetIf<UserCallable>();
        if (!fn)
        {
            results.emplace_back("<none>");
            return;
        }
        UserCallableParams params;
        params.paramsParsed = true;
        params.extraPosArgs = Value(std::move(args));
        params.extraKwArgs = Value(ValuesMap());
        results.push_back(ToString(fn->callable(params)));
        kept.push_back(callable);
    };
    auto read = Probe([&](const UserCallableParams& params) {
        const auto& x = params["x"];
        if (const auto* map = x.GetIf<GenericMap>())
        {
            if (map->HasValue("cycle"))
            {
                call(map->GetValueByName("cycle"), { Value("a"), Value("b") });
            }
            for (const auto& [keyValue, value] : map->GetItems())
            {
                const auto key = keyValue.IsString() ? keyValue.AsString() : std::string();
                if (value.IsCallable() && (key == "m" || key == "fn" || key == "next"))
                {
                    call(value, {});
                }
            }
        }
        else if (const auto* list = x.GetIf<GenericList>())
        {
            for (auto it = list->begin(); it != list->end(); ++it)
            {
                call(*it, {});
            }
        }
        return Value("ok");
    });
    const ValuesMap params{ { "read", std::move(read) } };
    const std::string macro = "{% macro m() %}M{% endmacro %}";

    // A macro in a dict, in a list, in a tuple, in a namespace, in a nested container
    EXPECT_EQ("ok", Render(macro + "{{ read({'m': m}) }}", params));
    EXPECT_EQ(std::vector<std::string>({ "M" }), results);
    results.clear();
    EXPECT_EQ("ok", Render(macro + "{{ read([m, m]) }}", params));
    EXPECT_EQ(std::vector<std::string>({ "M", "M" }), results);
    results.clear();
    EXPECT_EQ("ok", Render(macro + "{{ read((m, 1)) }}", params));
    EXPECT_EQ(std::vector<std::string>({ "M", "<none>" }), results);
    results.clear();
    EXPECT_EQ("ok", Render(macro + "{% set ns = namespace(fn=m) %}{{ read(ns) }}", params));
    EXPECT_EQ(std::vector<std::string>({ "M" }), results);
    results.clear();
    EXPECT_EQ("ok", Render(macro + "{{ read([{'k': m}]) }}", params));
    EXPECT_EQ(std::vector<std::string>({ "<none>" }), results);
    results.clear();
    // loop.cycle and a cycler's next
    EXPECT_EQ("okok", Render("{% for i in [1, 2] %}{{ read(loop) }}{% endfor %}", params));
    EXPECT_EQ(std::vector<std::string>({ "a", "b" }), results);
    results.clear();
    EXPECT_EQ("ok", Render("{% set c = cycler('x', 'y') %}{{ read(c) }}", params));
    EXPECT_EQ(std::vector<std::string>({ "x" }), results);
    // Called after the call they were lent for, they have expired
    ASSERT_FALSE(kept.empty());
    for (const auto& callable : kept)
    {
        UserCallableParams none;
        none.paramsParsed = true;
        EXPECT_TRUE(Throws([&] { callable.GetIf<UserCallable>()->callable(none); }, ErrorCode::TemplateExpired));
    }
}

namespace
{
// An object that counts its constructions and destructions, to see when the value that carries it lets go of it
struct LifeCount
{
    int alive = 0;
    int made = 0;
};

class Counted final : public IHostObject
{
public:
    Counted(LifeCount& count, std::string name)
        : m_count(&count)
        , m_name(std::move(name))
    {
        ++m_count->alive;
        ++m_count->made;
    }
    Counted(const Counted&) = delete;
    Counted& operator=(const Counted&) = delete;
    ~Counted() override { --m_count->alive; }

    [[nodiscard]] const char* TypeName() const override { return "Counted"; }
    [[nodiscard]] std::string Str() const override { return m_name; }
    [[nodiscard]] std::string Repr() const override { return "<" + m_name + ">"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override { return name == "name" ? std::optional<Value>(Value(m_name)) : std::nullopt; }
    [[nodiscard]] bool IsCallable() const override { return true; }
    [[nodiscard]] Value Call(const UserCallableParams& params) const override { return Value(m_name + "!" + AsString(params.extraPosArgs.GetIf<ValuesList>()->size())); }

private:
    static std::string AsString(size_t n) { return std::to_string(n); }

    LifeCount* m_count;
    std::string m_name;
};

// More aligned than `new` guarantees: made in its own allocation, as the library cannot place it in a block of its own.
// The padding is the point, which MSVC warns about (C4324)
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4324)
#endif
class alignas(64) WideCounted final : public IHostObject
{
public:
    explicit WideCounted(LifeCount& count)
        : m_count(&count)
    {
        ++m_count->alive;
    }
    WideCounted(const WideCounted&) = delete;
    WideCounted& operator=(const WideCounted&) = delete;
    ~WideCounted() override { --m_count->alive; }

    [[nodiscard]] const char* TypeName() const override { return "WideCounted"; }
    [[nodiscard]] std::string Str() const override { return std::to_string(reinterpret_cast<uintptr_t>(this) % 64); }
    [[nodiscard]] std::string Repr() const override { return Str(); }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view) const override { return std::nullopt; }

private:
    LifeCount* m_count;
};
#ifdef _MSC_VER
#pragma warning(pop)
#endif

class ThrowsOnConstruction final : public IHostObject
{
public:
    explicit ThrowsOnConstruction(LifeCount& count)
    {
        ++count.made;
        throw std::runtime_error("no object");
    }
    [[nodiscard]] const char* TypeName() const override { return "ThrowsOnConstruction"; }
    [[nodiscard]] std::string Str() const override { return {}; }
    [[nodiscard]] std::string Repr() const override { return {}; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view) const override { return std::nullopt; }
};
} // namespace

TEST(PublicHostObjectTest, ValueMadeInPlaceOwnsItsObjectUntilTheLastReference)
{
    LifeCount count;
    {
        Value first = MakeHostValue<Counted>(count, "obj");
        EXPECT_EQ(1, count.alive);
        {
            // A copy shares the object; a render's own reference to it ends with the render
            Value second = first;
            const ValuesMap params{ { "o", second } };
            EXPECT_EQ("obj|obj|[<obj>]|obj!2", Render("{{ o }}|{{ o.name }}|{{ [o] }}|{{ o(1, 2) }}", params));
            // The map hands out the object, which keeps the value alive
            const auto object = first.GetIf<GenericMap>()->AsHostObject();
            ASSERT_NE(nullptr, object);
            second = Value();
            first = Value();
            EXPECT_EQ(1, count.alive);
            EXPECT_STREQ("Counted", object->TypeName());
        }
        EXPECT_EQ(0, count.alive);
    }
    EXPECT_EQ(1, count.made);
}

TEST(PublicHostObjectTest, ValueMadeInPlaceSurvivesTheRenderAndComesBackAsItself)
{
    LifeCount count;
    Value kept;
    auto keep = Probe([&kept](const UserCallableParams& params) {
        kept = params["x"];
        return params["x"];
    });
    {
        const ValuesMap params{ { "keep", std::move(keep) }, { "o", MakeHostValue<Counted>(count, "obj") } };
        EXPECT_EQ("obj|True", Render("{{ keep(o) }}|{{ keep(o) is sameas o }}", params));
        EXPECT_EQ(1, count.alive);
    }
    // The params are gone; the host still holds what the call was handed
    ASSERT_NE(nullptr, kept.GetIf<GenericMap>());
    EXPECT_EQ(1, count.alive);
    EXPECT_EQ("obj", Render("{{ o }}", { { "o", kept } }));
    kept = Value();
    EXPECT_EQ(0, count.alive);
}

TEST(PublicHostObjectTest, ValueMadeInPlaceHandlesOverAlignedAndFailingObjects)
{
    LifeCount count;
    {
        const Value wide = MakeHostValue<WideCounted>(count);
        EXPECT_EQ(1, count.alive);
        EXPECT_EQ("0", Render("{{ o }}", { { "o", wide } }));
    }
    EXPECT_EQ(0, count.alive);
    EXPECT_THROW(MakeHostValue<ThrowsOnConstruction>(count), std::runtime_error);
    EXPECT_EQ(1, count.made);
}

TEST(PublicHostObjectTest, ValueMadeInPlaceLivesAcrossThreads)
{
    LifeCount count;
    Value value = MakeHostValue<Counted>(count, "obj");
    std::vector<std::thread> threads;
    threads.reserve(4);
    std::atomic<int> rendered{ 0 };
    for (int i = 0; i < 4; ++i)
    {
        threads.emplace_back([&value, &rendered] {
            for (int n = 0; n < 200; ++n)
            {
                Value copy = value;
                const ValuesMap params{ { "o", copy } };
                if (Render("{{ o.name }}", params) == "obj")
                {
                    ++rendered;
                }
            }
        });
    }
    for (auto& thread : threads)
    {
        thread.join();
    }
    EXPECT_EQ(800, rendered.load());
    EXPECT_EQ(1, count.alive);
    value = Value();
    EXPECT_EQ(0, count.alive);
}

namespace
{
// A host list with attributes and string keys, which the template can shorten while it loops (`s.pop()`), for the fast
// reads (GetAttrTo, GetItemTo, ItemAtTo) against the D2a forms they default to
struct SeqState
{
    std::vector<Value> items;
    std::map<std::string, Value> attrs;
    std::map<std::string, Value> keyed;
    // The last key GetItemTo saw, bytes as given
    std::string lastKey;
    // How many reads the fast forms answered
    int fastReads = 0;
    // What Len adds to the number of items: a length that runs ahead of them
    size_t extraLen = 0;
};

// The items as the host has them now: the size is read at each step
class LiveList final : public IListItemAccessor
    , private IIndexBasedAccessor
{
public:
    explicit LiveList(std::shared_ptr<SeqState> state)
        : m_state(std::move(state))
    {
    }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_state); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_state->items.size(); }

private:
    class Enumerator final : public IListEnumerator
    {
    public:
        explicit Enumerator(std::shared_ptr<SeqState> state)
            : m_state(std::move(state))
        {
        }
        void Reset() override { m_next = 0; }
        bool MoveNext() override
        {
            if (m_next >= m_state->items.size())
            {
                return false;
            }
            m_current = m_next++;
            return true;
        }
        [[nodiscard]] Value GetCurrent() const override { return m_current < m_state->items.size() ? m_state->items[m_current] : Value(); }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(*this); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(*this); }

    private:
        std::shared_ptr<SeqState> m_state;
        size_t m_next = 0;
        size_t m_current = 0;
    };

    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override { return m_state->items[static_cast<size_t>(idx)]; }

    std::shared_ptr<SeqState> m_state;
};

// `Fast` overrides the three fast reads, writing scalars and text straight into the result; the other answers the D2a
// forms only
template<bool Fast>
class SeqObject final : public IHostObject
{
public:
    explicit SeqObject(std::shared_ptr<SeqState> state)
        : m_state(std::move(state))
    {
    }

    [[nodiscard]] const char* TypeName() const override { return "Seq"; }
    [[nodiscard]] std::string Str() const override { return "seq"; }
    [[nodiscard]] std::string Repr() const override { return "<Seq>"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        if (name == "pop")
        {
            auto state = m_state;
            return Value(UserCallable(
                [state](const UserCallableParams& /*params*/) {
                    Value last = state->items.back();
                    state->items.pop_back();
                    return last;
                },
                {}));
        }
        return Find(m_state->attrs, std::string(name));
    }
    [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override
    {
        if (key.IsString())
        {
            m_state->lastKey = key.AsString();
            return Find(m_state->keyed, key.AsString());
        }
        if (key.IsInt() && key.AsInt() >= 0 && static_cast<size_t>(key.AsInt()) < m_state->items.size())
        {
            return m_state->items[static_cast<size_t>(key.AsInt())];
        }
        return std::nullopt;
    }
    [[nodiscard]] bool GetAttrTo(std::string_view name, HostResult& out) const override
    {
        if constexpr (!Fast)
        {
            return IHostObject::GetAttrTo(name, out);
        }
        if (name == "pop")
        {
            return IHostObject::GetAttrTo(name, out);
        }
        const auto pos = m_state->attrs.find(std::string(name));
        return pos != m_state->attrs.end() && Write(pos->second, out);
    }
    [[nodiscard]] bool GetItemTo(std::string_view key, HostResult& out) const override
    {
        if constexpr (!Fast)
        {
            return IHostObject::GetItemTo(key, out);
        }
        m_state->lastKey = std::string(key);
        const auto pos = m_state->keyed.find(m_state->lastKey);
        return pos != m_state->keyed.end() && Write(pos->second, out);
    }
    [[nodiscard]] bool ItemAtTo(size_t index, HostResult& out) const override
    {
        if constexpr (!Fast)
        {
            return IHostObject::ItemAtTo(index, out);
        }
        return index < m_state->items.size() && Write(m_state->items[index], out);
    }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] std::optional<GenericList> Iterate() const override { return GenericList(std::make_shared<const LiveList>(m_state)); }
    [[nodiscard]] std::optional<size_t> Len() const override { return m_state->items.size() + m_state->extraLen; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] const void* Identity() const override { return m_state.get(); }

private:
    bool Write(const Value& value, HostResult& out) const
    {
        ++m_state->fastReads;
        if (value.IsNone())
        {
            out.SetNone();
        }
        else if (const auto* flag = value.GetIf<bool>())
        {
            out.Set(*flag);
        }
        else if (const auto* number = value.GetIf<int64_t>())
        {
            out.Set(*number);
        }
        else if (const auto* real = value.GetIf<double>())
        {
            out.Set(*real);
        }
        else if (value.IsMarkup())
        {
            out.SetMarkup(value.AsString());
        }
        else if (const auto* text = value.GetIf<std::string>())
        {
            out.SetString(*text);
        }
        else
        {
            out.Set(value);
        }
        return true;
    }
    static std::optional<Value> Find(const std::map<std::string, Value>& map, const std::string& key)
    {
        auto pos = map.find(key);
        return pos == map.end() ? std::nullopt : std::make_optional(pos->second);
    }

    std::shared_ptr<SeqState> m_state;
};

std::shared_ptr<SeqState> MakeSeqState()
{
    auto state = std::make_shared<SeqState>();
    state->items = { Value(1), Value("b"), Value(2.5), Value(true), Value(), Value(Markup("<i>")), MakeToy(Rich()) };
    state->attrs = { { "name", Value("attr-name") }, { "both", Value("attr-both") }, { "n", Value(int64_t{ 7 }) }, { "f", Value(0.5) }, { "flag", Value(false) }, { "none", Value() }, { "html", Value(Markup("<b>")) }, { "toy", MakeToy(Rich()) } };
    state->keyed = { { "key", Value("item-key") }, { "both", Value("item-both") }, { std::string("a\0b", 3), Value("nul-key") } };
    return state;
}
} // namespace

TEST(PublicHostObjectTest, FastReadsRenderAsTheValueForms)
{
    const std::string source = "{{ s.name }}|{{ s.both }}|{{ s['both'] }}|{{ s.key }}|{{ s['name'] }}|{{ s.n + 1 }}|{{ s.f }}|{{ s.flag }}|{{ s.none }}|{{ s.none is none }}"
                               "|{{ s.missing is defined }}|{{ s['missing'] is defined }}|{{ s.toy.name }}|{{ s.html }}"
                               "|{% for i in s %}{{ i }},{% endfor %}|{{ s|list }}|{{ s|join('-') }}|{{ s|length }}|{{ s|first }}|{{ s[1] }}"
                               "|{% for i in s %}{{ loop.index }}/{{ loop.length }}{{ '' if loop.last else ' ' }}{% endfor %}|{{ s|select('number')|list }}";
    auto slow = MakeSeqState();
    auto fast = MakeSeqState();
    const auto slowText = Render(source, { { "s", MakeHostValue<SeqObject<false>>(slow) } }, { UndefinedPolicy::Default, true });
    const auto fastText = Render(source, { { "s", MakeHostValue<SeqObject<true>>(fast) } }, { UndefinedPolicy::Default, true });
    EXPECT_EQ(slowText, fastText);
    EXPECT_EQ("attr-name|attr-both|item-both|item-key|attr-name|8|0.5|False|None|True|False|False|attr-name|<b>"
              "|1,b,2.5,True,None,<i>,Тоу,|[1, &#39;b&#39;, 2.5, True, None, Markup(&#39;&lt;i&gt;&#39;), &lt;Toy&gt;]|1-b-2.5-True-None-<i>-Тоу|7|1|b"
              "|1/7 2/7 3/7 4/7 5/7 6/7 7/7|[1, 2.5, True]",
              fastText);
    EXPECT_EQ(0, slow->fastReads);
    EXPECT_LT(0, fast->fastReads);
    const std::wstring wide = L"{{ s.name }}|{{ s['key'] }}|{% for i in s %}{{ i }},{% endfor %}";
    EXPECT_EQ(Render<wchar_t>(wide, { { "s", MakeHostValue<SeqObject<false>>(MakeSeqState()) } }), Render<wchar_t>(wide, { { "s", MakeHostValue<SeqObject<true>>(MakeSeqState()) } }));
}

TEST(PublicHostObjectTest, FastItemReadKeepsAnEmbeddedNul)
{
    for (const bool fast : { false, true })
    {
        auto state = MakeSeqState();
        const Value s = fast ? MakeHostValue<SeqObject<true>>(state) : MakeHostValue<SeqObject<false>>(state);
        const ValuesMap params{ { "s", s }, { "k", Value(std::string("a\0b", 3)) } };
        EXPECT_EQ("nul-key|False", Render("{{ s[k] }}|{{ s['a'] is defined }}", params)) << fast;
        EXPECT_EQ(std::string("a", 1), state->lastKey) << fast;
        EXPECT_EQ("nul-key", Render("{{ s[k] }}", params)) << fast;
        EXPECT_EQ(std::string("a\0b", 3), state->lastKey) << fast;
    }
}

TEST(PublicHostObjectTest, FastSequenceReadFollowsTheLiveLength)
{
    for (const bool fast : { false, true })
    {
        auto state = MakeSeqState();
        state->items = { Value(1), Value(2), Value(3), Value(4) };
        const Value s = fast ? MakeHostValue<SeqObject<true>>(state) : MakeHostValue<SeqObject<false>>(state);
        // Python: the list iterator stops at the live end, [1, 2]
        EXPECT_EQ("1,2,|[1, 2]", Render("{% for i in s %}{{ i }},{% do s.pop() %}{% endfor %}|{{ s|list }}", { { "s", s } })) << fast;
        // Emptied in the loop's first step
        state->items = { Value(1), Value(2) };
        EXPECT_EQ("1;|0", Render("{% for i in s %}{{ i }};{% do s.pop() %}{% do s.pop() %}{% endfor %}|{{ s|length }}", { { "s", s } })) << fast;
        EXPECT_EQ("|", Render("{% for i in s %}{{ i }}{% endfor %}|{{ s|join }}", { { "s", s } })) << fast;
    }
    // An object whose length is ahead of its items: the read past the end is false, and the step is undefined
    for (const bool fast : { false, true })
    {
        auto state = MakeSeqState();
        state->items = { Value(1) };
        state->extraLen = 1;
        const Value s = fast ? MakeHostValue<SeqObject<true>>(state) : MakeHostValue<SeqObject<false>>(state);
        EXPECT_EQ("1,False,|1", Render("{% for i in s %}{{ i if i is defined else (i is defined) }},{% endfor %}|{{ s[0] }}{{ s[5] }}", { { "s", s } })) << fast;
    }
}

// A host's pair unpacked into two names is read by index, whatever walk gives it (docs/tasks/0713): as an item of a
// single-pass iterator, of a host sequence and of a template's list, in a loop, a set and with the loop object in use
TEST(PublicHostObjectTest, APairOfTheHostIsUnpackedInPlace)
{
    auto pairState = std::make_shared<SeqState>();
    pairState->items = { Value("k"), Value(7) };
    const auto pair = MakeHostValue<SeqObject<true>>(pairState);
    auto moves = std::make_shared<int>(0);
    auto rowsState = std::make_shared<SeqState>();
    rowsState->items = { pair, pair };
    const ValuesMap params{ { "it", GenericList(std::make_shared<const OnePass>(std::vector<Value>{ pair, pair }, moves)) },
                            { "rows", MakeHostValue<SeqObject<true>>(rowsState) },
                            { "pair", pair } };
    for (const std::string source : { "{% for a, b in it %}{{ a }}={{ b }};{% endfor %}", "{% for a, b in rows %}{{ a }}={{ b }};{% endfor %}", "{% for a, b in [pair, pair] %}{{ a }}={{ b }};{% endfor %}",
                                      "{% for a, b in it %}{{ a }}={{ b }}{{ ';' if loop.index }}{% endfor %}" })
    {
        pairState->fastReads = 0;
        EXPECT_EQ("k=7;k=7;", Render(source, params)) << source;
        EXPECT_EQ(4, pairState->fastReads) << source;
    }
    EXPECT_EQ("k7", Render("{% set a, b = pair %}{{ a }}{{ b }}", params));
    EXPECT_EQ(L"k=7;k=7;", RenderW(L"{% for a, b in it %}{{ a }}={{ b }};{% endfor %}", params));
}

namespace
{
// A pair whose items are lists it reflects of its own members: they live as long as the pair
template<bool byIndex>
class LendingPair final : public IHostObject
{
public:
    explicit LendingPair(int number)
        : m_first(3, "the first item of the pair number " + std::to_string(number))
        , m_second(3, "the second item of the pair number " + std::to_string(number))
    {
    }
    [[nodiscard]] const char* TypeName() const override { return "Pair"; }
    [[nodiscard]] std::string Str() const override { return "pair"; }
    [[nodiscard]] std::string Repr() const override { return "pair"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override { return Reflect(key.AsInt() == 0 ? &m_first : &m_second); }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] bool IteratesByIndex() const override { return byIndex; }
    [[nodiscard]] std::optional<GenericList> Iterate() const override
    {
        return GenericList(std::make_shared<const OnePass>(std::vector<Value>{ Reflect(&m_first), Reflect(&m_second) }, std::make_shared<int>(0)));
    }
    [[nodiscard]] std::optional<size_t> Len() const override { return 2; }
    bool ItemAtTo(size_t index, HostResult& out) const override
    {
        out.Set(Reflect(index == 0 ? &m_first : &m_second));
        return index < 2;
    }

private:
    std::vector<std::string> m_first;
    std::vector<std::string> m_second;
};

// An iterator that makes a new pair for each step and keeps none
template<bool byIndex>
class LendingPairs final : public IListItemAccessor
{
public:
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return nullptr; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return std::nullopt; }

private:
    class Enumerator final : public IListEnumerator
    {
    public:
        void Reset() override { m_step = 0; }
        bool MoveNext() override { return ++m_step <= 2; }
        [[nodiscard]] Value GetCurrent() const override { return MakeHostValue<LendingPair<byIndex>>(m_step); }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(*this); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(*this); }

    private:
        int m_step = 0;
    };
};
} // namespace

// The pair is held while the body runs, as its items may borrow from it (docs/tasks/0713): a pair read in place, and an
// item the walk of pairs unpacks as any other. A body that prints the names alone takes that walk; one that subscripts
// them or reads `loop` the general one
TEST(PublicHostObjectTest, APairOutlivesTheBodyThatReadsItsItems)
{
    const auto listOf = [](const std::string& text) { return "['" + text + "', '" + text + "', '" + text + "']"; };
    std::string lists;
    std::string items;
    for (const std::string number : { "1", "2" })
    {
        const auto first = "the first item of the pair number " + number;
        const auto second = "the second item of the pair number " + number;
        lists.append(listOf(first)).append("|").append(listOf(second)).append(";");
        items.append(first).append("|").append(second).append(";");
    }
    for (const auto& pairs : { GenericList(std::make_shared<const LendingPairs<true>>()), GenericList(std::make_shared<const LendingPairs<false>>()) })
    {
        const ValuesMap params{ { "it", pairs } };
        EXPECT_EQ(lists, Render("{% for a, b in it %}{{ a }}|{{ b }};{% endfor %}", params));
        EXPECT_EQ(items, Render("{% for a, b in it %}{{ a[0] }}|{{ b|last }}{{ ';' if loop.index }}{% endfor %}", params));
    }
}

namespace
{
// A struct a template reads as a map
struct LentFields
{
    std::string key;
};
} // namespace

namespace jinja2
{
template<>
struct TypeReflection<LentFields> : TypeReflected<LentFields>
{
    static auto& GetAccessors()
    {
        static const std::unordered_map<std::string, FieldAccessor> accessors = { { "key", [](const LentFields& fields) { return Reflect(fields.key); } } };
        return accessors;
    }
};
} // namespace jinja2

namespace
{
// An object that gives its own members, borrowed, from every operation that returns a value
class LendingObject final : public IHostObject
{
public:
    explicit LendingObject(std::shared_ptr<int> alive)
        : m_list(3, "an item of the list the object reflects")
        , m_alive(std::move(alive))
    {
    }
    [[nodiscard]] const char* TypeName() const override { return "Lending"; }
    [[nodiscard]] std::string Str() const override { return "lending"; }
    [[nodiscard]] std::string Repr() const override { return "lending"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        if (name == "list")
        {
            return Reflect(&m_list);
        }
        if (name == "map")
        {
            return Reflect(&m_map);
        }
        if (name == "nested")
        {
            return Value(ValuesList{ Value(1), Value(ValuesMap{ { "in", Reflect(&m_list) } }) });
        }
        return std::nullopt;
    }
    [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override
    {
        // Another type than str goes to this form
        return key.GetIf<int64_t>() || (key.IsString() && key.AsString() == "k") ? std::optional<Value>(Reflect(&m_list)) : std::nullopt;
    }
    [[nodiscard]] std::optional<Value> GetSlice(const Value& /*start*/, const Value& /*stop*/, const Value& /*step*/) const override { return Reflect(&m_list); }
    [[nodiscard]] bool IsCallable() const override { return true; }
    [[nodiscard]] Value Call(const UserCallableParams& /*params*/) const override { return Reflect(&m_list); }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] std::optional<GenericList> Iterate() const override { return *Reflect(&m_keys).GetIf<GenericList>(); }
    [[nodiscard]] std::optional<GenericList> Reversed() const override { return *Reflect(&m_list).GetIf<GenericList>(); }
    [[nodiscard]] std::optional<Value> Operate(HostOperator /*op*/, const Value& /*other*/, HostOperandSide /*side*/) const override { return Reflect(&m_list); }
    [[nodiscard]] bool IsMapping() const override { return true; }
    [[nodiscard]] std::optional<std::vector<std::pair<Value, Value>>> Items() const override { return std::vector<std::pair<Value, Value>>{ { Value("k"), Reflect(&m_list) } }; }

private:
    std::vector<std::string> m_list;
    LentFields m_map{ "a value of the map the object reflects" };
    std::vector<std::string> m_keys{ "k" };
    std::shared_ptr<int> m_alive;
};

// A map of the host's own that carries an object, which the library's bridge does not hold
class CarryingMap final : public IMapItemAccessor
{
public:
    explicit CarryingMap(std::unique_ptr<const IHostObject> object)
        : m_object(std::move(object))
    {
    }
    [[nodiscard]] size_t GetSize() const override { return 0; }
    [[nodiscard]] bool HasValue(const std::string& /*name*/) const override { return false; }
    [[nodiscard]] Value GetValueByName(const std::string& /*name*/) const override { return {}; }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return {}; }
    [[nodiscard]] const IHostObject* AsHostObject() const noexcept override { return m_object.get(); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    std::unique_ptr<const IHostObject> m_object;
};

// The three ways a host's value holds an object: in the library's block, by a shared_ptr, and in an accessor of its own
template<typename T, typename... Args>
std::vector<std::function<Value()>> MakersOf(const Args&... args)
{
    return { [args...] { return MakeHostValue<T>(args...); }, [args...] { return MakeHostValue(std::shared_ptr<const IHostObject>(std::make_shared<const T>(args...))); },
             [args...] { return Value(GenericMap(std::make_shared<const CarryingMap>(std::make_unique<const T>(args...)))); } };
}
} // namespace

// A list the object reflects of its member keeps the object, which nothing else holds once the statement that read it is
// over (docs/tasks/0723). Under AddressSanitizer a read of a freed member fails
TEST(PublicHostObjectTest, ABorrowedItemKeepsATemporaryObject)
{
    const std::string first = "the first item of the pair number 1";
    const std::string second = "the second item of the pair number 2";
    std::string joined = first;
    joined.append(",").append(first).append(",").append(first);
    const auto listOf = [](const std::string& text) {
        std::string list = "['";
        list.append(text).append("', '").append(text).append("', '").append(text).append("']");
        return list;
    };
    for (const bool byIndex : { true, false })
    {
        const auto makers = byIndex ? MakersOf<LendingPair<true>>(1) : MakersOf<LendingPair<false>>(1);
        const auto pairs = byIndex ? GenericList(std::make_shared<const LendingPairs<true>>()) : GenericList(std::make_shared<const LendingPairs<false>>());
        for (const auto& make : makers)
        {
            const ValuesMap params{ { "make", MakeCallable(make) }, { "pairs", pairs } };
            EXPECT_EQ(listOf(first), Render("{% set x = make()[0] %}{{ x }}", params));
            EXPECT_EQ(listOf(first), Render("{% set x = make()|first %}{{ x }}", params));
            EXPECT_EQ(first, Render("{% set a, b = make() %}{{ a[0] }}", params));
            EXPECT_EQ(joined, Render("{% for x in [1] %}{% set a, b = make() %}{{ a|join(',') }}{% endfor %}", params));
            EXPECT_EQ("the first item of the pair number 2", Render("{% set ns = namespace() %}{% for a, b in pairs %}{% set ns.kept = a %}{% endfor %}{{ ns.kept[0] }}", params));
            EXPECT_EQ(second, Render("{% set ns = namespace() %}{% for a, b in pairs %}{% set ns.kept = b[0] %}{% endfor %}{{ ns.kept }}", params));
            EXPECT_EQ(listOf("the first item of the pair number 2"), Render("{% set ns = namespace() %}{% for p in pairs %}{% set ns.kept = p|first %}{% endfor %}{{ ns.kept }}", params));
            EXPECT_EQ(std::wstring(first.begin(), first.end()), RenderW(L"{% set a, b = make() %}{{ a[0] }}", params));
        }
    }
}

// As above, for each operation of the object that returns a value; the object goes with the last value that borrows from it
TEST(PublicHostObjectTest, ABorrowedResultKeepsItsObject)
{
    const std::string item = "an item of the list the object reflects";
    const std::string mapped = "a value of the map the object reflects";
    const auto alive = std::make_shared<int>(0);
    for (const auto& make : MakersOf<LendingObject>(alive))
    {
        const ValuesMap params{ { "make", MakeCallable(make) } };
        const std::vector<std::pair<std::string, std::string>> rows{
            { "{% set x = make()[0] %}{{ x[0] }}", item },
            { "{% set x = make()['k'] %}{{ x[1] }}", item },
            { "{% set x = make().list %}{{ x|last }}", item },
            { "{% set x = make().list[2] %}{{ x }}", item },
            { "{% set x = make().map %}{{ x.key }}", mapped },
            { "{% set x = make().map.key %}{{ x }}", mapped },
            { "{% set x = make().nested %}{{ x[1]['in'][0] }}", item },
            { "{% set x = make()[1:2] %}{{ x[0] }}", item },
            { "{% set x = make()() %}{{ x[0] }}", item },
            { "{% set x = make() + 1 %}{{ x[0] }}", item },
            { "{% set x = 1 - make() %}{{ x[0] }}", item },
            { "{% set x = make()|reverse|first %}{{ x }}", item },
            { "{% set x = make()|reverse %}{{ x|first }}", item },
            { "{% set x = make()|items|first %}{{ x[1][0] }}", item },
            { "{% set x = make()|first %}{{ x }}", "k" },
            { "{% set o = make() %}{% set x = o.list %}{% set o = 1 %}{{ x[0] }}", item },
            { "{% macro m(o) %}{{ caller(o.list) }}{% endmacro %}{% call(l) m(make()) %}{% set x = l %}{{ x[0] }}{% endcall %}", item },
            { "{% set x = [make()]|map(attribute='list')|list %}{{ x[0][0] }}", item },
        };
        for (const auto& [source, expected] : rows)
        {
            EXPECT_EQ(expected, Render(source, params)) << source;
            EXPECT_EQ(std::wstring(expected.begin(), expected.end()), RenderW(std::wstring(source.begin(), source.end()), params)) << source;
        }
    }
    EXPECT_EQ(1, alive.use_count());
}

namespace
{
// A sequence that makes its rows for each Iterate, and gives them by nothing else
template<bool indexed>
class MadeRows final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "Rows"; }
    [[nodiscard]] std::string Str() const override { return "rows"; }
    [[nodiscard]] std::string Repr() const override { return "rows"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] std::optional<size_t> Len() const override { return 2; }
    [[nodiscard]] std::optional<GenericList> Iterate() const override
    {
        std::vector<std::vector<std::string>> rows{ { "the text of the first row", "a" }, { "the text of the second row", "b" } };
        if (indexed)
        {
            return *Reflect(std::move(rows)).template GetIf<GenericList>();
        }
        return GenericList(std::make_shared<const LendingRows>(std::move(rows)));
    }

private:
    // Owns the rows and lends them by a single pass
    class LendingRows final : public IListItemAccessor
    {
    public:
        explicit LendingRows(std::vector<std::vector<std::string>> rows)
            : m_rows(std::move(rows))
        {
        }
        [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return nullptr; }
        [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_rows); }
        [[nodiscard]] std::optional<size_t> GetSize() const override { return std::nullopt; }

    private:
        class Enumerator final : public IListEnumerator
        {
        public:
            explicit Enumerator(const std::vector<std::vector<std::string>>& rows)
                : m_rows(&rows)
            {
            }
            void Reset() override { m_step = 0; }
            bool MoveNext() override { return ++m_step <= m_rows->size(); }
            [[nodiscard]] Value GetCurrent() const override { return Reflect(&(*m_rows)[m_step - 1]); }
            [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(*this); }
            ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(*this); }

        private:
            const std::vector<std::vector<std::string>>* m_rows;
            size_t m_step = 0;
        };

        std::vector<std::vector<std::string>> m_rows;
    };
};

// A host object that shows a member of another, and the pair that gives it
class MemberView final : public IHostObject
{
public:
    explicit MemberView(const std::string* text)
        : m_text(text)
    {
    }
    [[nodiscard]] const char* TypeName() const override { return "View"; }
    [[nodiscard]] std::string Str() const override { return *m_text; }
    [[nodiscard]] std::string Repr() const override { return *m_text; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }

private:
    const std::string* m_text;
};

class ViewPair final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "Pair"; }
    [[nodiscard]] std::string Str() const override { return "pair"; }
    [[nodiscard]] std::string Repr() const override { return "pair"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] std::optional<size_t> Len() const override { return 2; }
    bool ItemAtTo(size_t index, HostResult& out) const override
    {
        out.SetHostObject<MemberView>(&m_text);
        return index < 2;
    }

private:
    std::string m_text = "a text the pair holds and its items show";
};

// An iterator of two pairs, each made for its step
class ViewPairs final : public IListItemAccessor
{
public:
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return nullptr; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return std::nullopt; }

private:
    class Enumerator final : public IListEnumerator
    {
    public:
        void Reset() override { m_step = 0; }
        bool MoveNext() override { return ++m_step <= 2; }
        [[nodiscard]] Value GetCurrent() const override { return MakeHostValue<ViewPair>(); }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(*this); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(*this); }

    private:
        int m_step = 0;
    };
};
} // namespace

// The default ItemAtTo reads an item of the list Iterate makes for the call: the item keeps that list (docs/tasks/0723)
TEST(PublicHostObjectTest, AnItemOfTheDefaultReadKeepsTheListItCameFrom)
{
    for (const auto& rows : { MakeHostValue<MadeRows<true>>(), MakeHostValue<MadeRows<false>>() })
    {
        const ValuesMap params{ { "rows", rows } };
        EXPECT_EQ("the text of the first row,a;the text of the second row,b;", Render("{% for r in rows %}{{ r|join(',') }};{% endfor %}", params));
        EXPECT_EQ("the text of the first row|b", Render("{% set x, y = rows %}{{ x[0] }}|{{ y[1] }}", params));
    }
}

// The walk of pairs holds the pair while the body runs, for an item that shows a part of it (docs/tasks/0713)
TEST(PublicHostObjectTest, APairOutlivesTheBodyThatReadsAViewOfIt)
{
    const std::string text = "a text the pair holds and its items show";
    std::string expected;
    expected.append(text).append("=").append(text).append(";");
    expected += expected;
    EXPECT_EQ(expected, Render("{% for a, b in pairs %}{{ a }}={{ b }};{% endfor %}", { { "pairs", GenericList(std::make_shared<const ViewPairs>()) } }));
}

// A callable of the host's that returns what it read of a temporary object through the object's map (docs/tasks/0723)
TEST(PublicHostObjectTest, AListReadThroughTheMapOfAnObjectKeepsIt)
{
    const auto alive = std::make_shared<int>(0);
    const auto pick = MakeCallable([](const Value& object) { return object.GetIf<GenericMap>()->GetValueByName("list"); }, ArgInfo{ "object" });
    const auto pickItem = MakeCallable([](const Value& object) { return object.GetIf<GenericMap>()->GetItems().at(0).second; }, ArgInfo{ "object" });
    const ValuesMap params{ { "make", MakeCallable([&alive] { return MakeHostValue<LendingObject>(alive); }) }, { "pick", pick }, { "pick_item", pickItem } };
    EXPECT_EQ("an item of the list the object reflects", Render("{% set x = pick(make()) %}{{ x[0] }}", params));
    EXPECT_EQ("an item of the list the object reflects", Render("{% set x = pick_item(make()) %}{{ x[0] }}", params));
}

namespace
{
// Gives back what it is called with, and lends a list of its own
class EchoingObject final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "Echo"; }
    [[nodiscard]] std::string Str() const override { return "echo"; }
    [[nodiscard]] std::string Repr() const override { return "echo"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        if (name == "list")
        {
            return Reflect(&m_list);
        }
        return name == "kept" ? std::optional<Value>(m_kept) : std::nullopt;
    }
    [[nodiscard]] bool IsCallable() const override { return true; }
    [[nodiscard]] Value Call(const UserCallableParams& params) const override
    {
        m_kept = params.extraPosArgs.GetIf<ValuesList>()->at(0);
        return {};
    }

private:
    std::vector<std::string> m_list{ "an item of the list the object reflects" };
    mutable Value m_kept;
};
} // namespace

// Each time an object gives back a list it was handed, the list keeps one owner more: a write to it in a module, which asks
// all of them whether the list can be lent again, takes no stack for each (docs/tasks/0723)
TEST(PublicHostObjectTest, AListHandedBackManyTimesTakesNoStack)
{
    Template tpl;
    ASSERT_TRUE(tpl.Load("{% set ns = namespace(l=first.list) %}{% for i in range(200000) %}{% set _ = second(ns.l) %}{% set ns.l = second.kept %}{% endfor %}{% set _ = second(0) %}"
                         "{% macro m() %}{% set _ = ns.l.append('x') %}{{ ns.l|length }}{% endmacro %}"));
    const auto made = tpl.MakeModule({ { "first", MakeHostValue<EchoingObject>() }, { "second", MakeHostValue<EchoingObject>() } });
    ASSERT_TRUE(made) << made.error();
    EXPECT_EQ("2", made->exports.at("m").GetIf<UserCallable>()->callable(UserCallableParams{}).ToString());
}

// A callable of the host's that keeps a borrowed list past the render keeps the object with it
TEST(PublicHostObjectTest, AKeptBorrowedListKeepsItsObject)
{
    const auto alive = std::make_shared<int>(0);
    for (const auto& make : MakersOf<LendingObject>(alive))
    {
        const auto before = alive.use_count();
        Value kept;
        const auto keep = MakeCallable(
            [&kept](const Value& value) {
                kept = value;
                return std::string();
            },
            ArgInfo{ "value" });
        EXPECT_EQ("", Render("{{ keep(make().list) }}", { { "make", MakeCallable(make) }, { "keep", keep } }));
        const auto* list = kept.GetIf<GenericList>();
        ASSERT_TRUE(list != nullptr);
        EXPECT_EQ("an item of the list the object reflects", (*list->begin()).AsString());
        kept = Value();
        EXPECT_EQ(before, alive.use_count());
    }
}

namespace
{
// A sequence of two that a read of its first item makes one longer
class GrowingPair final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "Growing"; }
    [[nodiscard]] std::string Str() const override { return "growing"; }
    [[nodiscard]] std::string Repr() const override { return "growing"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] std::optional<size_t> Len() const override { return m_size; }
    bool ItemAtTo(size_t index, HostResult& out) const override
    {
        if (index == 0)
        {
            m_size = 3;
        }
        out.Set(Value(static_cast<int64_t>(index)));
        return index < m_size;
    }

private:
    mutable size_t m_size = 2;
};
} // namespace

// The length is read as the items are, as in any other unpacking: an item added meanwhile is one too many
TEST(PublicHostObjectTest, APairThatGrowsWhileItIsReadIsNoPair)
{
    for (const std::string source : { "{% set a, b = pair %}{{ a }}{{ b }}", "{% for a, b in it %}{{ a }}{{ b }}{% endfor %}" })
    {
        const auto pair = MakeHostValue<GrowingPair>();
        const ValuesMap params{ { "pair", pair }, { "it", GenericList(std::make_shared<const OnePass>(std::vector<Value>{ pair }, std::make_shared<int>(0))) } };
        Template tpl;
        ASSERT_TRUE(tpl.Load(source));
        const auto result = tpl.RenderAsString(params);
        ASSERT_FALSE(result.has_value()) << source << result.value();
        EXPECT_NE(std::string::npos, result.error().ToString().find("too many values to unpack (expected 2")) << result.error().ToString();
    }
}

// What is no pair read by index is unpacked as any other value, one by one, in the walk that reads pairs in place
TEST(PublicHostObjectTest, AnItemOfAnIteratorThatIsNoPairOfTheHost)
{
    auto moves = std::make_shared<int>(0);
    const auto list = [&moves](std::vector<Value> items) { return ValuesMap{ { "it", GenericList(std::make_shared<const OnePass>(std::move(items), moves)) } }; };
    auto pairState = std::make_shared<SeqState>();
    pairState->items = { Value("k"), Value(7) };
    const auto pair = MakeHostValue<SeqObject<true>>(pairState);
    const std::string source = "{% for a, b in it %}{{ a }}={{ b }};{% endfor %}";
    // An own iteration of two over three items by index; a string; a list and a dict of the engine
    EXPECT_EQ("x=y;k=7;p=q;1=2;m=n;", Render(source, list({ MakeHostValue<OwnIterationSequence>(false), pair, Value("pq"), Value(ValuesList{ Value(1), Value(2) }), Value(ValuesMap{ { "m", Value(1) }, { "n", Value(2) } }) })));
    EXPECT_EQ("k=;", Render("{% for a, b in it %}{{ a }}={{ b }};{% endfor %}", [&] {
                  // A length ahead of the items: the read past the end is undefined, as when the object is listed
                  auto shortState = std::make_shared<SeqState>();
                  shortState->items = { Value("k") };
                  shortState->extraLen = 1;
                  return list({ MakeHostValue<SeqObject<true>>(shortState) });
              }()));
    // An object of three
    auto tpl = Template();
    ASSERT_TRUE(tpl.Load(source));
    const auto tooMany = tpl.RenderAsString(list({ pair, MakeHostValue<OwnIterationSequence>(true) }));
    ASSERT_FALSE(tooMany.has_value());
    EXPECT_NE(std::string::npos, tooMany.error().ToString().find("too many values to unpack (expected 2")) << tooMany.error().ToString();
    const auto noPair = tpl.RenderAsString(list({ pair, Value(5) }));
    ASSERT_FALSE(noPair.has_value());
    EXPECT_NE(std::string::npos, noPair.error().ToString().find("cannot unpack non-iterable")) << noPair.error().ToString();
}

namespace
{
// A tree of the host whose members are host objects of their own, handed to the engine through
// HostResult::SetHostObject: `first` and each item are a new view made in place per read, whose Identity is the node it
// shows; `shared` is one object the root keeps (the shared_ptr form); `wide` is over-aligned, `gone` undefined
struct Node
{
    std::string name;
    std::vector<std::shared_ptr<const Node>> children;
};

class NodeView final : public IHostObject
{
public:
    NodeView(LifeCount& count, std::shared_ptr<const Node> node, std::shared_ptr<const IHostObject> shared = nullptr)
        : m_count(&count)
        , m_node(std::move(node))
        , m_shared(std::move(shared))
    {
        ++m_count->alive;
        ++m_count->made;
    }
    NodeView(const NodeView&) = delete;
    NodeView& operator=(const NodeView&) = delete;
    ~NodeView() override { --m_count->alive; }

    [[nodiscard]] const char* TypeName() const override { return "Node"; }
    [[nodiscard]] std::string Str() const override { return m_node->name; }
    [[nodiscard]] std::string Repr() const override { return "<" + m_node->name + ">"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool GetAttrTo(std::string_view name, HostResult& out) const override
    {
        if (name == "name")
        {
            out.SetString(m_node->name);
            return true;
        }
        if (name == "first" && !m_node->children.empty())
        {
            out.SetHostObject<NodeView>(*m_count, m_node->children.front());
            return true;
        }
        if (name == "shared" && m_shared)
        {
            out.SetHostObject(m_shared);
            return true;
        }
        if (name == "wide")
        {
            out.SetHostObject<WideCounted>(*m_count);
            return true;
        }
        if (name == "gone")
        {
            out.SetHostObject(MakeUndefined({ UndefinedPolicy::Default, "gone", "Node", true, {} }).GetIf<GenericMap>()->AsHostObject());
            return true;
        }
        if (name == "null")
        {
            out.SetHostObject(std::shared_ptr<const IHostObject>());
            return true;
        }
        return false;
    }
    [[nodiscard]] bool ItemAtTo(size_t index, HostResult& out) const override
    {
        if (index >= m_node->children.size())
        {
            return false;
        }
        out.SetHostObject<NodeView>(*m_count, m_node->children[index]);
        return true;
    }
    [[nodiscard]] std::optional<size_t> Len() const override { return m_node->children.size(); }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] const void* Identity() const override { return m_node.get(); }

private:
    LifeCount* m_count;
    std::shared_ptr<const Node> m_node;
    std::shared_ptr<const IHostObject> m_shared;
};

std::shared_ptr<const Node> MakeTree()
{
    auto leaf = std::make_shared<Node>(Node{ "leaf", {} });
    auto a = std::make_shared<Node>(Node{ "a", { leaf } });
    auto b = std::make_shared<Node>(Node{ "b", {} });
    return std::make_shared<Node>(Node{ "root", { a, b } });
}

Value MakeTreeValue(LifeCount& count)
{
    auto shared = std::make_shared<const NodeView>(count, std::make_shared<Node>(Node{ "shared", {} }));
    return MakeHostValue<NodeView>(count, MakeTree(), std::move(shared));
}
} // namespace

TEST(PublicHostObjectTest, NestedObjectWrittenToTheResultRenders)
{
    LifeCount count;
    {
        const ValuesMap params{ { "t", MakeTreeValue(count) } };
        EXPECT_EQ("a|a|leaf|leaf|a,b,|[<a>, <leaf>]|shared|0|False|2", Render("{{ t.first }}|{{ t.first.name }}|{{ t.first.first }}|{{ t.first.first.name }}"
                                                                              "|{% for c in t %}{{ c }},{% endfor %}|{{ [t|first, t.first.first] }}|{{ t.shared.name }}|{{ t.wide }}"
                                                                              "|{{ t.gone is defined }}|{{ t|length }}",
                                                                              params));
        EXPECT_EQ(L"a|leaf", RenderW(L"{{ t.first.name }}|{% for c in t.first %}{{ c }}{% endfor %}", params));
        EXPECT_EQ(0, Render("{{ t.null }}", params).rfind("error: ", 0));
        // The views made for the reads went with the render; the root and its shared object stay
        EXPECT_EQ(2, count.alive);
    }
    EXPECT_EQ(0, count.alive);
}

TEST(PublicHostObjectTest, NestedObjectWrittenToTheResultKeepsItsIdentity)
{
    LifeCount count;
    const ValuesMap params{ { "t", MakeTreeValue(count) }, { "ident", Ident() } };
    EXPECT_EQ("True|True|True,False,|True|False|True", Render("{{ t.first is sameas t.first }}|{{ t.shared is sameas t.shared }}"
                                                              "|{% for c in t %}{{ c is sameas t.first }},{% endfor %}|{{ ident(t.first) is sameas t.first }}"
                                                              "|{{ t.first is sameas t.shared }}|{{ {t.first: 1}[t.first] == 1 }}",
                                                              params));
}

TEST(PublicHostObjectTest, NestedObjectWrittenToTheResultSurvivesTheRender)
{
    LifeCount count;
    std::vector<Value> kept;
    auto keep = Probe([&kept](const UserCallableParams& params) {
        kept.push_back(params["x"]);
        return Value();
    });
    {
        const ValuesMap params{ { "keep", std::move(keep) }, { "t", MakeTreeValue(count) } };
        EXPECT_EQ("", Render("{% do keep(t.first) %}{% do keep(t.shared) %}{% for c in t %}{% do keep(c) %}{% endfor %}", params));
        // The root, its shared object and the three views the host keeps
        EXPECT_EQ(5, count.alive);
    }
    // The root is gone; what the host was handed holds its own objects
    ASSERT_EQ(4U, kept.size());
    EXPECT_EQ(4, count.alive);
    for (const auto& value : kept)
    {
        ASSERT_NE(nullptr, value.GetIf<GenericMap>());
        ASSERT_NE(nullptr, value.GetIf<GenericMap>()->AsHostObject());
    }
    EXPECT_EQ("a|leaf|shared|a|b|True", Render("{{ k[0] }}|{{ k[0].first }}|{{ k[1].name }}|{{ k[2] }}|{{ k[3] }}|{{ k[0] is sameas k[2] }}", { { "k", ValuesList(kept.begin(), kept.end()) } }));
    kept.clear();
    EXPECT_EQ(0, count.alive);
}

namespace
{
// A list whose indexer steps to an item, as a reflected std::set's does: it counts the reads by index
class SteppingList final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    explicit SteppingList(std::vector<int64_t> items, std::shared_ptr<size_t> indexReads)
        : m_items(std::move(items))
        , m_indexReads(std::move(indexReads))
    {
    }

    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Items>(&m_items); }
    [[nodiscard]] std::optional<size_t> GetSize() const override { return m_items.size(); }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        ++*m_indexReads;
        return m_items.at(static_cast<size_t>(idx));
    }

private:
    class Items final : public IListEnumerator
    {
    public:
        explicit Items(const std::vector<int64_t>* items)
            : m_items(items)
        {
        }
        void Reset() override { m_next = 0; }
        bool MoveNext() override
        {
            m_cur = m_next;
            return m_next++ < m_items->size();
        }
        [[nodiscard]] Value GetCurrent() const override { return (*m_items)[m_cur]; }
        [[nodiscard]] ListEnumeratorPtr Clone() const override { return MakeEnumerator<Items>(*this); }
        ListEnumeratorPtr Move() override { return MakeEnumerator<Items>(*this); }

    private:
        const std::vector<int64_t>* m_items;
        size_t m_cur = 0;
        size_t m_next = 0;
    };

    std::vector<int64_t> m_items;
    std::shared_ptr<size_t> m_indexReads;
};
} // namespace

// A loop reads a host's list through its enumerator unless the library knows its indexer costs no step: indexing a
// reflected std::set advances to the item, which made a loop over it quadratic
TEST(PublicHostObjectTest, LoopOverAListWithASteppingIndexerUsesItsEnumerator)
{
    auto indexReads = std::make_shared<size_t>(0);
    const ValuesMap params{ { "xs", GenericList(std::make_shared<const SteppingList>(std::vector<int64_t>{ 1, 2, 3 }, indexReads)) } };
    Template tpl;
    ASSERT_TRUE(tpl.Load("{% for x in xs %}{{ x }}{% endfor %};{{ xs[1] }}").has_value());
    const auto result = tpl.RenderAsString(params);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("123;2", result.value());
    // The subscript, never the loop
    EXPECT_EQ(1u, *indexReads);
}

namespace
{
// A callable host object that hands its call's parameters to `probe` while the call runs
class CallProbe final : public IHostObject
{
public:
    explicit CallProbe(std::function<Value(const UserCallableParams&)> probe)
        : m_probe(std::move(probe))
    {
    }

    [[nodiscard]] const char* TypeName() const override { return "CallProbe"; }
    [[nodiscard]] std::string Str() const override { return "probe"; }
    [[nodiscard]] std::string Repr() const override { return "<probe>"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        return name == "name" ? std::optional<Value>(Value("probe-name")) : std::nullopt;
    }
    [[nodiscard]] bool IsCallable() const override { return true; }
    [[nodiscard]] Value Call(const UserCallableParams& params) const override { return m_probe(params); }

private:
    std::function<Value(const UserCallableParams&)> m_probe;
};

Value Probing(std::function<Value(const UserCallableParams&)> probe)
{
    return MakeHostValue(std::make_shared<const CallProbe>(std::move(probe)));
}

// The first positional argument of a host object's call
const Value& FirstArg(const UserCallableParams& params)
{
    return params.extraPosArgs.AsList().at(0);
}
} // namespace

// loop, namespace(), cycler() and joiner() reach a host with their Python class; a dict has none (0357 S3)
TEST(PublicHostObjectTest, TemplateObjectsReachAHostWithTheirClass)
{
    const ValuesMap params{ { "cls", Probing([](const UserCallableParams& call) {
                                  const auto* map = FirstArg(call).GetIf<GenericMap>();
                                  const char* objectClass = map ? map->GetObjectClass() : nullptr;
                                  return Value(objectClass ? std::string(objectClass) : std::string("none"));
                              }) } };
    EXPECT_EQ("LoopContext Namespace Cycler Joiner none", Render("{% for x in 'a' %}{{ cls(loop) }}{% endfor %} {{ cls(namespace(a=1)) }} {{ cls(cycler(1)) }} {{ cls(joiner()) }} {{ cls({'a': 1}) }}", params));
}

// A host object that is a global of the environment or of the render is read as the object, as a param is
TEST(PublicHostObjectTest, AHostObjectGlobalIsReadAsTheObject)
{
    const auto probe = Probing([](const UserCallableParams&) { return Value("called"); });
    TemplateEnv env;
    env.AddGlobal("g", probe);
    Template tpl(&env);
    ASSERT_TRUE(!!tpl.Load("{{ g.name }} {{ g() }} {{ g }}"));
    EXPECT_EQ("probe-name called probe", tpl.RenderAsString({}).value());
    RenderOptions options;
    options.globals = std::make_shared<const ValuesMap>(ValuesMap{ { "g", probe } });
    std::string out;
    ASSERT_TRUE(!!tpl.RenderTo(out, {}, options));
    EXPECT_EQ("probe-name called probe", out);
}

// A host object's call gets the call site, and the context it gets lends a template callable it finds for the call,
// as the call's arguments are (Python's pass_context reads both)
TEST(PublicHostObjectTest, AHostCallGetsTheSiteAndTheContextLendsTemplateCallables)
{
    auto kept = std::make_shared<std::optional<UserCallable>>();
    const auto probe = Probing([kept](const UserCallableParams& params) {
        const auto* context = params.context.GetIf<GenericMap>();
        auto macro = context ? context->Find("m") : std::nullopt;
        const auto* callable = macro ? macro->GetIf<UserCallable>() : nullptr;
        if (!callable)
        {
            return Value("no macro");
        }
        *kept = *callable;
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ Value("x") };
        callParams.extraKwArgs = ValuesMap{};
        const auto result = callable->callable(callParams);
        return Value(std::string(params.site.templateName) + "|" + (params.site.autoescape ? "escaped" : "plain") + "|" + result.ToString());
    });
    TemplateEnv env;
    env.AddGlobal("probe", probe);
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("main.j2", "{% macro m(v) %}<{{ v }}>{% endmacro %}{% autoescape true %}{{ probe() }}{% endautoescape %}");
    env.AddFilesystemHandler(std::string(), fs);
    auto tpl = env.LoadTemplate("main.j2");
    ASSERT_TRUE(!!tpl);
    EXPECT_EQ("main.j2|escaped|&lt;x&gt;", tpl->RenderAsString({}).value());
    // The macro was lent for the call only
    ASSERT_TRUE(kept->has_value());
    UserCallableParams late;
    late.extraPosArgs = ValuesList{ Value("y") };
    late.extraKwArgs = ValuesMap{};
    EXPECT_TRUE(Throws([&] { (*kept)->callable(late); }, ErrorCode::TemplateExpired));
}

// A callable that keeps undefined values reads the template's values in its containers as Python Jinja2 passes them:
// an undefined item is described, a dictsort pair is a 2-tuple. Without the flag they stay None and a key/value map
TEST(PublicHostObjectTest, KeepUndefinedHoldsAtAnyDepth)
{
    const auto itemsOf = [](const Value& value) {
        std::vector<Value> items;
        if (const auto* list = value.GetIf<GenericList>())
        {
            for (const auto& item : *list)
            {
                items.push_back(item);
            }
        }
        return items;
    };
    const auto describe = [itemsOf](const UserCallableParams& params) {
        const auto& args = params.extraPosArgs.AsList();
        const auto items = itemsOf(args[0]);
        const auto pairs = itemsOf(args[1]);
        if (items.empty() || pairs.empty())
        {
            return Value("no lists");
        }
        std::string text = UndefinedOf(items[0]) ? "undefined" : (items[0].IsNone() ? "none" : "other");
        const auto& pair = pairs[0];
        if (const auto* list = pair.GetIf<GenericList>(); list && list->IsTuple())
        {
            const auto both = itemsOf(pair);
            text += "|tuple " + both.at(0).ToString() + "=" + both.at(1).ToString();
        }
        else if (pair.GetIf<ValuesMap>())
        {
            text += "|map";
        }
        return Value(text);
    };
    UserCallable plain({ describe }, { ArgInfo(ArgInfo::VarArgs) });
    UserCallable keeping = plain;
    keeping.keepUndefined = true;
    const ValuesMap params{ { "plain", plain }, { "keeping", keeping } };
    EXPECT_EQ("undefined|tuple a=1", Render("{{ keeping([missing], {'a': 1}|dictsort) }}", params));
    EXPECT_EQ("none|map", Render("{{ plain([missing], {'a': 1}|dictsort) }}", params));
    // A plain callable the keeping one calls back reads as a plain one
    EXPECT_EQ("none|map", Render("{{ keeping([missing], {'a': 1}|dictsort) and plain([missing], {'a': 1}|dictsort) }}", params));
}

// The context a host's call got is valid for the call only: a copy the host kept fails with TemplateExpired after it
// (it read the render's freed frames)
TEST(PublicHostObjectTest, AKeptContextExpiresWithTheCall)
{
    auto kept = std::make_shared<GenericMap>();
    const auto probe = Probing([kept](const UserCallableParams& params) {
        const auto* context = params.context.GetIf<GenericMap>();
        if (!context)
        {
            return Value("no context");
        }
        *kept = *context;
        return Value(context->Find("x") ? "found" : "missing");
    });
    const ValuesMap params{ { "probe", probe }, { "x", 1 } };
    EXPECT_EQ("found", Render("{% macro m() %}{% endmacro %}{{ probe() }}", params));
    EXPECT_TRUE(Throws([&] { (void)kept->Find("m"); }, ErrorCode::TemplateExpired));
    EXPECT_TRUE(Throws([&] { (void)kept->GetKeys(); }, ErrorCode::TemplateExpired));
}

// A lent macro that fails reports the engine's error as the public ErrorInfo, with its code
TEST(PublicHostObjectTest, ALentMacroFailsWithThePublicError)
{
    const ValuesMap params{ { "call", Probing([](const UserCallableParams& call) {
                                  UserCallableParams callParams;
                                  callParams.extraPosArgs = ValuesList{};
                                  callParams.extraKwArgs = ValuesMap{};
                                  try
                                  {
                                      (void)FirstArg(call).AsCallable().callable(callParams);
                                  }
                                  catch (const ErrorInfo& error)
                                  {
                                      return Value("code " + std::to_string(static_cast<int>(error.GetCode())));
                                  }
                                  return Value("no error");
                              }) } };
    EXPECT_EQ("code " + std::to_string(static_cast<int>(ErrorCode::UndefinedError)), Render("{% macro m() %}{{ missing.x }}{% endmacro %}{{ call(m) }}", params, { UndefinedPolicy::Strict }));
}

// str.format's .attr part is Python's getattr: the attribute only, never the item (0317)
TEST(PublicHostObjectTest, FormatFieldAttributeIsGetattr)
{
    const ValuesMap params{ { "x", MakeToy(Rich()) } };
    EXPECT_EQ("attr-name|attr-both|item-key", Render("{{ '{0.name}|{0.both}|{0[key]}'.format(x) }}", params));
    EXPECT_NE(std::string::npos, Render("{{ '{0.key}'.format(x) }}", params).find("has no attribute 'key'"));
    EXPECT_EQ(L"attr-name", RenderW(L"{{ '{0.name}'.format(x) }}", params));
}

// The dict's key outlives every other reference to the object: the key stays valid after the callable's value is gone
TEST(PublicHostObjectTest, KeyKeepsTheObjectAlive)
{
    const ValuesMap params{ { "mk", UserCallable([](const UserCallableParams&) { return MakeToy(); }, {}) } };
    EXPECT_EQ("1 [<Toy>] Тоу 1", Render("{% set d = {mk(): 1} %}{{ d|length }} {{ d|list }} {% for k in d %}{{ k }} {{ d[k] }}{% endfor %}", params));
}

TEST(PublicHostObjectTest, PublicViewReadsAttributes)
{
    // A host object handed to the host's public API is a map of its attributes
    const auto toy = MakeToy(Rich());
    const auto* map = toy.GetIf<GenericMap>();
    ASSERT_NE(nullptr, map);
    EXPECT_TRUE(map->HasValue("name"));
    EXPECT_EQ("attr-name", map->GetValueByName("name").AsString());
    EXPECT_EQ("item-key", map->GetValueByName("key").AsString());
}

// docs/tasks/0362: where Python asks the object or raises, generic filters and tests do not guess

TEST(PublicHostObjectTest, LastAndReverseAskReversed)
{
    ToySpec sequence;
    sequence.sequence = std::vector<int64_t>{ 1, 2, 3 };
    ToySpec empty;
    empty.sequence = std::vector<int64_t>{};
    ToySpec iterator;
    iterator.iteration = std::vector<Value>{ Value(1), Value("b") };
    const ValuesMap params{ { "x", MakeToy(sequence) }, { "e", MakeToy(empty) }, { "it", MakeToy(iterator) } };
    EXPECT_EQ("3|[3, 2, 1]|True", Render("{{ x|last }}|{{ x|reverse|list }}|{{ e|last is undefined }}", params));
    EXPECT_EQ(L"3", RenderW(L"{{ x|last }}", params));
    // last is next(reversed(x)): an iterator is not reversible; reverse falls back to list(x)
    EXPECT_NE(std::string::npos, Render("{{ it|last }}", params).find("'Toy' object is not reversible"));
    EXPECT_EQ("['b', 1]", Render("{{ it|reverse|list }}", params));
    // That fallback is a list, not a reversed() iterator (docs/tasks/0383)
    EXPECT_EQ("1|2", Render("{{ it|reverse|last }}|{{ it|reverse|length }}", params));
    EXPECT_NE(std::wstring::npos, RenderW(L"{{ it|last }}", params).find(L"'Toy' object is not reversible"));
}

TEST(PublicHostObjectTest, OddAndEvenTakeTheRemainder)
{
    // `x is odd` is x % 2 == 1, and the object has no __mod__
    const ValuesMap params{ { "o", MakeToy() } };
    EXPECT_NE(std::string::npos, Render("{{ o is odd }}", params).find("unsupported operand type(s) for %: 'Toy' and 'int'"));
    EXPECT_NE(std::string::npos, Render("{{ o is even }}", params).find("unsupported operand type(s) for %: 'Toy' and 'int'"));
    EXPECT_NE(std::wstring::npos, RenderW(L"{{ o is odd }}", params).find(L"unsupported operand type(s) for %: 'Toy' and 'int'"));

    // An object with __mod__ answers (task 0381): 3 % 2 == 1; 4 % 2 == 0
    const ValuesMap withMod{ { "three", MakeToy(Numbered(3)) }, { "four", MakeToy(Numbered(4)) } };
    ExpectBoth("True False|False True", "{{ three is odd }} {{ three is even }}|{{ four is odd }} {{ four is even }}", withMod);
}

TEST(PublicHostObjectTest, ArithmeticAndOrderingAskTheObjectThenTheOther)
{
    // The same rows render under Python Jinja2 3.1.6 with a class Toy that has these methods: __add__ and __radd__
    // (an int, giving a Toy), __mod__ (an int), __mul__ (a str), __lt__ (a Toy), str T<v>, repr T(<v>)
    const ValuesMap params{ { "x", MakeToy(Numbered(3)) }, { "y", MakeToy(Numbered(1)) }, { "m", Markup("a") } };
    const std::pair<const char*, const char*> rows[] = {
        { "x + 1", "T4" },
        { "1 + x", "T4" },
        { "(x + 1) + 1", "T5" },
        { "x + 1 + 1 + 1", "T6" },
        { "x is odd", "True" },
        { "x is even", "False" },
        { "(x + 1) is odd", "False" },
        { "x is divisibleby 3", "True" },
        { "x % 2", "1" },
        { "[x, y]|sort", "[T(1), T(3)]" },
        { "[x, y]|sort(reverse=true)", "[T(3), T(1)]" },
        { "[x, y]|sort|first", "T1" },
        { "x < y", "False" },
        { "x > y", "True" },
        { "[x, y]|max", "T3" },
        { "[y, x]|max", "T3" },
        { "[x, y]|min", "T1" },
        { "{'a': x, 'b': y}|dictsort(by='value')", "[('b', T(1)), ('a', T(3))]" },
        { "[x]|sum", "T3" },
        { "[1, x]|sum", "T4" },
        { "x is lt y", "False" },
        { "x is gt y", "True" },
        { "x * m", "mul:a" },
        { "(x * m)|upper", "MUL:A" },
        { "[x, x]|unique|list", "[T(3)]" },
        { "[x, y, x]|unique|list", "[T(3), T(1)]" },
    };
    for (const auto& [source, expected] : rows)
    {
        ExpectBoth(expected, std::string("{{ ") + source + " }}", params);
    }

    // Both operands decline: today's errors, as Python's text
    const std::pair<const char*, const char*> errors[] = {
        { "x + x", "unsupported operand type(s) for +: 'Toy' and 'Toy'" },
        { "x <= y", "'<=' not supported between instances of 'Toy' and 'Toy'" },
        { "x >= y", "'>=' not supported between instances of 'Toy' and 'Toy'" },
        { "x < 1", "'<' not supported between instances of 'Toy' and 'int'" },
        { "1 > x", "'>' not supported between instances of 'int' and 'Toy'" },
        { "x - 1", "unsupported operand type(s) for -: 'Toy' and 'int'" },
        { "x * 2", "unsupported operand type(s) for *: 'Toy' and 'int'" },
        { "x / 2", "unsupported operand type(s) for /: 'Toy' and 'int'" },
        { "x // 2", "unsupported operand type(s) for //: 'Toy' and 'int'" },
        { "x ** 2", "unsupported operand type(s) for ** or pow(): 'Toy' and 'int'" },
        { "x % 'a'", "unsupported operand type(s) for %: 'Toy' and 'str'" },
        { "x + 1.5", "unsupported operand type(s) for +: 'Toy' and 'float'" },
        { "x + none", "unsupported operand type(s) for +: 'Toy' and 'NoneType'" },
        { "-x", "bad operand type for unary -: 'Toy'" },
        { "+x", "bad operand type for unary +: 'Toy'" },
        { "'a' + x", "can only concatenate str (not \"Toy\") to str" },
        { "m * x", "'Toy' object cannot be interpreted as an integer" },
    };
    for (const auto& [source, message] : errors)
    {
        ExpectBothError(message, std::string("{{ ") + source + " }}", params);
    }

    // An object without the methods keeps today's errors
    const ValuesMap plain{ { "p", MakeToy() }, { "q", MakeToy() } };
    ExpectBothError("unsupported operand type(s) for +: 'Toy' and 'int'", "{{ p + 1 }}", plain);
    ExpectBothError("'>' not supported between instances of 'Toy' and 'Toy'", "{{ [p, q]|max }}", plain);
    ExpectBothError("bad operand type for unary -: 'Toy'", "{{ -p }}", plain);
}

// The TypeError of an operator names the operands' own classes, as Python Jinja2 3.1.6 does (docs/tasks/0720)
TEST(PublicHostObjectTest, OperatorErrorsNameMarkupAndGroup)
{
    ToySpec hostList;
    hostList.typeName = "list";
    hostList.listOrTuple = true;
    hostList.iteration = std::vector<Value>{ Value(1) };
    hostList.indexable = true;
    const ValuesMap params{ { "m", Markup("x") }, { "wm", BasicMarkup<wchar_t>(L"x") }, { "p", MakeToy() }, { "hl", MakeToy(hostList) } };
    const std::pair<const char*, const char*> errors[] = {
        { "m - 1", "unsupported operand type(s) for -: 'Markup' and 'int'" },
        { "1 - m", "unsupported operand type(s) for -: 'int' and 'Markup'" },
        { "wm - 1", "unsupported operand type(s) for -: 'Markup' and 'int'" },
        { "('a long text, past the short string'|safe) - 1", "unsupported operand type(s) for -: 'Markup' and 'int'" },
        { "m + 1", "unsupported operand type(s) for +: 'Markup' and 'int'" },
        { "m + 99999999999999999999", "unsupported operand type(s) for +: 'Markup' and 'int'" },
        { "'s' + 1", "can only concatenate str (not \"int\") to str" },
        { "[1] + m", "can only concatenate list (not \"Markup\") to list" },
        { "m + [1]", "unsupported operand type(s) for +: 'Markup' and 'list'" },
        { "m - 's'", "unsupported operand type(s) for -: 'Markup' and 'str'" },
        { "m < 1", "'<' not supported between instances of 'Markup' and 'int'" },
        { "1 < m", "'<' not supported between instances of 'int' and 'Markup'" },
        { "m is ge 1", "'>=' not supported between instances of 'Markup' and 'int'" },
        { "[m] < [1]", "'<' not supported between instances of 'Markup' and 'int'" },
        { "['s'] < [1]", "'<' not supported between instances of 'str' and 'int'" },
        { "[m, 1]|sort", "'<' not supported between instances of 'int' and 'Markup'" },
        { "[1, m]|min", "'<' not supported between instances of 'Markup' and 'int'" },
        { "[m]|sum", "unsupported operand type(s) for +: 'int' and 'Markup'" },
        { "-m", "bad operand type for unary -: 'Markup'" },
        { "-'s'", "bad operand type for unary -: 'str'" },
        { "m()", "'Markup' object is not callable" },
        { "'%d'|format(m)", "%d format: a real number is required, not Markup" },
        { "m.zzz + 1", "'markupsafe.Markup object' has no attribute 'zzz'" },
        { "g - 1", "unsupported operand type(s) for -: '_GroupTuple' and 'int'" },
        { "g < [1]", "'<' not supported between instances of '_GroupTuple' and 'list'" },
        { "g < m", "'<' not supported between instances of '_GroupTuple' and 'Markup'" },
        { "g + 1", "can only concatenate tuple (not \"int\") to tuple" },
        { "g + [1]", "can only concatenate tuple (not \"list\") to tuple" },
        { "[1] + g", "can only concatenate list (not \"_GroupTuple\") to list" },
        { "g + range(2)", "can only concatenate tuple (not \"range\") to tuple" },
        { "g * m", "'_GroupTuple' object cannot be interpreted as an integer" },
        { "-g", "bad operand type for unary -: '_GroupTuple'" },
        { "g.zzz + 1", "'jinja2.filters._GroupTuple object' has no attribute 'zzz'" },
        { "'{0[9]}'.format(g)", "tuple index out of range" },
        { "'{0[9]}'.format('s')", "string index out of range" },
        { "g|truncate(1, true, '', 0)", "can only concatenate tuple (not \"str\") to tuple" },
        { "g.zzz()", "'jinja2.filters._GroupTuple object' has no attribute 'zzz'" },
        { "m.zzz()", "'markupsafe.Markup object' has no attribute 'zzz'" },
        { "hl + m", "can only concatenate list (not \"Markup\") to list" },
        { "m - hl", "unsupported operand type(s) for -: 'Markup' and 'list'" },
        { "range(m)", "'Markup' object cannot be interpreted as an integer" },
        { "'{:d}'.format(m)", "Unknown format code 'd' for object of type 'Markup'" },
        { "'{0.zz.yy}'.format(m)", "'Markup' object has no attribute 'zz'" },
    };
    for (const auto& [source, message] : errors)
    {
        ExpectBothError(message, std::string("{% set g = ([1]|groupby('real'))[0] %}{{ ") + source + " }}", params);
    }
}

// An undefined item two lists are ordered by raises UndefinedError, as Undefined.__lt__ does, not a TypeError
// (docs/tasks/0720); `unique`, which hashes in Python, takes such items
TEST(PublicHostObjectTest, OrderingByAnUndefinedItemIsAnUndefinedError)
{
    const char* sources[] = {
        "[u, 1]|sort",
        "[1, u]|sort",
        "['a', u]|sort(case_sensitive=true)",
        "[u, 1]|sort(reverse=true)",
        "[[1], [u]]|sort",
        "[u, none]|sort",
        "[u] < [1]",
        "(1, 2) > (u, 1)",
        "[[u], [1]]|max",
        "{(u,): 1, (1,): 2}|pprint",
        "{u: 1, 1: 2}|pprint",
        "{none: 1, u: 2, 'a': 3}|pprint",
    };
    for (const char* source : sources)
    {
        const std::string tpl = std::string("{{ ") + source + " }}";
        ExpectBothError("'u' is undefined", tpl, {});
        Template loaded;
        ASSERT_TRUE(loaded.Load(tpl).has_value()) << tpl;
        const auto result = loaded.RenderAsString({});
        ASSERT_FALSE(result.has_value()) << tpl;
        EXPECT_EQ(ErrorCode::UndefinedError, result.error().GetCode()) << tpl;
    }
    ExpectBothError("'dict object' has no attribute 'a'", "{{ [{'a': 1}, {}]|sort(attribute='a') }}", {});
    ExpectBoth("[Undefined, Undefined]|2|2", "{{ [u, u]|sort }}|{{ [(u, 1), (1, 1)]|unique|list|length }}|{{ [u, 1, u]|unique|list|length }}", {});
}

TEST(PublicHostObjectTest, ListConcatenationOfADecliningObjectNamesTheLeftType)
{
    // Python Jinja2 3.1.6: `[1] + x` is `can only concatenate list (not "Toy") to list`, a tuple the same (task 0582)
    const ValuesMap params{ { "x", MakeToy(Numbered(3)) }, { "p", MakeToy() }, { "l", ValuesList{ Value(static_cast<int64_t>(1)) } } };
    ExpectBothError("can only concatenate list (not \"Toy\") to list", "{{ [1] + p }}", params);
    ExpectBothError("can only concatenate list (not \"Toy\") to list", "{{ [1] + x }}", params);
    ExpectBothError("can only concatenate list (not \"Toy\") to list", "{{ l + p }}", params);
    ExpectBothError("can only concatenate tuple (not \"Toy\") to tuple", "{{ (1, 2) + p }}", params);
    // A host that answers is asked as before, and str keeps its form
    ExpectBoth("T4", "{{ x + 1 }}", params);
    ExpectBothError("can only concatenate str (not \"Toy\") to str", "{{ 'a' + p }}", params);
    ExpectBothError("unsupported operand type(s) for -: 'list' and 'Toy'", "{{ [1] - p }}", params);
}

TEST(PublicHostObjectTest, PercentFormatReadsAHostNumberAsPythonDoes)
{
    // Python Jinja2 3.1.6 with a class whose __int__ is 7 and __float__ 2.5 (Fraction, Decimal, np.int64 read alike)
    ToySpec number;
    number.number = true;
    number.toInt = Value(static_cast<int64_t>(7));
    number.toFloat = Value(2.5);
    ToySpec floatOnly;
    floatOnly.toFloat = Value(3.75);
    const ValuesMap params{ { "h", MakeToy(number) }, { "f", MakeToy(floatOnly) }, { "n", MakeToy() } };
    const std::pair<const char*, const char*> rows[] = {
        { "'%d' % h", "7" },
        { "'%i|%u' % (h, h)", "7|7" },
        { "'%5d|%-3d|' % (h, h)", "    7|7  |" },
        { "'%x %X %o' % (h, h, h)", "7 7 7" },
        { "'%f' % h", "2.500000" },
        { "'%5.1f|%e|%g' % (h, h, h)", "  2.5|2.500000e+00|2.5" },
        { "'%d %d' % (h, 1)", "7 1" },
        { "'%d %f' % (1, f)", "1 3.750000" },
        { "'%s' % h", "Тоу" },
    };
    for (const auto& [source, expected] : rows)
    {
        ExpectBoth(expected, std::string("{{ ") + source + " }}", params);
    }
    // An object with no integer or float value is no number: Python's TypeError
    ExpectBothError("%d format: a real number is required, not Toy", "{{ '%d' % n }}", params);
    ExpectBothError("%x format: an integer is required, not Toy", "{{ '%x' % n }}", params);
    ExpectBothError("must be real number, not Toy", "{{ '%f' % n }}", params);
    ExpectBothError("%d format: a real number is required, not Toy", "{{ '%d %d' % (n, 1) }}", params);
}

TEST(PublicHostObjectTest, AbsAndRoundAskTheObject)
{
    // Python Jinja2 3.1.6 with a class whose __abs__ is a Toy of |v| and whose __round__(n) is 'round:n' ('round:none'
    // for round(x, None)); the filter's precision is 0 when the template gives none (task 0582)
    const ValuesMap params{ { "x", MakeToy(Numbered(-3)) }, { "p", MakeToy() } };
    const std::pair<const char*, const char*> rows[] = {
        { "x|abs", "T3" },
        { "(x|abs) + 1", "T4" },
        { "x|round", "round:0" },
        { "x|round(2)", "round:2" },
        { "x|round(-1)", "round:-1" },
        { "x|round(none)", "round:none" },
        { "x|round(precision=3, method='common')", "round:3" },
    };
    for (const auto& [source, expected] : rows)
    {
        ExpectBoth(expected, std::string("{{ ") + source + " }}", params);
    }
    // An object that declines keeps the filters' own error; ceil and floor are not asked
    const auto absError = Render("{{ p|abs }}", params);
    EXPECT_NE(std::string::npos, absError.find("error:")) << absError;
    const auto roundError = Render("{{ p|round }}", params);
    EXPECT_NE(std::string::npos, roundError.find("error:")) << roundError;
    const auto ceilError = Render("{{ x|round(1, 'ceil') }}", params);
    EXPECT_NE(std::string::npos, ceilError.find("error:")) << ceilError;
}

TEST(PublicHostObjectTest, PprintOrdersHostKeysByTheirOwnLessThan)
{
    // Python's pprint sorts a dict by _safe_key, which tries `a < b` (task 0582): {x: 'a', y: 'b'} prints y first
    const ValuesMap params{ { "x", MakeToy(Numbered(3)) }, { "y", MakeToy(Numbered(1)) }, { "z", MakeToy(Numbered(2)) }, { "p", MakeToy() }, { "q", MakeToy() } };
    ExpectBoth("{T(1): 'b', T(2): 'c', T(3): 'a'}", "{{ {x: 'a', y: 'b', z: 'c'}|pprint }}", params);
}

// A host exception that says it is Python's TypeError, and one that does not (docs/tasks/0605)
struct ToyTypeError
    : std::runtime_error
    , jinja2::HostTypeError
{
    using std::runtime_error::runtime_error;
};

// An object whose `<` throws: Python's TypeError when `typeError`, else another error (ValueError, KeyboardInterrupt)
class FailingLess final : public IHostObject
{
public:
    explicit FailingLess(bool typeError)
        : m_typeError(typeError)
    {
    }
    [[nodiscard]] const char* TypeName() const override { return "Failing"; }
    [[nodiscard]] std::string Str() const override { return "F"; }
    [[nodiscard]] std::string Repr() const override { return "F()"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] std::optional<Value> Operate(HostOperator op, const Value& other, HostOperandSide side) const override
    {
        if (op != HostOperator::Less && op != HostOperator::Greater)
        {
            return IHostObject::Operate(op, other, side);
        }
        if (m_typeError)
        {
            throw ToyTypeError("'<' not supported");
        }
        throw std::runtime_error("boom");
    }

private:
    bool m_typeError;
};

TEST(PublicHostObjectTest, PprintFallsBackOnlyOnAHostTypeError)
{
    // pprint's _safe_key orders keys by type where `<` raises a TypeError, at any depth of a tuple key; any other error
    // of the host's `<` fails the render (docs/tasks/0605)
    const ValuesMap params{ { "t", MakeHostValue<FailingLess>(true) }, { "v", MakeHostValue<FailingLess>(false) } };
    ExpectBoth("{F(): 1, 'a': 2}", "{{ {'a': 2, t: 1}|pprint }}", params);
    ExpectBoth("{(1, F()): 1, (1, 'a'): 2}", "{{ {(1, t): 1, (1, 'a'): 2}|pprint }}", params);
    for (const char* source : { "{{ {'a': 2, v: 1}|pprint }}", "{{ {(1, v): 1, (1, 'a'): 2}|pprint }}" })
    {
        Template tpl;
        ASSERT_TRUE(tpl.Load(source).has_value()) << source;
        const auto result = tpl.RenderAsString(params);
        ASSERT_FALSE(result.has_value()) << source;
        // As the host's other operator errors: the exception kept
        ASSERT_TRUE(result.error().GetException()) << source;
        EXPECT_THROW(std::rethrow_exception(result.error().GetException()), std::runtime_error) << source;
        Template direct;
        ASSERT_TRUE(direct.Load("{{ v < 1 }}").has_value());
        EXPECT_EQ(direct.RenderAsString(params).error().GetCode(), result.error().GetCode()) << source;
    }
}

TEST(PublicHostObjectTest, OrderingHandsTheObjectTheKeyIgnoreCaseMakes)
{
    // max compares `item > best`, so 'B' is lowered, as Jinja2's ignore_case key does, and arrives as x.__lt__('b')
    auto spec = std::make_shared<const ToySpec>(Numbered(3));
    const ValuesMap params{ { "x", MakeToy(spec) } };
    EXPECT_NE(std::string::npos, Render("{{ [x, 'B']|max }}", params).find("'>' not supported between instances of 'str' and 'Toy'"));
    ASSERT_EQ(1U, spec->seen.size());
    EXPECT_EQ("b", spec->seen[0].AsString());
    EXPECT_NE(std::wstring::npos, RenderW(L"{{ [x, 'B']|max }}", params).find(L"'>' not supported between instances of 'str' and 'Toy'"));
    ASSERT_EQ(1U, spec->seen.size());
    EXPECT_EQ(L"b", spec->seen[0].AsWString());
    // case_sensitive keeps the text
    Render("{{ [x, 'B']|max(case_sensitive=true) }}", params);
    ASSERT_EQ(1U, spec->seen.size());
    EXPECT_EQ("B", spec->seen[0].AsString());
    // Non-ASCII keys are lowered as str.lower() does, final sigma included: 'ÄΣ' arrives as 'äς'
    Render("{{ [x, '\xC3\x84\xCE\xA3']|max }}", params);
    ASSERT_EQ(1U, spec->seen.size());
    EXPECT_EQ("\xC3\xA4\xCF\x82", spec->seen[0].AsString());
    RenderW(L"{{ [x, '\u00C4\u03A3']|max }}", params);
    ASSERT_EQ(1U, spec->seen.size());
    EXPECT_EQ(L"\u00E4\u03C2", spec->seen[0].AsWString());
    spec->seen.clear();
}

TEST(PublicHostObjectTest, GroupbyOrdersHostKeysByTheirOwnOrder)
{
    // Python Jinja2 3.1.6: sorted by __lt__, grouped by == (identity here)
    auto x = std::make_shared<const ToySpec>(Numbered(3));
    auto y = std::make_shared<const ToySpec>(Numbered(1));
    const ValuesMap params{ { "x", MakeToy(x) }, { "y", MakeToy(y) } };
    ExpectBoth("T1:2;T3:1,3;",
               "{% for g in [{'k': x, 'n': 1}, {'k': y, 'n': 2}, {'k': x, 'n': 3}]|groupby('k') %}{{ g.grouper }}:{{ g.list|map(attribute='n')|join(',') }};{% endfor %}",
               params);
    x->seen.clear();
    y->seen.clear();
}

TEST(PublicHostObjectTest, UniqueNeverAsksTheObjectForOrder)
{
    // unique hashes in Python: `==` only. Its sort shortcut must not call a host's __lt__ (a set's subset order is no order)
    auto spec = std::make_shared<const ToySpec>(Numbered(3));
    auto other = std::make_shared<const ToySpec>(Numbered(1));
    const ValuesMap params{ { "a", MakeToy(spec) }, { "b", MakeToy(spec) }, { "c", MakeToy(other) } };
    ExpectBoth("[T(3), T(1)]", "{{ [a, b, c]|unique|list }}", params);
    EXPECT_EQ(0, spec->operations + other->operations);
    // Outside unique the same objects order
    EXPECT_EQ("[T(1), T(3), T(3)]", Render("{{ [a, c, b]|sort }}", params));
    EXPECT_NE(0, spec->operations + other->operations);
    // `seen` holds the operand last compared, b itself here: a cycle through the spec
    spec->seen.clear();
    other->seen.clear();
}

TEST(PublicHostObjectTest, OperationResultsOwnWhatTheyKeep)
{
    // __add__ keeps the operand it is given in its result; the operand is an owning copy
    ToySpec keeper = Numbered(3);
    keeper.keepOperand = true;
    auto spec = std::make_shared<const ToySpec>(keeper);
    const ValuesMap params{ { "k", MakeToy(spec) } };
    ExpectBoth("[1, 2]|K", "{% set r = k + [1, 2] %}{{ r.other }}|{{ r }}", params);
    ExpectBoth("[1, 2]", "{% for i in [k + [1, 2]] %}{{ i.other }}{% endfor %}", params);
    ExpectBoth("1 2 ", "{% for i in [1, 2] %}{{ (k + [i]).other[0] }} {% endfor %}", params);
    ExpectBoth("[3]", "{% set ns = namespace(v=none) %}{% set ns.v = k + [3] %}{{ ns.v.other }}", params);
    ExpectBoth("{'a': 1}", "{{ (k + {'a': 1}).other }}", params);

    // A macro has no call to be lent for here: ToHostValue gives the object None for it, and nothing of the template is kept
    EXPECT_EQ("True", Render("{% macro f() %}1{% endmacro %}{% set r = k + f %}{{ r.other is none }}", params));
    ASSERT_EQ(1U, spec->seen.size());
    EXPECT_TRUE(spec->seen[0].IsNone());

    // A result the host keeps outlives the render, with what it holds
    std::vector<Value> kept;
    auto keep = Probe([&kept](const UserCallableParams& callParams) {
        kept.push_back(callParams["x"]);
        return Value();
    });
    {
        const ValuesMap keeping{ { "k", MakeToy(spec) }, { "keep", std::move(keep) } };
        EXPECT_EQ("", Render("{% do keep(k + [1, 2]) %}{% do keep(k + 'text') %}", keeping));
    }
    ASSERT_EQ(2U, kept.size());
    EXPECT_EQ("[1, 2]|K|text", Render("{{ r[0].other }}|{{ r[0] }}|{{ r[1].other }}", { { "r", ValuesList(kept.begin(), kept.end()) } }));
}

TEST(PublicHostObjectTest, UrlencodeIteratesPairsOrQuotesStr)
{
    ToySpec pairs;
    pairs.iteration = std::vector<Value>{ Value(ValuesList{ Value("a"), Value("b c") }), Value("de") };
    ToySpec items;
    items.iteration = std::vector<Value>{ Value(1) };
    const ValuesMap params{ { "o", MakeToy() }, { "p", MakeToy(pairs) }, { "i", MakeToy(items) } };
    // Without __iter__ the object is quoted as str(); an iterable gives the pairs, each
    // unpacked as `k, v` (a two-character string too)
    EXPECT_EQ("%D0%A2%D0%BE%D1%83|a=b+c&d=e", Render("{{ o|urlencode }}|{{ p|urlencode }}", params));
    EXPECT_EQ(L"a=b+c&d=e", RenderW(L"{{ p|urlencode }}", params));
    EXPECT_NE(std::string::npos, Render("{{ i|urlencode }}", params).find("cannot unpack non-iterable int object"));
}

TEST(PublicHostObjectTest, CallBlockWritesTheResultAsIs)
{
    ToySpec markup;
    markup.callable = true;
    markup.callResult = Value("<s>");
    ToySpec number;
    number.callable = true;
    number.callResult = Value(5);
    const ValuesMap params{ { "f", MakeToy(markup) }, { "n", MakeToy(number) } };
    // Only a string joins the output. Jinja2 yields it unescaped; Jinja2C++ escapes a plain
    // string under autoescape, a deliberate divergence (docs/tasks/0362)
    EXPECT_EQ("<s>|&lt;s&gt;", Render("{% call f() %}x{% endcall %}|{% autoescape true %}{% call f() %}x{% endcall %}{% endautoescape %}", params));
    EXPECT_EQ(L"&lt;s&gt;", RenderW(L"{% autoescape true %}{% call f() %}x{% endcall %}{% endautoescape %}", params));
    EXPECT_NE(std::string::npos, Render("{% call n() %}x{% endcall %}", params).find("expected str instance, int found"));
    // An engine object with a call operator is called, and refuses caller= as Python's does
    EXPECT_NE(std::string::npos, Render("{% set j = joiner() %}{% call j() %}x{% endcall %}", params).find("Joiner.__call__() got an unexpected keyword argument 'caller'"));
}

TEST(PublicHostObjectTest, ListOrTupleIsAJsonArrayAndASequence)
{
    ToySpec spec;
    spec.listOrTuple = true;
    spec.iteration = std::vector<Value>{ Value(1), Value("b") };
    spec.len = 2;
    spec.attrs = { { "__getitem__", Value(true) } };
    ToySpec sized;
    sized.len = 1;
    const ValuesMap params{ { "l", MakeToy(spec) }, { "s", MakeToy(sized) } };
    EXPECT_EQ("[1, \"b\"] True False", Render("{{ l|tojson }} {{ l is sequence }} {{ s is sequence }}", params));
    EXPECT_EQ(L"[1, \"b\"]", RenderW(L"{{ l|tojson }}", params));
    EXPECT_NE(std::string::npos, Render("{{ s|tojson }}", params).find("Object of type Toy is not JSON serializable"));
}

// pprint reads an exact list or tuple through its iteration and breaks it as pformat does (0434); a tuple of one item
// keeps its comma when its iteration has no size
TEST(PublicHostObjectTest, ListOrTuplePrettyPrints)
{
    auto items = [](std::vector<Value> values, bool tuple, bool indexable) {
        ToySpec spec;
        spec.listOrTuple = true;
        spec.tuple = tuple;
        spec.len = values.size();
        spec.iteration = std::move(values);
        spec.indexable = indexable;
        spec.reprKind = tuple ? HostReprKind::Tuple : HostReprKind::List;
        return MakeToy(spec);
    };
    std::vector<Value> numbers;
    std::string broken = "[";
    for (int64_t n = 0; n != 30; ++n)
    {
        numbers.emplace_back(n);
        broken += (n != 0 ? ",\n " : "") + std::to_string(n);
    }
    broken += "]";
    const ValuesMap params{ { "l", items(numbers, false, true) },
                            { "g", items(numbers, false, false) },
                            { "t", items({ items(numbers, false, true) }, true, false) },
                            { "e", items({}, true, false) },
                            { "d", items({ Value(ValuesMap{ { "b", Value(1) }, { "a", Value(2) } }) }, false, true) } };
    EXPECT_EQ(broken, Render("{{ l|pprint }}", params));
    EXPECT_EQ(broken, Render("{{ g|pprint }}", params));
    const auto tuple = Render("{{ t|pprint }}", params);
    EXPECT_EQ("([0,", tuple.substr(0, 4));
    EXPECT_EQ("29],)", tuple.substr(tuple.size() - 5));
    EXPECT_EQ("() [{'a': 2, 'b': 1}]", Render("{{ e|pprint }} {{ d|pprint }}", params));
    EXPECT_EQ(L"[{'a': 2, 'b': 1}]", RenderW(L"{{ d|pprint }}", params));
    // One with a repr of its own prints as it, whatever its class is named, and so does one whose answer its other answers
    // contradict
    ToySpec other;
    other.typeName = "list";
    other.listOrTuple = true;
    other.len = numbers.size();
    other.iteration = numbers;
    other.indexable = true;
    EXPECT_EQ("<Toy>", Render("{{ o|pprint }}", { { "o", MakeToy(other) } }));
    for (const auto kind : { HostReprKind::Tuple, HostReprKind::Dict })
    {
        other.reprKind = kind;
        EXPECT_EQ("<Toy>", Render("{{ o|pprint }}", { { "o", MakeToy(other) } }));
    }
}

// pprint lays out a host mapping only when it kept dict's repr (0453): one that hides its items in its repr keeps them
// hidden, alone, inside a container, and beside a list that pprint reads into a copy first
TEST(PublicHostObjectTest, MappingPrettyPrints)
{
    auto mapping = [](HostReprKind kind, const std::vector<std::string>& keys, bool isMapping = true) {
        ToySpec spec;
        spec.mapping = isMapping;
        spec.reprKind = kind;
        spec.repr = "<redacted>";
        spec.len = keys.size();
        spec.iteration.emplace();
        for (const auto& key : keys)
        {
            spec.iteration->emplace_back(key);
            spec.items.emplace(key, Value(std::string(30, key[0])));
        }
        return MakeToy(spec);
    };
    ToySpec once;
    once.listOrTuple = true;
    once.reprKind = HostReprKind::List;
    once.iteration = std::vector<Value>{ Value(1), Value(2) };
    const std::vector<std::string> keys{ "c", "a", "b" };
    const ValuesMap params{ { "own", mapping(HostReprKind::Own, keys) },
                            { "kept", mapping(HostReprKind::Dict, keys) },
                            { "small", mapping(HostReprKind::Dict, { "b" }) },
                            { "odd", mapping(HostReprKind::Dict, keys, false) },
                            { "wrong", mapping(HostReprKind::List, keys) },
                            { "once", MakeToy(once) } };
    const std::string broken = "{'a': '" + std::string(30, 'a') + "',\n 'b': '" + std::string(30, 'b') + "',\n 'c': '" + std::string(30, 'c') + "'}";
    EXPECT_EQ(broken, Render("{{ kept|pprint }}", params));
    EXPECT_EQ("[{'b': '" + std::string(30, 'b') + "'}]", Render("{{ [small]|pprint }}", params));
    EXPECT_EQ("<redacted> [<redacted>] {'k': <redacted>}", Render("{{ own|pprint }} {{ [own]|pprint }} {{ {'k': own}|pprint }}", params));
    EXPECT_EQ("[<redacted>, [1, 2]]", Render("{{ [own, once]|pprint }}", params));
    EXPECT_EQ("<redacted> <redacted>", Render("{{ odd|pprint }} {{ wrong|pprint }}", params));
    // Broken over lines by what is next to it
    const std::string wide(76, 'w');
    EXPECT_EQ("['" + wide + "',\n <redacted>]", Render("{{ ['" + wide + "', own]|pprint }}", params));
    EXPECT_EQ(L"[<redacted>]", RenderW(L"{{ [own]|pprint }}", params));
}

// A mapping that answers Items is read through it by the filters that call x.items() (0685), and keeps its keys for the rest
TEST(PublicHostObjectTest, MappingWithItemsOfItsOwn)
{
    ToySpec spec;
    spec.mapping = true;
    spec.reprKind = HostReprKind::Dict;
    spec.len = 1;
    spec.iteration = std::vector<Value>{ Value("a") };
    spec.items.emplace("a", Value(1));
    spec.pairs = std::vector<std::pair<Value, Value>>{ { Value("q"), Value(2) }, { Value("b"), Value(3) } };
    const ValuesMap params{ { "d", MakeToy(spec) } };
    EXPECT_EQ("[('b', 3), ('q', 2)] [('q', 2), ('b', 3)]", Render("{{ d|dictsort }} {{ d|items|list }}", params));
    EXPECT_EQ(" q=\"2\" b=\"3\" q=2&amp;b=3 {\"b\": 3, \"q\": 2} {'b': 3, 'q': 2}", Render("{{ d|xmlattr }} {{ d|urlencode|e }} {{ d|tojson }} {{ d|pprint }}", params));
    // Everything else reads the keys of iter(x)
    EXPECT_EQ("a 1 1", Render("{% for k in d %}{{ k }} {{ d[k] }}{% endfor %} {{ d|length }}", params));
}

// An object may lay itself out (0686): at the column the engine reached, the first line unindented
TEST(PublicHostObjectTest, ObjectLaysItselfOut)
{
    ToySpec spec;
    spec.repr = std::string(90, 'r');
    spec.layout = "L(\n   1)";
    const ValuesMap params{ { "o", MakeToy(spec) } };
    const std::string wide(60, 'w');
    EXPECT_EQ("L(\n   1)", Render("{{ o|pprint }}", params));
    EXPECT_EQ((std::vector<size_t>{ 0, 0, 80, 0 }), *spec.layoutAsked);
    EXPECT_EQ("['" + wide + "',\n L(\n   1)]", Render("{{ ['" + wide + "', o]|pprint }}", params));
    EXPECT_EQ((std::vector<size_t>{ 1, 1, 80, 1 }), *spec.layoutAsked);
}

// A block set into an attribute is Jinja2's `x['v'] = ...`: the object stores the item, or refuses (0672)
TEST(PublicHostObjectTest, BlockSetStoresAnItem)
{
    ToySpec spec;
    spec.stored = std::make_shared<std::map<std::string, Value>>();
    ToySpec fixed;
    fixed.typeName = "Fixed";
    const ValuesMap params{ { "d", MakeToy(spec) }, { "o", MakeToy(fixed) } };
    EXPECT_EQ("", Render("{% set d.v %}x{{ 1 }}{% endset %}{% set d.w | length %}abc{% endset %}", params));
    ASSERT_EQ(2U, spec.stored->size());
    EXPECT_EQ("x1", spec.stored->at("v").AsString());
    EXPECT_EQ(3, spec.stored->at("w").AsInt());
    EXPECT_EQ(L"", RenderW(L"{% for i in [1, 2] %}{% set d.v %}y{{ i }}{% endset %}{% endfor %}", params));
    EXPECT_EQ("y2", ToString(spec.stored->at("v")));
    // A name of the template that holds the object
    EXPECT_EQ("", Render("{% set a = d %}{% set a.v %}z{% endset %}", params));
    EXPECT_EQ("z", spec.stored->at("v").AsString());

    const auto error = [&params](const char* source, bool immutable = false) {
        TemplateEnv env;
        env.GetSettings().immutableContainers = immutable;
        Template tpl(&env);
        EXPECT_TRUE(tpl.Load(source).has_value());
        const auto result = tpl.RenderAsString(params);
        EXPECT_FALSE(result.has_value()) << source;
        return result ? std::pair(ErrorCode::Unspecified, std::string()) : std::pair(result.error().GetCode(), result.error().ToString());
    };
    const auto refused = error("{% set o.v %}x{% endset %}");
    EXPECT_EQ(ErrorCode::TemplateRuntimeError, refused.first);
    EXPECT_NE(std::string::npos, refused.second.find("'Fixed' object does not support item assignment")) << refused.second;
    EXPECT_NE(std::string::npos, error("{% set d.bad %}x{% endset %}").second.find("bad key"));
    // Only the block form stores an item, as in Jinja2
    EXPECT_NE(std::string::npos, error("{% set d.v = 1 %}").second.find("cannot assign attribute on non-namespace object"));
    // An immutable sandbox refuses it, without asking the object
    EXPECT_EQ(ErrorCode::SecurityError, error("{% set d.v %}no{% endset %}", true).first);
    EXPECT_EQ("z", spec.stored->at("v").AsString());
}

// A method that may change its receiver (append) is the host's own attribute: the engine never
// copies the object to change the copy
TEST(PublicHostObjectTest, MutatingMethodNameCallsTheObject)
{
    ToySpec method;
    method.callable = true;
    ToySpec spec = Rich();
    spec.attrs.emplace("append", MakeToy(method));
    spec.listOrTuple = true;
    const ValuesMap params{ { "x", MakeToy(spec) } };
    EXPECT_EQ("called(1) attr-name", Render("{{ x.append(1) }} {{ x.name }}", params));
    EXPECT_EQ(L"called(1)", RenderW(L"{{ x.append(1) }}", params));
}

// A list or tuple has the operators, ordering and `%` of the engine's own (0353)
TEST(PublicHostObjectTest, ListOrTupleOperatesAsTheEnginesOwn)
{
    // Comparing two toys makes each spec's `seen` hold the other toy: a cycle the test breaks at its end
    std::vector<std::shared_ptr<ToySpec>> specs;
    auto items = [&specs](std::vector<Value> values, bool tuple) {
        auto spec = std::make_shared<ToySpec>();
        spec->listOrTuple = true;
        spec->tuple = tuple;
        spec->len = values.size();
        spec->iteration = std::move(values);
        specs.push_back(spec);
        return MakeToy(spec);
    };
    const Value one(1);
    const Value two(2);
    const ValuesMap params{ { "l", items({ one }, false) },
                            { "m", items({ two }, false) },
                            { "t", items({ one, two }, true) },
                            { "u", items({ one }, true) },
                            { "ls", Value(ValuesList{ items({ two }, true), items({ one }, true) }) } };
    EXPECT_EQ("[1, 2] [1, 3] (1, 2, 1, 2) (1, 1) True False", Render("{{ l + m }} {{ l + [3] }} {{ t * 2 }} {{ 2 * u }} {{ l < m }} {{ t < (1, 2) }}", params));
    EXPECT_EQ("[1, 2] 1 2", Render("{{ ls|sort|map('first')|list }} {{ ls|min|first }} {{ ls|max|first }}", params));
    // A list is one argument, printed with str()
    EXPECT_EQ("1 1-2 Тоу x", Render("{{ '%s' % u }} {{ '%s-%s' % t }} {{ '%s' % l }} {{ 'x' % l }}", params));
    EXPECT_EQ(L"1-2", RenderW(L"{{ '%s-%s' % t }}", params));
    EXPECT_NE(std::string::npos, Render("{{ l + u }}", params).find("can only concatenate list (not \"tuple\") to list"));
    EXPECT_NE(std::string::npos, Render("{{ l - m }}", params).find("unsupported operand type(s) for -: 'list' and 'list'"));
    for (const auto& spec : specs)
    {
        spec->seen.clear();
    }
}

// `{% include x %}` with a host sequence tries its names in turn, as for a template list (docs/tasks/0432)
TEST(PublicHostObjectTest, IncludeTriesTheNamesOfAHostSequence)
{
    TemplateEnv env;
    auto files = std::make_shared<MemoryFileSystem>();
    files->AddFile("header", "[header]");
    env.AddFilesystemHandler(std::string(), files);
    Template tpl(&env);
    ASSERT_TRUE(tpl.Load("{% include x %}").has_value());

    ToySpec spec;
    spec.iteration = std::vector<Value>{ Value("missing"), Value("header") };
    auto found = tpl.RenderAsString({ { "x", MakeToy(spec) } });
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ("[header]", found.value());

    // None found: the error lists the names tried
    spec.iteration = std::vector<Value>{ Value("missing"), Value("missing2") };
    auto missing = tpl.RenderAsString({ { "x", MakeToy(spec) } });
    ASSERT_FALSE(missing.has_value());
    EXPECT_EQ(ErrorCode::TemplateNotFound, missing.error().GetCode());
    const auto* tried = std::get_if<GenericList>(&missing.error().GetExtraParams().at(0).GetData());
    ASSERT_NE(nullptr, tried);
    EXPECT_EQ(2U, tried->GetSize().value());

    // An object that does not iterate is no template name: Python's TypeError (0458)
    auto notIterable = tpl.RenderAsString({ { "x", MakeToy() } });
    ASSERT_FALSE(notIterable.has_value());
    EXPECT_EQ(ErrorCode::TemplateRuntimeError, notIterable.error().GetCode());
    EXPECT_EQ("TypeError", notIterable.error().GetExtraParams().at(1).AsString());
}

// 0424: a container that holds itself, which a host callable keeps past the render, goes when
// the host lets go of it (LSan); while the host keeps it, it reads what the render left
TEST(PublicHostObjectTest, KeptSelfHoldingContainerGoesWithTheHostsValue)
{
    struct Row
    {
        const char* source;
        size_t size;
    };
    // clang-format off
    const Row rows[] = {
        {"{% set xs = [1] %}{% do xs.append(xs) %}{% set _ = keep(xs) %}", 2},
        {"{% set d = {'a': 1} %}{% do d.update(self=d) %}{% set _ = keep(d) %}", 2},
        {"{% set xs = [1] %}{% set d = {'l': xs} %}{% do xs.append(d) %}{% set _ = keep(xs) %}", 2},
        {"{% set xs = [1] %}{% set d = {'l': xs} %}{% do xs.append(d) %}{% set _ = keep(d) %}", 1},
        // Kept twice: the second copy keeps it after the first goes
        {"{% set xs = [1] %}{% do xs.append(xs) %}{% set _ = keep(xs) %}{% set _ = keep(xs) %}", 2},
        // A namespace that holds itself
        {"{% set ns = namespace(a=1) %}{% set ns.self = ns %}{% set _ = keep(ns) %}", 2},
    };
    // clang-format on
    for (const auto& row : rows)
    {
        SCOPED_TRACE(row.source);
        std::vector<Value> kept;
        auto keep = Probe([&kept](const UserCallableParams& params) {
            kept.push_back(params["x"]);
            return Value();
        });
        EXPECT_EQ("", Render(row.source, { { "keep", std::move(keep) } }));
        ASSERT_FALSE(kept.empty());
        const auto* list = kept.front().GetIf<GenericList>();
        const auto* map = kept.front().GetIf<GenericMap>();
        ASSERT_TRUE(list || map);
        EXPECT_EQ(row.size, list ? list->GetSize().value_or(0) : map->GetSize());
        kept.erase(kept.begin());
        if (!kept.empty())
        {
            EXPECT_TRUE(kept.front().GetIf<GenericList>() || kept.front().GetIf<GenericMap>());
            kept.clear();
        }
    }
}

// 0633: a `loop` in a cycle through its frame, which a host callable keeps past the render, goes when the host lets go
// of it (LSan), on another thread too; while the host keeps it, it reads what the loop left
TEST(PublicHostObjectTest, KeptLoopInACycleGoesWithTheHostsValue)
{
    struct Row
    {
        const char* source;
        const char* output;
        // How many copies the host kept, each of the one loop, which reads as the loop ended: index 2 of 2
        size_t copies;
    };
    // clang-format off
    const Row rows[] = {
        {"{% for x in [[1], [2]] %}{% set _ = keep(loop) %}{{ loop.changed(loop) }}{% endfor %}", "TrueFalse", 2},
        {"{% set l = [1] %}{% for x in l %}{% set _ = keep(loop) %}{% if loop.first %}{% do l.append(loop) %}{% endif %}{% endfor %}", "", 2},
        // Kept once, the cycle through loop.changed
        {"{% for x in [[1], [2]] %}{% if loop.last %}{% set _ = keep(loop) %}{% endif %}{{ loop.changed(loop) }}{% endfor %}", "TrueFalse", 1},
        // No cycle: the frame goes with the host's copy as before
        {"{% for x in [1, 2] %}{% set _ = keep(loop) %}{% endfor %}", "", 2},
    };
    // clang-format on
    for (const bool otherThread : { false, true })
    {
        for (const auto& row : rows)
        {
            SCOPED_TRACE(row.source);
            SCOPED_TRACE(otherThread);
            std::vector<Value> kept;
            auto keep = Probe([&kept](const UserCallableParams& params) {
                kept.push_back(params["x"]);
                return Value();
            });
            EXPECT_EQ(row.output, Render(row.source, { { "keep", std::move(keep) } }));
            ASSERT_EQ(row.copies, kept.size());
            for (const auto& copy : kept)
            {
                const auto* map = copy.GetIf<GenericMap>();
                ASSERT_TRUE(map);
                const auto index = map->GetValueByName("index");
                const auto length = map->GetValueByName("length");
                ASSERT_TRUE(index.GetIf<int64_t>() && length.GetIf<int64_t>());
                EXPECT_EQ(2, *index.GetIf<int64_t>());
                EXPECT_EQ(2, *length.GetIf<int64_t>());
            }
            if (otherThread)
            {
                std::thread([taken = std::move(kept)]() mutable { taken.clear(); }).join();
            }
            kept.clear();
        }
    }
}

// The host hands a container it kept back to a template, and the render's own walk frees the
// host's copy: that copy's walk runs after the render's on the same thread rather than waiting
// for it, which hung (docs/tasks/0424)
TEST(PublicHostObjectTest, KeptContainerHandedBackGoesInsideTheRendersWalk)
{
    // clang-format off
    const char* const sources[] = {
        "{% set b = [{}] %}{% set _ = keep(b) %}{% set d = {} %}{% set _ = d.update(h=take()) %}",
        "{% set b = [{}] %}{% set _ = keep(b) %}{% set d = {} %}{% set _ = d.update(h=take(), self=d) %}",
        "{% set b = [[1]] %}{% do b.append(b) %}{% set _ = keep(b) %}{% set d = {} %}{% set _ = d.update(h=take(), self=d) %}",
    };
    // clang-format on
    for (const auto* source : sources)
    {
        SCOPED_TRACE(source);
        std::vector<Value> kept;
        auto keep = Probe([&kept](const UserCallableParams& params) {
            kept.push_back(params["x"]);
            return Value();
        });
        auto take = Probe([&kept](const UserCallableParams&) {
            Value value = std::move(kept.front());
            kept.erase(kept.begin());
            return value;
        });
        EXPECT_EQ("", Render(source, { { "keep", std::move(keep) }, { "take", std::move(take) } }));
        EXPECT_TRUE(kept.empty());
    }
    // Kept by another render, handed to this one
    std::vector<Value> kept;
    auto keep = Probe([&kept](const UserCallableParams& params) {
        kept.push_back(params["x"]);
        return Value();
    });
    auto take = Probe([&kept](const UserCallableParams&) {
        Value value = std::move(kept.front());
        kept.erase(kept.begin());
        return value;
    });
    EXPECT_EQ("", Render("{% set a = [{}] %}{% set _ = keep(a) %}", { { "keep", keep } }));
    EXPECT_EQ("", Render("{% set b = [1] %}{% set _ = keep(b) %}{% set d = {} %}{% set _ = d.update(h=take(), self=d) %}", { { "keep", keep }, { "take", take } }));
    EXPECT_EQ(1u, kept.size());
}

// HostResult::Set of an integer type wider than int64 writes the value a Value of it holds: a big int above INT64_MAX,
// not a wrapped negative one (docs/tasks/0249)
namespace
{
class WideInts final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "WideInts"; }
    [[nodiscard]] std::string Str() const override { return "<WideInts>"; }
    [[nodiscard]] std::string Repr() const override { return "<WideInts>"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool GetAttrTo(std::string_view name, HostResult& out) const override
    {
        if (name == "u64max")
        {
            out.Set(std::numeric_limits<uint64_t>::max());
        }
        else if (name == "u64small")
        {
            out.Set(uint64_t{ 42 });
        }
        else if (name == "u32max")
        {
            out.Set(std::numeric_limits<uint32_t>::max());
        }
        else if (name == "i8min")
        {
            out.Set(std::numeric_limits<int8_t>::min());
        }
        else
        {
            return false;
        }
        return true;
    }
};
} // namespace

TEST(PublicHostObjectTest, FastReadOfWideUnsignedIsNotWrapped)
{
    const ValuesMap params{ { "w", MakeHostValue<WideInts>() } };
    EXPECT_EQ("18446744073709551615 True 42 4294967295 -128", Render("{{ w.u64max }} {{ w.u64max > 0 }} {{ w.u64small }} {{ w.u32max }} {{ w.i8min }}", params));
}

TEST(PublicHostObjectTest, DictViewsAndSetsOfTheEngineAreNamedToTheHost)
{
    // IListItemAccessor::GetViewClass: the Python type of the engine's own views, which a host may give its own type (0545)
    std::string seen;
    const ValuesMap params{ { "probe", Probe([&seen](const UserCallableParams& p) {
                                  const Value x = p["x"];
                                  const auto* list = x.GetIf<GenericList>();
                                  const char* viewClass = list ? list->GetViewClass() : nullptr;
                                  seen += (viewClass ? viewClass : "-") + std::string(";");
                                  return Value();
                              }) } };
    Render("{% set d = {'a': 1} %}{{ probe(d.keys()) }}{{ probe(d.values()) }}{{ probe(d.items()) }}{{ probe(d.keys() - []) }}{{ probe([1]) }}{{ probe((1, 2)) }}", params);
    EXPECT_EQ("dict_keys;dict_values;dict_items;set;-;-;", seen);
}

// A host's dict_keys is a set view for the engine (host::AsSetView): `-` reads its keys; a host dict on the right of
// an engine view's `-` is read as its keys, as Python reads it (0545)
TEST(PublicHostObjectTest, HostDictKeysAndHostDictsTakeThePartOfASetInSetOperations)
{
    ToySpec keys;
    keys.typeName = "dict_keys";
    keys.iteration = std::vector<Value>{ Value("a"), Value("b") };
    keys.indexable = true;
    ToySpec dict;
    dict.mapping = true;
    dict.iteration = std::vector<Value>{ Value("a") };
    dict.indexable = true;
    dict.items = { { "a", Value(1) } };
    const ValuesMap params{ { "k", MakeToy(keys) }, { "d", MakeToy(dict) } };
    EXPECT_EQ("['b']", Render("{{ (k - ['a'])|list }}", params));
    EXPECT_EQ("['c']", Render("{{ ({'a': 1, 'c': 2}.keys() - d)|list }}", params));
    EXPECT_EQ("['c']", Render("{{ ({'a': 1, 'c': 2}.keys() - k)|list }}", params));
    EXPECT_EQ("['b']", Render("{{ (k - d)|list }}", params));
}

namespace
{
// A view into the text `value` holds, past its first character
std::optional<Value> TailView(const Value& value)
{
    if (std::string_view text; value.AsString(text) && !text.empty())
    {
        return Value(text.substr(1));
    }
    if (std::wstring_view text; value.AsWString(text) && !text.empty())
    {
        return Value(text.substr(1));
    }
    return std::nullopt;
}

// Answers every operation with a view into its argument, a temporary of the call (docs/tasks/0665): attributes "attr..."
// at the top level, items alone, in a list ("list...") or in a map in a list ("map...")
class ViewAnswering final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "ViewAnswering"; }
    [[nodiscard]] std::string Str() const override { return "V"; }
    [[nodiscard]] std::string Repr() const override { return "V()"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        return name.substr(0, 4) == "attr" ? std::optional<Value>(Value(name.substr(1))) : std::nullopt;
    }
    [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override
    {
        auto tail = TailView(key);
        if (!tail)
        {
            return std::nullopt;
        }
        std::string_view text;
        if (key.AsString(text) && text.substr(0, 4) == "attr")
        {
            return std::nullopt;
        }
        if (text.substr(0, 4) == "list")
        {
            return Value(ValuesList{ *tail, 1 });
        }
        if (text.substr(0, 3) == "map")
        {
            return Value(ValuesList{ ValuesMap{ { "tail", *tail } } });
        }
        return tail;
    }
    [[nodiscard]] std::optional<Value> GetSlice(const Value& start, const Value& stop, const Value& step) const override
    {
        auto tail = TailView(start);
        tail = tail ? tail : TailView(stop);
        return tail ? tail : TailView(step);
    }
    [[nodiscard]] std::optional<Value> Operate(HostOperator /*op*/, const Value& other, HostOperandSide /*side*/) const override { return TailView(other); }
};

// A map whose items are views into the name asked for, through the 2.0 lookup or the 1.x one
class NameViewMap final : public IMapItemAccessor
{
public:
    [[nodiscard]] size_t GetSize() const override { return m_keys.size(); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return m_keys; }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override
    {
        if (name.substr(0, 4) == "list")
        {
            return Value(ValuesList{ Value(name.substr(1)), ValuesList{ Value(name.substr(2)) } });
        }
        return Value(name.substr(1));
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    std::vector<std::string> m_keys{ "short", "n" + std::string(40, 'k') };
};

class OldNameViewMap final : public IMapItemAccessor
{
public:
    [[nodiscard]] size_t GetSize() const override { return 1; }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "n" + std::string(40, 'k') }; }
    [[nodiscard]] bool HasValue(const std::string& /*name*/) const override { return true; }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override { return Value(std::string_view(name).substr(1)); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }
};
} // namespace

namespace
{
// Host data that owns its texts and lends views into them, as a callable makes it anew at each call: only what the
// template keeps of it keeps the texts (docs/tasks/0670)
struct OwnTexts
{
    std::string name = std::string(40, 'n');
    std::wstring wide = std::wstring(40, L'w');
    std::string brief = "brief";

    [[nodiscard]] Value Get(std::string_view key) const;
};

class NestedTexts final : public IMapItemAccessor
{
public:
    // Reads its parent, as a reflected field does
    explicit NestedTexts(const OwnTexts* texts)
        : m_texts(texts)
    {
    }
    [[nodiscard]] size_t GetSize() const override { return 1; }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "n" }; }
    [[nodiscard]] std::optional<Value> Find(std::string_view /*name*/) const override { return Value(std::string_view(m_texts->name)); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    const OwnTexts* m_texts;
};

Value OwnTexts::Get(std::string_view key) const
{
    if (key == "w")
    {
        return Value(std::wstring_view(wide));
    }
    if (key == "short")
    {
        return Value(std::string_view(brief));
    }
    if (key == "map")
    {
        return Value(GenericMap(std::make_shared<const NestedTexts>(this)));
    }
    if (key == "list")
    {
        return Value(ValuesList{ Value(std::string_view(name)), ValuesMap{ { "n", Value(std::wstring_view(wide)) } }, Value(GenericMap(std::make_shared<const NestedTexts>(this))) });
    }
    return Value(std::string_view(name));
}

class OwnTextMap final : public IMapItemAccessor
{
public:
    [[nodiscard]] size_t GetSize() const override { return GetKeys().size(); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "n", "short", "w" }; }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override { return m_texts.Get(name); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    OwnTexts m_texts;
};

class OwnTextList final : public IListItemAccessor
    , public IIndexBasedAccessor
{
public:
    [[nodiscard]] std::optional<size_t> GetSize() const override { return 2U; }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<ListEnumeratorPtr> CreateEnumerator() const override
    {
        class Enumerator final : public IListEnumerator
        {
        public:
            explicit Enumerator(const OwnTextList* list)
                : m_list(list)
            {
            }
            void Reset() override { m_next = 0; }
            bool MoveNext() override { return ++m_next <= 2; }
            [[nodiscard]] Value GetCurrent() const override { return m_list->GetItemByIndex(m_next - 1); }
            [[nodiscard]] ListEnumeratorPtr Clone() const override { return ListEnumeratorPtr(types::in_place_type_t<Enumerator>{}, *this); }
            ListEnumeratorPtr Move() override { return Clone(); }
            [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

        private:
            const OwnTextList* m_list;
            int64_t m_next = 0;
        };
        return ListEnumeratorPtr(types::in_place_type_t<Enumerator>{}, this);
    }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override { return m_texts.Get(idx == 0 ? "n" : "w"); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    OwnTexts m_texts;
};
} // namespace

TEST(PublicHostObjectTest, ATextReadFromAContainerACallableMadeOutlivesIt)
{
    const ValuesMap params{ { "make", UserCallable([](const UserCallableParams&) { return Value(GenericMap(std::make_shared<const OwnTextMap>())); }, {}) },
                            { "items", UserCallable([](const UserCallableParams&) { return Value(GenericList(std::make_shared<const OwnTextList>())); }, {}) } };
    const std::string n(40, 'n');
    const std::string w(40, 'w');
    ExpectBoth("['" + n + "']", "{{ [make()]|map(attribute='n')|list }}", params);
    ExpectBoth("['" + w + "']", "{{ [make()]|map(attribute='w')|list }}", params);
    ExpectBoth("['brief']", "{{ [make()]|map(attribute='short')|list }}", params);
    ExpectBoth("['" + n + "']", "{{ [make()]|map(attribute='map.n')|list }}", params);
    ExpectBoth("['" + n + "', '" + w + "']", "{{ [items()]|map('list')|sum(start=[]) }}", params);
    ExpectBoth("['" + n + "']", "{{ [items()]|map(attribute=0)|list }}", params);
    ExpectBoth(n + "|" + w, "{{ items()|first }}|{{ items()|last }}", params);
    // Kept by a set, a namespace and a loop variable; `+` and the string filters read it as any text
    ExpectBoth(n + "|" + n + "!|" + std::string(40, 'N'), "{% set v = make().n %}{% set ns = namespace(v=v) %}{{ ns.v }}|{{ v + '!' }}|{{ v|upper }}", params);
    ExpectBoth(n + "|" + w + "|", "{% set ns = namespace(v=[]) %}{% for t in items() %}{% set ns.v = ns.v + [t] %}{% endfor %}{% for t in ns.v %}{{ t }}|{% endfor %}", params);
    // A copy of the container that the template changes, and the entries of a map
    ExpectBoth(n + "|" + w, "{% set l = items() %}{% set _ = l.append(1) %}{{ l[0] }}|{{ l[1] }}", params);
    ExpectBoth(n + ",brief," + w, "{{ make()|dictsort|map(attribute=1)|join(',') }}", params);
    // In a list the accessor builds: views and nested data
    ExpectBoth("['" + n + "', '" + w + "', '" + n + "']", "{% set l = [make()]|map(attribute='list')|first %}{{ [l[0], l[1].n, l[2].n] }}", params);
}

namespace
{
// A node that makes the next one at each read, alone or in a list
class ChainNode final : public IMapItemAccessor
{
public:
    [[nodiscard]] size_t GetSize() const override { return 2; }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "next", "children" }; }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override
    {
        const Value next = GenericMap(std::make_shared<const ChainNode>());
        return name == "next" ? next : Value(ValuesList{ next });
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }
};
} // namespace

// Each node keeps the one it was read from, so letting go of the last frees them all: not a level of the stack each
TEST(PublicHostObjectTest, ALongWalkOfNestedHostDataIsFreedWithoutDeepRecursion)
{
    const ValuesMap params{ { "head", GenericMap(std::make_shared<const ChainNode>()) } };
    // The first is long enough for a Release build's small frames
    for (const char* source : { "{% set ns = namespace(n=head) %}{% for i in range(200000) %}{% set ns.n = ns.n.next %}{% endfor %}done",
                                "{% set ns = namespace(n=head) %}{% for i in range(20000) %}{% set ns.n = ns.n.children[0] %}{% endfor %}done" })
    {
        EXPECT_EQ("done", Render(source, params)) << source;
    }
}

// A long text of the host's own data is lent, not copied, so the sequence limit does not see it (docs/tasks/0670)
TEST(PublicHostObjectTest, ALongTextOfNestedHostDataStaysBorrowed)
{
    TemplateEnv env;
    env.GetSettings().limits.maxSequenceSize = 16;
    const ValuesMap params{ { "l", ValuesList{ Value(GenericMap(std::make_shared<const OwnTextMap>())) } } };
    Template tpl(&env);
    ASSERT_TRUE(tpl.Load("{{ l[0].n }}{% for t in l|map(attribute='n') %}{{ t }}{% endfor %}{{ l[0].map.n }}").has_value());
    const auto result = tpl.RenderAsString(params);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ(std::string(120, 'n'), result.value());
}

// The arguments are longer than any small-string buffer, so that ASan sees a read of a freed one
TEST(PublicHostObjectTest, AViewIntoAnArgumentOutlivesTheCall)
{
    const std::string s(20, 'a');
    const ValuesMap params{ { "v", MakeHostValue<ViewAnswering>() }, { "s", s } };
    const std::string tail(39, 'a');
    ExpectBoth(tail + "|" + tail + "|" + tail, "{{ v + (s ~ s) }}|{{ (s ~ s) + v }}|{% set r = v * (s ~ s) %}{{ r }}", params);
    ExpectBoth(tail + "|" + std::string(39, 'k'), "{{ v[s ~ s] }}|{% set r = v['k' * 40] %}{{ r }}", params);
    ExpectBoth("['ist" + s + s + "', 1]|ap" + s + s, "{% set r = v['list' ~ s ~ s] %}{{ r }}|{{ v['map' ~ s ~ s][0].tail }}", params);
    ExpectBoth(tail + "|" + tail + "|" + tail, "{{ v[(s ~ s):] }}|{{ v[:(s ~ s)] }}|{% set r = v[::(s ~ s)] %}{{ r }}", params);
    ExpectBoth("ttr" + s + s + "|ttr" + s + s, "{{ v['attr' ~ s ~ s] }}|{% set r = v|attr('attr' ~ s ~ s) %}{{ r }}", params);

    // The object read from C++
    const Value object = MakeHostValue<ViewAnswering>();
    const auto* map = object.GetIf<GenericMap>();
    ASSERT_NE(nullptr, map);
    const std::string key(40, 'k');
    EXPECT_EQ(Value(std::string(39, 'k')).AsString(), map->Find(key).value().ToString());
}

// The items read from C++: a short key, held in the string object itself, moves into the result with its value
TEST(PublicHostObjectTest, AViewIntoAKeyOutlivesGetItems)
{
    class Keys final : public IHostObject
    {
    public:
        [[nodiscard]] const char* TypeName() const override { return "Keys"; }
        [[nodiscard]] std::string Str() const override { return "K"; }
        [[nodiscard]] std::string Repr() const override { return "K()"; }
        [[nodiscard]] std::optional<Value> GetAttr(std::string_view /*name*/) const override { return std::nullopt; }
        [[nodiscard]] std::optional<Value> GetItem(const Value& key) const override { return TailView(key); }
        [[nodiscard]] bool IsMapping() const override { return true; }
        [[nodiscard]] std::optional<GenericList> Iterate() const override
        {
            return MakeList({ Value(std::string("ab")), Value(std::wstring(L"ab")), Value(std::string(40, 'b')) }, true);
        }
    };
    const Value object = MakeHostValue<Keys>();
    const auto items = object.GetIf<GenericMap>()->GetItems();
    ASSERT_EQ(3U, items.size());
    EXPECT_EQ("b", items[0].second.ToString());
    EXPECT_EQ("b", items[1].second.ToString());
    EXPECT_EQ(std::string(39, 'b'), items[2].second.ToString());
}

TEST(PublicHostObjectTest, AMapsViewIntoTheNameOutlivesTheRead)
{
    const std::string s(20, 'a');
    const std::string printed = std::string(40, 'a') + "|" + std::string(40, 'a');
    for (const auto& accessor : { std::shared_ptr<const IMapItemAccessor>(std::make_shared<const NameViewMap>()), std::shared_ptr<const IMapItemAccessor>(std::make_shared<const OldNameViewMap>()) })
    {
        const ValuesMap params{ { "m", GenericMap(accessor) }, { "s", s } };
        ExpectBoth(printed, "{{ m['n' ~ s ~ s] }}|{% set r = m['n' ~ s ~ s] %}{{ r }}", params);
        ExpectBoth(std::string(40, 'k'), "{% for k, v in m|dictsort if k|length > 9 %}{{ v }}{% endfor %}", params);
        // The default GetItems, whose keys move
        for (const auto& [key, value] : GenericMap(accessor).GetItems())
        {
            EXPECT_EQ(key.AsString().substr(1), value.ToString());
        }
    }
    const ValuesMap params{ { "m", GenericMap(std::make_shared<const NameViewMap>()) }, { "s", s } };
    ExpectBoth("ist" + s + s + "|st" + s + s, "{% set r = m['list' ~ s ~ s] %}{{ r[0] }}|{{ r[1][0] }}", params);

    // The params themselves: their names move when the render takes them
    Template tpl;
    ASSERT_TRUE(tpl.Load("{{ short }}|{{ n" + std::string(40, 'k') + " }}").has_value());
    EXPECT_EQ("hort|" + std::string(40, 'k'), tpl.RenderAsString(GenericMap(std::make_shared<const NameViewMap>())).value());
}

// The copy of a returned view is the engine's allocation: Settings::Limits::maxSequenceSize bounds it (docs/tasks/0661)
TEST(PublicHostObjectTest, TheCopyOfAReturnedViewRespectsTheSequenceLimit)
{
    TemplateEnv env;
    env.GetSettings().limits.maxSequenceSize = 16;
    const ValuesMap params{ { "v", MakeHostValue<ViewAnswering>() }, { "s", std::string(40, 'a') }, { "l", "list" + std::string(40, 'a') }, { "m", GenericMap(std::make_shared<const NameViewMap>()) } };
    for (const char* source : { "{{ v + s }}", "{{ v[s] }}", "{% set r = v[l] %}", "{{ m[s] }}", "{% set r = m[l] %}" })
    {
        SCOPED_TRACE(source);
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load(source).has_value());
        const auto result = tpl.RenderAsString(params);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode()) << result.error().ToString();
    }
}

// A lent macro may keep an argument past the host's call, whose buffer it viewed
TEST(PublicHostObjectTest, ALentMacroKeepsATextTheHostLentAsAView)
{
    const ValuesMap params{ { "call", Probe([](const UserCallableParams& p) {
                                  const Value macro = p["x"];
                                  const auto* fn = macro.GetIf<UserCallable>();
                                  const std::string text(40, 'h');
                                  UserCallableParams args;
                                  args.extraPosArgs = ValuesList{ Value(std::string_view(text)), ValuesList{ Value(std::string_view(text).substr(1)) } };
                                  return fn->callable(args);
                              }) } };
    ExpectBoth(std::string(40, 'h') + "|" + std::string(39, 'h'), "{% set ns = namespace() %}{% macro keep(a, b) %}{% set ns.a = a %}{% set ns.b = b %}{% endmacro %}{{ call(keep) }}{{ ns.a }}|{{ ns.b[0] }}", params);
}

// A tuple the host builds (GenericList::IsTuple) is a tuple in the template, returned, passed on, or nested (0421)
TEST(PublicHostObjectTest, AHostBuiltTupleStaysATuple)
{
    const ValuesMap params{
        { "two", Probe([](const UserCallableParams&) { return Value(MakeTuple({ Value(1), Value(2) })); }) },
        { "one", Probe([](const UserCallableParams&) { return Value(MakeTuple({ Value(1) })); }) },
        { "nested", Probe([](const UserCallableParams&) { return Value(ValuesList{ Value(MakeTuple({ Value(1), Value(2) })), Value(MakeList({ Value(3) })) }); }) },
        { "tup", MakeTuple({ Value(1), Value(2) }) },
        { "lst", MakeList({ Value(1), Value(2) }) },
    };
    ExpectBoth("(1, 2)", "{{ two() }}", params);
    ExpectBoth("(1,)", "{{ one() }}", params);
    ExpectBoth("[(1, 2), [3]]", "{{ nested() }}", params);
    ExpectBoth("(1, 2)|[1, 2]", "{{ tup }}|{{ lst }}", params);
    ExpectBoth("tuple|list", "{{ tup.__class__.__name__ }}|{{ lst.__class__.__name__ }}", params);
}

namespace
{
// A sequence of rows, each the values it holds, that takes a row of two apart itself (IHostObject::PairAtTo)
class RowSequence final : public IHostObject
{
public:
    struct Reads
    {
        int items = 0;
        int pairs = 0;
    };

    RowSequence(std::vector<ValuesList> rows, Reads& reads, bool writesSecond = true)
        : m_rows(std::move(rows))
        , m_reads(&reads)
        , m_writesSecond(writesSecond)
    {
    }

    [[nodiscard]] const char* TypeName() const override { return "Rows"; }
    [[nodiscard]] std::string Str() const override { return "rows"; }
    [[nodiscard]] std::string Repr() const override { return "<Rows>"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        if (name != "pop")
        {
            return std::nullopt;
        }
        return Value(MakeCallable([this]() {
            m_rows.pop_back();
            return std::string();
        }));
    }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] bool IsSequence() const override { return true; }
    [[nodiscard]] std::optional<size_t> Len() const override { return m_rows.size(); }
    [[nodiscard]] bool ItemAtTo(size_t index, HostResult& out) const override
    {
        ++m_reads->items;
        if (index >= m_rows.size())
        {
            return false;
        }
        out.Set(Value(m_rows[index]));
        return true;
    }
    [[nodiscard]] bool PairAtTo(size_t index, HostResult& first, HostResult& second) const override
    {
        if (index >= m_rows.size() || m_rows[index].size() != 2)
        {
            return false;
        }
        ++m_reads->pairs;
        first.Set(m_rows[index][0]);
        if (m_writesSecond)
        {
            second.Set(m_rows[index][1]);
        }
        return true;
    }

private:
    mutable std::vector<ValuesList> m_rows;
    Reads* m_reads;
    bool m_writesSecond;
};
} // namespace

TEST(PublicHostObjectTest, ALoopOverTwoNamesReadsAPairInPlace)
{
    const std::vector<ValuesList> rows{ { Value("a"), Value(1) }, { Value("b"), Value(ValuesList{ Value(2) }) } };
    RowSequence::Reads reads;
    const ValuesMap params{ { "rows", MakeHostValue<RowSequence>(rows, reads) } };
    EXPECT_EQ("a=1;b=[2];", Render("{% for k, v in rows %}{{ k }}={{ v }};{% endfor %}", params));
    EXPECT_EQ(2, reads.pairs);
    EXPECT_EQ(0, reads.items);
    EXPECT_EQ(L"a=1;b=[2];", RenderW(L"{% for k, v in rows %}{{ k }}={{ v }};{% endfor %}", params));
    // A pair the template can see, or that a filter unpacks, is read as an item
    reads = {};
    ExpectBoth("a1True;b[2]True;|a;|['a', 1]['b', [2]]",
               "{% for k, v in rows %}{{ k }}{{ v }}{{ loop.length == 2 }};{% endfor %}|{% for k, v in rows if v == 1 %}{{ k }};{% endfor %}|{% for p in rows %}{{ p }}{% endfor %}", params);
    EXPECT_EQ(0, reads.pairs);
    // The loop is entered again, over another list, and over the same one inside itself
    ExpectBoth("ab;ab;|aabbab", "{% for i in 'xy' %}{% for k, v in rows %}{{ k }}{% endfor %};{% endfor %}|{% for k, v in rows %}{{ k }}{% for k, v in rows %}{{ k }}{% endfor %}{{ k if false }}{% endfor %}", params);
}

TEST(PublicHostObjectTest, ALoopOverTwoNamesUnpacksAnItemThatIsNoPairInPlace)
{
    RowSequence::Reads reads;
    // What PairAtTo does not write is None
    EXPECT_EQ("aNone", Render("{% for k, v in rows %}{{ k }}{{ v }}{% endfor %}", { { "rows", MakeHostValue<RowSequence>(std::vector<ValuesList>{ { Value("a"), Value(1) } }, reads, false) } }));
    // A row of three fails where Jinja2 fails, after the pairs before it
    const ValuesMap uneven{ { "rows", MakeHostValue<RowSequence>(std::vector<ValuesList>{ { Value("a"), Value(1) }, { Value("b"), Value(2), Value(3) } }, reads) } };
    EXPECT_NE(std::string::npos, Render("{% for k, v in rows %}{{ k }}{% endfor %}", uneven).find("too many values to unpack"));
    // A list the body shortens ends where Python's iterator does
    const ValuesMap shrinking{ { "rows", MakeHostValue<RowSequence>(std::vector<ValuesList>{ { Value("a"), Value(1) }, { Value("b"), Value(2) }, { Value("c"), Value(3) } }, reads) } };
    EXPECT_EQ("ab", Render("{% for k, v in rows %}{{ k }}{% if v == 1 %}{{ rows.pop() }}{% endif %}{% endfor %}", shrinking));
}
