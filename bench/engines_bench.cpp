// Other C++ template engines on the bench/cases workloads (docs/tasks/0120, 0613): inja, minja
// (the Jinja subset llama.cpp used for chat templates), llama.cpp's own engine common/jinja
// and wangzhaode/jinja.cpp, built only with -DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON, which
// fetches them. The drivers live in bench/engines/, one translation unit per engine.
//
// The same case directories as jinja2cpp_bench: main.j2, data.json, other *.j2 files as
// includes, settings.json. Each engine gets the template source as is and the data in its
// own native form (inja: nlohmann::json, minja: minja::Value, ...), built once outside
// the timed loop, as jinja2cpp_bench builds a ValuesMap once. A case an engine cannot run
// (a settings.json option it lacks, a parse or render error) is left out; bench/run.py
// also leaves out a case whose output differs from Python Jinja2's, so every number in its
// table is the same work.
//
// Benchmarks: <engine>/Load/<case> (parse main.j2) and <engine>/Render/<case>.
//
// Usage: engines_bench [--cases-dir=<dir>] [--dump-dir=<dir>] [google benchmark flags]
//   --memory-mb=N  cap the address space (default 4096) so an engine that blows up on a case
//               is left out of the table
//   --dump-dir  write <dir>/<engine>/<case>.txt for every case the engine renders (and
//               <case>.err with the reason for one it does not) and exit

#include <benchmark/benchmark.h>
#include "engine_runner.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

#ifndef JINJA2CPP_BENCH_CASES_DIR
#define JINJA2CPP_BENCH_CASES_DIR "bench/cases"
#endif

namespace
{
namespace fs = std::filesystem;
using engine_bench::Case;
using engine_bench::Json;
using engine_bench::Runner;

std::string ReadFile(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

Case LoadCase(const fs::path& dir)
{
    Case result;
    result.name = dir.filename().string();
    result.source = ReadFile(dir / "main.j2");
    if (fs::exists(dir / "main.inja"))
    {
        result.injaSource = ReadFile(dir / "main.inja");
    }
    if (fs::exists(dir / "data.json"))
    {
        result.data = Json::parse(ReadFile(dir / "data.json"));
    }
    if (fs::exists(dir / "settings.json"))
    {
        result.settings = Json::parse(ReadFile(dir / "settings.json"));
    }
    for (const auto& entry : fs::directory_iterator(dir))
    {
        const auto& path = entry.path();
        if (path.extension() == ".j2" && path.filename() != "main.j2")
        {
            result.includes.emplace(path.filename().string(), ReadFile(path));
        }
    }
    return result;
}

struct Engine
{
    const char* name;
    std::function<std::unique_ptr<Runner>(const Case&)> make;
};

const std::vector<Engine>& Engines()
{
    static const std::vector<Engine> engines = {
        { "inja", engine_bench::MakeInjaRunner },
        { "minja", engine_bench::MakeMinjaRunner },
        { "llama", engine_bench::MakeLlamaRunner },
        { "jinjacpp", engine_bench::MakeJinjaCppRunner },
    };
    return engines;
}

// Prepares and renders once; an exception or a refusal becomes the reason it cannot run
std::unique_ptr<Runner> TryPrepare(const Engine& engine, const Case& c, std::string& output, std::string& error)
{
    auto runner = engine.make(c);
    try
    {
        error = runner->Prepare();
        if (error.empty())
        {
            output = runner->Render();
            return runner;
        }
    }
    catch (const std::exception& e)
    {
        error = e.what();
    }
    return nullptr;
}

std::string TakeFlag(int& argc, char** argv, const char* name, std::string defaultValue)
{
    const std::string prefix = std::string("--") + name + "=";
    for (int i = 1; i < argc; ++i)
    {
        if (std::strncmp(argv[i], prefix.c_str(), prefix.size()) != 0)
        {
            continue;
        }
        std::string value = argv[i] + prefix.size();
        std::copy(argv + i + 1, argv + argc, argv + i);
        --argc;
        return value;
    }
    return defaultValue;
}
} // namespace

int main(int argc, char** argv)
{
    const fs::path casesDir = TakeFlag(argc, argv, "cases-dir", JINJA2CPP_BENCH_CASES_DIR);
    const std::string dumpDir = TakeFlag(argc, argv, "dump-dir", "");
#if defined(__unix__)
    // An engine that blows up on a case (jinja.cpp does on mitsuhiko_table) gets bad_alloc and
    // the case is left out as unable to run, instead of the kernel killing the whole run
    const auto memoryMb = static_cast<rlim_t>(std::stoull(TakeFlag(argc, argv, "memory-mb", "4096")));
    const rlimit limit{ memoryMb << 20, memoryMb << 20 };
    setrlimit(RLIMIT_AS, &limit);
#endif

    std::vector<fs::path> dirs;
    for (const auto& entry : fs::directory_iterator(casesDir))
    {
        if (entry.is_directory() && fs::exists(entry.path() / "main.j2"))
        {
            dirs.push_back(entry.path());
        }
    }
    std::sort(dirs.begin(), dirs.end());
    std::vector<Case> cases;
    cases.reserve(dirs.size());
    for (const auto& dir : dirs)
    {
        cases.push_back(LoadCase(dir));
    }

    // Runners live until the benchmarks have run
    std::vector<std::unique_ptr<Runner>> runners;
    for (const auto& engine : Engines())
    {
        for (const auto& c : cases)
        {
            std::string output;
            std::string error;
            auto runner = TryPrepare(engine, c, output, error);
            if (!dumpDir.empty())
            {
                const auto dir = fs::path(dumpDir) / engine.name;
                fs::create_directories(dir);
                std::ofstream(dir / (c.name + (runner ? ".txt" : ".err")), std::ios::binary) << (runner ? output : error);
                continue;
            }
            if (!runner)
            {
                continue;
            }
            Runner* r = runner.get();
            benchmark::RegisterBenchmark(std::string(engine.name) + "/Load/" + c.name, [r](benchmark::State& state) {
                for (auto _ : state)
                {
                    r->Load();
                }
            });
            benchmark::RegisterBenchmark(std::string(engine.name) + "/Render/" + c.name, [r](benchmark::State& state) {
                for (auto _ : state)
                {
                    auto res = r->Render();
                    benchmark::DoNotOptimize(res);
                }
            });
            runners.push_back(std::move(runner));
        }
    }
    if (!dumpDir.empty())
    {
        return 0;
    }

    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv))
    {
        return 1;
    }
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return 0;
}
