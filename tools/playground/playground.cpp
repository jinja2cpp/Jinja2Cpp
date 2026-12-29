// The browser playground's entry point (docs/tasks/0244): one function that takes a request as
// JSON text and returns the outcome as JSON text, so that the JavaScript side holds no C++ types.
// Built to WebAssembly by CMakeLists.txt next to this file; the website (jinja2cpp.github.io,
// playground/) is the page around it. It uses the public API only.
//
// Request:  {"template": text, "context": {...}, "templates": {name: text},
//            "options": {"autoescape": bool, "trimBlocks": bool, "lstripBlocks": bool,
//                        "strictUndefined": bool}}
// Response: {"ok": true, "output": text} or {"ok": false, "error": text}
// Every member but "template" may be left out.

#include "exact_json.h"

#include <jinja2cpp/binding/nlohmann_json.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/json_adapter.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <nlohmann/json.hpp>

#include <exception>
#include <memory>
#include <new>
#include <string>
#include <utility>

namespace
{

using Json = jinja2::tools::ExactJson;

// The name of the request's "template" among the templates, as Python's Template() has none
constexpr const char* kMainName = "<template>";

std::string Respond(bool ok, const std::string& text)
{
    Json response;
    response["ok"] = ok;
    response[ok ? "output" : "error"] = text;
    // A render can cut a UTF-8 character apart (byte-wise slicing of a narrow string), which must
    // not stop the reply
    return response.dump(-1, ' ', false, Json::error_handler_t::replace);
}

// Bounds that keep a runaway template from taking the browser tab down with it. The page also
// stops the worker the module runs in after a few seconds
jinja2::Settings MakeSettings(const Json& options)
{
    jinja2::Settings settings;
    settings.autoescape = options.value("autoescape", false);
    settings.trimBlocks = options.value("trimBlocks", false);
    settings.lstripBlocks = options.value("lstripBlocks", false);
    if (options.value("strictUndefined", false))
    {
        settings.undefinedPolicy = jinja2::UndefinedPolicy::Strict;
    }
    settings.limits.maxOutputSize = 1U << 20U;
    settings.limits.maxRenderMemory = 64U << 20U;
    return settings;
}

std::string Render(const std::string& requestText)
{
    Json request;
    std::string reason;
    if (!jinja2::tools::ParseExactJson(requestText, request, reason))
    {
        return Respond(false, reason);
    }

    auto files = std::make_shared<jinja2::MemoryFileSystem>();
    if (const auto it = request.find("templates"); it != request.end())
    {
        for (const auto& [name, source] : it->items())
        {
            files->AddFile(name, source.get<std::string>());
        }
    }
    files->AddFile(kMainName, request.at("template").get<std::string>());

    jinja2::ValuesMap params;
    if (const auto it = request.find("context"); it != request.end())
    {
        if (!it->is_object())
        {
            return Respond(false, R"(The context must be a JSON object, such as {"name": "World"})");
        }
        for (const auto& [key, member] : it->items())
        {
            auto value = jinja2::ToValue(member);
            if (!value)
            {
                return Respond(false, value.error().ToString());
            }
            params[key] = std::move(*value);
        }
    }

    jinja2::TemplateEnv env;
    env.SetSettings(MakeSettings(request.value("options", Json::object())));
    env.AddFilesystemHandler(std::string(), files);

    auto tpl = env.LoadTemplate(kMainName);
    if (!tpl)
    {
        return Respond(false, tpl.error().ToString());
    }
    auto rendered = tpl->RenderAsString(params);
    if (!rendered)
    {
        return Respond(false, rendered.error().ToString());
    }
    return Respond(true, *rendered);
}

} // namespace

// The reply lives until the next call: JavaScript copies it out right away, and the module runs on
// one thread
// NOLINTNEXTLINE(readability-identifier-naming): a C symbol, named as the C API names its own
extern "C" const char* jinja2cpp_playground_render(const char* request)
{
    static std::string reply;
    try
    {
        reply = Render(request);
    }
    catch (const std::bad_alloc&)
    {
        return R"({"ok":false,"error":"Out of memory"})";
    }
    catch (const std::exception& e)
    {
        reply = Respond(false, e.what());
    }
    return reply.c_str();
}
