// What the engine drivers share (engine_runner.h)
#include "engine_runner.h"

#include <benchmark/benchmark.h>

namespace engine_bench
{
std::string DropTrailingNewline(std::string source)
{
    if (!source.empty() && source.back() == '\n')
    {
        source.pop_back();
        if (!source.empty() && source.back() == '\r')
        {
            source.pop_back();
        }
    }
    return source;
}

void KeepAlive(const void* object)
{
    benchmark::DoNotOptimize(object);
    benchmark::ClobberMemory();
}
} // namespace engine_bench
