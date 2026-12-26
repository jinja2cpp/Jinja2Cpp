// Example, not library code (docs/tasks/0620): the plain loader every runtime that reads a Hugging Face
// model folder needs. It reads tokenizer_config.json (and chat_template.jinja next to it, which newer
// repositories use instead of the "chat_template" key) and finds the model's special tokens.
#ifndef JINJA2CPP_EXAMPLES_LLM_TOKENIZER_CONFIG_LOADER_H
#define JINJA2CPP_EXAMPLES_LLM_TOKENIZER_CONFIG_LOADER_H

#include "chat_runtime.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace llm_example
{

struct TokenizerConfig
{
    // "chat_template" is a string, or a list of {"name": ..., "template": ...} (transformers: named templates)
    std::string defaultTemplate;
    std::string toolUseTemplate; // the "tool_use" named template, if any
    chat_example::Specials specials;

    // The template transformers uses for a request: "tool_use" when tools are given and the model has it
    const std::string& SelectTemplate(bool hasTools) const
    {
        return hasTools && !toolUseTemplate.empty() ? toolUseTemplate : defaultTemplate;
    }
};

inline std::string ReadFile(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        throw ChatError("cannot read " + path.string());
    }
    return { std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
}

// Throws ChatError when the file is missing, is not JSON, or no chat template is found
inline TokenizerConfig ReadTokenizerConfig(const std::filesystem::path& configPath)
{
    nlohmann::json config;
    try
    {
        config = nlohmann::json::parse(ReadFile(configPath));
    }
    catch (const nlohmann::json::exception& e)
    {
        throw ChatError("tokenizer_config.json is not valid JSON: " + std::string(e.what()));
    }
    TokenizerConfig result;
    result.specials = chat_example::ReadSpecials(config);
    // As transformers (and scripts/hub_sweep.py) load it: chat_template.jinja beside the config wins over the
    // legacy "chat_template" key of the config
    const auto sidecar = configPath.parent_path() / "chat_template.jinja";
    const auto found = config.is_object() ? config.find("chat_template") : config.end();
    if (std::filesystem::exists(sidecar))
    {
        result.defaultTemplate = ReadFile(sidecar);
        // The named templates beside it: additional_chat_templates/tool_use.jinja
        if (const auto toolUse = configPath.parent_path() / "additional_chat_templates" / "tool_use.jinja";
            std::filesystem::exists(toolUse))
        {
            result.toolUseTemplate = ReadFile(toolUse);
        }
    }
    else if (found != config.end() && found->is_string())
    {
        result.defaultTemplate = found->get<std::string>();
    }
    else if (found != config.end() && found->is_array())
    {
        // Named templates: "default" is the default and "tool_use" the one for requests with tools; other names
        // are not used unless the host selects them itself
        for (const auto& entry : *found)
        {
            const auto name = entry.find("name");
            const auto text = entry.find("template");
            if (name == entry.end() || text == entry.end() || !name->is_string() || !text->is_string())
            {
                continue;
            }
            if (name->get<std::string>() == "default")
            {
                result.defaultTemplate = text->get<std::string>();
            }
            else if (name->get<std::string>() == "tool_use")
            {
                result.toolUseTemplate = text->get<std::string>();
            }
        }
    }
    if (result.defaultTemplate.empty())
    {
        throw ChatError("no chat template in " + configPath.string());
    }
    return result;
}

} // namespace llm_example

#endif // JINJA2CPP_EXAMPLES_LLM_TOKENIZER_CONFIG_LOADER_H
