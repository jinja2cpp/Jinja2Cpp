// Jinja2C++ in the footprint table (docs/tasks/0615) and the smoke test of cross-build.yml:
// load one template, render it, check the output.
#include <jinja2cpp/template.h>

#include <cstdio>
#include <cstring>
#include <string>

int main()
{
    jinja2::Template tpl;
    if (auto loaded = tpl.Load("Hello {{ name }}!"); !loaded)
        return 2;
    auto rendered = tpl.RenderAsString({{"name", "World"}});
    if (!rendered)
        return 3;
    const std::string out = rendered.value();
    std::puts(out.c_str());
    return out == "Hello World!" ? 0 : 1;
}
