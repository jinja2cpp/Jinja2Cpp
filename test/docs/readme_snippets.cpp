// The C++ snippets of README.md after the introduction, verbatim inside functions that check what
// the README says they print (docs/tasks/0227). scripts/check_readme_snippets.py fails when a
// README snippet is not found here: change both together.
#include <jinja2cpp/big_int/boost_cpp_int.h> // needs the Boost.Multiprecision and Boost.Config headers
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>

#include <jinja2cpp/template.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/binding/nlohmann_json.h> // optional: the jinja2cpp::nlohmann_json component

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
int failures = 0;

// Runs a snippet with std::cout captured and compares what it printed
template<typename Snippet>
void Check(const char* name, const std::string& expected, Snippet snippet)
{
    std::ostringstream captured;
    auto* old = std::cout.rdbuf(captured.rdbuf());
    snippet();
    std::cout.rdbuf(old);
    if (captured.str() != expected)
    {
        std::cerr << "FAIL " << name << ":\n  expected: " << expected << "\n  printed:  " << captured.str() << "\n";
        ++failures;
    }
    else
    {
        std::cerr << "PASS " << name << "\n";
    }
}
} // namespace

int main()
{
    // clang-format off: the snippets stay as the README prints them
    // "Getting started", steps 1 to 3
    Check("getting started", "Hello World!!!\n", [] {
jinja2::Template tpl;
auto loaded = tpl.Load("{{ 'Hello World' }}!!!");
if (!loaded) std::cerr << loaded.error();
std::cout << tpl.RenderAsString({}).value() << std::endl;
    });

    // "Passing values to a template"
    Check("passing values", "Ann has 2 tags: a, b. debug=True \n", [] {
jinja2::Template tpl;
auto loaded = tpl.Load("{{ user.name }} has {{ tags|length }} tags: {{ tags|join(', ') }}. "
                       "{% for k, v in config.items() %}{{ k }}={{ v }} {% endfor %}");

std::vector<std::string> tags{"a", "b"};
jinja2::ValuesMap params{
    {"user", jinja2::ValuesMap{{"name", "Ann"}, {"age", 42}}},
    {"tags", jinja2::Reflect(tags)},                     // copies tags; Reflect(std::as_const(tags)) borrows
    {"config", jinja2::Reflect(nlohmann::json{{"debug", true}})},
};
std::cout << tpl.RenderAsString(params).value() << std::endl;
// Ann has 2 tags: a, b. debug=True
    });

    // "Big integers"
    Check("big integers", "1267650600228229401496703205376", [] {
jinja2::TemplateEnv env;
env.SetBigIntBackend(jinja2::BoostCppIntBackend()); // or the library's built-in one, or your own
jinja2::Template tpl(&env);
if (tpl.Load("{{ 2 ** 100 }}"))
    std::cout << tpl.RenderAsString({}).value(); // 1267650600228229401496703205376
    });

    // "Memory and threads"
    Check("memory and threads", "ok", [] {
        jinja2::Template tpl;
        auto loaded = tpl.Load("{{ 'ok' }}");
        jinja2::ValuesMap params;
        std::cout << (loaded ? "" : "load failed");
{
std::string out;
auto appended = tpl.RenderTo(out, params);   // appends to out

std::vector<char> bytes;
jinja2::ContainerSink sink(bytes);           // any container with append() or insert()
auto streamed = tpl.RenderTo(sink, params);  // sink must outlive this call

jinja2::ReleaseThreadCaches();               // e.g. before an idle pool thread parks
        std::cout << (appended && streamed && out == "ok" && std::string(bytes.begin(), bytes.end()) == "ok" ? "ok" : "bad");
}
    });

    // clang-format on
    return failures ? 1 : 0;
}
