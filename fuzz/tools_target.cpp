// The readers of the `jinja2cpp` command-line tool (docs/tasks/0744): the YAML and JSON of `render --data` and the scan of
// `check` for filter and test names. Input: any text, given to each.
//
// Besides crashes it aborts when the tool's JSON reader, which keeps big integers, takes a text nlohmann::json does not
// or the other way round, or when a scanned name does not stand where the scan says.
#include "fuzz_common.h"

#include "exact_json.h"
#include "lint.h"
#include "yaml.h"

#include <jinja2cpp/json_adapter.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2_fuzz
{
namespace
{
void Expect(bool holds, const char* promise)
{
    if (!holds)
    {
        std::fprintf(stderr, "jinja2cpp fuzz: the command-line tool broke a promise: %s\n", promise);
        std::abort();
    }
}

// Prints a document the way the tool passes it to a template
void RenderDocument(const jinja2::tools::ExactJson& doc)
{
    static const std::string source = "{{ x }}{{ x|tojson }}{{ x|pprint }}";
    jinja2::TemplateEnv env;
    ConfigureUntrustedEnv(env, 0);
    jinja2::Template tpl(&env);
    Expect(tpl.Load(source).has_value(), "a fixed template loads");
    if (auto value = jinja2::ToValue(doc))
    {
        (void)AbortOnContractViolation(tpl.RenderAsString({ { "x", std::move(*value) } }));
    }
}
} // namespace

void FuzzTools(const std::uint8_t* data, std::size_t size)
{
    if (size > MaxInputSize)
    {
        return;
    }
    const std::string text(reinterpret_cast<const char*>(data), size);

    std::string error;
    if (const auto doc = jinja2::cli::ParseYaml(text, error))
    {
        RenderDocument(*doc);
    }
    else
    {
        Expect(!error.empty(), "a rejected YAML document has a reason");
    }

    error.clear();
    jinja2::tools::ExactJson json;
    const bool read = jinja2::tools::ParseExactJson(text, json, error);
    Expect(read == nlohmann::json::accept(text), "the JSON reader takes what nlohmann::json takes");
    Expect(read || !error.empty(), "a rejected JSON document has a reason");
    if (read)
    {
        RenderDocument(json);
    }

    std::vector<std::string_view> lines;
    for (std::size_t pos = 0; pos <= text.size();)
    {
        const auto end = std::min(text.find('\n', pos), text.size());
        lines.push_back(std::string_view(text).substr(pos, end - pos));
        pos = end + 1;
    }
    for (const auto& use : jinja2::cli::ScanFilterAndTestNames(text))
    {
        Expect(!use.name.empty() && use.line >= 1 && use.line <= lines.size() && use.column >= 1, "a scanned name has a place in the text");
    }
}

} // namespace jinja2_fuzz
