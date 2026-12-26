// Example, not library code (docs/tasks/0620, docs/llm-runtimes.md): the part every LLM-runtime
// adapter in this directory shares. It turns a chat request (messages, tools, extra template
// variables) into the params of a Hugging Face chat template and renders it in prompt mode, so that
// the text of a message cannot forge a special token, and it hands back where the assistant's own
// text lies (the training mask).
//
// The three adapters (llamacpp_adapter.h, onnx_genai_adapter.h, tokenizer_config_loader.h) only
// translate their runtime's structures to a ChatRequest; none of them includes a runtime's headers,
// so each builds with this library and nlohmann_json alone.
#ifndef JINJA2CPP_EXAMPLES_LLM_CHAT_RUNTIME_H
#define JINJA2CPP_EXAMPLES_LLM_CHAT_RUNTIME_H

#include "../chat_template_specials.h"

#include <jinja2cpp/binding/nlohmann_json.h>
#include <jinja2cpp/chat_template.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/template.h>

#include <nlohmann/json.hpp>

#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef _MSC_VER
#include <crtdbg.h>
#include <cstdlib>
#endif

namespace llm_example
{

// A debug-CRT assertion or abort() of a Windows test program opens a message box and waits for a click the CI
// runner never gives, so the test hangs until its timeout. This prints the report to stderr and exits instead
inline void ReportCrashesOnStderr()
{
#ifdef _MSC_VER
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#ifdef _DEBUG
    // The report macros expand to nothing in a release build
    for (const int kind : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
    {
        _CrtSetReportMode(kind, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(kind, _CRTDBG_FILE_STDERR);
    }
#endif
#endif
}

using Json = nlohmann::ordered_json; // keys keep their order, as Python dicts do

// What a chat template needs besides its own source (the params transformers' apply_chat_template passes)
struct ChatRequest
{
    // OpenAI-style messages: [{"role": ..., "content": ..., "tool_calls": [...]}]. UNTRUSTED text
    Json messages = Json::array();
    // OpenAI-style tools: [{"type": "function", "function": {...}}], or null
    Json tools;
    bool addGenerationPrompt = true;
    // Further template variables (enable_thinking, date_string, ...); the runtime's "chat template kwargs"
    std::map<std::string, Json> extra;
};

struct ChatResult
{
    std::string prompt;
    // Byte ranges of the prompt that {% generation %} blocks cover (empty for a template that has none)
    std::vector<jinja2::GenerationSpan> generation;
};

class ChatError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

// A chat template loaded for one model. Load it once, render it for every request: the render does not
// change it, so one ChatTemplate serves many threads as long as `now` is left empty (or not changed while they render)
class ChatTemplate
{
public:
    // `specials` come from the model's tokenizer_config.json (chat_example::ReadSpecials). Throws ChatError
    // when the template does not load, or when a special token cannot be escaped (it contains a space)
    ChatTemplate(const std::string& source, chat_example::Specials specials)
        : m_specials(std::move(specials))
    {
        try
        {
            jinja2::ChatTemplateOptions options;
            options.now = [this] { return now.value_or(std::chrono::system_clock::now()); };
            options.promptSafeParams = m_specials.names;
            jinja2::ConfigureForChatTemplates(m_env, std::move(options));
            auto& settings = m_env.GetSettings();
            settings.autoescape = true;
            settings.autoescapeMode = jinja2::AutoescapeMode::Prompt;
            settings.promptEscaper = jinja2::PromptEscaper({ m_specials.tokens, {} });
            // A request must not make a template do unbounded work: these are the library's limits for text
            // that is not fully trusted (docs/security.md). Templates from a model repository are code too
            settings.limits = jinja2::UntrustedLimits();
        }
        catch (const std::invalid_argument& e)
        {
            throw ChatError(std::string("special token cannot be escaped: ") + e.what());
        }
        // The Template is made after the environment is configured: it takes the environment's settings when it is made
        m_template = std::make_unique<jinja2::Template>(&m_env);
        auto loaded = m_template->Load(source);
        if (!loaded)
        {
            throw ChatError("chat template does not load: " + loaded.error().ToString());
        }
    }
    ~ChatTemplate() = default;
    ChatTemplate(const ChatTemplate&) = delete;
    ChatTemplate& operator=(const ChatTemplate&) = delete;
    ChatTemplate(ChatTemplate&&) = delete;
    ChatTemplate& operator=(ChatTemplate&&) = delete;

    // A fixed time for strftime_now() (llama.cpp's `now` input); empty: the system clock at each render. Set it
    // only on a ChatTemplate that one thread renders with: it is read by every render
    std::optional<std::chrono::system_clock::time_point> now;

    ChatResult Apply(const ChatRequest& request) const
    {
        // Reflect() lends the JSON documents to the render: they must outlive it, and they do (the request)
        jinja2::ValuesMap params = m_specials.params; // bos_token, eos_token: prompt-safe by name
        params["messages"] = jinja2::Reflect(request.messages);
        // Absent tools are bound as none, as transformers does (`{% if tools is none %}` must see it)
        params["tools"] = jinja2::Reflect(request.tools);
        params["add_generation_prompt"] = request.addGenerationPrompt;
        for (const auto& [name, value] : request.extra)
        {
            params[name] = jinja2::Reflect(value);
        }
        ChatResult result;
        jinja2::RenderOptions options;
        options.generationSpans = &result.generation;
        auto rendered = m_template->RenderTo(result.prompt, params, options);
        if (!rendered)
        {
            // The template raised (raise_exception), or a limit was hit: the message says which
            throw ChatError("chat template failed: " + rendered.error().ToString());
        }
        return result;
    }

private:
    chat_example::Specials m_specials;
    jinja2::TemplateEnv m_env;
    std::unique_ptr<jinja2::Template> m_template;
};

// Parses a JSON text a runtime hands over as a string, or throws ChatError
inline Json ParseJson(const std::string& text, const char* what)
{
    try
    {
        return Json::parse(text);
    }
    catch (const Json::exception& e)
    {
        throw ChatError(std::string(what) + " is not valid JSON: " + e.what());
    }
}

} // namespace llm_example

#endif // JINJA2CPP_EXAMPLES_LLM_CHAT_RUNTIME_H
