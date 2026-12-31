// Tests of the `jinja2cpp` command-line tool (tools/cli/, docs/tasks/0619): the options of `render`
// and `check`, and a slice of the parity corpus run through the tool and held to Python Jinja2's output

#include <cli.h>

#include <jinja2cpp/config.h>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <cstddef>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace
{

namespace fs = std::filesystem;

struct CliResult
{
    int code = -1;
    std::string out;
    std::string err;
};

CliResult RunCli(const std::vector<std::string>& args, const std::string& stdinText = {})
{
    std::istringstream in(stdinText);
    std::ostringstream out;
    std::ostringstream err;
    CliResult result;
    result.code = jinja2::cli::Run(args, in, out, err);
    result.out = out.str();
    result.err = err.str();
    return result;
}

class CliTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // Random: parts of the suite run side by side as processes, where a counter or an address can repeat
        static std::atomic<int> counter{ 0 };
        m_dir = fs::temp_directory_path() / ("jinja2cpp_cli_test_" + std::to_string(counter.fetch_add(1)) + "_" + std::to_string(std::random_device{}()));
        fs::remove_all(m_dir);
        fs::create_directories(m_dir);
    }

    void TearDown() override
    {
        std::error_code ec;
        fs::remove_all(m_dir, ec);
    }

    std::string Write(const std::string& name, const std::string& text)
    {
        const fs::path path = m_dir / jinja2::cli::PathFromUtf8(name);
        fs::create_directories(path.parent_path());
        std::ofstream(path, std::ios::binary) << text;
        return jinja2::cli::PathToUtf8(path);
    }

    static std::string Read(const std::string& path)
    {
        std::ifstream file(jinja2::cli::PathFromUtf8(path), std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }

    [[nodiscard]] std::string Path(const std::string& name) const { return jinja2::cli::PathToUtf8(m_dir / jinja2::cli::PathFromUtf8(name)); }

    fs::path m_dir;
};

} // namespace

TEST_F(CliTest, VersionAndHelp)
{
    auto version = RunCli({ "--version" });
    EXPECT_EQ(version.code, 0);
    EXPECT_EQ(version.out.rfind("jinja2cpp ", 0), 0u);
    EXPECT_EQ(RunCli({ "--help" }).code, 0);
    EXPECT_NE(RunCli({ "--help" }).out.find("jinja2cpp render"), std::string::npos);
}

TEST_F(CliTest, UsageErrors)
{
    EXPECT_EQ(RunCli({}).code, 2);
    EXPECT_EQ(RunCli({ "frobnicate" }).code, 2);
    EXPECT_EQ(RunCli({ "render" }).code, 2);
    EXPECT_EQ(RunCli({ "render", "a", "b" }).code, 2);
    EXPECT_EQ(RunCli({ "render", "a", "--bogus" }).code, 2);
    EXPECT_EQ(RunCli({ "render", "a", "--data" }).code, 2);
    EXPECT_EQ(RunCli({ "render", "a", "--set", "novalue" }).code, 2);
    EXPECT_EQ(RunCli({ "render", "a", "--extension", "nope" }).code, 2);
    EXPECT_EQ(RunCli({ "check" }).code, 2);
    EXPECT_EQ(RunCli({ "check", "a", "--format", "xml" }).code, 2);
    EXPECT_EQ(RunCli({ "check", "a", "--set", "k=v" }).code, 2); // render's option
    EXPECT_EQ(RunCli({ "render", Path("missing.j2") }).code, 2);
}

TEST_F(CliTest, RenderWithDataAndSet)
{
    const auto tpl = Write("t.j2", "Hello {{ name }}, {{ n + 1 }}, {{ items|join(',') }}{{ who }}");
    const auto data = Write("d.json", R"({"name": "World", "n": 41, "items": [1, 2, 3], "who": "data"})");
    auto result = RunCli({ "render", tpl, "--data", data });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "Hello World, 42, 1,2,3data");

    // --set wins over --data and gives strings; both spellings of an option's value
    result = RunCli({ "render", tpl, "--data=" + data, "--set", "who=set", "--set=n=x" });
    EXPECT_EQ(result.code, 1); // "x" + 1 fails
    result = RunCli({ "render", tpl, "--data", data, "--set", "who=a=b" });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "Hello World, 42, 1,2,3a=b");
}

// An integer beyond 64 bits stays an integer, as json.loads and safe_load keep it (docs/tasks/0714)
TEST_F(CliTest, IntegersBeyondSixtyFourBits)
{
    const auto tpl = Write("t.j2", "{{ x }} {{ y }} {{ x is integer }} {{ d|tojson }} {{ f }}");
    const auto data = Write("d.json", R"({"x": 123456789012345678901234567890, "y": -9223372036854775809,
        "d": {"a": [18446744073709551616], "b": 1, "a": [18446744073709551617]}, "f": 1e3})");
    auto result = RunCli({ "render", tpl, "--data", data });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, R"(123456789012345678901234567890 -9223372036854775809 True {"a": [18446744073709551617], "b": 1} 1000.0)");

    const std::string binary = "0b1" + std::string(70, '0');
    const std::string octal = "01" + std::string(30, '7');
    const auto yaml = Write("d.yaml", "x: 123_456_789_012_345_678_901_234_567_890\ny: -0x1ffffffffffffffffff\nd: [" + binary + ", " + octal + "]\nf: -9223372036854775809\n");
    result = RunCli({ "render", tpl, "--data", yaml });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "123456789012345678901234567890 -9444732965739290427391 True [1180591620717411303424, 2475880078570760549798248447] -9223372036854775809");

    // PyYAML's int() stops at 4300 decimal digits; the other bases get the same width
    for (const std::string& wide : { std::string(4301, '1'), "0x1" + std::string(3600, '0') })
    {
        result = RunCli({ "render", tpl, "--data", Write("long.yaml", "x: " + wide + "\n") });
        EXPECT_EQ(result.code, 2);
        EXPECT_NE(result.err.find("4300 decimal digits"), std::string::npos) << result.err;
    }

    // A float past the range of a double stays an error of the JSON reader
    result = RunCli({ "render", tpl, "--data", Write("over.json", "{\"x\": 1e400}") });
    EXPECT_EQ(result.code, 2);
    EXPECT_NE(result.err.find("number overflow"), std::string::npos) << result.err;
}

TEST_F(CliTest, RenderFromStdinAndToFile)
{
    auto result = RunCli({ "render", "-", "--set", "x=1" }, "x={{ x }}\n");
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "x=1"); // as Jinja2: the final newline is dropped

    const auto tpl = Write("t.j2", "{{ 'ab' * 2 }}");
    const std::string outFile = Path("out/result.txt");
    fs::create_directories(m_dir / "out");
    result = RunCli({ "render", tpl, "-o", outFile });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "");
    EXPECT_EQ(Read(outFile), "abab");

    // Data from stdin
    result = RunCli({ "render", tpl, "--data", "-" }, "{}");
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "abab");
    EXPECT_EQ(RunCli({ "render", "-", "--data", "-" }, "{}").code, 2);
}

TEST_F(CliTest, FailedRenderWritesNoOutputFile)
{
    const auto tpl = Write("t.j2", "before {{ 1 / 0 }}");
    const std::string outFile = Path("out.txt");
    auto result = RunCli({ "render", tpl, "-o", outFile });
    EXPECT_EQ(result.code, 1);
    EXPECT_FALSE(result.err.empty());
    EXPECT_FALSE(fs::exists(outFile));
}

TEST_F(CliTest, StrictUndefinedAndAutoescape)
{
    const auto tpl = Write("t.j2", "[{{ missing }}]{{ html }}");
    const auto data = Write("d.json", R"({"html": "<b>"})");
    auto result = RunCli({ "render", tpl, "--data", data });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "[]<b>");
    EXPECT_EQ(RunCli({ "render", tpl, "--data", data, "--strict" }).code, 1);
    result = RunCli({ "render", tpl, "--data", data, "--autoescape" });
    EXPECT_EQ(result.out, "[]&lt;b&gt;");
}

TEST_F(CliTest, IncludesAreConfinedToTheTemplatesDirectory)
{
    Write("sub/main.j2", "{% include 'part.j2' %}|{% include '../secret.j2' %}");
    Write("sub/part.j2", "part");
    Write("secret.j2", "secret");
    auto result = RunCli({ "render", Path("sub/main.j2") });
    EXPECT_EQ(result.code, 1);
    EXPECT_EQ(result.out, "");

    Write("sub/ok.j2", "{% include 'part.j2' %}!");
    result = RunCli({ "render", Path("sub/ok.j2") });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "part!");
}

TEST_F(CliTest, DataFileProblems)
{
    const auto tpl = Write("t.j2", "x");
    EXPECT_EQ(RunCli({ "render", tpl, "--data", Path("missing.json") }).code, 2);
    EXPECT_EQ(RunCli({ "render", tpl, "--data", Path("") }).code, 2); // a directory
    EXPECT_EQ(RunCli({ "check", Path("") }).code, 2);
    EXPECT_EQ(RunCli({ "render", tpl, "--data=" }).code, 2); // an empty value
    EXPECT_EQ(RunCli({ "render", tpl, "--data", Write("bad.json", "{") }).code, 2);
    EXPECT_EQ(RunCli({ "render", tpl, "--data", Write("list.json", "[1]") }).code, 2);
    auto yaml = RunCli({ "render", tpl, "--data", Write("bad.yaml", "a: [1\n") });
    EXPECT_EQ(yaml.code, 2);
    EXPECT_NE(yaml.err.find("bad.yaml"), std::string::npos) << yaml.err;
    EXPECT_NE(yaml.err.find("line"), std::string::npos) << yaml.err;
    EXPECT_EQ(RunCli({ "check", tpl, "--data", Write("bad.yml", "- 1\n") }).code, 2); // not an object
}

TEST_F(CliTest, UntrustedLimitsAndExtensions)
{
    const auto big = Write("big.j2", "{% for i in range(1000000) %}{% endfor %}done");
    EXPECT_EQ(RunCli({ "render", big }).code, 0);
    EXPECT_EQ(RunCli({ "render", big, "--untrusted" }).code, 1); // range() is capped at 100000 items

    const auto list = Write("list.j2", "{% set l = [1] %}{{ l.append(2) }}{{ l }}");
    EXPECT_EQ(RunCli({ "render", list, "--untrusted" }).code, 1); // read-only containers

    const auto doStmt = Write("do.j2", "{% set l = [1] %}{% do l.append(2) %}{{ l }}");
    EXPECT_EQ(RunCli({ "render", doStmt }).code, 1);
    auto result = RunCli({ "render", doStmt, "--extension", "do" });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "[1, 2]");
}

#if JINJA2CPP_HAS_CHAT_TEMPLATES
TEST_F(CliTest, ChatMode)
{
    const auto tpl = Write("chat.j2",
                           "{% for m in messages %}<|{{ m['role'] }}|>{{ m['content'] }}\n{% endfor %}"
                           "{% if add_generation_prompt %}<|assistant|>{% endif %}");
    const auto messages = Write("m.json", R"([{"role": "user", "content": "hi"}, {"role": "assistant", "content": "hello"}])");
    auto result = RunCli({ "render", tpl, "--chat", messages, "--add-generation-prompt" });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(result.out, "<|user|>hi\n<|assistant|>hello\n<|assistant|>");
    result = RunCli({ "render", tpl, "--chat", messages });
    EXPECT_EQ(result.out, "<|user|>hi\n<|assistant|>hello\n");

    // Escaping asked for on the command line survives the preset
    const auto html = Write("html.j2", "{{ messages[0].content }}");
    const auto script = Write("s.json", R"([{"role": "user", "content": "<b>"}])");
    EXPECT_EQ(RunCli({ "render", html, "--chat", script }).out, "<b>");
    EXPECT_EQ(RunCli({ "render", html, "--chat", script, "--autoescape" }).out, "&lt;b&gt;");
    EXPECT_EQ(RunCli({ "render", html, "--chat", script, "--untrusted" }).out, "&lt;b&gt;");

    // The preset is on: raise_exception exists, and the object form carries other params
    const auto raising = Write("raise.j2", "{{ raise_exception('stop: ' ~ topic) }}");
    result = RunCli({ "render", raising, "--chat", Write("o.json", R"({"topic": "x"})") });
    EXPECT_EQ(result.code, 1);
    EXPECT_NE(result.err.find("stop: x"), std::string::npos);
}

#endif

TEST_F(CliTest, CheckCleanAndSyntaxError)
{
    const auto good = Write("good.j2", "{% for x in xs %}{{ x|upper }}{% endfor %}");
    auto result = RunCli({ "check", good, "--var", "xs" });
    EXPECT_EQ(result.code, 0) << result.out << result.err;
    EXPECT_EQ(result.out, "");

    const auto bad = Write("bad.j2", "line one\n{% if x %}\nno end");
    result = RunCli({ "check", bad });
    EXPECT_EQ(result.code, 1);
    EXPECT_NE(result.out.find("bad.j2"), std::string::npos);
    EXPECT_NE(result.out.find("error"), std::string::npos);

    // One bad file among good ones: all are reported
    result = RunCli({ "check", good, bad, "--var", "xs", "--format", "json" });
    EXPECT_EQ(result.code, 1);
    const auto report = nlohmann::json::parse(result.out);
    EXPECT_FALSE(report["ok"].get<bool>());
    ASSERT_EQ(report["files"].size(), 2u);
    EXPECT_TRUE(report["files"][0]["ok"].get<bool>());
    EXPECT_FALSE(report["files"][1]["ok"].get<bool>());
    const auto& finding = report["files"][1]["findings"][0];
    EXPECT_EQ(finding["severity"], "error");
    EXPECT_EQ(finding["kind"], "syntax");
    EXPECT_GE(finding["line"].get<unsigned>(), 1u);
    EXPECT_TRUE(finding.contains("code"));
    EXPECT_EQ(RunCli({ "check", Path("missing.j2") }).code, 2);
}

TEST_F(CliTest, CheckUnknownFilterAndTest)
{
    const auto filter = Write("f.j2", "{{ x|nosuchfilter }}");
    auto result = RunCli({ "check", filter, "--var", "x", "--format", "json" });
    EXPECT_EQ(result.code, 1) << result.out;
    EXPECT_NE(result.out.find("nosuchfilter"), std::string::npos);

    const auto test = Write("t.j2", "{{ x is nosuchtest }}");
    result = RunCli({ "check", test, "--var", "x" });
    EXPECT_EQ(result.code, 1) << result.out;
    EXPECT_NE(result.out.find("nosuchtest"), std::string::npos);
}

// Paths outside the ANSI code page: a template, data and output file, and an include, named in UTF-8
// (docs/tasks/0684; on Windows main() converts the command line from UTF-16 to UTF-8)
TEST_F(CliTest, NonAsciiPaths)
{
    const std::string dir = "d\xC3\xA9j\xC3\xA0/\xE6\x97\xA5\xE6\x9C\xAC";
    const auto tpl = Write(dir + "/t\xC3\xA9mpl\xC3\xA2te.j2", "{% include 'inc\xC3\xA9.j2' %}{{ name }}\n");
    Write(dir + "/inc\xC3\xA9.j2", "[inc]");
    const auto data = Write(dir + "/d\xC3\xA1ta.json", R"({"name": "\u00e9\u65e5"})");
    const auto out = Path(dir + "/\xC3\xB6ut.txt");
    auto result = RunCli({ "render", tpl, "--data", data, "--output", out });
    EXPECT_EQ(result.code, 0) << result.err;
    EXPECT_EQ(Read(out), "[inc]\xC3\xA9\xE6\x97\xA5");

    result = RunCli({ "check", tpl, "--data", data });
    EXPECT_EQ(result.code, 0) << result.out << result.err;
    EXPECT_EQ(result.out, "");
}

// `--data FILE.yaml` (docs/tasks/0682): PyYAML's safe_load rules, so the expected texts below are what
// Python Jinja2 renders from yaml.safe_load of the same document
TEST_F(CliTest, YamlDataMatchesPyYaml)
{
    const auto yaml = Write("d.yaml", R"(
s: hello
i: 42
neg: -7
oct: 0755
hexa: 0xFF
bina: 0b1010
under: 1_000
sexa: 1:30
f: 1.5
f2: .5
fnoexp: 1e3
inf: .inf
t: true
y: yes
n: no
off: Off
yn: y
nul: null
empty:
q: "42"
str: !!str 42
ver: 1.2.3
badoct: 09
list: [1, [2, 3, {a: b}], {x: 1}]
)");
    const auto json = Write("d.json", R"({"s": "hello", "i": 42, "list": [1, [2, 3, {"a": "b"}], {"x": 1}]})");

    const char* const expected[][2] = {
        { "s", "\"hello\"" },
        { "i", "42" },
        { "neg", "-7" },
        { "oct", "493" },
        { "hexa", "255" },
        { "bina", "10" },
        { "under", "1000" },
        { "sexa", "90" },
        { "f", "1.5" },
        { "f2", "0.5" },
        { "fnoexp", "\"1e3\"" },
        { "inf", "Infinity" },
        { "t", "true" },
        { "y", "true" },
        { "n", "false" },
        { "off", "false" },
        { "yn", "\"y\"" },
        { "nul", "null" },
        { "empty", "null" },
        { "q", "\"42\"" },
        { "str", "\"42\"" },
        { "ver", "\"1.2.3\"" },
        { "badoct", "\"09\"" },
        { "list", R"([1, [2, 3, {"a": "b"}], {"x": 1}])" },
    };
    for (const auto& row : expected)
    {
        const auto probe = Write("p.j2", std::string("{{ ") + row[0] + "|tojson }}");
        const auto result = RunCli({ "render", probe, "--data", yaml });
        EXPECT_EQ(result.code, 0) << row[0] << result.err;
        EXPECT_EQ(result.out, row[1]) << row[0];
    }

    // The same document as JSON and as YAML gives the same output
    const auto probe = Write("same.j2", "{{ s }} {{ i }} {{ list|tojson }}");
    EXPECT_EQ(RunCli({ "render", probe, "--data", yaml }).out, RunCli({ "render", probe, "--data", json }).out);
}

TEST_F(CliTest, YamlAnchorsAndMergeKeys)
{
    const auto yaml = Write("a.yml", R"(
base: &base
  a: 1
  b: 2
derived:
  <<: *base
  b: 3
  c: 4
multi:
  <<: [*base, {a: 9, z: 0}]
  q: 1
override_first:
  a: 5
  <<: *base
list: &l [1, 2]
again: *l
)");
    const auto probe = Write("p.j2", "{{ base|tojson }} {{ derived|tojson }} {{ multi|tojson }} {{ override_first|tojson }} {{ again|tojson }}");
    const auto result = RunCli({ "render", probe, "--data", yaml });
    EXPECT_EQ(result.code, 0) << result.err;
    // The merge leaves the anchored mapping as it was
    EXPECT_EQ(result.out,
              "{\"a\": 1, \"b\": 2} {\"a\": 1, \"b\": 3, \"c\": 4} {\"a\": 1, \"b\": 2, \"q\": 1, \"z\": 0} {\"a\": 5, \"b\": 2} [1, 2]");
}

TEST_F(CliTest, YamlLimitsAndErrors)
{
    const auto probe = Write("p.j2", "x");

    // "Billion laughs": every level holds nine aliases of the one before
    std::string laughs = "a0: &a0 [x, x, x, x, x, x, x, x, x]\n";
    for (int i = 1; i <= 9; ++i)
    {
        laughs += "a" + std::to_string(i) + ": &a" + std::to_string(i) + " [";
        for (int j = 0; j < 9; ++j)
        {
            laughs += std::string(j ? ", " : "") + "*a" + std::to_string(i - 1);
        }
        laughs += "]\n";
    }
    auto result = RunCli({ "render", probe, "--data", Write("laughs.yaml", laughs) });
    EXPECT_EQ(result.code, 2);
    EXPECT_NE(result.err.find("expands to more than"), std::string::npos) << result.err;

    // One big string, many aliases: the nodes are few, the bytes are not
    {
        std::string big = "big: &b \"" + std::string(std::size_t{ 1 } << 20, 'x') + "\"\nlist: [";
        for (int i = 0; i < 100; ++i)
        {
            big += std::string(i ? ", " : "") + "*b";
        }
        big += "]\n";
        result = RunCli({ "render", probe, "--data", Write("bytes.yaml", big) });
        EXPECT_EQ(result.code, 2);
        EXPECT_NE(result.err.find("bytes of text"), std::string::npos) << result.err;
    }

    // An anchor that contains itself
    result = RunCli({ "render", probe, "--data", Write("cycle.yaml", "a: &a [*a]\n") });
    EXPECT_EQ(result.code, 2);

    // Deep nesting is an error, not a crash: past the tool's cap, and past the parser's own
    result = RunCli({ "render", probe, "--data", Write("deep.yaml", "a: " + std::string(300, '[') + std::string(300, ']') + "\n") });
    EXPECT_EQ(result.code, 2);
    EXPECT_NE(result.err.find("deeper"), std::string::npos) << result.err;
    result = RunCli({ "render", probe, "--data", Write("deeper.yaml", "a: " + std::string(500, '[') + "\n") });
    EXPECT_EQ(result.code, 2);

    // Not UTF-8 text
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("latin.yaml", "a: \xE9\n") }).code, 2);

    // Several documents, an unknown tag, a merge of a scalar, a top-level list
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("multi.yaml", "a: 1\n---\nb: 2\n") }).code, 2);
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("tag.yaml", "a: !!binary aGk=\n") }).code, 2);
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("merge.yaml", "a:\n  <<: 1\n") }).code, 2);
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("list.yaml", "- 1\n") }).code, 2);
    // An empty file is a null document, not an object
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("empty.yaml", "") }).code, 2);
    // `check` reads it too, and declares its keys
    EXPECT_EQ(RunCli({ "check", Write("c.j2", "{{ name }}"), "--data", Write("n.yaml", "name: x\n"), "--strict" }).code, 0);
}

// Leftovers of 0682 (docs/tasks/0692)
TEST_F(CliTest, YamlLeftovers)
{
    const auto probe = Write("p.j2", "{{ v|tojson }}");
    const auto yamlValue = [&](const std::string& scalar) { return RunCli({ "render", probe, "--data", Write("v.yaml", "v: " + scalar + "\n") }); };

    // A float past the range is infinity, as Python's float() gives
    EXPECT_EQ(yamlValue("1.0e+400").out, "Infinity");
    EXPECT_EQ(yamlValue("-1.0e+400").out, "-Infinity");
    // A base-60 integer with a huge part is a (large) double, not a truncated integer
    {
        const auto result = yamlValue("99999999999999999999:30");
        EXPECT_EQ(result.code, 0) << result.err;
        EXPECT_NE(result.out.find("e+21"), std::string::npos) << result.out;
    }
    // A base-60 value that still fits 64 bits stays exact, whatever its first part; `0_` is an octal zero
    EXPECT_EQ(yamlValue("9999999999999:59:59").out, "35999999999999999");
    EXPECT_EQ(yamlValue("0_").out, "0");
    EXPECT_EQ(yamlValue("0__").out, "0");
    // `0b_` and `0x_` match PyYAML's int pattern and then fail in int('')
    for (const char* bad : { "0b_", "0x_", "0x__" })
    {
        const auto result = yamlValue(bad);
        EXPECT_EQ(result.code, 2) << bad;
        EXPECT_NE(result.err.find("line 1, column 4"), std::string::npos) << result.err;
    }

    // A wide mapping is built in linear time (it took about 20 s at 50 000 keys): four times the keys must not take
    // sixteen times as long. Measured as a ratio, since the absolute time depends on the runner
    {
        const auto timeRender = [&](int keys) {
            std::string wide;
            for (int i = 0; i < keys; ++i)
            {
                wide += "k" + std::to_string(i) + ": " + std::to_string(i) + "\n";
            }
            const auto tpl = Write("w.j2", "{{ k" + std::to_string(keys - 1) + " + k0 }}");
            const auto data = Write("w.yaml", wide);
            const auto start = std::chrono::steady_clock::now();
            const auto result = RunCli({ "render", tpl, "--data", data });
            EXPECT_EQ(result.out, std::to_string(keys - 1)) << result.err;
            return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        };
        const double small = std::max(timeRender(4000), 0.001);
        EXPECT_LT(timeRender(16000) / small, 10.0);
    }

    // Past yaml-cpp's own nesting limit the message names the depth
    {
        const auto result = RunCli({ "render", probe, "--data", Write("deep.yaml", "a: " + std::string(5000, '[') + std::string(5000, ']') + "\n") });
        EXPECT_EQ(result.code, 2);
        EXPECT_NE(result.err.find("deeper"), std::string::npos) << result.err;
    }

    // YAML on standard input and under another name, by --data-format; JSON stays the default of both
    EXPECT_EQ(RunCli({ "render", probe, "--data", "-", "--data-format", "yaml" }, "v: yes\n").out, "true");
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("v.txt", "v: [1, on]\n"), "--data-format", "yaml" }).out, "[1, true]");
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("v.yaml", "{\"v\": 3}\n"), "--data-format", "json" }).out, "3");
    EXPECT_EQ(RunCli({ "render", probe, "--data", "-" }, "{\"v\": 4}").out, "4");
    EXPECT_EQ(RunCli({ "render", probe, "--data", "-" }, "v: 4\n").code, 2);
    EXPECT_EQ(RunCli({ "render", probe, "--data", "-", "--data-format", "toml" }, "").code, 2);
    EXPECT_EQ(RunCli({ "check", Write("c2.j2", "{{ v }}"), "--data", "-", "--data-format", "yaml", "--strict" }, "v: 1\n").code, 0);

    // Deliberate limits (docs/cli.md): yaml-cpp's parser is more lenient than PyYAML's, which stops with an error here.
    // The cases pin what the tool does with them, so a change of parser shows
    EXPECT_EQ(yamlValue("! 42").out, "\"42\"");
    EXPECT_EQ(yamlValue("[,]").out, "[null]");
    EXPECT_EQ(yamlValue("!!map [1]").out, "[1]");
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("tab.yaml", "v:\t1\n") }).out, "1");
    {
        // yaml-cpp 0.9.0 reads the trailing empty document and ignores it; 0.8.0 (the system package of external mode) stops
        // with an error. Either way it is a clean result, not a crash
        const auto result = RunCli({ "render", probe, "--data", Write("trail.yaml", "v: 1\n---\n") });
        EXPECT_TRUE((result.code == 0 && result.out == "1") || result.code == 2) << result.code << result.out << result.err;
    }
    EXPECT_EQ(RunCli({ "render", probe, "--data", Write("redef.yaml", "a: &x 1\nb: &x 2\nv: *x\n") }).out, "2");
}

TEST_F(CliTest, CheckUnknownFilterAndTestInCondition)
{
    // Python Jinja2 and Jinja2C++ load these and fail only when the condition runs (docs/tasks/0683)
    const char* const templates[] = {
        "{% if q|nosuch %}a{% endif %}",
        "{% if q is nosuch %}a{% endif %}",
        "{% if 0 %}{% elif q is not nosuch %}a{% endif %}",
        "{{ 1 if q is nosuch else 2 }}",
        "{{ 1 if q|nosuch(2, 'x') else 2 }}",
        "{% if q|length.nosuch %}a{% endif %}",
    };
    for (const char* text : templates)
    {
        const auto path = Write("c.j2", text);
        auto result = RunCli({ "check", path, "--var", "q", "--format", "json" });
        EXPECT_EQ(result.code, 0) << text << result.out; // a warning
        const auto report = nlohmann::json::parse(result.out);
        ASSERT_EQ(report["files"][0]["findings"].size(), 1u) << text << result.out;
        const auto& finding = report["files"][0]["findings"][0];
        EXPECT_EQ(finding["kind"], "unknown_filter_or_test");
        EXPECT_EQ(finding["severity"], "warning");
        EXPECT_NE(std::string(finding["name"]).find("nosuch"), std::string::npos);
        EXPECT_EQ(finding["line"], 1);
        EXPECT_GT(finding["column"].get<unsigned>(), 1u);
        EXPECT_EQ(RunCli({ "check", path, "--var", "q", "--strict" }).code, 1) << text;
    }

    // Known names, names in strings, comments and raw blocks, and attributes called `is` are not findings,
    // and neither is a test with arguments
    // A dotted test name is one name
    EXPECT_EQ(RunCli({ "check", Write("dot.j2", "{% if q is defined.nosuch %}a{% endif %}"), "--var", "q", "--strict" }).code, 1);

    // The attribute `is`, with white space before the name
    EXPECT_EQ(RunCli({ "check", Write("attr.j2", "{{ q. is if c else 0 }}"), "--var", "q", "--var", "c", "--strict" }).code, 0);

    const auto clean = Write("ok.j2", "{% if q|length is divisibleby 2 and q is not none %}{{ 'a|nosuch is nosuch' }}{% endif %}"
                                      "{# {{ q|nosuch }} #}{% raw %}{{ q|nosuch }}{% endraw %}{{ q.is }}{{ {'a': 1}|tojson }}");
    auto result = RunCli({ "check", clean, "--var", "q" });
    EXPECT_EQ(result.code, 0) << result.out;
    EXPECT_EQ(result.out, "");

    // The line and column are those of the name; one finding for each use
    const auto lines = Write("l.j2", "x\n  {% if a|nosuch %}{% endif %}\n{% if b|nosuch %}{% endif %}");
    result = RunCli({ "check", lines, "--var", "a", "--var", "b" });
    EXPECT_NE(result.out.find("l.j2:2:11: warning"), std::string::npos) << result.out;
    EXPECT_NE(result.out.find("l.j2:3:9: warning"), std::string::npos) << result.out;

    // A test's line is that of its `is`, as Jinja2 reports it, even when the name is on the next line (0692)
    const auto split = Write("s.j2", "x\n{% if a is\n  nosuch %}{% endif %}");
    result = RunCli({ "check", split, "--var", "a" });
    EXPECT_NE(result.out.find("s.j2:2:9: warning"), std::string::npos) << result.out;
}

TEST_F(CliTest, CheckUndeclaredVariablesAndIncludes)
{
    const auto tpl = Write("u.j2", "{{ a }}{{ b.c }}{% set d = 1 %}{{ d }}{% include 'gone.j2' %}{% include 'here.j2' %}");
    Write("here.j2", "");
    auto result = RunCli({ "check", tpl, "--format", "json" });
    EXPECT_EQ(result.code, 0) << result.out; // warnings only
    auto report = nlohmann::json::parse(result.out);
    std::set<std::string> kinds;
    std::set<std::string> names;
    for (const auto& finding : report["files"][0]["findings"])
    {
        EXPECT_EQ(finding["severity"], "warning");
        kinds.insert(finding["kind"]);
        names.insert(finding["name"]);
    }
    EXPECT_EQ(kinds, (std::set<std::string>{ "undeclared_variable", "missing_template" }));
    EXPECT_EQ(names, (std::set<std::string>{ "a", "b", "gone.j2" }));

    // Declared by --var and by the keys of --data
    result = RunCli({ "check", tpl, "--var", "a", "--data", Write("d.json", R"({"b": {"c": 1}})") });
    EXPECT_EQ(result.out.find("undeclared"), std::string::npos) << result.out;

    // --strict makes undeclared variables errors
    EXPECT_EQ(RunCli({ "check", tpl, "--strict" }).code, 1);
    EXPECT_EQ(RunCli({ "check", tpl, "--strict", "--var", "a", "--var", "b" }).code, 0);
}

TEST_F(CliTest, CheckStdin)
{
    auto result = RunCli({ "check", "-", "--var", "x" }, "{{ x }}");
    EXPECT_EQ(result.code, 0) << result.out;
    result = RunCli({ "check", "-" }, "{% if %}");
    EXPECT_EQ(result.code, 1);
    EXPECT_NE(result.out.find("<stdin>"), std::string::npos);

    EXPECT_EQ(RunCli({ "check", "-", "--data", "-" }, "{}").code, 2);
    EXPECT_EQ(RunCli({ "check", "-", "-" }, "x").code, 2);
}

#if JINJA2CPP_HAS_CHAT_TEMPLATES
TEST_F(CliTest, CheckChat)
{
    const auto chat = Write("c.j2", "{% for m in messages %}{{ m.content }}{% generation %}{{ eos_token }}{% endgeneration %}{% endfor %}{{ raise_exception('x') }}");
    EXPECT_EQ(RunCli({ "check", chat }).code, 1); // `generation` is a tag of the chat preset only
    auto result = RunCli({ "check", chat, "--chat" });
    EXPECT_EQ(result.code, 0) << result.out;
    EXPECT_EQ(result.out, "");
}
#endif

// The parity corpus through the tool: for the cases a template, a context and Python's output describe, the file
// loader's render of the tool is the output Python Jinja2 gives, or it fails where Python does
TEST_F(CliTest, ParityCasesMatchPython)
{
    const fs::path parityDir = JINJA2CPP_PARITY_DIR;
    std::size_t run = 0;
    for (const std::string area : { "filters", "literals", "globals", "operators", "statements" })
    {
        std::ifstream expectedFile(parityDir / "expected" / (area + ".json"));
        ASSERT_TRUE(expectedFile) << area;
        const auto expected = nlohmann::ordered_json::parse(expectedFile);

        std::set<std::string> diverging;
        std::ifstream listFile(parityDir / "divergences" / (area + ".txt"));
        for (std::string line; std::getline(listFile, line);)
        {
            if (line.empty() || line[0] == '#')
            {
                continue;
            }
            std::istringstream words(line);
            std::string id;
            words >> id;
            diverging.insert(id);
        }

        for (const auto& c : expected["cases"])
        {
            const std::string id = c["id"];
            if (diverging.count(id) != 0 || !c["env"].empty() || !c["templates"].empty() || !(c.contains("output") || c.contains("error")))
            {
                continue;
            }
            const auto tpl = Write("case.j2", c["template"].get<std::string>());
            const auto data = Write("case.json", c["context"].dump());
            const auto result = RunCli({ "render", tpl, "--data", data });
            if (c.contains("output"))
            {
                EXPECT_EQ(result.code, 0) << id << ": " << result.err;
                EXPECT_EQ(result.out, c["output"].get<std::string>()) << id;
            }
            else
            {
                EXPECT_EQ(result.code, 1) << id << " renders where Python fails: " << result.out;
            }
            ++run;
        }
    }
    EXPECT_GT(run, 500u);
}
