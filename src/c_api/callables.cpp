#include "callables.h"

#include "../json_reader.h"
#include "json_writer.h"

#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/exception.h>
#include <jinja2cpp/markup.h>
#include <jinja2cpp/value.h>

#include <cstdint>
#include <memory>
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

Value TakeResult(j2_result& result, const CallLimits& limits)
{
    switch (result.kind)
    {
    case j2_result::Kind::None:
        break;
    case j2_result::Kind::Json:
    {
        auto value = ReadJsonValue(result.text, DataLimits(limits.maxSequenceSize));
        if (!value)
        {
            Fail("cannot read the JSON of the function's result: " + value.error());
        }
        return std::move(*value);
    }
    case j2_result::Kind::String:
        return Value(std::move(result.text));
    case j2_result::Kind::SafeString:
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

UserCallable MakeCallable(j2_function_fn function, void* data, std::shared_ptr<const CallLimits> limits)
{
    UserCallable result;
    result.argsInfo = { ArgInfo(ArgInfo::VarArgs), ArgInfo(ArgInfo::VarKwArgs) };
    // A dictsort pair then arrives as the 2-tuple it is in Python, not as a map
    result.keepUndefined = true;
    result.callable = [function, data, limits = std::move(limits)](const UserCallableParams& params) {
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
        return TakeResult(answer, *limits);
    };
    return result;
}
} // namespace capi
} // namespace v2
} // namespace jinja2
