// Example, not library code (docs/tasks/0620): renders a model folder's chat template from the command line.
//
//     render_chat <model dir> <messages.json> [tools.json]
//
// It prints the prompt, then one line for each generation span. Exit status 1: bad input or template.
#include "chat_runtime.h"
#include "tokenizer_config_loader.h"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv)
{
    llm_example::ReportCrashesOnStderr();
    if (argc < 3 || argc > 4)
    {
        std::cerr << "usage: render_chat <model dir> <messages.json> [tools.json]\n";
        return 1;
    }
    try
    {
        // Progress on stderr: a hang in CI shows where it is
        std::cerr << "render_chat: reading config\n";
        const std::filesystem::path dir = argv[1];
        const auto config = llm_example::ReadTokenizerConfig(dir / "tokenizer_config.json");
        llm_example::ChatRequest request;
        request.messages = llm_example::ParseJson(llm_example::ReadFile(argv[2]), "messages");
        if (argc == 4)
        {
            request.tools = llm_example::ParseJson(llm_example::ReadFile(argv[3]), "tools");
        }
        std::cerr << "render_chat: loading template\n";
        llm_example::ChatTemplate tmpl(config.SelectTemplate(argc == 4), config.specials);
        std::cerr << "render_chat: rendering\n";
        const auto result = tmpl.Apply(request);
        std::cout << result.prompt;
        for (const auto& span : result.generation)
        {
            std::cout << "[generation " << span.start << "," << span.end << ")\n";
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "render_chat: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
