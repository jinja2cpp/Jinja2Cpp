// Renders a stream of (template, context) inputs with one engine and reports what happened
// to each, for the robustness column of the engine comparison (docs/tasks/0613).
//
// Usage: robustness_driver --engine=<jinja2cpp|inja|minja|llama|jinjacpp> --inputs=<file.jsonl>
//                          [--start=N] [--deadline-ms=5000] [--memory-mb=1024] [--emit]
//
// An input line is {"template_b64": "<base64 of the template bytes>", "context": {...},
// "chat": false}; base64 keeps the fuzz inputs that are not valid UTF-8 byte for byte. For every input the
// driver prints one line to stdout, flushed at once: `<index> <outcome>` where the outcome is
//   accepted   the engine parsed and rendered it
//   rejected   the engine reported an error (any exception or error result)
//   memory     std::bad_alloc
//   hang       one input ran past --deadline-ms (a watchdog thread prints it and exits 0)
// With --emit an accepted line carries a third field, the rendered text in base64, for the
// feature-parity matrix of the comparison report (bench/parity_matrix.py, docs/tasks/0246).
// A crash, a sanitizer report or the sanitizer's RSS cap ends the process without such a line:
// bench/robustness/run.py attributes it to the first input that has none and restarts the
// driver at the next one with --start, so one bad input costs one input and not the run.
//
// Without a sanitizer the driver caps its address space itself (--memory-mb); with ASan the
// cap is ASAN_OPTIONS=hard_rss_limit_mb, which run.py sets, since ASan needs the address space.

#include "engine_runner.h"
#include "json_value.h"

#include <jinja2cpp/chat_template.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <new>
#include <string>
#include <thread>
#include <utility>

#include <sys/resource.h>
#include <unistd.h>

#if defined(__SANITIZE_ADDRESS__)
#define ROBUSTNESS_HAS_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ROBUSTNESS_HAS_ASAN 1
#endif
#endif

namespace
{
using engine_bench::Json;
using engine_bench::ToValue;

std::string DecodeBase64(const std::string& text)
{
    static const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    unsigned buffer = 0;
    int bits = 0;
    for (const char c : text)
    {
        const auto pos = alphabet.find(c);
        if (pos == std::string::npos)
        {
            continue;
        }
        buffer = (buffer << 6) | static_cast<unsigned>(pos);
        bits += 6;
        if (bits >= 8)
        {
            bits -= 8;
            out.push_back(static_cast<char>((buffer >> bits) & 0xFF));
        }
    }
    return out;
}

// Jinja2C++ with its defaults (limits on), and the chat-template preset for chat inputs
bool Jinja2CppAccepts(const std::string& source, const Json& context, bool chat, std::string* output)
{
    jinja2::TemplateEnv env;
    if (chat)
    {
        jinja2::ConfigureForChatTemplates(env);
    }
    jinja2::Template tpl(&env);
    if (!tpl.Load(source, "input"))
    {
        return false;
    }
    jinja2::ValuesMap params;
    if (context.is_object())
    {
        for (const auto& item : context.items())
        {
            params.emplace(item.key(), ToValue(item.value()));
        }
    }
    auto rendered = tpl.RenderAsString(params);
    if (rendered && output)
    {
        *output = *rendered;
    }
    return rendered.has_value();
}

bool OtherEngineAccepts(const std::string& engine, const std::string& source, const Json& context, std::string* output)
{
    engine_bench::Case c;
    c.name = "input";
    c.source = source;
    c.data = context.is_object() ? context : Json::object();
    std::unique_ptr<engine_bench::Runner> runner;
    if (engine == "inja")
    {
        runner = engine_bench::MakeInjaRunner(c);
    }
    else if (engine == "minja")
    {
        runner = engine_bench::MakeMinjaRunner(c);
    }
    else if (engine == "llama")
    {
        runner = engine_bench::MakeLlamaRunner(c);
    }
    else if (engine == "jinjacpp")
    {
        runner = engine_bench::MakeJinjaCppRunner(c);
    }
    else
    {
        std::fprintf(stderr, "unknown engine %s\n", engine.c_str());
        std::exit(2);
    }
    if (!runner->Prepare().empty())
    {
        return false;
    }
    std::string rendered = runner->Render();
    if (output)
    {
        *output = std::move(rendered);
    }
    return true;
}

std::string EncodeBase64(const std::string& bytes)
{
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((bytes.size() + 2) / 3 * 4);
    for (size_t i = 0; i < bytes.size(); i += 3)
    {
        const unsigned b0 = static_cast<unsigned char>(bytes[i]);
        const unsigned b1 = i + 1 < bytes.size() ? static_cast<unsigned char>(bytes[i + 1]) : 0;
        const unsigned b2 = i + 2 < bytes.size() ? static_cast<unsigned char>(bytes[i + 2]) : 0;
        const unsigned triple = (b0 << 16) | (b1 << 8) | b2;
        out.push_back(alphabet[(triple >> 18) & 63]);
        out.push_back(alphabet[(triple >> 12) & 63]);
        out.push_back(i + 1 < bytes.size() ? alphabet[(triple >> 6) & 63] : '=');
        out.push_back(i + 2 < bytes.size() ? alphabet[triple & 63] : '=');
    }
    return out;
}

bool HasFlag(int argc, char** argv, const char* name)
{
    const std::string flag = std::string("--") + name;
    for (int i = 1; i < argc; ++i)
    {
        if (flag == argv[i])
        {
            return true;
        }
    }
    return false;
}

std::string TakeFlag(int argc, char** argv, const char* name, const std::string& defaultValue)
{
    const std::string prefix = std::string("--") + name + "=";
    for (int i = 1; i < argc; ++i)
    {
        if (std::strncmp(argv[i], prefix.c_str(), prefix.size()) == 0)
        {
            return argv[i] + prefix.size();
        }
    }
    return defaultValue;
}

std::atomic<long> g_current{ -1 };
std::atomic<long long> g_startedMs{ 0 };

long long NowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void Watchdog(long long deadlineMs)
{
    for (;;)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        const long current = g_current.load();
        if (current >= 0 && NowMs() - g_startedMs.load() > deadlineMs)
        {
            std::printf("%ld hang\n", current);
            std::fflush(stdout);
            _exit(0);
        }
    }
}
} // namespace

int main(int argc, char** argv)
{
    const std::string engine = TakeFlag(argc, argv, "engine", "");
    const std::string inputs = TakeFlag(argc, argv, "inputs", "");
    const long start = std::atol(TakeFlag(argc, argv, "start", "0").c_str());
    const long long deadlineMs = std::atoll(TakeFlag(argc, argv, "deadline-ms", "5000").c_str());
    const bool emit = HasFlag(argc, argv, "emit");
    const long long memoryMb = std::atoll(TakeFlag(argc, argv, "memory-mb", "1024").c_str());
    if (engine.empty() || inputs.empty())
    {
        std::fprintf(stderr, "usage: robustness_driver --engine=<name> --inputs=<file.jsonl> [--start=N]\n");
        return 2;
    }
#ifndef ROBUSTNESS_HAS_ASAN
    rlimit limit{ static_cast<rlim_t>(memoryMb) << 20, static_cast<rlim_t>(memoryMb) << 20 };
    setrlimit(RLIMIT_AS, &limit);
#else
    (void)memoryMb;
#endif
    std::thread(Watchdog, deadlineMs).detach();

    std::ifstream in(inputs);
    std::string line;
    long index = 0;
    while (std::getline(in, line))
    {
        if (index++ < start)
        {
            continue;
        }
        const long current = index - 1;
        const char* outcome = "accepted";
        std::string output;
        try
        {
            const Json input = Json::parse(line);
            const std::string source = DecodeBase64(input.at("template_b64").get<std::string>());
            const Json context = input.value("context", Json::object());
            g_startedMs = NowMs();
            g_current = current;
            std::string* sink = emit ? &output : nullptr;
            const bool ok = engine == "jinja2cpp" ? Jinja2CppAccepts(source, context, input.value("chat", false), sink)
                                                  : OtherEngineAccepts(engine, source, context, sink);
            outcome = ok ? "accepted" : "rejected";
        }
        catch (const std::bad_alloc&)
        {
            outcome = "memory";
        }
        catch (...)
        {
            outcome = "rejected";
        }
        g_current = -1;
        if (emit && std::strcmp(outcome, "accepted") == 0)
        {
            std::printf("%ld %s %s\n", current, outcome, EncodeBase64(output).c_str());
        }
        else
        {
            std::printf("%ld %s\n", current, outcome);
        }
        std::fflush(stdout);
    }
    return 0;
}
