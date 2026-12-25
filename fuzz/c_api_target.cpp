// The C API target (docs/tasks/0618): what a binding does, through jinja2cpp_c.h alone, with templates, data, settings
// and callback answers the input chooses.
//
// Input: the settings byte of fuzz_common.h (its wide bit is unused), a byte of `call_bits`, then up to four
// parts with a NUL between them: the template, the JSON of its data, the text a callback answers with and the JSON
// of settings. A missing or empty part is a default, so a seed can be the two bytes and a template.
//
// Besides crashes, the target aborts when the library breaks a promise of its header: a status or a code it does not have,
// an out parameter or an error that does not match the status, an output or arguments without their final NUL,
// arguments that are not JSON it can read itself, a `destroy` that runs twice, never or before the last use.
#include "fuzz_common.h"

#include <jinja2cpp/c/jinja2cpp_c.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace jinja2_fuzz
{
namespace
{
namespace call_bits
{
// Render with j2_render_json_to
constexpr std::uint8_t WriteCallback = 0x01;
// The write callback ends the render at its third piece
constexpr std::uint8_t StopWriting = 0x02;
// Load the template by its name from the loader callback, not from its text
constexpr std::uint8_t LoadByName = 0x04;
// The callback answers with the third part as a string, not as JSON
constexpr std::uint8_t StringAnswer = 0x08;
constexpr std::uint8_t SafeString = 0x10;
// The render's first callback frees the handles of the environment and the template that runs
constexpr std::uint8_t FreeInCallback = 0x20;
// The templates come from j2_env_add_template, not from the loader callback
constexpr std::uint8_t InMemory = 0x40;
} // namespace call_bits

[[noreturn]] void Broken(const char* promise)
{
    std::fprintf(stderr, "jinja2cpp fuzz: the C API broke a promise: %s\n", promise);
    std::abort();
}

void Expect(bool holds, const char* promise)
{
    if (!holds)
    {
        Broken(promise);
    }
}

struct EnvDeleter
{
    void operator()(j2_env* env) const { j2_env_free(env); }
};
struct TemplateDeleter
{
    void operator()(j2_template* tmpl) const { j2_template_free(tmpl); }
};
using EnvPtr = std::unique_ptr<j2_env, EnvDeleter>;
using TemplatePtr = std::unique_ptr<j2_template, TemplateDeleter>;

// Checks the status of a call and the error it set, whose strings it reads, and frees the error. Returns whether the
// call succeeded
bool CheckResult(j2_status status, j2_error* err)
{
    Expect(status >= J2_OK && status <= J2_EINVAL, "a status is one of J2_OK to J2_EINVAL");
    Expect((err != nullptr) == (status == J2_ERROR || status == J2_EINVAL), "an error is set when the status says so");
    if (err)
    {
        const std::string_view message = j2_error_message(err);
        const std::string_view file = j2_error_file(err);
        Expect(!message.empty(), "an error has a message");
        const int code = j2_error_code(err);
        Expect((code >= J2_CODE_UNSPECIFIED && code <= J2_CODE_SECURITY_ERROR) || (code >= J2_CODE_EXPECTED_STRING_LITERAL && code <= J2_CODE_TEMPLATE_ASSERTION_ERROR),
               "an error's code is one of J2_CODE_*");
        Expect(!file.empty() || (j2_error_line(err) == 0 && j2_error_column(err) == 0), "an error in no template has no place");
        const std::size_t count = j2_error_detail_count(err);
        for (std::size_t n = 0; n < count; ++n)
        {
            Expect(std::string(j2_error_detail(err, n)).size() <= message.size() + 4096, "each detail is a short string");
        }
        Expect(j2_error_detail(err, count) == nullptr, "no detail comes after the last");
        if (code == J2_CODE_UNEXPECTED_EXCEPTION)
        {
            // A failed engine invariant (AbortOnContractViolation), or an exception that has no code of its own
            std::fprintf(stderr, "jinja2cpp fuzz: %s\n", j2_error_message(err));
            Broken("no template or data raises an unexpected exception");
        }
        j2_error_free(err);
    }
    return status == J2_OK;
}

// Makes a call that takes a j2_error**
template<typename Function>
bool Succeeded(Function call)
{
    j2_error* err = nullptr;
    const j2_status status = call(&err);
    return CheckResult(status, err);
}

struct Host;

// What a callback gets as `ud`: allocated for it alone and freed by `destroy`, so a call after that is a use after free
struct CallbackUd
{
    Host* host = nullptr;
    enum Kind
    {
        Loader,
        // Answers with the input's third part
        Answer,
        // Answers with its own arguments
        Echo,
        Fail,
        // Renders another template of the environment
        Nested,
    } kind = Answer;
};

struct Host
{
    std::uint8_t bits = 0;
    std::string source;
    std::string answer;
    std::array<std::string, 3> support;
    EnvPtr env;
    TemplatePtr tmpl;
    bool rendering = false;
    int callbacks = 0;
    int destroyed = 0;
    int depth = 0;
    int nested = 0;
    int writes = 0;
    // The last piece written: copying each reads all of it
    std::string piece;
    // The arguments of the first calls, checked once the render has returned: deep inside it there may be too little stack
    // left to read them, which is no fault
    std::vector<std::string> arguments;
    std::size_t argumentsSize = 0;

    void KeepArguments(std::string_view json)
    {
        if (arguments.size() < 64 && argumentsSize + json.size() <= (std::size_t{ 4 } << 20))
        {
            argumentsSize += json.size();
            arguments.emplace_back(json);
        }
    }

    [[nodiscard]] bool Has(std::uint8_t bit) const { return (bits & bit) != 0; }
};

constexpr std::array<const char*, 3> SupportNames = { "base", "header", "macros" };

void Destroy(void* ud)
{
    const std::unique_ptr<CallbackUd> data(static_cast<CallbackUd*>(ud));
    ++data->host->destroyed;
}

CallbackUd* NewUd(Host& host, CallbackUd::Kind kind)
{
    ++host.callbacks;
    return std::make_unique<CallbackUd>(CallbackUd{ &host, kind }).release();
}

int LoadSource(void* ud, const char* name, std::size_t nameLen, j2_source* out)
{
    const Host& host = *static_cast<CallbackUd*>(ud)->host;
    Expect(name[nameLen] == '\0', "a loader's name ends with a NUL");
    const std::string_view wanted(name, nameLen);
    if (wanted == "self")
    {
        j2_source_set(out, host.source.data(), host.source.size());
        return J2_FOUND;
    }
    for (std::size_t n = 0; n < SupportNames.size(); ++n)
    {
        if (wanted == SupportNames[n])
        {
            j2_source_set(out, host.support[n].data(), host.support[n].size());
            return J2_FOUND;
        }
    }
    if (wanted == "fail")
    {
        j2_source_set_error(out, "the host refused");
        return J2_LOAD_ERROR;
    }
    // A host's mistakes
    if (wanted == "nothing")
    {
        return J2_FOUND;
    }
    return wanted == "what" ? 77 : static_cast<int>(J2_NOT_FOUND);
}

void RenderNested(Host& host)
{
    // Each render below may call back again and has its own maxRenderTime: the bounds keep the input within the fuzzer's
    // timeout
    if (!host.env || host.depth >= 2 || host.nested >= 4)
    {
        return;
    }
    ++host.depth;
    ++host.nested;
    j2_template* raw = nullptr;
    const bool loaded = Succeeded([&](j2_error** err) { return j2_env_load_template(host.env.get(), "self", &raw, err); });
    const TemplatePtr tmpl(raw);
    Expect(loaded == (raw != nullptr), "a loaded template is set");
    if (loaded)
    {
        char* out = nullptr;
        const bool rendered = Succeeded([&](j2_error** err) { return j2_render_json(tmpl.get(), nullptr, 0, &out, nullptr, err); });
        Expect(rendered == (out != nullptr), "an output is set");
        j2_string_free(out);
    }
    --host.depth;
}

int Call(void* ud, const char* args, std::size_t len, j2_result* out)
{
    const auto& data = *static_cast<CallbackUd*>(ud);
    Host& host = *data.host;
    Expect(args[len] == '\0' && std::strlen(args) == len, "the arguments end with their only NUL");
    host.KeepArguments(std::string_view(args, len));
    // Not from a call made while the template loads, as that one was given the environment's handle
    if (host.rendering && host.Has(call_bits::FreeInCallback))
    {
        host.tmpl.reset();
        host.env.reset();
    }
    switch (data.kind)
    {
    case CallbackUd::Echo:
        j2_result_set_json(out, args, len);
        return J2_OK;
    case CallbackUd::Fail:
        j2_result_set_error(out, host.answer.c_str());
        return J2_ERROR;
    case CallbackUd::Nested:
        RenderNested(host);
        break;
    case CallbackUd::Answer:
    case CallbackUd::Loader:
        break;
    }
    if (host.Has(call_bits::StringAnswer))
    {
        j2_result_set_string(out, host.answer.data(), host.answer.size(), host.Has(call_bits::SafeString) ? 1 : 0);
    }
    else
    {
        j2_result_set_json(out, host.answer.data(), host.answer.size());
    }
    return J2_OK;
}

void CheckArguments(const std::vector<std::string>& arguments)
{
    j2_env* raw = nullptr;
    Expect(j2_env_new(J2_PRESET_DEFAULT, &raw) == J2_OK && raw != nullptr, "an environment is made");
    const EnvPtr env(raw);
    for (const auto& json : arguments)
    {
        Expect(Succeeded([&](j2_error** err) { return j2_env_add_global_json(env.get(), "args", json.data(), json.size(), err); }),
               "the arguments are JSON the library reads");
    }
}

int Write(void* ud, const char* chunk, std::size_t len)
{
    Host& host = *static_cast<Host*>(ud);
    host.piece.assign(chunk, len);
    return ++host.writes == 3 && host.Has(call_bits::StopWriting) ? static_cast<int>(J2_ERROR) : static_cast<int>(J2_OK);
}

// FuzzLimits() as j2_env_configure_json takes it
std::string LimitsJson()
{
    const auto limits = FuzzLimits();
    std::string json = R"({"limits": {)";
    const auto add = [&json](const char* name, auto value) {
        json += json.back() == '{' ? "\"" : ", \"";
        json += name;
        json += "\": " + std::to_string(value);
    };
    add("maxRange", limits.maxRange);
    add("maxSequenceSize", limits.maxSequenceSize);
    add("maxOutputSize", limits.maxOutputSize);
    add("maxTemplateSize", limits.maxTemplateSize);
    add("maxTemplateLoads", limits.maxTemplateLoads);
    add("maxRenderSteps", limits.maxRenderSteps);
    add("maxRenderTime", limits.maxRenderTime.count());
    add("maxRenderDepth", limits.maxRenderDepth);
    add("maxExpressionDepth", limits.maxExpressionDepth);
    add("maxExpressionOperators", limits.maxExpressionOperators);
    add("maxBlockNesting", limits.maxBlockNesting);
    add("maxRenderMemory", limits.maxRenderMemory);
    return json + "}}";
}

// The settings byte as j2_env_configure_json takes it
std::string SettingsJson(std::uint8_t byte)
{
    const auto flag = [byte](std::uint8_t bit) { return (byte & bit) != 0 ? "true" : "false"; };
    const auto quoted = [](std::string_view text) {
        std::string result = "\"";
        for (const char ch : text)
        {
            result += ch == '\\' ? "\\\\" : std::string(1, ch);
        }
        return result + "\"";
    };
    const Delimiters& delims = DelimitersOf(byte);
    std::string json = R"({"extensions": {"doStatement": true, "loopControls": true, "i18n": true}, "autoescape": )";
    json += flag(settings_byte::Autoescape);
    json += R"(, "trimBlocks": )";
    json += flag(settings_byte::TrimBlocks);
    json += R"(, "lstripBlocks": )";
    json += flag(settings_byte::LstripBlocks);
    if ((byte & settings_byte::LineStatements) != 0)
    {
        json += R"(, "lineStatementPrefix": "#", "lineCommentPrefix": "##")";
    }
    if ((byte & settings_byte::StrictUndefined) != 0)
    {
        json += R"(, "undefinedPolicy": "strict")";
    }
    json += R"(, "variableStartString": )" + quoted(delims.variableStart) + R"(, "variableEndString": )" + quoted(delims.variableEnd);
    json += R"(, "blockStartString": )" + quoted(delims.blockStart) + R"(, "blockEndString": )" + quoted(delims.blockEnd);
    json += R"(, "commentStartString": )" + quoted(delims.commentStart) + R"(, "commentEndString": )" + quoted(delims.commentEnd);
    return json + "}";
}

// MakeContext() as JSON, with integers and numbers at the edges of what the reader keeps
constexpr std::string_view DefaultData = R"json({"x": 3, "neg": -3, "y": 2.567, "s": "Hello World", "l": [3, 1, 2], "dup": [3, 1, 3, 2, 1],
"words": ["b", "A", "c"], "d": {"b": 2, "a": 1, "C": 3}, "e": [], "n": null, "t": true, "html": "<b>Tom & \"Jerry\"</b>",
"users": [{"name": "bob", "age": 30}, {"name": "alice", "age": 25, "city": "Rome"}], "foo": 42, "ws": "wide \u00e9\ud83d\ude00",
"ints": [9223372036854775807, -9223372036854775808, 9223372036854775808, 123456789012345678901234567890], "tiny": 5e-324,
"rec": {"inner": {"name": "inner"}, "id": 42}, "recs": [{"id": 1}, {"id": 2}]})json";

constexpr std::string_view DefaultAnswer = R"({"id": 7, "title": "a <b>", "items": [1, null, 2.5, "x"]})";

// Cuts the text up to the next NUL from `rest`
std::string_view NextPart(std::string_view& rest)
{
    const auto end = std::min(rest.find('\0'), rest.size());
    const auto part = rest.substr(0, end);
    rest.remove_prefix(std::min(end + 1, rest.size()));
    return part;
}

void AddCallbacks(Host& host)
{
    // The names the mutator's expressions use (template_mutator.cpp)
    struct Function
    {
        const char* name;
        CallbackUd::Kind kind;
    };
    static constexpr std::array<Function, 7> functions = { {
        { "identity", CallbackUd::Echo },
        { "kw", CallbackUd::Echo },
        { "concat", CallbackUd::Answer },
        { "add", CallbackUd::Answer },
        { "make", CallbackUd::Answer },
        { "fail", CallbackUd::Fail },
        { "lookup", CallbackUd::Nested },
    } };
    j2_env* env = host.env.get();
    for (const auto& function : functions)
    {
        Expect(j2_env_add_function(env, function.name, &Call, NewUd(host, function.kind), &Destroy) == J2_OK, "an addition succeeds");
    }
    Expect(j2_env_add_filter(env, "twice", &Call, NewUd(host, CallbackUd::Echo), &Destroy) == J2_OK, "an addition succeeds");
    Expect(j2_env_add_test(env, "positive", &Call, NewUd(host, CallbackUd::Answer), &Destroy) == J2_OK, "an addition succeeds");
    // Replaces the first one, whose `destroy` runs with the others
    Expect(j2_env_add_function(env, "add", &Call, NewUd(host, CallbackUd::Answer), &Destroy) == J2_OK, "an addition succeeds");
    // Refused, so `destroy` runs at once
    Expect(j2_env_add_filter(env, "none", nullptr, NewUd(host, CallbackUd::Answer), &Destroy) == J2_EINVAL && host.destroyed == 1,
           "a refused callback is destroyed by the call");
}

void Render(Host& host, std::string_view data)
{
    const j2_template* tmpl = host.tmpl.get();
    host.rendering = true;
    if (host.Has(call_bits::WriteCallback))
    {
        const bool done = Succeeded([&](j2_error** err) { return j2_render_json_to(tmpl, data.data(), data.size(), &Write, &host, err); });
        Expect(!done || !host.Has(call_bits::StopWriting) || host.writes < 3, "a render its write callback ended fails");
        Expect(host.writes <= 3 || !host.Has(call_bits::StopWriting), "nothing is written after the write callback ended the render");
        return;
    }
    char* out = nullptr;
    std::size_t outLen = 1;
    const bool done = Succeeded([&](j2_error** err) { return j2_render_json(tmpl, data.data(), data.size(), &out, &outLen, err); });
    Expect(done == (out != nullptr), "an output is set");
    Expect(done ? out[outLen] == '\0' : outLen == 0, "an output ends with a NUL, and none has no length");
    j2_string_free(out);
}
} // namespace

void FuzzCApi(const std::uint8_t* data, std::size_t size)
{
    if (size < 2 || size > MaxInputSize)
    {
        return;
    }
    const std::uint8_t settingsByte = data[0];
    Host host;
    host.bits = data[1];
    std::string_view rest(reinterpret_cast<const char*>(data + 2), size - 2);
    host.source = NextPart(rest);
    const std::string_view dataPart = NextPart(rest);
    const std::string_view answerPart = NextPart(rest);
    const std::string_view settingsPart = rest;
    host.answer = answerPart.empty() ? DefaultAnswer : answerPart;

    j2_env* raw = nullptr;
    Expect(j2_env_new(J2_PRESET_UNTRUSTED, &raw) == J2_OK && raw != nullptr, "an environment is made");
    host.env.reset(raw);
    raw = nullptr;

    const auto configure = [&host](std::string_view json) {
        return Succeeded([&](j2_error** err) { return j2_env_configure_json(host.env.get(), json.data(), json.size(), err); });
    };
    Expect(configure(SettingsJson(settingsByte)), "the settings are read");
    if (!settingsPart.empty())
    {
        configure(settingsPart);
    }
    // Last, so that the input cannot lift them
    Expect(configure(LimitsJson()), "the limits are read");

    const Delimiters& delims = DelimitersOf(settingsByte);
    host.support[0] = WithDelimiters<char>("<{% block content %}base{% endblock %}|{% block other %}{% endblock %}>", delims);
    host.support[1] = WithDelimiters<char>("[{{ foo }}|{{ bar }}]", delims);
    host.support[2] = WithDelimiters<char>(
        "{% macro m(a, b=2) %}{{ a }}-{{ b }}-{{ varargs }}-{{ kwargs }}{{ caller() if caller }}{% endmacro %}{% set v = 42 %}", delims);
    if (host.Has(call_bits::InMemory))
    {
        Expect(j2_env_add_template(host.env.get(), "self", host.source.data(), host.source.size()) == J2_OK, "an addition succeeds");
        for (std::size_t n = 0; n < SupportNames.size(); ++n)
        {
            Expect(j2_env_add_template(host.env.get(), SupportNames[n], host.support[n].data(), host.support[n].size()) == J2_OK, "an addition succeeds");
        }
    }
    // Every template again under a prefix
    Expect(j2_env_add_loader(host.env.get(), "dir/", &LoadSource, NewUd(host, CallbackUd::Loader), &Destroy) == J2_OK, "a loader is added");
    Expect(j2_env_add_loader(host.env.get(), nullptr, &LoadSource, NewUd(host, CallbackUd::Loader), &Destroy) == J2_OK, "a loader is added");
    AddCallbacks(host);
    Expect(j2_env_add_global_json(host.env.get(), "bar", "23", 2, nullptr) == J2_OK, "an addition succeeds");

    j2_template* tmpl = nullptr;
    const bool loaded = Succeeded([&](j2_error** err) {
        return host.Has(call_bits::LoadByName) ? j2_env_load_template(host.env.get(), "self", &tmpl, err)
                                               : j2_template_from_string(host.env.get(), host.source.data(), host.source.size(), "self", &tmpl, err);
    });
    host.tmpl.reset(tmpl);
    Expect(loaded == (tmpl != nullptr), "a loaded template is set");
    if (loaded)
    {
        Render(host, dataPart.empty() ? DefaultData : dataPart);
    }
    // The template alone keeps the callbacks
    host.env.reset();
    Expect(!host.tmpl || host.destroyed == 1, "no callback is destroyed while a template lives");
    host.tmpl.reset();
    Expect(host.destroyed == host.callbacks, "each callback is destroyed once");
    CheckArguments(host.arguments);
}
} // namespace jinja2_fuzz
