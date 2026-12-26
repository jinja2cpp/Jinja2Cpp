// wangzhaode/jinja.cpp in the footprint table (docs/tasks/0615); a C++11 file, like its runner in
// bench/engines
#include <jinja.hpp>

#include <cstdio>
#include <string>

int main()
{
    jinja::Template tmpl("Hello {{ name }}!");
    jinja::json data = jinja::json::parse("{\"name\": \"World\"}");
    const std::string out = tmpl.render(data);
    std::puts(out.c_str());
    return out == "Hello World!" ? 0 : 1;
}
