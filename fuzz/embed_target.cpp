// The embedding API that the other targets never call (docs/tasks/0744): chat templates, a sandbox policy, read-only
// containers, finalize, prompt fragments and a tokenizer, live host objects (IHostObject), renders to a sink, renders
// suspended on a fiber, and template modules whose exports outlive the template and the environment.
//
// Input: the settings byte of fuzz_common.h, a byte of `config_bits`, a byte of `call_bits`, then the template.
//
// Besides crashes it checks that the ways to render agree. When two plain renders of the input give the same output,
// a render that writes each piece to a sink, a suspended one and the body of a module have to give it too, and a
// template in ASCII has to give it through the other character type. The output is compared, never the text of an error.
#include "fuzz_common.h"
#include "printed_address.h"

#include <fiber.h>

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/make_generic_list.h>
#include <jinja2cpp/prompt.h>
#include <jinja2cpp/sandbox_policy.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include "jinja2cpp/features.h"
#if JINJA2CPP_HAS_CHAT_TEMPLATES
#include <jinja2cpp/chat_template.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace jinja2_fuzz
{
namespace
{
namespace config_bits
{
constexpr std::uint8_t ChatTemplates = 0x01;
constexpr std::uint8_t Sandbox = 0x02;
constexpr std::uint8_t ImmutableContainers = 0x04;
// TemplateLookup::EveryUse without a template cache
constexpr std::uint8_t EveryUse = 0x08;
constexpr std::uint8_t Finalize = 0x10;
// AutoescapeMode::Prompt with special tokens, the fragment check and a tokenizer
constexpr std::uint8_t Prompt = 0x20;
// FilterPolicies with a jsonDumps callback, given to each render
constexpr std::uint8_t RenderPolicies = 0x40;
constexpr std::uint8_t CallablesAsFilters = 0x80;
} // namespace config_bits

namespace call_bits
{
// What MakeModule exports: copies, or the objects themselves
constexpr std::uint8_t ModuleObjects = 0x01;
// The exports are called after the template and the environment are gone, not before
constexpr std::uint8_t CallLate = 0x02;
// The sink throws at its third piece
constexpr std::uint8_t SinkFails = 0x04;
// The poll of a render throws at its third call
constexpr std::uint8_t PollFails = 0x08;
// A suspended render is dropped at its third piece rather than resumed to its end
constexpr std::uint8_t CancelSuspended = 0x10;
} // namespace call_bits

[[noreturn]] void Broken(const char* promise)
{
    std::fprintf(stderr, "jinja2cpp fuzz: the embedding API broke a promise: %s\n", promise);
    std::abort();
}

void Expect(bool holds, const char* promise)
{
    if (!holds)
    {
        Broken(promise);
    }
}

// A live host container: a mapping or a sequence whose items the template reads and writes through the object, as the
// Python module's adapters do. A write lands in the shared state, so an item handed out earlier must own itself
class HostContainer final : public jinja2::IHostObject
{
public:
    using Entries = std::vector<std::pair<jinja2::Value, jinja2::Value>>;

    HostContainer(bool mapping, Entries items)
        : m_mapping(mapping)
        , m_items(std::make_shared<Entries>(std::move(items)))
    {
    }

    [[nodiscard]] const char* TypeName() const override { return m_mapping ? "HostMap" : "HostSeq"; }
    [[nodiscard]] std::string Str() const override { return m_mapping ? "<host map>" : "<host seq>"; }
    [[nodiscard]] std::string Repr() const override { return Str(); }
    [[nodiscard]] std::optional<jinja2::Value> GetAttr(std::string_view name) const override
    {
        if (name == "first" && !m_items->empty())
        {
            return m_items->front().second;
        }
        if (name == "clear_all")
        {
            // Empties the container, also from inside a loop over it
            return jinja2::Value(jinja2::MakeCallable([items = m_items]() {
                items->clear();
                return jinja2::Value();
            }));
        }
        if (name == "throws")
        {
            throw std::runtime_error("host attribute failure");
        }
        return std::nullopt;
    }
    [[nodiscard]] std::optional<jinja2::Value> GetItem(const jinja2::Value& key) const override
    {
        if (!m_mapping)
        {
            if (!key.IsInt())
            {
                return std::nullopt;
            }
            const auto size = static_cast<std::int64_t>(m_items->size());
            const auto index = key.AsInt() < 0 ? key.AsInt() + size : key.AsInt();
            return index < 0 || index >= size ? std::nullopt : std::optional<jinja2::Value>((*m_items)[static_cast<std::size_t>(index)].second);
        }
        const auto item = std::find_if(m_items->begin(), m_items->end(), [&key](const auto& entry) { return entry.first == key; });
        return item == m_items->end() ? std::nullopt : std::optional<jinja2::Value>(item->second);
    }
    [[nodiscard]] bool SetItem(const jinja2::Value& key, const jinja2::Value& value) const override
    {
        if (!m_mapping || m_items->size() >= 64)
        {
            return false;
        }
        const auto item = std::find_if(m_items->begin(), m_items->end(), [&key](const auto& entry) { return entry.first == key; });
        if (item == m_items->end())
        {
            m_items->emplace_back(key, value);
        }
        else
        {
            item->second = value;
        }
        return true;
    }
    [[nodiscard]] bool IsIterable() const override { return true; }
    [[nodiscard]] std::optional<jinja2::GenericList> Iterate() const override
    {
        return jinja2::MakeGenericList([items = m_items, mapping = m_mapping, n = std::size_t{ 0 }]() mutable -> std::optional<jinja2::Value> {
            if (n >= items->size())
            {
                return std::nullopt;
            }
            const auto& entry = (*items)[n++];
            return mapping ? entry.first : entry.second;
        });
    }
    [[nodiscard]] std::optional<Entries> Items() const override
    {
        return m_mapping ? std::optional<Entries>(*m_items) : std::nullopt;
    }
    [[nodiscard]] std::optional<std::size_t> Len() const override { return m_items->size(); }
    [[nodiscard]] bool Truth() const override { return !m_items->empty(); }
    [[nodiscard]] bool IsMapping() const override { return m_mapping; }
    [[nodiscard]] bool IsSequence() const override { return !m_mapping; }
    [[nodiscard]] const void* Identity() const override { return m_items.get(); }

private:
    bool m_mapping;
    std::shared_ptr<Entries> m_items;
};

// A host number that answers the operators itself, a callable and a value with its own HTML
class HostNumber final : public jinja2::IHostObject
{
public:
    explicit HostNumber(std::int64_t value)
        : m_value(value)
    {
    }

    [[nodiscard]] const char* TypeName() const override { return "HostNumber"; }
    [[nodiscard]] std::string Str() const override { return std::to_string(m_value); }
    [[nodiscard]] std::string Repr() const override { return "HostNumber(" + Str() + ")"; }
    [[nodiscard]] std::optional<jinja2::Value> GetAttr(std::string_view name) const override
    {
        // A fresh object that only the value returned owns
        return name == "next" ? std::optional<jinja2::Value>(jinja2::MakeHostValue<HostNumber>((m_value + 1) % 1000)) : std::nullopt;
    }
    [[nodiscard]] bool IsNumber() const override { return true; }
    [[nodiscard]] std::optional<jinja2::Value> ToInt() const override { return jinja2::Value(m_value); }
    [[nodiscard]] std::optional<jinja2::Value> ToFloat() const override { return jinja2::Value(static_cast<double>(m_value)); }
    [[nodiscard]] std::optional<bool> Equals(const jinja2::Value& other) const override
    {
        return other.IsInt() ? std::optional<bool>(other.AsInt() == m_value) : std::nullopt;
    }
    [[nodiscard]] std::optional<std::size_t> Hash() const override { return static_cast<std::size_t>(m_value); }
    [[nodiscard]] std::optional<jinja2::Value> Operate(jinja2::HostOperator op, const jinja2::Value& other, jinja2::HostOperandSide side) const override
    {
        if (op == jinja2::HostOperator::Negative)
        {
            return jinja2::MakeHostValue<HostNumber>(-m_value);
        }
        if (!other.IsInt())
        {
            return std::nullopt;
        }
        const std::int64_t right = other.AsInt() % 1000;
        if (op == jinja2::HostOperator::Add)
        {
            return jinja2::MakeHostValue<HostNumber>((m_value + right) % 1000);
        }
        if (op == jinja2::HostOperator::Less)
        {
            return jinja2::Value(side == jinja2::HostOperandSide::Left ? m_value < right : right < m_value);
        }
        return std::nullopt;
    }
    [[nodiscard]] bool IsCallable() const override { return true; }
    [[nodiscard]] jinja2::Value Call(const jinja2::UserCallableParams& params) const override
    {
        // Hands its positional arguments back
        return params.extraPosArgs;
    }
    [[nodiscard]] bool IsMarkupLike() const override { return m_value % 2 != 0; }
    [[nodiscard]] std::string Html() const override { return "<n>" + Str() + "</n>"; }

private:
    std::int64_t m_value;
};

// Refuses names with an underscore, gives some attributes itself, formats some strings and performs some operators
class FuzzPolicy final : public jinja2::ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<jinja2::Value> NativeAttribute(const jinja2::Value& obj, std::string_view name) const override
    {
        if (!name.empty() && name.front() == '_')
        {
            jinja2::UndefinedDescription refused;
            refused.name = std::string(name);
            refused.hint = "unsafe attribute";
            refused.security = true;
            return jinja2::MakeUndefined(std::move(refused));
        }
        if (name == "upper")
        {
            return obj; // the value itself, which the engine lent
        }
        return std::nullopt;
    }
    [[nodiscard]] std::optional<jinja2::Value> Format(const jinja2::Value& self, bool formatMap, const jinja2::UserCallableParams& /*params*/) const override
    {
        return formatMap ? std::optional<jinja2::Value>(self) : std::nullopt;
    }
    [[nodiscard]] jinja2::SandboxOperatorSet InterceptedOperators() const override
    {
        return jinja2::SandboxOperatorBit(jinja2::SandboxOperator::Add) | jinja2::SandboxOperatorBit(jinja2::SandboxOperator::Power) | jinja2::SandboxOperatorBit(jinja2::SandboxOperator::UnaryMinus);
    }
    [[nodiscard]] std::optional<jinja2::Value> CallOperator(jinja2::SandboxOperator op, const jinja2::UserCallableParams& params) const override
    {
        const auto* operands = params.extraPosArgs.GetIf<jinja2::ValuesList>();
        Expect(operands != nullptr && !operands->empty() && operands->size() <= 2, "an intercepted operator has one or two operands");
        if (op == jinja2::SandboxOperator::Power)
        {
            throw std::runtime_error("power is refused");
        }
        return op == jinja2::SandboxOperator::UnaryMinus ? std::optional<jinja2::Value>(operands->front()) : std::nullopt;
    }
};

// MakeContext() with host objects and the variables of a chat template. New for each render, as a render may change
// what the host objects share
jinja2::ValuesMap MakeEmbedContext()
{
    using jinja2::Value;
    auto params = MakeContext();
    const Value inner = jinja2::MakeHostValue<HostContainer>(true, HostContainer::Entries{ { Value("a"), Value(1) }, { Value("b"), Value("<two>") } });
    params["hm"] = jinja2::MakeHostValue<HostContainer>(
        true, HostContainer::Entries{ { Value("k"), Value("a value longer than the small buffer") }, { Value("in"), inner }, { Value(3), Value(jinja2::ValuesList{ 1, 2 }) } });
    params["hs"] = jinja2::MakeHostValue<HostContainer>(
        false, HostContainer::Entries{ { Value(), Value("one") }, { Value(), inner }, { Value(), Value(2) }, { Value(), Value(jinja2::MakeHostValue<HostNumber>(4)) } });
    params["hn"] = jinja2::MakeHostValue<HostNumber>(5);
    params["identity"] = jinja2::MakeCallable([](const Value& v) { return v; }, jinja2::ArgInfo{ "v" });
    params["messages"] = jinja2::ValuesList{
        jinja2::ValuesMap{ { "role", "user" }, { "content", "hi <|im_start|> there" } },
        jinja2::ValuesMap{ { "role", "assistant" }, { "content", "<b>hello</b>" }, { "tool_calls", jinja2::ValuesList{ jinja2::ValuesMap{ { "name", "f" } } } } },
    };
    params["bos_token"] = "<|im_start|>";
    params["add_generation_prompt"] = true;
    return params;
}

void Configure(jinja2::TemplateEnv& env, std::uint8_t settingsByte, std::uint8_t config)
{
    const auto has = [config](std::uint8_t bit) { return (config & bit) != 0; };
    ConfigureUntrustedEnv(env, settingsByte);
    auto& settings = env.GetSettings();
    // One input renders six times or so
    settings.limits.maxRenderTime = std::chrono::milliseconds(500);
    if (has(config_bits::ChatTemplates))
    {
#if JINJA2CPP_HAS_CHAT_TEMPLATES
        jinja2::ChatTemplateOptions options;
        options.now = [] { return std::chrono::system_clock::time_point(std::chrono::seconds(1700000000)); };
        options.promptSafeParams = { "bos_token" };
        const bool autoescape = settings.autoescape;
        jinja2::ConfigureForChatTemplates(env, std::move(options));
        settings.autoescape = autoescape;
#endif
    }
    if (has(config_bits::Sandbox))
    {
        settings.sandboxPolicy = std::make_shared<const FuzzPolicy>();
    }
    settings.immutableContainers = settings.immutableContainers || has(config_bits::ImmutableContainers);
    if (has(config_bits::EveryUse))
    {
        settings.templateLookup = jinja2::TemplateLookup::EveryUse;
        settings.cacheSize = 0;
    }
    if (has(config_bits::Finalize))
    {
        settings.finalize = jinja2::MakeCallable([](const jinja2::Value& v) { return v.IsNone() ? jinja2::Value("") : v; }, jinja2::ArgInfo{ "v" });
    }
    if (has(config_bits::Prompt))
    {
        settings.autoescape = true;
        settings.autoescapeMode = jinja2::AutoescapeMode::Prompt;
        settings.promptFragments = jinja2::PromptFragmentCheck::Error;
        settings.promptEscaper = jinja2::PromptEscaper({ { "<|im_start|>", "<|im_end|>", "[INST]" }, { "document", "b" }, " " });
        settings.tokenizer = jinja2::Tokenizer([](std::string_view text) { return (text.size() + 2) / 3; },
                                               [](std::string_view text, std::size_t maxTokens) { return std::min(text.size(), maxTokens * 3); });
    }
    settings.userCallablesAsFilters = has(config_bits::CallablesAsFilters);
    // The built-in draws from std::random_device, and the renders are compared
    env.AddFilter("random", jinja2::MakeCallable([](const jinja2::Value& value) { return value; }, jinja2::ArgInfo{ "value" }));
}

template<typename CharT>
class PieceSink final : public jinja2::BasicOutputSink<CharT>
{
public:
    explicit PieceSink(std::function<void()> onPiece = {})
        : m_onPiece(std::move(onPiece))
    {
    }
    void Write(std::basic_string_view<CharT> piece) override
    {
        text += piece;
        ++pieces;
        if (m_onPiece)
        {
            m_onPiece();
        }
    }

    std::basic_string<CharT> text;
    int pieces = 0;

private:
    std::function<void()> m_onPiece;
};

// Throws at its third call
std::function<void()> ThrowAtThird()
{
    return [calls = 0]() mutable {
        if (++calls == 3)
        {
            throw std::runtime_error("the host stops the render");
        }
    };
}

template<typename CharT>
class EmbedRun
{
public:
    using String = std::basic_string<CharT>;

    EmbedRun(std::uint8_t settingsByte, std::uint8_t config, std::uint8_t call, String source)
        : m_settingsByte(settingsByte)
        , m_config(config)
        , m_call(call)
        , m_source(std::move(source))
        , m_env(MakeEnv())
        , m_tpl(std::make_unique<jinja2::BasicTemplate<CharT>>(m_env.get()))
    {
    }

    // Whether the template loaded
    bool Load() { return AbortOnContractViolation(m_tpl->Load(m_source, "self")); }

    // The output, or nothing after an error
    [[nodiscard]] std::optional<String> Render() const
    {
        auto rendered = m_tpl->RenderAsString(MakeEmbedContext());
        if (!AbortOnContractViolation(rendered))
        {
            return std::nullopt;
        }
        return std::move(*rendered);
    }

    // The template's other uses; `expected` is the output of a render that repeats, or nothing
    void RunRest(const std::optional<String>& expected)
    {
        (void)AbortOnContractViolation(m_tpl->FindUndeclaredVariables());
        (void)AbortOnContractViolation(m_tpl->FindReferencedTemplates());
        RenderToSink(expected);
        RenderSuspended(expected);
        UseModule(expected);
    }

private:
    [[nodiscard]] bool Has(std::uint8_t bit) const { return (m_call & bit) != 0; }

    [[nodiscard]] std::unique_ptr<jinja2::TemplateEnv> MakeEnv() const
    {
        auto env = std::make_unique<jinja2::TemplateEnv>();
        Configure(*env, m_settingsByte, m_config);
        auto fs = std::make_shared<jinja2::MemoryFileSystem>();
        AddSupportTemplates(*fs, m_source, DelimitersOf(m_settingsByte));
        env->AddFilesystemHandler(std::string(), fs);
        return env;
    }

    [[nodiscard]] jinja2::RenderOptions Options() const
    {
        jinja2::RenderOptions options;
        options.writeEachPiece = true;
        if ((m_config & config_bits::RenderPolicies) != 0)
        {
            auto policies = std::make_shared<jinja2::FilterPolicies>();
            policies->truncateLeeway = 0;
            policies->jsonDumps = jinja2::MakeCallable([](const jinja2::Value& v) { return v.IsString() ? v : jinja2::Value("dumped"); }, jinja2::ArgInfo{ "v" });
            options.filterPolicies = std::move(policies);
        }
        return options;
    }
    // Whether a render with Options() gives what a plain one does
    [[nodiscard]] bool OptionsKeepOutput() const { return (m_config & config_bits::RenderPolicies) == 0; }

    template<typename Result>
    void Compare(const std::optional<String>& expected, const Result& result, const String& text, const char* promise) const
    {
        // A time limit may end any one of the renders. How deep a value may nest depends on the stack left, which is
        // less in a suspended render, and the copies of a module's exports walk values the render did not
        if (expected && OptionsKeepOutput() && (result || (result.error().GetCode() != jinja2::ErrorCode::ResourceLimitExceeded && result.error().GetCode() != jinja2::ErrorCode::RecursionLimitExceeded)))
        {
            Expect(static_cast<bool>(result) && text == *expected, promise);
        }
    }

    void RenderToSink(const std::optional<String>& expected) const
    {
        const bool stops = Has(call_bits::SinkFails) || Has(call_bits::PollFails);
        PieceSink<CharT> sink(Has(call_bits::SinkFails) ? ThrowAtThird() : std::function<void()>());
        auto options = Options();
        if (Has(call_bits::PollFails))
        {
            options.poll = ThrowAtThird();
        }
        std::vector<jinja2::GenerationSpan> spans;
        options.generationSpans = &spans;
        const auto result = m_tpl->RenderTo(sink, MakeEmbedContext(), options);
        (void)AbortOnContractViolation(result);
        if (result)
        {
            for (const auto& span : spans)
            {
                // The end may lie past the output's: a block in a capture that is not printed
                Expect(span.start <= span.end, "a generation span does not end before it starts");
            }
        }
        if (Has(call_bits::SinkFails))
        {
            Expect(sink.pieces <= 3, "nothing is written after the sink ended the render");
        }
        if (!stops)
        {
            Compare(expected, result, sink.text, "a render to a sink gives the output of a plain one");
        }
    }

    // On a fiber, suspended at each of its first pieces, with plain renders of the same template between them
    void RenderSuspended(const std::optional<String>& expected) const
    {
        using jinja2cpp_fiber::Fiber;
        if (!Fiber::Available())
        {
            return;
        }
        struct Dropped
        {
        };
        std::optional<jinja2::Result<void, CharT>> result;
        bool dropped = false;
        Fiber* running = nullptr;
        PieceSink<CharT> sink([&running, &dropped, pieces = 0]() mutable {
            if (++pieces <= 3)
            {
                running->Suspend();
            }
            if (dropped)
            {
                throw Dropped();
            }
        });
        Fiber fiber([&] {
            jinja2::RenderSuspension suspension;
            suspension.stackLow = running->StackLow();
            suspension.stackSize = running->StackSize();
            auto options = Options();
            options.suspension = &suspension;
            result = m_tpl->RenderTo(sink, MakeEmbedContext(), options);
        });
        running = &fiber;
        fiber.Resume();
        for (int turns = 0; !fiber.Finished(); ++turns)
        {
            if (turns == 0)
            {
                (void)Render();
            }
            dropped = turns == 2 && Has(call_bits::CancelSuspended);
            fiber.Resume();
        }
        if (!result)
        {
            Broken("a suspended render ends");
        }
        (void)AbortOnContractViolation(*result);
        if (!dropped && !Has(call_bits::CancelSuspended))
        {
            Compare(expected, *result, sink.text, "a suspended render gives the output of a plain one");
        }
    }

    static jinja2::Value CallExport(const jinja2::UserCallable& callable)
    {
        (void)jinja2::MacroAttributes(callable);
        (void)jinja2::DescribeLentCallable(callable);
        jinja2::UserCallableParams params;
        params.extraPosArgs = jinja2::ValuesList{ 1, "<arg>" };
        params.extraKwArgs = jinja2::ValuesMap{};
        params.paramsParsed = true;
        try
        {
            return jinja2::CallModuleMacro(callable, params, {});
        }
        catch (const std::bad_alloc&)
        {
            throw;
        }
        catch (const std::exception& error) // the call reports a failure to its host as an exception
        {
            Expect(std::string_view(error.what()).find(" violated: ") == std::string_view::npos, "an engine contract holds in a module's macro");
            return {};
        }
    }

    // The module's exports called and rendered, before or after the template and its environment are gone
    void UseModule(const std::optional<String>& expected)
    {
        jinja2::ModuleOptions moduleOptions;
        moduleOptions.exports = Has(call_bits::ModuleObjects) ? jinja2::ModuleExports::Objects : jinja2::ModuleExports::Copies;
        auto module = m_tpl->MakeModule(MakeEmbedContext(), Options(), moduleOptions);
        const bool made = AbortOnContractViolation(module);
        // An export may be nested too deep to copy where the output is not (docs/tasks/0418, 0748)
        if (made || module.error().GetCode() != jinja2::ErrorCode::RecursionLimitExceeded)
        {
            Compare(expected, module, made ? module->body : String(), "the body of a module is the output of a render");
        }
        if (Has(call_bits::CallLate))
        {
            m_tpl.reset();
            m_env.reset();
        }
        if (!made)
        {
            return;
        }
        // Exports and results go into a render of another environment, with the module they came from gone
        jinja2::ValuesList values;
        for (auto& [name, value] : std::exchange(module->exports, {}))
        {
            if (values.size() >= 16)
            {
                break;
            }
            if (const auto* callable = value.template GetIf<jinja2::UserCallable>())
            {
                values.push_back(CallExport(*callable));
            }
            values.push_back(std::move(value));
        }
        const auto user = MakeEnv();
        static const std::string print = "{% for i in range(16) %}{{ v[i] }}{{ v[i](1) if v[i] is callable }}{% endfor %}";
        jinja2::BasicTemplate<CharT> printer(user.get());
        if (AbortOnContractViolation(printer.Load(WithDelimiters<CharT>(print, DelimitersOf(m_settingsByte)))))
        {
            (void)AbortOnContractViolation(printer.RenderAsString({ { "v", std::move(values) } }));
        }
    }

    std::uint8_t m_settingsByte;
    std::uint8_t m_config;
    std::uint8_t m_call;
    String m_source;
    std::unique_ptr<jinja2::TemplateEnv> m_env;
    std::unique_ptr<jinja2::BasicTemplate<CharT>> m_tpl;
};

// Whether the ASCII template may make a lone surrogate, by an escape or `%c`, which a narrow and a wide template hold
// differently on purpose (docs/release-2.0.md, task 0106)
template<typename CharT>
bool MayMakeSurrogate(const std::basic_string<CharT>& source)
{
    const std::string text(source.begin(), source.end());
    return text.find("\\u") != std::string::npos || text.find("\\U") != std::string::npos || text.find("format") != std::string::npos || text.find("c'") != std::string::npos
           || text.find("c\"") != std::string::npos;
}

template<typename CharT>
void Run(std::uint8_t settingsByte, std::uint8_t config, std::uint8_t call, const std::basic_string<CharT>& source)
{
    EmbedRun<CharT> run(settingsByte, config, call, source);
    if (!run.Load())
    {
        return;
    }
    auto expected = run.Render();
    if (expected && run.Render() != expected)
    {
        expected.reset();
    }
    using Other = std::conditional_t<std::is_same_v<CharT, char>, wchar_t, char>;
    if (expected && std::all_of(source.begin(), source.end(), [](CharT ch) { return ch > 0 && ch < 0x80; }) && !MayMakeSurrogate(source))
    {
        EmbedRun<Other> other(settingsByte, config, call, std::basic_string<Other>(source.begin(), source.end()));
        Expect(other.Load(), "a template loads in both character types");
        if (const auto output = other.Render())
        {
            Expect(jinja2::ConvertString<std::string>(*output) == jinja2::ConvertString<std::string>(*expected), "both character types give one output");
        }
    }
    run.RunRest(expected);
}
} // namespace

void FuzzEmbed(const std::uint8_t* data, std::size_t size)
{
    if (size < 3 || size > MaxInputSize)
    {
        return;
    }
    // The renders of one input are compared, and a repr prints an address (docs/tasks/0641)
    jinja2::UseStableAddressesForTesting();
    if ((data[0] & settings_byte::Wide) != 0)
    {
        Run(data[0], data[1], data[2], DecodeUtf8(data + 3, size - 3));
    }
    else
    {
        Run(data[0], data[1], data[2], std::string(reinterpret_cast<const char*>(data) + 3, size - 3));
    }
}

} // namespace jinja2_fuzz
