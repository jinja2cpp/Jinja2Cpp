// minja in the footprint table (docs/tasks/0615)
#include <minja/minja.hpp>

#include <cstdio>
#include <string>

int main()
{
    auto tmpl = minja::Parser::parse("Hello {{ name }}!", {});
    nlohmann::ordered_json data = {{"name", "World"}};
    auto ctx = minja::Context::make(minja::Value(data));
    const std::string out = tmpl->render(ctx);
    std::puts(out.c_str());
    return out == "Hello World!" ? 0 : 1;
}
