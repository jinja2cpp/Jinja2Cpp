// Example, not library code (docs/tasks/0620): the contract of ONNX Runtime GenAI's
// OgaTokenizer::ApplyChatTemplate(template_str, messages_json, tools_json, add_generation_prompt)
// (src/ort_genai.h) on Jinja2C++. The runtime hands over JSON as text, so this adapter takes text too.
// A model folder carries tokenizer_config.json, whose chat_template is used when template_str is empty.
#ifndef JINJA2CPP_EXAMPLES_LLM_ONNX_GENAI_ADAPTER_H
#define JINJA2CPP_EXAMPLES_LLM_ONNX_GENAI_ADAPTER_H

#include "tokenizer_config_loader.h"

#include <memory>
#include <string>

namespace llm_example::genai
{

class Tokenizer
{
public:
    // A model folder: its tokenizer_config.json (and chat_template.jinja, if it has one) are read
    explicit Tokenizer(const std::filesystem::path& modelDir)
        : m_config(ReadTokenizerConfig(modelDir / "tokenizer_config.json"))
    {
    }

    // Same arguments and result as OgaTokenizer::ApplyChatTemplate. `templateStr` empty: the model's own
    // template (the "tool_use" one when tools are given and the config has one, as transformers picks it)
    std::string ApplyChatTemplate(const char* templateStr, const char* messagesJson, const char* toolsJson, bool addGenerationPrompt)
    {
        ChatRequest request;
        request.messages = ParseJson(messagesJson, "messages");
        if (!request.messages.is_array())
        {
            throw ChatError("messages is not a JSON array");
        }
        const bool hasTools = toolsJson != nullptr && *toolsJson != '\0';
        if (hasTools)
        {
            request.tools = ParseJson(toolsJson, "tools");
        }
        request.addGenerationPrompt = addGenerationPrompt;

        const std::string source = (templateStr != nullptr && *templateStr != '\0') ? std::string(templateStr)
                                                                                     : m_config.SelectTemplate(hasTools);
        // A template given by the caller is a different template from the cached one: load it for this call
        if (templateStr != nullptr && *templateStr != '\0')
        {
            ChatTemplate once(source, m_config.specials);
            return once.Apply(request).prompt;
        }
        return Cached(source).Apply(request).prompt;
    }

private:
    ChatTemplate& Cached(const std::string& source)
    {
        if (!m_loaded || m_loadedSource != source)
        {
            m_loaded = std::make_unique<ChatTemplate>(source, m_config.specials);
            m_loadedSource = source;
        }
        return *m_loaded;
    }

    TokenizerConfig m_config;
    std::unique_ptr<ChatTemplate> m_loaded;
    std::string m_loadedSource;
};

} // namespace llm_example::genai

#endif // JINJA2CPP_EXAMPLES_LLM_ONNX_GENAI_ADAPTER_H
