#include "test_tools.h"

#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/make_generic_list.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <forward_list>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace jinja2;

using ForLoopTest = BasicTemplateRenderer;

MULTISTR_TEST(ForLoopTest, IntegersLoop,
              R"(
{% for i in its %}
a[{{i}}] = image[{{i}}];
{% endfor %}
)",
              //--------
              R"(

a[0] = image[0];

a[1] = image[1];

a[2] = image[2];
)")
{
    params = {
        {"its", ValuesList{0, 1, 2} }
    };
}

MULTISTR_TEST(ForLoopTest, InlineIntegersLoop,
              R"(
{% for i in (0, 1, 2) %}
a[{{i}}] = image[{{i}}];
{% endfor %}
)",
              //---------
              R"(

a[0] = image[0];

a[1] = image[1];

a[2] = image[2];
)")
{
}

MULTISTR_TEST(ForLoopTest, TupleUnpackLoop,
              R"(
{% for a, b in [(0, 1), (1, 2), (2, 3)] %}
a[{{a}}] = image[{{b}}];
{% endfor %}
)",
              //---------
              R"(

a[0] = image[1];

a[1] = image[2];

a[2] = image[3];
)")
{
}

// A pair unpacked into two names goes straight into their slots (docs/tasks/0088)
// clang-format off
MULTISTR_TEST(ForLoopTest, PairUnpackLoop,
              R"({% for k, v in {'b': 2, 'a': 1}|dictsort %}{{ k }}={{ v }}{{ loop.previtem }};{% endfor %}|{% for k, v in {'a': 1}.items() %}{{ k }}{{ v }}{% endfor %}|{% for k, k in {'a': 1}|dictsort %}{{ k }}{% endfor %}|{% for k, v in [] %}{% else %}{{ k is defined }}{% endfor %})",
              //---------
              R"(a=1;b=2('a', 1);|a1|1|False)")
{
}
// clang-format on

// Targets and the names a loop binds are kept in the parse tree (0118 P5b-3b): long names,
// nested tuples, a repeated name, the filter, a recursive loop, a `set` hiding the target
// and a target of 40 names
// clang-format off
MULTISTR_TEST(ForLoopTest, TargetsKeptInTheTree,
R"({% for a_long_loop_variable_name in xs %}{{ a_long_loop_variable_name }}{% endfor %} {% for a_long_key_name_k, a_long_value_name_v in d|dictsort %}{{ a_long_key_name_k }}={{ a_long_value_name_v }};{% endfor %} {% for (a, (b, c)) in [(1, (2, 3)), (4, (5, 6))] %}{{ a }}{{ b }}{{ c }};{% endfor %} {% for a, a in [(1, 2)] %}{{ a }}{% endfor %} {% for a_long_loop_variable_name in xs if a_long_loop_variable_name > 1 %}{{ a_long_loop_variable_name }}{{ loop.length }}{% endfor %} {% for a_long_item_name, a_long_children_name in tree recursive %}{{ a_long_item_name }}{% if a_long_children_name %}({{ loop(a_long_children_name) }}){% endif %}{% endfor %} {% for a_long_loop_variable_name in xs %}{% set a_long_loop_variable_name = a_long_loop_variable_name * 10 %}{{ a_long_loop_variable_name }},{% endfor %} {% for n00, n01, n02, n03, n04, n05, n06, n07, n08, n09, n10, n11, n12, n13, n14, n15, n16, n17, n18, n19, n20, n21, n22, n23, n24, n25, n26, n27, n28, n29, n30, n31, n32, n33, n34, n35, n36, n37, n38, n39 in [range(40)] %}{{ n00 }}{{ n39 }}{{ n20 }}{% endfor %})",
//-----------
R"(123 a_key=1;b_key=2; 123;456; 2 2232 x(yz(w)) 10,20,30, 03920)")
{
    params = {{"xs", jinja2::ValuesList{1, 2, 3}},
              {"d", jinja2::ValuesMap{{"a_key", 1}, {"b_key", 2}}},
              // Value wraps the one-item lists: clang reads `ValuesList{ValuesList{...}}` as a copy
              {"tree", jinja2::ValuesList{jinja2::Value(jinja2::ValuesList{"x", jinja2::ValuesList{jinja2::ValuesList{"y", jinja2::ValuesList{}}, jinja2::ValuesList{"z", jinja2::ValuesList{jinja2::Value(jinja2::ValuesList{"w", jinja2::ValuesList{}})}}}})}}};
}
// clang-format on

TEST(ForLoopErrorTest, PairUnpackCountError)
{
    jinja2::Template tpl;
    ASSERT_TRUE(tpl.Load("{% for a, b, c in {'a': 1}|dictsort %}{% endfor %}"));
    auto result = tpl.RenderAsString(jinja2::ValuesMap{});
    ASSERT_FALSE(result);
    EXPECT_NE(result.error().ToString().find("not enough values to unpack (expected 3, got 2)"), std::string::npos);
}

// clang-format off
MULTISTR_TEST(ForLoopTest, DISABLED_MapUnpackLoop,
  R"(
{% for a, b in ({'0': '1', '1': '2', '2': '3'}).items() %}
a[{{a}}] = image[{{b}}];
{% endfor %}
)",
//---------
  R"(

a[0] = image[1];

a[1] = image[2];

a[2] = image[3];

)"
)
// clang-format on
{
}

MULTISTR_TEST(ForLoopTest, InnerVarsLoop,
              R"(
{% set var = 0 %}
{% for i in (0, 1, 2) %}
{% set var = var + i %}
a[{{i}}] = image[{{var}}];
{% endfor %}
)",
              //---------
              R"(



a[0] = image[0];


a[1] = image[1];


a[2] = image[2];
)")
{
}

MULTISTR_TEST(ForLoopTest, EmptyLoop,
              R"(
{% for i in ints %}
a[{{i}}] = image[{{i}}];
{% endfor %}
)",
              //---------
              R"(
)")
{
    params = {
        {"ints", ValuesList()}
    };
}

MULTISTR_TEST(ForLoopTest, ReflectedIntegersLoop,
              R"(
{% for i in its %}
a[{{i}}] = image[{{i}}];
{% endfor %}
)",
              //----------
              R"(

a[0] = image[0];

a[1] = image[1];

a[2] = image[2];
)")
{
    params = {
        {"its", Reflect(std::vector<int64_t>{0, 1, 2} ) }
    };
}

struct RangeForLoopTesstTag {};
using RangeForLoopTest = InputOutputPairTest<RangeForLoopTesstTag>;

TEST_P(RangeForLoopTest, IntegersRangeLoop)
{
    const auto& testParam = GetParam();
    std::string source = "{% for i in " + testParam.tpl + " %}{{i}},{% endfor %}";

    PerformBothTests(source, testParam.result, {});
}

// clang-format off
INSTANTIATE_TEST_SUITE_P(RangeParamResolving, RangeForLoopTest, ::testing::Values(
        InputOutputPair{"range(3)", "0,1,2,"},
        InputOutputPair{"range(1, 4)", "1,2,3,"},
        InputOutputPair{"range(0, 8, 2)", "0,2,4,6,"},
        InputOutputPair{"range(6, -2, -2)", "6,4,2,0,"}
        ));
// clang-format on

// clang-format off
INSTANTIATE_TEST_SUITE_P(SequencesLoopTest, RangeForLoopTest, ::testing::Values(
        InputOutputPair{"[1, 2, 3]", "1,2,3,"},
        InputOutputPair{"[1, 2, 3] + [4, 5, 6]", "1,2,3,4,5,6,"},
        InputOutputPair{"[1, 2] * 3", "1,2,1,2,1,2,"},
        InputOutputPair{"'123456'", "1,2,3,4,5,6,"},
        InputOutputPair{"'123' + '456'", "1,2,3,4,5,6,"},
        InputOutputPair{"{'0': '1'}", "0,"}
        ));
// clang-format on

MULTISTR_TEST(ForLoopTest, LoopCycleLoop,
              R"(
{% for i in range(5) %}
a[{{i}}] = image[{{loop.cycle(2, 4, 6)}}];
{% endfor %}
)",
              //-----------
              R"(

a[0] = image[2];

a[1] = image[4];

a[2] = image[6];

a[3] = image[2];

a[4] = image[4];
)")
{
}

MULTISTR_TEST(ForLoopTest, LoopCycle2Loop,
              R"(
{% for i in range(5) %}
a[{{i}}] = image[{{loop.cycle("a", "b", "c")}}];
{% endfor %}
)",
              //--------
              R"(

a[0] = image[a];

a[1] = image[b];

a[2] = image[c];

a[3] = image[a];

a[4] = image[b];
)")
{
}

MULTISTR_TEST(ForLoopTest, LoopWithIf,
              R"(
{% for i in range(10) if i is even %}
a[{{i}}] = image[{{i}}];
{% endfor %}
)",
              //---------
              R"(

a[0] = image[0];

a[2] = image[2];

a[4] = image[4];

a[6] = image[6];

a[8] = image[8];
)")
{
}

MULTISTR_TEST(ForLoopTest, LoopWithElse,
              R"(
{% for i in idx%}
a[{{i}}] = image[{{i}}];
{% else %}
No indexes given
{% endfor %}
{% for i in range(0)%}
a[{{i}}] = image[{{i}}];
{% else %}
No indexes given
{% endfor %}
)",
              //-------
              R"(

No indexes given


No indexes given
)")
{
}

// clang-format off
MULTISTR_TEST(ForLoopTest, LoopVariableWithIf,
R"(
{% for i in its if i is even%}
{{i}} length={{loop.length}}, index={{loop.index}}, index0={{loop.index0}}, first={{loop.first}}, last={{loop.last}}, previtem={{loop.previtem}}, nextitem={{loop.nextitem}};
{% endfor %}
)",
//-----------
R"(

0 length=3, index=1, index0=0, first=True, last=False, previtem=, nextitem=2;

2 length=3, index=2, index0=1, first=False, last=False, previtem=0, nextitem=4;

4 length=3, index=3, index0=2, first=False, last=True, previtem=2, nextitem=;
)"
)
{
    params = {
        {"its", ValuesList{0, 1, 2, 3, 4} }
    };
}
// clang-format on

// clang-format off
MULTISTR_TEST(ForLoopTest, LoopVariable,
R"(
{% for i in its %}
length={{loop.length}}, index={{loop.index}}, index0={{loop.index0}}, first={{loop.first}}, last={{loop.last}}, previtem={{loop.previtem}}, nextitem={{loop.nextitem}};
{% endfor %}
)",
//--------------
R"(

length=3, index=1, index0=0, first=True, last=False, previtem=, nextitem=1;

length=3, index=2, index0=1, first=False, last=False, previtem=0, nextitem=2;

length=3, index=3, index0=2, first=False, last=True, previtem=1, nextitem=;
)"
)
{
    params = {
        {"its", ValuesList{0, 1, 2} }
    };
}
// clang-format on

MULTISTR_TEST(ForLoopTest, SimpleNestedLoop,
              R"(
{% for i in outers %}a[{{i}}] = image[{{i}}];
{% for j in inners %}b[{{j}}] = image[{{j}}];
{% endfor %}
{% endfor %}
)",
              //-----------
              R"(
a[0] = image[0];
b[0] = image[0];
b[1] = image[1];

a[1] = image[1];
b[0] = image[0];
b[1] = image[1];

a[2] = image[2];
b[0] = image[0];
b[1] = image[1];

)")
{
    params = {
        {"outers", ValuesList{0, 1, 2} },
        {"inners", ValuesList{0, 1}}
    };
}

// A loop keeps its scope maps from run to run and enters a map without storage without a swap
// (docs/tasks/0518). Here the bodies set names in some passes and some runs only, and one run
// has no pass: no name is left over for the next pass or run
MULTISTR_TEST(ForLoopTest, NestedLoopSetsNamesInSomeRuns, R"({% for r in rows %}{% for c in r %}{% if c is odd %}{% set k = c * 10 %}{% endif %}{{ k|default('-') }},{% endfor %}{% if loop.index is even %}{% set m = r|length %}{% endif %}{{ m|default('.') }};{% endfor %}{% for r in rows %}{% for c in r %}{{ c }}{% endfor %}{% endfor %})",
              //-----------
              R"(10,-,30,.;-,1;.;50,-,2;70,-,90,-,.;12345678910)")
{
    params = {
        { "rows", ValuesList{ ValuesList{ 1, 2, 3 }, ValuesList{ 4 }, ValuesList{}, ValuesList{ 5, 6 }, ValuesList{ 7, 8, 9, 10 } } }
    };
}

// Map and list items of the caller's list are lent from one block of adapters per list
// (docs/tasks/0154): an item kept past the loop, read again by index or enumerated a second
// time stays the same item
// clang-format off
MULTISTR_TEST(ForLoopTest, LentItemsOfUserList,
R"({% set ns = namespace(m=none, l=none) %}{% for u in users %}{% set ns.m = u %}{% endfor %}{% for r in rows %}{% set ns.l = r %}{% endfor %}{{ ns.m.name }} {{ ns.l|join(',') }} {{ users[1] == (users|list)[1] }} {% for u in users %}{{ u.name }}{% endfor %} {% for r in rows %}{% for c in r %}{{ c }}{% endfor %}{% endfor %} {{ users|map(attribute='name')|join }})",
//-----------
R"(c 4,5 True abc 12345 abc)")
{
    params = {{"users", ValuesList{ValuesMap{{"name", "a"}}, ValuesMap{{"name", "b"}}, ValuesMap{{"name", "c"}}}},
              {"rows", ValuesList{Value(ValuesList{1, 2}), Value(ValuesList{3}), Value(ValuesList{4, 5})}}};
}
// clang-format on

// Items of the caller's list that outlive the loop and the list's adapter block (docs/tasks/0154): stored in a
// namespace, handed to macros and caller blocks, returned by filters, enumerated again. Outputs checked with Python Jinja2
// clang-format off
MULTISTR_TEST(ForLoopTest, LentItemsStoredInNamespace,
R"({% set ns = namespace(u=none, items=[], r=none) %}{% for u in users %}{% set ns.items = ns.items + [u] %}{% set ns.u = u %}{% endfor %}{% for r in rows %}{% set ns.r = r %}{% endfor %}{{ ns.u.name }}{{ ns.u.tags|join('-') }} {% for i in ns.items %}{{ i.name }}{{ i.tags|join('-') }};{% endfor %} {{ ns.r|join(',') }})",
//-----------
R"(c2-3 a0-1;b1-2;c2-3; 4,5)")
{
    params = {{"users", ValuesList{ValuesMap{{"name", "a"}, {"tags", ValuesList{0, 1}}}, ValuesMap{{"name", "b"}, {"tags", ValuesList{1, 2}}}, ValuesMap{{"name", "c"}, {"tags", ValuesList{2, 3}}}}},
              {"rows", ValuesList{Value(ValuesList{1, 2}), Value(ValuesList{3}), Value(ValuesList{4, 5})}}};
}

MULTISTR_TEST(ForLoopTest, LentItemsPassedToMacroAndCaller,
R"({% macro show(x) %}{{ x.name }}{{ x.tags|join('-') }}{% endmacro %}{% macro wrap(x) %}[{{ caller(x) }}]{% endmacro %}{% for u in users %}{{ show(u) }}{% call(v) wrap(u) %}{{ v.name }}{{ u.name }}{% endcall %}{% endfor %}{% for r in rows %}{% call(v) wrap(r) %}{{ v|join('+') }}{% endcall %}{% endfor %})",
//-----------
R"(a0-1[aa]b1-2[bb]c2-3[cc][1+2][3][4+5])")
{
    params = {{"users", ValuesList{ValuesMap{{"name", "a"}, {"tags", ValuesList{0, 1}}}, ValuesMap{{"name", "b"}, {"tags", ValuesList{1, 2}}}, ValuesMap{{"name", "c"}, {"tags", ValuesList{2, 3}}}}},
              {"rows", ValuesList{Value(ValuesList{1, 2}), Value(ValuesList{3}), Value(ValuesList{4, 5})}}};
}

MULTISTR_TEST(ForLoopTest, LentItemsReturnedByFilters,
R"({% set f = users|first %}{% set l = users|last %}{% set b = users|batch(2)|list %}{% set s = users|selectattr('name','ne','b')|list %}{{ f.name }}{{ l.name }}{{ b|length }}{{ b[1][0].name }}{{ b[0][1].tags|join('-') }}{{ s|map(attribute='name')|join }} {{ rows|first|join(',') }} {{ rows|last|join(',') }} {{ (rows|batch(2)|list)[1][0]|join(',') }} {% set ns = namespace(g=none) %}{% for g in users|batch(2) %}{% set ns.g = g %}{% endfor %}{{ ns.g|map(attribute='name')|join }}{{ ns.g[0].tags|join('-') }})",
//-----------
R"(ac2c1-2ac 1,2 4,5 4,5 c2-3)")
{
    params = {{"users", ValuesList{ValuesMap{{"name", "a"}, {"tags", ValuesList{0, 1}}}, ValuesMap{{"name", "b"}, {"tags", ValuesList{1, 2}}}, ValuesMap{{"name", "c"}, {"tags", ValuesList{2, 3}}}}},
              {"rows", ValuesList{Value(ValuesList{1, 2}), Value(ValuesList{3}), Value(ValuesList{4, 5})}}};
}

// More items than one block of adapters holds (256): the second block is used and the first stays valid
MULTISTR_TEST(ForLoopTest, LentItemsOfLongUserList,
R"({% for u in users %}{% endfor %}{{ users[300].name }} {{ users[0].name }} {{ users[255].name }} {{ users[256].name }} {{ users|length }} {% set ns = namespace(a=none, b=none) %}{% for u in users %}{% if loop.index == 257 %}{% set ns.a = u %}{% endif %}{% if loop.last %}{% set ns.b = u %}{% endif %}{% endfor %}{{ ns.a.name }} {{ ns.b.name }} {{ users|map(attribute='name')|join|length }})",
//-----------
R"(n300 n0 n255 n256 350 n256 n349 1290)")
{
    ValuesList users;
    for (int n = 0; n != 350; ++n)
        users.emplace_back(ValuesMap{{"name", "n" + std::to_string(n)}});
    params = {{"users", std::move(users)}};
}
// clang-format on

// A user callable keeps the items it is given: they are read after the render, when the loop and the list's
// adapters are gone
TEST(ForLoopLentItemsTest, KeptByUserCallable)
{
    std::vector<Value> kept;
    ValuesList users;
    for (int n = 0; n != 300; ++n)
    {
        users.push_back(n % 2 ? Value(ValuesMap{ { "name", "n" + std::to_string(n) }, { "tags", ValuesList{ n, n + 1 } } }) : Value(ValuesList{ n, "x" }));
    }

    Template tpl;
    ASSERT_TRUE(tpl.Load("{% for u in users %}{{ keep(u) }}{% endfor %}{{ keep(users) }}"));
    ValuesMap params = { { "users", users },
                         { "keep", UserCallable(
                                       [&kept](const UserCallableParams& p) {
                                           kept.push_back(p["v"]);
                                           return Value(std::string());
                                       },
                                       { ArgInfo{ "v" } }) } };
    EXPECT_EQ("", tpl.RenderAsString(params).value());
    EXPECT_EQ("", tpl.RenderAsString(params).value());
    ASSERT_EQ(602U, kept.size());

    Template reader;
    ASSERT_TRUE(reader.Load("{% if v is mapping %}{{ v.name }}{{ v.tags|join('-') }}{% else %}{{ v|join('-') }}{% endif %}"));
    Template length;
    ASSERT_TRUE(length.Load("{{ v|length }}"));
    for (size_t pass = 0; pass != 2; ++pass)
    {
        for (int n = 0; n != 300; ++n)
        {
            const std::string expected = n % 2 ? "n" + std::to_string(n) + std::to_string(n) + "-" + std::to_string(n + 1) : std::to_string(n) + "-x";
            EXPECT_EQ(expected, reader.RenderAsString(ValuesMap{ { "v", kept[(pass * 301) + static_cast<size_t>(n)] } }).value()) << n;
        }
        ASSERT_TRUE(kept[(pass * 301) + 300].IsList());
        EXPECT_EQ("300", length.RenderAsString(ValuesMap{ { "v", kept[(pass * 301) + 300] } }).value());
    }
}

// The bound methods and the classes among the globals print as in Python, in both character
// types; a cycle callable kept past its loop prints where the loop ended (docs/tasks/0305)
// clang-format off
MULTISTR_TEST(ForLoopTest, BoundMethodAndClassRepr,
              R"({% set ns = namespace(c=none) %}{% for x in 'ab' %}{{ loop.cycle }};{% set ns.c = loop.cycle %}{% endfor %}{{ ns.c }};{{ ns.c('x', 'y') }}|{{ [range, namespace] }})",
              R"(<bound method LoopContext.cycle of <LoopContext 1/2>>;<bound method LoopContext.cycle of <LoopContext 2/2>>;<bound method LoopContext.cycle of <LoopContext 2/2>>;y|[<class 'range'>, <class 'jinja2.utils.Namespace'>])")
// clang-format on
{
}

// clang-format off
MULTISTR_TEST(ForLoopTest, RecursiveLoop,
              R"(
{%set items=[
    {'name': 'root1', 'children': [
            {'name': 'child1_1'},
            {'name': 'child1_2'},
            {'name': 'child1_3'}
        ]},
    {'name': 'root2', 'children': [
            {'name': 'child2_1'},
            {'name': 'child2_2'},
            {'name': 'child2_3'}
        ]},
    {'name': 'root3', 'children': [
            {'name': 'child3_1'},
            {'name': 'child3_2'},
            {'name': 'child3_3'}
        ]}
    ] %}
{% for i in items recursive %}{{i.name}}({{ loop.depth }}-{{ loop.depth0 }}) -> {{loop(i.children)}}{% endfor %}
)",
              //---------
              "\n\nroot1(1-0) -> child1_1(2-1) -> child1_2(2-1) -> child1_3(2-1) -> root2(1-0) -> child2_1(2-1) -> child2_2(2-1) -> child2_3(2-1) -> root3(1-0) -> child3_1(2-1) -> child3_2(2-1) -> child3_3(2-1) -> ")
// clang-format on
{
}

MULTISTR_TEST(ForLoopTest, GenericListTest_Generator,
              R"(
{{ input[0] | pprint }}
{% for i in input %}>{{ i }}<{% endfor %}
{% for i in input %}>{{ i }}<{% else %}<empty>{% endfor %}
)",
              //----------
              R"(
Undefined
>10<>20<>30<>40<>50<>60<>70<>80<>90<
<empty>)")
{
    params = {
        { "input", jinja2::MakeGenericList([cur = 10]() mutable -> std::optional<Value> {
              if (cur > 90)
                  return std::optional<Value>();

              auto tmp = cur;
              cur += 10;
              return Value(tmp);
          }) }
    };
}

using ForLoopTestSingle = SubstitutionTestBase;

TEST_F(ForLoopTestSingle, GenericListTest_InputIterator)
{
    std::string source = R"(
{{ input[0] | pprint }}
{% for i in input %}>{{ i }}<{% endfor %}
{% for i in input %}>{{ i }}<{% else %}<empty>{% endfor %}
)";
    std::string sampleStr("10 20 30 40 50 60 70 80 90");
    std::istringstream is(sampleStr);

    ValuesMap params = {
        {"input", jinja2::MakeGenericList(std::istream_iterator<int>(is), std::istream_iterator<int>()) }
    };

    std::string expectedResult = R"(
Undefined
>10<>20<>30<>40<>50<>60<>70<>80<>90<
<empty>)";

    BasicTemplateRenderer::ExecuteTest<jinja2::Template>(source, expectedResult, params, "Narrow version");
}

TEST_F(ForLoopTestSingle, GenericListTest_ForwardIterator)
{
    std::string source = R"(
{{ input[0] | pprint }}
{% for i in input %}>{{ i }}<{% endfor %}
{% for i in input %}>{{ i }}<{% else %}<empty>{% endfor %}
)";
    std::forward_list<int> sampleList{10, 20, 30, 40, 50, 60, 70, 80, 90};

    ValuesMap params = {
        {"input", jinja2::MakeGenericList(begin(sampleList), end(sampleList)) }
    };

    std::string expectedResult = R"(
Undefined
>10<>20<>30<>40<>50<>60<>70<>80<>90<
>10<>20<>30<>40<>50<>60<>70<>80<>90<)";

    PerformBothTests(source, expectedResult, params);
}

TEST_F(ForLoopTestSingle, GenericListTest_RandomIterator)
{
    std::string source = R"(
{{ input[0] | pprint }}
{% for i in input %}>{{ i }}<{% endfor %}
{% for i in input %}>{{ i }}<{% else %}<empty>{% endfor %}
)";
    std::array<int, 9> sampleList{10, 20, 30, 40, 50, 60, 70, 80, 90};

    ValuesMap params = {
        {"input", jinja2::MakeGenericList(begin(sampleList), end(sampleList)) }
    };

    std::string expectedResult = R"(
10
>10<>20<>30<>40<>50<>60<>70<>80<>90<
>10<>20<>30<>40<>50<>60<>70<>80<>90<)";

    PerformBothTests(source, expectedResult, params);
}

// A loop entered again reuses the frame, enumerator and scope of its last run
// (docs/tasks/0133): nothing of one run may show in the next
TEST_F(ForLoopTestSingle, ReenteredLoopStartsClean)
{
    ValuesMap params = {
        { "rows", ValuesList{ ValuesList{ 1, 2, 3 }, ValuesList{ 4 }, ValuesList{}, ValuesList{ 5, 6 } } },
        { "oddRows", ValuesList{ ValuesList{ 1, 2, 3 }, ValuesList{ 4, 6 }, ValuesList{ 5 } } },
        { "dicts", ValuesList{ ValuesMap{ { "a", 1 }, { "b", 2 } }, ValuesMap{ { "c", 3 } } } },
        { "c", 5 },
    };
    const std::pair<std::string, std::string> cases[] = {
        // Lists of other lengths, and an empty one, through the reused enumerator
        { "{% for row in rows %}[{% for c in row %}{{ loop.index }}/{{ loop.length }}:{{ c }}{% if not loop.last %},{% endif %}{% else %}E{% endfor %}]{% endfor %}",
          "[1/3:1,2/3:2,3/3:3][1/1:4][E][1/2:5,2/2:6]" },
        // A loop kept past its run keeps its state; the next run gets another frame
        { "{% set ns = namespace() %}{% for i in [1, 2] %}{% for j in [10, 20, 30] %}{% if i == 1 %}{% set ns.x = loop %}{% endif %}{{ loop.index }}{% endfor %};{% endfor %}{{ ns.x.length }}{{ ns.x.index }}{{ ns.x.previtem }}",
          "123;123;3320" },
        // The names another loop left in a reused frame are not seen
        { "{% for i in [1] %}{% for c in [7] %}{% endfor %}{% endfor %}{% for i in [1] %}{% for d in [8] %}{{ c }}{% endfor %}{% endfor %}", "5" },
        { "{% set c = 'outer' %}{% for r in [[1], [2]] %}{% for c in r %}{{ c }}{% endfor %}{{ c }};{% endfor %}{{ c }}", "1outer;2outer;outer" },
        // Unpacking into the scope kept between runs
        { "{% for r in [[[1, 2, 3]], [[4, 5, 6], [7, 8, 9]]] %}{% for a, b, c in r %}{{ a }}{{ b }}{{ c }}{% endfor %};{% endfor %}", "123;456789;" },
        { "{% for r in dicts %}{% for k, v in r | dictsort %}{{ k }}={{ v }} {% endfor %};{% endfor %}", "a=1 b=2 ;c=3 ;" },
        // loop.changed() starts over in each run
        { "{% for r in [[1, 1], [1, 2]] %}{% for c in r %}{{ loop.changed(c) }} {% endfor %};{% endfor %}", "True False ;True True ;" },
        // A filtered loop, which makes its own enumerator
        { "{% for r in oddRows %}{% for c in r if c is odd %}{{ c }}{% else %}-{% endfor %};{% endfor %}", "13;-;5;" },
        // A recursive loop runs in more than one frame of the same loop at once
        { "{% for n in [[1, [2, [3]]], [4]] recursive %}<{% if n is sequence %}{{ loop(n) }}{% else %}{{ n }}{{ loop.depth }}{% endif %}>{% endfor %}",
          "<<12><<23><<34>>>><<42>>" },
    };
    for (const auto& [source, expected] : cases)
    {
        SCOPED_TRACE(source);
        PerformBothTests(source, expected, params);
    }
}

// A loop left by an error is not reused half-run: the next render starts clean
TEST_F(ForLoopTestSingle, LoopLeftByErrorIsNotReused)
{
    Template tpl;
    ASSERT_TRUE(tpl.Load("{% for r in rows %}{% for c in r %}{{ c }}{{ 1 // c }}{% endfor %};{% endfor %}").has_value());
    ValuesMap failing = {
        { "rows", ValuesList{ ValuesList{ 1, 2 }, ValuesList{ 0 } } }
    };
    // ZeroDivisionError in Python, an error here too, raised in the middle of the inner loop
    ASSERT_FALSE(tpl.RenderAsString(failing).has_value());
    ValuesMap params = {
        { "rows", ValuesList{ ValuesList{ 1, 2 }, ValuesList{ 3 } } }
    };
    auto result = tpl.RenderAsString(params);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("1120;30;", result.value());
}

// Filtered loops fetch lazily, as Python does: the filter runs for an item just before
// the body that needs it, and one item ahead only when loop.last or loop.length asks.
TEST(ForLoopFilterOrderTest, FilterSideEffectsRunInPythonOrder)
{
    std::string log;
    auto f = UserCallable(
        [&log](const UserCallableParams& p) {
            auto x = p["x"].As<int64_t>();
            log += "f" + std::to_string(x) + " ";
            return Value(x % 2 == 1);
        },
        { ArgInfo{ "x" } });
    auto b = UserCallable(
        [&log](const UserCallableParams& p) {
            log += "b" + std::to_string(p["x"].As<int64_t>()) + " ";
            return Value(std::string());
        },
        { ArgInfo{ "x" } });
    struct Case
    {
        std::string tpl;
        ValuesList xs;
        std::string out;
        std::string log;
    };
    const Case cases[] = {
        { "{% for x in xs if f(x) %}{{ b(x) }}{% endfor %}", { 1, 2, 3, 4, 5 }, "", "f1 b1 f2 f3 b3 f4 f5 b5 " },
        { "{% for x in xs if f(x) %}{{ b(x) }}{{ loop.last }}{% endfor %}", { 1, 2, 3, 4, 5 }, "FalseFalseTrue", "f1 b1 f2 f3 b3 f4 f5 b5 " },
        { "{% for x in xs if f(x) %}{{ loop.last }}{{ b(x) }}{% endfor %}", { 1, 2, 3 }, "FalseTrue", "f1 f2 f3 b1 b3 " },
        { "{% for x in xs if f(x) %}{{ b(x) }}{% if loop.first %}{{ loop.length }}{% endif %}{% endfor %}", { 1, 2, 3, 4, 5 }, "3", "f1 b1 f2 f3 f4 f5 b3 b5 " },
        { "{% for x in xs if f(x) %}{{ b(x) }}{% if x == 3 %}{% break %}{% endif %}{% endfor %}", { 1, 2, 3, 4, 5 }, "", "f1 b1 f2 f3 b3 " },
        { "{% for x in xs if f(x) %}{{ b(x) }}{% else %}E{% endfor %}", { 2, 4 }, "E", "f2 f4 " },
        { "{% for y in [10, 20] %}{% for x in xs if f(x) %}{{ b(x + y) }}{% endfor %}{% endfor %}", { 1, 2, 3 }, "", "f1 b11 f2 f3 b13 f1 b21 f2 f3 b23 " },
    };
    Settings settings;
    settings.extensions.loopControls = true;
    TemplateEnv env;
    env.SetSettings(settings);
    for (const auto& c : cases)
    {
        log.clear();
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load(c.tpl).has_value()) << c.tpl;
        auto result = tpl.RenderAsString({ { "xs", c.xs }, { "f", f }, { "b", b } });
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_EQ(c.out, result.value()) << c.tpl;
        EXPECT_EQ(c.log, log) << c.tpl;
    }
}

// A walk over a dict the host passed stays on the host's items when the template changes the dict, which changes a
// copy the template makes of it (docs/tasks/0538). Python, whose dict is the host's, reads the change; the results
// below are the same in both, since the changes keep the keys and come after the value is read
TEST(ForLoopHostDictTest, ChangedWhileItsViewIsWalked)
{
    const struct
    {
        const char* tpl;
        const char* out;
    } cases[] = {
        { R"({% for k, v in hd.items() %}{{ k }}{{ v }}{% do hd.update({"a": 7}) %}{% endfor %})", "a1b2c3" },
        { R"({% for k in hd.keys() %}{% do hd.update({"a": 7}) %}{{ k }}{% endfor %})", "abc" },
        { R"({% for v in hd.values() %}{% do hd.setdefault("a", 1) %}{{ v }}{% endfor %})", "123" },
        { R"({% set it = hd.items() %}{% for k, v in it %}{% do hd.update({"c": 9}) %}{{ k }}{% endfor %})", "abc" },
        { R"({% for k in hd %}{% do hd.update({"b": 5}) %}{{ k }}{% endfor %})", "abc" },
    };
    Settings settings;
    settings.extensions.doStatement = true;
    TemplateEnv env;
    env.SetSettings(settings);
    for (const auto& c : cases)
    {
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load(c.tpl).has_value()) << c.tpl;
        auto result = tpl.RenderAsString({ { "hd", ValuesMap{ { "a", 1 }, { "b", 2 }, { "c", 3 } } } });
        ASSERT_TRUE(result.has_value()) << c.tpl << ": " << result.error().ToString();
        EXPECT_EQ(c.out, result.value()) << c.tpl;
    }
}

// A loop over two names that walks dict.items() and whose body does not name `loop` takes each key and value from the
// walk, without making the pair (docs/tasks/0673). It renders, and fails, as the walk that makes the pairs does: a
// filter (`if true`) or a body that unpacks the item itself takes that walk
TEST(ForLoopPairWalkTest, RendersAsTheWalkThatMakesPairs)
{
    const char* const dicts[] = { "hd", "hv", "td", "ed" };
    const char* const bodies[] = {
        "{{ k }}={{ v }};",
        "{% do D.update({'a': 7}) %}{{ k }}={{ v }};",
        "{{ k }}={{ v }};{% do D.update({'b': 8}) %}",
        "{% do D.update({'z': 1}) %}{{ k }};",
        "{{ k }};{% do D.pop('b', none) %}",
        "{% if k == 'b' %}{% break %}{% endif %}{{ k }};",
        "{% if k == 'a' %}{% continue %}{% endif %}{{ k }};",
        "{% set k = 'x' %}{{ k }}{{ v }};",
        "{% set ns.last = v %}{% set ns.keys = ns.keys + [k] %}",
        "{% macro m() %}{{ k }}{{ v }}{% endmacro %}{% set ns.m = m %}{{ m() }};",
        "{% include 'inc' %}",
    };
    Settings settings;
    settings.extensions.doStatement = true;
    settings.extensions.loopControls = true;
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("inc", "[{{ k }}{{ v }}{{ loop is defined }}]");
    TemplateEnv env;
    env.SetSettings(settings);
    env.AddFilesystemHandler({}, fs);
    const auto render = [&env](const std::string& source) {
        Template tpl(&env);
        if (auto loaded = tpl.Load(source); !loaded)
        {
            return "load: " + loaded.error().ToString();
        }
        auto result = tpl.RenderAsString({ { "hd", ValuesMap{ { "a", 1 }, { "b", 2 }, { "c", 3 } } },
                                           { "hv", ValuesMap{ { "a", ValuesList{ 1, 2 } }, { "b", ValuesMap{ { "x", 1 } } } } },
                                           { "ed", ValuesMap{} } });
        if (result)
        {
            return result.value();
        }
        // The message, without the template's text around the place
        const auto message = result.error().ToString();
        return "error: " + message.substr(0, message.find('\n'));
    };
    const auto replace = [](std::string text, const std::string& from, const std::string& to) {
        for (auto pos = text.find(from); pos != std::string::npos; pos = text.find(from, pos + to.size()))
        {
            text.replace(pos, from.size(), to);
        }
        return text;
    };
    for (const char* dict : dicts)
    {
        for (const char* bodyText : bodies)
        {
            const auto body = replace(bodyText, "D", dict);
            const std::string head = "{% set td = {'a': 1, 'b': 2, 'c': 3} %}{% set ns = namespace(last=none, keys=[], m=none) %}";
            const std::string tail = "{% else %}E{% endfor %}|{{ ns.last }}{{ ns.keys }}{{ ns.m() if ns.m else '' }}|{{ k }}";
            const auto loop = [&head, &tail, &body](const std::string& header) {
                std::string text = head;
                text += header;
                text += body;
                text += tail;
                return text;
            };
            const std::string items = std::string(dict) + ".items()";
            const auto pairs = render(loop("{% for k, v in " + items + " %}"));
            const auto filtered = render(loop("{% for k, v in " + items + " if true %}"));
            const auto unpacked = render(loop("{% for p in " + items + " %}{% set k, v = p %}"));
            EXPECT_EQ(filtered, pairs) << dict << ": " << body;
            EXPECT_EQ(unpacked, pairs) << dict << ": " << body;
        }
    }
}

// The pair walk binds the names in turn, as the unpacking of a pair does; it is not taken where the body can reach
// `loop` (docs/tasks/0673)
TEST(ForLoopPairWalkTest, NamesAndLoop)
{
    const struct
    {
        const char* tpl;
        const char* out;
    } cases[] = {
        { "{% for k, k in hd.items() %}{{ k }}{% endfor %}", "123" },
        { "{% for k, v in hd.items() %}{{ loop.previtem }};{% endfor %}", ";('a', 1);('b', 2);" },
        { "{% for k, v in hd.items() %}{{ k }}{{ loop.nextitem }};{% endfor %}", "a('b', 2);b('c', 3);c;" },
        { "{% for k, v in hd.items() if v > 1 %}{{ k }}{% endfor %}", "bc" },
        { "{% for k, v in hd.items() %}{{ k }}{% if loop.last %}!{% endif %}{% endfor %}", "abc!" },
        { "{% for k, v in hd.items() %}{% for a, b in hd.items() %}{{ k }}{{ b }}{% endfor %};{% endfor %}", "a1a2a3;b1b2b3;c1c2c3;" },
    };
    TemplateEnv env;
    for (const auto& c : cases)
    {
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load(c.tpl).has_value()) << c.tpl;
        auto result = tpl.RenderAsString({ { "hd", ValuesMap{ { "a", 1 }, { "b", 2 }, { "c", 3 } } } });
        ASSERT_TRUE(result.has_value()) << c.tpl << ": " << result.error().ToString();
        EXPECT_EQ(c.out, result.value()) << c.tpl;
    }
}

// Host code that gets the context finds `loop` there, though the body does not name it, and may peek at the walk
// (loop.last, loop.nextitem) or read the item before (loop.previtem): a body that can hand the context to host code (a
// call, a filter, an include, a block, finalize) keeps the walk that makes pairs (docs/tasks/0673)
TEST(ForLoopPairWalkTest, HostCodeReadsLoopFromTheContext)
{
    const auto peek = UserCallable(
        [](const UserCallableParams& params) {
            const auto* context = params.context.GetIf<GenericMap>();
            const auto loop = context ? context->GetAccessor()->GetValueByName("loop") : Value();
            const auto* map = loop.GetIf<GenericMap>();
            return map ? map->GetAccessor()->GetValueByName(params["what"].AsString()) : Value(std::string("noloop"));
        },
        { ArgInfo(ArgInfo::Context), ArgInfo("what") });
    const char* const bodies[] = {
        "{{ k }}{{ peek('last') }};",
        "{{ k }}{{ peek('nextitem') }};",
        "{{ k }}{{ peek('previtem') }};",
        "{{ k }}{% include 'inc' %};",
        "{% macro m() %}{{ peek('last') }}{% endmacro %}{{ k }}{{ m() }};",
        "{% filter upper %}{{ k }}{{ peek('last') }}{% endfilter %};",
        "{% set x %}{{ peek('last') }}{% endset %}{{ k }}{{ x }};",
    };
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("inc", "[{{ peek('last') }}]");
    TemplateEnv env;
    env.AddFilesystemHandler({}, fs);
    env.AddGlobal("peek", peek);
    const ValuesMap data{ { "hd", ValuesMap{ { "a", 1 }, { "b", 2 }, { "c", 3 } } } };
    for (const char* body : bodies)
    {
        for (const char* dict : { "hd", "{'a': 1, 'b': 2, 'c': 3}" })
        {
            const std::string head = std::string("{% for k, v in ") + dict + ".items()";
            Template pairs(&env);
            Template filtered(&env);
            ASSERT_TRUE(pairs.Load(head + " %}" + body + "{% endfor %}").has_value()) << body;
            ASSERT_TRUE(filtered.Load(head + " if true %}" + body + "{% endfor %}").has_value()) << body;
            const auto expected = filtered.RenderAsString(data);
            ASSERT_TRUE(expected.has_value()) << body << ": " << expected.error().ToString();
            EXPECT_EQ(expected.value(), pairs.RenderAsString(data).value_or("error")) << dict << ": " << body;
        }
    }

    // finalize that takes the context is host code every `{{ }}` of the body runs
    Settings settings;
    settings.finalize = UserCallable(
        [](const UserCallableParams& params) {
            const auto* context = params.context.GetIf<GenericMap>();
            const auto loop = context ? context->GetAccessor()->GetValueByName("loop") : Value();
            if (const auto* map = loop.GetIf<GenericMap>())
            {
                // A peek at the next item, which a walk that does not keep its items would lose
                (void)map->GetAccessor()->GetValueByName("last");
            }
            return params["value"];
        },
        { ArgInfo(ArgInfo::Context), ArgInfo("value") });
    TemplateEnv finalizing;
    finalizing.SetSettings(settings);
    Template tpl(&finalizing);
    ASSERT_TRUE(tpl.Load("{% for k, v in hd.items() %}{{ k }}{% endfor %}").has_value());
    const ValuesMap four{ { "hd", ValuesMap{ { "a", 1 }, { "b", 2 }, { "c", 3 }, { "d", 4 } } } };
    EXPECT_EQ("abcd", tpl.RenderAsString(four).value_or("error"));
}

// A host mapping that cannot calculate its size (IMapItemAccessor::GetSize gives the largest size_t) walks as it did
// before its loop took a keys view (docs/tasks/0688): the template's copy of it is checked against the entries walked
TEST(ForLoopHostDictTest, SizeNotCalculable)
{
    struct Map final : IMapItemAccessor
    {
        std::vector<std::pair<std::string, int64_t>> entries{ { "a", 1 }, { "b", 2 }, { "c", 3 } };
        [[nodiscard]] bool IsEqual(const IComparable& other) const override { return &other == this; }
        [[nodiscard]] size_t GetSize() const override { return std::numeric_limits<size_t>::max(); }
        [[nodiscard]] std::optional<Value> Find(std::string_view name) const override
        {
            for (const auto& [key, value] : entries)
            {
                if (key == name)
                {
                    return Value(value);
                }
            }
            return std::nullopt;
        }
        [[nodiscard]] std::vector<std::string> GetKeys() const override
        {
            std::vector<std::string> keys;
            keys.reserve(entries.size());
            for (const auto& entry : entries)
            {
                keys.push_back(entry.first);
            }
            return keys;
        }
    };
    const struct
    {
        const char* tpl;
        const char* out;
    } cases[] = {
        { "{% for k in hd %}{{ k }}{{ loop.length }};{% endfor %}", "a3;b3;c3;" },
        { "{% for k in hd %}{% do hd.update({'a': 7}) %}{{ k }}{% endfor %}", "abc" },
        { "{% for k, v in hd.items() %}{% do hd.update({'b': 7}) %}{{ k }}{{ v }}{% endfor %}", "a1b7c3" },
        { "{% for k in hd %}{% do hd.update({'z': 7}) %}{{ k }}{% endfor %}", "error" },
    };
    Settings settings;
    settings.extensions.doStatement = true;
    TemplateEnv env;
    env.SetSettings(settings);
    for (const auto& c : cases)
    {
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load(c.tpl).has_value()) << c.tpl;
        EXPECT_EQ(c.out, tpl.RenderAsString({ { "hd", GenericMap(std::make_shared<Map>()) } }).value_or("error")) << c.tpl;
    }
}
