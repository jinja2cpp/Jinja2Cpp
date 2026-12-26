// inja in the footprint table (docs/tasks/0615)
#include <inja/inja.hpp>

#include <cstdio>
#include <string>

int main()
{
    inja::json data;
    data["name"] = "World";
    const std::string out = inja::render("Hello {{ name }}!", data);
    std::puts(out.c_str());
    return out == "Hello World!" ? 0 : 1;
}
