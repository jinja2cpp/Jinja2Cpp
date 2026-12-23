#ifndef JINJA2CPP_SRC_C_API_HANDLES_H
#define JINJA2CPP_SRC_C_API_HANDLES_H

#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
class TemplateStore;
class CallbackData;
struct CallLimits;
} // namespace capi
} // namespace v2
} // namespace jinja2

// The objects behind the opaque handles of jinja2cpp_c.h (docs/api-2.0.md, 3.11). A host sees pointers only,
// so their layout is free to change.
// NOLINTBEGIN(readability-identifier-naming): the names the C header declares
struct j2_env
{
    // First, so that it goes last
    std::shared_ptr<jinja2::capi::CallbackData> callbacks;
    jinja2::TemplateEnv env;
    // j2_env_add_template's, the first loader of `env`
    std::shared_ptr<jinja2::capi::TemplateStore> templates;
    std::shared_ptr<jinja2::capi::CallLimits> limits;
};

struct j2_template
{
    // The environment's
    std::shared_ptr<jinja2::capi::CallbackData> callbacks;
    jinja2::Template tmpl;
    // Settings::Limits::maxSequenceSize as it was when the template was made: it bounds the data too
    std::uint64_t maxSequenceSize = 0;
};

// Text only, so that an error keeps nothing of the engine or of the host alive
struct j2_error
{
    int code = J2_CODE_UNSPECIFIED;
    std::string message;
    std::string file;
    unsigned line = 0;
    unsigned column = 0;
    std::vector<std::string> details;
};
// NOLINTEND(readability-identifier-naming)

namespace jinja2
{
inline namespace v2
{
namespace capi
{
// The J2_CODE_* value of an ErrorCode
int ToCode(ErrorCode code);

// The error handle for an engine error
j2_error MakeError(const ErrorInfo& error);

// An error found before the engine ran: malformed JSON or a wrong setting. `path` is the value's place in the
// document, empty for the document itself
j2_error MakeDataError(const std::string& what, std::string message, std::string path);

// Changes `settings` as the JSON object says. A failure throws SettingsError, and leaves `settings` half changed
void ReadSettings(const ValuesMap& json, Settings& settings);

struct SettingsError
{
    std::string message;
    std::string path;
};
} // namespace capi
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_C_API_HANDLES_H
