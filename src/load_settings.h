#ifndef JINJA2CPP_SRC_LOAD_SETTINGS_H
#define JINJA2CPP_SRC_LOAD_SETTINGS_H

#include "dialect.h"
#include "internal_value.h"
#include "prompt_escape.h"
#include "recursion_guard.h"
#include "sandbox_policy.h"

#include <jinja2cpp/big_int_backend.h>
#include <jinja2cpp/prompt.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template_env.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
// The default globals of every render, looked up after the environment's (global_functions.cpp)
extern const InternalValueMap& GetBuiltinGlobals(const Settings::Extensions& extensions);

namespace detail
{

// Delimiters and line prefixes from Settings, in the character type of a template
template<typename CharT>
struct Delimiters
{
    using string_t = std::basic_string<CharT>;

    // The begin delimiters the splitter tries at a position. The values are the splitter's match types
    // (TemplateParser::RM_*), so a match is made without a lookup
    enum class Begin : unsigned char
    {
        Var = 1,
        Block = 7,
        Comment = 9,
        LineStatement = 11,
        LineComment = 13
    };

    explicit Delimiters(const Settings& setts)
        : varBegin(Delimiter(setts.variableStartString, "{{"))
        , varEnd(Delimiter(setts.variableEndString, "}}"))
        , blockBegin(Delimiter(setts.blockStartString, "{%"))
        , blockEnd(Delimiter(setts.blockEndString, "%}"))
        , commentBegin(Delimiter(setts.commentStartString, "{#"))
        , commentEnd(Delimiter(setts.commentEndString, "#}"))
        , lineStatement(ConvertString<string_t>(setts.lineStatementPrefix))
        , lineComment(ConvertString<string_t>(setts.lineCommentPrefix))
    {
        // Jinja2 sorts the rules by length and then by token name, both descending
        begins.emplace_back(Begin::Var, &Delimiters::varBegin);
        if (!lineStatement.empty())
        {
            begins.emplace_back(Begin::LineStatement, &Delimiters::lineStatement);
        }
        if (!lineComment.empty())
        {
            begins.emplace_back(Begin::LineComment, &Delimiters::lineComment);
        }
        begins.emplace_back(Begin::Comment, &Delimiters::commentBegin);
        begins.emplace_back(Begin::Block, &Delimiters::blockBegin);
        std::stable_sort(begins.begin(), begins.end(), [this](auto& lhs, auto& rhs) { return (this->*lhs.second).size() > (this->*rhs.second).size(); });
        if (lineStatement.empty() && lineComment.empty())
        {
            for (const auto* begin : { &varBegin, &blockBegin, &commentBegin })
            {
                if (tagStarts.find(begin->front()) == string_t::npos)
                {
                    tagStarts.push_back(begin->front());
                }
            }
        }
    }

    string_t varBegin;
    string_t varEnd;
    string_t blockBegin;
    string_t blockEnd;
    string_t commentBegin;
    string_t commentEnd;
    string_t lineStatement;
    string_t lineComment;
    // Begin delimiters in the order Jinja2 tries them at one position: longest first
    std::vector<std::pair<Begin, string_t Delimiters::*>> begins;
    // The distinct first characters of the begin delimiters, or empty when line statement or
    // line comment prefixes are set (they can start at any line start or space)
    string_t tagStarts;

private:
    static string_t Delimiter(const std::string& value, const char* defaultValue)
    {
        return ConvertString<string_t>(value.empty() ? std::string(defaultValue) : value);
    }
};

// The settings a template is loaded and rendered with, and what Load derives from them. Immutable once made, so the
// templates of one environment share one copy for as long as the environment's settings stay the same
// (TemplateEnvImpl::GetLoadSettings), instead of each copying the settings and rebuilding the delimiters
struct LoadSettings
{
    explicit LoadSettings(const Settings& setts,
                          const BigIntBackend* backend = nullptr,
                          Dialect templateDialect = Dialect::Jinja2,
                          std::shared_ptr<const std::vector<std::string>> safeParams = nullptr,
                          std::shared_ptr<const JoinPathFunction> joinPathFn = nullptr)
        : settings(setts)
        , narrow(setts)
        , wide(setts)
#ifdef JINJA2CPP_WITH_BIGINT_BOOST
        , hasRenderLimits(jinja2::HasRenderLimits(setts.limits))
#else
        , hasRenderLimits(jinja2::HasRenderLimits(setts.limits) || backend != nullptr)
#endif
        , dialect(templateDialect == Dialect::Jinja2 && setts.immutableContainers ? Dialect::ImmutableSandbox : templateDialect)
        , environmentDialect(templateDialect)
        , bigIntBackend(backend)
        , sandboxPolicy(setts.sandboxPolicy ? MakeEngineSandboxPolicy(setts.sandboxPolicy) : nullptr)
        , promptEscaper(AutoescapePromptEscaper(settings))
        , promptSafeParams(std::move(safeParams))
        , joinPath(std::move(joinPathFn))
    {
    }

    template<typename CharT>
    [[nodiscard]] const Delimiters<CharT>& GetDelimiters() const
    {
        if constexpr (std::is_same_v<CharT, char>)
        {
            return narrow;
        }
        else
        {
            return wide;
        }
    }

    Settings settings;
    Delimiters<char> narrow;
    Delimiters<wchar_t> wide;
    // Whether a render has a limit of its own to install (RenderLimitsScope): the Load-time limits aside, one of
    // settings.limits differs from the defaults, or (outside a -DJINJA2CPP_WITH_BIGINT=boost build, where every
    // template has one and RenderLimitsScope swaps just the pointer, docs/tasks/0272) the template has a backend
    bool hasRenderLimits;
    // What a preset changed besides the settings (ConfigureForChatTemplates), or Settings::immutableContainers
    Dialect dialect;
    // The dialect the environment set (TemplateEnvImpl::SetDialect), without Settings::immutableContainers: what the
    // next LoadSettings of the environment starts from
    Dialect environmentDialect;
    // The big-integer arithmetic the template's renders use (TemplateEnv::SetBigIntBackend); null for none
    const BigIntBackend* bigIntBackend;
    // The sandbox of templates loaded with these settings (src/sandbox_policy.h): a bridge over Settings::sandboxPolicy,
    // null for none
    std::shared_ptr<const IEngineSandboxPolicy> sandboxPolicy;
    // The escaper of AutoescapeMode::Prompt, null in HTML mode: chosen once here, and a render reads it through its
    // callback (docs/tasks/0358). Points into settings.promptEscaper, or to the one without patterns
    const PromptEscaperImpl* promptEscaper;
    // The params whose strings a render marks prompt-safe (ChatTemplateOptions::promptSafeParams, docs/tasks/0394), as
    // the environment set them: null for none. Marked only in prompt mode (promptEscaper set)
    std::shared_ptr<const std::vector<std::string>> promptSafeParams;
    // TemplateEnv::SetJoinPath's function, null for none (docs/tasks/0410)
    std::shared_ptr<const JoinPathFunction> joinPath;
    // The names a render marks: none outside prompt mode
    [[nodiscard]] const std::vector<std::string>* PromptSafeParamsToMark() const noexcept { return promptEscaper ? promptSafeParams.get() : nullptr; }
    // The default globals of the settings' extensions (GetBuiltinGlobals), chosen by the first render and kept for the
    // next, which then pay a load for them, not a call (docs/tasks/0164). Not chosen here: building them before the
    // first template is loaded changes the heap every later Load allocates from
    [[nodiscard]] const InternalValueMap* BuiltinGlobals() const
    {
        // Acquire: a thread that finds the pointer another stored also sees the maps it points to built
        const auto* chosen = m_builtinGlobals.load(std::memory_order_acquire);
        return chosen ? chosen : ChooseBuiltinGlobals();
    }

private:
    // Renders on other threads may choose them at once: each stores the same pointer, released after the static that
    // built the maps. Throws std::bad_alloc when the first call builds them
    JINJA2CPP_NOINLINE const InternalValueMap* ChooseBuiltinGlobals() const
    {
        const auto* chosen = &GetBuiltinGlobals(settings.extensions);
        m_builtinGlobals.store(chosen, std::memory_order_release);
        return chosen;
    }
    mutable std::atomic<const InternalValueMap*> m_builtinGlobals{ nullptr };
};

using LoadSettingsPtr = std::shared_ptr<const LoadSettings>;

// For templates made without an environment
const LoadSettingsPtr& DefaultLoadSettings();

} // namespace detail
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_LOAD_SETTINGS_H
