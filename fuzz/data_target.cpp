// Hostile data in a template the host wrote (docs/security.md, tier 0; docs/tasks/0744): the input is a JSON document,
// given to the engine the two ways the JSON binding has, a copy (ToValue) and a view of the document (Reflect).
//
// Input: a byte that picks the template, then the document, then optionally a NUL and a template to use instead. Text
// that is not JSON is data too: it is given as one string. Autoescape is on.
//
// Besides crashes it aborts when the copy and the view render differently, when a fixed template puts a `<` of the data
// in its output, or when `tojson` writes JSON that reads back as another document or holds a character that is special in HTML.
#include "fuzz_common.h"
#include "printed_address.h"

#include <jinja2cpp/binding/nlohmann_json.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/json_adapter.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace jinja2_fuzz
{
namespace
{
using Json = nlohmann::ordered_json;

// What a host does with a user's document. No template text has a `<`, and no filter here makes a tag, so one in the
// output comes from the data. A filter that the value's type does not have is an error, a normal outcome, so
// each template is short
constexpr std::string_view Templates[] = {
    "{{ x }}",
    "{{ x|tojson }}",
    "{{ x|tojson(2) }}",
    "{{ x|pprint }}",
    "{% for i in x recursive %}{{ loop.index }}{{ i }}{{ loop(i) if i is iterable and i is not string }}{% endfor %}",
    "{% for k, v in x|dictsort %}{{ k }}={{ v }};{% endfor %}",
    "{% for k, v in x.items() %}{{ k|e }}={{ v|string }};{% endfor %}{{ x.keys()|list }}{{ x.values()|list }}",
    "{{ x|join(', ') }}|{{ x|map('string')|join('-') }}",
    "{{ x|sort }}{{ x|sort(reverse=true)|first }}",
    "{{ x|unique|list }}{{ x|length }}",
    "{{ x|groupby('a') }}",
    "{{ x|map(attribute='a')|list }}{{ x|selectattr('a')|list }}",
    "{{ x|sum }}{{ x|min }}{{ x|max }}",
    "{{ x|string|upper|title|trim }}{{ x|string|truncate(9, true) }}{{ x|string|wordwrap(5) }}",
    "{{ x|striptags }}{{ x|e|striptags }}{{ x|string|center(20) }}{{ x|indent }}",
    "{{ x|replace('a', 'b') }}{{ x|e|replace('l', '') }}{{ x|urlencode }}",
    "{{ {'title': x}|xmlattr }}",
    "{{ '%s %r'|format(x, x) }}{{ '{} {!r:>9}'.format(x, x) }}{{ '%s' % (x,) }}",
    "{{ x ~ x }}{{ x + x }}{{ x * 2 }}",
    "{{ x|int }} {{ x|float }} {{ x|abs }} {{ x|round(2) }} {{ x|filesizeformat }}",
    "{{ x[0] }}{{ x[-1] }}{{ x[1:] }}{{ x[::-1] }}{{ x.a }}{{ x['a']['b'] }}",
    "{{ x == x }}{{ x in x }}{{ x in [x] }}{{ {'k': x}.k == x }}{{ x < x }}",
    "{{ x|batch(2)|list }}{{ x|slice(3)|list }}{{ x|reverse|list }}{{ x|last }}",
    "{% set y = x %}{% do y.append(y|length) %}{% do y.append([y]) %}{{ x }}{{ x|tojson }}",
    "{% set y = x %}{% do y.update({'new': 1}) %}{% do y.pop('a', 0) %}{{ x }}{{ y.a.append(1) }}{{ x }}",
    "{% macro m(a, b=x) %}{{ a }}{{ b }}{{ kwargs }}{% endmacro %}{{ m(x) }}{{ m(1, 2, k=x) }}{{ m(**x) }}{{ m(*x) }}",
    "{% set s %}{{ x }}{% endset %}{{ s }}{{ s|upper }}{{ s ~ x }}{{ s|length }}",
    "{% filter upper %}{{ x }}{% endfilter %}{% call(a) (x) %}{% endcall %}",
    "{{ x.split() }}{{ x.strip('\"') }}{{ x.encode }}{{ x.splitlines() }}{{ x.partition(' ') }}{{ x.casefold() }}",
};

[[noreturn]] void Broken(const char* promise, std::string_view source, std::string_view one, std::string_view two = {})
{
    std::fprintf(stderr, "jinja2cpp fuzz: %s\n  template: %.*s\n  output: %.*s\n  other: %.*s\n", promise, static_cast<int>(source.size()), source.data(),
                 static_cast<int>(one.size()), one.data(), static_cast<int>(two.size()), two.data());
    std::abort();
}

struct Rendered
{
    std::optional<std::string> output;
    jinja2::ErrorCode code = jinja2::ErrorCode::Unspecified;

    [[nodiscard]] bool Limited() const { return !output && (code == jinja2::ErrorCode::ResourceLimitExceeded || code == jinja2::ErrorCode::RecursionLimitExceeded); }
};

Rendered RenderWith(const jinja2::Template& tpl, jinja2::Value value)
{
    auto rendered = tpl.RenderAsString({ { "x", std::move(value) } });
    if (!AbortOnContractViolation(rendered))
    {
        return { std::nullopt, rendered.error().GetCode() };
    }
    return { std::move(*rendered), jinja2::ErrorCode::Unspecified };
}

// The JSON that `tojson` writes is the document, and safe in HTML
void CheckToJson(jinja2::TemplateEnv& env, const Json& doc, const jinja2::Value& value)
{
    static constexpr std::string_view source = "{{ x|tojson }}";
    jinja2::Template tpl(&env);
    if (!tpl.Load(source))
    {
        Broken("a fixed template loads", source, {});
    }
    const auto rendered = RenderWith(tpl, value);
    if (!rendered.output)
    {
        if (!rendered.Limited())
        {
            Broken("every JSON document has JSON text", source, doc.dump());
        }
        return;
    }
    if (rendered.output->find_first_of("<>&'") != std::string::npos)
    {
        Broken("tojson lets a character special in HTML through", source, *rendered.output);
    }
    // Compared as nlohmann::json, which orders keys as tojson does
    const auto again = nlohmann::json::parse(*rendered.output, nullptr, false);
    if (again.is_discarded() || again != nlohmann::json::parse(doc.dump()))
    {
        Broken("tojson writes another document", source, *rendered.output, doc.dump());
    }
}
} // namespace

void FuzzData(const std::uint8_t* data, std::size_t size)
{
    if (size < 1 || size > MaxInputSize)
    {
        return;
    }
    jinja2::UseStableAddressesForTesting(); // the renders are compared
    std::string_view text(reinterpret_cast<const char*>(data) + 1, size - 1);
    std::string_view source = Templates[data[0] % std::size(Templates)];
    bool fixed = true;
    if (const auto end = text.find('\0'); end != std::string_view::npos)
    {
        source = text.substr(end + 1);
        text = text.substr(0, end);
        fixed = false;
    }
    Json doc = Json::parse(text, nullptr, false);
    const bool isJson = !doc.is_discarded();
    if (!isJson)
    {
        doc = std::string(text);
    }

    jinja2::TemplateEnv env;
    ConfigureUntrustedEnv(env, settings_byte::Autoescape);
    env.AddFilter("random", jinja2::MakeCallable([](const jinja2::Value& value) { return value; }, jinja2::ArgInfo{ "value" }));

    auto copy = jinja2::ToValue(doc);
    if (isJson && copy)
    {
        CheckToJson(env, doc, *copy);
        CheckToJson(env, doc, jinja2::Reflect(std::as_const(doc)));
    }

    jinja2::Template tpl(&env);
    if (!AbortOnContractViolation(tpl.Load(source)))
    {
        return;
    }
    const auto viewed = RenderWith(tpl, jinja2::Reflect(std::as_const(doc)));
    if (!copy)
    {
        return; // deeper than ToValue copies
    }
    const auto copied = RenderWith(tpl, *copy);
    const auto owned = RenderWith(tpl, jinja2::Reflect(Json(doc)));
    for (const auto* result : { &viewed, &copied, &owned })
    {
        if (fixed && result->output && result->output->find('<') != std::string::npos)
        {
            Broken("the data's `<` passed autoescape", source, *result->output);
        }
        if (fixed && !result->Limited() && !copied.Limited() && result->output != copied.output)
        {
            Broken("a view of the document renders as its copy does", source, result->output.value_or("(an error)"), copied.output.value_or("(an error)"));
        }
    }
}

} // namespace jinja2_fuzz
