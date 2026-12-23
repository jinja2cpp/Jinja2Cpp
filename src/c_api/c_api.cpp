#include "handles.h"
#include "callables.h"
#include "loaders.h"
#include "user_data.h"

#include "../error_boundary.h"
#include "../json_reader.h"

#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/config.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/exception.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <utility>

// The exported functions of jinja2cpp_c.h (docs/api-2.0.md, 3.11). No exception leaves one: each that
// can throw runs its body in Guarded.

namespace jinja2
{
inline namespace v2
{
namespace capi
{
namespace
{
j2_status Report(j2_status status, j2_error** err, j2_error error)
{
    if (err)
    {
        *err = std::make_unique<j2_error>(std::move(error)).release();
    }
    return status;
}

// A wrong call, which only the host's own code can make
j2_status ReportMisuse(j2_error** err, const char* message)
{
    j2_error error;
    error.message = message;
    return Report(J2_EINVAL, err, std::move(error));
}

// Runs `body` with *err cleared; what it throws becomes the status and the error
template<typename Body>
j2_status Guarded(j2_error** err, Body&& body) noexcept
{
    if (err)
    {
        *err = nullptr;
    }
    try
    {
        try
        {
            return std::forward<Body>(body)();
        }
        catch (const std::bad_alloc&)
        {
            return J2_ENOMEM;
        }
        catch (...)
        {
            j2_error error = MakeError(detail::CurrentExceptionToError<char>(std::string()));
            // Raised outside a template, so the place the boundary gives it is none
            if (error.file.empty())
            {
                error.line = 0;
                error.column = 0;
            }
            return Report(J2_ERROR, err, std::move(error));
        }
    }
    catch (...)
    {
        // Describing the failure failed, which only a lack of memory does
        return J2_ENOMEM;
    }
}

// Whether (data, len) is text: only an empty one may have no address, and no object is longer than PTRDIFF_MAX
bool IsText(const char* data, std::size_t len)
{
    return len == 0 || (data != nullptr && len <= static_cast<std::size_t>(PTRDIFF_MAX));
}

std::string_view AsView(const char* data, std::size_t len)
{
    return data ? std::string_view(data, len) : std::string_view();
}

// A copy that j2_string_free frees, with a NUL after it
char* CopyOut(const std::string& text)
{
    // malloc and not new[]: a plain block, which std::free gives back without knowing its size
    auto* copy = static_cast<char*>(std::malloc(text.size() + 1)); // NOLINT(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory): the C caller owns it
    if (!copy)
    {
        throw std::bad_alloc();
    }
    std::memcpy(copy, text.c_str(), text.size() + 1);
    return copy;
}

// The variables of a render. Returns J2_OK or the reported failure
j2_status ReadParams(const char* json, std::size_t len, std::uint64_t maxSequenceSize, ValuesMap& out, j2_error** err)
{
    if (!json)
    {
        return J2_OK;
    }
    auto params = ReadJsonObject(std::string_view(json, len), DataLimits(maxSequenceSize));
    if (!params)
    {
        return Report(J2_ERROR, err, MakeDataError("cannot read the JSON data", std::move(params.error()), std::string()));
    }
    out = std::move(*params);
    return J2_OK;
}

std::string ToString(const char* text)
{
    return text ? std::string(text) : std::string();
}

// Keeps the text a callback gives its answer; returns false, noted in the answer, when memory is short
template<typename Answer>
bool Store(Answer& answer, std::string& field, std::string_view text) noexcept
{
    try
    {
        field.assign(text);
        return true;
    }
    catch (...)
    {
        answer.outOfMemory = true;
        return false;
    }
}

template<typename Add>
j2_status AddCallable(j2_env* env, const char* name, j2_function_fn function, UserData data, Add add) noexcept
{
    return Guarded(nullptr, [&]() -> j2_status {
        if (!env || !name || !function)
        {
            return J2_EINVAL;
        }
        env->callbacks->Keep(std::move(data), [&](void* kept) { add(env->env, name, MakeCallable(function, kept, env->limits)); });
        return J2_OK;
    });
}

// Calls `render` with the template and the data's variables. It holds a share of the template of its own, so that a
// callback may free the handle
template<typename Render>
j2_status RenderWith(const j2_template& tmpl, const char* json, std::size_t len, j2_error** err, Render&& render)
{
    const j2_template running = tmpl; // NOLINT(performance-unnecessary-copy-initialization): the share that outlives the handle
    ValuesMap params;
    if (const j2_status status = ReadParams(json, len, running.maxSequenceSize, params, err); status != J2_OK)
    {
        return status;
    }
    return std::forward<Render>(render)(running.tmpl, params);
}

// The output of j2_render_json_to
class CallbackSink final : public OutputSink
{
public:
    CallbackSink(j2_write_fn write, void* data) noexcept
        : m_write(write)
        , m_data(data)
    {
    }

    void Write(std::string_view text) override
    {
        if (m_write(m_data, text.data(), text.size()) != J2_OK)
        {
            throw Exception(ErrorCode::UserCallableException, "the write callback stopped the render");
        }
    }

private:
    j2_write_fn m_write;
    void* m_data;
};

j2_template* MakeTemplate(const j2_env& env, const Template& tmpl)
{
    return std::make_unique<j2_template>(j2_template{ env.callbacks, tmpl, env.env.GetSettings().limits.maxSequenceSize }).release();
}
} // namespace
} // namespace capi
} // namespace v2
} // namespace jinja2

using namespace jinja2::capi;

unsigned int j2_abi_version(void)
{
    return J2_ABI_VERSION;
}

const char* j2_version_string(void)
{
    return JINJA2CPP_VERSION_STRING;
}

j2_status j2_env_new(int preset, j2_env** out)
{
    if (!out)
    {
        return J2_EINVAL;
    }
    *out = nullptr;
    if (preset != J2_PRESET_DEFAULT && preset != J2_PRESET_UNTRUSTED)
    {
        return J2_EINVAL;
    }
    return Guarded(nullptr, [&]() -> j2_status {
        auto env = std::make_unique<j2_env>();
        env->templates = std::make_shared<TemplateStore>();
        env->env.AddFilesystemHandler(std::string(), env->templates);
        env->limits = std::make_shared<CallLimits>();
        env->callbacks = std::make_shared<CallbackData>();
        if (preset == J2_PRESET_UNTRUSTED)
        {
            env->env.SetSettings(jinja2::UntrustedSettings());
        }
        env->limits->maxSequenceSize = env->env.GetSettings().limits.maxSequenceSize;
        *out = env.release();
        return J2_OK;
    });
}

void j2_env_free(j2_env* env)
{
    delete env; // NOLINT(cppcoreguidelines-owning-memory): the handle j2_env_new released
}

j2_status j2_env_configure_json(j2_env* env, const char* json, size_t len, j2_error** err)
{
    return Guarded(err, [&]() -> j2_status {
        if (!env || !json || !IsText(json, len))
        {
            return ReportMisuse(err, "j2_env_configure_json: env and json must not be NULL, nor len too large");
        }
        static constexpr const char* what = "cannot read the settings";
        auto object = jinja2::ReadJsonObject(std::string_view(json, len), jinja2::JsonReadLimits());
        if (!object)
        {
            return Report(J2_EINVAL, err, MakeDataError(what, std::move(object.error()), std::string()));
        }
        try
        {
            env->env.ModifySettings([&](jinja2::Settings& settings) { ReadSettings(*object, settings); });
        }
        catch (SettingsError& error)
        {
            return Report(J2_EINVAL, err, MakeDataError(what, std::move(error.message), std::move(error.path)));
        }
        env->limits->maxSequenceSize = env->env.GetSettings().limits.maxSequenceSize;
        return J2_OK;
    });
}

j2_status j2_template_from_string(j2_env* env, const char* source, size_t len, const char* name, j2_template** out, j2_error** err)
{
    if (out)
    {
        *out = nullptr;
    }
    return Guarded(err, [&]() -> j2_status {
        if (!env || !out || !IsText(source, len))
        {
            return ReportMisuse(err, "j2_template_from_string: env, source and out must not be NULL, nor len too large");
        }
        auto tmpl = env->env.FromString(AsView(source, len), ToString(name));
        if (!tmpl)
        {
            return Report(J2_ERROR, err, MakeError(tmpl.error()));
        }
        *out = MakeTemplate(*env, *tmpl);
        return J2_OK;
    });
}

j2_status j2_env_add_template(j2_env* env, const char* name, const char* source, size_t len)
{
    return Guarded(nullptr, [&]() -> j2_status {
        if (!env || !name || !IsText(source, len))
        {
            return J2_EINVAL;
        }
        env->templates->Add(name, std::string(AsView(source, len)));
        return J2_OK;
    });
}

j2_status j2_env_add_directory(j2_env* env, const char* prefix, const char* root)
{
    return Guarded(nullptr, [&]() -> j2_status {
        if (!env || !root || *root == '\0')
        {
            return J2_EINVAL;
        }
        env->env.AddFilesystemHandler(std::string(), MakeDirectoryLoader(ToString(prefix), root));
        return J2_OK;
    });
}

j2_status j2_env_add_loader(j2_env* env, const char* prefix, j2_load_fn load, void* ud, void (*destroy)(void*))
{
    // First, so that every return destroys what is not kept
    UserData data(ud, destroy);
    return Guarded(nullptr, [&]() -> j2_status {
        if (!env || !load)
        {
            return J2_EINVAL;
        }
        env->callbacks->Keep(std::move(data), [&](void* kept) {
            env->env.AddFilesystemHandler(std::string(), MakeCallbackLoader(ToString(prefix), load, kept));
        });
        return J2_OK;
    });
}

void j2_source_set(j2_source* out, const char* text, size_t len)
{
    if (out && IsText(text, len) && Store(*out, out->text, AsView(text, len)))
    {
        out->hasText = true;
    }
}

void j2_source_set_error(j2_source* out, const char* message)
{
    if (out && message)
    {
        Store(*out, out->error, message);
    }
}

j2_status j2_env_load_template(j2_env* env, const char* name, j2_template** out, j2_error** err)
{
    if (out)
    {
        *out = nullptr;
    }
    return Guarded(err, [&]() -> j2_status {
        if (!env || !name || !out)
        {
            return ReportMisuse(err, "j2_env_load_template: env, name and out must not be NULL");
        }
        auto tmpl = env->env.LoadTemplate(name);
        if (!tmpl)
        {
            return Report(J2_ERROR, err, MakeError(tmpl.error()));
        }
        *out = MakeTemplate(*env, *tmpl);
        return J2_OK;
    });
}

j2_status j2_env_add_function(j2_env* env, const char* name, j2_function_fn function, void* ud, void (*destroy)(void*))
{
    return AddCallable(env, name, function, UserData(ud, destroy), [](jinja2::TemplateEnv& to, const char* as, jinja2::UserCallable callable) {
        to.AddGlobal(as, jinja2::Value(std::move(callable)));
    });
}

j2_status j2_env_add_filter(j2_env* env, const char* name, j2_function_fn function, void* ud, void (*destroy)(void*))
{
    return AddCallable(env, name, function, UserData(ud, destroy), [](jinja2::TemplateEnv& to, const char* as, jinja2::UserCallable callable) {
        to.AddFilter(as, std::move(callable));
    });
}

j2_status j2_env_add_test(j2_env* env, const char* name, j2_function_fn function, void* ud, void (*destroy)(void*))
{
    return AddCallable(env, name, function, UserData(ud, destroy), [](jinja2::TemplateEnv& to, const char* as, jinja2::UserCallable callable) {
        to.AddTest(as, std::move(callable));
    });
}

void j2_result_set_json(j2_result* out, const char* json, size_t len)
{
    if (out && IsText(json, len) && Store(*out, out->text, AsView(json, len)))
    {
        out->kind = j2_result::Kind::Json;
    }
}

void j2_result_set_string(j2_result* out, const char* text, size_t len, int isSafe)
{
    if (out && IsText(text, len) && Store(*out, out->text, AsView(text, len)))
    {
        out->kind = isSafe ? j2_result::Kind::SafeString : j2_result::Kind::String;
    }
}

void j2_result_set_error(j2_result* out, const char* message)
{
    if (out && message)
    {
        Store(*out, out->error, message);
    }
}

j2_status j2_env_add_global_json(j2_env* env, const char* name, const char* json, size_t len, j2_error** err)
{
    return Guarded(err, [&]() -> j2_status {
        if (!env || !name || !json || !IsText(json, len))
        {
            return ReportMisuse(err, "j2_env_add_global_json: env, name and json must not be NULL, nor len too large");
        }
        auto value = ReadJsonValue(std::string_view(json, len), DataLimits(env->limits->maxSequenceSize));
        if (!value)
        {
            return Report(J2_ERROR, err, MakeDataError("cannot read the JSON data", std::move(value.error()), std::string()));
        }
        env->env.AddGlobal(name, std::move(*value));
        return J2_OK;
    });
}

void j2_template_free(j2_template* tmpl)
{
    delete tmpl; // NOLINT(cppcoreguidelines-owning-memory): the handle j2_template_from_string released
}

j2_status j2_render_json(const j2_template* tmpl, const char* json, size_t len, char** out, size_t* outLen, j2_error** err)
{
    if (out)
    {
        *out = nullptr;
    }
    if (outLen)
    {
        *outLen = 0;
    }
    return Guarded(err, [&]() -> j2_status {
        if (!tmpl || !out || !IsText(json, len))
        {
            return ReportMisuse(err, "j2_render_json: tmpl, json and out must not be NULL, nor len too large");
        }
        return RenderWith(*tmpl, json, len, err, [&](const jinja2::Template& running, const jinja2::ValuesMap& params) {
            auto text = running.RenderAsString(params);
            if (!text)
            {
                return Report(J2_ERROR, err, MakeError(text.error()));
            }
            *out = CopyOut(*text);
            if (outLen)
            {
                *outLen = text->size();
            }
            return j2_status{ J2_OK };
        });
    });
}

j2_status j2_render_json_to(const j2_template* tmpl, const char* json, size_t len, j2_write_fn write, void* ud, j2_error** err)
{
    return Guarded(err, [&]() -> j2_status {
        if (!tmpl || !write || !IsText(json, len))
        {
            return ReportMisuse(err, "j2_render_json_to: tmpl, json and write must not be NULL, nor len too large");
        }
        return RenderWith(*tmpl, json, len, err, [&](const jinja2::Template& running, const jinja2::ValuesMap& params) {
            CallbackSink sink(write, ud);
            const auto done = running.RenderTo(sink, params);
            return done ? j2_status{ J2_OK } : Report(J2_ERROR, err, MakeError(done.error()));
        });
    });
}

void j2_string_free(char* str)
{
    std::free(str); // NOLINT(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory): the block CopyOut made
}

int j2_error_code(const j2_error* err)
{
    return err ? err->code : static_cast<int>(J2_CODE_UNSPECIFIED);
}

const char* j2_error_message(const j2_error* err)
{
    return err ? err->message.c_str() : "";
}

const char* j2_error_file(const j2_error* err)
{
    return err ? err->file.c_str() : "";
}

unsigned int j2_error_line(const j2_error* err)
{
    return err ? err->line : 0;
}

unsigned int j2_error_column(const j2_error* err)
{
    return err ? err->column : 0;
}

size_t j2_error_detail_count(const j2_error* err)
{
    return err ? err->details.size() : 0;
}

const char* j2_error_detail(const j2_error* err, size_t index)
{
    return err && index < err->details.size() ? err->details[index].c_str() : nullptr;
}

void j2_error_free(j2_error* err)
{
    delete err; // NOLINT(cppcoreguidelines-owning-memory): the handle Report released
}
