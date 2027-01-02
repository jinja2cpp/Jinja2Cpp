// The quick start's example in README.md, verbatim (docs/tasks/0227; scripts/check_readme_snippets.py).
#include <jinja2cpp/template.h>

#include <iostream>

int main()
{
    jinja2::Template tpl;
    auto loaded = tpl.Load(R"(
enum class {{ name }} {
{%- for item in items %}
    {{ item | upper }} = {{ loop.index0 }},
{%- endfor %}
};
)");
    if (!loaded)
    {
        std::cerr << loaded.error() << std::endl;
        return 1;
    }

    auto text = tpl.RenderAsString({
        { "name", "Color" },
        { "items", jinja2::ValuesList{ "red", "green", "blue" } },
    });
    if (!text)
    {
        std::cerr << text.error() << std::endl;
        return 1;
    }
    std::cout << *text << std::endl;
}
