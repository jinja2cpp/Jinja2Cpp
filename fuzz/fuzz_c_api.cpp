// libFuzzer entry point; the work is in c_api_target.cpp (see fuzz/README.md).
#include "fuzz_common.h"
#include "template_mutator.h"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    jinja2_fuzz::FuzzCApi(data, size);
    return 0;
}

// Structure-aware mutation (docs/tasks/0095). The parts after the template are text to it, mutated byte by byte
JINJA2CPP_FUZZ_TEMPLATE_MUTATOR(jinja2_fuzz::CApiPrefix)
