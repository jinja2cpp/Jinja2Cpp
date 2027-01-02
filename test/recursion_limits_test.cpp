// Nesting and recursion limits (docs/tasks/0003): templates Python Jinja2 stops with
// RecursionError or SyntaxError report ErrorCode::RecursionLimitExceeded instead of
// overflowing the stack, and nesting Jinja2 accepts still renders.
#include "test_tools.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#if defined(__linux__) || defined(__APPLE__)
#include <pthread.h>
#endif

#ifdef __SANITIZE_THREAD__
#define JINJA2CPP_TEST_TSAN 1
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define JINJA2CPP_TEST_TSAN 1
#endif
#endif

using namespace jinja2;

namespace
{

std::string Repeat(const std::string& part, std::size_t count)
{
    std::string result;
    result.reserve(part.size() * count);
    for (std::size_t i = 0; i < count; ++i)
    {
        result += part;
    }
    return result;
}

// '{{ ' + open * depth + '1' + close * depth + ' }}'
std::string Nested(const std::string& open, const std::string& close, std::size_t depth)
{
    return "{{ " + Repeat(open, depth) + "1" + Repeat(close, depth) + " }}";
}

// "item, item, ..., item" with count items
std::string Items(const std::string& item, std::size_t count)
{
    std::string result = item;
    for (std::size_t i = 1; i < count; ++i)
    {
        result += ", " + item;
    }
    return result;
}

} // namespace

using RecursionLimitsTest = TemplateEnvFixture;

TEST_F(RecursionLimitsTest, DeepExpressionIsParseError)
{
    const std::string templates[] = {
        Nested("(", ")", 5000),
        Nested("[", "]", 5000),
        Nested("not ", "", 5000),
        Nested("-", "", 5000),
        Nested("+", "", 5000),
        Nested("{'a': ", "}", 5000),
        Nested("x(", ")", 5000),
        Nested("x[", "]", 5000),
        Nested("x|f(", ")", 5000),
        Nested("1 if 1 else ", "", 5000),
    };
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        auto result = tpl.Load(source);
        ASSERT_FALSE(result.has_value()) << source.substr(0, 20);
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(0, 20);
    }

    // Every tag with an expression reports it, `if` and `elif` too (docs/tasks/0666)
    const std::string deep = Repeat("(", 5000) + "1" + Repeat(")", 5000);
    for (const auto& source : { "{% if " + deep + " %}{% endif %}", "{% if x %}{% elif " + deep + " %}{% endif %}", "{% set a = " + deep + " %}",
                                "{% for a in " + deep + " %}{% endfor %}", "{% for a in [1] if " + deep + " %}{% endfor %}" })
    {
        SCOPED_TRACE(source.substr(0, 20));
        Template tpl(&m_env);
        const auto result = tpl.Load(source);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode());
    }
    for (const auto& source : { std::wstring(L"{% if "), std::wstring(L"{% if x %}{% elif ") })
    {
        TemplateW wide(&m_env);
        const auto result = wide.Load(source + std::wstring(5000, L'(') + L"1" + std::wstring(5000, L')') + L" %}{% endif %}");
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode());
    }

    TemplateW tpl(&m_env);
    auto result = tpl.Load(L"{{ " + std::wstring(5000, L'(') + L"1" + std::wstring(5000, L')') + L" }}");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode());
}

// A parenthesised assignment target nests like an expression (0118 P5b-3b)
TEST_F(RecursionLimitsTest, DeepTargetIsParseError)
{
    for (const auto& source : { "{% for " + Repeat("(", 5000) + "a" + Repeat(")", 5000) + " in [1] %}{% endfor %}",
                                "{% set " + Repeat("(", 5000) + "a" + Repeat(")", 5000) + " = 1 %}" })
    {
        Template tpl(&m_env);
        auto result = tpl.Load(source);
        ASSERT_FALSE(result.has_value()) << source.substr(0, 20);
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(0, 20);
    }
    EXPECT_EQ("123", Render("{% for " + Repeat("(", 30) + "a" + Repeat(")", 30) + " in [1, 2] %}{{ a }}{% endfor %}{% set " + Repeat("(", 30) + "b" + Repeat(")", 30) + " = 3 %}{{ b }}"));
}

TEST_F(RecursionLimitsTest, NestingJinja2AcceptsRenders)
{
    // The default limits stop where Python Jinja2 3.1.6 on Python 3.12 does (docs/tasks/0098):
    // it renders 69 nested brackets, 491 unary operators and 492 operands of `+`, and fails one deeper
    EXPECT_EQ("1", Render(Nested("(", ")", 69)));
    EXPECT_EQ("1", Render(Nested("[", "][0]", 40)));
    EXPECT_EQ("-1", Render(Nested("-", "", 491)));
    EXPECT_EQ("False", Render(Nested("not ", "", 491)));
    EXPECT_EQ("492", Render("{{ " + Repeat("1 + ", 491) + "1 }}"));

    const std::string templates[] = {
        Nested("(", ")", 70),
        Nested("-", "", 492),
        Nested("not ", "", 492),
        "{{ " + Repeat("1 + ", 492) + "1 }}",
    };
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        auto result = tpl.Load(source);
        ASSERT_FALSE(result.has_value()) << source.substr(0, 20);
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(0, 20);
    }
}

TEST_F(RecursionLimitsTest, ErrorMessage)
{
    Template tpl(&m_env);
    auto result = tpl.Load(Nested("(", ")", 5000));
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(std::string::npos, ErrorToString(result.error()).find("error: Maximum recursion depth exceeded\n")) << ErrorToString(result.error());
}

TEST_F(RecursionLimitsTest, DeepTupleKeyRendersOrIsRenderError)
{
    // A dict key is hashed through its nested tuples, as deep as the template made them. The
    // stack an optimised build needs for that depth may fit: then the key works as in Python
#ifdef JINJA2CPP_TEST_TSAN
    // TSan records every call on a fixed-size shadow stack, which this walk overruns from
    // about 16000 levels, before the real stack runs low: __tsan_func_entry then writes past
    // it and the run crashes inside TSan. ASan and the plain builds take the full depth
    constexpr char depth[] = "10000";
#else
    constexpr char depth[] = "20000";
#endif
    const std::string build = std::string("{% set ns = namespace(t=(1,)) %}{% for i in range(") + depth + ") %}{% set ns.t = (ns.t,) %}{% endfor %}";
    const std::pair<std::string, std::string> cases[] = {
        { "{{ {ns.t: 1}|length }}", "1" },
        { "{{ ns.t in {1: 1} }}", "False" },
        { "{{ {1: 1}.get(ns.t) }}", "None" },
    };
    for (const auto& [use, expected] : cases)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load(build + use).has_value()) << use;
        auto result = tpl.RenderAsString({});
        if (result.has_value())
        {
            EXPECT_EQ(expected, result.value()) << use;
        }
        else
        {
            EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << use;
        }
    }
}

TEST_F(RecursionLimitsTest, DeepMapOfMapsRendersOrIsRenderError)
{
    // Each 'map' argument nests one more map filter, applied as the outer one runs: unpacked
    // arguments (docs/tasks/0306) let a short template, or context data, nest it deep
    const std::string source = "{{ 'a'|map(*(['map'] * 5000 + ['upper']))|list|length }}";
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load(source).has_value());
    auto result = tpl.RenderAsString({});
    if (result.has_value())
    {
        EXPECT_EQ("1", result.value());
    }
    else
    {
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode());
    }
}

TEST_F(RecursionLimitsTest, InfiniteRecursionIsRenderError)
{
    AddFile("include_self", "{% include 'include_self' %}");
    AddFile("extends_self", "{% extends 'extends_self' %}");
    AddFile("import_self", "{% import 'import_self' as m %}");
    // Located at the statement the recursion failed in, in the template it is in (docs/tasks/0254)
    const std::pair<std::string, std::string> templates[] = {
        { "{% macro m() %}{{ m() }}{% endmacro %}{{ m() }}", "noname.j2tpl:1:16" },
        { "{% include 'include_self' %}", "include_self:1:1" },
        // The parent renders after the body of the template that extends it, outside every statement
        { "{% extends 'extends_self' %}", "noname.j2tpl:1:1" },
        { "{% import 'import_self' as m %}", "import_self:1:1" },
        { "{% block b %}{{ self.b() }}{% endblock %}", "noname.j2tpl:1:14" },
        { "{% set l = [[1]] %}{% for i in l recursive %}{{ loop(l) }}{% endfor %}", "noname.j2tpl:1:46" },
    };
    for (const auto& [source, location] : templates)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source;
        auto result = tpl.RenderAsString({});
        ASSERT_FALSE(result.has_value()) << source;
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source;
        const auto text = ErrorToString(result.error());
        EXPECT_EQ(location + ": error: Maximum recursion depth exceeded", text.substr(0, text.find('\n'))) << source;
    }

    TemplateW tpl(&m_env);
    ASSERT_TRUE(tpl.Load(L"{% macro m() %}{{ m() }}{% endmacro %}{{ m() }}").has_value());
    auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode());
}

TEST_F(RecursionLimitsTest, RecursionJinja2AcceptsRenders)
{
    // Python Jinja2 renders 200 nested macro calls and fails at about 250
    EXPECT_EQ("ok", Render("{% macro m(n) %}{% if n > 0 %}{{ m(n - 1) }}{% else %}ok{% endif %}{% endmacro %}{{ m(200) }}"));
    // Loops and blocks inside the recursion do not count against it
    EXPECT_EQ("ok",
              Render("{% macro m(n) %}{% for i in [1] %}{% for j in [1] %}{% if n > 0 %}{{ m(n - 1) }}{% else %}ok{% endif %}{% endfor %}{% endfor %}{% endmacro %}{{ m(200) }}"));
    AddFile("countdown", "{% if n > 0 %}{% for i in [1] %}{% with n = n - 1 %}{% include 'countdown' %}{% endwith %}{% endfor %}{% else %}ok{% endif %}");
    EXPECT_EQ("ok", Render("{% include 'countdown' %}", { { "n", 200 } }));

    ValuesList tree;
    for (int i = 0; i < 200; ++i)
    {
        tree = ValuesList{ ValuesMap{ { "children", tree } } };
    }
    EXPECT_EQ("200", Render("{% for n in tree recursive %}{% if not n.children %}{{ loop.depth }}{% endif %}{{ loop(n.children) }}{% endfor %}", { { "tree", tree } }));
}

TEST_F(RecursionLimitsTest, LongChains)
{
    // The parser reads chains in a loop but the evaluator recurses once per operator.
    // Python Jinja2 fails past 491 unary operators or `+` (filter chains: past 197 to 328).
    EXPECT_EQ("400", Render("{{ " + Repeat("1 + ", 399) + "1 }}"));
    EXPECT_EQ("3", Render("{{ x" + Repeat("|abs", 350) + " }}", { { "x", -3 } }));
    EXPECT_EQ("3", Render("{{ ((x" + Repeat("|abs", 100) + ")" + Repeat("|abs", 100) + ")" + Repeat("|abs", 50) + " }}", { { "x", -3 } }));
    EXPECT_EQ("1", Render("{{ " + Repeat("-", 390) + "1 }}"));
    EXPECT_EQ("ok", Render("{{ " + Repeat("1 if 0 else ", 390) + "'ok' }}"));
    // Operands nest under their operator, not under each other
    EXPECT_EQ(Repeat("1", 300), Render("{{ x|string" + Repeat(" ~ x|string", 299) + " }}", { { "x", 1 } }));
    EXPECT_EQ("600", Render("{{ (1 + 1)" + Repeat(" + (1 + 1)", 299) + " }}"));
    // A `~` run is one node, as Jinja2's Concat: Python renders chains of 20000 and more
    EXPECT_EQ(Repeat("a", 20001), Render("{{ " + Repeat("'a' ~ ", 20000) + "'a' }}"));
    EXPECT_EQ(Repeat("1", 20001), Render("{{ " + Repeat("x ~ ", 20000) + "x }}", { { "x", 1 } }));

    const std::string templates[] = {
        "{{ " + Repeat("1 + ", 20000) + "1 }}",
        "{{ " + Repeat("1 * ", 20000) + "1 }}",
        "{{ " + Repeat("1 and ", 20000) + "1 }}",
        "{{ x" + Repeat("|abs", 20000) + " }}",
        "{{ x" + Repeat(".a", 20000) + " }}",
        "{{ x" + Repeat("[0]", 20000) + " }}",
        "{{ x" + Repeat("()", 20000) + " }}",
        "{% filter upper" + Repeat("|lower", 20000) + " %}{% endfilter %}",
        // A chain inside brackets continues outside them: the depth is their sum
        "{{ " + Repeat("(", 60) + "x" + Repeat("|abs)", 60) + Repeat("|abs", 440) + " }}",
    };
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        auto result = tpl.Load(source);
        ASSERT_FALSE(result.has_value()) << source.substr(0, 20);
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(0, 20);
    }
}

TEST_F(RecursionLimitsTest, SiblingsDoNotAddUp)
{
    // Long literals and argument lists are flat, however many operators their items use
    const ValuesMap params{ { "x", -3 }, { "d", ValuesMap{ { "a", 1 } } }, { "s", "abc" } };
    EXPECT_EQ("1100", Render("{{ [" + Items("d.a", 1100) + "]|length }}", params));
    EXPECT_EQ("1100", Render("{{ (" + Items("x|abs", 1100) + ")|length }}", params));
    EXPECT_EQ("1100", Render("{% macro m() %}{{ varargs|length }}{% endmacro %}{{ m(" + Items("x|abs", 1100) + ") }}", params));
    EXPECT_EQ("600", Render("{% set rows = [" + Items("{'id': x|abs, 'name': s|title, 'val': d.a}", 600) + "] %}{{ rows|length }}", params));
    EXPECT_EQ("ok", Render("{% for i in [" + Items("x|abs", 1100) + "] %}{% endfor %}ok", params));
    std::string bindings = "a0=x|abs";
    for (int i = 1; i < 600; ++i)
    {
        bindings += ", a" + std::to_string(i) + "=x|abs";
    }
    EXPECT_EQ("3", Render("{% with " + bindings + " %}{{ a599 }}{% endwith %}", params));
    EXPECT_EQ("3", Render("{% macro m(" + bindings + ") %}{{ a599 }}{% endmacro %}{{ m() }}", params));
    EXPECT_EQ("u", Render("{{ d[" + Items("x|abs", 600) + "]|default('u') }}", params));
}

TEST_F(RecursionLimitsTest, NestedBlocks)
{
    // Python Jinja2 renders 247 nested blocks, with and filter blocks (246 set blocks) and
    // fails one deeper with RecursionError. It stops nested if at 99 and for at 21, where CPython refuses
    // the generated code (too many indentation levels, statically nested blocks); Jinja2C++
    // has no such limit and takes every kind of block to 247 (docs/tasks/0098)
    std::string blocks;
    for (int i = 0; i < 247; ++i)
    {
        blocks += "{% block b" + std::to_string(i) + " %}";
    }
    const std::pair<std::string, std::string> kinds[] = {
        { "{% if 1 %}", "{% endif %}" },
        { "{% for i in [1] %}", "{% endfor %}" },
        { "{% filter upper %}", "{% endfilter %}" },
        { "{% with %}", "{% endwith %}" },
    };
    EXPECT_EQ("x", Render(blocks + "x" + Repeat("{% endblock %}", 247)));
    for (const auto& [open, close] : kinds)
    {
        EXPECT_EQ(open == "{% filter upper %}" ? "X" : "x", Render(Repeat(open, 247) + "x" + Repeat(close, 247))) << open;
    }
    EXPECT_EQ("", Render(Repeat("{% set a %}", 246) + "x" + Repeat("{% endset %}", 246)));
    // elif and else branches are not nested
    EXPECT_EQ("ok", Render("{% if 0 %}a" + Repeat("{% elif 0 %}b", 1000) + "{% else %}ok{% endif %}"));

    std::vector<std::string> templates{ blocks + "{% block last %}x" + Repeat("{% endblock %}", 248) };
    for (const auto& [open, close] : kinds)
    {
        templates.push_back(Repeat(open, 248) + "x" + Repeat(close, 248));
    }
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        auto result = tpl.Load(source);
        ASSERT_FALSE(result.has_value()) << source.substr(0, 20);
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(0, 20);
    }
}

TEST_F(RecursionLimitsTest, StackUseIsBounded)
{
    // Each limit alone allows these, but together they need more stack than a thread may
    // have: they render or stop with RecursionLimitExceeded, never crash
    const std::string templates[] = {
        "{% macro m(n) %}{% if n > 0 %}{{ m(n - 1)" + Repeat(" ~ ''", 200) + " }}{% else %}ok{% endif %}{% endmacro %}{{ m(250) }}",
        "{% macro m(n) %}" + Repeat("{% if 1 %}", 120) + "{% if n > 0 %}{{ m(n - 1) }}{% else %}ok{% endif %}" + Repeat("{% endif %}", 120) + "{% endmacro %}{{ m(250) }}",
    };
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source.substr(0, 40);
        auto result = tpl.RenderAsString({});
        if (!result)
        {
            EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(0, 40);
        }
    }
}

// range() reports its length without storing items, so a list built from a huge one asked
// for terabytes up front and ASan aborted (fuzz finding, docs/tasks/0097). Sequences longer
// than 2^26 now fail the render at once. Python raises MemoryError for most of these; it
// keeps a sliced range lazy and rejects range + list and range * n with TypeError.
TEST_F(RecursionLimitsTest, HugeSequencesFailFast)
{
    const std::string templates[] = {
        "{{ range(9223372036854775807, -9223372036854775807, -922375807)|list }}",
        "{{ range(2**26 + 1)|list }}",
        "{{ range(2**40)|map('abs')|list }}",
        "{{ range(2**40)|map(attribute='x')|list }}",
        "{{ range(2**40)|select('odd')|list }}",
        "{{ range(2**40)[1:]|list }}",
        "{{ ('x',) * 2**40 + (1,) }}",
        "{{ ('x',) * 2**40 * 2 }}",
        "{{ 'ab' * 2**40 }}",
        "{{ 'x'|center(2**40) }}",
        "{{ 'x\ny'|indent(2**40) }}",
        "{{ ('a\n' * 1000)|indent(2**30) }}",
        "{{ range(2**40)|reverse|first }}",
        "{{ ['x']|tojson(2**40) }}",
        "{{ {('x',) * 2**40: 1} }}",
        "{{ {1: 1}.get(('x',) * 1000000000) }}",
        "{{ ('x' * 2**25,) * 4 in {} }}",
    };
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source;
        auto result = tpl.RenderAsString({});
        ASSERT_FALSE(result.has_value()) << source;
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode()) << source;
        EXPECT_NE(std::string::npos, result.error().ToString().find("too long")) << result.error().ToString();
        // The engine's own limit: no exception to hand back (docs/api-2.0.md, 2.1)
        EXPECT_FALSE(result.error().GetException()) << source;
    }
    // A slice of a range is a range, as lazy as Python's (docs/tasks/0420)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load("{{ range(2**40)[1:] }}|{{ range(2**40)[::-2]|length }}").has_value());
        auto result = tpl.RenderAsString({});
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_EQ("range(1, 1099511627776)|549755813888", *result);
    }
    // A bound past int64 (Python's stop here is -13835058055282163711) leaves the items as a list
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load("{{ range(-9223372036854775807, 9223372036854775807, 4611686018427387904)[::-1] }}").has_value());
        auto result = tpl.RenderAsString({});
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_EQ("[4611686018427387905, 1, -4611686018427387903, -9223372036854775807]", *result);
    }
    // An integer literal beyond int64 is a big integer (docs/tasks/0270), which range()
    // refuses before computing a length (OverflowError, docs/design/0178-big-integer-plan.md 5)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load("{{ range(775807, -92233720368547753372036854775803, -9223758807)|list }}").has_value());
        auto result = tpl.RenderAsString({});
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(ErrorCode::IntegerOutOfRange, result.error().GetCode()) << result.error().ToString();
    }
    // Below the limit nothing changes
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{{ range(3)|list }}{{ 'x'|center(5) }}{{ 'ab' * 2 }}{{ range(2**40)|random is number }}").has_value());
    EXPECT_EQ("[0, 1, 2]  x  ababTrue", tpl.RenderAsString({}).value());
    // A width past 2**20 pads as Python does, up to the cap (docs/tasks/0263)
    Template padded(&m_env);
    ASSERT_TRUE(padded.Load("{{ ('%2000000s' % 'x')|length }} {{ ('%-*d' % (2000000, 1))|length }} {{ ('%.*f' % (3000000, 1.0))|length }} {{ ('%.1048576f' % 1.0)|length }}").has_value());
    EXPECT_EQ("2000000 2000000 3000002 1048578", padded.RenderAsString({}).value());
    // A precision counts against the cap before any digit is made, and one past a C int is Python's error
    // (docs/tasks/0752); the widest legal one costs nothing where no digit comes of it
    for (const char* source : { "{{ '%.2147482623f' % 1.0 }}", "{{ '%.*e' % (2000000000, 1.0) }}", "{{ '%#.2000000000g' % 1.0 }}", "{{ '%.2147483647d' % 1 }}" })
    {
        ASSERT_TRUE(padded.Load(source).has_value()) << source;
        auto result = padded.RenderAsString({});
        ASSERT_FALSE(result.has_value()) << source;
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode()) << source;
    }
    ASSERT_TRUE(padded.Load("{{ '%.*f' % (2**40, 1.0) }}").has_value());
    auto tooPrecise = padded.RenderAsString({});
    ASSERT_FALSE(tooPrecise.has_value());
    EXPECT_EQ(ErrorCode::IntegerOutOfRange, tooPrecise.error().GetCode()) << tooPrecise.error().ToString();
    TemplateW wide(&m_env);
    ASSERT_TRUE(wide.Load(L"{{ 'x'|center(2**40) }}").has_value());
    EXPECT_FALSE(wide.RenderAsString({}).has_value());
}

// Every operation that grows a list or string checks the result size against the render's
// limits.maxSequenceSize before it allocates (docs/tasks/0263), so a doubling loop or one
// wide request ends in ResourceLimitExceeded and never in std::bad_alloc after seconds.
TEST_F(RecursionLimitsTest, GrowthOperationsCheckSizeFirst)
{
    m_env.GetSettings().limits.maxSequenceSize = 1000;
    const std::string templates[] = {
        "{% set ns = namespace(l=[1]) %}{% for i in range(40) %}{% set ns.l = ns.l + ns.l %}{% endfor %}",
        "{% set l = [1] %}{% for i in range(40) %}{% set _ = l.extend(l) %}{% endfor %}",
        "{% set l = [1] %}{% for i in range(2000) %}{% set _ = l.insert(0, 1) %}{% endfor %}",
        "{% set l = [] %}{% for i in range(2000) %}{% set _ = l.append(i) %}{% endfor %}",
        "{% set ns = namespace(s=1) %}{% for i in range(40) %}{% set ns.s = 1 ~ ns.s ~ ns.s %}{% endfor %}",
        "{{ [1] * 2**40 }}",
        "{{ [1] * 2000 }}",
        "{{ [1] * 600 + [2] * 600 }}",
        "{% set ns = namespace(s='x') %}{% for i in range(40) %}{% set ns.s = ns.s ~ ns.s %}{% endfor %}",
        "{% set ns = namespace(s='x') %}{% for i in range(40) %}{% set ns.s = ns.s + ns.s %}{% endfor %}",
        "{{ 'x'.center(2**27) }}",
        "{{ 'x'.ljust(2**27) }}",
        "{{ 'x'.rjust(2**27) }}",
        "{{ 'x'.zfill(2**27) }}",
        "{{ ('%(a)1000000s'*100) % {'a': 1} }}",
        "{{ '%2000s' % 'a' }}",
        "{{ '{:2000}'.format('a') }}",
        "{{ '%2000s'|format('a') }}",
        "{{ lipsum(300000) }}",
        "{{ range(5000)|join }}",
        "{{ range(5000)|join(',') }}",
        "{{ ','.join(range(5000)|map('string')) }}",
        "{{ ('x' * 600).replace('x', 'yy') }}",
        "{{ ('x' * 600)|replace('x', 'yy') }}",
        "{{ ('x ' * 600)|wordwrap(1) }}",
        "{{ ('x' * 600)|center(2000) }}",
        "{{ ('\\t' * 1000).expandtabs(2**20) }}",
        "{{ ('\\t' * 300).expandtabs(4) }}",
        "{{ ('x' * 600).translate({120: 'yy'}) }}",
        "{{ 'aa'.translate({97: 'x' * 600}) }}",
    };
    for (const auto& source : templates)
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source;
        auto result = tpl.RenderAsString({});
        ASSERT_FALSE(result.has_value()) << source;
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode()) << source << ": " << result.error().ToString();
    }
    TemplateW wide(&m_env);
    TemplateW wideTabs(&m_env);
    ASSERT_TRUE(wideTabs.Load(L"{{ ('\\t' * 1000).expandtabs(2**20) }}").has_value());
    auto wideTabsResult = wideTabs.RenderAsString({});
    ASSERT_FALSE(wideTabsResult.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wideTabsResult.error().GetCode());
    ASSERT_TRUE(wide.Load(L"{{ 'x'.center(2**27) }}{{ lipsum(300000) }}").has_value());
    EXPECT_FALSE(wide.RenderAsString({}).has_value());
    TemplateW wideDoubling(&m_env);
    ASSERT_TRUE(wideDoubling.Load(L"{% set ns = namespace(s='x') %}{% for i in range(40) %}{% set ns.s = ns.s ~ ns.s %}{% endfor %}").has_value());
    auto wideResult = wideDoubling.RenderAsString({});
    ASSERT_FALSE(wideResult.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wideResult.error().GetCode());
    // len() of a string or a dict is its size, without a list of its characters or keys
    Template ok(&m_env);
    ASSERT_TRUE(ok.Load("{{ ([1] * 3 + [2])|join }}{{ 'x'.center(5) }}{{ 'ab' ~ 'c' }}{{ ('%3s' % 'a') }}{{ range(3)|join(',') }}{{ 'h\xc3\xa9llo'|length }}{{ {'a': 1, 'b': 2}|length }}").has_value());
    EXPECT_EQ("1112  x  abc  a0,1,252", ok.RenderAsString({}).value());
    // The separator goes only between items: one item at the limit joins (Codex on #829)
    Template atLimit(&m_env);
    ASSERT_TRUE(atLimit.Load("{{ (('-' * 600).join(['a' * 1000]))|length }}").has_value());
    EXPECT_EQ("1000", atLimit.RenderAsString({}).value());
    // The same for one wrapped line and for an empty-pattern replace at the end of the text
    Template wrapAtLimit(&m_env);
    ASSERT_TRUE(wrapAtLimit.Load("{{ (('a' * 1000)|wordwrap(2000, wrapstring='-' * 600))|length }}").has_value());
    EXPECT_EQ("1000", wrapAtLimit.RenderAsString({}).value());
    Template replaceAtLimit(&m_env);
    ASSERT_TRUE(replaceAtLimit.Load("{{ ('a' * 1000).replace('', '')|length }}").has_value());
    EXPECT_EQ("1000", replaceAtLimit.RenderAsString({}).value());
}

#if defined(__linux__) || defined(__APPLE__)
namespace
{
struct SmallStackRender
{
    TemplateEnv* env;
    std::string source;
    nonstd::expected<std::string, ErrorInfo> result = std::string();
    ValuesMap params;
};

void* RenderOnSmallStack(void* arg)
{
    auto* job = static_cast<SmallStackRender*>(arg);
    Template tpl(job->env);
    auto loaded = tpl.Load(job->source);
    job->result = loaded ? tpl.RenderAsString(job->params) : nonstd::make_unexpected(loaded.error());
    return nullptr;
}
} // namespace

TEST_F(RecursionLimitsTest, SmallThreadStack)
{
    // 200 nested macro calls (Python renders them) do not fit a 1 MiB thread stack in every
    // build; the render stops before the stack runs out
    SmallStackRender job{ &m_env, "{% macro m(n) %}{% if n > 0 %}{{ m(n - 1)" + Repeat(" ~ ''", 20) + " }}{% else %}ok{% endif %}{% endmacro %}{{ m(200) }}", std::string(), {} };
    pthread_attr_t attr;
    ASSERT_EQ(0, pthread_attr_init(&attr));
    ASSERT_EQ(0, pthread_attr_setstacksize(&attr, std::size_t{ 1024 } * 1024));
    pthread_t thread{};
    ASSERT_EQ(0, pthread_create(&thread, &attr, RenderOnSmallStack, &job));
    pthread_join(thread, nullptr);
    pthread_attr_destroy(&attr);
    if (job.result)
    {
        EXPECT_EQ("ok", job.result.value());
    }
    else
    {
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, job.result.error().GetCode());
    }
}

namespace
{
#ifdef __SANITIZE_ADDRESS__
constexpr bool AsanBuild = true;
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
constexpr bool AsanBuild = true;
#else
constexpr bool AsanBuild = false;
#endif
#else
constexpr bool AsanBuild = false;
#endif

void* RunJob(void* arg)
{
    (*static_cast<std::function<void()>*>(arg))();
    return nullptr;
}

// Runs `job` on a thread with a stack of `stackSize` bytes
void RunOnStackOf(std::function<void()> job, std::size_t stackSize)
{
    pthread_attr_t attr;
    EXPECT_EQ(0, pthread_attr_init(&attr));
    EXPECT_EQ(0, pthread_attr_setstacksize(&attr, stackSize));
    pthread_t thread{};
    EXPECT_EQ(0, pthread_create(&thread, &attr, RunJob, &job));
    pthread_join(thread, nullptr);
    pthread_attr_destroy(&attr);
}

nonstd::expected<std::string, ErrorInfo> RenderOnStackOf(TemplateEnv* env, std::string source, std::size_t stackSize, ValuesMap params = {})
{
    SmallStackRender job{ env, std::move(source), std::string(), std::move(params) };
    pthread_attr_t attr;
    EXPECT_EQ(0, pthread_attr_init(&attr));
    EXPECT_EQ(0, pthread_attr_setstacksize(&attr, stackSize));
    pthread_t thread{};
    EXPECT_EQ(0, pthread_create(&thread, &attr, RenderOnSmallStack, &job));
    pthread_join(thread, nullptr);
    pthread_attr_destroy(&attr);
    return job.result;
}
} // namespace

// A thread whose stack is no larger than the engine's reserve (128 KiB, musl's default) was not checked at all, and a
// recursive template overflowed it (docs/tasks/0662). Such a stack keeps half of itself free: the recursion fails,
// and a plain template still renders where that half is enough for the reserve's floor (32 KiB, 128 KiB under ASan)
TEST_F(RecursionLimitsTest, TinyThreadStacks)
{
    const std::string recursive = "{% macro f(n) %}{% if n %}{{ f(n-1) }}{% endif %}{% endmacro %}{{ f(100000) }}";
    const std::string plain = "{% for i in range(3) %}{{ i ~ 'a'|upper }}{% endfor %}{{ [3, 1, 2]|sort|join(',') }}";
    AddFile("tiny_plain", plain);
    for (const std::size_t kib : { std::size_t{ 64 }, std::size_t{ 128 }, std::size_t{ 256 } })
    {
        SCOPED_TRACE(kib);
        const auto stackSize = std::size_t{ kib } * 1024;
        const auto deep = RenderOnStackOf(&m_env, recursive, stackSize);
        ASSERT_FALSE(deep.has_value());
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, deep.error().GetCode()) << deep.error().ToString();
        // Renders nested through a host's callable, each a frame of host code between two checks
        ValuesMap nestedParams;
        nestedParams["nest"] = MakeCallable(
            [env = &m_env](int64_t n) -> std::string {
                if (n <= 0)
                {
                    return "ok";
                }
                Template inner(env);
                if (!inner.Load("{{ nest(n - 1) }}"))
                {
                    throw std::runtime_error("load failed");
                }
                ValuesMap innerParams{ { "n", n } };
                auto result = inner.RenderAsString(innerParams);
                if (!result)
                {
                    throw std::runtime_error(result.error().ToString());
                }
                return std::move(result).value();
            },
            ArgInfo{ "n" });
        const auto nested = RenderOnStackOf(&m_env, "{{ nest(100000) }}", stackSize, nestedParams);
        EXPECT_FALSE(nested.has_value());
        const auto shallow = RenderOnStackOf(&m_env, plain, stackSize);
        // A file read through a stream, narrow and wide: Load(std::istream&) once kept a buffer of 64 Ki characters on
        // the stack
        std::string fromFile;
        std::wstring fromWideFile;
        RunOnStackOf(
            [&] {
                auto narrow = m_env.LoadTemplate("tiny_plain");
                fromFile = narrow ? narrow->RenderAsString({}).value_or("render error") : narrow.error().ToString();
                auto wide = m_env.LoadTemplateW("tiny_plain");
                fromWideFile = wide ? wide->RenderAsString({}).value_or(L"render error") : L"load error";
            },
            stackSize);
        // 64 KiB renders a plain template in a release build; a debug build's frames may need more (clang Debug did)
        if (AsanBuild ? kib >= 256 : kib >= 128)
        {
            ASSERT_TRUE(shallow.has_value()) << shallow.error().ToString();
            EXPECT_EQ("0A1A2A1,2,3", shallow.value());
            EXPECT_EQ("0A1A2A1,2,3", fromFile);
            EXPECT_EQ(L"0A1A2A1,2,3", fromWideFile);
        }
        else if (!shallow)
        {
            EXPECT_EQ(ErrorCode::RecursionLimitExceeded, shallow.error().GetCode());
        }
    }
}

#if defined(__GNUC__) && !defined(__clang__) && defined(__OPTIMIZE__) && defined(__x86_64__) && !defined(__SANITIZE_ADDRESS__) && !defined(__SANITIZE_THREAD__)
// The longest run of operators the default limit allows fits a small thread: each takes one small frame
// (OperatorChainExpression, docs/tasks/0454). Only where the frame's size is known: this stack holds about 700, and held 474 before
TEST_F(RecursionLimitsTest, LongOperatorRunsOnASmallStack)
{
    ValuesMap params;
    params["one"] = 1;
    for (const char* oper : { " + one", " and one", " % 7" })
    {
        const auto result = RenderOnStackOf(&m_env, "{{ one" + Repeat(oper, 490) + " }}", std::size_t{ 160 } * 1024, params);
        ASSERT_TRUE(result.has_value()) << oper << ": " << result.error().ToString();
        EXPECT_EQ(oper == std::string(" + one") ? "491" : "1", result.value());
    }
}
#endif
#endif

// A loop nests a value as deep as it iterates (docs/tasks/0093). Destroying such a value
// recursed once per level and overflowed the stack; walks over it (printing, tojson, pprint,
// ==) still recurse, but stop with RecursionLimitExceeded like Python's RecursionError.
namespace
{
#ifdef JINJA2CPP_TEST_TSAN
// Deep enough to overflow the walks' thread under TSan too. Deeper, the access history of
// the whole run makes LLVM 18's TSan reset its traces, which fails its own CHECK
// (trace_part_recycle) and corrupts memory on the CI runners
constexpr char DeepLevels[] = "20000";
#else
constexpr char DeepLevels[] = "100000";
#endif

std::string DeepLists()
{
    return "{% set ns = namespace(v=[], w=[]) %}{% for i in range(" + std::string(DeepLevels) + ") %}{% set ns.v = [ns.v] %}{% set ns.w = [ns.w] %}{% endfor %}";
}

std::string DeepDicts()
{
    return "{% set ns = namespace(v={}, w={}) %}{% for i in range(" + std::string(DeepLevels) + ") %}{% set ns.v = {'a': ns.v} %}{% set ns.w = {'a': ns.w} %}{% endfor %}";
}

void RenderDeepValues(TemplateEnv* env)
{
    const std::string lists = DeepLists();
    const std::string dicts = DeepDicts();
    // Python compares an item with itself as equal without looking into it
    const std::pair<std::string, std::string> renders[] = {
        { lists + "{{ ns.v|length }} {{ ns.v == ns.v + [] }} {{ ns.v != ns.v + [] }} {{ ns.v < ns.v + [] }} {{ ns.v <= ns.v + [] }}", "1 True False False True" },
        { dicts + "{{ ns.v|length }} {{ ns.v == {'a': ns.v.a} }}", "1 True" },
        // tojson used to stop at 1000 levels; Python prints 5000
        { "{% set ns = namespace(v=[]) %}{% for i in range(1500) %}{% set ns.v = [ns.v] %}{% endfor %}{{ ns.v|tojson|length }}", "3002" },
    };
    for (const auto& [source, expected] : renders)
    {
        Template tpl(env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source.substr(source.size() - 30);
        auto result = tpl.RenderAsString({});
        EXPECT_EQ(expected, result ? result.value() : result.error().ToString()) << source.substr(source.size() - 30);
    }
}

void WalkDeepValues(TemplateEnv* env)
{
    const std::string lists = DeepLists();
    const std::string dicts = DeepDicts();
    const std::string walks[] = {
        lists + "{{ ns.v }}",
        lists + "{{ ns.v|tojson }}",
        lists + "{{ ns.v|pprint }}",
        lists + "{{ ns.v < ns.w }}",
        dicts + "{{ ns.v }}",
        dicts + "{{ ns.v == ns.w }}",
    };
    for (const auto& source : walks)
    {
        Template tpl(env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source.substr(source.size() - 30);
        auto result = tpl.RenderAsString({});
        EXPECT_FALSE(result.has_value()) << source.substr(source.size() - 30);
        if (!result)
        {
            EXPECT_EQ(ErrorCode::RecursionLimitExceeded, result.error().GetCode()) << source.substr(source.size() - 30) << ": " << result.error().ToString();
        }
    }
}

// Storing a deep value in a list or dict walks it once (a container cannot hold itself)
void StoreDeepValues(TemplateEnv* env)
{
    const std::string lists = DeepLists();
    const std::string dicts = DeepDicts();
    const std::pair<std::string, std::string> stores[] = {
        { lists + "{% set x = [] %}{% set _ = x.append(ns.v) %}{% set _ = x.insert(0, ns.w) %}{% set _ = x.extend([ns.v]) %}{{ x|length }}", "3" },
        { lists + "{% set x = {} %}{% set _ = x.update(y=ns.v) %}{% set _ = x.setdefault('z', ns.w) %}{{ x|length }}", "2" },
        { dicts + "{% set x = [] %}{% set _ = x.append(ns.v) %}{{ x|length }}", "1" },
        { dicts + "{% set x = {} %}{% set _ = x.update(y=ns.v) %}{{ x|length }}", "1" },
        // A bound method keeps its list: storing it walks into the list too
        { lists + "{% set x = [] %}{% set _ = x.append(ns.v.append) %}{{ x|length }}", "1" },
    };
    for (const auto& [source, expected] : stores)
    {
        Template tpl(env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source.substr(source.size() - 30);
        auto result = tpl.RenderAsString({});
        EXPECT_EQ(expected, result ? result.value() : result.error().ToString()) << source.substr(source.size() - 30);
    }

    // The receiver at the bottom of a deep value: the cycle is kept, also through a bound
    // method, and the render frees it at its end with a walk that does not recurse (docs/tasks/0251)
    const std::string deepList = "{% set x = [] %}{% set ns = namespace(v=[x]) %}{% for i in range(" + std::string(DeepLevels) + ") %}{% set ns.v = [ns.v] %}{% endfor %}";
    const std::string deepDict = "{% set x = {} %}{% set ns = namespace(v={'a': x}) %}{% for i in range(" + std::string(DeepLevels) + ") %}{% set ns.v = {'a': ns.v} %}{% endfor %}";
    const std::pair<std::string, std::string> cycles[] = {
        { deepList + "{% set _ = x.append(ns.v) %}{{ x|length }}", "1" },
        { deepDict + "{% set _ = x.update(y=ns.v) %}{{ x|length }}", "1" },
        { deepList + "{% set _ = x.append(ns.v.append) %}{{ x|length }}", "1" },
        { deepDict + "{% set _ = x.update(y=ns.v.update) %}{{ x|length }}", "1" },
    };
    for (const auto& [source, expected] : cycles)
    {
        Template tpl(env);
        ASSERT_TRUE(tpl.Load(source).has_value()) << source.substr(source.size() - 30);
        auto result = tpl.RenderAsString({});
        EXPECT_EQ(expected, result ? result.value() : result.error().ToString()) << source.substr(source.size() - 30);
    }
}

#if defined(__linux__) || defined(__APPLE__)
struct DeepValuesJob
{
    void (*check)(TemplateEnv*);
    TemplateEnv* env;
};

void* RunDeepValuesJob(void* job)
{
    auto* deep = static_cast<DeepValuesJob*>(job);
    deep->check(deep->env);
    return nullptr;
}

// On a thread of a known stack: a main thread may have a stack deep enough for the walks
void RunOnThread(std::size_t stackSize, void (*check)(TemplateEnv*), TemplateEnv* env)
{
    pthread_attr_t attr;
    ASSERT_EQ(0, pthread_attr_init(&attr));
    ASSERT_EQ(0, pthread_attr_setstacksize(&attr, stackSize));
    DeepValuesJob job{ check, env };
    pthread_t thread{};
    ASSERT_EQ(0, pthread_create(&thread, &attr, RunDeepValuesJob, &job));
    pthread_join(thread, nullptr);
    pthread_attr_destroy(&attr);
}
#endif
} // namespace

TEST_F(RecursionLimitsTest, DeepValues)
{
#if defined(__linux__) || defined(__APPLE__)
    // The renders need room for 1500 levels of tojson; the walks a stack their depth surely overflows
    RunOnThread(std::size_t{ 4 } * 1024 * 1024, RenderDeepValues, &m_env);
    RunOnThread(std::size_t{ 1024 } * 1024, WalkDeepValues, &m_env);
    RunOnThread(std::size_t{ 1024 } * 1024, StoreDeepValues, &m_env);
#else
    RenderDeepValues(&m_env);
    WalkDeepValues(&m_env);
    StoreDeepValues(&m_env);
#endif
}
