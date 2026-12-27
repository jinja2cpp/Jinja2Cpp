// Example, not library code (docs/tasks/0620): the inputs of llama.cpp's chat templates
// (common/chat.h, common_chat_templates_inputs and the structs it holds) rendered with Jinja2C++.
//
// The structs below repeat the fields of llama.cpp's own at release b7756, so the code compiles without
// llama.cpp. Inside llama.cpp you would delete them and write the same conversion over its types: the
// field names are the same, and the mapping to the OpenAI-style JSON a chat template reads is the one
// llama.cpp's common_chat_msgs_to_json_oaicompat makes (tool-call arguments are parsed to an object,
// which is what transformers passes and what most templates expect).
//
// Not covered, because they are not template work: grammars, tool_choice, parallel_tool_calls and
// reasoning_format (llama.cpp's own parsers of the model's reply), and add_bos / add_eos (llama.cpp
// strips or adds the BOS token around the rendered prompt; the template prints bos_token itself).
#ifndef JINJA2CPP_EXAMPLES_LLM_LLAMACPP_ADAPTER_H
#define JINJA2CPP_EXAMPLES_LLM_LLAMACPP_ADAPTER_H

#include "chat_runtime.h"

#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace llm_example::llamacpp
{

struct ChatMsgContentPart
{
    std::string type; // "text"
    std::string text;
};
struct ChatToolCall
{
    std::string name;
    std::string arguments; // a JSON text
    std::string id;
};
struct ChatMsg
{
    std::string role;
    std::string content;
    std::vector<ChatMsgContentPart> contentParts;
    std::vector<ChatToolCall> toolCalls;
    std::string reasoningContent;
    std::string toolName;
    std::string toolCallId;
};
struct ChatTool
{
    std::string name;
    std::string description;
    std::string parameters; // a JSON schema text
};
struct TemplatesInputs
{
    std::vector<ChatMsg> messages;
    bool addGenerationPrompt = true;
    std::vector<ChatTool> tools;
    bool enableThinking = true;
    // llama.cpp's field defaults to the time of the call; here empty means the same, read at the render
    std::optional<std::chrono::system_clock::time_point> now;
    std::map<std::string, std::string> chatTemplateKwargs; // values are JSON texts or plain strings
};

namespace detail
{
// A JSON text becomes a value; text that is not JSON stays a string (llama.cpp does the same for kwargs)
inline Json ParseOrKeep(const std::string& text)
{
    auto parsed = Json::parse(text, nullptr, /*allow_exceptions=*/false);
    return parsed.is_discarded() ? Json(text) : parsed;
}

inline Json ToJson(const ChatMsg& msg)
{
    Json out = { { "role", msg.role } };
    if (!msg.contentParts.empty())
    {
        Json parts = Json::array();
        for (const auto& part : msg.contentParts)
        {
            parts.push_back({ { "type", part.type }, { "text", part.text } });
        }
        out["content"] = std::move(parts);
    }
    else
    {
        out["content"] = msg.content;
    }
    if (!msg.toolCalls.empty())
    {
        Json calls = Json::array();
        for (const auto& call : msg.toolCalls)
        {
            Json function = { { "name", call.name }, { "arguments", ParseOrKeep(call.arguments) } };
            Json entry = { { "type", "function" }, { "function", std::move(function) } };
            if (!call.id.empty())
            {
                entry["id"] = call.id;
            }
            calls.push_back(std::move(entry));
        }
        out["tool_calls"] = std::move(calls);
    }
    if (!msg.reasoningContent.empty())
    {
        out["reasoning_content"] = msg.reasoningContent;
    }
    if (!msg.toolName.empty())
    {
        out["name"] = msg.toolName;
    }
    if (!msg.toolCallId.empty())
    {
        out["tool_call_id"] = msg.toolCallId;
    }
    return out;
}
} // namespace detail

// common_chat_templates_apply for a template that is jinja: the prompt (llama.cpp's common_chat_params::prompt)
// and the spans of {% generation %} blocks. Throws ChatError
inline ChatResult Apply(ChatTemplate& tmpl, const TemplatesInputs& inputs)
{
    ChatRequest request;
    for (const auto& msg : inputs.messages)
    {
        request.messages.push_back(detail::ToJson(msg));
    }
    if (!inputs.tools.empty())
    {
        request.tools = Json::array();
        for (const auto& tool : inputs.tools)
        {
            Json function = { { "name", tool.name }, { "description", tool.description }, { "parameters", detail::ParseOrKeep(tool.parameters) } };
            request.tools.push_back({ { "type", "function" }, { "function", std::move(function) } });
        }
    }
    request.addGenerationPrompt = inputs.addGenerationPrompt;
    request.extra["enable_thinking"] = inputs.enableThinking;
    for (const auto& [name, value] : inputs.chatTemplateKwargs)
    {
        request.extra[name] = detail::ParseOrKeep(value);
    }
    // Every call sets it, the empty state included: a fixed time of an earlier request must not stay
    tmpl.now = inputs.now; // a fixed time: render with a ChatTemplate that one thread uses
    return tmpl.Apply(request);
}

} // namespace llm_example::llamacpp

#endif // JINJA2CPP_EXAMPLES_LLM_LLAMACPP_ADAPTER_H
