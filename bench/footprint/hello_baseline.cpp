// The empty program of the footprint table (docs/tasks/0615): the same output and exit code as the
// engine programs, no engine. Their stripped size minus this one is what the engine adds.
#include <cstdio>
#include <cstring>

int main()
{
    const char* out = "Hello World!";
    std::puts(out);
    return std::strcmp(out, "Hello World!") == 0 ? 0 : 1;
}
