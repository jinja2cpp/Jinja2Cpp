#include "../src/expression_evaluator.h"
#include "../src/load_settings.h"
#include "../src/name_resolver.h"
#include "../src/node_arena.h"
#include "../src/template_parser.h"

#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>

#include "gtest/gtest.h"

#include <cstddef>
#include <string>
#include <utility>

using namespace jinja2;

// Which names a render reads from slots (docs/design/0117-name-slots-plan.md, phase P1).
// Each name expression made inside a loop is listed in source order as name:slot, or
// name:- when it stays a lookup by name; names outside every loop are lookups and not listed

// The parser is internal to the library, so these tests run against the static one only
#ifndef JINJA2CPP_LINK_AS_SHARED
namespace
{
std::string ResolveNames(const std::string& source)
{
    NodeArena nodes;
    TemplateEnv env;
    detail::LoadSettings settings{ env.GetSettings() };
    // The parser keeps a reference to its name (Clang Lifetime Safety, docs/tasks/0345)
    const std::string templateName = "test";
    TemplateParser<char> parser(&source, settings, &env, templateName, nodes);
    auto result = parser.Parse();
    if (!result)
    {
        return "parse error";
    }
    std::string names;
    for (const auto& use : parser.GetNames().Uses())
    {
        const auto& name = nodes[use.first];
        if (!names.empty())
        {
            names += ' ';
        }
        names += std::string(name.GetName(nodes)) + ':' + (name.GetSlot().IsDynamic() ? std::string("-") : std::to_string(name.GetSlot().value));
    }
    return names;
}
} // namespace

struct NameResolverCase
{
    const char* source;
    const char* names;
};

class NameResolverTest : public testing::TestWithParam<NameResolverCase>
{
};

TEST_P(NameResolverTest, Resolve)
{
    const auto& param = GetParam();
    EXPECT_EQ(param.names, ResolveNames(param.source)) << param.source;
}

// clang-format off
INSTANTIATE_TEST_SUITE_P(Slots, NameResolverTest, testing::Values(
    NameResolverCase{ "{% for x in xs %}{{ x }}{{ loop }}{{ y }}{% endfor %}{{ x }}", "x:1 loop:0 y:-" },
    NameResolverCase{ "{% for k, v in d %}{{ k }}{{ v }}{% endfor %}", "k:1 v:2" },
    NameResolverCase{ "{% for x in xs %}{% for y in x %}{{ x }}{{ y }}{{ loop }}{% endfor %}{% endfor %}", "x:1 x:1 y:3 loop:2" },
    NameResolverCase{ "{% for x in xs %}{% endfor %}{% for y in ys %}{{ y }}{% endfor %}", "y:1" },
    NameResolverCase{ "{% for x in xs if x > n %}{{ x }}{% endfor %}", "x:2 n:- x:1" },
    NameResolverCase{ "{% for x in xs if loop %}{{ x }}{% endfor %}", "loop:- x:1" },
    NameResolverCase{ "{% for x in xs %}{% for x in x %}{{ x }}{% endfor %}{% endfor %}", "x:1 x:3" },
    NameResolverCase{ "{% for x in xs %}{% set x %}a{% endset %}{{ x }}{% endfor %}", "x:-" },
    NameResolverCase{ "{% for x in xs %}{% set x = 1 %}{{ x }}{% endfor %}", "x:-" },
    NameResolverCase{ "{% for x in xs %}{{ x }}{% set x = 1 %}{% endfor %}", "x:-" },
    NameResolverCase{ "{% for x in xs %}{% with x = 1 %}{{ x }}{% endwith %}{{ x }}{% endfor %}", "x:- x:1" },
    NameResolverCase{ "{% for x in xs %}{% filter upper %}{% set x = 1 %}{{ x }}{% endfilter %}{{ x }}{% endfor %}", "x:- x:1" },
    NameResolverCase{ "{% for x in xs %}{{ x }}{% else %}{{ x }}{% endfor %}", "x:1" },
    NameResolverCase{ "{% for x in xs recursive %}{{ x }}{{ loop(x) }}{% endfor %}", "" },
    NameResolverCase{ "{% for x in xs recursive %}{% for y in x %}{{ y }}{% endfor %}{% endfor %}", "" },
    NameResolverCase{ "{% for x in xs %}{% macro m(a=x) %}{{ a }}{{ x }}{% endmacro %}{{ m() }}{% endfor %}", "a:0 x:- m:-" },
    NameResolverCase{ "{% macro m(a) %}{% for x in a %}{{ x }}{{ a }}{% endfor %}{% endmacro %}", "a:0 x:2 a:0" },
    NameResolverCase{ "{% for x in xs %}{% call m() %}{{ x }}{% endcall %}{% endfor %}", "m:- x:-" },
    NameResolverCase{ "{% for x in xs %}{% block b %}{{ x }}{% endblock %}{% endfor %}", "" },
    NameResolverCase{ "{% for x in xs %}{% set ns.x = 1 %}{{ x }}{% endfor %}", "x:1" },
    NameResolverCase{ "{% for (a, (b, c)) in xs %}{{ a }}{{ b }}{{ c }}{% endfor %}", "a:1 b:2 c:3" },
    NameResolverCase{ "{% for x in xs %}{% import 'a' as x %}{{ x }}{% endfor %}", "x:-" },
    NameResolverCase{ "{% for x in xs %}{% from 'a' import y as x %}{{ x }}{% endfor %}", "x:-" },
    NameResolverCase{ "{% for x in xs %}{% for y in ys %}{{ y }}{% endfor %}{% for z in zs %}{{ z }}{% endfor %}{% endfor %}", "ys:- y:3 zs:- z:3" },
    NameResolverCase{ "{% macro m(a, b) %}{{ b }}{{ a }}{{ c }}{% endmacro %}", "b:1 a:0 c:-" },
    NameResolverCase{ "{% macro m(a) %}{{ caller() }}{{ varargs }}{{ kwargs }}{{ a }}{% endmacro %}", "caller:1 varargs:3 kwargs:2 a:0" },
    NameResolverCase{ "{% macro m(a) %}{{ a }}{% set a = 1 %}{{ a }}{% endmacro %}", "a:- a:-" },
    NameResolverCase{ "{% macro m(a) %}{% if a %}{% set a = 1 %}{% endif %}{{ a }}{% endmacro %}", "a:- a:-" },
    NameResolverCase{ "{% macro m(a) %}{% for x in a %}{% set a = x %}{% endfor %}{{ a }}{% endmacro %}", "a:0 x:2 a:0" },
    NameResolverCase{ "{% macro m(a) %}{% macro n(b) %}{{ a }}{{ b }}{% endmacro %}{{ n(a) }}{% endmacro %}", "a:- b:0 n:- a:0" },
    NameResolverCase{ "{% macro m(a) %}{% with b = a %}{{ a }}{{ b }}{% endwith %}{% endmacro %}", "a:0 a:0 b:-" },
    NameResolverCase{ "{% macro m(a=b, b=1) %}{{ a }}{{ b }}{% endmacro %}", "a:0 b:1" },
    NameResolverCase{ "{% call(item) m() %}{{ item }}{{ x }}{% endcall %}", "item:0 x:-" }));
// clang-format on

// Name reads after many `set`s in one body load in time linear in the template, which may be untrusted
// (docs/tasks/0592): each read searched the body's stores, 30000 sets and 30000 reads 900 million of them
TEST(NameResolverLoadTest, ReadsAfterManySetsLookAtFewStores)
{
    const int count = 30000;
    std::string source = "{% for x in xs %}";
    for (int i = 0; i != count; ++i)
    {
        source += "{% set s" + std::to_string(i) + " = 1 %}";
    }
    for (int i = 0; i != count; ++i)
    {
        source += "{{ q }}";
    }
    source += "{% endfor %}";
    NodeArena nodes;
    TemplateEnv env;
    detail::LoadSettings settings{ env.GetSettings() };
    const std::string templateName = "test";
    TemplateParser<char> parser(&source, settings, &env, templateName, nodes);
    ASSERT_TRUE(parser.Parse().has_value());
    // A read looks once in each frame around it
    EXPECT_LE(parser.GetNames().StoresScanned(), std::size_t{ 4 } * count);
}

// A tuple of many names and namespace attributes loads in time linear in its length (docs/tasks/0658): each
// attribute searched the names stored before it
TEST(NameResolverLoadTest, TupleOfManyNamesAndAttributesLooksAtEachStoreOnce)
{
    const int count = 30000;
    std::string source = "{% set ";
    for (int i = 0; i != count; ++i)
    {
        source += "n" + std::to_string(i) + ",";
    }
    for (int i = 0; i != count; ++i)
    {
        source += "n" + std::to_string(i) + ".v,";
    }
    source += "z = 1 %}";
    NodeArena nodes;
    TemplateEnv env;
    detail::LoadSettings settings{ env.GetSettings() };
    const std::string templateName = "test";
    TemplateParser<char> parser(&source, settings, &env, templateName, nodes);
    ASSERT_TRUE(parser.Parse().has_value());
    // Each name goes into the map once, and every name is looked at
    EXPECT_GE(parser.GetNames().StoresScanned(), std::size_t{ 1 } * count);
    EXPECT_LE(parser.GetNames().StoresScanned(), std::size_t{ 2 } * count);
}

// ... also when it stores one name many times (verifier of 0658: the map holds a repeated name once)
TEST(NameResolverLoadTest, TupleOfRepeatedNameAndAttributesLooksAtEachStoreOnce)
{
    const int count = 30000;
    std::string source = "{% set ";
    for (int i = 0; i != count; ++i)
    {
        source += "a,";
    }
    for (int i = 0; i != count; ++i)
    {
        source += "b.v,";
    }
    source += "z = 1 %}";
    NodeArena nodes;
    TemplateEnv env;
    detail::LoadSettings settings{ env.GetSettings() };
    const std::string templateName = "test";
    TemplateParser<char> parser(&source, settings, &env, templateName, nodes);
    ASSERT_TRUE(parser.Parse().has_value());
    EXPECT_GE(parser.GetNames().StoresScanned(), std::size_t{ 1 } * count);
    EXPECT_LE(parser.GetNames().StoresScanned(), std::size_t{ 2 } * count);
}

// With many stores, the index finds the same ones as the search (a body of more than 64 stores)
TEST(NameResolverLoadTest, ManyStoresResolveAsFew)
{
    std::string sets;
    for (int i = 0; i != 70; ++i)
    {
        sets += "{% set s" + std::to_string(i) + " = 1 %}";
    }
    const std::string body = "{{ x }}{% for y in x %}{{ y }}{{ s3 }}{% set y = 2 %}{{ y }}{% endfor %}{% macro m(a) %}{{ a }}{% set a = 1 %}{% endmacro %}{% macro n(b) %}{{ b }}{{ s5 }}{% endmacro %}";
    EXPECT_EQ(ResolveNames("{% for x in xs %}{% set s3 = 1 %}" + body + "{% endfor %}"), ResolveNames("{% for x in xs %}" + sets + body + "{% endfor %}"));
}
namespace
{
// Parses `source` and gives the resolver's counts of work: the reads and the stores and binders it looked at
std::pair<std::size_t, std::size_t> LoadWork(const std::string& source)
{
    NodeArena nodes;
    TemplateEnv env;
    detail::LoadSettings settings{ env.GetSettings() };
    const std::string templateName = "test";
    TemplateParser<char> parser(&source, settings, &env, templateName, nodes);
    EXPECT_TRUE(parser.Parse().has_value());
    return { parser.GetNames().EntryWork(), parser.GetNames().StoresScanned() };
}

// `depth` nested macros that each end with a `set` of the name that `reads` name expressions in the innermost read
std::string NestedSetsAroundReads(int depth, int reads)
{
    std::string source;
    for (int i = 0; i != depth; ++i)
    {
        source += "{% macro m" + std::to_string(i) + "() %}";
    }
    for (int i = 0; i != reads; ++i)
    {
        source += "{{ a }}";
    }
    for (int i = 0; i != depth; ++i)
    {
        source += "{% set a = 1 %}{% endmacro %}";
    }
    return source;
}

// A macro of `count` parameters, which a macro inside reads, and `count` other stores
std::string ManyParamsAndStores(int count)
{
    std::string source = "{% macro m(";
    for (int i = 0; i != count; ++i)
    {
        source += (i == 0 ? "p" : ", p") + std::to_string(i);
    }
    source += ") %}{% macro n() %}";
    for (int i = 0; i != count; ++i)
    {
        source += "{{ p" + std::to_string(i) + " }}{{ s" + std::to_string(i) + " }}";
    }
    source += "{% endmacro %}";
    for (int i = 0; i != count; ++i)
    {
        source += "{% set s" + std::to_string(i) + " = 1 %}{% set p" + std::to_string(i) + " = 1 %}";
    }
    source += "{% endmacro %}";
    return source;
}
} // namespace

// Reads in nested frames that each store the name after them load in time linear in the template (docs/tasks/0676):
// each frame that ended walked every read inside it, 240 frames around 100000 reads took seconds
TEST(NameResolverLoadTest, ReadsInsideNestedStoresAreWalkedOnce)
{
    const int depth = 200;
    const int reads = 20000;
    const auto work = LoadWork(NestedSetsAroundReads(depth, reads));
    EXPECT_LE(work.first, std::size_t{ 8 } * (reads + depth));
    // Twice the reads, twice the work
    const auto twice = LoadWork(NestedSetsAroundReads(depth, 2 * reads));
    EXPECT_LE(twice.first, std::size_t{ 8 } * ((2 * reads) + depth));
}

// The stores of a macro of many parameters are each looked up in its parameters by hash (docs/tasks/0676): a search
// of the parameters for each store took 0.67 s for 10000 of each
TEST(NameResolverLoadTest, StoresOfManyParamsLookUpEachOnce)
{
    const int count = 10000;
    const auto work = LoadWork(ManyParamsAndStores(count));
    EXPECT_LE(work.first, std::size_t{ 8 } * count);
}
// Past the scans' budget an index finds the reads of entry bindings (docs/tasks/0676): it binds the same names as the
// scan. Nested macros that each store a name read many times inside, never called, use up the budget first
TEST(NameResolverLoadTest, IndexedReadsBindAsScanned)
{
    const std::string padding = NestedSetsAroundReads(12, 3000);
    // Each with its render by Python Jinja2 at the pinned version, v=5
    const std::pair<const char*, const char*> cases[] = {
        std::pair{ "{% macro m() %}{% macro n() %}[{{ v }}]{% endmacro %}{{ n() }}{% set v = 1 %}{% endmacro %}{{ m() }}", "[]" },
        std::pair{ "{% macro m() %}[{{ v }}]{% macro n() %}[{{ v }}]{% endmacro %}{{ n() }}{% set v = 1 %}{% endmacro %}{{ m() }}", "[5][5]" },
        std::pair{ "{% for x in [1] %}{% block b %}[{{ v }}]{% endblock %}{% set v = 1 %}{% endfor %}", "[5]" },
        std::pair{ "{% for x in [1] %}{% for y in [2] %}{% block c %}{% for z in [3] %}[{{ v }}]{% endfor %}{% endblock %}{% endfor %}{% set v = 1 %}{% endfor %}", "[5]" },
        std::pair{ "{% for x in [1] %}{% for y in [2] %}[{{ v }}]{% endfor %}{% set v = 1 %}{% endfor %}", "[]" },
        std::pair{ "{% for x in [1] %}{% for y in [2] %}[{{ v }}]{% endfor %}{% if x %}{% set v = 1 %}{% endif %}{% endfor %}", "[5]" },
        std::pair{ "{% macro m(y=v) %}[{{ y }}]{% set v = 2 %}{% endmacro %}{{ m() }}", "[5]" },
        std::pair{ "{% macro m(y=v) %}[{{ y }}]{% macro n() %}[{{ v }}]{% endmacro %}{{ n() }}{% set v = 2 %}{% endmacro %}{{ m() }}", "[5][5]" },
        std::pair{ "{% macro m() %}{% macro n(y=v) %}[{{ y }}]{% endmacro %}{{ n() }}{% set v = 2 %}{% endmacro %}{{ m() }}", "[]" },
        std::pair{ "{% macro m() %}{% with w = 1 %}[{{ v }}]{% endwith %}{% set v = 1 %}{% endmacro %}{{ m() }}", "[]" },
        std::pair{ "{% macro m() %}{% call(item) k() %}[{{ v }}{{ item }}]{% endcall %}{% set v = 1 %}{% endmacro %}{% macro k() %}{{ caller(3) }}{% endmacro %}{{ m() }}", "[3]" },
        std::pair{ "{% macro m() %}{% macro n() %}{% macro o() %}[{{ v }}]{% endmacro %}{{ o() }}{% set v = 2 %}{% endmacro %}{{ n() }}{% set v = 1 %}{% endmacro %}{{ m() }}", "[]" },
        std::pair{ "{% macro m() %}{% macro n() %}[{{ v }}]{% set v = 2 %}{% endmacro %}{{ n() }}{% set v = 1 %}{% endmacro %}{{ m() }}", "[]" },
        std::pair{ "{% macro m(v) %}{% macro n() %}[{{ v }}]{% endmacro %}{{ n() }}{% set v = 1 %}{% endmacro %}{{ m(4) }}", "[4]" },
        std::pair{ "{% macro m() %}{% macro n() %}[{{ v }}]{% endmacro %}{% set v = 1 %}{{ n() }}{% endmacro %}{{ m() }}", "[1]" },
        std::pair{ "{% set ns = namespace(a=1) %}{% macro m() %}{% macro n() %}[{{ ns.a }}]{% endmacro %}{{ n() }}{% set ns = 1 %}{% endmacro %}{{ m() }}", "[1]" },
    };
    const auto render = [](const std::string& source) {
        Template tpl;
        const auto loaded = tpl.Load(source);
        if (!loaded)
        {
            return "load: " + loaded.error().ToString();
        }
        const ValuesMap params{ { "v", 5 } };
        const auto rendered = tpl.RenderAsString(params);
        return rendered ? rendered.value() : "render: " + rendered.error().ToString();
    };
    for (const auto& [source, expected] : cases)
    {
        EXPECT_EQ(render(source), expected) << source;
        // The padding renders nothing: its macros are never called
        EXPECT_EQ(render(padding + source), expected) << source;
    }
    // The padding does use up the budget, so that the cases go to the index
    EXPECT_GT(LoadWork(padding).first, (std::size_t{ 4 } * (3000 + 12)) + 4096);
}
// ... and the reads in blocks inside those frames, which no frame around the block counts
TEST(NameResolverLoadTest, ReadsInBlocksInsideNestedStoresAreWalkedOnce)
{
    const auto source = [](int depth, int blocks) {
        std::string text;
        for (int i = 0; i != depth; ++i)
        {
            text += "{% for x" + std::to_string(i) + " in y %}";
        }
        for (int i = 0; i != blocks; ++i)
        {
            text += "{% block b" + std::to_string(i) + " %}{{ a }}{% endblock %}";
        }
        for (int i = 0; i != depth; ++i)
        {
            text += "{% set a = 1 %}{% endfor %}";
        }
        return text;
    };
    const int depth = 200;
    const int blocks = 5000;
    EXPECT_LE(LoadWork(source(depth, blocks)).first, (std::size_t{ 8 } * (blocks + depth)) + 4096);
}

// A macro of many parameters still rejects a repeated one, and a default still sees the parameters (docs/tasks/0676:
// both found them by hash past a few)
TEST(NameResolverLoadTest, ManyParamsKeepTheirChecks)
{
    std::string params;
    std::string args;
    for (int i = 0; i != 20; ++i)
    {
        params += "p" + std::to_string(i) + ", ";
        args += (i == 0 ? "" : ", ") + std::to_string(i);
    }
    Template repeated;
    EXPECT_FALSE(repeated.Load("{% macro m(" + params + "p7) %}{% endmacro %}").has_value());
    Template withDefault;
    ASSERT_TRUE(withDefault.Load("{% macro m(" + params + "q=p3) %}[{{ q }}]{% endmacro %}{{ m(" + args + ") }}").has_value());
    // Python Jinja2: [3]
    EXPECT_EQ(withDefault.RenderAsString(ValuesMap{}).value(), "[3]");
}
// ... and its reads of them in its own body (docs/tasks/0676, found by its verifier): each read searched them
TEST(NameResolverLoadTest, ReadsOfManyParamsLookUpEachOnce)
{
    const int count = 10000;
    std::string source = "{% macro m(";
    for (int i = 0; i != count; ++i)
    {
        source += (i == 0 ? "p" : ", p") + std::to_string(i);
    }
    source += ") %}";
    for (int i = 0; i != count; ++i)
    {
        source += "{{ p" + std::to_string(i) + " }}";
    }
    source += "{% endmacro %}";
    // The index is made once, with each argument, and each read looks it up
    EXPECT_GE(LoadWork(source).second, std::size_t{ 1 } * count);
    EXPECT_LE(LoadWork(source).second, std::size_t{ 4 } * count);
}
// ... as are the reads of the targets of a loop of many (docs/tasks/0676): the parse of the target searched the names
// before each, and each read searched the targets
TEST(NameResolverLoadTest, ReadsOfManyLoopTargetsLookUpEachOnce)
{
    const int count = 10000;
    std::string source = "{% for ";
    for (int i = 0; i != count; ++i)
    {
        source += (i == 0 ? "t" : ", t") + std::to_string(i);
    }
    source += " in x %}";
    for (int i = 0; i != count; ++i)
    {
        source += "{{ t" + std::to_string(i) + " }}";
    }
    source += "{% endfor %}";
    EXPECT_GE(LoadWork(source).second, std::size_t{ 1 } * count);
    EXPECT_LE(LoadWork(source).second, std::size_t{ 4 } * count);
}

// Past FewBinders, the index gives the slots the search gave: a repeated target, a loop filter, `loop`, a macro's
// arguments and specials. Renders by Python Jinja2 at the pinned version
TEST(NameResolverLoadTest, ManyBindersResolveAsFew)
{
    std::string targets;
    std::string row = "[";
    std::string params;
    std::string args;
    for (int i = 0; i != 20; ++i)
    {
        targets += "t" + std::to_string(i) + ", ";
        row += "0, ";
        params += "p" + std::to_string(i) + ", ";
        args += std::to_string(i) + ", ";
    }
    Template loop;
    ASSERT_TRUE(loop.Load("{% for " + targets + "a, b, a in [" + row + "1, 2, 3]] if a and b and t3 is defined and loop is undefined %}{{ a }}{{ b }}{{ t3 }}{{ loop.index }}{% endfor %}").has_value());
    EXPECT_EQ(loop.RenderAsString(ValuesMap{}).value(), "3201");
    Template macro;
    ASSERT_TRUE(macro.Load("{% macro m(" + params + "a, b) %}{{ b }}{{ a }}{{ p3 }}{{ caller is defined }}{% endmacro %}{{ m(" + args + "'x', 'y') }}").has_value());
    EXPECT_EQ(macro.RenderAsString(ValuesMap{}).value(), "yx3False");
}
#endif
