// libFuzzer entry point; the work is in data_target.cpp (see fuzz/README.md).
#include "fuzz_common.h"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    jinja2_fuzz::FuzzData(data, size);
    return 0;
}
