// The introduction's example in README.md, verbatim (docs/tasks/0227; scripts/check_readme_snippets.py).
#include <jinja2cpp/template.h>

#include <iostream>
#include <string>

int main()
{
    std::string source = R"(
{{ ("Hello", 'world') | join }}!!!
{{ ("Hello", 'world') | join(', ') }}!!!
{{ ("Hello", 'world') | join(d = '; ') }}!!!
{{ ("Hello", 'world') | join(d = '; ') | lower }}!!!
)";

    jinja2::Template tpl;
    if (auto loaded = tpl.Load(source); !loaded)
    {
        std::cerr << loaded.error() << std::endl;
        return 1;
    }
    std::cout << tpl.RenderAsString({}).value();
}
