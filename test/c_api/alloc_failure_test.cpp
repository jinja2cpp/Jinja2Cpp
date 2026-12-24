// Allocation failure through the C API (docs/tasks/0618): a program does what a binding does, once for each allocation
// the library makes on the way, with that allocation failing. The call it happens in returns J2_ENOMEM, without an error
// or an output, or succeeds all the same; made again, it succeeds. Under ASan the run also checks that nothing leaks.
//
// With JINJA2CPP_ALLOC_EXHAUSTED=1 the allocations after it fail too, until the call returns.
//
// A program of its own, as it replaces the global operator new, which the shared library then uses too: Linux only, where
// a library takes the program's definition.
#include <jinja2cpp/c/jinja2cpp_c.h>

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string_view>

namespace
{
// Allocations to let through before one fails; negative when none is to
std::atomic<long> g_countdown{ -1 };
std::atomic<bool> g_fired{ false };
bool g_exhausted = false;

void* Allocate(std::size_t size)
{
    const bool isTurn = g_countdown >= 0 && g_countdown.fetch_sub(1) == 0;
    if (isTurn || (g_exhausted && g_fired))
    {
        g_fired = true;
        throw std::bad_alloc();
    }
    void* const block = std::malloc(size == 0 ? 1 : size); // NOLINT(cppcoreguidelines-no-malloc): what operator new sits on
    if (!block)
    {
        throw std::bad_alloc();
    }
    return block;
}

void Release(void* block) noexcept
{
    std::free(block); // NOLINT(cppcoreguidelines-no-malloc): Allocate's
}
} // namespace

void* operator new(std::size_t size)
{
    return Allocate(size);
}
void* operator new[](std::size_t size)
{
    return Allocate(size);
}
void* operator new(std::size_t size, const std::nothrow_t& /*tag*/) noexcept
{
    try
    {
        return Allocate(size);
    }
    catch (const std::bad_alloc&)
    {
        return nullptr;
    }
}
void* operator new[](std::size_t size, const std::nothrow_t& tag) noexcept
{
    return operator new(size, tag);
}
void operator delete(void* block) noexcept
{
    Release(block);
}
void operator delete[](void* block) noexcept
{
    Release(block);
}
void operator delete(void* block, std::size_t /*size*/) noexcept
{
    Release(block);
}
void operator delete[](void* block, std::size_t /*size*/) noexcept
{
    Release(block);
}
void operator delete(void* block, const std::nothrow_t& /*tag*/) noexcept
{
    Release(block);
}
void operator delete[](void* block, const std::nothrow_t& /*tag*/) noexcept
{
    Release(block);
}

namespace
{
void Expect(bool holds, const char* what)
{
    if (!holds)
    {
        std::fprintf(stderr, "allocation %ld: %s\n", g_countdown.load(), what);
        std::abort();
    }
}

// Makes a call, and makes it again when memory was short. `call` returns its status after it checked its out parameters
template<typename Call>
void Do(j2_status want, const char* what, Call call)
{
    j2_status status = call();
    if (status == J2_ENOMEM)
    {
        Expect(g_fired, "J2_ENOMEM without a failed allocation");
        g_fired = false;
        status = call();
    }
    // A call may do without what it could not allocate, such as a cache entry
    g_fired = false;
    Expect(status == want, what);
}

int Load(void* /*ud*/, const char* name, std::size_t /*len*/, j2_source* out)
{
    if (std::strcmp(name, "part") != 0)
    {
        j2_source_set_error(out, "a loader's message that is too long for the small-string optimisation");
        return J2_LOAD_ERROR;
    }
    static constexpr std::string_view source = "{% macro m(a) %}<{{ a }}>{% endmacro %}{% set v = [1, 2, 3] %}{{ m(v) }}";
    j2_source_set(out, source.data(), source.size());
    return J2_FOUND;
}

int Echo(void* /*ud*/, const char* args, std::size_t len, j2_result* out)
{
    j2_result_set_json(out, args, len);
    return J2_OK;
}

int Fail(void* /*ud*/, const char* /*args*/, std::size_t /*len*/, j2_result* out)
{
    j2_result_set_error(out, "a function's message that is too long for the small-string optimisation");
    return J2_ERROR;
}

int Write(void* ud, const char* /*chunk*/, std::size_t len)
{
    *static_cast<std::size_t*>(ud) += len;
    return J2_OK;
}

int g_destroyed = 0;

void Destroy(void* /*ud*/)
{
    ++g_destroyed;
}

// Makes a call that takes a j2_error**, then checks and frees its error
template<typename Call>
j2_status TakeError(int code, Call call)
{
    j2_error* err = nullptr;
    const j2_status status = call(&err);
    if (status == J2_ENOMEM)
    {
        Expect(err == nullptr, "J2_ENOMEM leaves no error");
        return status;
    }
    Expect(j2_error_code(err) == code, j2_error_message(err));
    j2_error_free(err);
    return status;
}

void LoadFrom(j2_env* env, const char* name, j2_template** out, int code)
{
    Do(code == 0 ? J2_OK : J2_ERROR, "a load", [&] {
        const j2_status status = TakeError(code, [&](j2_error** err) { return j2_env_load_template(env, name, out, err); });
        Expect((status == J2_OK) == (*out != nullptr), "a template is set");
        return status;
    });
}

void Render(const j2_template* tmpl, std::string_view data, const char* want, int code)
{
    Do(code == 0 ? J2_OK : J2_ERROR, "a render", [&] {
        char* out = nullptr;
        const j2_status status = TakeError(code, [&](j2_error** err) { return j2_render_json(tmpl, data.data(), data.size(), &out, nullptr, err); });
        Expect((status == J2_OK) == (out != nullptr), "an output is set");
        Expect(out == nullptr || std::strcmp(out, want) == 0, out);
        j2_string_free(out);
        return status;
    });
}

void Scenario()
{
    g_destroyed = 0;
    int refused = 0;
    j2_env* env = nullptr;
    Do(J2_OK, "a new environment", [&] { return j2_env_new(J2_PRESET_UNTRUSTED, &env); });
    static constexpr std::string_view settings =
        R"({"trimBlocks": true, "autoescapeSelector": {"enabledExtensions": ["html"]}, "limits": {"maxRange": 50}})";
    Do(J2_OK, "the settings", [&] {
        return TakeError(0, [&](j2_error** err) { return j2_env_configure_json(env, settings.data(), settings.size(), err); });
    });
    static constexpr std::string_view badSettings = R"({"limits": {"maxRange": "a string and not a number"}})";
    Do(J2_EINVAL, "wrong settings", [&] {
        return TakeError(J2_CODE_DATA_READ_ERROR, [&](j2_error** err) { return j2_env_configure_json(env, badSettings.data(), badSettings.size(), err); });
    });
    // A callback that is not taken is destroyed by the call
    const auto keep = [&](j2_status status) {
        refused += status == J2_OK ? 0 : 1;
        Expect(g_destroyed == refused, "a callback is destroyed when the call that adds it fails, and only then");
        return status;
    };
    static constexpr std::string_view page = "{% extends 'base' %}{% block b %}{% include 'cb/part' %}{{ echo(d, k=big)|tojson }}{{ x|shout }}{% endblock %}";
    static constexpr std::string_view base = "[{% block b %}{% endblock %}{{ site.name }}]";
    static constexpr std::string_view site = R"({"name": "a name that is too long for the small-string optimisation"})";
    Do(J2_OK, "a template in memory", [&] { return j2_env_add_template(env, "page", page.data(), page.size()); });
    Do(J2_OK, "a template in memory", [&] { return j2_env_add_template(env, "base", base.data(), base.size()); });
    Do(J2_OK, "a directory", [&] { return j2_env_add_directory(env, "files/", "/nonexistent/templates"); });
    Do(J2_OK, "a loader", [&] { return keep(j2_env_add_loader(env, "cb/", &Load, env, &Destroy)); });
    Do(J2_OK, "a function", [&] { return keep(j2_env_add_function(env, "echo", &Echo, env, &Destroy)); });
    Do(J2_OK, "a function", [&] { return keep(j2_env_add_function(env, "fail", &Fail, env, &Destroy)); });
    Do(J2_OK, "a filter", [&] { return keep(j2_env_add_filter(env, "shout", &Echo, env, &Destroy)); });
    Do(J2_OK, "a test", [&] { return keep(j2_env_add_test(env, "odd_one", &Echo, env, &Destroy)); });
    Do(J2_OK, "a global", [&] {
        return TakeError(0, [&](j2_error** err) { return j2_env_add_global_json(env, "site", site.data(), site.size(), err); });
    });

    j2_template* tmpl = nullptr;
    LoadFrom(env, "page", &tmpl, 0);
    static constexpr std::string_view data = R"({"d": {"list": [1, 2.5, null, "x"]}, "big": 123456789012345678901234567890, "x": "y"})";
    static constexpr const char* want = "[<[1, 2, 3]>"
                                        R"({"args": [{"list": [1, 2.5, null, "x"]}], "kwargs": {"k": 123456789012345678901234567890}})"
                                        "{'args': ['y'], 'kwargs': {}}a name that is too long for the small-string optimisation]";
    Render(tmpl, data, want, 0);
    Do(J2_OK, "a render to a callback", [&] {
        std::size_t written = 0;
        const j2_status status =
            TakeError(0, [&](j2_error** err) { return j2_render_json_to(tmpl, data.data(), data.size(), &Write, &written, err); });
        Expect(status != J2_OK || written == std::strlen(want), "the whole output is written");
        return status;
    });
    Render(tmpl, "{\"d\": [", "", J2_CODE_DATA_READ_ERROR);
    j2_template_free(tmpl);

    LoadFrom(env, "cb/other", &tmpl, J2_CODE_USER_CALLABLE_EXCEPTION);
    LoadFrom(env, "files/absent", &tmpl, J2_CODE_FILE_NOT_FOUND);
    static constexpr std::string_view failing = "{{ fail(1) }}";
    Do(J2_OK, "a template from a string", [&] {
        return TakeError(0, [&](j2_error** err) { return j2_template_from_string(env, failing.data(), failing.size(), "failing", &tmpl, err); });
    });
    j2_env_free(env);
    Render(tmpl, "{}", "", J2_CODE_USER_CALLABLE_EXCEPTION);
    Expect(g_destroyed == refused, "a template keeps the callbacks");
    j2_template_free(tmpl);
    Expect(g_destroyed == refused + 5, "each callback is destroyed once");
}
} // namespace

int main()
{
    const char* const exhausted = std::getenv("JINJA2CPP_ALLOC_EXHAUSTED");
    g_exhausted = exhausted != nullptr && *exhausted == '1';
    // Twice, so that what is made once a process or a thread is there. Then with each allocation failing in turn
    Scenario();
    Scenario();
    long failures = 0;
    for (;; ++failures)
    {
        g_countdown = failures;
        Scenario();
        // Not reached: every allocation has had its turn
        if (g_countdown >= 0)
        {
            break;
        }
    }
    g_countdown = -1;
    if (failures < 100)
    {
        std::fprintf(stderr, "only %ld allocations failed: the library does not use this program's operator new\n", failures);
        return 1;
    }
    std::printf("%ld allocations failed in turn\n", failures);
    return 0;
}
