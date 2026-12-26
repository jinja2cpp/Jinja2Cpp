// llama.cpp's common/jinja in the footprint table (docs/tasks/0615)
#include "jinja/lexer.h"
#include "jinja/parser.h"
#include "jinja/runtime.h"
#include "jinja/value.h"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <string>

int main()
{
    const std::string source = "Hello {{ name }}!";
    jinja::lexer lexer;
    auto tokens = lexer.tokenize(source);
    const jinja::program program = jinja::parse_from_tokens(tokens);
    jinja::context globals(source);
    jinja::global_from_json(globals, nlohmann::ordered_json{{"name", "World"}}, true);
    jinja::context ctx(globals);
    jinja::runtime runtime(ctx);
    const jinja::value result = runtime.execute(program);
    const std::string out = runtime.gather_string_parts(result)->as_string().str();
    std::puts(out.c_str());
    return out == "Hello World!" ? 0 : 1;
}
