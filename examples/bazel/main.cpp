// A consumer of the jinja2cpp Bazel module (docs/tasks/0245): loads and renders a template, once with a
// value map and once with a context read from JSON, and checks the output.
#include <jinja2cpp/binding/nlohmann_json.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/value.h>
#include <jinja2cpp/version.h>

#include <nlohmann/json.hpp>

#include <iostream>
#include <string>

int main()
{
    jinja2::Template tpl;
    if (!tpl.Load("Hello, {{ name | upper }}! {% for i in range(3) %}{{ i }}{% endfor %}"))
    {
        std::cerr << "load failed\n";
        return 1;
    }

    const auto text = tpl.RenderAsString(jinja2::ValuesMap{ { "name", "bazel" } });
    if (!text || *text != "Hello, BAZEL! 012")
    {
        std::cerr << "unexpected output\n";
        return 1;
    }

    const auto context = nlohmann::json::parse(R"({"name": "json"})");
    const auto viaJson = tpl.RenderAsString(jinja2::ValuesMap{ { "name", jinja2::Reflect(context["name"]) } });
    if (!viaJson || *viaJson != "Hello, JSON! 012")
    {
        std::cerr << "unexpected output from the JSON context\n";
        return 1;
    }

    std::cout << "jinja2cpp " << JINJA2CPP_VERSION_STRING << ": " << *text << '\n';
    return 0;
}
