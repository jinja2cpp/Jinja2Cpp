#include "callables.h"

#include "../internal_value.h"
#include "../json_reader.h"
#include "../recursion_guard.h"
#include "json_writer.h"

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/exception.h>
#include <jinja2cpp/markup.h>
#include <jinja2cpp/value.h>

#include <cstdint>
#include <new>
#include <string>
#include <utility>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
namespace
{
[[noreturn]] void Fail(const std::string& message)
{
    throw Exception(ErrorCode::UserCallableException, message);
}

// The memory of the arrays and objects in `value`, and of what they hold. A value that is none is 0: the engine
// counts it when it takes it
std::uint64_t ContainerBytes(const Value& value)
{
    CheckStack();
    std::uint64_t bytes = 0;
    const auto addItem = [&bytes](const Value& item) {
        if (const auto* text = item.GetIf<std::string>())
        {
            bytes += text->capacity();
        }
        else if (const auto* integer = item.GetIf<BigInt>())
        {
            bytes += sizeof(BigInt) + integer->ToString().size();
        }
        else
        {
            bytes += ContainerBytes(item);
        }
    };
    if (const auto* list = value.GetIf<ValuesList>())
    {
        bytes += std::uint64_t{ list->capacity() } * sizeof(Value);
        for (const Value& item : *list)
        {
            addItem(item);
        }
    }
    else if (const auto* map = value.GetIf<ValuesMap>())
    {
        bytes += std::uint64_t{ map->size() } * sizeof(std::pair<std::string, Value>);
        for (const auto& [key, item] : *map)
        {
            bytes += key.capacity();
            addItem(item);
        }
    }
    return bytes;
}

// Runs in the render that called the function, so the limits are those of its template
Value TakeResult(j2_result& result)
{
    switch (result.kind)
    {
    case j2_result::Kind::None:
        break;
    case j2_result::Kind::Json:
    {
        auto value = ReadJsonValue(result.text, DataLimits(detail::t_renderLimits.maxSequenceSize));
        if (!value)
        {
            Fail("cannot read the JSON of the function's result: " + value.error());
        }
        // The engine does not count a host's containers, but a template decides how many of these it asks for and keeps.
        // They count until the render ends: nothing tells when the last use of one goes
        ChargeRenderMemory(ContainerBytes(*value));
        return std::move(*value);
    }
    case j2_result::Kind::String:
        CheckSequenceSize(result.text.size(), "a string");
        return Value(std::move(result.text));
    case j2_result::Kind::SafeString:
        CheckSequenceSize(result.text.size(), "a string");
        return Value(Markup(std::move(result.text)));
    }
    return Value();
}
} // namespace

JsonReadLimits DataLimits(std::uint64_t maxSequenceSize)
{
    JsonReadLimits limits;
    limits.maxSequenceSize = maxSequenceSize;
    limits.exactIntegers = true;
    return limits;
}

UserCallable MakeCallable(j2_function_fn function, void* data)
{
    UserCallable result;
    result.argsInfo = { ArgInfo(ArgInfo::VarArgs), ArgInfo(ArgInfo::VarKwArgs) };
    // A dictsort pair then arrives as the 2-tuple it is in Python, not as a map
    result.keepUndefined = true;
    result.callable = [function, data](const UserCallableParams& params) {
        const std::string arguments = WriteArguments(params.extraPosArgs, params.extraKwArgs);
        j2_result answer;
        const int status = function(data, arguments.c_str(), arguments.size(), &answer);
        if (answer.outOfMemory)
        {
            throw std::bad_alloc();
        }
        if (status != J2_OK)
        {
            Fail(answer.error.empty() ? "the function failed" : answer.error);
        }
        return TakeResult(answer);
    };
    return result;
}
} // namespace capi
} // namespace v2
} // namespace jinja2
