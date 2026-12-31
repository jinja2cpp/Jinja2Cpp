#include "gtest/gtest.h"
#include "test_tools.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/generic_list_iterator.h> // IWYU pragma: keep (GenericList::iterator is only declared in generic_list.h)
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/value.h>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace jinja2;

namespace
{
// A reflected struct with fields named like dict methods (docs/tasks/0370)
struct ShadowingStruct
{
    std::string items = "field";
    std::string name = "bob";
};
} // namespace

namespace jinja2
{
template<>
struct TypeReflection<ShadowingStruct> : TypeReflected<ShadowingStruct>
{
    static auto& GetAccessors()
    {
        static std::unordered_map<std::string, FieldAccessor> accessors = {
            { "items", [](const ShadowingStruct& obj) { return Reflect(obj.items); } },
            { "name", [](const ShadowingStruct& obj) { return Reflect(obj.name); } },
        };
        return accessors;
    }
};
} // namespace jinja2

using ExpressionsMultiStrTest = BasicTemplateRenderer;

// clang-format off
MULTISTR_TEST(ExpressionsMultiStrTest, BinaryMathOperations,
R"(
{{ 1 + 10 }}
{{ 1 - 10}}
{{ 0.1 + 1 }}
{{ 0.1 - 10.5 }}
{{ 1 * 10 }}
{{ 7 / 3}}
{{ 7 // 3 }}
{{ 7 % intValue }}
{{ 11 % 7 }}
{{ 3 ** 4 }}
{{ 10 ** -2 }}
{{ 10/10 + 2*5 }}
{{ 10 - 2 - 4 }}
{{ 200 / 2 / 2 }}
{{ ([1, 2] + [3, 4]) | pprint }}
{{ 'Hello' + " " + 'World ' + stringValue }}
{{ 'Hello' + " " + 'World ' + wstringValue }}
{{ stringValue + ' ' + wstringValue }}
{{ wstringValue + ' ' + stringValue }}
{{ wstringValue + ' ' + wstringValue }}
{{ stringValue + ' ' + stringValue }}
{{ 'Hello' ~ " " ~ 123 ~ ' ' ~ 1.234 ~ " " ~ true ~ " " ~ intValue ~ " " ~ false ~ ' ' ~ 'World ' ~ stringValue  ~ ' ' ~ wstringValue}}
{{ 'abc' * 0 }}
{{ 'abc' * 1 }}
{{ '123' * intValue }}
{{ ([1, 2, 3] * intValue) | pprint }}
{{ stringValue * intValue }}
{{ wstringValue * intValue }}
)",
//-----------
R"(
11
-9
1.1
-10.4
10
2.3333333333333335
2
1
4
81
0.01
11.0
4
50.0
[1, 2, 3, 4]
Hello World rain
Hello World rain
rain rain
rain rain
rain rain
rain rain
Hello 123 1.234 True 3 False World rain rain

abc
123123123
[1, 2, 3, 1, 2, 3, 1, 2, 3]
rainrainrain
rainrainrain)")
{
    params = {
        {"intValue", 3},
        {"doubleValue", 12.123F},
        {"stringValue", "rain"},
        {"wstringValue", std::wstring(L"rain")},
        {"boolFalseValue", false},
        {"boolTrueValue", true},
    };
}
// clang-format on

// Number operands take a fast path past the generic operator code (docs/tasks/0088)
// clang-format off
MULTISTR_TEST(ExpressionsMultiStrTest, NumberOperations,
R"({{ -7 // 2 }} {{ -7 % 3 }} {{ 7 % -3 }} {{ 7.5 // 2 }} {{ 2 ** -1 }} {{ true + 1 }} {{ 1 == 1.0 }} {{ 2 < 2.5 }} {{ true == 1 }} {{ 1 < 2 < 3.0 }} {{ 3 > 2 > 2 }} {{ false - 1.5 }} {{ 7 / 2 }} {{ 1 != true }} {{ intValue * 2 }})",
//-----------
R"(-4 2 -2 3.0 0.5 2 True True True True False -1.5 3.5 False 6)")
{
    params = {{"intValue", 3}};
}
// clang-format on

// clang-format off
MULTISTR_TEST(ExpressionsMultiStrTest, IfExpression,
R"(
{{ intValue if intValue is eq(3) }}
{{ stringValue if intValue < 3 else doubleValue }}
{{ wstringValue if intValue == 3 else doubleValue }}
)",
//-----------
R"(
3
12.123
rain)")
{
    params = {
        {"intValue", 3},
        {"doubleValue", 12.123F},
        {"stringValue", "rain"},
        {"wstringValue", std::wstring(L"rain")},
        {"boolFalseValue", false},
        {"boolTrueValue", true},
    };
}
// clang-format on

// A `~` run is one node as Jinja2's Concat; its precedence is unchanged: tighter than `+`,
// looser than `*`, the filter and comparisons (each row compared with Python Jinja2 3.1.6)
// clang-format off
MULTISTR_TEST(ExpressionsMultiStrTest, ConcatChains,
R"({{ 'a' + 'b' ~ 3 * 2 }}|{{ a ~ b == 'AB' }}|{{ x ~ s | upper }}|{{ not a ~ b }}|{{ 'a' ~ 'b' if c else 'd' }}|{{ 'a' ~ 'b' if nope else 'd' }}|{{ 1 ~ none ~ [1] }}|{{ (a ~ b) ~ (b ~ a) ~ x }}|{{ 1.5 ~ true ~ (1, 2) ~ {'k': 1} }}|{{ s ~ 1 * 2 ~ x }}|{{ a ~ b ~ nope ~ a }})",
//-----------
R"(ab6|True|3HELLO|False|ab|d|1None[1]|ABBA3|1.5True(1, 2){'k': 1}|Hello23|ABA)")
{
    params = {{"a", "A"}, {"b", "B"}, {"c", true}, {"x", 3}, {"s", "Hello"}};
}
// clang-format on

// Names, call arguments, comparison chains and scalar literals live in the template's tree,
// and the literal `in` lists and `%` formats are prepared at Load (0118 P5b). Names longer
// than the short-string buffer check that nothing reads a copy that is gone
// clang-format off
MULTISTR_TEST(ExpressionsMultiStrTest, OperandsKeptInTheTree,
R"({{ a_long_variable_name_x }} {{ 1 }}{{ 2.5 }}{{ true }}{{ false }}{{ none }} {{ a_long_variable_name_x == 7 }}{{ 7 == a_long_variable_name_x }} {{ 1 + 2 * 3 }} {{ a_long_variable_name_x in [1, 2.5, none, true, 7] }}{{ 'a_long_string_literal_xyz' in [1, 'a_long_string_literal_xyz'] }}{{ a_long_variable_name_x not in [1, 2] }} {{ '%s-%d' % (a_long_variable_name_x, 3) }} {{ 3.5 | round }} {{ none | default('d') }} {{ 1 < a_long_variable_name_x < 10 }}{{ 1 < a_long_variable_name_x <= 5 != 0 }} {{ dict(a_long_keyword_name=1, b=2) | dictsort }} {{ range(3) | list }} {% for i in range(3) %}{{ loop.cycle('a_long_cycle_item_one', 'b') }}{% endfor %} {{ self is defined }})",
//-----------
R"(7 12.5TrueFalseNone TrueTrue 7 TrueTrueTrue 7-3 4.0 None TrueFalse [('a_long_keyword_name', 1), ('b', 2)] [0, 1, 2] a_long_cycle_item_oneba_long_cycle_item_one True)")
{
    params = {{"a_long_variable_name_x", 7}};
}
// clang-format on

MULTISTR_TEST(ExpressionsMultiStrTest, EmptyDict,
              R"(
{% set d = {} %}
{{ d.asdf|default(42) }}
)",
              //-----------
              R"(

42)")
{
}

TEST(ExpressionTest, DoStatement)
{
    std::string source = R"(
{{ data.strValue }}{% do setData('Inner Value') %}
{{ data.strValue }}
)";

    TemplateEnv env;
    env.GetSettings().extensions.doStatement = true;

    TestInnerStruct innerStruct;
    innerStruct.strValue = "Outer Value";

    ValuesMap params = {
        {"data", Reflect(&innerStruct)},
        {"setData", MakeCallable(
            [&innerStruct](const std::string& val) -> Value {
                innerStruct.strValue = val;
                return "String not to be shown";
            },
            ArgInfo{"val"})
            },
    };

    Template tpl(&env);

    ASSERT_TRUE(tpl.Load(source));
    std::string result = tpl.RenderAsString(params).value();
    std::cout << result << std::endl;
    std::string expectedResult = R"(
Outer Value
Inner Value)";

    EXPECT_STREQ(expectedResult.c_str(), result.c_str());
}

TEST(ExpressionTest, MutatingMethodsKeepCallerData)
{
    // l.append() changes the list for the rest of the render, never the caller's ValuesMap
    std::string source = R"({% do l.append(4) %}{% do d.update({'c': 3}) %}{% do n.k.append(2) %}{{ l }}|{{ d|length }}|{{ n.k }})";

    TemplateEnv env;
    env.GetSettings().extensions.doStatement = true;

    ValuesMap params = {
        { "l", ValuesList{ 1, 2, 3 } },
        { "d", ValuesMap{ { "a", 1 }, { "b", 2 } } },
        { "n", ValuesMap{ { "k", ValuesList{ 1 } } } },
    };

    Template tpl(&env);
    ASSERT_TRUE(tpl.Load(source));
    for (int pass = 0; pass != 2; ++pass)
        EXPECT_EQ("[1, 2, 3, 4]|3|[1, 2]", tpl.RenderAsString(params).value());
    EXPECT_EQ(3U, params["l"].AsList().size());
    EXPECT_EQ(2U, params["d"].AsMap().size());
}

TEST(ExpressionTest, MethodsOnReflectedValues)
{
    // A reflected struct's fields come before dict methods; its string fields have str methods
    std::string source = R"({{ data.strValue.upper() }}|{{ data.strValue.split()|length }}|{{ data.get('strValue') }})";

    TestInnerStruct innerStruct;
    innerStruct.strValue = "Outer Value";
    ValuesMap params = { { "data", Reflect(&innerStruct) } };

    Template tpl;
    ASSERT_TRUE(tpl.Load(source));
    EXPECT_EQ("OUTER VALUE|2|Outer Value", tpl.RenderAsString(params).value());
}

TEST(ExpressionTest, MapAttributeNamedLikeAMethod)
{
    // x.name of a dict is its item unless a dict has that method: `title` and `upper` are
    // methods of strings only, `items` and `get` of dicts (docs/tasks/0154)
    std::string source = R"({{ m.title }}|{{ m.upper }}|{{ m.items()|list|length }}|{{ m.get('title') }}|{{ m.title.upper() }}|{{ m.missing is undefined }})";
    ValuesMap params = { { "m", ValuesMap{ { "title", "t" }, { "upper", 1 } } } };

    Template tpl;
    ASSERT_TRUE(tpl.Load(source));
    EXPECT_EQ("t|1|2|t|T|True", tpl.RenderAsString(params).value());
}

TEST(ExpressionTest, MissingKeyOfUserMap)
{
    // Python: [] False True; m.nokey is Undefined, so a further attribute raises 'dict object' has no attribute 'nokey'
    Template tpl;
    ASSERT_TRUE(tpl.Load("[{{ m.nokey }}] {{ m.nokey is defined }} {{ m.nokey is undefined }} {{ m.nokey|default('d') }}"));
    ValuesMap params = { { "m", ValuesMap{ { "a", 1 } } } };
    EXPECT_EQ("[] False True d", tpl.RenderAsString(params).value());

    for (auto policy : { UndefinedPolicy::Default, UndefinedPolicy::Strict })
    {
        TemplateEnv env;
        env.GetSettings().undefinedPolicy = policy;
        Template user(&env);
        ASSERT_TRUE(user.Load("{{ m.nokey.x }}"));
        auto fromUser = user.RenderAsString(params);
        ASSERT_FALSE(fromUser.has_value());
        EXPECT_EQ(ErrorCode::UndefinedError, fromUser.error().GetCode());

        Template literal(&env);
        ASSERT_TRUE(literal.Load("{{ {'a': 1}.nokey.x }}"));
        auto fromLiteral = literal.RenderAsString(ValuesMap{});
        ASSERT_FALSE(fromLiteral.has_value());
        EXPECT_EQ(fromLiteral.error().GetCode(), fromUser.error().GetCode());
        EXPECT_EQ("'dict object' has no attribute 'nokey'", fromUser.error().GetExtraParams()[0].As<std::string>());
        EXPECT_EQ(fromLiteral.error().GetExtraParams()[0].As<std::string>(), fromUser.error().GetExtraParams()[0].As<std::string>());
    }
}

TEST(ExpressionTest, MapKeyNamedLikeADictMethodUsesTheMethod)
{
    // Python: m.items and m.keys are the bound methods even when the dict has such keys; m['items'] is the item
    Template tpl;
    ASSERT_TRUE(tpl.Load("{{ m.items is callable }}|{{ m.keys is callable }}|{{ m['items'] }}|{{ m['keys'] }}|{{ m.items()|list|length }}|{{ m.keys()|list|sort|join(',') }}|{{ m.get is callable }}|{{ m.get('get') }}"));
    ValuesMap params = { { "m", ValuesMap{ { "items", 1 }, { "keys", 2 }, { "get", 3 } } } };
    EXPECT_EQ("True|True|1|2|3|get,items,keys|True|3", tpl.RenderAsString(params).value());
}

TEST(ExpressionTest, ReflectedStructFieldComesBeforeADictMethod)
{
    // The fields of a reflected struct are its attributes, so they come before the dict methods; a JSON object viewed
    // through Reflect is a dict instead (test/binding/conformance.h, DictMethods)
    Template tpl;
    ASSERT_TRUE(tpl.Load("{{ s.items }}|{{ s.items is callable }}|{{ s|attr('name') }}|{{ s is sequence }}"));
    const ShadowingStruct data;
    ValuesMap params = { { "s", Reflect(data) } };
    EXPECT_EQ("field|False|bob|False", tpl.RenderAsString(params).value());
}

// A namespace, dict or list that holds itself is a reference cycle, which the render frees
// when it ends (docs/tasks/0110): the sanitizer configuration fails this test on a leak
TEST(ExpressionTest, SelfContainingContainers)
{
    TemplateEnv env;
    env.GetSettings().extensions.doStatement = true;
    auto render = [&env](const std::string& source) {
        Template tpl(&env);
        EXPECT_TRUE(tpl.Load(source).has_value()) << source;
        auto result = tpl.RenderAsString(ValuesMap{});
        EXPECT_TRUE(result.has_value()) << source;
        return result ? result.value() : std::string();
    };
    EXPECT_EQ("<Namespace {'a': <Namespace {...}>}>|True", render("{% set ns = namespace(a=1) %}{% set ns.a = ns %}{{ ns }}|{{ ns.a.a.a is sameas ns }}"));
    EXPECT_EQ("<Namespace {'a': [<Namespace {...}>]}>", render("{% set ns = namespace(a=1) %}{% set ns.a = [ns] %}{{ ns }}"));
    EXPECT_EQ("{'x': {...}}", render("{% set d = {} %}{% do d.update(x=d) %}{{ d }}"));
    EXPECT_EQ("{'a': [{...}]}", render("{% set d = {} %}{% do d.setdefault('a', [d]) %}{{ d }}"));
    EXPECT_EQ("[1, [...]]|1", render("{% set l = [1] %}{% do l.append(l) %}{{ l }}|{{ l[1][1][0] }}"));
    EXPECT_EQ("[1, ([...],)]", render("{% set l = [1] %}{% do l.append((l,)) %}{{ l }}"));
    EXPECT_EQ("[[...], [...], [...]]3", render("{% set l = [] %}{% do l.extend([l, l]) %}{% do l.insert(0, l) %}{{ l }}{{ l|length }}"));
    EXPECT_EQ("[[[...]]]True", render("{% set a = [] %}{% set b = [a] %}{% do a.append(b) %}{{ a }}{{ a == a }}"));
    // Enough notes for the collector to drop the temporaries during the render and keep the cycles
    EXPECT_EQ("x", render("{% for i in range(300) %}{% set ns = namespace() %}{% set ns.s = ns %}{% set t = [] %}{% do t.append([i]) %}{% endfor %}x"));
    // A cycle that a macro or another variable still refers to is freed all the same
    EXPECT_EQ("True", render("{% set ns = namespace() %}{% macro m() %}{{ ns.s is sameas ns }}{% endmacro %}{% set ns.m = m %}{% set ns.s = ns %}{{ ns.m() }}"));
}

// Cycles through objects other than lists, dicts and namespaces: a bound method, a loop object
// kept past its loop, a cycler, a groupby namedtuple, a key-value pair. Python frees them, and
// so does the render's collector (docs/tasks/0251): the sanitizer configuration fails on a leak
TEST(ExpressionTest, CyclesThroughObjects)
{
    TemplateEnv env;
    env.GetSettings().extensions.doStatement = true;
    env.GetSettings().extensions.loopControls = true;
    auto render = [&env](const std::string& source) {
        Template tpl(&env);
        EXPECT_TRUE(tpl.Load(source).has_value()) << source;
        auto result = tpl.RenderAsString(ValuesMap{});
        EXPECT_TRUE(result.has_value()) << source;
        return result ? result.value() : std::string();
    };
    EXPECT_EQ("1", render("{% set x = [] %}{% do x.append(x.append) %}{{ x|length }}"));
    EXPECT_EQ("1", render("{% set ns = namespace() %}{% for i in [ns] %}{% set ns.x = loop %}{% endfor %}{{ ns.x.length }}"));
    EXPECT_EQ("True", render("{% set ns = namespace() %}{% set ns.c = cycler(ns) %}{{ ns.c.next() is sameas ns }}"));
    EXPECT_EQ("1", render("{% set ns = namespace() %}{% set ns.l = [ns]|groupby('x') %}{{ ns.l|length }}"));
    EXPECT_EQ("1", render("{% set ns = namespace() %}{% set ns.l = [ns] %}{% set ns.f = ns.l.append %}{{ ns.l|length }}"));
    EXPECT_EQ("1", render("{% set l = [] %}{% set d = dict(a=l) %}{% for p in d|dictsort %}{% do l.append(p) %}{% endfor %}{{ l|length }}"));
    EXPECT_EQ("True", render("{% set ns = namespace() %}{% set ns.j = joiner(ns) %}{{ ns.j() }}{{ ns.j() is sameas ns }}"));
    // A read of a cycler's or joiner's method is a copy of its own (docs/tasks/0625): a cycle through it is still collected
    EXPECT_EQ("1", render("{% set l = [] %}{% set c = cycler(l) %}{% set _ = l.append(c) %}{% set _ = l.append(c.next) %}1"));
    EXPECT_EQ("1", render("{% set l = [] %}{% set c = cycler(l) %}{% set d = {'k': c.reset} %}{% set _ = d.update({'d': d, 'n': c.next, 'c': c}) %}{% set _ = l.append(d) %}1"));
    EXPECT_EQ("1", render("{% set ns = namespace(f=none) %}{% set c = cycler(ns) %}{% set ns.f = c.next %}{% set ns.g = c %}1"));
    EXPECT_EQ("1", render("{% set s = [] %}{% set j = joiner(s) %}{% set _ = s.append(j.__call__) %}{% set _ = s.append(j.__call__) %}1"));
    EXPECT_EQ("1", render("{% set l = [] %}{% set c = cycler(l) %}{% set _ = l.append(c|attr('next')) %}{% set _ = l.append([c]|map(attribute='reset')|first) %}1"));
    EXPECT_EQ("TrueFalse", render("{% set ns = namespace() %}{% for i in [1, 1] %}{{ loop.changed(ns) }}{% set ns.lp = loop %}{% endfor %}"));
    // loop.changed keeps its arguments in a list the frame holds: `loop` itself closes the cycle (docs/tasks/0612)
    EXPECT_EQ("TrueFalse", render("{% for i in [1, 1] %}{{ loop.changed(loop) }}{% endfor %}"));
    EXPECT_EQ("TrueFalse", render("{% for i in [1, 1] %}{{ loop.changed([loop]) }}{% endfor %}"));
    EXPECT_EQ("TrueFalse", render("{% for i in [1, 1] %}{{ loop.changed(loop.changed) }}{% endfor %}"));
    // A loop over a list the body appends `loop` to holds its own object among its items once the list is gone: the
    // frame alone closes the cycle, after a loop that ends or fails (docs/tasks/0612)
    EXPECT_EQ("22", render("{% set l = [1] %}{% for x in l %}{% if loop.first %}{% do l.append(loop) %}{% endif %}{{ loop.length }}{% endfor %}"));
    EXPECT_EQ("TrueFalse2", render("{% set l = [1] %}{% for x in l %}{% if loop.first %}{% do l.append(loop) %}{% endif %}{{ x is number }}{% endfor %}{{ l|length }}"));
    EXPECT_EQ("12", render("{% set l = [1] %}{% for x in l recursive %}{% if loop.first %}{% do l.append(loop) %}{% endif %}{{ loop.index }}{% endfor %}"));
    {
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load("{% set l = [1] %}{% for x in l %}{% if loop.first %}{% do l.append(loop) %}{% endif %}{{ x.index is defined and 1/0 }}{% endfor %}").has_value());
        EXPECT_FALSE(tpl.RenderAsString(ValuesMap{}).has_value());
    }
    // An undefined attribute of `loop` keeps the loop's frame, which holds the items (docs/tasks/0444)
    EXPECT_EQ("False", render("{% set ns = namespace(c=none) %}{% for x in [ns] %}{% set ns.c = loop.nope %}{% endfor %}{{ ns.c is defined }}"));
    EXPECT_EQ("1", render("{% set l = [] %}{% for x in [l] %}{% do l.append(loop.nope) %}{% endfor %}{{ l|length }}"));
    // A loop over `loop` holds the outer loop where the collector sees it (docs/tasks/0400)
    EXPECT_EQ("ok", render("{% set ns = namespace(k=none) %}{% for x in [ns, ns, ns] %}{% for a in loop %}{% set ns.k = loop %}{% break %}{% endfor %}{% endfor %}ok"));
    EXPECT_EQ("2", render("{% set ns = namespace(k=none) %}{% for x in [ns, ns, ns] %}{% for a in loop %}{% set ns.k = loop %}{% endfor %}{% endfor %}{{ ns.k.index }}"));
    EXPECT_EQ("True", render("{% set ns = namespace(k=none) %}{% for x in [ns, ns] %}{% for a in loop %}{% set ns.k = a %}{% endfor %}{% endfor %}{{ ns.k[0] is sameas ns }}"));
    // A cycler keeps its position through the collector's view of it
    EXPECT_EQ("a,b,a|1|b", render("{% set c = cycler('a', 'b') %}{{ c.next() }},{{ c.next() }},{{ c.next() }}|{{ c.pos }}|{{ c.current }}"));
}

// Loops kept in lists that other loops walk hold one another through the items they collect, with no container the
// template stored to in between once the lists are gone: the render frees them (docs/tasks/0751). A host object
// among the items tells, in any build, whether they are freed
TEST(ExpressionTest, KeptLoopsHoldingOneAnotherAreFreed)
{
    TemplateEnv env;
    env.GetSettings().extensions.doStatement = true;
    env.GetSettings().extensions.loopControls = true;
    auto isFreed = [&env](const std::string& source, const std::string& expected) {
        auto host = std::make_shared<int>(1);
        const std::weak_ptr<int> alive = host;
        ValuesMap params;
        params["h"] = MakeCallable([host = std::move(host)] { return *host; });
        Template tpl(&env);
        EXPECT_TRUE(tpl.Load(source).has_value()) << source;
        {
            const auto result = tpl.RenderAsString(params);
            EXPECT_TRUE(result.has_value()) << source;
            EXPECT_EQ(expected, result ? result.value() : std::string()) << source;
        }
        params.clear();
        return alive.expired();
    };
    // Each loop holds the other one only
    EXPECT_TRUE(isFreed("{% set a = [1, 2, h] %}{% set b = [1, 2, h] %}{% for x in a %}{% do b.append(loop) %}"
                        "{% for y in b %}{% do a.append(loop) %}{% break %}{% endfor %}{% break %}{% endfor %}{{ a|length }}{{ b|length }}",
                        "44"));
    // The same through nested containers
    EXPECT_TRUE(isFreed("{% set a = [1, 2, h] %}{% set b = [1, 2, h] %}{% for x in a %}{% do b.append([[[[[[[[[loop]]]]]]]]]) %}"
                        "{% for y in b %}{% do a.append([[[[[[[[[loop]]]]]]]]]) %}{% break %}{% endfor %}{% break %}{% endfor %}{{ a|length }}",
                        "4"));
    // A long ring of loops
    EXPECT_TRUE(isFreed("{% set l = [1, 2, h] %}{% for x in l %}{% for y in l %}{% do l.append(loop) %}{% break %}{% endfor %}"
                        "{% if loop.index == 100 %}{% break %}{% endif %}{% endfor %}{{ l|length }}",
                        "103"));
    // Many items before the loop
    EXPECT_TRUE(isFreed("{% set l = [h] %}{% for i in range(5000) %}{% do l.append([i]) %}{% endfor %}"
                        "{% for x in l %}{% do l.append(loop) %}{% break %}{% endfor %}{{ l|length }}",
                        "5002"));
    // A kept loop in no cycle is freed with what holds it
    EXPECT_TRUE(isFreed("{% set k = [] %}{% for x in [1, [h], 2] %}{% do k.append(loop) %}{% break %}{% endfor %}{{ k[0].length }}", "3"));
}

// The host may free a loop object on a thread of its own while the render that made it keeps other loops and ends
// (docs/tasks/0751)
TEST(ExpressionTest, KeptLoopFreedOnAnotherThread)
{
    TemplateEnv env;
    env.GetSettings().extensions.doStatement = true;
    std::vector<std::thread> threads;
    ValuesMap params;
    params["give"] = MakeCallable(
        [&threads](const GenericMap& loop) {
            threads.emplace_back([held = std::make_unique<GenericMap>(loop)]() mutable { held.reset(); });
            return std::string();
        },
        ArgInfo{ "loop" });
    Template tpl(&env);
    ASSERT_TRUE(tpl.Load("{% set l = [] %}{% for i in range(50) %}{% for x in [1, l] %}{% if loop.first %}{% do l.append(loop) %}{{ give(loop) }}{% endif %}"
                         "{% endfor %}{% if i is odd %}{% do l.clear() %}{% endif %}{% endfor %}ok")
                    .has_value());
    const auto result = tpl.RenderAsString(params);
    for (auto& thread : threads)
    {
        thread.join();
    }
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("ok", *result);
}

// Freeing a cycle releases what it holds, and a list the caller still holds keeps its items
TEST(ExpressionTest, CycleFreedKeepsListHeldByCaller)
{
    GenericList kept;
    ValuesMap params{ { "keep", MakeCallable([&kept](const GenericList& v) { kept = v; return true; }, ArgInfo{ "v" }) } };
    Template tpl;
    ASSERT_TRUE(tpl.Load("{% set ns = namespace() %}{% set ns.self = ns %}{% set ns.l = [1, [2]] %}{{ keep(ns.l) }}"));
    EXPECT_EQ("True", tpl.RenderAsString(params).value());
    const std::vector<Value> items(kept.begin(), kept.end());
    ASSERT_EQ(2u, items.size());
    const auto* first = items[0].GetIf<int64_t>();
    ASSERT_TRUE(first);
    EXPECT_EQ(1, *first);
    const auto* inner = items[1].GetIf<GenericList>();
    ASSERT_TRUE(inner);
    EXPECT_EQ(1u, inner->GetSize().value_or(0));
}

// clang-format off
TEST(ExpressionsTest, PipeOperatorPrecedenceTest)
{
    const std::string source = R"(>> {{ 2 < '6' | int }} <<
  >> {{ -30 | abs < str | int }} <<)";

    Template tpl;
    ASSERT_TRUE(tpl.Load(source));
   
    const ValuesMap params = {{"str", "20"}};

    const auto result = tpl.RenderAsString(params).value();
    std::cout << result << std::endl;
    const std::string expectedResult = R"(>> True <<
  >> False <<)";

    EXPECT_STREQ(expectedResult.c_str(), result.c_str());
}
// clang-format on

struct LogicalExprTestTag;
using LogicalExprTest = InputOutputPairTest<LogicalExprTestTag>;

TEST_P(LogicalExprTest, Test)
{
    const auto& testParam = GetParam();
    std::string source = "{{ 'true' if " + testParam.tpl + " else 'false' }}";

    Template tpl;
    auto parseRes = tpl.Load(source);
    EXPECT_TRUE(parseRes.has_value());
    if (!parseRes)
    {
        std::cout << parseRes.error() << std::endl;
        return;
    }

    std::string result = tpl.RenderAsString(PrepareTestData()).value();
    std::string expectedResult = testParam.result;
    EXPECT_EQ(expectedResult, result);
}

// Truthiness of a condition, as Python Jinja2 3.1.6 renders it (GitHub PR #199 found this fixture never instantiated)
// clang-format off
INSTANTIATE_TEST_SUITE_P(Truthiness, LogicalExprTest, ::testing::Values(
                            InputOutputPair{"intValue",                      "true"},
                            InputOutputPair{"0",                             "false"},
                            InputOutputPair{"0.0",                           "false"},
                            InputOutputPair{"1.5",                           "true"},
                            InputOutputPair{"''",                            "false"},
                            InputOutputPair{"stringValue",                   "true"},
                            InputOutputPair{"[]",                            "false"},
                            InputOutputPair{"intList",                       "true"},
                            InputOutputPair{"{}",                            "false"},
                            InputOutputPair{"mapValue",                      "true"},
                            InputOutputPair{"()",                            "false"},
                            InputOutputPair{"(0,)",                          "true"},
                            InputOutputPair{"none",                          "false"},
                            InputOutputPair{"undefinedVar",                  "false"},
                            InputOutputPair{"boolFalseValue",                "false"},
                            InputOutputPair{"boolTrueValue",                 "true"},
                            InputOutputPair{"not intList",                   "false"},
                            InputOutputPair{"intValue > 2 and stringValue",  "true"},
                            InputOutputPair{"[] or {}",                      "false"}
                            ));
// clang-format on

SUBSTITUTION_TEST_P(ExpressionSubstitutionTest)

// clang-format off
INSTANTIATE_TEST_SUITE_P(ConstantSubstitutionTest, ExpressionSubstitutionTest, ::testing::Values(
                            InputOutputPair{"'str1'",            "str1"},
                            InputOutputPair{"\"str1\"",          "str1"},
                            InputOutputPair{"100500",            "100500"},
                            InputOutputPair{"'100.555'",         "100.555"},
                            InputOutputPair{"true",              "True"},
                            InputOutputPair{"false",             "False"},
                            // A constant left operand is read in place even when the right one is not pure (docs/tasks/0149)
                            InputOutputPair{"'a long constant on the left: ' ~ stringValue | upper", "a long constant on the left: RAIN"},
                            InputOutputPair{"'a long constant on the left: ' + stringValue | upper", "a long constant on the left: RAIN"},
                            InputOutputPair{"'a long constant on the left' or stringValue | upper", "a long constant on the left"},
                            InputOutputPair{"'' or stringValue | upper", "RAIN"},
                            InputOutputPair{"'a long constant on the left' and stringValue | upper", "RAIN"},
                            InputOutputPair{"'a long constant on the left' in [stringValue | upper, 'a long constant on the left']", "True"}
                            ));
// clang-format on

// clang-format off
INSTANTIATE_TEST_SUITE_P(LogicalExpressionTest, ExpressionSubstitutionTest, ::testing::Values(
                            InputOutputPair{"true",            "True"},
                            InputOutputPair{"1 == 1",            "True"},
                            InputOutputPair{"1 != 1",            "False"},
                            InputOutputPair{"2 > 1",             "True"},
                            InputOutputPair{"1 > 1",            "False"},
                            InputOutputPair{"2 >= 1",             "True"},
                            InputOutputPair{"1 >= 1",            "True"},
                            InputOutputPair{"1 < 2",             "True"},
                            InputOutputPair{"1 < 1",            "False"},
                            InputOutputPair{"1 <= 2",             "True"},
                            InputOutputPair{"1 <= 1",            "True"},
                            InputOutputPair{"1 == 2 or 2 == 2",  "True"},
                            InputOutputPair{"2 == 2 or 1 == 2",  "True"},
                            InputOutputPair{"1 == 2 or 3 == 2",  "False"},
                            InputOutputPair{"1 == 2 and 2 == 2",  "False"},
                            InputOutputPair{"2 == 2 and 1 == 2",  "False"},
                            InputOutputPair{"1 == 2 and 3 == 2",  "False"},
                            InputOutputPair{"[1 in [True], True in [1], 1 in [1.0], 2 in [1, 2.0], 3 in [1, 2], -1 in [1]]", "[True, True, True, True, False, False]"},
                            InputOutputPair{"1 == 1 and 2 == 2",  "True"},
                            InputOutputPair{"not (1 == 2) and 2 == 2",  "True"},
                            InputOutputPair{"not false",         "True"},
                            InputOutputPair{"true and true and true",         "True"},
                            InputOutputPair{"false",             "False"}
                            ));
// clang-format on

// clang-format off
INSTANTIATE_TEST_SUITE_P(BasicValueSubstitutionTest, ExpressionSubstitutionTest, ::testing::Values(
                            InputOutputPair{"intValue",       "3"},
                            InputOutputPair{"doubleValue",    "12.123"},
                            InputOutputPair{"stringValue",    "rain"},
                            InputOutputPair{"boolTrueValue",  "True"},
                            InputOutputPair{"boolFalseValue", "False"}
                            ));
// clang-format on

// clang-format off
INSTANTIATE_TEST_SUITE_P(IndexSubscriptionTest, ExpressionSubstitutionTest, ::testing::Values(
                            InputOutputPair{"intValue[0]",               ""},
                            InputOutputPair{"doubleValue[0]",            ""},
                            InputOutputPair{"stringValue[0]",            "r"},
                            InputOutputPair{"stringValue[100]",          ""},
                            InputOutputPair{"boolTrueValue[0]",          ""},
                            InputOutputPair{"boolFalseValue[0]",         ""},
                            InputOutputPair{"intList[-1]",               "4"},
                            InputOutputPair{"intList[10]",               ""},
                            InputOutputPair{"intList[0]",                "9"},
                            InputOutputPair{"intList[9]",                "4"},
                            InputOutputPair{"intList[5]",                "2"},
                            InputOutputPair{"mapValue['intVal']",        "10"},
                            InputOutputPair{"mapValue['dblVal']",        "100.5"},
                            InputOutputPair{"mapValue['stringVal']",     "string100.5"},
                            InputOutputPair{"mapValue['boolValue']",     "True"},
                            InputOutputPair{"mapValue['intVAl']",        ""},
                            InputOutputPair{"mapValue[0]",               ""},
                            InputOutputPair{"(mapValue | dictsort | first)['key']", "boolValue"},
                            InputOutputPair{"(mapValue | dictsort | first)['value']", "True"},
                            InputOutputPair{ "reflectedStringVector[0]", "9" },
                            InputOutputPair{ "reflectedStringViewVector[0]", "9" },
                            InputOutputPair{"reflectedVal['intValue']",  "0"},
                            InputOutputPair{"reflectedVal['dblValue']",  "0.0"},
                            InputOutputPair{"reflectedVal['boolValue']", "False"},
                            InputOutputPair{"reflectedVal['strValue']",  "test string 0"},
                            InputOutputPair{"reflectedVal['StrValue']",  ""}
                            ));
// clang-format on

// clang-format off
INSTANTIATE_TEST_SUITE_P(DotSubscriptionTest, ExpressionSubstitutionTest, ::testing::Values(InputOutputPair{ "mapValue.intVal", "10" },
                                          InputOutputPair{ "mapValue.dblVal", "100.5" },
                                          InputOutputPair{ "mapValue.stringVal", "string100.5" },
                                          InputOutputPair{ "mapValue.boolValue", "True" },
                                          InputOutputPair{ "mapValue.intVAl", "" },
                                          InputOutputPair{ "reflectedVal.intValue", "0" },
                                          InputOutputPair{ "reflectedVal.dblValue", "0.0" },
                                          InputOutputPair{ "reflectedVal.boolValue", "False" },
                                          InputOutputPair{ "reflectedVal.strValue", "test string 0" },
                                          InputOutputPair{ "reflectedVal.wstrValue", "test string 0" },
                                          InputOutputPair{ "reflectedVal.strViewValue", "test string 0" },
                                          InputOutputPair{ "reflectedVal.wstrViewValue", "test string 0" },
                                          InputOutputPair{ "reflectedVal.StrValue", "" }));
// clang-format on


// clang-format off
INSTANTIATE_TEST_SUITE_P(ComplexSubscriptionTest, ExpressionSubstitutionTest, ::testing::Values(
                            InputOutputPair{"mapValue.reflectedList[1]['intValue']",    "1"},
                            InputOutputPair{"mapValue['reflectedList'][1]['intValue']",    "1"},
                            InputOutputPair{"mapValue.reflectedList[1].intValue",    "1"},
                            InputOutputPair{"{'fieldName': 'field', 'fieldValue': 10}.fieldName",    "field"},
                            InputOutputPair{"{'fieldName': 'field', 'fieldValue': 10}['fieldValue']",    "10"},
                            InputOutputPair{R"( ([
                                                    {'fieldName': 'field1', 'fieldValue': 10},
                                                    {'fieldName': 'field2', 'fieldValue': 11},
                                                    {'fieldName': 'field3', 'fieldValue': 12}
                                                 ] | last).fieldValue)",    "12"},
                            InputOutputPair{"reflectedList[1].intValue",    "1"},
                            InputOutputPair{"(reflectedList[1]).intValue",    "1"},
                            InputOutputPair{"(reflectedList | first).intValue",    "0"},
                            InputOutputPair{"reflectedList[1].strValue[0]",    "t"},
                            InputOutputPair{"(reflectedList[1]).strValue[0]",    "t"},
                            InputOutputPair{"(reflectedList | first).strValue[0]",    "t"},
                            InputOutputPair{"reflectedVal.strValue[0]",        "t"},
                            InputOutputPair{"reflectedVal.innerStruct.strValue", "Hello World!"},
                            InputOutputPair{"reflectedVal.innerStructList[5].strValue", "Hello World!"},
                            InputOutputPair{"reflectedVal.tmpStructList[5].strValue", "Hello World!"}
                            ));
// clang-format on

namespace
{
// A map whose "self" key returns the map itself
struct SelfMap : jinja2::IMapItemAccessor
{
    [[nodiscard]] size_t GetSize() const override { return 1; }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return name == "self"; }
    [[nodiscard]] Value GetValueByName(const std::string&) const override
    {
        return GenericMap([this] { return this; });
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "self" }; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }
};

// The list [1, <itself>]
struct SelfList : jinja2::IListItemAccessor
    , jinja2::IIndexBasedAccessor
{
    struct Enumerator : jinja2::IListEnumerator
    {
        explicit Enumerator(const SelfList* list)
            : m_list(list)
        {
        }
        void Reset() override { m_idx = -1; }
        bool MoveNext() override { return ++m_idx < 2; }
        [[nodiscard]] Value GetCurrent() const override { return m_list->GetItemByIndex(m_idx); }
        [[nodiscard]] jinja2::ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(*this); }
        jinja2::ListEnumeratorPtr Move() override { return MakeEnumerator<Enumerator>(*this); }
        [[nodiscard]] bool IsEqual(const IComparable& other) const override
        {
            const auto* val = dynamic_cast<const Enumerator*>(&other);
            return val != nullptr && val->m_list == m_list && val->m_idx == m_idx;
        }

        const SelfList* m_list;
        int64_t m_idx = -1;
    };

    [[nodiscard]] std::optional<size_t> GetSize() const override { return 2; }
    [[nodiscard]] const IIndexBasedAccessor* GetIndexer() const override { return this; }
    [[nodiscard]] std::optional<jinja2::ListEnumeratorPtr> CreateEnumerator() const override { return MakeEnumerator<Enumerator>(this); }
    [[nodiscard]] Value GetItemByIndex(int64_t idx) const override
    {
        if (idx == 0)
            return 1;
        return GenericList([this] { return this; });
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }
};

std::string RenderNarrow(const std::string& source, const ValuesMap& params)
{
    Template tpl;
    EXPECT_TRUE(tpl.Load(source));
    return tpl.RenderAsString(params).value();
}

std::wstring RenderWide(const std::wstring& source, const ValuesMap& params)
{
    TemplateW tpl;
    EXPECT_TRUE(tpl.Load(source));
    return tpl.RenderAsString(params).value();
}
} // namespace

TEST(ValueReprTest, CyclicMapPrintsEllipsis)
{
    SelfMap cycle;
    ValuesMap params{ { "x", GenericMap([&cycle] { return &cycle; }) } };

    EXPECT_EQ("{'self': {...}}", RenderNarrow("{{ x }}", params));
    EXPECT_EQ(L"{'self': {...}}", RenderWide(L"{{ x }}", params));
    EXPECT_EQ("[{'self': {...}}, {'self': {...}}]", RenderNarrow("{{ [x, x] }}", params));
}

// A user map is asked HasValue before GetValueByName: SelfMap answers any name, but
// has only "self" (docs/tasks/0100)
TEST(ValueReprTest, UserMapAttributesFollowHasValue)
{
    SelfMap cycle;
    ValuesMap params{ { "x", GenericMap([&cycle] { return &cycle; }) } };

    EXPECT_EQ("True|False|False|", RenderNarrow("{{ x.self is defined }}|{{ x.other is defined }}|{{ x['other'] is defined }}|{{ x.other }}", params));
}

TEST(ValueReprTest, CyclicListPrintsEllipsis)
{
    SelfList cycle;
    ValuesMap params{ { "x", GenericList([&cycle] { return &cycle; }) } };

    EXPECT_EQ("[1, [...]]", RenderNarrow("{{ x }}", params));
    EXPECT_EQ(L"[1, [...]]", RenderWide(L"{{ x }}", params));
}

TEST(ValueReprTest, NonPrintableCharactersAreEscaped)
{
    // U+0085 (NEL), U+00A0 (NBSP), U+2028 (line separator), U+FEFF (BOM), U+E000 (private use)
    // are escaped as Python's repr() does; printable non-ASCII characters stay as they are
    ValuesMap params{ { "v", ValuesList{ std::string("a\xc2\x85"
                                                     "b\xc2\xa0"
                                                     "c\xe2\x80\xa8"
                                                     "d\xef\xbb\xbf\xee\x80\x80"),
                                         std::string("\xc3\xa9\xf0\x9f\x98\x80\xf0\x9f\xab\xa8") } } };
    EXPECT_EQ("['a\\x85b\\xa0c\\u2028d\\ufeff\\ue000', '\xc3\xa9\xf0\x9f\x98\x80\xf0\x9f\xab\xa8']", RenderNarrow("{{ v }}", params));

    // wide literals use \x escapes: universal character names below U+00A0 are ill-formed
    // before C++23, and raw UTF-8 depends on the compiler's source charset
    // U+1FAE8 is printable since Unicode 15, the database of the Python 3.12 oracle
    const uint32_t emojiCode = 0x1fae8;
    std::wstring emoji;
    if (sizeof(wchar_t) == 2)
        emoji = { static_cast<wchar_t>(0xd83e), static_cast<wchar_t>(0xdee8) };
    else
        emoji.push_back(static_cast<wchar_t>(emojiCode));
    ValuesMap wideParams{ { "v", ValuesList{ std::wstring(L"a\x85"
                                                          L"b\xa0"
                                                          L"c\x2028"
                                                          L"d\xfeff\xe000"),
                                             L"\xe9" + emoji } } };
    EXPECT_EQ(L"['a\\x85b\\xa0c\\u2028d\\ufeff\\ue000', '\xe9" + emoji + L"']", RenderWide(L"{{ v }}", wideParams));
}

TEST(ExpressionsTest, LongNumberLiteralsDoNotOverflow)
{
    // number literals longer than the lexer's old 35-character buffer overflowed the stack
    std::string digits(200, '1');
    Template tpl;
    ASSERT_TRUE(tpl.Load("{{ 1." + digits + " }}"));
    EXPECT_EQ("1.1111111111111112", tpl.RenderAsString({}).value());

    TemplateW wtpl;
    ASSERT_TRUE(wtpl.Load(L"{{ 1." + std::wstring(200, L'1') + L" }}"));
    EXPECT_EQ(L"1.1111111111111112", wtpl.RenderAsString({}).value());
}

namespace
{
// UTF-8 to wchar_t text (UTF-16 or UTF-32 by the size of wchar_t), so one table of narrow
// expectations checks wide templates too
std::wstring Utf8ToWide(const std::string& utf8)
{
    std::wstring result;
    for (size_t pos = 0; pos < utf8.size();)
    {
        const auto lead = static_cast<unsigned char>(utf8[pos]);
        const size_t len = lead < 0x80 ? 1 : (lead < 0xE0 ? 2 : (lead < 0xF0 ? 3 : 4));
        uint32_t code = len == 1 ? lead : (lead & (0xFFU >> (len + 1)));
        for (size_t n = 1; n != len; ++n)
        {
            code = (code << 6) | (static_cast<unsigned char>(utf8[pos + n]) & 0x3FU);
        }
        pos += len;
        if (sizeof(wchar_t) == 2 && code > 0xFFFF)
        {
            code -= 0x10000;
            result.push_back(static_cast<wchar_t>(0xD800 + (code >> 10)));
            result.push_back(static_cast<wchar_t>(0xDC00 + (code & 0x3FF)));
        }
        else
        {
            result.push_back(static_cast<wchar_t>(code));
        }
    }
    return result;
}
} // namespace

// Strings slice, index, reverse and iterate by code point, as in Python; the expected
// values are Jinja2 3.1.6's. The mixed string has 1-, 2-, 4- and 2-byte characters (a
// surrogate pair on 16-bit wchar_t), so both the unit and the code point paths run
TEST(ExpressionsTest, StringSliceByCodePoint)
{
    const std::string ascii = "Hello World";
    const std::string mixed = "a\xc3\xa9\xf0\x9f\x98\x80"
                              "b\xd1\x86"
                              "c";
    struct Case
    {
        std::string expr;
        std::string asciiResult;
        std::string mixedResult;
    };
    // clang-format off
    const Case cases[] = {
        {"s[1:3]",             "el",          "\xc3\xa9\xf0\x9f\x98\x80"},
        {"s[:-1]",             "Hello Worl",  "a\xc3\xa9\xf0\x9f\x98\x80" "b\xd1\x86"},
        {"s[-2:]",             "ld",          "\xd1\x86" "c"},
        {"s[1:-1]",            "ello Worl",   "\xc3\xa9\xf0\x9f\x98\x80" "b\xd1\x86"},
        {"s[-100:100]",        "Hello World", mixed},
        {"s[10:]",             "d",           ""},
        {"s[:0]",              "",            ""},
        {"s[3:2]",             "",            ""},
        {"s[::2]",             "HloWrd",      "a\xf0\x9f\x98\x80\xd1\x86"},
        {"s[1::2]",            "el ol",       "\xc3\xa9" "bc"},
        {"s[::-1]",            "dlroW olleH", "c\xd1\x86" "b\xf0\x9f\x98\x80\xc3\xa9" "a"},
        {"s[4:0:-1]",          "olle",        "\xd1\x86" "b\xf0\x9f\x98\x80\xc3\xa9"},
        {"s[::-3]",            "dooe",        "c\xf0\x9f\x98\x80"},
        {"s[3]",               "l",           "b"},
        {"s | reverse",        "dlroW olleH", "c\xd1\x86" "b\xf0\x9f\x98\x80\xc3\xa9" "a"},
        {"s | list | join('|')", "H|e|l|l|o| |W|o|r|l|d", "a|\xc3\xa9|\xf0\x9f\x98\x80|b|\xd1\x86|c"},
    };
    // clang-format on
    for (const auto& c : cases)
    {
        const auto source = "{{ " + c.expr + " }}";
        const std::wstring wideSource(source.begin(), source.end());
        EXPECT_EQ(c.asciiResult, RenderNarrow(source, { { "s", ascii } })) << c.expr;
        EXPECT_EQ(c.mixedResult, RenderNarrow(source, { { "s", mixed } })) << c.expr;
        EXPECT_EQ(Utf8ToWide(c.asciiResult), RenderWide(wideSource, { { "s", Utf8ToWide(ascii) } })) << c.expr;
        EXPECT_EQ(Utf8ToWide(c.mixedResult), RenderWide(wideSource, { { "s", Utf8ToWide(mixed) } })) << c.expr;
    }

    // Malformed UTF-8 (no Python counterpart): a stray continuation byte stays with the
    // character before it, and a leading one is a character of its own
    const std::string trailing = "a\x80";
    const std::string leading = "\x80"
                                "a";
    EXPECT_EQ("", RenderNarrow("{{ s[1:] }}", { { "s", trailing } }));
    EXPECT_EQ(trailing, RenderNarrow("{{ s | reverse }}", { { "s", trailing } }));
    EXPECT_EQ("a", RenderNarrow("{{ s[1:] }}", { { "s", leading } }));
    EXPECT_EQ(trailing, RenderNarrow("{{ s[::-1] }}", { { "s", leading } }));
    EXPECT_EQ(trailing, RenderNarrow("{{ s | reverse }}", { { "s", leading } }));
}

namespace
{
// The message of the error a template raises, narrow and wide
std::string ErrorNarrow(const std::string& source, const ValuesMap& params = {})
{
    Template tpl;
    EXPECT_TRUE(tpl.Load(source));
    auto result = tpl.RenderAsString(params);
    return result ? "no error: " + *result : result.error().ToString();
}

std::wstring ErrorWide(const std::string& source, const ValuesMap& params = {})
{
    TemplateW tpl;
    EXPECT_TRUE(tpl.Load(std::wstring(source.begin(), source.end())));
    auto result = tpl.RenderAsString(params);
    return result ? L"no error: " + *result : result.error().ToString();
}
} // namespace

// Errors name a callable by Python's type of it (docs/tasks/0368); the messages are
// Jinja2 3.1.6's
TEST(ExpressionsTest, CallableTypeNamesInErrors)
{
    const ValuesMap params{ { "f", MakeCallable([] { return 1; }) } };
    struct Case
    {
        std::string source;
        std::string message;
    };
    // clang-format off
    const Case cases[] = {
        {"{% macro m() %}{% endmacro %}{{ 1 in m }}", "argument of type 'Macro' is not iterable"},
        {"{{ 1 in range }}",                          "argument of type 'type' is not iterable"},
        {"{{ 1 in cycler }}",                         "argument of type 'type' is not iterable"},
        {"{{ 1 in 'a'.upper }}",                      "argument of type 'builtin_function_or_method' is not iterable"},
        {"{{ 1 in 'a'|attr('upper') }}",              "argument of type 'builtin_function_or_method' is not iterable"},
        {"{% macro m() %}{% endmacro %}{{ 1 + m }}",  "unsupported operand type(s) for +: 'int' and 'Macro'"},
        {"{{ 1 in lipsum }}",                         "argument of type 'function' is not iterable"},
        {"{{ 1 in f }}",                              "argument of type 'function' is not iterable"},
        {"{% for i in [1] %}{{ 1 in loop.cycle }}{% endfor %}", "argument of type 'method' is not iterable"},
        {"{% macro m() %}{{ 1 in caller }}{% endmacro %}{% call m() %}{% endcall %}", "argument of type 'Macro' is not iterable"},
    };
    // clang-format on
    for (const auto& c : cases)
    {
        const auto narrow = ErrorNarrow(c.source, params);
        const auto wide = ErrorWide(c.source, params);
        EXPECT_NE(std::string::npos, narrow.find(c.message)) << c.source << ": " << narrow;
        EXPECT_NE(std::wstring::npos, wide.find(std::wstring(c.message.begin(), c.message.end()))) << c.source;
    }
}

// The messages of a sequence repeat and of min/max of unorderable items are Python's
// (docs/tasks/0420); the parity corpus compares only the class
TEST(ExpressionsTest, RepeatAndOrderingMessages)
{
    struct Case
    {
        std::string source;
        std::string message;
    };
    // clang-format off
    const Case cases[] = {
        {"{{ [1] * range(3) }}",              "can't multiply sequence by non-int of type 'range'"},
        {"{{ range(3) * 'a' }}",              "can't multiply sequence by non-int of type 'range'"},
        {"{{ 'a' * range(3) }}",              "can't multiply sequence by non-int of type 'range'"},
        {"{{ range(3) * [1] }}",              "can't multiply sequence by non-int of type 'range'"},
        {"{{ [1] * 'a' }}",                   "can't multiply sequence by non-int of type 'str'"},
        {"{{ (1,) * [1] }}",                  "can't multiply sequence by non-int of type 'list'"},
        {"{{ [1] * 1.5 }}",                   "can't multiply sequence by non-int of type 'float'"},
        {"{{ range(3) * 2 }}",                "unsupported operand type(s) for *: 'range' and 'int'"},
        {"{{ range(3) * range(2) }}",         "unsupported operand type(s) for *: 'range' and 'range'"},
        {"{{ [range(3), range(2)]|max }}",    "'>' not supported between instances of 'range' and 'range'"},
        {"{{ [range(3), range(2)]|min }}",    "'<' not supported between instances of 'range' and 'range'"},
        {"{{ [{}, {}]|max }}",                "'>' not supported between instances of 'dict' and 'dict'"},
    };
    // clang-format on
    for (const auto& c : cases)
    {
        const auto narrow = ErrorNarrow(c.source, {});
        const auto wide = ErrorWide(c.source, {});
        EXPECT_NE(std::string::npos, narrow.find(c.message)) << c.source << ": " << narrow;
        EXPECT_NE(std::wstring::npos, wide.find(std::wstring(c.message.begin(), c.message.end()))) << c.source;
    }
}
