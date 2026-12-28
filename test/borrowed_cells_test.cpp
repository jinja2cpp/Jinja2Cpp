// Writes to the host's data: every name of it in the render sees them, the host's data does not
// change, and nothing of one render's copies reaches another one (docs/tasks/0049, P2)
#include "gtest/gtest.h"
#include "test_tools.h"

#include "../src/borrowed_cells.h"

#include <jinja2cpp/exception.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/generic_list_iterator.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/make_generic_list.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

using namespace jinja2;

namespace
{
std::string Render(const std::string& source, const ValuesMap& params, TemplateEnv* env = nullptr)
{
    Template tpl(env);
    auto loaded = tpl.Load(source);
    EXPECT_TRUE(!!loaded) << (loaded ? std::string() : loaded.error().ToString());
    auto result = tpl.RenderAsString(params);
    EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
    return result ? result.value() : std::string();
}

ValuesMap Messages()
{
    return { { "l", ValuesList{ 3, 1, 2 } },
             { "messages", ValuesList{ ValuesMap{ { "r", "u" } }, ValuesMap{ { "r", "a" } } } },
             { "nd", ValuesMap{ { "k", ValuesList{ 1 } } } } };
}
} // namespace

using BorrowedCellsTest = BasicTemplateRenderer;

MULTISTR_TEST(BorrowedCellsTest, AliasSeesAppend, R"({% set y = l %}{% set _ = y.append(9) %}{{ l }}|{{ y is sameas l }})", R"([3, 1, 2, 9]|True)")
{
    params = { { "l", ValuesList{ 3, 1, 2 } } };
}

MULTISTR_TEST(BorrowedCellsTest, LoopVariableUpdatesItsItem, R"({% for m in messages %}{% set _ = m.update(x=1) %}{% endfor %}{{ messages[0].x }}{{ messages[1].x }}{{ messages[1].r }})", R"(11a)")
{
    params = Messages();
}

MULTISTR_TEST(BorrowedCellsTest, BoundMethodOfHostList, R"({% set f = l.append %}{% set _ = f(9) %}{{ l }})", R"([3, 1, 2, 9])")
{
    params = { { "l", ValuesList{ 3, 1, 2 } } };
}

MULTISTR_TEST(BorrowedCellsTest, NestedItemReadTwice, R"({% set a = nd.k %}{% set _ = nd['k'].append(2) %}{{ a }}{{ nd.k|length }})", R"([1, 2]2)")
{
    params = Messages();
}

// A loop over the host's list that appends to it: the enumerator finds the cell at the next step
// and reads its size at each one from then on (CellStep::Recheck)
MULTISTR_TEST(BorrowedCellsTest, LoopSeesItsOwnAppend, R"({% for x in l %}{% set _ = l.append(x) if loop.index < 3 %}{{ x }},{% endfor %})", R"(3,1,2,3,1,)")
{
    params = { { "l", ValuesList{ 3, 1, 2 } } };
}

TEST(BorrowedCellsSingle, HostDataIsNotWritten)
{
    const auto params = Messages();
    EXPECT_EQ("[3, 1, 2, 9]|1", Render("{% set y = l %}{% set _ = y.append(9) %}{% set _ = messages[0].update(x=1) %}{{ l }}|{{ messages[0].x }}", params));
    // The host's data, and the next render's view of it, are unchanged (decision D2)
    EXPECT_EQ(3u, params.at("l").As<ValuesList>().size());
    EXPECT_EQ(1u, params.at("messages").As<ValuesList>()[0].As<ValuesMap>().size());
    EXPECT_EQ("[3, 1, 2]|{'r': 'u'}", Render("{{ l }}|{{ messages[0] }}", params));
}

TEST(BorrowedCellsSingle, GlobalsAreTheirOwnInEachRender)
{
    // The globals' adapters outlive the render on the thread (0211): their cells must not
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{ 1, 2 });
    env.AddGlobal("gm", ValuesMap{ { "k", ValuesList{ 1 } } });
    const std::string source = "{% set _ = g.append(3) %}{% set _ = gm.k.append(2) %}{{ g }}{{ gm }}";
    EXPECT_EQ("[1, 2, 3]{'k': [1, 2]}", Render(source, {}, &env));
    EXPECT_EQ("[1, 2, 3]{'k': [1, 2]}", Render(source, {}, &env));
    EXPECT_EQ("[1, 2]{'k': [1]}", Render("{{ g }}{{ gm }}", {}, &env));
}

TEST(BorrowedCellsSingle, NestedRenderHasItsOwnCells)
{
    // A user callable renders another template over the same host list: each render changes
    // its own view of it, and the outer one keeps its change after the inner one ends
    ValuesMap params{ { "l", ValuesList{ 3 } } };
    Template inner;
    ASSERT_TRUE(!!inner.Load("{% set _ = l.append(2) %}{{ l }}"));
    params["inner"] = MakeCallable([&inner, &params]() { return inner.RenderAsString(params).value(); });
    EXPECT_EQ("[3, 2]|[3, 1]|[3, 1]", Render("{% set y = l %}{% set _ = l.append(1) %}{{ inner() }}|{{ l }}|{{ y }}", params));
}

TEST(BorrowedCellsSingle, NestedRenderOfAGlobalWrittenThroughAnAlias)
{
    // The thread keeps the globals' adapters for the next render; a write through an alias does
    // not mark the global scope written. A render nested in this one shares its snapshot, and so
    // its cell, both ways; the next render reads the environment's list (docs/tasks/0211, 0324)
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{ 0 });
    Template inner(&env);
    ASSERT_TRUE(!!inner.Load("{% set _ = g.append(2) %}{{ g }}"));
    ValuesMap params;
    params["inner"] = MakeCallable([&inner]() { return inner.RenderAsString({}).value(); });
    EXPECT_EQ("[0, 1, 2]|[0, 1, 2]", Render("{% set y = g %}{% set _ = y.append(1) %}{{ inner() }}|{{ g }}", params, &env));
    EXPECT_EQ("[0]", Render("{{ g }}", {}, &env));
}

TEST(BorrowedCellsSingle, OuterRenderSeesAGlobalANestedRenderWritesFirst)
{
    // 0463: a render nested in this one shares its snapshot of the globals; a global it writes
    // first gets its cell in this render's registry, so this render sees the write once the nested
    // one has ended, also through an alias made before and in a loop over the global, as Python's
    // renders share the one list. The next render reads the environment's list
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{ 0 });
    env.AddGlobal("e", ValuesList{});
    Template inner(&env);
    ASSERT_TRUE(!!inner.Load("{% set _ = g.append(5) %}{{ g }}"));
    Template innerE(&env);
    ASSERT_TRUE(!!innerE.Load("{% set _ = e.append(4) %}"));
    ValuesMap params;
    params["nested"] = MakeCallable([&inner]() { return inner.RenderAsString({}).value(); });
    params["nestedE"] = MakeCallable([&innerE]() { return innerE.RenderAsString({}).value(); });
    EXPECT_EQ("[0][0, 5]|[0, 5]", Render("{{ g }}{{ nested() }}|{{ g }}", params, &env));
    EXPECT_EQ("[0]", Render("{{ g }}", {}, &env));
    EXPECT_EQ("[4, 1]|[4, 1]", Render("{% set y = e %}{{ nestedE() }}{% set _ = y.append(1) %}{{ y }}|{{ e }}", params, &env));
    EXPECT_EQ("[]", Render("{{ e }}", {}, &env));
    EXPECT_EQ("0;[0, 5]5;[0, 5, 5]5;[0, 5, 5, 5]5;|[0, 5, 5, 5]",
              Render("{% for x in g %}{{ x }};{% if loop.index < 4 %}{{ nested() }}{% endif %}{% endfor %}|{{ g }}", params, &env));
    EXPECT_EQ("[0]", Render("{{ g }}", {}, &env));
}

TEST(BorrowedCellsSingle, AdapterFindsACellPromotedAcrossThe32BitWrap)
{
    // 0342: `a` and `b` are two adapters of one host list (the same accessor). `a` stores the
    // epoch as it reads (after the first move: a new adapter's epoch is 0); the epoch then moves
    // 2^32 - 1 at once, and the write through `b` promotes a cell, which moves it once more. A
    // 32-bit stored epoch would equal the counter again, and `a` would skip the lookup and read
    // the host's list without the write
#ifdef JINJA2CPP_CELL_TRACE
    GTEST_SKIP() << "the trace's epochs must fit TLC's 32-bit integers";
#endif
    const std::vector<int64_t> data{ 1 };
    const auto list = MakeGenericList(data.begin(), data.end());
    ValuesMap params{ { "a", list }, { "b", list } };
    params["advance"] = MakeCallable(
        [](int64_t count) {
            detail::CellCounters::AdvanceEpochForTesting(static_cast<uint64_t>(count));
            return std::string();
        },
        ArgInfo{ "count" });
    EXPECT_EQ("[1]|[1, 9]|[1, 9]", Render("{{ advance(1) }}{{ a }}|{{ advance(4294967295) }}{% set _ = b.append(9) %}{{ a }}|{{ b }}", params));
}

TEST(BorrowedCellsSingle, HostCallableSeesTheWrite)
{
    ValuesMap params{ { "l", ValuesList{ 3 } } };
    params["size"] = MakeCallable([](const GenericList& list) { return static_cast<int64_t>(list.GetSize().value_or(0)); }, ArgInfo{ "list" });
    EXPECT_EQ("2|2", Render("{% set y = l %}{% set _ = y.append(1) %}{{ size(l) }}|{{ size(y) }}", params));
}

// A container handed to the host before the render writes it is a view of the host's data,
// during the render too; one handed out after the write is the render's copy, and shows the
// render's later writes. Python shows them in both (`[[1, 2], 3]`), a deliberate divergence:
// what the host keeps is never mutable state a render shares (docs/tasks/0331)
TEST(BorrowedCellsSingle, KeptValueBeforeAndAfterTheWrite)
{
    Value kept;
    ValuesMap params{ { "l", ValuesList{ Value(ValuesList{ 1 }) } } };
    params["keep"] = UserCallable(
        [&kept](const UserCallableParams& p) {
            kept = p["v"];
            return Value();
        },
        { ArgInfo{ "v" } });
    params["show"] = UserCallable([&kept](const UserCallableParams&) { return kept; }, {});
    EXPECT_EQ("None[[1]]", Render("{{ keep(l) }}{% set _ = l[0].append(2) %}{% set _ = l.append(3) %}{{ show() }}", params));
    EXPECT_EQ("None[[1, 2], 3, 4]", Render("{% set _ = l[0].append(2) %}{% set _ = l.append(3) %}{{ keep(l) }}{% set _ = l.append(4) %}{{ show() }}", params));
}

// After the render, a kept host container the render wrote keeps the render's final state: the
// render's copy freezes, the host's data is never written (docs/tasks/0331)
TEST(BorrowedCellsSingle, KeptValueAfterTheRenderKeepsTheWrites)
{
    Value nested;
    Value direct;
    // The inner list as a Value: a ValuesList braced in a ValuesList is a copy of it for clang
    ValuesMap params{ { "l", ValuesList{ Value(ValuesList{ 1 }) } } };
    params["keep"] = UserCallable(
        [&nested, &direct](const UserCallableParams& p) {
            nested = p["nested"];
            direct = p["direct"];
            return Value();
        },
        { ArgInfo{ "nested" }, ArgInfo{ "direct" } });
    EXPECT_EQ("None", Render("{% set _ = l[0].append(2) %}{{ keep({'saved': l}, l[0]) }}", params));
    EXPECT_EQ("[1, 2]|[1, 2]", Render("{{ n.saved[0] }}|{{ d }}", ValuesMap{ { "n", nested }, { "d", direct } }));
    // The host's data is not written
    EXPECT_EQ("[[1]]", Render("{{ l }}", params));
}

namespace
{
// A host callable that keeps what the template hands it (docs/tasks/0331)
struct Keeper
{
    std::vector<Value> kept;

    void AddTo(ValuesMap& params)
    {
        params["keep"] = UserCallable(
            [this](const UserCallableParams& p) {
                kept.push_back(p["v"]);
                return Value();
            },
            { ArgInfo{ "v" } });
        params["touch"] = UserCallable([this](const UserCallableParams&) { return kept.back(); }, {});
    }
    // What the host keeps, printed by another render with params of its own
    [[nodiscard]] std::string Show(size_t idx = 0) const { return Render("{{ k }}", ValuesMap{ { "k", kept.at(idx) } }); }
};

// Renders `source` with params made for it and freed before the host reads what it kept
std::string RenderFreed(Keeper& keeper, const std::string& source, ValuesMap params)
{
    keeper.AddTo(params);
    auto result = Render(source, params);
    params.clear();
    return result;
}
} // namespace

// The acceptance rows of docs/tasks/0331
TEST(BorrowedCellsKept, WrittenInsideATemplateList)
{
    // K1: the list the template made holds h's adapter, which reads the frozen cell
    Keeper keeper;
    EXPECT_EQ("", RenderFreed(keeper, "{% set _ = h.append(3) %}{% set _ = keep([h]) %}{% set _ = h.append(4) %}", { { "h", ValuesList{ 1, 2 } } }));
    EXPECT_EQ("[[1, 2, 3, 4]]", keeper.Show());
}

TEST(BorrowedCellsKept, NestedWriteThenKept)
{
    // K2: a subscript write copies the spine; l's copy holds l[0]'s
    Keeper keeper;
    EXPECT_EQ("", RenderFreed(keeper, "{% set _ = l[0].append(2) %}{% set _ = keep(l) %}", { { "l", ValuesList{ Value(ValuesList{ 1 }) } } }));
    EXPECT_EQ("[[1, 2]]", keeper.Show());
}

TEST(BorrowedCellsKept, WrittenBeforeAndAfter)
{
    // K3: handed out after a write, the host has the render's copy and its final state
    Keeper keeper;
    EXPECT_EQ("[1, 2, 3, 4]", RenderFreed(keeper, "{% set _ = h.append(3) %}{% set _ = keep(h) %}{% set _ = h.append(4) %}{{ touch() }}", { { "h", ValuesList{ 1, 2 } } }));
    EXPECT_EQ("[1, 2, 3, 4]", keeper.Show());
}

TEST(BorrowedCellsKept, HandedOutBeforeTheWrite)
{
    // K4: a view of the host's data, during the render and after it (Python: [1, 2, 4] in both;
    // decision D1). The host keeps the params alive while it holds the view, as on master
    Keeper keeper;
    ValuesMap params{ { "l", ValuesList{ 1, 2 } } };
    keeper.AddTo(params);
    EXPECT_EQ("[1, 2]|[1, 2, 4]", Render("{% set _ = keep(l) %}{% set _ = l.append(4) %}{{ touch() }}|{{ l }}", params));
    EXPECT_EQ("[1, 2]", keeper.Show());
}

TEST(BorrowedCellsKept, NotKeptLeavesNoCell)
{
    // K5: the cell goes at the render's end (LSan in the sanitizer job)
    Keeper keeper;
    EXPECT_EQ("[1, 2, 3]", RenderFreed(keeper, "{% set _ = h.append(3) %}{{ h }}", { { "h", ValuesList{ 1, 2 } } }));
    EXPECT_EQ("[1, 2, 3]|[1, [...]]|{'a': 1, 'd': {...}}",
              RenderFreed(keeper, "{% set _ = h.append(3) %}{{ h }}|{% set _ = l.append(l) %}{{ l }}|{% set _ = d.update(d=d) %}{{ d }}",
                          { { "h", ValuesList{ 1, 2 } }, { "l", ValuesList{ 1 } }, { "d", ValuesMap{ { "a", 1 } } } }));
}

TEST(BorrowedCellsKept, NestedRenderReturnsItsKeptValue)
{
    // K6: a callable renders an inner template with params of its own and returns what it kept
    Template inner;
    ASSERT_TRUE(!!inner.Load("{% set _ = l.append(2) %}{% set _ = keep(l) %}"));
    ValuesMap params;
    params["f"] = UserCallable(
        [&inner](const UserCallableParams&) {
            Keeper keeper;
            ValuesMap local{ { "l", ValuesList{ 1 } } };
            keeper.AddTo(local);
            EXPECT_TRUE(!!inner.RenderAsString(local));
            local.clear();
            return keeper.kept.at(0);
        },
        {});
    EXPECT_EQ("[1, 2]", Render("{{ f() }}", params));
    // Written by the outer render, which copies it into a cell of its own
    EXPECT_EQ("[1, 2, 9]", Render("{% set x = f() %}{% set _ = x.append(9) %}{{ x }}", params));
}

TEST(BorrowedCellsKept, ModuleWritesAndKeeps)
{
    // K7: the module's cells freeze when the module goes
    Keeper keeper;
    {
        ValuesMap params{ { "l", ValuesList{ 0 } } };
        keeper.AddTo(params);
        Template tpl;
        ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% endmacro %}"));
        auto module = tpl.MakeModule(params).value();
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ 1 };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    EXPECT_EQ("[0, 1]", keeper.Show());
}

namespace
{
// A module whose macro writes the host's `l` with its argument and hands `l` to keep()
struct KeepingModule
{
    Keeper keeper;
    Template tpl;
    TemplateModule module;

    explicit KeepingModule(const std::string& macro)
    {
        ValuesMap params{ { "l", ValuesList{ 0 } } };
        keeper.AddTo(params);
        EXPECT_TRUE(!!tpl.Load(macro));
        auto made = tpl.MakeModule(params);
        EXPECT_TRUE(!!made);
        if (made)
        {
            module = std::move(*made);
        }
    }
    void Call(int64_t x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
};
} // namespace

TEST(BorrowedCellsKept, ModuleCopiesOnALaterWrite)
{
    // D8: a value a module call handed out keeps that call's final state; a later call's write
    // copies the items first (Python: every kept value is the same list, [0, 1, 2, 3])
    KeepingModule m("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% set _ = l.append(x * 10) %}{% endmacro %}");
    m.Call(1);
    m.Call(2);
    EXPECT_EQ("[0, 1, 10]", m.keeper.Show(0));
    EXPECT_EQ("[0, 1, 10, 2, 20]", m.keeper.Show(1));
    m.Call(3);
    EXPECT_EQ("[0, 1, 10]", m.keeper.Show(0));
    EXPECT_EQ("[0, 1, 10, 2, 20]", m.keeper.Show(1));
    EXPECT_EQ("[0, 1, 10, 2, 20, 3, 30]", m.keeper.Show(2));
}

TEST(BorrowedCellsKept, ModuleDictCopiesOnALaterWrite)
{
    // The same for a dict of the host's data
    Keeper keeper;
    ValuesMap params{ { "d", ValuesMap{ { "a", 0 } } } };
    keeper.AddTo(params);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = d.update(b=x) %}{% set _ = keep(d) %}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    for (int64_t x = 1; x != 3; ++x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    EXPECT_EQ("{'a': 0, 'b': 1}", keeper.Show(0));
    EXPECT_EQ("{'a': 0, 'b': 2}", keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleStoredArgumentCopiesOnALaterWrite)
{
    // D8 for an argument the module keeps in its namespace: its cell is held, so it stays, and a
    // later call's write copies the items the kept value shares (verifier round 12 of #673)
    Keeper keeper;
    ValuesMap params;
    keeper.AddTo(params);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% set ns = namespace(l=none) %}{% macro store(xs) %}{% set _ = xs.append(2) %}{% set ns.l = xs %}{% set _ = keep(xs) %}{% endmacro %}"
                           "{% macro app(v) %}{% set _ = ns.l.append(v) %}{{ ns.l }}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    auto call = [&module](const std::string& name, Value arg) {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ std::move(arg) };
        return module.exports[name].As<UserCallable>().callable(callParams).AsString();
    };
    call("store", ValuesList{ 1 });
    EXPECT_EQ("[1, 2, 3]", call("app", 3));
    EXPECT_EQ("[1, 2, 3, 4]", call("app", 4));
    EXPECT_EQ("[1, 2]", keeper.Show(0));
}

TEST(BorrowedCellsKept, ModuleLoopWhileACallbackCopiesTwice)
{
    // A loop over the host's list in one module call, whose callback runs two calls that each
    // copy the list on write (D8): the loop reads the module's list as it is now, not storage the
    // second copy let go of (Codex review)
    Keeper keeper;
    const std::vector<int64_t> data{ 0 };
    auto made = std::make_shared<GenericList>(MakeGenericList(data.begin(), data.end()));
    ValuesMap params{ { "l", GenericList([made] { return made->GetAccessor(); }) } };
    keeper.AddTo(params);
    TemplateModule* self = nullptr;
    bool once = true;
    const auto add = [&self](int64_t x) {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        self->exports["add"].As<UserCallable>().callable(callParams);
    };
    params["again"] = UserCallable(
        [&add, &once](const UserCallableParams&) {
            if (std::exchange(once, false))
            {
                add(2);
                add(3);
            }
            return Value();
        },
        {});
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% endmacro %}"
                           "{% macro walk() %}{% for i in l %}{{ i }}{% set _ = again() %};{% endfor %}{% endmacro %}"));
    auto module = tpl.MakeModule(params);
    ASSERT_TRUE(!!module);
    self = &*module;
    add(1);
    EXPECT_EQ("0;1;2;3;", module->exports["walk"].As<UserCallable>().callable(UserCallableParams{}).AsString());
    EXPECT_EQ("[0, 1]", keeper.Show(0));
    EXPECT_EQ("[0, 1, 2]", keeper.Show(1));
}

namespace
{
// A module whose `l` is the host's list and whose host callable `again` calls the module's `add`
// twice, the first time only: two nested calls that each copy `l` on write (D8), between which the
// host lets go of the oldest value it kept
struct ReenteredModule
{
    Keeper keeper;
    Template tpl;
    TemplateModule module;
    bool once = true;

    explicit ReenteredModule(const std::string& macros)
    {
        ValuesMap params{ { "l", ValuesList{ 0 } } };
        keeper.AddTo(params);
        params["again"] = UserCallable(
            [this](const UserCallableParams&) {
                if (std::exchange(once, false))
                {
                    Add(2);
                    // The host lets go of what the call before this one handed it
                    keeper.kept.erase(keeper.kept.begin());
                    Add(3);
                }
                return Value();
            },
            {});
        EXPECT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% endmacro %}" + macros));
        auto made = tpl.MakeModule(params);
        EXPECT_TRUE(!!made);
        if (made)
        {
            module = std::move(*made);
        }
    }
    void Add(int64_t x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    std::string Call(const std::string& name) { return module.exports[name].As<UserCallable>().callable(UserCallableParams{}).AsString(); }
};
} // namespace

TEST(BorrowedCellsKept, ModuleCallAfterANestedCallCopies)
{
    // The outer call writes after a nested call of the same module exported `l`: the nested
    // call's snapshot stays as it was when that call returned (Codex review)
    ReenteredModule m("{% macro outer() %}{% set _ = again() %}{% set _ = l.append(9) %}{% endmacro %}");
    m.Call("outer");
    ASSERT_EQ(1u, m.keeper.kept.size());
    EXPECT_EQ("[0, 2, 3]", m.keeper.Show(0));
}

namespace
{
// A module whose macro `outer` calls `again()`, a host callable that calls the module's macro
// `show`, which hands out `name`: a call nested in the outer call through a host callback.
// `afterNested` runs in the callback once the nested call returned (docs/tasks/0337)
struct NestedModule
{
    Keeper keeper;
    TemplateModule module;
    std::function<void()> afterNested;

    NestedModule(const std::string& name, Value data, const std::string& outer)
    {
        ValuesMap params{ { name, std::move(data) } };
        keeper.AddTo(params);
        params["again"] = UserCallable(
            [this](const UserCallableParams&) {
                module.exports["show"].As<UserCallable>().callable(UserCallableParams{});
                if (afterNested)
                {
                    afterNested();
                }
                return Value();
            },
            {});
        Template tpl;
        EXPECT_TRUE(!!tpl.Load("{% macro show() %}{% set _ = keep(" + name + ") %}{% endmacro %}{% macro outer() %}" + outer + "{% endmacro %}"));
        auto made = tpl.MakeModule(params);
        EXPECT_TRUE(!!made);
        if (made)
        {
            module = std::move(*made);
        }
    }
    void Run() { module.exports["outer"].As<UserCallable>().callable(UserCallableParams{}); }
};
} // namespace

TEST(BorrowedCellsKept, ModuleNestedKeepOfTheOuterCallsExport)
{
    // The outer call writes and hands out `l`, a nested call of the same module hands out `l`
    // without writing it, and the outer call writes again after the nested call returned. The
    // nested call's value is pinned when that call ends, so the write copies the items: what the
    // nested call handed out stays as it was then (D8). Found by the TLA+ model (tla/, finding
    // F1, task 0337). The outer call's value is pinned when the outer call ends: it has the
    // write (0335)
    NestedModule m("l", ValuesList{ 0 }, "{% set _ = l.append(1) %}{% set _ = keep(l) %}{% set _ = again() %}{% set _ = l.append(2) %}");
    m.Run();
    ASSERT_EQ(2u, m.keeper.kept.size());
    EXPECT_EQ("[0, 1, 2]", m.keeper.Show(0));
    EXPECT_EQ("[0, 1]", m.keeper.Show(1));
    // The module's own list has the write
    m.Run();
    ASSERT_EQ(4u, m.keeper.kept.size());
    EXPECT_EQ("[0, 1, 2, 1, 2]", m.keeper.Show(2));
    EXPECT_EQ("[0, 1, 2, 1]", m.keeper.Show(3));
    EXPECT_EQ("[0, 1, 2]", m.keeper.Show(0));
    EXPECT_EQ("[0, 1]", m.keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleNestedKeepOfTheOuterCallsExportDict)
{
    // The same for a dict
    NestedModule m("d", ValuesMap{ { "a", 0 } }, "{% set _ = d.update(b=1) %}{% set _ = keep(d) %}{% set _ = again() %}{% set _ = d.update(c=2) %}");
    m.Run();
    ASSERT_EQ(2u, m.keeper.kept.size());
    EXPECT_EQ("{'a': 0, 'b': 1, 'c': 2}", m.keeper.Show(0));
    EXPECT_EQ("{'a': 0, 'b': 1}", m.keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleNestedKeepReadWhileTheOuterCallWrites)
{
    // TSan: a host thread reads what the nested call handed out while the outer call writes `l`
    NestedModule m("l", ValuesList{ 0 }, "{% set _ = l.append(1) %}{% set _ = keep(l) %}{% set _ = again() %}{% for i in range(200) %}{% set _ = l.append(i) %}{% endfor %}");
    std::thread reader;
    std::string seen;
    m.afterNested = [&m, &reader, &seen]() {
        reader = std::thread([nested = m.keeper.kept.at(1), &seen]() {
            for (int i = 0; i != 50; ++i)
            {
                seen = Render("{{ k }}", ValuesMap{ { "k", nested } });
            }
        });
    };
    m.Run();
    reader.join();
    EXPECT_EQ("[0, 1]", seen);
}

TEST(BorrowedCellsKept, ModuleSortWhoseKeyCopiesTwice)
{
    // The key function of sort() runs two calls that each copy `l` on write (D8) and hand it to
    // the host: sort() finds the list's items again after its key calls, so it never writes what
    // the host was handed (Codex review). The key function changed the list, which Python
    // rejects too
    ReenteredModule m("{% macro srt() %}{% set _ = l.sort(key=k) %}{% endmacro %}"
                      "{% macro k(x) %}{% set _ = again() %}{{ x }}{% endmacro %}");
    m.Add(1);
    EXPECT_THROW(m.Call("srt"), BadResultAccess<>);
    EXPECT_EQ("[2]", m.keeper.Show(0));
    EXPECT_EQ("[2, 3]", m.keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleSortWhoseKeyHandsOutTheList)
{
    // The key function makes the host call the module again, and that call hands the list to
    // the host while sort() holds its items: the host keeps the emptied list as that call left it,
    // and the sorted items go to a copy (D8)
    Keeper keeper;
    ValuesMap params{ { "l", ValuesList{ 3, 1, 2 } } };
    keeper.AddTo(params);
    const TemplateModule* self = nullptr;
    params["reexp"] = UserCallable(
        [&self](const UserCallableParams&) {
            self->exports.at("exp").As<UserCallable>().callable(UserCallableParams{});
            return Value();
        },
        {});
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro srt() %}{% set _ = l.sort(key=k) %}{{ l }}{% endmacro %}"
                           "{% macro k(v) %}{% set _ = reexp() %}{{ v }}{% endmacro %}"
                           "{% macro exp() %}{% set _ = keep(l) %}{% endmacro %}"));
    auto module = tpl.MakeModule(params);
    ASSERT_TRUE(!!module);
    self = &*module;
    EXPECT_EQ("[1, 2, 3]", module->exports["srt"].As<UserCallable>().callable(UserCallableParams{}).AsString());
    ASSERT_EQ(3u, keeper.kept.size());
    EXPECT_EQ("[]", keeper.Show(0));
    EXPECT_EQ("[]", keeper.Show(2));
}

TEST(BorrowedCellsKept, ModuleCellInsideAKeptList)
{
    // A list the module call made holds `l`'s adapter: the host's value reads `l` by its identity
    // through the call's pin, never through the adapter's link, so it keeps the call's state, as
    // `keep(l)` does (docs/tasks/0332, ModuleCopiesOnALaterWrite)
    KeepingModule m("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep([l]) %}{% endmacro %}");
    m.Call(1);
    m.Call(2);
    EXPECT_EQ("[[0, 1]]", m.keeper.Show(0));
    EXPECT_EQ("[[0, 1, 2]]", m.keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleCellInsideAKeptDict)
{
    // The same for a dict the call made, and for the module's dict
    Keeper keeper;
    ValuesMap params{ { "d", ValuesMap{ { "a", 0 } } } };
    keeper.AddTo(params);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = d.update(b=x) %}{% set _ = keep({'d': d}) %}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    for (int64_t x = 1; x != 3; ++x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    EXPECT_EQ("{'d': {'a': 0, 'b': 1}}", keeper.Show(0));
    EXPECT_EQ("{'d': {'a': 0, 'b': 2}}", keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleWithManyCellsAndAKeptTemplateList)
{
    // A call that writes many of the host's lists and hands out a list it made: the end of the
    // call records every cell of the module, each once, in time linear in their number (Codex
    // review), and a later call's writes copy. By index: a write through a loop variable over the
    // host's list is 0049 P3's (loops)
    Keeper keeper;
    ValuesList lists;
    // Fewer in the trace build (tla/check.py --trace), whose checker holds the whole log
#ifdef JINJA2CPP_CELL_TRACE
    const int count = 20;
#else
    const int count = 3000;
#endif
    for (int i = 0; i != count; ++i)
    {
        lists.emplace_back(ValuesList{ 0 });
    }
    ValuesMap params{ { "ls", std::move(lists) } };
    keeper.AddTo(params);
    Template tpl;
    params["n"] = count;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% for i in range(n) %}{% set _ = ls[i].append(x) %}{% endfor %}{% set _ = keep([ls[0], ls[n - 1]]) %}{% set _ = keep([]) %}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    for (int64_t x = 1; x != 3; ++x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    EXPECT_EQ("[[0, 1], [0, 1]]", keeper.Show(0));
    EXPECT_EQ("[]", keeper.Show(1));
    EXPECT_EQ("[[0, 1, 2], [0, 1, 2]]", keeper.Show(2));
}

TEST(BorrowedCellsKept, ModuleNestedCellInsideAKeptList)
{
    // An item of the host's list that the call wrote (a cell of its own) inside the list it hands
    // out: the pin finds the nested cell through the items, by identity (0332)
    Keeper keeper;
    ValuesMap params{ { "l", ValuesList{ Value(ValuesList{ 0 }) } } };
    keeper.AddTo(params);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = l[0].append(x) %}{% set _ = keep(l) %}{% set _ = keep([l[0]]) %}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    for (int64_t x = 1; x != 3; ++x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    EXPECT_EQ("[[0, 1]]", keeper.Show(0));
    EXPECT_EQ("[[0, 1]]", keeper.Show(1));
    EXPECT_EQ("[[0, 1, 2]]", keeper.Show(2));
    EXPECT_EQ("[[0, 1, 2]]", keeper.Show(3));
}

TEST(BorrowedCellsKept, ModuleKeepBeforeTheWrite)
{
    // 0335: call 1 writes `l` and hands it out; call 2 hands it out before it writes it. Call 2's
    // value has that call's final state, call 1's stays as call 1 ended. (Before the module's
    // first write `l` is the host's data, which a value handed out keeps: decision D1)
    KeepingModule m("{% macro add(x) %}{% if x == 1 %}{% set _ = l.append(x) %}{% endif %}{% set _ = keep(l) %}{% if x != 1 %}{% set _ = l.append(x) %}{% endif %}{% endmacro %}");
    m.Call(1);
    m.Call(2);
    EXPECT_EQ("[0, 1]", m.keeper.Show(0));
    EXPECT_EQ("[0, 1, 2]", m.keeper.Show(1));
    m.Call(3);
    EXPECT_EQ("[0, 1]", m.keeper.Show(0));
    EXPECT_EQ("[0, 1, 2]", m.keeper.Show(1));
    EXPECT_EQ("[0, 1, 2, 3]", m.keeper.Show(2));
}

TEST(BorrowedCellsKept, ModuleKeepBeforeTheWriteDict)
{
    // The same for a dict
    Keeper keeper;
    ValuesMap params{ { "d", ValuesMap{ { "a", 0 } } } };
    keeper.AddTo(params);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% if x == 1 %}{% set _ = d.update(b=x) %}{% endif %}{% set _ = keep(d) %}{% if x != 1 %}{% set _ = d.update(b=x) %}{% endif %}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    for (int64_t x = 1; x != 3; ++x)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    EXPECT_EQ("{'a': 0, 'b': 1}", keeper.Show(0));
    EXPECT_EQ("{'a': 0, 'b': 2}", keeper.Show(1));
}

TEST(BorrowedCellsKept, ModuleCallHandsOutAListAndADict)
{
    // 0348: the first value a call hands out holds the call's exports in its own allocation; the
    // second shares them. Both read the call's final state after the module and template are gone
    // (LSan/ASan: the exports go with the last view)
    Keeper keeper;
    {
        ValuesMap params{ { "l", ValuesList{ 0 } }, { "d", ValuesMap{ { "a", 0 } } } };
        keeper.AddTo(params);
        Template tpl;
        ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = d.update(b=x) %}{% set _ = keep(l) %}{% set _ = keep(d) %}"
                               "{% set _ = l.append(x * 10) %}{% set _ = d.update(c=x * 10) %}{% endmacro %}"));
        auto module = tpl.MakeModule(params).value();
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ 1 };
        module.exports["add"].As<UserCallable>().callable(callParams);
    }
    ASSERT_EQ(2u, keeper.kept.size());
    EXPECT_EQ("[0, 1, 10]", keeper.Show(0));
    EXPECT_EQ("{'a': 0, 'b': 1, 'c': 10}", keeper.Show(1));
    // The dict view outlives the list view that holds the exports' allocation
    Value dict = keeper.kept.at(1);
    keeper.kept.clear();
    EXPECT_EQ("{'a': 0, 'b': 1, 'c': 10}", Render("{{ k }}", ValuesMap{ { "k", dict } }));
}

TEST(BorrowedCellsKept, ModuleKeptValueOutlivesItsModule)
{
    // 0348: a kept list is the only owner of the call's exports, and so are its copies
    Value copy;
    {
        KeepingModule m("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% endmacro %}");
        m.Call(1);
        copy = m.keeper.kept.at(0);
        m.keeper.kept.clear();
        m.Call(2);
    }
    EXPECT_EQ("[0, 1]", Render("{{ k }}", ValuesMap{ { "k", copy } }));
    Value again = copy;
    copy = Value();
    EXPECT_EQ("[0, 1]", Render("{{ k }}", ValuesMap{ { "k", again } }));
}

TEST(BorrowedCellsKept, ModuleKeptValueSeesTheCallsLaterWrites)
{
    // While the call runs, the host reads the module's list as it is now, as Python does
    KeepingModule m("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% set _ = l.append(x * 10) %}{{ touch() }}{% endmacro %}");
    UserCallableParams callParams;
    callParams.extraPosArgs = ValuesList{ 1 };
    EXPECT_EQ("[0, 1, 10]", m.module.exports["add"].As<UserCallable>().callable(callParams).AsString());
}

TEST(BorrowedCellsKept, ModuleCellInsideALazyValue)
{
    // 0347: a value whose items are made on demand shows the call's final state too, whichever
    // later call of the module writes `l`. A dictsort pair and a namespace member read the
    // module's list by identity, as a dict's item does. A generator (select, map, batch) is walked
    // when the host gets it, on the call's thread: the items it made then are its values, and a
    // list among them is the module's data, read as the call left it
    struct Row
    {
        const char* kept;
        const char* expected;
    };
    const Row rows[] = {
        { "{'k': l}|dictsort", "[{'key': 'k', 'value': [0, 1, 10]}]" },
        { "{'k': l}.items()", "[('k', [0, 1, 10])]" },
        { "namespace(x=l)", "<Namespace {'x': [0, 1, 10]}>" },
        { "[namespace(x=l)]", "[<Namespace {'x': [0, 1, 10]}>]" },
        { "l|map('string')", "['0', '1']" },
        { "l|select", "[1]" },
        { "l|batch(2)", "[[0, 1]]" },
        { "[l]|select", "[[0, 1, 10]]" },
        { "[l, l]|batch(1)", "[[[0, 1, 10]], [[0, 1, 10]]]" },
        { "('k', l)", "('k', [0, 1, 10])" },
        { "[{'k': l}|dictsort]", "[[{'key': 'k', 'value': [0, 1, 10]}]]" },
        { "{'s': [l]|select}", "{'s': [[0, 1, 10]]}" },
    };
    for (const auto& row : rows)
    {
        SCOPED_TRACE(row.kept);
        KeepingModule m(std::string("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(") + row.kept + ") %}{% set _ = l.append(x * 10) %}{% endmacro %}");
        m.Call(1);
        m.Call(2);
        EXPECT_EQ(row.expected, m.keeper.Show(0));
        // The second call's value is that call's
        EXPECT_NE(m.keeper.Show(0), m.keeper.Show(1));
    }
}

TEST(BorrowedCellsKept, ModuleTupleToAKeepUndefinedCallable)
{
    // 0347: a callable that keeps undefined values gets a dictsort or items() pair, and a tuple,
    // as a 2-tuple from a module's call too (UserCallable::keepUndefined)
    std::string seen;
    UserCallable probe(
        [&seen](const UserCallableParams& p) {
            const Value value = p["v"];
            const auto& list = value.As<GenericList>();
            seen += list.IsTuple() ? "tuple;" : "list;";
            for (const auto& item : list)
            {
                const auto* inner = item.GetIf<GenericList>();
                seen += inner && inner->IsTuple() ? "tuple;" : "other;";
            }
            return Value();
        },
        { ArgInfo{ "v" } });
    probe.keepUndefined = true;
    ValuesMap params{ { "l", ValuesList{ 0 } }, { "probe", probe } };
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add() %}{% set _ = l.append(1) %}{% set _ = probe({'k': l}|dictsort) %}{% set _ = probe({'k': l}.items()) %}"
                           "{% set _ = probe([('k', l)]) %}{% endmacro %}"));
    auto module = tpl.MakeModule(params).value();
    module.exports["add"].As<UserCallable>().callable(UserCallableParams{});
    EXPECT_EQ("list;tuple;list;tuple;list;tuple;", seen);
}

TEST(BorrowedCellsKept, ModuleNamespaceStaysANamespace)
{
    // 0347 (Codex on #836): a namespace a module call hands out keeps its class, which the Python
    // module turns into a namespace object rather than a dict
    KeepingModule m("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(namespace(x=l)) %}{% set _ = keep({'x': l}) %}{% endmacro %}");
    m.Call(1);
    const auto& ns = m.keeper.kept.at(0).As<GenericMap>();
    ASSERT_NE(nullptr, ns.GetObjectClass());
    EXPECT_STREQ("Namespace", ns.GetObjectClass());
    EXPECT_EQ(nullptr, m.keeper.kept.at(1).As<GenericMap>().GetObjectClass());
}

TEST(BorrowedCellsKept, ModuleCellInsideAKeptListReadFromThreads)
{
    // 0332, TSan: two threads call the module, which writes `l` in every call, while a third reads
    // the value the first call handed out. 0347: also through a dictsort pair, a namespace member
    // and a generator's item
    struct Row
    {
        const char* kept;
        const char* expected;
    };
    const Row rows[] = {
        { "[l]", "[[0, 1]]" },
        { "{'k': l}|dictsort", "[{'key': 'k', 'value': [0, 1]}]" },
        { "namespace(x=l)", "<Namespace {'x': [0, 1]}>" },
        { "[l]|select", "[[0, 1]]" },
    };
    for (const auto& row : rows)
    {
        SCOPED_TRACE(row.kept);
        KeepingModule m(std::string("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(") + row.kept + ") %}{% endmacro %}");
        m.Call(1);
        const Value first = m.keeper.kept.at(0);
        std::vector<std::thread> threads;
        threads.reserve(3);
        for (int t = 0; t != 2; ++t)
        {
            threads.emplace_back([&m]() {
                for (int i = 0; i != 50; ++i)
                {
                    UserCallableParams callParams;
                    callParams.extraPosArgs = ValuesList{ int64_t{ 2 } };
                    m.module.exports.at("add").As<UserCallable>().callable(callParams);
                }
            });
        }
        std::string seen;
        threads.emplace_back([&first, &seen]() {
            for (int i = 0; i != 50; ++i)
            {
                seen = Render("{{ k }}", ValuesMap{ { "k", first } });
            }
        });
        for (auto& thread : threads)
        {
            thread.join();
        }
        EXPECT_EQ(row.expected, seen);
    }
}

TEST(BorrowedCellsKept, KeptListDroppedOnAnotherThreadWhileTheRenderRuns)
{
    // 0340, TSan: the render keeps a list that holds `l`'s adapter, attached to the render's live
    // cell, and the host drops it on another thread while the render still runs. The link owns
    // the cell, so the drop is a release of a count, never a write to the cell
    std::mutex guard;
    std::vector<Value> queue;
    std::atomic<bool> stop{ false };
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% set _ = l.append(1) %}{% set _ = keep([l, [l]]) %}{% for i in range(30) %}{% set _ = l.append(i) %}{% endfor %}{{ l|length }}"));
    std::thread dropper([&]() {
        while (!stop.load(std::memory_order_acquire))
        {
            std::vector<Value> mine;
            {
                const std::scoped_lock lock(guard);
                mine.swap(queue);
            }
            mine.clear();
        }
    });
    // Fewer in the trace build (tla/check.py --trace), which checks the log's shape, not the race
#ifdef JINJA2CPP_CELL_TRACE
    const int renders = 20;
#else
    const int renders = 2000;
#endif
    for (int i = 0; i != renders; ++i)
    {
        ValuesMap params{ { "l", ValuesList{ Value(ValuesList{ 0 }) } } };
        params["keep"] = UserCallable(
            [&](const UserCallableParams& p) {
                const std::scoped_lock lock(guard);
                queue.push_back(p["v"]);
                return Value();
            },
            { ArgInfo{ "v" } });
        const auto out = tpl.RenderAsString(params);
        ASSERT_TRUE(!!out);
        EXPECT_EQ("32", out.value());
    }
    stop.store(true, std::memory_order_release);
    dropper.join();
}

TEST(BorrowedCellsKept, ModuleCalledFromThreadsWhileTheHostReads)
{
    // D8, TSan: two threads call the module, which writes `l` in every call, while a third reads
    // what the first call handed out
    KeepingModule m("{% macro add(x) %}{% set _ = l.append(x) %}{% set _ = keep(l) %}{% endmacro %}");
    m.Call(1);
    const Value first = m.keeper.kept.at(0);
    std::vector<std::thread> threads;
    threads.reserve(3);
    for (int t = 0; t != 2; ++t)
    {
        threads.emplace_back([&m]() {
            for (int i = 0; i != 50; ++i)
            {
                UserCallableParams callParams;
                callParams.extraPosArgs = ValuesList{ int64_t{ 2 } };
                m.module.exports.at("add").As<UserCallable>().callable(callParams);
            }
        });
    }
    std::string seen;
    threads.emplace_back([&first, &seen]() {
        for (int i = 0; i != 50; ++i)
        {
            seen = Render("{{ k }}", ValuesMap{ { "k", first } });
        }
    });
    for (auto& thread : threads)
    {
        thread.join();
    }
    EXPECT_EQ("[0, 1]", seen);
}

TEST(BorrowedCellsKept, GivenBackAndWritten)
{
    // K8: a kept value given to a later render is that render's borrowed data: it writes a copy
    Keeper keeper;
    EXPECT_EQ("", RenderFreed(keeper, "{% set _ = h.append(3) %}{% set _ = keep(h) %}", { { "h", ValuesList{ 1, 2 } } }));
    EXPECT_EQ("[1, 2, 3, 9]", Render("{% set _ = k.append(9) %}{{ k }}", ValuesMap{ { "k", keeper.kept.at(0) } }));
    EXPECT_EQ("[1, 2, 3]", keeper.Show());
}

TEST(BorrowedCellsKept, GlobalInsideAKeptList)
{
    // K9: a global's adapter detaches at the render's end: the next render and the kept value read
    // the global's data (decision D4; Python keeps [[1, 2, 1]])
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{ 1, 2 });
    Keeper keeper;
    ValuesMap params;
    keeper.AddTo(params);
    EXPECT_EQ("[1, 2, 1]", Render("{% set _ = g.append(1) %}{% set _ = keep([g]) %}{{ g }}", params, &env));
    EXPECT_EQ("[1, 2]", Render("{{ g }}", {}, &env));
    EXPECT_EQ("[[1, 2]]", keeper.Show());
}

TEST(BorrowedCellsKept, CyclesThroughFrozenCellsAreFreed)
{
    // Cycles through the render's copies that nothing keeps: the collector frees them through the
    // frozen links (LSan in the sanitizer job)
    Keeper keeper;
    EXPECT_EQ("2", RenderFreed(keeper, "{% set _ = l.append(l) %}{{ l|length }}", { { "l", ValuesList{ 1 } } }));
    EXPECT_EQ("1", RenderFreed(keeper, "{% set _ = m[0].append(m) %}{{ m|length }}", { { "m", ValuesList{ Value(ValuesList{ 1 }) } } }));
    EXPECT_EQ("2", RenderFreed(keeper, "{% set _ = n.append([n]) %}{{ n|length }}", { { "n", ValuesList{ 2 } } }));
}

TEST(BorrowedCellsKept, KeptSelfCycleIsTheRendersCopy)
{
    // A kept container that holds itself is the render's copy, cycle included, after the params
    // are freed. As on master the cycle leaks once the host lets it go, as no collector runs then
    // (docs/tasks/0331, decision D7): a static keeps it reachable, so that LSan does not report
    // the leak this row documents
    static auto* keeper = new Keeper;
    EXPECT_EQ("[1, [...]]", RenderFreed(*keeper, "{% set _ = l.append(l) %}{% set _ = keep(l) %}{{ l }}", { { "l", ValuesList{ 1 } } }));
    const auto kept = keeper->kept.back().ToGenericList();
    EXPECT_EQ(2u, kept.GetSize().value_or(0));
    EXPECT_EQ(2u, kept.GetAccessor()->GetIndexer()->GetItemByIndex(1).ToGenericList().GetSize().value_or(0));
}

TEST(BorrowedCellsKept, ConcurrentRendersOfAKeptView)
{
    // T1: a view kept from one render is given to four concurrent renders, each writing its own
    // `l`: the view is read-only, so no render links it into its cell (TSan)
    Keeper keeper;
    ValuesMap first{ { "l", ValuesList{ 1, 2 } } };
    keeper.AddTo(first);
    EXPECT_EQ("", Render("{% set _ = keep(l) %}", first));
    ValuesMap params{ { "l", ValuesList{ 1, 2 } }, { "t", keeper.kept.at(0) } };
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% set _ = l.append(3) %}{{ t|length }},{{ l|length }}"));
    std::vector<std::thread> threads;
    threads.reserve(4);
    std::vector<std::string> results(4);
    for (auto& result : results)
    {
        threads.emplace_back([&tpl, &params, &result]() {
            for (int i = 0; i != 50; ++i)
            {
                auto out = tpl.RenderAsString(params);
                result = out ? out.value() : out.error().ToString();
            }
        });
    }
    for (auto& thread : threads)
    {
        thread.join();
    }
    for (const auto& result : results)
    {
        EXPECT_EQ("2,3", result);
    }
}

TEST(BorrowedCellsKept, KeptGlobalReadWhileItsThreadWrites)
{
    // T2: a list holding a global's adapter is read on another thread while the global's thread
    // renders writes to that global (TSan)
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{ 1, 2 });
    Keeper keeper;
    ValuesMap params;
    keeper.AddTo(params);
    Template tpl(&env);
    ASSERT_TRUE(!!tpl.Load("{% set _ = keep([g]) if not done %}{% set _ = g.append(1) %}{{ g|length }}"));
    params["done"] = false;
    const auto first = tpl.RenderAsString(params);
    EXPECT_EQ("3", first ? first.value() : first.error().ToString());
    params["done"] = true;
    const Value kept = keeper.kept.at(0);
    std::thread reader([&kept]() {
        for (int i = 0; i != 200; ++i)
        {
            const auto list = kept.ToGenericList();
            const auto item = list.GetAccessor()->GetIndexer()->GetItemByIndex(0);
            EXPECT_EQ(2u, item.ToGenericList().GetSize().value_or(0));
        }
    });
    for (int i = 0; i != 200; ++i)
    {
        const auto out = tpl.RenderAsString(params);
        EXPECT_EQ("3", out ? out.value() : out.error().ToString());
    }
    reader.join();
}

TEST(BorrowedCellsKept, FrozenValueReadFromThreads)
{
    // T4: a kept frozen list read from four threads after its render (TSan)
    Keeper keeper;
    EXPECT_EQ("", RenderFreed(keeper, "{% set _ = l[0].append(2) %}{% set _ = keep([l]) %}", { { "l", ValuesList{ Value(ValuesList{ 1 }) } } }));
    const Value kept = keeper.kept.at(0);
    std::vector<std::thread> threads;
    threads.reserve(4);
    std::vector<std::string> results(4);
    for (auto& result : results)
    {
        threads.emplace_back([&kept, &result]() {
            for (int i = 0; i != 50; ++i)
            {
                result = Render("{{ k }}", ValuesMap{ { "k", kept } });
            }
        });
    }
    for (auto& thread : threads)
    {
        thread.join();
    }
    for (const auto& result : results)
    {
        EXPECT_EQ("[[[1, 2]]]", result);
    }
}

// An export of a cycle is a view of it
TEST(BorrowedCellsSingle, ExportOfACycle)
{
    ValuesMap params{ { "l", ValuesList{ 3 } } };
    params["size"] = MakeCallable([](const GenericList& list) { return static_cast<int64_t>(list.GetSize().value_or(0)); }, ArgInfo{ "list" });
    EXPECT_EQ("2|2", Render("{% set _ = l.append(l) %}{{ size(l) }}|{{ size(l[1]) }}", params));
}

TEST(BorrowedCellsSingle, SelfAppendIsFreed)
{
    // The cell holds the adapter that holds the cell: the render's end breaks the cycle (LSan)
    const ValuesMap params{ { "l", ValuesList{ 1 } }, { "d", ValuesMap{ { "a", 1 } } } };
    EXPECT_EQ("[1, [...]]|{'a': 1, 'd': {...}}", Render("{% set _ = l.append(l) %}{% set _ = d.update(d=d) %}{{ l }}|{{ d }}", params));
}

TEST(BorrowedCellsSingle, ModuleKeepsItsWritesAcrossCalls)
{
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro add(x) %}{% set _ = l.append(x) %}{{ l }}{% endmacro %}"));
    auto module = tpl.MakeModule({ { "l", ValuesList{ 0 } } }).value();
    auto call = [&module](int64_t x) {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ x };
        return module.exports["add"].As<UserCallable>().callable(callParams).AsString();
    };
    EXPECT_EQ("[0, 1]", call(1));
    EXPECT_EQ("[0, 1, 2]", call(2));
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellsOfItsOwnData)
{
    // An argument or a user callable's result that the macro writes lives for the call: once
    // nothing holds it, the module drops its cell when the call ends, instead of keeping one
    // more for each call. The callable in the data holds the token
    auto token = std::make_shared<int>(0);
    UserCallable held([token](const UserCallableParams&) { return Value(); }, {});
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(xs, d) %}{% set _ = xs.append(1) %}{% set _ = d.update(k=1) %}{% set r = make() %}"
                           "{% set _ = r.append(1) %}{{ xs|length }}{{ d|length }}{{ r|length }}{% endmacro %}"));
    ValuesMap params{ { "make", UserCallable([&held](const UserCallableParams&) { return Value(ValuesList{ held }); }, {}) } };
    auto module = tpl.MakeModule(params).value();
    for (int i = 0; i != 3; ++i)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ ValuesList{ 0, held }, ValuesMap{ { "f", held } } };
        EXPECT_EQ("322", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
    }
    held = UserCallable();
    EXPECT_EQ(1, token.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellsOfItsNestedData)
{
    // The same when the data holds containers, written at both levels: the copy's items hold
    // the nested adapters, whose cells go once the outer cell has gone
    auto token = std::make_shared<int>(0);
    UserCallable held([token](const UserCallableParams&) { return Value(); }, {});
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(xs) %}{% set _ = xs.append(1) %}{% set _ = xs[0].append(2) %}{% set _ = xs[1].update(k=1) %}"
                           "{{ xs|length }}{{ xs[0] }}{{ xs[1]|length }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 3; ++i)
    {
        UserCallableParams callParams;
        // Value(...): some compilers take a braced ValuesList holding one ValuesList for a copy of it
        callParams.extraPosArgs = ValuesList{ Value(ValuesList{ ValuesList{ 0, held }, ValuesMap{ { "f", held } } }) };
        EXPECT_EQ("3[0, , 2]2", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
    }
    held = UserCallable();
    EXPECT_EQ(1, token.use_count());
}

namespace
{
// A generated list of 0, 1, 2 the host makes for one call: its generator holds `token`
GenericList FreshGenericList(const std::shared_ptr<int>& token)
{
    return MakeGenericList([token, n = int64_t{ 0 }]() mutable { return n < 3 ? std::optional<Value>(n++) : std::optional<Value>(); });
}

// A reflected struct the host makes for one call: its copy in the accessor holds `token`
Value FreshGenericMap(const std::shared_ptr<TestInnerStruct>& token)
{
    TestStruct data;
    data.innerStruct = token;
    return Reflect(std::move(data));
}
} // namespace

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellsOfFreshGenericData)
{
    // 0336: a generic list or map the host makes for one call, which the macro writes. Nothing
    // but the call's adapter owns its accessor, so nothing can lend it again: the module drops
    // its cell when the call ends, as for a ValuesList (ModuleCallFreesTheCellsOfItsOwnData)
    auto token = std::make_shared<int>(0);
    auto mapToken = std::make_shared<TestInnerStruct>();
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume() %}{% set r = make() %}{% set _ = r.append(1) %}{% set d = makeMap() %}"
                           "{% set _ = d.update(k=1) %}{{ r|length }}{{ d.k }}{% endmacro %}"));
    ValuesMap params{ { "make", UserCallable([&token](const UserCallableParams&) { return Value(FreshGenericList(token)); }, {}) },
                      { "makeMap", UserCallable([&mapToken](const UserCallableParams&) { return FreshGenericMap(mapToken); }, {}) } };
    auto module = tpl.MakeModule(params).value();
    for (int i = 0; i != 3; ++i)
    {
        EXPECT_EQ("41", module.exports["consume"].As<UserCallable>().callable(UserCallableParams()).AsString());
        EXPECT_EQ(1, token.use_count());
        EXPECT_EQ(1, mapToken.use_count());
    }
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellOfAGenericArgumentOnceTheHostLetsGo)
{
    // 0336: the host's call parameters hold a copy of the list while the call runs, so its cell
    // stays at that call's end; the next call's end drops it, once the host let go
    auto token = std::make_shared<int>(0);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(xs) %}{% set _ = xs.append(1) %}{{ xs|length }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 3; ++i)
    {
        {
            UserCallableParams callParams;
            callParams.extraPosArgs = ValuesList{ FreshGenericList(token) };
            EXPECT_EQ("4", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
        }
        // This call's list, and none of the earlier calls'
        EXPECT_EQ(2, token.use_count());
    }
    module = TemplateModule();
    EXPECT_EQ(1, token.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellOfAGenericItemOfAnArgument)
{
    // 0365: a fresh generic list nested in a ValuesList argument, which the macro writes. The
    // template's copy of the argument lends it with the argument's owner, so the module drops its
    // cell once the host let go, as for a generic argument (above), not when the module goes
    auto token = std::make_shared<int>(0);
    auto mapToken = std::make_shared<TestInnerStruct>();
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(a, m) %}{% set _ = a[0].append(1) %}{% set _ = m.d.update(k=1) %}{{ a[0]|length }}{{ m.d.k }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 3; ++i)
    {
        {
            UserCallableParams callParams;
            callParams.extraPosArgs = ValuesList{ ValuesList{ FreshGenericList(token) }, ValuesMap{ { "d", FreshGenericMap(mapToken) } } };
            EXPECT_EQ("41", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
        }
        // This call's list and map, and none of the earlier calls': the map's cell copies the
        // struct's field, which holds the token too
        EXPECT_EQ(2, token.use_count());
        EXPECT_EQ(3, mapToken.use_count());
    }
    module = TemplateModule();
    EXPECT_EQ(1, token.use_count());
    EXPECT_EQ(1, mapToken.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellOfANestedItemOfAGenericArgument)
{
    // 0572: a nested list of a fresh reflected struct, read through the struct and written. The struct
    // lends it over a holder that keeps the struct alive (WithOwner): nothing else holds the list's
    // accessor, so nothing can lend it again, and its cell goes once the host let go, not one per call.
    // The struct's map field (`d.innerStruct`, a shared_ptr) is reflected over a holder the library
    // recognises (docs/tasks/0604, ModuleCallFreesTheCellOfAReflectedSharedPtr)
    auto mapToken = std::make_shared<TestInnerStruct>();
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(d) %}{% set l = d.innerStructList %}{% set _ = l.append(1) %}"
                           "{% set _ = d.innerStructList.append(2) %}{{ l|length }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 4; ++i)
    {
        {
            UserCallableParams callParams;
            callParams.extraPosArgs = ValuesList{ FreshGenericMap(mapToken) };
            EXPECT_EQ("1", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
        }
        // This call's struct, and at most the one before, whose nested cells the parent's cell held: they go a
        // call later, not one more for each call
        EXPECT_GE(3, mapToken.use_count());
    }
    module = TemplateModule();
    EXPECT_EQ(1, mapToken.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellOfAReflectedSharedPtr)
{
    // 0604: a shared_ptr the host reflects lends its struct over a holder that keeps the pointer; the library
    // recognises the holder, so the accessor's own owners decide whether it can be lent again, as for one
    // make_shared made. The macro writes the argument, and its cell goes with the call, not one per call
    auto token = std::make_shared<TestInnerStruct>();
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(d) %}{% set _ = d.update(k=1) %}{{ d.k }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 40; ++i)
    {
        {
            auto data = std::make_shared<TestStruct>();
            data->innerStruct = token;
            UserCallableParams callParams;
            callParams.extraPosArgs = ValuesList{ Reflect(std::move(data)) };
            EXPECT_EQ("1", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
        }
        // This call's struct, and at most the one before; not one more for each call
        EXPECT_GE(3, token.use_count());
    }
    module = TemplateModule();
    EXPECT_EQ(1, token.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallFreesTheCellOfASharedPtrFieldOfAFreshStruct)
{
    // 0604: the macro writes the map a fresh struct's shared_ptr field reflects (`d.innerStruct`)
    auto token = std::make_shared<TestInnerStruct>();
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(d) %}{% set _ = d.innerStruct.update(k=1) %}{{ d.innerStruct.k }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 40; ++i)
    {
        {
            UserCallableParams callParams;
            callParams.extraPosArgs = ValuesList{ FreshGenericMap(token) };
            EXPECT_EQ("1", module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
        }
        EXPECT_GE(3, token.use_count());
    }
    module = TemplateModule();
    EXPECT_EQ(1, token.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallFreesACycleThroughTheCellOfAFreshArgument)
{
    // 0573: the macro writes the argument into itself, so the item `self` is an adapter of the same data
    // attached to the cell: only the cell's own items hold it once the call ends, and it goes with them
    // rather than stay in the module's registry until the module goes
    auto token = std::make_shared<int>(0);
    const UserCallable counted([token](const UserCallableParams&) { return Value(); }, {});
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro selfref(d, f) %}{% set _ = d.update(self=d, f=f) %}{{ d.self.a }}{% endmacro %}"
                           "{% macro selflist(l, f) %}{% set _ = l.append(l) %}{% set _ = l.append(f) %}{{ l|length }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 50; ++i)
    {
        UserCallableParams callParams;
        // Value(...): some compilers take a braced ValuesList holding one ValuesMap for a copy of it
        callParams.extraPosArgs = ValuesList{ Value(ValuesMap{ { "a", ValuesList{ 0 } } }), Value(counted) };
        EXPECT_EQ("[0]", module.exports["selfref"].As<UserCallable>().callable(callParams).AsString());
        UserCallableParams listParams;
        listParams.extraPosArgs = ValuesList{ Value(ValuesList{ 0 }), Value(counted) };
        EXPECT_EQ("3", module.exports["selflist"].As<UserCallable>().callable(listParams).AsString());
    }
    EXPECT_GT(8, token.use_count());
    module = TemplateModule();
    EXPECT_EQ(2, token.use_count());
    // The same in a wide template
    TemplateW wide;
    ASSERT_TRUE(!!wide.Load(L"{% macro selfref(d, f) %}{% set _ = d.update(self=d, f=f) %}{{ d.self.a }}{% endmacro %}"));
    auto wideModule = wide.MakeModule({}).value();
    for (int i = 0; i != 50; ++i)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ Value(ValuesMap{ { "a", ValuesList{ 0 } } }), Value(counted) };
        EXPECT_EQ(L"[0]", wideModule.exports["selfref"].As<UserCallable>().callable(callParams).AsWString());
    }
    EXPECT_GT(8, token.use_count());
}

TEST(BorrowedCellsSingle, ModuleCallsGrowingAKeptArgument)
{
    // 0573: a kept argument the module's later calls append to: the cell's own items are not walked again at each
    // call's end while it only grows, by itself too (verifier of 0573: quadratic in the calls otherwise). Kept to 300
    // calls: the trace check (tla/trace_check.py --mutants) replays this test's trace, and 3000 calls ran past CI's hour
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% set store = [] %}{% macro init(d) %}{% set _ = store.append(d) %}{% endmacro %}"
                           "{% macro add(x) %}{% set _ = store[0].append(x) %}{% set _ = store[0].append(store[0]) %}{% endmacro %}"
                           "{% macro size() %}{{ store[0]|length }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    auto call = [&module](const char* name, ValuesList args) {
        UserCallableParams params;
        params.extraPosArgs = std::move(args);
        return module.exports[name].As<UserCallable>().callable(params).AsString();
    };
    call("init", ValuesList{ Value(ValuesList{}) });
    for (int64_t i = 0; i != 300; ++i)
    {
        call("add", ValuesList{ i });
    }
    EXPECT_EQ("600", call("size", {}));
}

TEST(BorrowedCellsSingle, ModuleKeepsTheCellOfAGenericListTheHostLendsAgain)
{
    // 0336: the host keeps its list and lends it to each call, so each call sees the earlier
    // calls' writes (0049 P2), also when the host wraps the accessor anew in the 1.x callable
    // form, an aliasing pointer the accessor's own owners do not count
    std::vector<int64_t> data{ 0, 1, 2 };
    const GenericList kept = MakeGenericList(data.begin(), data.end());
    const Value map = FreshGenericMap(std::make_shared<TestInnerStruct>());
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(xs, d) %}{% set _ = xs.append(1) %}{% set _ = d.update(k=d.get('k', 0) + 1) %}"
                           "{{ xs|length }}{{ d.k }}{% endmacro %}"));
    auto module = tpl.MakeModule({}).value();
    for (int i = 0; i != 3; ++i)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ kept, map };
        EXPECT_EQ(std::to_string(4 + i) + std::to_string(1 + i), module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
    }
    auto made = std::make_shared<GenericList>(MakeGenericList(data.begin(), data.end()));
    for (int i = 0; i != 3; ++i)
    {
        UserCallableParams callParams;
        callParams.extraPosArgs = ValuesList{ GenericList([made] { return made->GetAccessor(); }), map };
        EXPECT_EQ(std::to_string(4 + i) + std::to_string(4 + i), module.exports["consume"].As<UserCallable>().callable(callParams).AsString());
    }
}

TEST(BorrowedCellsSingle, ThreadsCallAModuleWritingFreshGenericData)
{
    // 0336, TSan: two threads call the module, each with fresh generic data the call writes and
    // the call's end drops
    auto token = std::make_shared<int>(0);
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% macro consume(xs) %}{% set r = make() %}{% set _ = r.append(1) %}{% set _ = xs.append(2) %}"
                           "{{ r|length }}{{ xs|length }}{% endmacro %}"));
    ValuesMap params{ { "make", UserCallable([token](const UserCallableParams&) { return Value(FreshGenericList(token)); }, {}) } };
    auto module = tpl.MakeModule(params).value();
    auto consume = module.exports["consume"].As<UserCallable>().callable;
    std::vector<std::thread> threads;
    std::vector<std::string> results(2);
    threads.reserve(results.size());
    for (auto& result : results)
    {
        threads.emplace_back([&consume, &token, &result]() {
            for (int i = 0; i != 50; ++i)
            {
                UserCallableParams callParams;
                callParams.extraPosArgs = ValuesList{ FreshGenericList(token) };
                result = consume(callParams).AsString();
                if (result != "44")
                {
                    return;
                }
            }
        });
    }
    for (auto& thread : threads)
    {
        thread.join();
    }
    for (const auto& result : results)
    {
        EXPECT_EQ("44", result);
    }
    consume = nullptr;
    params.clear();
    module = TemplateModule();
    EXPECT_EQ(1, token.use_count());
}

TEST(BorrowedCellsSingle, ThreadsRenderSharedHostData)
{
    // One host map, rendered by several threads that each write to it: each render has its own
    // cells (run under TSan in the sanitizer job)
    const ValuesMap params = Messages();
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% set y = l %}{% for m in messages %}{% set _ = m.update(n=loop.index) %}{% set _ = y.append(m.n) %}{% endfor %}{{ l }}{{ messages[1].n }}"));
    std::vector<std::thread> threads;
    std::vector<std::string> results(4);
    threads.reserve(results.size());
    for (auto& result : results)
    {
        threads.emplace_back([&tpl, &params, &result]() {
            for (int i = 0; i != 50; ++i)
            {
                auto out = tpl.RenderAsString(params);
                result = out ? out.value() : out.error().ToString();
                if (result != "[3, 1, 2, 1, 2]2")
                {
                    return;
                }
            }
        });
    }
    for (auto& thread : threads)
    {
        thread.join();
    }
    for (const auto& result : results)
    {
        EXPECT_EQ("[3, 1, 2, 1, 2]2", result);
    }
}

namespace
{
// Runs `drop` on another thread and waits, with no happens-before edge back, until it is done:
// what orders the other thread's last access before ours can only be the count the drop
// releases (docs/tasks/0339). A relaxed flag is no edge for TSan
template<typename Fn>
std::thread DropUnordered(std::atomic<bool>& dropped, Fn drop)
{
    std::thread thread([&dropped, drop = std::move(drop)]() mutable {
        drop();
        dropped.store(true, std::memory_order_relaxed);
    });
    while (!dropped.load(std::memory_order_relaxed))
    {
        std::this_thread::yield();
    }
    return thread;
}
} // namespace

TEST(SharedOwnerTest, CollectorClearsAListTheHostDroppedOnAnotherThread)
{
    // 0339, TSan: the host reads a template's list on another thread and drops it; the
    // collector then finds the list's cycle garbage and clears its storage in place, which
    // needs the drop ordered before it
    Template tpl;
    ASSERT_TRUE(!!tpl.Load("{% set l = [1] %}{% set _ = l.append(l) %}{{ hand(l) }}{{ wait() }}"));
    for (int i = 0; i != 20; ++i)
    {
        std::mutex guard;
        Value handed;
        std::atomic<bool> dropped{ false };
        std::thread reader;
        size_t seen = 0;
        ValuesMap params;
        params["hand"] = UserCallable(
            [&](const UserCallableParams& p) {
                const std::scoped_lock lock(guard);
                handed = p["l"];
                return Value();
            },
            { ArgInfo{ "l" } });
        params["wait"] = UserCallable(
            [&](const UserCallableParams&) {
                reader = DropUnordered(dropped, [&]() {
                    Value mine;
                    {
                        const std::scoped_lock lock(guard);
                        mine = std::move(handed);
                        handed = Value();
                    }
                    const auto* list = mine.GetIf<GenericList>();
                    ASSERT_TRUE(list);
                    // Its size only: an item read would hold and let go of `l`'s object, whose
                    // count the collector reads with an acquire, which would order this thread
                    seen = list->GetSize().value_or(0);
                });
                return Value();
            },
            {});
        const auto out = tpl.RenderAsString(params);
        reader.join();
        ASSERT_TRUE(!!out);
        EXPECT_EQ(2U, seen);
    }
}

TEST(SharedOwnerTest, FirstLoadAfterACopyIsDroppedOnAnotherThread)
{
    // 0339, TSan: a copy of a template that was never loaded is rendered on another thread and
    // dropped; the first Load then parses into the implementation in place (LoadsInPlace). The
    // other thread checks nothing with gtest, whose lock would order it, and holds the only copy:
    // DropUnordered would copy the template (it has no move constructor), and this thread's drop
    // of that copy would order the other's
    EXPECT_FALSE(!!Template().RenderAsString({}));
    Template tpl;
    std::atomic<bool> dropped{ false };
    bool failed = false;
    std::thread other([&dropped, copy = tpl, &failed]() mutable {
        failed = !copy.RenderAsString({});
        copy = Template();
        dropped.store(true, std::memory_order_relaxed);
    });
    while (!dropped.load(std::memory_order_relaxed))
    {
        std::this_thread::yield();
    }
    const bool loaded = !!tpl.Load("{{ 1 }}");
    other.join();
    ASSERT_TRUE(loaded);
    EXPECT_TRUE(failed);
    EXPECT_EQ("1", tpl.RenderAsString({}).value());
}

TEST(SharedOwnerTest, ListGlobalReplacedWhileTwoThreadsRender)
{
    // 0327, TSan: two threads render while a third replaces a list global. Each change edits the
    // map in place only when no snapshot holds it, after an acquire on the count the last render
    // released (IsSoleOwner); a render sees one whole list, old or new
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{ 0, 0, 0 });
    Template tpl(&env);
    ASSERT_TRUE(!!tpl.Load("{{ g|join(',') }}"));
    std::atomic<bool> done{ false };
    std::atomic<int> bad{ 0 };
    std::vector<std::thread> renders;
    for (int t = 0; t != 2; ++t)
    {
        renders.emplace_back([&tpl, &done, &bad]() {
            do
            {
                const auto out = tpl.RenderAsString({}).value_or("error");
                const auto n = out.substr(0, out.find(','));
                std::string whole = n;
                whole.append(1, ',').append(n).append(1, ',').append(n);
                if (out != whole)
                {
                    bad.fetch_add(1, std::memory_order_relaxed);
                }
            } while (!done.load(std::memory_order_relaxed));
        });
    }
    std::thread writer([&env, &done]() {
        for (int i = 1; i != 200; ++i)
        {
            env.AddGlobal("g", ValuesList{ i, i, i });
        }
        done.store(true, std::memory_order_relaxed);
    });
    writer.join();
    for (auto& render : renders)
    {
        render.join();
    }
    EXPECT_EQ(0, bad.load());
    EXPECT_EQ("199,199,199", tpl.RenderAsString({}).value());
}

TEST(SharedOwnerTest, AddGlobalAfterARenderOnAnotherThreadLetGoOfTheMap)
{
    // 0339, TSan: a render on another thread reads the globals map, and its thread's snapshot lets
    // go of it when a render of another environment replaces it; AddGlobal then replaces the
    // global in place (ChangeGlobals). This thread renders first with an environment of its own,
    // so that its snapshot does not hold `env`'s map
    {
        TemplateEnv warmEnv;
        warmEnv.AddGlobal("g", ValuesList{ 1, 2 });
        Template warm(&warmEnv);
        ASSERT_TRUE(!!warm.Load("{{ g }}"));
        EXPECT_EQ("[1, 2]", warm.RenderAsString({}).value());
    }
    TemplateEnv env;
    TemplateEnv otherEnv;
    env.AddGlobal("g", ValuesList{ 1, 2 });
    Template tpl(&env);
    Template otherTpl(&otherEnv);
    ASSERT_TRUE(!!tpl.Load("{{ g }}"));
    ASSERT_TRUE(!!otherTpl.Load("x"));
    std::atomic<bool> dropped{ false };
    std::string seen;
    auto other = DropUnordered(dropped, [&tpl, &otherTpl, &seen]() {
        seen = tpl.RenderAsString({}).value_or("error");
        seen += otherTpl.RenderAsString({}).value_or("error");
    });
    env.AddGlobal("g", 3);
    other.join();
    EXPECT_EQ("[1, 2]x", seen);
    EXPECT_EQ("3", tpl.RenderAsString({}).value());
}

// A loop over a generic list the body writes through its name: the enumeration, made from the
// host's list before the cell, reads the cell from the index it reached, as Python's list
// iterator does (docs/tasks/0212)
TEST(BorrowedCellsSingle, GenericListLoopFollowsACellMadeInTheBody)
{
    const std::vector<int64_t> data{ 3, 1, 2 };
    const ValuesMap params{ { "l", MakeGenericList(data.begin(), data.end()) } };
    EXPECT_EQ("31|[3]", Render("{% for i in l %}{% set _ = l.pop() %}{{ i }}{% endfor %}|{{ l }}", params));
    EXPECT_EQ("3129|[3, 1, 2, 9]", Render("{% for i in l %}{% if loop.first %}{% set _ = l.append(9) %}{% endif %}{{ i }}{% endfor %}|{{ l }}", params));
    EXPECT_EQ("32|[1, 2]", Render("{% for i in l %}{% if loop.first %}{% set _ = l.pop(0) %}{% endif %}{{ i }}{% endfor %}|{{ l }}", params));
    // An inner loop over the list after the write is the cell's own enumeration; the outer one goes on from its index
    EXPECT_EQ("3:31;1:3;|[3]", Render("{% for i in l %}{% set _ = l.pop() %}{{ i }}:{% for k in l %}{{ k }}{% endfor %};{% endfor %}|{{ l }}", params));
}

namespace
{
// Renders `outer` with `inner()`: a host callable that loads `inner` into a template of its own,
// renders it with params of its own and destroys both before it returns (docs/tasks/0481)
std::string RenderWithDestroyedNested(const std::string& outer, const std::string& inner)
{
    TemplateEnv env;
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("lib.j2", "{% macro lm() %}lib-{{ 'x' }}{% endmacro %}");
    fs->AddFile("modB.j2", "{% macro m2() %}deep{% endmacro %}");
    fs->AddFile("mod.j2", "{% from 'modB.j2' import m2 %}{% macro f() %}f:{{ m2() }}{% endmacro %}");
    fs->AddFile("par.j2", "{% block b %}PB{% endblock %}");
    fs->AddFile("mx.j2", "{% set t = x %}{% macro tm() %}[{{ t }}{{ x }}]{% endmacro %}");
    env.AddFilesystemHandler(std::string(), fs);
    // Nothing caches lib.j2: only the nested render holds it
    env.GetSettings().cacheSize = 0;
    env.AddGlobal("g", ValuesList{});
    env.AddGlobal("g2", ValuesList{});
    ValuesMap params;
    params["inner"] = UserCallable(
        [&env, inner](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load(inner));
            auto innerParams = std::make_unique<ValuesMap>();
            (*innerParams)["p"] = ValuesList{ Value(std::string("param-str")), Value(ValuesList{ 1, 2 }) };
            auto result = tpl->RenderAsString(*innerParams);
            EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
            return Value(std::string());
        },
        {});
    return Render(outer, params, &env);
}
} // namespace

TEST(BorrowedCellsSingle, NestedRenderValueOutlivesItsTemplate)
{
    // 0481: a render nested in this one shares its globals (0324, 0463), so a value it stores in
    // one outlives it here: a macro or `caller` that runs in its tree, a loop or a module of a
    // template it imported, a copy of its params. The host destroys the nested template and its
    // params once the nested render returns; this render keeps them alive until it ends. The
    // expectations are Python Jinja2's
    struct Case
    {
        const char* outer;
        const char* inner;
        const char* expected;
    };
    const char* const macro = "{% macro m() %}hi{% endmacro %}{% set _ = g.append(m) %}";
    const Case cases[] = {
        // The reproducer of 0481, the outer render writing first, and that of 0463, the nested one first
        { "{% set _ = g.append(1) %}{{ inner() }}{{ g[-1]() }}", macro, "hi" },
        { "{{ inner() }}{{ g[-1]() }}", macro, "hi" },
        { "{{ inner() }}{{ g[-1].f() }}", "{% macro m() %}hi{% endmacro %}{% set _ = g.append({'f': m}) %}", "hi" },
        { "{{ inner() }}{{ g[-1] }}{{ g[-2] }}", "{% set _ = g.append(p) %}{% set _ = g.append(p[0]) %}", "param-str['param-str', [1, 2]]" },
        { "{{ inner() }}{{ g[-1]() }}", "{% macro keep() %}{% set _ = g.append(caller) %}{% endmacro %}{% call keep() %}from-caller{% endcall %}", "from-caller" },
        { "{{ inner() }}{{ g[-1].index }}{{ g[-1]([7]) }}", "{% for x in [1] recursive %}[{{ x }}]{% set _ = g.append(loop) %}{% endfor %}", "1[7]" },
        { "{{ inner() }}{{ g[-1]() }}", "{% import 'lib.j2' as lib %}{% set _ = g.append(lib.lm) %}", "lib-x" },
        { "{{ inner() }}{{ g[-1].lm() }}", "{% import 'lib.j2' as lib %}{% set _ = g.append(lib) %}", "lib-x" },
        { "{{ inner() }}{{ g[-1]() }}", "{% from 'lib.j2' import lm %}{% set _ = g.append(lm) %}", "lib-x" },
        { "{% set _ = g.append(0) %}{% for x in g %}{% if loop.index < 3 %}{{ inner() }}{% endif %}{{ x is number }}{% endfor %}{{ g[-1]() }}", macro,
          "TrueFalseFalsehi" },
        { "{% for i in range(3) %}{{ inner() }}{% endfor %}{{ g|length }}{{ g[0]() }}{{ g[2]() }}", macro, "3hihi" },
        // The closure sees the names of the nested render's frames, which ended with it (0491)
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'cl' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}", "cl" },
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'a' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}{% set x = 'b' %}", "b" },
        { "{{ inner() }}{{ g[-1]() }}", "{% macro m() %}{{ p[0] }}{% endmacro %}{% set _ = g.append(m) %}", "param-str" },
        { "{{ inner() }}{{ g[-1]('k') }}", "{% macro o(n) %}{% macro i(k) %}{{ n }}{{ k }}{% endmacro %}{% set _ = g.append(i) %}{% endmacro %}{{ o('cap') }}", "capk" },
        { "{{ inner() }}{{ g[-1]() }}", "{% macro s() %}S{% endmacro %}{% macro m() %}{{ s() }}{% endmacro %}{% set _ = g.append(m) %}", "S" },
        { "{{ inner() }}{{ g[-1]() }}{{ g[-1]() }}", "{% macro m2() %}{{ caller(5) }}{% endmacro %}{% macro m() %}{% call(q) m2() %}c{{ q }}{% endcall %}{% endmacro %}{% set _ = g.append(m) %}", "c5c5" },
        { "{{ inner() }}{{ g[-1]() }}", "{% import 'mod.j2' as mod %}{% set _ = g.append(mod.f) %}", "f:deep" },
        { "{{ inner() }}{{ g[-1]() }}", "{% extends 'par.j2' %}{% block b %}{% set _ = g.append(super) %}CB{% endblock %}", "PB" },
        { "{{ inner() }}{{ g[-1].b() }}", "{% block b %}blk{% endblock %}{% set _ = g.append(self) %}", "blk" },
        // A module imported with context keeps the importer's names it reads (0533)
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'cl' %}{% import 'mx.j2' as m with context %}{% set _ = g.append(m.tm) %}", "[clcl]" },
        // A block inside the stored macro renders once the nested render's blocks stack has ended (docs/tasks/0552)
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}", "X" },
        { "{% block b %}OUT{% endblock %}{{ inner() }}{{ g[-1]() }}", "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}", "OUTX" },
        { "{{ inner() }}{{ g[-1](1) }}", "{% set x = 'X' %}{% macro m(a) %}{% block b scoped %}{{ x }}{{ a }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}", "X1" },
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% block c %}C{{ x }}{% endblock %}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}", "XCX" },
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set self = 5 %}{% set _ = g.append(m) %}", "X" },
        // An unscoped block sees the template's top level, not the frames around the stored macro (docs/tasks/0560)
        { "{{ inner() }}{{ g[-1]() }}", "{% set x = 'X' %}{% macro o() %}{% set y = 'Y' %}{% macro m() %}{% block b %}[{{ x }}{{ y }}]{% endblock %}{% endmacro %}{% set _ = g.append(m) %}{% endmacro %}{{ o() }}", "[X]" },
        { "{{ inner() }}{{ g[-1]() }}", "{% block a %}{% set x = 'X' %}{% macro m() %}{% block b %}[{{ x }}]{% endblock %}{% endmacro %}{% set _ = g.append(m) %}{% endblock %}", "[]" },
        { "{{ inner() }}{{ g[-1]() }}", "{% extends 'par.j2' %}{% block b %}{% set x = 'X' %}{% macro m() %}{% block c %}[{{ x }}]{% endblock %}{% endmacro %}{% set _ = g.append(m) %}{% endblock %}", "[]" },
    };
    for (const auto& c : cases)
    {
        EXPECT_EQ(c.expected, RenderWithDestroyedNested(c.outer, c.inner)) << c.outer << " | " << c.inner;
    }
}

namespace
{
// A host error marked as Python's StopIteration (docs/tasks/0479)
struct NestedStop
    : std::runtime_error
    , StopIteration
{
    NestedStop()
        : std::runtime_error("stop")
    {
    }
};

// A TemplateEnv whose `inner()` renders `inner` nested in the render that calls it and swallows its failure, as a
// host that catches the error does; `stop` is a filter that throws NestedStop (docs/tasks/0525)
template<typename TemplateT>
struct FailingNestedEnv
{
    TemplateEnv env;
    ValuesMap params;

    explicit FailingNestedEnv(std::string inner)
    {
        auto fs = std::make_shared<MemoryFileSystem>();
        fs->AddFile("lib.j2", "{% set y = 'Y' %}{% macro m() %}{{ y }}{% endmacro %}");
        fs->AddFile("libstop.j2",
                    "{% set q = 'M' %}{% macro mk() %}{{ q }}{% endmacro %}{% set _ = g.append(mk) %}"
                    "{% for i in [1] %}{% set q = 'M2' %}{{ 1|stop }}{% endfor %}");
        fs->AddFile("libfail.j2",
                    "{% set q = 'M' %}{% macro mk() %}{{ q }}{% endmacro %}{% set _ = g.append(mk) %}"
                    "{% for i in [1] %}{% set q = 'M2' %}{{ 1 // 0 }}{% endfor %}");
        fs->AddFile("base.j2", "{% block a %}{% endblock %}");
        fs->AddFile("inc.j2", "{% set z = 'Z' %}{% macro n() %}{{ z }}{% endmacro %}{% set _ = g.append(n) %}{{ 1 // 0 }}");
        fs->AddFile("m.j2", "{% set t = x %}{% macro tm() %}[{{ t }}{{ x }}]{% endmacro %}");
        fs->AddFile("incloop.j2", "{% macro n() %}{{ loop is defined }}{% endmacro %}{% set _ = g.append(n) %}{{ 1 // 0 }}");
        env.AddFilesystemHandler(std::string(), fs);
        env.GetSettings().cacheSize = 0;
        env.AddGlobal("g", ValuesList{});
        env.AddFilter("stop", MakeCallable([](const Value&) -> Value { throw NestedStop(); }, ArgInfo{ "v" }));
        params["inner"] = UserCallable(
            [this, inner = std::move(inner)](const UserCallableParams&) {
                auto tpl = std::make_unique<TemplateT>(&env);
                if constexpr (std::is_same_v<TemplateT, TemplateW>)
                {
                    EXPECT_TRUE(!!tpl->Load(std::wstring(inner.begin(), inner.end())));
                }
                else
                {
                    EXPECT_TRUE(!!tpl->Load(inner));
                }
                EXPECT_FALSE(!!tpl->RenderAsString({}));
                return Value(std::string());
            },
            {});
    }
};
} // namespace
TEST(BorrowedCellsSingle, NestedRenderValueOutlivesTheValueThatNamedItsTree)
{
    // 0521: the outer render owns no nested tree any more: each value that names one owns it (RenderContext::TreeOwner),
    // also one made while the outer render runs the nested render's code on its own context (OwnedArenaSwitch). The
    // value that named the tree first is dropped before the second one is read. The expectations are Python Jinja2's
    // 3.1.6, the host destroying the nested template and its params as RenderWithDestroyedNested does
    struct Case
    {
        const char* outer;
        const char* inner;
        const char* expected;
    };
    const Case cases[] = {
        // A macro defined by an escaped macro, called by the outer render, which then drops the first
        { "{{ inner() }}{% set mk = g.pop() %}{% set _ = mk() %}{% set m2 = g.pop() %}{% set mk = none %}{{ m2() }}",
          "{% macro mk() %}{% macro d() %}deep{% endmacro %}{% set _ = g.append(d) %}{% endmacro %}{% set _ = g.append(mk) %}", "deep" },
        // A recursive loop of an escaped macro
        { "{{ inner() }}{% set mk = g.pop() %}{% set _ = mk() %}{% set mk = none %}{{ g.pop()([7]) }}",
          "{% macro mk() %}{% for x in [1] recursive %}{{ x }}{% set _ = g.append(loop) %}{% endfor %}{% endmacro %}{% set _ = g.append(mk) %}", "7" },
        // A macro defined in a `with` of an escaped macro
        { "{{ inner() }}{% set mk = g.pop() %}{% set _ = mk() %}{% set mk = none %}{{ g.pop()() }}",
          "{% macro mk() %}{% with a = 'w' %}{% macro d() %}w{% endmacro %}{% set _ = g.append(d) %}{% endwith %}{% endmacro %}{% set _ = g.append(mk) %}",
          "w" },
        // A block of a stored `self` that stores a macro, the `self` dropped before the macro is called
        { "{{ inner() }}{% set s = g.pop() %}{% set _ = s.b() %}{% set s = none %}{{ g.pop()() }}",
          "{% block b %}{% macro d() %}blk{% endmacro %}{% set _ = g.append(d) %}{% endblock %}{% set _ = g.append(self) %}", "blk" },
        // A macro that calls the one beside it, which the outer render dropped
        { "{{ inner() }}{% set m = g.pop() %}{% set f = g.pop() %}{% set f = none %}{{ m() }}",
          "{% macro f() %}x{% endmacro %}{% set _ = g.append(f) %}{% macro m() %}{{ f() }}y{% endmacro %}{% set _ = g.append(m) %}", "xy" },
        // Literals of the tree, and params, are the values' own
        { "{{ inner() }}{{ g[-1] }}", "{% set _ = g.append(['lit', [1, 'two'], {'k': 'v'}]) %}", "['lit', [1, 'two'], {'k': 'v'}]" },
        { "{{ inner() }}{{ g[-1] }}{{ g[-2] }}", "{% set _ = g.append('lit') %}{% set _ = g.append(p) %}", "['param-str', [1, 2]]lit" },
        // A filtered loop read once its render has ended
        { "{{ inner() }}{{ g[-1].length }}|{{ g[-1].index }}", "{% for x in [1, 2, 3] if x > 1 %}{% set _ = g.append(loop) %}{% endfor %}", "2|2" },
    };
    for (const auto& c : cases)
    {
        EXPECT_EQ(c.expected, RenderWithDestroyedNested(c.outer, c.inner)) << c.outer << " | " << c.inner;
    }
}

TEST(BorrowedCellsSingle, NestedRenderValuesMadeOnTheOuterContextOutliveTheirTemplates)
{
    // 0521: what the outer render makes while it runs the code of an escaped macro (or of a stored `self`) is the only
    // owner of the nested tree once that value is dropped. The closures a nested render's frames end with hold the
    // tree too until the collector gives them up, which it does once there are many: 200 renders, so that the first
    // values are kept by nothing else. The expectations are Python Jinja2's 3.1.6
    struct Case
    {
        const char* inner;
        // What the outer render runs with the escaped value `mk`, which it drops afterwards
        const char* run;
        const char* calls;
        const char* expected;
    };
    const char* const callEach = "{{ keep[0]() }}{{ keep[100]() }}{{ keep[199]() }}";
    const Case cases[] = {
        { "{% macro mk() %}{% macro d() %}deep{% endmacro %}{% set _ = g.append(d) %}{% endmacro %}{% set _ = g.append(mk) %}",
          "{% set _ = mk() %}",
          callEach,
          "deepdeepdeep" },
        { "{% macro mk() %}{% for x in [1] recursive %}{% set _ = g.append(loop) %}{{ x }}{% endfor %}{% endmacro %}{% set _ = g.append(mk) %}",
          "{% set _ = mk() %}",
          "{{ keep[0]([7]) }}{{ keep[199]([8]) }}",
          "78" },
        // A level of a recursive loop the outer render calls defines a macro
        { "{% macro mk() %}{% for x in [1] recursive %}{% macro d() %}rec{% endmacro %}{% set _ = g.append(d) %}{% set _ = g.append(loop) %}{% endfor %}"
          "{% endmacro %}{% set _ = g.append(mk) %}",
          "{% set _ = mk() %}{% set lp = g.pop() %}{% set d1 = g.pop() %}{% set _ = lp([5]) %}{% set l2 = g.pop() %}{% set lp = none %}{% set l2 = none %}"
          "{% set d1 = none %}",
          callEach,
          "recrecrec" },
        { "{% block b %}{% macro d() %}blk{% endmacro %}{% set _ = g.append(d) %}{% endblock %}{% set _ = g.append(self) %}",
          "{% set _ = mk.b() %}",
          callEach,
          "blkblkblk" },
        // The block defines its macro only when the outer render calls it through `self`, so that nothing of the
        // nested render's own pass holds the tree (RenderBlockAt's owner, verifier of 0521)
        { "{% block b %}{% if g2 %}{% macro d() %}blk{% endmacro %}{% set _ = g.append(d) %}{% endif %}{% endblock %}{% set _ = g.append(self) %}",
          "{% set _ = g2.append(1) %}{% set _ = mk.b() %}{% set mk = none %}{% set _ = g2.pop() %}",
          callEach,
          "blkblkblk" },
    };
    for (const auto& c : cases)
    {
        const std::string outer = std::string("{% set keep = [] %}{% for i in range(200) %}{{ inner() }}{% set mk = g.pop() %}") + c.run
                                  + "{% set _ = keep.append(g.pop()) %}{% set mk = none %}{% endfor %}" + c.calls;
        EXPECT_EQ(c.expected, RenderWithDestroyedNested(outer, c.inner)) << c.inner;
    }
}

TEST(BorrowedCellsSingle, NestedRenderMacroDefiningAMacroRunsInAModule)
{
    // 0521: a module's macro calls an escaped macro of a nested render, lent to it, so that its code runs on another
    // render's context, where the macro it defines must keep the nested tree alive too, once the nested template and
    // the macro that defined it are gone. Python: 'deep'
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    Template modTpl(&env);
    ASSERT_TRUE(!!modTpl.Load("{% macro go(f) %}{% set _ = f() %}{% endmacro %}"));
    auto made = modTpl.MakeModule({});
    ASSERT_TRUE(!!made) << made.error().ToString();
    auto module = std::move(made.value());
    ValuesMap params;
    params["go"] = module.exports["go"];
    params["inner"] = UserCallable(
        [&env](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load("{% macro mk() %}{% macro d() %}deep{% endmacro %}{% set _ = g.append(d) %}{% endmacro %}{% set _ = g.append(mk) %}"));
            EXPECT_TRUE(!!tpl->RenderAsString({}));
            return Value(std::string());
        },
        {});
    EXPECT_EQ("deep", Render("{{ inner() }}{% set mk = g.pop() %}{% set _ = go(mk) %}{% set mk = none %}{{ g.pop()() }}", params, &env));
}

TEST(BorrowedCellsSingle, NestedRenderCallsAnEscapedMacroOfAnotherNestedRender)
{
    // 0521: A runs B nested, which runs a new A' nested and calls the macro A' stored while A' is gone (verifier round 2
    // of 0481); the outer A calls it after B is gone too. Python: 'onetwoonetwo'
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    ValuesMap params;
    params["a2"] = UserCallable(
        [&env](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load("{% macro m() %}one{% endmacro %}{% macro n() %}{{ m() }}two{% endmacro %}{% set _ = g.append(n) %}"));
            EXPECT_TRUE(!!tpl->RenderAsString({}));
            return Value(std::string());
        },
        {});
    params["b"] = UserCallable(
        [&env, &params](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load("{{ a2() }}{{ g[-1]() }}"));
            auto result = tpl->RenderAsString(params);
            EXPECT_TRUE(!!result);
            return Value(result ? result.value() : std::string());
        },
        {});
    EXPECT_EQ("onetwoonetwo", Render("{{ b() }}{{ g[-1]() }}", params, &env));
}

TEST(BorrowedCellsSingle, NestedRenderThatFailsKeepsItsClosures)
{
    // 0525: a nested render that fails after it stored a closure in a shared global, the host swallowing the
    // error: the closure sees the names its frames had, as Python Jinja2's does. The expectations are Python's
    const char* const stored = "{% set x = 'cl' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}";
    const std::string cases[][2] = {
        { std::string(stored) + "{{ 1 // 0 }}", "cl" },
        { "{% set x = 'a' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}{% set x = 'b' %}"
          "{% for i in [1] %}{% set x = 'c' %}{{ 1 // 0 }}{% endfor %}",
          "b" },
        { "{% import 'lib.j2' as lib %}{% set _ = g.append(lib.m) %}{{ 1 // 0 }}", "Y" },
        { "{% set x = 't' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}{% with x = 'w' %}{{ 1 // 0 }}{% endwith %}", "t" },
        // A failure out of a loop's slots or a macro's linked view, which stay on the scopes it left (verifier)
        { std::string(stored) + "{% for i in [1] %}{{ 1|stop }}{% endfor %}", "cl" },
        { std::string(stored) + "{% for i in [1] %}{% for j in [2] %}{{ 1|stop }}{% endfor %}{% endfor %}", "cl" },
        { std::string(stored) + "{% for i in [1] %}{% filter upper %}{{ 1|stop }}{% endfilter %}{% endfor %}", "cl" },
        { std::string(stored) + "{% macro f() %}{{ 1 // 0 }}{% endmacro %}{% for i in [1] recursive %}{{ f() }}{% endfor %}", "cl" },
        // A module that fails while it is imported: its top level sees its own names, not those of the loop it left
        { "{% import 'libstop.j2' as l %}", "M" },
        { "{% import 'libfail.j2' as l %}", "M" },
        // A closure defined in a frame the failure went out of (a macro call, a loop, a `with`, a block, an included
        // template) keeps that frame's names (0531)
        { "{% macro o(n) %}{% macro i() %}{{ n }}{% endmacro %}{% set _ = g.append(i) %}{{ 1 // 0 }}{% endmacro %}{{ o('on') }}", "on" },
        { "{% for v in ['lv'] %}{% macro i() %}{{ v }}{% endmacro %}{% set _ = g.append(i) %}{{ 1 // 0 }}{% endfor %}", "lv" },
        { "{% with w = 'wv' %}{% macro i() %}{{ w }}{% endmacro %}{% set _ = g.append(i) %}{{ 1 // 0 }}{% endwith %}", "wv" },
        { "{% for i in [1] %}{% set x = 'cl' %}{% macro m() %}{{ i }}{{ x }}{% endmacro %}{% set _ = g.append(m) %}{{ 1 // 0 }}{% endfor %}", "1cl" },
        { "{% extends 'base.j2' %}{% block a %}{% set x = 'cl' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}{{ 1 // 0 }}{% endblock %}",
          "cl" },
        { "{% include 'inc.j2' %}", "Z" },
        // The loop the include does not see stays hidden from its closures (Codex review of #954)
        { "{% for i in [1] %}{% include 'incloop.j2' %}{% endfor %}", "False" },
        // A module imported with context keeps the importer's names it reads (0533)
        { "{% set x = 'cl' %}{% import 'm.j2' as m with context %}{% set _ = g.append(m.tm) %}{{ 1 // 0 }}", "[clcl]" },
        // A failure through a level loop(...) started keeps the names below the loop (docs/tasks/0550)
        { "{% set v = 'V' %}{% for a in [[1], 2] recursive %}{% if a is iterable %}{{ loop(a) }}{% else %}{% macro m() %}[{{ v }}]{% endmacro %}"
          "{% set _ = g.append(m) %}{{ 1 // 0 }}{% endif %}{% endfor %}",
          "[V]" },
        // A block in a macro the failed render stored renders from the template's blocks, with its top-level names
        // (docs/tasks/0560)
        { "{% set x = 'X' %}{% for a in [[1], 2] recursive %}{% if a is iterable %}{{ loop(a) }}{% else %}"
          "{% macro m() %}{% block b %}{{ x }}{% endblock %}[{{ x }}{{ a }}]{% endmacro %}{% set _ = g.append(m) %}{{ 1 // 0 }}"
          "{% endif %}{% endfor %}",
          "X[X1]" },
        { "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}{{ 1 // 0 }}", "X" },
        { "{% set x = 'X' %}{% for i in [1] %}{% macro m() %}{% block b %}{{ x }}{{ i }}{% endblock %}{% endmacro %}"
          "{% set _ = g.append(m) %}{{ 1 // 0 }}{% endfor %}",
          "X" },
        { "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}"
          "{% with x = 'W' %}{{ 1 // 0 }}{% endwith %}",
          "X" },
        { "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}{% set x = 'Y' %}{{ 1 // 0 }}", "Y" },
        { "{% set x = 'X' %}{% macro m() %}{% block b %}{{ x }}{% endblock %}{% endmacro %}{% set _ = g.append(m) %}{% for i in [1] %}{{ 1|stop }}{% endfor %}",
          "X" },
    };
    for (const auto& c : cases)
    {
        FailingNestedEnv<Template> nested(c[0]);
        EXPECT_EQ(c[1], Render("{{ inner() }}{{ g[-1]() }}", nested.params, &nested.env)) << c[0];
    }
    // The wide template
    FailingNestedEnv<TemplateW> nested(std::string(stored) + "{% for i in [1] %}{{ 1|stop }}{% endfor %}");
    TemplateW outer(&nested.env);
    ASSERT_TRUE(!!outer.Load(L"{{ inner() }}{{ g[-1]() }}"));
    EXPECT_EQ(L"cl", outer.RenderAsString(nested.params).value());
    FailingNestedEnv<TemplateW> nestedBlock("{% set x = 'X' %}{% for a in [[1], 2] recursive %}{% if a is iterable %}{{ loop(a) }}{% else %}"
                                            "{% macro m() %}{% block b %}{{ x }}{% endblock %}[{{ x }}{{ a }}]{% endmacro %}"
                                            "{% set _ = g.append(m) %}{{ 1 // 0 }}{% endif %}{% endfor %}");
    TemplateW outerBlock(&nestedBlock.env);
    ASSERT_TRUE(!!outerBlock.Load(L"{{ inner() }}{{ g[-1]() }}"));
    EXPECT_EQ(L"X[X1]", outerBlock.RenderAsString(nestedBlock.params).value());
}

namespace
{
// A host map whose getter hands out the next number on each call, as a stateful accessor may
struct CountingMapAccessor : IMapItemAccessor
{
    mutable int64_t calls = 0;

    [[nodiscard]] size_t GetSize() const override { return 1; }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return name == "n"; }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override { return name == "n" ? Value(++calls) : Value(); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "n" }; }
};
} // namespace

TEST(BorrowedCellsSingle, IncludedClosureDoesNotSeeTheHiddenLoop)
{
    // A macro the included template stores reads `loop` as the include saw it: undefined, unless the including
    // body names `loop` (Codex review of #954). The expectations are Python's
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("t", "{% macro f() %}{{ loop is defined }}{% endmacro %}{% set ns.f = f %}");
    TemplateEnv env;
    env.AddFilesystemHandler(std::string(), fs);
    const std::string cases[][2] = {
        { "{% set ns = namespace(f=none) %}{% for x in [1] %}{% include 't' %}{% endfor %}{{ ns.f() }}", "False" },
        { "{% set ns = namespace(f=none) %}{% for x in [1] %}{{ loop.index }}{% include 't' %}{% endfor %}{{ ns.f() }}", "1True" },
    };
    for (const auto& c : cases)
    {
        EXPECT_EQ(c[1], Render(c[0], {}, &env)) << c[0];
    }
}

TEST(BorrowedCellsSingle, NestedGenericRenderAsksTheHostOnce)
{
    // 0481: a nested render the outer one keeps copies its GenericMap params from the values it
    // already took, not by asking the host's accessor again (Codex review of #878)
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    CountingMapAccessor accessor;
    std::string nested;
    ValuesMap params;
    params["inner"] = UserCallable(
        [&env, &accessor, &nested](const UserCallableParams&) {
            Template tpl(&env);
            EXPECT_TRUE(!!tpl.Load("{{ n }}{% set _ = g.append(n) %}"));
            const GenericMap map([&accessor]() { return &accessor; });
            auto result = tpl.RenderAsString(map);
            EXPECT_TRUE(!!result);
            nested = result ? result.value() : std::string();
            return Value(std::string());
        },
        {});
    EXPECT_EQ("|1", Render("{{ inner() }}|{{ g|join }}", params, &env));
    EXPECT_EQ("1", nested);
    EXPECT_EQ(1, accessor.calls);
}

namespace
{
// Renders, in `env`, a template that writes a global when the outer render asks for `n`
struct RenderingMapAccessor : IMapItemAccessor
{
    explicit RenderingMapAccessor(TemplateEnv& envToUse)
        : env(envToUse)
    {
    }
    [[nodiscard]] size_t GetSize() const override { return 1; }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return name == "n"; }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        if (name != "n")
        {
            return Value();
        }
        Template tpl(&env);
        EXPECT_TRUE(!!tpl.Load("{% set _ = g.append(1) %}{% macro m() %}M{% endmacro %}{% set _ = g.append(m) %}{{ g|length }}"));
        auto result = tpl.RenderAsString(ValuesMap{});
        EXPECT_TRUE(!!result);
        return Value(result ? result.value() : std::string());
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "n" }; }

    TemplateEnv& env;
};
} // namespace

TEST(BorrowedCellsSingle, NestedRenderInAGenericParamOfItsOuterRender)
{
    // 0611: a render reads its snapshot of the globals from the start, while its GenericMap params run host
    // code. A render started there writes a global and drops the snapshot the outer one reads. The outer render
    // does not see the nested writes (master's output); the snapshot must outlive the nested render (ASan)
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    Template tpl(&env);
    ASSERT_TRUE(!!tpl.Load("{{ n }}|{{ g }}|{{ g[-1]() if g|length > 1 }}"));
    for (int i = 0; i < 2; ++i)
    {
        RenderingMapAccessor accessor(env);
        const GenericMap map([&accessor]() { return &accessor; });
        auto result = tpl.RenderAsString(map);
        ASSERT_TRUE(!!result);
        EXPECT_EQ("2|[]|", result.value());
    }
}

TEST(BorrowedCellsSingle, NestedRenderGenericParamsOutliveTheHost)
{
    // 0524: a nested render's GenericList and GenericMap params, whose containers the host frees once that render
    // returns, stored in a shared global directly and through a closure, are read by the outer render as Python
    // reads them: the render took their items
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    ValuesMap params;
    params["inner"] = UserCallable(
        [&env](const UserCallableParams&) {
            Template tpl(&env);
            EXPECT_TRUE(!!tpl.Load("{% set _ = g.append(p) %}{% set _ = g.append(d) %}"
                                   "{% macro m() %}{{ p|join }}{{ d.n }}{% endmacro %}{% set _ = g.append(m) %}"));
            const std::vector<int64_t> items{ 1, 2 };
            CountingMapAccessor accessor;
            ValuesMap nested{ { "p", MakeGenericList(items.begin(), items.end()) }, { "d", GenericMap([&accessor]() { return &accessor; }) } };
            auto result = tpl.RenderAsString(nested);
            EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
            return Value(std::string());
        },
        {});
    EXPECT_EQ("12|1|121", Render("{{ inner() }}{{ g[0]|join }}|{{ g[1].n }}|{{ g[2]() }}", params, &env));
}

namespace
{
// A host object with one attribute, `x`
class SevenObject final : public IHostObject
{
public:
    [[nodiscard]] const char* TypeName() const override { return "Seven"; }
    [[nodiscard]] std::string Str() const override { return "seven"; }
    [[nodiscard]] std::string Repr() const override { return "seven"; }
    [[nodiscard]] std::optional<Value> GetAttr(std::string_view name) const override
    {
        return name == "x" ? std::optional<Value>(Value(int64_t{ 7 })) : std::nullopt;
    }
};

// An accessor of the host's own that carries an object, as the Python module's for the pairs of a walk (0713)
class CarryingAccessor final : public IMapItemAccessor
{
public:
    [[nodiscard]] const IHostObject* AsHostObject() const noexcept override { return &m_object; }
    [[nodiscard]] size_t GetSize() const override { return 0; }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return {}; }

private:
    SevenObject m_object;
};

// A map whose every item is the map itself, as a reflected struct that points back at its parent is
struct CyclicMapAccessor : IMapItemAccessor
{
    [[nodiscard]] size_t GetSize() const override { return 2; }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return name == "a" || name == "b"; }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        return HasValue(name) ? Value(GenericMap([this]() { return this; })) : Value();
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return { "a", "b" }; }
};
} // namespace

TEST(BorrowedCellsSingle, NestedRenderGenericParamsTheHostKeepsAlive)
{
    // 0524 (verifier of #927): a host object, an undefined value and a cyclic map a nested render stores in a shared
    // global stay what they are, not a dict of their items: the bridge keeps the first two alive, and the host the
    // map it views
    UndefinedDescription strict;
    strict.policy = UndefinedPolicy::Strict;
    strict.name = "p";
    CyclicMapAccessor cyclic;
    const std::vector<std::pair<Value, std::string>> rows{
        { MakeHostValue(std::make_shared<const SevenObject>()), "{{ g[0].x }}|{{ g[0] }}" },
        { MakeUndefined(strict), "{{ g[0] is defined }}" },
        { GenericMap([&cyclic]() { return &cyclic; }), "{{ g[0].a.b is mapping }}" },
        { GenericMap(std::make_shared<const CarryingAccessor>()), "{{ g[0].x }}|{{ g[0] }}" },
    };
    const std::vector<std::string> expected{ "7|seven", "False", "True", "7|seven" };
    for (std::size_t row = 0; row < rows.size(); ++row)
    {
        TemplateEnv env;
        env.AddGlobal("g", ValuesList{});
        ValuesMap params;
        params["inner"] = UserCallable(
            [&env, &rows, row](const UserCallableParams&) {
                Template tpl(&env);
                EXPECT_TRUE(!!tpl.Load("{% set _ = g.append(p) %}"));
                auto result = tpl.RenderAsString(ValuesMap{ { "p", rows[row].first } });
                EXPECT_TRUE(!!result) << row << ": " << (result ? std::string() : result.error().ToString());
                return Value(std::string());
            },
            {});
        EXPECT_EQ(expected[row], Render("{{ inner() }}" + rows[row].second, params, &env)) << row;
    }
}

TEST(BorrowedCellsSingle, NestedRenderSelfOutsideItsRender)
{
    // 0481, 0491: a nested render's `self` stored in a global and called once that render ended
    // renders the blocks the outer render keeps, as Python does
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    ValuesMap params;
    params["inner"] = UserCallable(
        [&env](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load("{% block b %}blk{% endblock %}{% set _ = g.append(self) %}"));
            EXPECT_TRUE(!!tpl->RenderAsString({}));
            return Value(std::string());
        },
        {});
    Template outer(&env);
    ASSERT_TRUE(!!outer.Load("{{ inner() }}{{ g[-1].b() }}"));
    EXPECT_EQ("blk", outer.RenderAsString(params).value());
}

TEST(BorrowedCellsSingle, NestedRenderScopedBlockSelfKeepsItsParams)
{
    // 0626: the `self` of a scoped block at a nested render's top level, stored in a global and called by the outer
    // render, reads the nested render's params from the call's snapshot, not the outer render's of the same name
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    ValuesMap params;
    params["x"] = "outer";
    params["inner"] = UserCallable(
        [&env](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load("{% block b scoped %}{% set _ = g.append(self.b) %}[{{ x }}]{% endblock %}"));
            EXPECT_EQ("[inner]", tpl->RenderAsString({ { "x", "inner" } }).value());
            return Value(std::string());
        },
        {});
    Template outer(&env);
    ASSERT_TRUE(!!outer.Load("{{ inner() }}{{ g[-1]() }}"));
    EXPECT_EQ("[inner]", outer.RenderAsString(params).value());
}

TEST(BorrowedCellsSingle, NestedRenderValueOutlivesItsTemplateInsideAnotherEnvironment)
{
    // 0481: the render that keeps the nested template runs itself inside a render of another
    // environment, which gets the kept trees when it ends, with what that render noted
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    TemplateEnv otherEnv;
    ValuesMap params;
    params["inner"] = UserCallable(
        [&env](const UserCallableParams&) {
            auto tpl = std::make_unique<Template>(&env);
            EXPECT_TRUE(!!tpl->Load("{% macro m() %}hi{% endmacro %}{% set _ = g.append(m) %}{% set ns = namespace(f=m) %}{% set _ = g.append(ns) %}"));
            EXPECT_TRUE(!!tpl->RenderAsString({}));
            return Value(std::string());
        },
        {});
    Template middle(&env);
    ASSERT_TRUE(!!middle.Load("{{ inner() }}{{ g[0]() }}{{ g[1].f() }}"));
    ValuesMap outerParams;
    outerParams["middle"] = UserCallable(
        [&middle, &params](const UserCallableParams&) {
            auto result = middle.RenderAsString(params);
            return Value(result ? result.value() : result.error().ToString());
        },
        {});
    EXPECT_EQ("hihi", Render("{{ middle() }}", outerParams, &otherEnv));
}

TEST(BorrowedCellsSingle, NestedRenderValueOutlivesItsTemplateAcrossAnotherEnvironment)
{
    // 0481: a render of another environment, or of no environment, runs between two renders that
    // read the outermost render's globals. The innermost one stores a macro in the middle render's
    // cell (SnapshotOwner stops at the other environment) and its template goes before the middle
    // render calls it: the outermost render keeps it, as a cell holds a value of it
    for (const bool withEnv : { true, false })
    {
        TemplateEnv env;
        env.AddGlobal("g", ValuesList{});
        TemplateEnv otherEnv;
        // Each level renders the next one in a template it destroys before it returns
        std::vector<std::string> sources{ "{{ h0() }}", "{{ h1() }}", "{{ h2() }}[{{ g[-1]() }}]", "{% macro m() %}hi{% endmacro %}{% set _ = g.append(m) %}" };
        std::vector<TemplateEnv*> envs{ &env, withEnv ? &otherEnv : nullptr, &env, &env };
        ValuesMap params;
        for (std::size_t level = 0; level + 1 < sources.size(); ++level)
        {
            params["h" + std::to_string(level)] = UserCallable(
                [&, next = level + 1](const UserCallableParams&) {
                    auto tpl = std::make_unique<Template>(envs[next]);
                    EXPECT_TRUE(!!tpl->Load(sources[next]));
                    auto result = tpl->RenderAsString(params);
                    EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
                    return Value(result ? result.value() : std::string());
                },
                {});
        }
        EXPECT_EQ("[hi]", Render(sources[0], params, &env)) << withEnv;
    }
}

TEST(BorrowedCellsSingle, NestedRenderFirstWriteAcrossAnotherEnvironment)
{
    // 0491: the innermost render of A -> B -> A writes a global first: the write goes to the outermost render that
    // shares its snapshot, past the render of another environment (or of none) between them, which then reads it, as
    // Python does ([1]); a closure it stores there reads its names
    for (const bool withEnv : { true, false })
    {
        TemplateEnv env;
        env.AddGlobal("g", ValuesList{});
        TemplateEnv otherEnv;
        std::vector<std::string> sources{ "{{ h0() }}{{ g }}|{{ g[-1]() if g|length > 1 }}", "{{ h1() }}",
                                          "{% set _ = g.append(1) %}{% set x = 'X' %}{% macro m() %}{{ x }}{% endmacro %}{% set _ = g.append(m) %}" };
        std::vector<TemplateEnv*> envs{ &env, withEnv ? &otherEnv : nullptr, &env };
        ValuesMap params;
        for (std::size_t level = 0; level + 1 < sources.size(); ++level)
        {
            params["h" + std::to_string(level)] = UserCallable(
                [&, next = level + 1](const UserCallableParams&) {
                    auto tpl = std::make_unique<Template>(envs[next]);
                    EXPECT_TRUE(!!tpl->Load(sources[next]));
                    auto result = tpl->RenderAsString(params);
                    EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
                    return Value(result ? result.value() : std::string());
                },
                {});
        }
        const auto result = Render(sources[0], params, &env);
        EXPECT_EQ("[1, <Macro 'm'>]|X", result) << withEnv;
    }
}

TEST(BorrowedCellsSingle, NestedRenderValueCopiedOutThroughALentMacro)
{
    // 0481: the innermost render writes `g` first, in its own registry (another environment, or
    // none, runs in between), and calls back a macro of the outermost render, lent through the
    // host, which copies its value into a list of the outermost render. Its template goes before
    // that render calls the value: the outermost render keeps it all the same (advisor, round 3)
    for (const bool withEnv : { true, false })
    {
        for (const char* stored : { "m", "{'f': m}" })
        {
            TemplateEnv env;
            env.AddGlobal("g", ValuesList{});
            TemplateEnv otherEnv;
            Value lent;
            ValuesMap params;
            params["h2"] = UserCallable(
                [&](const UserCallableParams&) {
                    auto tpl = std::make_unique<Template>(&env);
                    EXPECT_TRUE(!!tpl->Load(std::string("{% macro m() %}hi{% endmacro %}{% set _ = g.append(") + stored + ") %}{{ cb() }}"));
                    auto result = tpl->RenderAsString({ { "cb", lent } });
                    EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
                    return Value(std::string());
                },
                {});
            params["h1"] = UserCallable(
                [&](const UserCallableParams& p) {
                    lent = p["s"];
                    auto tpl = std::make_unique<Template>(withEnv ? &otherEnv : nullptr);
                    EXPECT_TRUE(!!tpl->Load("{{ h2() }}"));
                    auto result = tpl->RenderAsString(params);
                    EXPECT_TRUE(!!result) << (result ? std::string() : result.error().ToString());
                    lent = Value();
                    return Value(std::string());
                },
                { ArgInfo{ "s" } });
            const std::string call = std::string(stored) == "m" ? "l[0]()" : "l[0].f()";
            EXPECT_EQ("[hi]", Render("{% set l = [] %}{% macro store() %}{% set _ = l.append(g[-1]) %}{% endmacro %}{{ h1(store) }}[{{ " + call + " }}]", params, &env))
                << withEnv << stored;
        }
    }
}

TEST(BorrowedCellsSingle, WideNestedRenderMacroOutlivesItsTemplate)
{
    // 0481 for wide templates
    TemplateEnv env;
    env.AddGlobal("g", ValuesList{});
    ValuesMap params;
    params["inner"] = UserCallable(
        [&env](const UserCallableParams&) {
            auto tpl = std::make_unique<TemplateW>(&env);
            EXPECT_TRUE(!!tpl->Load(L"{% macro m() %}hi{% endmacro %}{% set _ = g.append(m) %}"));
            EXPECT_TRUE(!!tpl->RenderAsString({}));
            return Value(std::string());
        },
        {});
    TemplateW outer(&env);
    ASSERT_TRUE(!!outer.Load(L"{% set _ = g.append(1) %}{{ inner() }}{{ g[-1]() }}"));
    auto result = outer.RenderAsString(params);
    ASSERT_TRUE(!!result);
    EXPECT_EQ(L"hi", result.value());
}
