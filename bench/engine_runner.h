// What the rival-engine drivers share: one case (template, includes, data, settings) and the
// Runner an engine implements for it. Used by engines_bench (timing) and by
// robustness/robustness_driver (crash, hang and memory counts), docs/tasks/0613.
//
// Each engine lives in its own translation unit under bench/engines/, so engines that use the
// same namespace (llama.cpp's `jinja::` and jinja.cpp's) never meet in one compilation unit.
#pragma once

#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>

namespace engine_bench
{
using Json = nlohmann::ordered_json;

struct Case
{
    std::string name;
    std::string source;
    std::string injaSource;                      // main.inja: the same template in inja's dialect, when main.j2 is not
    std::map<std::string, std::string> includes; // the other *.j2 files
    Json data = Json::object();
    Json settings = Json::object();
};

// One engine on one case: Load parses, Render renders what Prepare parsed
class Runner
{
public:
    virtual ~Runner() = default;
    // Empty when the engine can run the case, else why not
    virtual std::string Prepare() = 0;
    virtual void Load() = 0;
    virtual std::string Render() = 0;
};

// Jinja2 drops one trailing newline of a template (keep_trailing_newline=False); inja keeps
// it, so it gets the source as Jinja2 sees it. Done once, outside the timed loop.
std::string DropTrailingNewline(std::string source);

// Makes the compiler treat `object` as used, so a parse whose result is dropped is still done
void KeepAlive(const void* object);

// The engine drivers. A case an engine cannot run is refused by Prepare with the reason.
std::unique_ptr<Runner> MakeInjaRunner(const Case& c);
std::unique_ptr<Runner> MakeMinjaRunner(const Case& c);
std::unique_ptr<Runner> MakeLlamaRunner(const Case& c);    // llama.cpp common/jinja
std::unique_ptr<Runner> MakeJinjaCppRunner(const Case& c); // wangzhaode/jinja.cpp (MNN's copy)
} // namespace engine_bench
