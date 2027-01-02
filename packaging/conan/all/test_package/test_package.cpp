// test_package of the ConanCenter recipe, the same program as packaging/consumer: a program built against the
// installed package renders a template, so the headers, the library and its dependencies all resolve.
#include <jinja2cpp/jinja2cpp.h>

#include <exception>
#include <iostream>

int main()
{
    try
    {
        jinja2::Template tpl;
        if (!tpl.Load("{% for x in items %}{{ x | upper }};{% endfor %} {{ 'a%sb' | format(n) }}"))
        {
            return 1;
        }
        const auto out = tpl.RenderAsString({ { "items", jinja2::ValuesList{ "a", "b" } }, { "n", 42 } });
        if (!out)
        {
            std::cerr << out.error() << "\n";
            return 2;
        }
        std::cout << out.value() << "\n";
        return out.value() == "A;B; a42b" ? 0 : 3;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << "\n";
        return 4;
    }
}
