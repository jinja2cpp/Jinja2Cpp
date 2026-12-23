#ifndef JINJA2CPP_SRC_C_API_CALLABLES_H
#define JINJA2CPP_SRC_C_API_CALLABLES_H

#include "../json_reader.h"

#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/value.h>

#include <cstdint>
#include <memory>
#include <string>

// What a j2_function_fn answers with: the last j2_result_set_json or j2_result_set_string, None when there was none
struct j2_result // NOLINT(readability-identifier-naming): the name the C header declares
{
    enum class Kind : unsigned char
    {
        None,
        Json,
        String,
        SafeString
    };

    std::string text;
    std::string error;
    Kind kind = Kind::None;
    bool outOfMemory = false;
};

namespace jinja2
{
inline namespace v2
{
namespace capi
{
// What the callbacks of an environment read of its settings. j2_env_configure_json updates it
struct CallLimits
{
    std::uint64_t maxSequenceSize = 0;
};

// How the JSON of a host is read: its data, its globals and what its callbacks return
JsonReadLimits DataLimits(std::uint64_t maxSequenceSize);

// The host's callback as a function, filter or test of the engine: any arguments, passed as JSON. `data` outlives it
UserCallable MakeCallable(j2_function_fn function, void* data, std::shared_ptr<const CallLimits> limits);
} // namespace capi
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_C_API_CALLABLES_H
