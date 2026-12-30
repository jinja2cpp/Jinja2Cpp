#ifndef JINJA2CPP_SRC_TEMPLATE_IMPL_H
#define JINJA2CPP_SRC_TEMPLATE_IMPL_H

#include "borrowed_cells.h"
#include "call_stop.h"
#include "contracts.h"
#include "cycle_collector.h"
#include "error_boundary.h"
#include "expression_evaluator.h"
#include "expression_parser.h"
#include "generation_tracker.h"
#include "host_views.h"
#include "internal_value.h"
#include "json_reader.h"
#include "load_settings.h"
#include "make_unexpected.h"
#include "node_arena.h"
#include "params_table.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "render_failure.h"
#include "render_suspension.h"
#include "render_workspace.h"
#include "small_vector.h"
#include "statements.h"
#include "template_env_impl.h"
#include "template_parser.h"
#include "template_slots.h"
#include "thread_annotations.h"
#include "undefined.h"
#include "value_visitors.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/sandbox_policy.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/value.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <forward_list>
#include <functional>
#include <memory>
#include <new>
#include <optional>
#include <random>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <nonstd/expected.hpp>

#include <list>
#include <string>
#include <type_traits>
#include <unordered_map>

namespace jinja2
{
inline namespace v2
{

// Marks a render running on the thread for its whole scope: a Load meanwhile keeps the template
// it replaces in the thread's workspace (RenderWorkspace::Retire, docs/tasks/0321)
class RenderScope
{
public:
    JINJA2CPP_ALWAYS_INLINE RenderScope() noexcept { RenderWorkspace::BeginRender(); }
    JINJA2CPP_ALWAYS_INLINE ~RenderScope() { RenderWorkspace::EndRender(); }
    RenderScope(const RenderScope&) = delete;
    RenderScope(RenderScope&&) = delete;
    RenderScope& operator=(const RenderScope&) = delete;
    RenderScope& operator=(RenderScope&&) = delete;
};

// The maps a RenderWorkspace lends a render, returned emptied when they go out of scope
class WorkspaceMaps
{
public:
    WorkspaceMaps()
        : m_workspace(RenderWorkspace::ForThisThread())
        , m_maps(m_workspace.LendMaps())
    {
    }
    // Forced: GCC sometimes keeps this out of line in Render, which costs a call on every render
    JINJA2CPP_ALWAYS_INLINE ~WorkspaceMaps() { m_workspace.ReturnMaps(m_maps); }
    WorkspaceMaps(const WorkspaceMaps&) = delete;
    WorkspaceMaps(WorkspaceMaps&&) = delete;
    WorkspaceMaps& operator=(const WorkspaceMaps&) = delete;
    WorkspaceMaps& operator=(WorkspaceMaps&&) = delete;

    [[nodiscard]] ParamsTable& Params() const { return m_maps.params; }
    [[nodiscard]] std::vector<std::pair<std::string, Value>>& GenericValues() const { return m_maps.genericValues; }
    [[nodiscard]] InternalValueMap& TopScope() const { return m_maps.topScope; }
    [[nodiscard]] RenderWorkspace& Workspace() const { return m_workspace; }

private:
    RenderWorkspace& m_workspace;
    RenderWorkspace::RenderMaps& m_maps;
};

// The globals converted last on this thread
inline std::unique_ptr<const GlobalsSnapshot>& ThreadGlobalsSnapshot()
{
    return RenderWorkspace::ForThisThread().Globals();
}

// GetGlobalsSnapshot when the thread's snapshot is not the one to read: out of line
JINJA2CPP_NOINLINE inline const GlobalsSnapshot* ConvertGlobalsSnapshot(RenderWorkspace& workspace, detail::TemplateEnvImpl& env, std::uint64_t generation, RenderWorkspace::RunningGlobals& self)
{
    auto& cached = workspace.Globals();
    // A render started inside another of the same environment shares its snapshot, with the
    // globals that one changed in place, as Jinja2's renders share the globals' objects: the
    // outer render no longer caches it (GlobalScopeWritten), and its adapters of the globals
    // stay attached to its cells while this one runs (docs/tasks/0211, 0324). An entry without
    // a collector has not started: it shares nothing
    for (const auto* running = self.outer; running; running = running->outer)
    {
        if (running->collector && running->globals && running->globals->generation == generation)
        {
            self.globals = running->globals;
            return self.globals;
        }
    }
    auto snapshot = std::make_unique<GlobalsSnapshot>();
    {
        const detail::ReaderLock lock(env.guard);
        snapshot->generation = env.globalsGeneration.load(std::memory_order_relaxed);
        snapshot->source = env.globalValues;
    }
    // The values keep the map: a host callable or a value the template made may keep one
    // after the global is replaced and this snapshot goes. The snapshot outlives the render
    {
        const UncountedMemoryScope uncounted;
        for (const auto& [name, value] : *snapshot->source)
        {
            snapshot->values[name] = LendGlobal(value, snapshot->source);
        }
    }
    // The render reads the new snapshot before the old one is disposed of: a destructor in it may render, and
    // drop ours from the cache, which then comes to this render (RenderWorkspace::DropGlobals)
    auto old = std::exchange(cached, std::move(snapshot));
    self.globals = cached.get();
    workspace.GlobalsConverted();
    workspace.DropGlobals(std::move(old));
    return self.globals;
}
// The globals of `env` for a render on this thread (`workspace`): converted again only when they
// changed since the last render here, or a render changed one in place. `self` is the render's entry in
// the running chain, which must already be registered (RenderWorkspace::SetRunning): the render reads the
// snapshot through a plain pointer, and a render it starts, or a host callable that renders, may make the
// cache drop it, which then hands it to the outermost reader in the chain. A render that attached a global
// to one of its cells keeps its snapshot; one it starts with the same environment and generation reads that
// snapshot, and a later one converts its own. The hit is inline (docs/tasks/0513): forced for GCC,
// which keeps it out of line otherwise; MSVC refuses __forceinline here (C4714, /WX)
#ifdef _MSC_VER
#define JINJA2CPP_SNAPSHOT_INLINE inline
#else
#define JINJA2CPP_SNAPSHOT_INLINE JINJA2CPP_ALWAYS_INLINE
#endif
JINJA2CPP_SNAPSHOT_INLINE const GlobalsSnapshot* GetGlobalsSnapshot(RenderWorkspace& workspace, detail::TemplateEnvImpl& env, RenderWorkspace::RunningGlobals& self)
{
    const auto& cached = workspace.Globals();
    const auto generation = env.globalsGeneration.load(std::memory_order_acquire);
    if (JINJA2CPP_CELL_UNLIKELY(workspace.IsGlobalAttached() || !cached || cached->generation != generation))
    {
        return ConvertGlobalsSnapshot(workspace, env, generation, self);
    }
    self.globals = cached.get();
    return self.globals;
}

// The collector of the outermost render running on this thread whose snapshot of the globals is
// `globals`: a render that shares it (GetGlobalsSnapshot) keeps there what its values need, as a
// value it stores in a global can outlive it there (CycleCollector::KeepTree, docs/tasks/0481).
// Null for a render that runs inside no other one, or that reads globals of its own
inline CycleCollector* SharedSnapshotKeeper(const RenderWorkspace::RunningGlobals& self, const GlobalsSnapshot* globals) noexcept
{
    CycleCollector* keeper = nullptr;
    for (const auto* running = self.outer; running; running = running->outer)
    {
        if (running->collector && running->globals == globals)
        {
            keeper = running->collector;
        }
    }
    return keeper;
}

// A host Value as a value the template owns, copied and converted by value, so that a value it
// is stored in never refers to the host's (template_module.cpp)
// With `generic`, a GenericList or GenericMap as a list or dict of its items, which the host may free once a render
// nested in another one returns (docs/tasks/0524)
// `self` is the module (TemplateModuleState) the value is an argument of: an object of its own that it exported (ModuleObjectView)
// is the object itself, or a copy of it in a list or dict
InternalValue OwnedArgument(const Value& value, bool generic = false, const void* self = nullptr);

class ITemplateImpl
{
public:
    virtual ~ITemplateImpl() = default;
};

namespace detail
{
// The process-wide list of templates replaced during their own first Load
// (TemplateImpl::KeepWhileLoading): adds one, and takes the one at `impl` out
void KeepTemplateWhileLoading(std::shared_ptr<const ITemplateImpl> impl);
[[nodiscard]] std::shared_ptr<const ITemplateImpl> TakeTemplateKeptWhileLoading(const ITemplateImpl* impl) noexcept;
} // namespace detail

template<typename U>
struct TemplateLoader;

template<>
struct TemplateLoader<char>
{
    static auto Load(const std::string& fileName, TemplateEnv* env)
    {
        return env->LoadTemplate(fileName);
    }
};

template<>
struct TemplateLoader<wchar_t>
{
    static auto Load(const std::string& fileName, TemplateEnv* env)
    {
        return env->LoadTemplateW(fileName);
    }
};

template<typename ErrorTpl1, typename ErrorTpl2>
struct ErrorConverter;

template<typename CharT1, typename CharT2>
struct ErrorConverter<BasicErrorInfo<CharT1>, BasicErrorInfo<CharT2>>
{
    static BasicErrorInfo<CharT1> Convert(const BasicErrorInfo<CharT2>& srcError)
    {
        typename BasicErrorInfo<CharT1>::Data errorData;
        errorData.code = srcError.GetCode();
        errorData.srcLoc = srcError.GetErrorLocation();
        errorData.locationDescr = ConvertString<std::basic_string<CharT1>>(srcError.GetLocationDescr());
        errorData.relatedLocs = srcError.GetRelatedLocations();
        errorData.extraParams = srcError.GetExtraParams();
        errorData.exception = srcError.GetException();

        return BasicErrorInfo<CharT1>(std::move(errorData));
    }
};

template<typename CharT>
struct ErrorConverter<BasicErrorInfo<CharT>, BasicErrorInfo<CharT>>
{
    static BasicErrorInfo<CharT> Convert(const BasicErrorInfo<CharT>& srcError)
    {
        return srcError;
    }
};

template<typename CharT>
inline bool operator==(const MetadataInfo<CharT>& lhs, const MetadataInfo<CharT>& rhs)
{
    if (lhs.metadata != rhs.metadata)
    {
        return false;
    }
    if (lhs.metadataType != rhs.metadataType)
    {
        return false;
    }
    if (lhs.location != rhs.location)
    {
        return false;
    }
    return true;
}

template<typename CharT>
inline bool operator!=(const MetadataInfo<CharT>& lhs, const MetadataInfo<CharT>& rhs)
{
    return !(lhs == rhs);
}

inline bool operator==(const TemplateEnv& lhs, const TemplateEnv& rhs)
{
    return detail::TemplateEnvAccess::GetImpl(lhs)->IsEqual(*detail::TemplateEnvAccess::GetImpl(rhs));
}
inline bool operator!=(const TemplateEnv& lhs, const TemplateEnv& rhs)
{
    return !(lhs == rhs);
}

inline bool operator==(const SourceLocation& lhs, const SourceLocation& rhs)
{
    if (lhs.fileName != rhs.fileName)
    {
        return false;
    }
    if (lhs.line != rhs.line)
    {
        return false;
    }
    if (lhs.col != rhs.col)
    {
        return false;
    }
    return true;
}
inline bool operator!=(const SourceLocation& lhs, const SourceLocation& rhs)
{
    return !(lhs == rhs);
}

// The state the macros of a Template::MakeModule module share (template_module.cpp)
template<typename CharT>
struct TemplateModuleState;

template<typename CharT>
class TemplateImpl
    : public ITemplateImpl
    // A render nested in another one keeps its template alive past its end (CycleCollector::KeepTree)
    , public std::enable_shared_from_this<TemplateImpl<CharT>>
{
public:
    using ThisType = TemplateImpl<CharT>;
    using CharType = CharT;

    explicit TemplateImpl(TemplateEnv* env)
        : m_envHandle(detail::TemplateEnvAccess::MakeHandle(env))
        , m_env(env ? &m_envHandle : nullptr)
        , m_settings(env ? detail::TemplateEnvAccess::GetImpl(*env)->GetLoadSettings() : detail::DefaultLoadSettings())
    {
    }
    // An empty template with the environment and settings of `prototype`, for BasicTemplate::Load
    // to parse into: a Load never changes a tree that copies, the cache, renders or modules hold
    explicit TemplateImpl(const TemplateImpl& prototype, std::nullptr_t /*empty*/)
        : m_envHandle(detail::TemplateEnvAccess::MakeHandle(prototype.m_env))
        , m_env(prototype.m_env ? &m_envHandle : nullptr)
        , m_settings(prototype.m_settings)
    {
    }

    // The root of the tree, resolved through Nodes()
    [[nodiscard]] NodeRef<TemplateRenderer> GetRenderer() const { return m_renderer; }
    // Whether the template, or a parent it extends, may read a `loop` it does not bind itself
    // (an include of it must hide the including loop)
    [[nodiscard]] bool MayReadLoop() const { return m_mayReadLoop; }
    // The name `self` prints: the one the template was loaded with, empty (None) without one
    [[nodiscard]] std::string_view SelfName() const { return m_isNamed ? std::string_view(m_templateName) : std::string_view(); }
    [[nodiscard]] const ArenaView& Nodes() const { return m_nodes.View(); }
    auto GetTemplateName() const {};

    // Parses into fresh state and replaces the loaded template only if parsing succeeds: the tree
    // points into its source, so a failed Load keeps the previous source, tree and name together
    // The Load overloads check the size before they copy or read the whole source
    [[nodiscard]] bool SourceTooLong(std::size_t size) const
    {
        const auto maxSize = m_settings->settings.limits.maxTemplateSize;
        return maxSize != 0 && size > maxSize;
    }
    [[nodiscard]] BasicErrorInfo<CharT> SourceTooLongError(const std::string& tplName) const
    {
        typename BasicErrorInfo<CharT>::Data errorData;
        errorData.code = ErrorCode::ResourceLimitExceeded;
        errorData.srcLoc.col = 1;
        errorData.srcLoc.line = 1;
        errorData.srcLoc.fileName = tplName.empty() ? std::string("noname.j2tpl") : tplName;
        errorData.extraParams.push_back(
            Value("the template's source is longer than " + std::to_string(m_settings->settings.limits.maxTemplateSize) + " characters"));
        errorData.extraParams.push_back(Value(std::string("maxTemplateSize")));
        return BasicErrorInfo<CharT>(errorData);
    }

    // Keeps the template `impl` holds alive while its first Load runs, when host code that Load
    // called (an autoescape selector) is about to replace it: a Load of the same template, on this
    // thread or one it joins, or an assignment to it. A process-wide list holds it, so that neither
    // the thread nor the object that held it decides when it goes (docs/tasks/0517, 0522). Only
    // the rare replace of a loading template pays for it; a first Load checks a flag
    static void KeepWhileLoading(const std::shared_ptr<ITemplateImpl>& impl)
    {
        if (auto* loading = static_cast<TemplateImpl*>(impl.get()); loading && loading->m_loading && !loading->m_keptWhileLoading)
        {
            detail::KeepTemplateWhileLoading(impl);
            loading->m_keptWhileLoading = true;
        }
    }
    // Whether the first Load of this template runs: a Load from host code it calls is nested in it
    [[nodiscard]] bool Loading() const noexcept { return m_loading; }
    // Whether host code replaced this template while its first Load ran (KeepWhileLoading)
    [[nodiscard]] bool KeptWhileLoading() const noexcept { return m_keptWhileLoading; }
    // Takes the reference KeepWhileLoading made, once the Load returned: the template goes with
    // the reference the caller drops, after the caller is done with it
    [[nodiscard]] std::shared_ptr<const ITemplateImpl> TakeKeptWhileLoading() noexcept
    {
        m_keptWhileLoading = false;
        return detail::TakeTemplateKeptWhileLoading(this);
    }

    std::optional<BasicErrorInfo<CharT>> Load(std::basic_string<CharT> tpl, std::string tplName) // NOLINT(readability-function-cognitive-complexity): score 29, kept whole (task 0600)
    {
        if (SourceTooLong(tpl.size()))
        {
            return SourceTooLongError(tplName);
        }
        // The first Load of a template parses into m_source, where the source stays: the tree points
        // into it, and a short source is in the string itself, which a move would copy. A Load while
        // that one runs (host code it calls loads the same template) or after it, which only a test
        // reaches in place, parses into a string of its own on the heap, as every Load did before 0515
        const bool inlineSource = !m_loading && !m_hasSource;
        std::unique_ptr<std::basic_string<CharT>> spilled;
        if (!inlineSource)
        {
            spilled = std::make_unique<std::basic_string<CharT>>(std::move(tpl));
        }
        auto& source = inlineSource ? m_source : *spilled;
        // Marks the first Load as running, and empties m_source again if it fails
        struct InlineLoadScope
        {
            InlineLoadScope(TemplateImpl& impl, bool active)
                : self(impl)
                , owns(active)
            {
                if (owns)
                {
                    self.m_loading = true;
                }
            }
            InlineLoadScope(const InlineLoadScope&) = delete;
            InlineLoadScope& operator=(const InlineLoadScope&) = delete;
            InlineLoadScope(InlineLoadScope&&) = delete;
            InlineLoadScope& operator=(InlineLoadScope&&) = delete;
            ~InlineLoadScope()
            {
                if (owns)
                {
                    self.m_loading = false;
                    if (!loaded)
                    {
                        std::basic_string<CharT>().swap(self.m_source);
                    }
                }
            }
            TemplateImpl& self;
            bool owns;
            bool loaded = false;
        } scope(*this, inlineSource);
        if (inlineSource)
        {
            m_source = std::move(tpl); // NOLINT(bugprone-use-after-move): the earlier move runs when !inlineSource and this one when inlineSource, one const bool
        }
        NormalizeTemplateNewlines(source, m_settings->settings.keepTrailingNewline);
        using namespace std::string_literals;
        const bool isNamed = !tplName.empty();
        std::string name = isNamed ? std::move(tplName) : "noname.j2tpl"s;
        NodeArena nodes;
        bool selectedAutoescape = false;
        // Whatever parsing throws, except std::bad_alloc, becomes the error: the template that was loaded before stays.
        // The checks of the tree's handles (NodeRefChecks) in Seal fail only on a bug in the parser.
        try
        {
            TemplateParser<CharT> parser(&source, *m_settings, m_env, name, nodes);
            // Jinja2 passes None for a template from a string. A selector that throws fails the Load
            // as host code, whatever it throws (an ErrorInfo too)
            if (const auto& selector = m_settings->settings.autoescapeSelector)
            {
                bool autoescape = false;
                try
                {
                    autoescape = selector(isNamed ? name : std::string());
                }
                catch (...)
                {
                    return detail::HostExceptionToError<CharT>(name);
                }
                parser.SetAutoescape(autoescape);
                selectedAutoescape = autoescape;
            }

            // The operators the sandbox intercepts, asked once per Load: the template keeps the nodes made for them
            SandboxOperatorSet intercepted = 0;
            if (const auto* sandbox = m_settings->sandboxPolicy.get())
            {
                try
                {
                    intercepted = sandbox->InterceptedOperators();
                }
                catch (...)
                {
                    return detail::HostExceptionToError<CharT>(name);
                }
            }

            const ParseLimitsScope parseLimits(m_settings->settings.limits, m_settings->dialect, m_settings->sandboxPolicy != nullptr, intercepted);
            auto parseResult = parser.Parse();
            if (!parseResult)
            {
                return parseResult.error()[0];
            }

            // Only a template with a subscript by a tuple of slices has fold checks, which need the
            // sealed tree, and the parse's state for the error: such a template holds both at once
            const auto* foldChecks = parser.GetFoldChecks();
            if (!foldChecks)
            {
                parser.ReleaseParseState();
            }
            // Its fields are set once the Load succeeds
            nodes.SetOrigin(&m_origin);
            auto sealed = parser.HasFoldNodes() ? parser.SealWithFoldNodes(*parseResult) : nodes.Seal(*parseResult);
            if (foldChecks)
            {
                if (auto error = FailedFoldError(parser, *foldChecks, sealed.View()))
                {
                    return error;
                }
            }
            auto convertedTexts = parser.TakeConvertedTexts();
            m_nodes = std::move(sealed);
            m_renderer = *parseResult;
            m_mayReadLoop = m_nodes[m_renderer].MayReadLoop();
            m_convertedTexts = std::move(convertedTexts);
            // Most templates have no metadata block, and neither had the one they replace: nothing to move
            if (parser.HasMetadata() || !m_metadataInfo.location.fileName.empty())
            {
                m_metadataInfo = parser.TakeMetadataInfo();
            }
        }
        catch (...)
        {
            return detail::CurrentExceptionToError<CharT>(name);
        }
        // The tree that pointed into the other source is gone
        scope.loaded = true;
        if (inlineSource)
        {
            m_spilledSource.reset();
            m_hasSource = true;
        }
        else
        {
            m_spilledSource = std::move(spilled);
        }
        // Last: the parser refers to the name
        m_templateName = std::move(name);
        m_isNamed = isNamed;
        m_selectedAutoescape = selectedAutoescape;
        m_origin.source = &source;
        m_origin.name = &m_templateName;
        m_origin.isWide = std::is_same_v<CharT, wchar_t>;
        m_origin.isNamed = isNamed;
        ResetMetadataCache();
        return std::optional<BasicErrorInfo<CharT>>();
    }

    // The first of `checks` that fails on the sealed tree `nodes`, or checks.size() (FoldCheck,
    // docs/tasks/0471): Jinja2 folds when it compiles, so the folds are evaluated in a context of
    // their own, with no values, in the template's settings
    // The error of the first of `checks` that fails, else none, and the parse's state released.
    // Out of line, as Load is: few templates have checks
    JINJA2CPP_NOINLINE std::optional<BasicErrorInfo<CharT>> FailedFoldError(TemplateParser<CharT>& parser, const std::vector<FoldCheck>& checks, const ArenaView& nodes) const
    {
        if (const auto [failed, result] = FailedFold(checks, nodes); failed < checks.size())
        {
            return parser.GetFoldCheckError(checks[failed], result);
        }
        parser.ReleaseParseState();
        return std::nullopt;
    }

    // The index of the first of `checks` that fails, and how, or checks.size()
    std::pair<std::size_t, FoldCheckResult> FailedFold(const std::vector<FoldCheck>& checks, const ArenaView& nodes) const
    {
        if (checks.empty())
        {
            return { 0, FoldCheckResult::Unfolded };
        }
        const InternalValueMap noValues;
        // A fold may compute as much as a render: under the template's limits, or without any FoldBudget's. Inside a
        // render (a host's Load) these limits name that render's collector (RenderLimits::collector), which a fold
        // never keeps a tree for
        // UINT64_MAX steps only counts them (the Python module's poll, PollOnlyLimits): no limit
        auto ownLimits = m_settings->settings.limits;
        ownLimits.maxRenderSteps = ownLimits.maxRenderSteps != UINT64_MAX ? ownLimits.maxRenderSteps : 0;
        const bool budgeted = !HasRenderLimits(ownLimits);
        std::optional<RenderLimitsScope> limitsScope;
        if (!budgeted)
        {
            limitsScope.emplace(&m_settings->settings.limits, m_settings->bigIntBackend);
        }
        RendererCallback callback(this);
        RenderContext context(noValues, noValues, &callback, m_settings->BuiltinGlobals());
        context.SetLookupCache(&LookupCache::ForThisThread());
        context.SetNodes(nodes);
        auto budget = FoldBudget::Limits();
        std::uint64_t pooledSteps = FoldBudget::Steps;
        for (std::size_t index = 0; index != checks.size(); ++index)
        {
            std::optional<RenderLimitsScope> checkScope;
            if (budgeted)
            {
                // Each check has steps of its own, enough for its literals, and the Load's pool
                budget.maxRenderSteps = FoldBudget::CheckSteps + pooledSteps;
                checkScope.emplace(&budget, m_settings->bigIntBackend);
                detail::t_renderLimits.maxIntBits = FoldBudget::IntBits;
                detail::t_renderLimits.bigIntWorkPerStep = FoldBudget::WordProductsPerStep;
            }
            const auto result = FoldCheckPasses(checks[index], context, budgeted);
            if (budgeted)
            {
                const auto taken = detail::StepsTaken();
                pooledSteps -= std::min(pooledSteps, taken > FoldBudget::CheckSteps ? taken - FoldBudget::CheckSteps : 0);
            }
            if (result != FoldCheckResult::Passes)
            {
                return { index, result };
            }
        }
        return { checks.size(), FoldCheckResult::Passes };
    }

    // BasicTemplate::Load of a template another object may hold: parses into a new template with
    // this one's environment and settings, and puts it in place of `impl` only if parsing
    // succeeds. Copies, the environment's cache, renders and modules keep the tree they had, as a
    // Python Template is immutable (docs/tasks/0321). Out of line (template_module.cpp), so that
    // the first Load of a template, which parses in place, pays nothing for it
    static std::optional<BasicErrorInfo<CharT>> LoadReplacing(std::shared_ptr<ITemplateImpl>& impl, std::basic_string<CharT>&& source, std::string&& name);
    // The same for a source the caller has not copied yet: the copy is made out of its path
    static std::optional<BasicErrorInfo<CharT>> LoadReplacing(std::shared_ptr<ITemplateImpl>& impl, std::basic_string_view<CharT> source, std::string&& name);

    // Template::MakeModule: renders the template, which `self` owns, as a module for the host, with the host's
    // globals and poll of `options` when it is not null (template_module.cpp)
    static nonstd::expected<BasicTemplateModule<CharT>, BasicErrorInfo<CharT>> MakeModule(const std::shared_ptr<const TemplateImpl>& self, const ValuesMap& params, const RenderOptions* options = nullptr, const ModuleOptions* module = nullptr);

    // What a render takes besides its params (Template::RenderTo with RenderOptions, docs/tasks/0357 B3)
    struct RenderHooks
    {
        // The host's globals in place of the environment's, converted in the render (RenderOptions::globals)
        const std::shared_ptr<const ValuesMap>* hostGlobals = nullptr;
        // The host's poll (detail::t_hostPoll) for the render, or null to keep the thread's
        const std::function<void()>* poll = nullptr;
        // Where the render records its generation blocks (RenderOptions::generationSpans), or null
        std::vector<GenerationSpan>* generationSpans = nullptr;
        // A sink's Write for each piece of output (RenderOptions::writeEachPiece)
        bool writeEachPiece = false;
        // Where a render that writes each piece says whether the piece is Markup (RenderOptions::pieceIsMarkup), or null
        bool* pieceIsMarkup = nullptr;
        // The stack of a render whose sink may suspend it (RenderOptions::suspension), or null
        const RenderSuspension* suspension = nullptr;
        // The filter policies of the render (RenderOptions::filterPolicies), or null to keep the template's
        const FilterPolicies* filterPolicies = nullptr;
    };

    // The same with the public options: their globals, lent for the render and kept by any value a
    // host keeps (LendGlobal), and their poll
    // Defined in template_render_options.cpp, so that the RenderCore with hooks is not compiled in template.cpp:
    // there it changed what GCC inlines into the ordinary render's ~RenderContext (+14 instructions a render)
    template<typename Target>
    std::optional<BasicErrorInfo<CharT>> RenderWithOptions(Target& os, const ValuesMap& params, const RenderOptions& options) const;

    // Renders with the params of a ValuesMap or a GenericMap, appending to a string or writing to a
    // host's sink. Rendering reads the template only, so several threads may render one template at once.
    template<typename Target, typename ParamsMap>
    std::optional<BasicErrorInfo<CharT>> Render(Target& os, const ParamsMap& params) const
    {
        return RenderCore<false>(os, params, nullptr);
    }

    // The poll of a render with hooks, installed in `scope`, or null
    struct NoPollScope
    {
    };
    static detail::HostPoll InstallPoll(NoPollScope& /*scope*/, const RenderHooks* /*hooks*/) { return nullptr; }
    static detail::HostPoll InstallPoll(std::optional<HostPollScope>& scope, const RenderHooks* hooks)
    {
        if (hooks->poll)
        {
            scope.emplace(hooks->poll);
        }
        return hooks->poll;
    }
    // The globals of a render with hooks, converted into `converted` where the host gave its own, or null
    struct NoGlobals
    {
    };
    static const InternalValueMap* GlobalsOf(NoGlobals& /*converted*/, const RenderHooks* /*hooks*/) { return nullptr; }
    static const InternalValueMap* GlobalsOf(InternalValueMap& converted, const RenderHooks* hooks)
    {
        if (!hooks->hostGlobals)
        {
            return nullptr;
        }
        const auto& host = *hooks->hostGlobals;
        for (const auto& [name, value] : *host)
        {
            converted[name] = LendGlobal(value, host);
        }
        return &converted;
    }
    // The limits a render installs: the template's, or with a poll of its own and none, those that count its steps
    [[nodiscard]] const Settings::Limits* RenderLimitsOf(detail::HostPoll poll) const
    {
        // A poll counts steps even where the template's own limits count none (a big-integer backend alone installs
        // them outside a boost build)
        if (poll && !HasRenderLimits(m_settings->settings.limits))
        {
            return &PollOnlyLimits();
        }
        return m_settings->hasRenderLimits ? &m_settings->settings.limits : nullptr;
    }

    // `hooks` (with hasHooks set) brings the render's own globals and poll (RenderHooks). A
    // separate instantiation, so that the ordinary Render pays nothing for them
    // RenderCore of a render started inside another one: the collector of the outermost render that
    // shares its snapshot of the globals, which now keeps this template; null when none shares it. The
    // render then converts its params as copies (OwnedArgument), so that a value it stores in a global
    // outlives the host's data (SharedSnapshotKeeper, docs/tasks/0481)
    JINJA2CPP_NOINLINE CycleCollector* KeepForOuterRender(const RenderWorkspace::RunningGlobals& self, const GlobalsSnapshot& globals) const
    {
        auto* keeper = SharedSnapshotKeeper(self, &globals);
        if (keeper)
        {
            keeper->KeepNewTree(this->weak_from_this().lock());
        }
        return keeper;
    }
    // Renders the template under a keeper: whether it ends or fails, the closures it stored in a global the outer
    // render may call keep the names they see before its frames go, as Jinja2's do (docs/tasks/0491, 0525). Out of
    // line: a render nests in another rarely. The rethrow is outside the handler (call_stop.h); a capture that fails
    // to allocate throws std::bad_alloc instead of the render's failure
    template<typename Callback>
    JINJA2CPP_NOINLINE void RenderForOuter(OutStream& outStream, RenderContext& context, Callback& callback) const
    {
        const size_t topScopes = context.GetScopesCount();
        bool failed = false;
        try
        {
            m_nodes[m_renderer].RenderNamed(outStream, context, SelfName());
        }
        catch (...)
        {
            failed = true;
            detail::KeepFailure();
        }
        auto failure = failed ? detail::TakeKept() : std::exception_ptr();
        // A failure leaves the scopes of the frames it went out of, in the render's context and in a module's it
        // was importing: they end first
        if (failure)
        {
            context.EndScopesLeftByFailure(topScopes);
            callback.EndModuleScopesLeftByFailure();
        }
        callback.CaptureClosuresForOuter(context);
        if (failure)
        {
            std::rethrow_exception(std::move(failure));
        }
    }

    // Marks prompt-safe the strings of the params the environment names (ChatTemplateOptions::promptSafeParams,
    // docs/tasks/0394), as if the host passed them as Markup. Out of line: few environments name any
    JINJA2CPP_NOINLINE static void MarkPromptSafeParams(const std::vector<std::string>& names, ParamsTable& params)
    {
        for (const auto& name : names)
        {
            if (auto* found = params.FindMutable(name))
            {
                found->SetMarkup();
            }
        }
    }
    // The same for a module's params (MakeModule), which it keeps in a map
    JINJA2CPP_NOINLINE static void MarkPromptSafeParams(const std::vector<std::string>& names, InternalValueMap& params)
    {
        for (const auto& name : names)
        {
            if (auto found = params.find(name); found != params.end())
            {
                found->second.SetMarkup();
            }
        }
    }

    template<bool hasHooks, typename Target, typename ParamsMap>
    std::optional<BasicErrorInfo<CharT>> RenderCore(Target& os, const ParamsMap& params, const RenderHooks* hooks) const // NOLINT(readability-function-cognitive-complexity): score 36, kept whole (task 0600)
    {
        static_assert(std::is_same_v<Target, std::basic_string<CharT>> || std::is_same_v<Target, BasicOutputSink<CharT>>);
        constexpr bool suspendable = hasHooks && std::is_same_v<Target, BasicOutputSink<CharT>>;
        // Before anything else: a render whose sink may suspend it runs with the thread's state of
        // its own, swapped out around each Write (docs/tasks/0457)
        [[maybe_unused]] std::conditional_t<suspendable, std::optional<detail::SuspendedRenderScope>, std::monostate> suspended;
        [[maybe_unused]] std::conditional_t<suspendable, std::optional<detail::DetachingSink<CharT>>, std::monostate> detaching;
        Target* target = &os;
        if constexpr (suspendable)
        {
            if (hooks->suspension)
            {
                suspended.emplace(*hooks->suspension);
                target = &detaching.emplace(os, suspended->State());
            }
        }
        std::optional<BasicErrorInfo<CharT>> normalResult;
        // Ends last, after the error conversion: until then a Load on this thread keeps the
        // template it replaces, which may be this one (docs/tasks/0321)
        const RenderScope renderScope;

        if (!m_renderer)
        {
            typename BasicErrorInfo<CharT>::Data errorData;
            errorData.code = ErrorCode::TemplateNotParsed;
            errorData.srcLoc.col = 1;
            errorData.srcLoc.line = 1;
            errorData.srcLoc.fileName = "<unknown file>";

            return BasicErrorInfo<CharT>(errorData);
        }

        try
        {
            // Before the limits, which start counting the steps to the first poll. Nothing at all for an ordinary render
            std::conditional_t<hasHooks, std::optional<HostPollScope>, NoPollScope> pollScope;
            const auto poll = InstallPoll(pollScope, hooks);
            // Before anything else the render does, the conversion of the params included
            const RenderLimitsScope limitsScope(RenderLimitsOf(poll), m_settings->bigIntBackend);
            // After the limits, so that it ends while they are in place: what it frees then (the copies it kept, the
            // cells, a walk's garbage) credits this render's budget, never that of a render this one interrupted,
            // which did not pay for it (docs/tasks/0646). Before everything else, so that it ends once nothing of the
            // render holds values any more. It also keeps the render's copies of the host's data (docs/tasks/0049)
            CycleCollector cycles;
            // The limits this render installed name its collector (RenderLimits::collector, docs/tasks/0492), also the
            // defaults of a render without limits inside one with them: named after the outer collector they would
            // hide the outer render's budget from a charge to it (a kept tree). A render that installed none leaves
            // the outer render's limits as they are
            if (limitsScope.Installed())
            {
                detail::t_renderLimits.collector = &cycles;
            }
            // Under the limits and in the error boundary, as the params are: a host global may be a big integer past the cap
            std::conditional_t<hasHooks, InternalValueMap, NoGlobals> convertedGlobals;
            const InternalValueMap* hostGlobals = GlobalsOf(convertedGlobals, hooks);
            // The tables of the params and the top scope are lent by the thread's workspace and
            // go back to it, emptied, when the render ends (docs/tasks/0160)
            const WorkspaceMaps maps;
            // The render registers before it takes the snapshot, so that a render its params start (a GenericMap's
            // accessors) sees it as running, with no collector until it starts (docs/tasks/0611)
            RendererCallback callback(this);
            callback.Enter(maps.Workspace());
            const GlobalsSnapshot* const globals = m_env && !hostGlobals ? GetGlobalsSnapshot(maps.Workspace(), *detail::TemplateEnvAccess::GetImpl(*m_env), callback.Running()) : nullptr;
            auto& intParams = maps.Params();
            // A render started inside another one that shares its globals: a value it stores in a
            // global outlives it in the outer render, which keeps this template and copies of the
            // params alive until it ends, as the host may destroy both once this render returns
            // (docs/tasks/0481). Decided before the params are converted, so that they are converted
            // once. One compare for a render that runs inside no other one
            CycleCollector* keeper = nullptr;
            if (JINJA2CPP_CELL_UNLIKELY(callback.Running().outer != nullptr) && globals)
            {
                keeper = KeepForOuterRender(callback.Running(), *globals);
            }
            // The params refer to the host's values and names, or own copies under a keeper
            auto convertParam = [keeper](const Value& value) {
                return JINJA2CPP_CELL_UNLIKELY(keeper != nullptr) ? OwnedArgument(value, true) : visit(visitors::InputValueConvertor(false, true), value.GetData());
            };
            if constexpr (std::is_same_v<ParamsMap, GenericMap>)
            {
                // A GenericMap returns values by copy: they live in the workspace, each with its
                // name, for the render. Reserved first, so that the params' views of the names
                // never see an element move
                auto keys = params.GetKeys();
                intParams.Reserve(keys.size());
                auto& genericValues = maps.GenericValues();
                genericValues.reserve(keys.size());
                for (auto& name : keys)
                {
                    auto value = params.GetValueByName(name);
                    OwnViewsInto(value, name); // the name moves next
                    auto& entry = genericValues.emplace_back(std::move(name), std::move(value));
                    intParams.Add(entry.first, convertParam(entry.second), true);
                }
                JINJA2CPP_ASSERT(genericValues.size() <= keys.size());
            }
            else
            {
                intParams.Reserve(params.size());
                for (const auto& [name, value] : params)
                {
                    intParams.Add(name, convertParam(value), false);
                }
            }
            if (const auto* safeParams = m_settings->PromptSafeParamsToMark(); JINJA2CPP_CELL_UNLIKELY(safeParams))
            {
                MarkPromptSafeParams(*safeParams, intParams);
            }
            callback.Start(cycles);
            if (keeper)
            {
                callback.SetKeeper(keeper);
                cycles.KeepForOuter(keeper);
            }
            // One empty map for the external scope and absent globals: one guard test, not two
            const InternalValueMap& noValues = RenderContext::EmptyScope();
            const InternalValueMap& renderGlobals = hostGlobals ? *hostGlobals : globals ? globals->values
                                                                                         : noValues;
            RenderContext context(noValues,
                                  renderGlobals,
                                  &callback,
                                  m_settings->BuiltinGlobals(),
                                  maps.TopScope(),
                                  &intParams);
            context.SetLookupCache(&LookupCache::ForThisThread());
            context.SetNodes(Nodes());
            // Its closures and `self` may be stored in a global the outer render reads once this one has ended: they
            // keep what they see, as those of an included template do (docs/tasks/0491)
            if (JINJA2CPP_CELL_UNLIKELY(keeper != nullptr))
            {
                context.SetEndsBeforeRender();
                context.NewEvalContext();
            }
            const auto output = BeginOutput(os);
            OutStream outStream(*target);
            // On the render's stack, so that it outlives every use of the callback's pointer to it
            [[maybe_unused]] std::conditional_t<hasHooks, detail::GenerationTracker, std::monostate> tracker;
            // After limitsScope, and gone before it
            [[maybe_unused]] std::conditional_t<hasHooks, std::optional<EachPieceScope>, std::monostate> eachPieceScope;
            // The piece the stream gathers, which the stream only points to
            [[maybe_unused]] std::conditional_t<hasHooks, OutStream::HeldPieceOwner, std::monostate> heldPiece;
            if constexpr (hasHooks)
            {
                if (hooks->writeEachPiece)
                {
                    heldPiece = outStream.WriteEachPiece(hooks->pieceIsMarkup);
                    eachPieceScope.emplace();
                }
                callback.SetFilterPolicies(hooks->filterPolicies);
                if (hooks->generationSpans)
                {
                    tracker.root = &outStream;
                    tracker.base = output.start;
                    tracker.spans = hooks->generationSpans;
                    callback.SetGenerationTracker(&tracker);
                }
            }
            if (m_settings->hasRenderLimits)
            {
                LimitOutput(os, output, outStream);
            }
            if (JINJA2CPP_CELL_UNLIKELY(keeper != nullptr))
            {
                RenderForOuter(outStream, context, callback);
            }
            else
            {
                m_nodes[m_renderer].RenderNamed(outStream, context, SelfName());
            }
            outStream.Flush();
            if constexpr (hasHooks)
            {
                if (hooks->writeEachPiece)
                {
                    outStream.EndPieces();
                }
            }
            if (m_settings->hasRenderLimits)
            {
                CheckRenderOutput();
                detail::PollDeadline();
            }
            context.TakeTopScope(maps.TopScope());
            EndOutput(os, output);
        }
        catch (const std::bad_alloc&)
        {
            throw;
        }
        catch (const detail::RenderFailure& failure)
        {
            // Out of a statement: located there
            return failure.ErrorAs<CharT>();
        }
        catch (...)
        {
            // Out of no statement: the conversion of the params, the output limit at the end
            return detail::CurrentExceptionToError<CharT>(m_templateName);
        }

        return normalResult;
    }

    // Where a render's output starts in its string, and the size hint it was reserved from
    struct OutputStart
    {
        size_t start = 0;
        size_t hint = 0;
    };
    // The output of earlier renders sizes this one, so that the string does not regrow while
    // it is written (docs/tasks/0100). A hint only: concurrent renders may race on it
    // harmlessly. A sink holds no output: nothing to reserve
    template<typename Target>
    OutputStart BeginOutput(Target& os) const
    {
        OutputStart output;
        if constexpr (std::is_same_v<Target, std::basic_string<CharT>>)
        {
            output.start = os.size();
            output.hint = m_outputSizeHint.value.load(std::memory_order_relaxed);
            os.reserve(output.start + output.hint);
        }
        return output;
    }
    // Bounds the output by maxOutputSize: what the string gained, or what the sink received
    template<typename Target>
    static void LimitOutput(const Target& os, const OutputStart& output, const OutStream& stream)
    {
        if constexpr (std::is_same_v<Target, std::basic_string<CharT>>)
        {
            static_cast<void>(stream);
            LimitRenderOutput(os, output.start);
        }
        else
        {
            static_cast<void>(output);
            LimitRenderOutput(stream.SinkWritten());
        }
    }
    // Stored only when the output outgrows the hint or needs less than half of it, so that
    // renders of a steady size store nothing: every core rendering the template reads the
    // hint, and a store makes them all fetch it again (docs/tasks/0138). One huge render does
    // not make every later one reserve as much. A sink's renders leave it as it is
    template<typename Target>
    void EndOutput(const Target& os, const OutputStart& output) const
    {
        if constexpr (std::is_same_v<Target, std::basic_string<CharT>>)
        {
            constexpr size_t maxOutputSizeHint = size_t{ 16 } << 20;
            const auto newHint = std::min(os.size() - output.start, maxOutputSizeHint);
            if (newHint > output.hint || newHint < output.hint / 2)
            {
                m_outputSizeHint.value.store(newHint, std::memory_order_relaxed);
            }
        }
        else
        {
            static_cast<void>(os);
            static_cast<void>(output);
        }
    }

    using TplLoadResultType = std::variant<NoneValue,
                                           nonstd::expected<std::shared_ptr<TemplateImpl<char>>, ErrorInfo>,
                                           nonstd::expected<std::shared_ptr<TemplateImpl<wchar_t>>, ErrorInfoW>>;

    using TplOrError = nonstd::expected<std::shared_ptr<TemplateImpl<CharT>>, BasicErrorInfo<CharT>>;

    TplLoadResultType LoadTemplate(const std::string& fileName) const
    {
        if (!m_env)
        {
            return TplLoadResultType(NoneValue());
        }

        auto tplWrapper = TemplateLoader<CharT>::Load(fileName, m_env);
        if (!tplWrapper)
        {
            return TplLoadResultType(TplOrError(MakeUnexpected(tplWrapper.error())));
        }

        return TplLoadResultType(TplOrError(std::static_pointer_cast<ThisType>(tplWrapper.value().m_impl)));
    }

    TplLoadResultType LoadTemplate(const InternalValue& fileName) const
    {
        auto name = GetAsSameString(std::string(), fileName);
        if (!name)
        {
            typename BasicErrorInfo<CharT>::Data errorData;
            errorData.code = ErrorCode::InvalidTemplateName;
            errorData.srcLoc.col = 1;
            errorData.srcLoc.line = 1;
            errorData.srcLoc.fileName = m_templateName;
            errorData.extraParams.push_back(IntValue2Value(fileName));
            return TplOrError(MakeUnexpected(BasicErrorInfo<CharT>(errorData)));
        }

        return LoadTemplate(name.value());
    }

    nonstd::expected<GenericMap, BasicErrorInfo<CharT>> GetMetadata() const
    {
        // The JSON document is parsed once and kept in the template: the returned maps may refer to
        // it, so it must outlive every map handed out
        const detail::WriterLock<detail::Mutex> lock(m_metadataMutex);
        try
        {
            return ParseMetadata();
        }
        catch (...)
        {
            return MakeUnexpected(detail::CurrentExceptionToError<CharT>(m_templateName));
        }
    }

    nonstd::expected<MetadataInfo<CharT>, BasicErrorInfo<CharT>> GetMetadataRaw() const
    {
        // Copied before it goes into the expected, whose converting constructor is noexcept:
        // std::bad_alloc must reach the caller, not std::terminate
        MetadataInfo<CharT> info = m_metadataInfo;
        // An unloaded template reports no type, as before 0515
        if (Source())
        {
            info.metadataType = m_settings->settings.defaultMetadataType;
        }
        return info;
    }

    // jinja2.meta.find_undeclared_variables (docs/tasks/0236). The tree keeps no record of where
    // names are declared, so the source is parsed again, into an arena of its own, and the
    // resolver of that parse reports them: Load pays nothing for it
    nonstd::expected<std::vector<std::string>, BasicErrorInfo<CharT>> FindUndeclaredVariables() const
    {
        if (!m_renderer)
        {
            typename BasicErrorInfo<CharT>::Data errorData;
            errorData.code = ErrorCode::TemplateNotParsed;
            errorData.srcLoc.col = 1;
            errorData.srcLoc.line = 1;
            errorData.srcLoc.fileName = "<unknown file>";
            return MakeUnexpected(BasicErrorInfo<CharT>(errorData));
        }
        NodeArena nodes;
        TemplateParser<CharT> parser(Source(), *m_settings, m_env, m_templateName, nodes);
        const ParseLimitsScope parseLimits(m_settings->settings.limits, m_settings->dialect, m_settings->sandboxPolicy != nullptr);
        auto parseResult = parser.Parse();
        if (!parseResult)
        {
            return MakeUnexpected(parseResult.error()[0]);
        }
        const auto found = parser.GetNames().UndeclaredNames(nodes);
        std::vector<std::string> names(found.begin(), found.end());
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
        // Jinja2 leaves out the environment's globals: the built-in functions and the host's
        const auto& builtins = GetBuiltinGlobals(m_settings->settings.extensions);
        const auto isGlobal = [this, &builtins](const std::string& name) {
            if (builtins.find(name) != builtins.end())
            {
                return true;
            }
            bool isHostGlobal = false;
            if (m_env)
            {
                m_env->ApplyGlobals([&name, &isHostGlobal](const ValuesMap& globals) { isHostGlobal = globals.find(name) != globals.end(); });
            }
            return isHostGlobal;
        };
        names.erase(std::remove_if(names.begin(), names.end(), isGlobal), names.end());
        return names;
    }

    // jinja2.meta.find_referenced_templates (docs/tasks/0354): the names of the templates the
    // `extends`, `include`, `import` and `from` tags name, in source order. A tag whose name is a
    // string gives it, a list or tuple of strings gives each, any other gives nullopt. Like
    // FindUndeclaredVariables, it parses the source again
    nonstd::expected<std::vector<std::optional<std::string>>, BasicErrorInfo<CharT>> FindReferencedTemplates() const
    {
        if (!m_renderer)
        {
            typename BasicErrorInfo<CharT>::Data errorData;
            errorData.code = ErrorCode::TemplateNotParsed;
            errorData.srcLoc.col = 1;
            errorData.srcLoc.line = 1;
            errorData.srcLoc.fileName = "<unknown file>";
            return MakeUnexpected(BasicErrorInfo<CharT>(errorData));
        }
        NodeArena nodes;
        TemplateParser<CharT> parser(Source(), *m_settings, m_env, m_templateName, nodes);
        parser.CollectReferenced();
        const ParseLimitsScope parseLimits(m_settings->settings.limits, m_settings->dialect, m_settings->sandboxPolicy != nullptr);
        auto parseResult = parser.Parse();
        if (!parseResult)
        {
            return MakeUnexpected(parseResult.error()[0]);
        }
        std::vector<std::optional<std::string>> names;
        for (const auto ref : parser.GetReferenced())
        {
            // A literal string is a name; any other constant is not one (None), and neither is
            // anything that is no constant
            if (const InternalValue* constant = nodes[ref].GetConstant(nodes))
            {
                // A wide template's names are converted, as its include converts them (LoadTemplate)
                names.push_back(GetAsSameString(std::string(), *constant));
                continue;
            }
            // Jinja2 sees through a tag's expression to a list or tuple literal, but not through a condition
            NodeRef<Expression> inner = ref;
            if (const auto full = nodes.As<FullExpressionEvaluator>(ref))
            {
                inner = nodes[full].GetUnguarded();
            }
            const auto list = inner ? nodes.As<TupleCreator>(inner) : NodeRef<TupleCreator>();
            if (!list)
            {
                names.emplace_back();
                continue;
            }
            // A list or tuple of strings gives each; other constants in it are skipped, as Jinja2
            // does, and an item that is no constant is a None
            for (const auto item : nodes[nodes[list].GetItems()])
            {
                const InternalValue* constant = nodes[item].GetConstant(nodes);
                if (!constant)
                {
                    names.emplace_back();
                }
                else if (auto text = GetAsSameString(std::string(), *constant))
                {
                    names.push_back(std::move(text));
                }
            }
        }
        return names;
    }

    // Whether `other` was parsed from the same source, under the same name and load settings, so that its tree is
    // this one's: a lookup that reloaded an unchanged template keeps the tree it has (docs/tasks/0313). A stateful
    // autoescapeSelector can choose differently for the same name, so its answer is compared too
    [[nodiscard]] bool SameParseAs(const TemplateImpl<CharT>& other) const
    {
        return m_settings == other.m_settings && m_templateName == other.m_templateName && m_isNamed == other.m_isNamed && m_selectedAutoescape == other.m_selectedAutoescape && *this == other;
    }

    bool operator==(const TemplateImpl<CharT>& other) const
    {
        if (m_env && other.m_env)
        {
            if (*m_env != *other.m_env)
            {
                return false;
            }
        }
        if (m_settings->settings != other.m_settings->settings)
        {
            return false;
        }
        // The same source, settings and environment parse to the same tree (but for the
        // autoescape setting an autoescapeSelector chooses by name)
        const bool sameSource = Source() && other.Source() ? *Source() == *other.Source() : Source() == other.Source();
        if (!sameSource)
        {
            return false;
        }
        // Not the parsed metadata: GetMetadata fills that cache under its lock, maybe on another thread, and two
        // templates with the same metadata text are equal whether or not it ran yet (docs/tasks/0343)
        if (m_metadataInfo != other.m_metadataInfo)
        {
            return false;
        }
        return true;
    }
private:
    template<typename>
    friend struct TemplateModuleState;

    // Load parses in place only a template nothing else holds (LoadsInPlace in template.cpp; see 0339), or a new
    // one, so no GetMetadata can run on it at the same time: no lock, which would cost every Load
    void ResetMetadataCache() JINJA2CPP_NO_THREAD_SAFETY_ANALYSIS { m_metadata.reset(); }

    // GetMetadata with m_metadataMutex held
    nonstd::expected<GenericMap, BasicErrorInfo<CharT>> ParseMetadata() const JINJA2CPP_REQUIRES(m_metadataMutex)
    {
        if (m_metadata)
        {
            // Copied first: expected's converting constructor is noexcept (see GetMetadataRaw)
            GenericMap metadata = m_metadata.value();
            return metadata;
        }

        auto& metadataString = m_metadataInfo.metadata;
        if (metadataString.empty())
        {
            return GenericMap();
        }

        if (m_settings->settings.defaultMetadataType == "json")
        {
            // Read as UTF-8: wide metadata is converted first
            std::string converted;
            std::string_view narrowMetadata;
            if constexpr (std::is_same_v<CharT, char>)
            {
                narrowMetadata = metadataString;
            }
            else
            {
                converted = ConvertString<std::string>(metadataString);
                narrowMetadata = converted;
            }
            JsonReadLimits limits;
            limits.maxSequenceSize = m_settings->settings.limits.maxSequenceSize;
            auto result = ReadJsonObject(narrowMetadata, limits);
            if (!result)
            {
                typename BasicErrorInfo<CharT>::Data errorData;
                errorData.code = ErrorCode::MetadataParseError;
                errorData.srcLoc = m_metadataInfo.location;
                errorData.extraParams.push_back(Value(std::move(result.error())));
                return MakeUnexpected(BasicErrorInfo<CharT>(errorData));
            }
            m_metadata = Value(std::move(result.value())).ToGenericMap();
            // Copied first: expected's converting constructor is noexcept (see GetMetadataRaw)
            GenericMap metadata = m_metadata.value();
            return metadata;
        }
        return GenericMap();
    }

    [[noreturn]] void ThrowRuntimeError(ErrorCode code, ValuesList extraParams) const
    {
        typename BasicErrorInfo<CharT>::Data errorData;
        errorData.code = code;
        errorData.srcLoc.col = 1;
        errorData.srcLoc.line = 1;
        errorData.srcLoc.fileName = m_templateName;
        errorData.extraParams = std::move(extraParams);

        throw BasicErrorInfo<CharT>(std::move(errorData));
    }

    class RendererCallback : public IRendererCallback
    {
    public:
        explicit RendererCallback(const ThisType* host) // NOLINT(bugprone-random-generator-seed): lipsum's engine is default-seeded on purpose, each render draws the same text
            : IRendererCallback(*host->m_settings)
            , m_host(host)
        {
        }

        TargetString GetAsTargetString(const InternalValue& val) override
        {
            std::basic_string<CharT> os;
            Apply<visitors::ValueRenderer<CharT>>(val, os);
            return TargetString(std::move(os));
        }

        [[nodiscard]] bool IsWideTarget() const override { return std::is_same_v<CharT, wchar_t>; }

        [[nodiscard]] TemplateEnv* GetEnv() const override { return m_host->m_env; }
        std::minstd_rand& GetRandomEngine() override { return m_random; }
        void GlobalScopeWritten() override
        {
            // The changed globals are this render's: the next one converts them again
            auto& cached = ThreadGlobalsSnapshot();
            if (cached && cached.get() == m_running.globals)
            {
                RenderWorkspace::ForThisThread().DropGlobals(std::move(cached));
            }
        }
        // The render reads `globals` (null without an environment); the renders started inside it
        // find them here (GetGlobalsSnapshot, docs/tasks/0324). The callback is the render's own
        // object whose address the render hands out anyway, so naming them costs it no reloads
        // Enter registers the render with no collector, before its snapshot is taken: its params may run host code
        // that renders (docs/tasks/0611). Start names the snapshot and the collector once the params are converted
        void Enter(RenderWorkspace& workspace) noexcept
        {
            m_workspace = &workspace;
            m_running.outer = workspace.Running();
            workspace.SetRunning(&m_running);
        }
        void Start(CycleCollector& collector) noexcept { m_running.collector = &collector; }
        [[nodiscard]] RenderWorkspace::RunningGlobals& Running() noexcept { return m_running; }
        // A module's callback outlives the call that made it, so it names its globals to no render
        void SetGlobals(const GlobalsSnapshot* globals) noexcept { m_running.globals = globals; }
        // The outer render that counts the templates this one loads (SharedSnapshotKeeper). Its values name trees the
        // host may free once the render returns, so each owns its tree, and the table `self` and super() resolve in
        // owns the trees it names (docs/tasks/0521). Throws std::bad_alloc
        void SetKeeper(CycleCollector* keeper)
        {
            Loaded().sharedTable = std::make_shared<SharedTemplateTable>();
            m_keeper = keeper;
            SetKeepsTreesByValue();
        }
        [[nodiscard]] bool EndsBeforeOuterRender() const override { return m_keeper != nullptr; }
        // The table is asked for when a `self` or super() is made, which is what may hold it past the render: it
        // owns the rendered template from then on, as it owns what the render loads (KeepLoaded). Throws std::bad_alloc
        [[nodiscard]] std::shared_ptr<TemplateSlots> SharedTemplates() const override
        {
            if (!m_loaded || !m_loaded->sharedTable)
            {
                return nullptr;
            }
            // Aliases the slots: whoever holds them holds the table, and so its trees
            const auto& table = m_loaded->sharedTable;
            if (!table->ownsHost)
            {
                if (auto host = m_host->weak_from_this().lock())
                {
                    table->trees.push_back(std::move(host));
                }
                table->ownsHost = true;
            }
            return std::shared_ptr<TemplateSlots>(table, &table->slots);
        }
        // The render's context and the modules it imported end with it: the closures stored past it keep what they
        // see (EndsBeforeOuterRender). Out of line: a render nests in another rarely. Throws std::bad_alloc
        JINJA2CPP_NOINLINE void CaptureClosuresForOuter(RenderContext& context)
        {
            context.CaptureClosures(FrameEnd{ 0, true, 0, 0 });
            if (!m_loaded)
            {
                return;
            }
            for (auto& module : m_loaded->modules)
            {
                if (module)
                {
                    module->NoteContextEnds();
                    module->Context().CaptureClosures(FrameEnd{ 0, true, 0, 0 });
                }
            }
        }
        // The module contexts' own scopes above their top levels, which a failure left (RenderForOuter)
        JINJA2CPP_NOINLINE void EndModuleScopesLeftByFailure()
        {
            if (!m_loaded)
            {
                return;
            }
            for (auto& module : m_loaded->modules)
            {
                if (module)
                {
                    module->Context().EndScopesLeftByFailure(module->TopLevelScopes());
                }
            }
        }
        RendererCallback(const RendererCallback&) = delete;
        RendererCallback(RendererCallback&&) = delete;
        RendererCallback& operator=(const RendererCallback&) = delete;
        RendererCallback& operator=(RendererCallback&&) = delete;
        ~RendererCallback() override
        {
            if (m_workspace)
            {
                m_workspace->SetRunning(m_running.outer);
            }
        }

        OutStream GetStreamOnString(TargetString& str) override
        {
            using string_t = std::basic_string<CharT>;
            str = string_t();
            return OutStream(std::get<string_t>(str), OutStream::InnerString{});
        }

        [[nodiscard]] const LoadTemplateResult& LoadTemplate(const std::string& fileName) const override
        {
            auto& loaded = Loaded().byName;
            auto p = loaded.find(fileName);
            if (p == loaded.end())
            {
                CountTemplateLoad();
                // Kept first: a keep that fails to allocate leaves nothing the next lookup finds unkept
                auto result = m_host->LoadTemplate(fileName);
                KeepLoaded(result);
                auto& entry = loaded.emplace(fileName, LoadedTemplate{ std::move(result), nullptr }).first->second;
                entry.latest = &entry.first;
                return entry.first;
            }
            auto& entry = p->second;
            if (m_host->m_settings->settings.templateLookup == TemplateLookup::EveryUse)
            {
                CountTemplateLoad();
                auto result = m_host->LoadTemplate(fileName);
                // A reloaded template is kept as a new result: a render may still be running the one it replaces. One
                // whose source did not change is dropped, so that a module or a loop over an include does not keep a
                // tree per use when nothing caches the template (docs/tasks/0313)
                if (!IsSameTemplate(result, *entry.latest))
                {
                    KeepLoaded(result);
                    entry.latest = &Loaded().replaced.emplace_back(std::move(result));
                }
                else
                {
                    // Made uncounted (TemplateEnv::LoadTemplate), so freed uncounted: its bytes must not give the
                    // render budget it never took, which a loop over an include would turn into room without bound
                    const UncountedMemoryScope uncounted;
                    [[maybe_unused]] const LoadTemplateResult dropped = std::move(result);
                }
            }
            return *entry.latest;
        }

        // A tag whose template has a join-path function (TemplateEnv::SetJoinPath, docs/tasks/0410): one load and one
        // check without
        [[nodiscard]] const LoadTemplateResult& LoadTemplateAt(const InternalValue& name, const ArenaView& from, const void* site) const override
        {
            const auto* join = m_host->m_settings->joinPath.get();
            if (!join)
            {
                return LoadTemplate(name);
            }
            return LoadJoined(*join, name, from, site);
        }
        [[nodiscard]] const std::string* LastJoinedName() const override { return m_loaded && m_loaded->joinedName ? &*m_loaded->joinedName : nullptr; }

        [[nodiscard]] const LoadTemplateResult* FindLoadedBy(const void* site) const override
        {
            // The function runs at every use of the tag
            if (!m_loaded || m_host->m_settings->joinPath)
            {
                return nullptr;
            }
            const auto& bySite = m_loaded->bySite;
            auto p = std::find_if(bySite.begin(), bySite.end(), [site](const auto& entry) { return entry.first == site; });
            return p != bySite.end() ? p->second : nullptr;
        }
        void SetLoadedBy(const void* site, const LoadTemplateResult& tpl) const override
        {
            // With EveryUse a template changed during the render is seen by its next use
            if (m_host->m_settings->settings.templateLookup == TemplateLookup::OncePerRender && !m_host->m_settings->joinPath)
            {
                Loaded().bySite.emplace_back(site, &tpl);
            }
        }

        [[nodiscard]] const LoadTemplateResult& LoadTemplate(const InternalValue& fileName) const override
        {
            auto name = GetAsSameString(std::string(), fileName);
            if (!name)
            {
                CountTemplateLoad();
                return Loaded().invalidNames.emplace_back(m_host->LoadTemplate(fileName));
            }
            return LoadTemplate(name.value());
        }

        [[noreturn]] void ThrowRuntimeError(ErrorCode code, ValuesList extraParams) override
        {
            m_host->ThrowRuntimeError(code, std::move(extraParams));
        }

        // What a host's call of a module's macro has added so far (Template::MakeModule,
        // docs/tasks/0301)
        struct CallMark
        {
            std::size_t modules = 0;
            std::size_t invalidNames = 0;
        };
        [[nodiscard]] CallMark MarkCall() const noexcept
        {
            return m_loaded ? CallMark{ m_loaded->modules.size(), m_loaded->invalidNames.size() } : CallMark{};
        }
        // Ends what the call that took `mark` added: the modules it imported, but those shared
        // without context, which see nothing of the call and stay for the module's life, as
        // Jinja2 keeps a template's default module, and those `isKept` names, which such a module's
        // top level imported. The trees stay too, until PruneReplaced: what a module's macro
        // stored holds the owner of its own. What still refers to an ended module does so through its
        // anchor (ClosureSite), which a module made in the call marks as ending with it
        // A module whose closure a value that outlives the call reaches stays, as Jinja2 keeps a module while a stored
        // macro reaches it (docs/tasks/0312): the outermost call, `outermost`, walks from what lives on, the objects
        // `addRoots` appends and those of the modules that stay, when a call since the last walk noted a store, and
        // ends the modules kept so once nothing that lives on reaches them. A nested call leaves its modules to it then
        template<typename IsKept, typename AddRoots>
        JINJA2CPP_ALWAYS_INLINE void EndCall(const CallMark& mark, const IsKept& isKept, bool outermost, const AddRoots& addRoots) noexcept
        {
            if (m_loaded)
            {
                EndLoadedCall(mark, isKept, outermost, addRoots);
            }
        }
        // EndCall of a module that loaded a template
        template<typename IsKept, typename AddRoots>
        void EndLoadedCall(const CallMark& mark, const IsKept& isKept, bool outermost, const AddRoots& addRoots) noexcept
        {
            auto& loaded = *m_loaded;
            // What the call noted: a store, or a container letting go of a value, which may be a closure kept so
            if (const auto* collector = CycleCollector::Current(); collector && collector->HasNotes())
            {
                loaded.mayHaveStored = true;
            }
            if (!outermost && loaded.mayHaveStored)
            {
                return;
            }
            // A module whose top level failed in a loop or a `with` ends those scopes first, as a render that fails does
            // (EndModuleScopesLeftByFailure): its names are its top level's again, which a stored macro of it sees and
            // the collector is told of when it ends (Codex review of #977)
            EndScopesLeftByFailure(mark, isKept);
            if (!outermost || !loaded.mayHaveStored || !EndUnreached(mark, isKept, addRoots))
            {
                auto& modules = loaded.modules;
                for (auto p = modules.size(); p-- > mark.modules;)
                {
                    if (EndsWithCall(modules[p].get(), isKept) && !KeptByStoredClosure(modules[p].get()))
                    {
                        EndModule(modules[p]);
                    }
                }
                modules.erase(std::remove(modules.begin() + static_cast<std::ptrdiff_t>(mark.modules), modules.end(), nullptr), modules.end());
            }
            // Errors only, which the statement that looked them up has thrown
            auto& invalid = loaded.invalidNames;
            while (invalid.size() > mark.invalidNames)
            {
                invalid.pop_back();
            }
        }
        // Notes the values of the modules, and the importer's names each sees, to the collector running on this thread: the template module that owns them
        // goes, and a cycle among them, which a call made, has no note left (TemplateModuleState's destructor). When
        // noting one cannot allocate, the cycles not noted leak
        void NoteModuleNames() const noexcept
        {
            if (!m_loaded)
            {
                return;
            }
            try
            {
                for (const auto& module : m_loaded->modules)
                {
                    module->NoteHeldValues();
                }
            }
            catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): best effort, the comment above says what is lost
            {
            }
        }
        // Whether a closure a call stored keeps `module`, a module that call made (EndCall, docs/tasks/0312)
        [[nodiscard]] bool KeptByStoredClosure(const ImportedModule* module) const noexcept
        {
            return m_loaded && std::find(m_loaded->storedKept.begin(), m_loaded->storedKept.end(), module) != m_loaded->storedKept.end();
        }

        // Whether `module`, one a host's call made, ends with a call: neither shared nor `isKept` (EndCall)
        template<typename IsKept>
        [[nodiscard]] bool EndsWithCall(const ImportedModule* module, const IsKept& isKept) const noexcept
        {
            const auto& shared = m_loaded->sharedModules;
            return std::none_of(shared.begin(), shared.end(), [module](const auto& entry) { return entry.second == module; }) && !isKept(module);
        }
        // Ends the scopes above the top levels of the modules the call that took `mark` made that a failure left
        // (EndCall). When that cannot allocate, the scopes stay
        template<typename IsKept>
        void EndScopesLeftByFailure(const CallMark& mark, const IsKept& isKept) noexcept // NOLINT(bugprone-exception-escape): the only throw found is SmallVector's length_error, which a list this size cannot reach; allocation failure is handled inside
        {
            auto& modules = m_loaded->modules;
            for (auto p = mark.modules; p != modules.size(); ++p)
            {
                auto& context = modules[p]->Context();
                const auto topLevel = modules[p]->TopLevelScopes();
                if (context.GetScopesCount() == topLevel || !EndsWithCall(modules[p].get(), isKept))
                {
                    continue;
                }
                try
                {
                    context.EndScopesLeftByFailure(topLevel);
                }
                catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the comment above says what happens
                {
                }
            }
        }
        // The walk of EndCall: ends the modules the call that took `mark` made, and those a stored closure kept, that no
        // closure found from what lives on runs in, the newest first, as a render ends them. False, ending nothing, when
        // there are none or the walk failed (out of memory): the modules kept so far stay then
        template<typename IsKept, typename AddRoots>
        bool EndUnreached(const CallMark& mark, const IsKept& isKept, const AddRoots& addRoots) noexcept
        {
            auto& loaded = *m_loaded;
            loaded.mayHaveStored = false;
            auto& modules = loaded.modules;
            std::vector<const ImportedModule*> candidates;
            std::vector<bool> reached;
            std::vector<const ImportedModule*> stay;
            try
            {
                candidates = loaded.storedKept;
                for (auto p = mark.modules; p != modules.size(); ++p)
                {
                    if (EndsWithCall(modules[p].get(), isKept))
                    {
                        candidates.push_back(modules[p].get());
                    }
                }
                if (candidates.empty())
                {
                    return false;
                }
                reached.assign(candidates.size(), false);
                // Nothing kept so far, and nothing outside the call's modules holds what they made: they end unwalked
                if (!loaded.storedKept.empty() || ImportedModule::MayBeReached(candidates))
                {
                    std::vector<const ValueObject*> roots;
                    addRoots(roots);
                    for (const auto& module : modules)
                    {
                        if (std::find(candidates.begin(), candidates.end(), module.get()) == candidates.end())
                        {
                            module->AppendHeldObjects(roots);
                        }
                    }
                    ImportedModule::MarkReached(std::move(roots), candidates, reached);
                }
                for (std::size_t index = 0; index != candidates.size(); ++index)
                {
                    if (reached[index])
                    {
                        stay.push_back(candidates[index]);
                    }
                }
            }
            catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the comment above says what happens
            {
                return false;
            }
            catch (...) // NOLINT(bugprone-empty-catch): a vector past its max_size (std::length_error), as out of memory
            {
                return false;
            }
            loaded.storedKept.swap(stay);
            for (auto p = modules.size(); p-- > 0;)
            {
                const auto found = std::find(candidates.begin(), candidates.end(), modules[p].get());
                if (found != candidates.end() && !reached[static_cast<std::size_t>(found - candidates.begin())])
                {
                    EndModule(modules[p]);
                }
            }
            modules.erase(std::remove(modules.begin(), modules.end(), nullptr), modules.end());
            return true;
        }
        // Ends `module`, which a host's call made (EndCall). Its values may hold themselves: the call's collector frees
        // those cycles. Noting them allocates; when that fails, the rest of the module's cycles leak
        static void EndModule(std::unique_ptr<ImportedModule>& module) noexcept
        {
            try
            {
                // The importer's names it sees too: a call's own values, which it may keep past the call (Codex review of #977)
                module->NoteHeldValues();
            }
            catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): best effort, the comment above says what is lost
            {
            }
            module.reset();
        }

        // The owner of the template whose tree is `nodes`: the rendered one or one this render loaded (docs/tasks/0482)
        [[nodiscard]] std::shared_ptr<const void> TreeOwner(const ArenaView& nodes) const override
        {
            if (m_host->Nodes() == nodes)
            {
                return m_host->weak_from_this().lock();
            }
            if (!m_loaded)
            {
                return nullptr;
            }
            // The trees a render runs are the latest of their names, or kept by a slot or a module: look there first
            for (const auto& [name, entry] : m_loaded->byName)
            {
                if (auto owner = OwnerIfTree(*entry.latest, nodes))
                {
                    return owner;
                }
                if (auto owner = OwnerIfTree(entry.first, nodes))
                {
                    return owner;
                }
            }
            for (const auto& result : m_loaded->replaced)
            {
                if (auto owner = OwnerIfTree(result, nodes))
                {
                    return owner;
                }
            }
            // A tree PruneReplaced let go of that a value still keeps: a stored macro of it makes a
            // new one (Codex review of #884). A live tree's address is not reused
            for (const auto& [view, weak] : m_loaded->released)
            {
                if (view == nodes)
                {
                    return weak.lock();
                }
            }
            return nullptr;
        }

        // Which module's top level imported which, with or without context: (importer, imported). What a module
        // imported without context imports at its top level lives as long as it does (docs/tasks/0528, 0541)
        class ModuleImports
        {
        public:
            using Imported = SmallVector<const ImportedModule*, 4>;
            // Notes that the top level of `importer` imported `imported`, once. Throws std::bad_alloc
            void Add(const ImportedModule* importer, const ImportedModule* imported)
            {
                auto& list = m_byImporter[importer];
                if (std::find(list.begin(), list.end(), imported) != list.end())
                {
                    return;
                }
                ++m_importers[imported];
                try
                {
                    list.push_back(imported);
                }
                catch (const std::bad_alloc&)
                {
                    Release(imported);
                    throw;
                }
            }
            // What the top level of `importer` imported; null when nothing
            [[nodiscard]] const Imported* Of(const ImportedModule* importer) const
            {
                const auto p = m_byImporter.find(importer);
                return p != m_byImporter.end() ? &p->second : nullptr;
            }
            // How many modules' top levels imported `module`
            [[nodiscard]] unsigned ImportersOf(const ImportedModule* module) const
            {
                const auto p = m_importers.find(module);
                return p != m_importers.end() ? p->second : 0;
            }
            // Forgets `module`, which ends, with what it imported and what imported it, which ends with it
            void Erase(const ImportedModule* module) noexcept
            {
                if (const auto p = m_byImporter.find(module); p != m_byImporter.end())
                {
                    for (const auto* imported : p->second)
                    {
                        Release(imported);
                    }
                    m_byImporter.erase(p);
                }
                m_importers.erase(module);
            }

        private:
            void Release(const ImportedModule* imported) noexcept
            {
                if (const auto p = m_importers.find(imported); p != m_importers.end() && --p->second == 0)
                {
                    m_importers.erase(p);
                }
            }

            std::unordered_map<const ImportedModule*, Imported> m_byImporter;
            std::unordered_map<const ImportedModule*, unsigned> m_importers;
        };
        // The load each shared module was made from (EndReplacedSharedModules)
        using SharedResults = std::unordered_map<const ImportedModule*, const LoadTemplateResult*>;

        // Ends the modules imported without context whose template a source change replaced and that only they and
        // their load hold (ImportedModule::HeldOnlyBy), so that PruneReplaced frees their trees: Jinja2's old Template
        // goes with its module once nothing refers to them, while a module shared for the module's life kept one per
        // source change (docs/tasks/0528). A module ends with what its top level imported (`imports`), as a group:
        // but what is still the latest of its name, or another module outside the group imported, which stays shared
        // with what it imported (0541). A module another one imported, or that `isKept` names, ends only with its
        // importer. `forget` is told of each module that ends, and of each staying one that no module imports any
        // more, before it ends. Called when the outermost call of a module returned, before PruneReplaced and while
        // the call's collector notes the values that may hold themselves
        template<typename IsKept, typename Forget>
        void EndReplacedSharedModules(ModuleImports& imports, const IsKept& isKept, const Forget& forget) noexcept // NOLINT(bugprone-exception-escape): the only throw found is SmallVector's length_error, which a list this size cannot reach; allocation failure is handled inside
        {
            if (!HasReplaced() || m_loaded->sharedModules.empty())
            {
                return;
            }
            // Finding a group allocates; when that fails, the modules stay until a later call
            try
            {
                // A pass goes on where it was: a group that ended took entries before and after it. Another pass only when
                // one ended, which may have left a module it shared unimported
                auto& shared = m_loaded->sharedModules;
                SharedResults results;
                for (bool ended = true; ended;)
                {
                    ended = false;
                    results.clear();
                    for (const auto& [result, module] : shared)
                    {
                        results.emplace(module, result);
                    }
                    for (auto p = shared.size(); p-- != 0;)
                    {
                        if (EndReplacedSharedGroup(shared[p], imports, results, isKept, forget))
                        {
                            ended = true;
                            p = std::min(p + 1, shared.size());
                        }
                    }
                }
            }
            catch (const std::bad_alloc&) // NOLINT(bugprone-empty-catch): the comment above says what is kept
            {
            }
        }

        // Whether a source change replaced a tree this render loaded (PruneReplaced)
        [[nodiscard]] bool HasReplaced() const noexcept { return m_loaded && !m_loaded->replaced.empty(); }
        // Ends the trees a source change replaced that nothing of the render's own reaches: not the latest of their
        // name, a shared module's template, a statement's `bySite` result or, while a handle may link to it, a
        // tree with a slot. What else views one (a macro, a recursive loop, an imported module) holds its owner
        // (docs/tasks/0482). Called when the outermost call of a module ends
        void PruneReplaced(bool callerHoldsHandles) noexcept // NOLINT(bugprone-exception-escape): the only throw found is SmallVector's length_error, which a list this size cannot reach; allocation failure is handled inside
        {
            if (!HasReplaced())
            {
                return;
            }
            auto& loaded = *m_loaded;
            // Freed uncounted, as the dropped reload of LoadTemplate: they were made uncounted
            const UncountedMemoryScope uncounted;
            // The results something names, sorted once: a pass is O(n log n) in the loads, not O(n^2)
            std::vector<const LoadTemplateResult*> named;
            try
            {
                named.reserve(loaded.byName.size() + loaded.sharedModules.size() + loaded.bySite.size());
            }
            catch (const std::bad_alloc&)
            {
                // The trees stay until a later call's pass
                return;
            }
            for (const auto& entry : loaded.byName)
            {
                named.push_back(entry.second.latest);
            }
            for (const auto& entry : loaded.sharedModules)
            {
                named.push_back(entry.first);
            }
            for (const auto& entry : loaded.bySite)
            {
                named.push_back(entry.second);
            }
            std::sort(named.begin(), named.end(), std::less<>());
            // The released trees that went since
            loaded.released.erase(std::remove_if(loaded.released.begin(), loaded.released.end(), [](const auto& entry) { return entry.second.expired(); }),
                                  loaded.released.end());
            // No handle of the slots can be used again when no `self` or `super` of them lives and neither the module
            // that calls (`callerHoldsHandles`) nor one its calls keep holds one: then the slots go, and a
            // tree with one goes as the others (docs/tasks/0503)
            // A table shared with the stacks a render under a keeper ends is never cleared here (SharedTemplates)
            const bool slotsFree = !callerHoldsHandles && !loaded.sharedTable && !loaded.templates.HeldOutside()
                                   && std::none_of(loaded.modules.begin(), loaded.modules.end(), [](const auto& module) { return module && module->HoldsTemplateHandles(); });
            if (slotsFree)
            {
                loaded.templates.Clear();
            }
            for (auto p = loaded.replaced.begin(); p != loaded.replaced.end();)
            {
                const LoadTemplateResult* result = &*p;
                if (std::binary_search(named.begin(), named.end(), result, std::less<>())
                    || (!slotsFree && HoldsSlot(*result, loaded.sharedTable ? loaded.sharedTable->slots : loaded.templates)))
                {
                    ++p;
                    continue;
                }
                // A tree a value still keeps alive stays findable by TreeOwner while it lives (an
                // entry of a tree nothing keeps expires with the erase); when noting it cannot
                // allocate, the tree stays in `replaced` until a later pass
                if (auto [nodes, owner] = TreeOf(*p); owner)
                {
                    try
                    {
                        loaded.released.emplace_back(nodes, owner);
                    }
                    catch (const std::bad_alloc&)
                    {
                        ++p;
                        continue;
                    }
                }
                p = loaded.replaced.erase(p);
            }
        }

        TemplateSlots& Templates() override
        {
            auto& loaded = Loaded();
            return JINJA2CPP_CELL_UNLIKELY(loaded.sharedTable != nullptr) ? loaded.sharedTable->slots : loaded.templates;
        }
        ImportedModule& AddModule(std::unique_ptr<ImportedModule> module) override { return *Loaded().modules.emplace_back(std::move(module)); }
        // Not for a render an outer one outlives, whose modules' closures CaptureModuleClosures ends with it
        [[nodiscard]] bool ReleasesModules() const override { return m_keeper == nullptr; }
        void ReleaseModule() override
        {
            if (!m_loaded)
            {
                return;
            }
            // The newest first, each of the few before the one just made: one that only a later one's names reached
            // goes once that one has gone. Older ones stay till the render ends, which a module stored for good keeps
            // cheap to skip on each import
            constexpr std::size_t window = 4;
            auto& modules = m_loaded->modules;
            const std::size_t last = modules.size() - 1;
            for (std::size_t back = 1; back <= window && back <= last; ++back)
            {
                const std::size_t p = last - back;
                auto& candidate = modules[p];
                // Its top level has run (an import in a module's top level runs in that of the module importing it)
                if (!candidate->Importer() || !candidate->Context().TopLevelRun())
                {
                    continue;
                }
                // An allocation failure here fails the render, as any other would
                if (candidate->ReachedFromOutside())
                {
                    continue;
                }
                EndModule(candidate);
                modules.erase(modules.begin() + static_cast<std::ptrdiff_t>(p));
            }
        }
        [[nodiscard]] InternalValue IncludingLoopUndefined(const RenderContext& context) override
        {
            // Made once a render: the policy is the render's, and an undefined is never changed
            // An include has loaded its template by now, so a render that includes nothing pays nothing for it
            auto& made = Loaded().loopUndefined;
            if (!made)
            {
                made = IRendererCallback::IncludingLoopUndefined(context);
            }
            return *made;
        }
        [[nodiscard]] InternalValue UnsetName(const RenderContext& context, const HashedName& name) override
        {
            // As many as the templates have names; an undefined is never changed
            auto& names = Loaded().unsetNames;
            if (const auto made = names.find(name); made != names.end())
            {
                return made->second;
            }
            return names.emplace(std::string(name.name), IRendererCallback::UnsetName(context, name)).first->second;
        }
        void ShareModule(const LoadTemplateResult& tpl, ImportedModule& module) override { Loaded().sharedModules.emplace_back(&tpl, &module); }
        [[nodiscard]] ImportedModule* FindModule(const LoadTemplateResult& tpl) const override
        {
            if (!m_loaded)
            {
                return nullptr;
            }
            const auto& shared = m_loaded->sharedModules;
            auto p = std::find_if(shared.begin(), shared.end(), [&tpl](const auto& entry) { return entry.first == &tpl; });
            return p != shared.end() ? p->second : nullptr;
        }

        [[nodiscard]] bool IsEqual(const IComparable& other) const override
        {
            auto* callback = dynamic_cast<const RendererCallback*>(&other);
            if (!callback)
            {
                return false;
            }
            if (m_host && callback->m_host)
            {
                return *m_host == *(callback->m_host);
            }
            if ((!m_host && (callback->m_host)) || (m_host && !(callback->m_host)))
            {
                return false;
            }
            return true;
        }
        bool operator==(const IComparable& other) const
        {
            auto* callback = dynamic_cast<const RendererCallback*>(&other);
            if (!callback)
            {
                return false;
            }
            if (m_host && callback->m_host)
            {
                return *m_host == *(callback->m_host);
            }
            if ((!m_host && (callback->m_host)) || (m_host && !(callback->m_host)))
            {
                return false;
            }
            return true;
        }

    private:
        // First, so that it is destroyed last: the snapshot it keeps (RunningGlobals::kept) outlives what the
        // render loaded and stored, as the render's own reference to it did (docs/tasks/0611)
        RenderWorkspace::RunningGlobals m_running;
        const ThisType* m_host{};
        // What this render has loaded, by name: a template in a loop is looked up in the environment once, not on
        // every iteration (the environment's lock is shared by every thread rendering from it). Node-based, so
        // references handed out stay valid as entries are added
        struct LoadedTemplate
        {
            LoadTemplateResult first;
            // `first`, or the newest entry of `replaced` when TemplateLookup::EveryUse reloaded the template
            const LoadTemplateResult* latest = nullptr;
        };
        // The same template, or both lookups failed (an error is reported the same way each time)
        static bool IsSameTemplate(const LoadTemplateResult& lhs, const LoadTemplateResult& rhs)
        {
            if (lhs.index() != rhs.index())
            {
                return false;
            }
            return std::visit(
                [&rhs](const auto& l) {
                    using T = std::decay_t<decltype(l)>;
                    if constexpr (std::is_same_v<T, NoneValue>)
                    {
                        return true;
                    }
                    else
                    {
                        const auto& r = std::get<T>(rhs);
                        return l.has_value() == r.has_value() && (!l || l.value() == r.value() || (l.value() && r.value() && l.value()->SameParseAs(*r.value())));
                    }
                },
                lhs);
        }
        // The tree of `result`'s template and its owner, both empty for a failed load
        static std::pair<ArenaView, std::shared_ptr<const void>> TreeOf(const LoadTemplateResult& result)
        {
            return std::visit(
                [](const auto& loaded) -> std::pair<ArenaView, std::shared_ptr<const void>> {
                    if constexpr (std::is_same_v<std::decay_t<decltype(loaded)>, NoneValue>)
                    {
                        return {};
                    }
                    else
                    {
                        if (!loaded)
                        {
                            return {};
                        }
                        return { loaded.value()->Nodes(), std::shared_ptr<const void>(loaded.value()) };
                    }
                },
                result);
        }
        // The owner of `result`'s template when its tree is `nodes`
        static std::shared_ptr<const void> OwnerIfTree(const LoadTemplateResult& result, const ArenaView& nodes)
        {
            return std::visit(
                [&nodes](const auto& loaded) -> std::shared_ptr<const void> {
                    if constexpr (std::is_same_v<std::decay_t<decltype(loaded)>, NoneValue>)
                    {
                        return nullptr;
                    }
                    else
                    {
                        return loaded && loaded.value()->Nodes() == nodes ? std::shared_ptr<const void>(loaded.value()) : nullptr;
                    }
                },
                result);
        }
        // Whether `templates` has a slot for the tree of `result`
        static bool HoldsSlot(const LoadTemplateResult& result, const TemplateSlots& templates)
        {
            return std::visit(
                [&templates](const auto& loaded) {
                    if constexpr (std::is_same_v<std::decay_t<decltype(loaded)>, NoneValue>)
                    {
                        return false;
                    }
                    else
                    {
                        return loaded && templates.Holds((*loaded)->Nodes());
                    }
                },
                result);
        }
        // The table Templates() gives under a keeper, with the trees its slots may name: the rendered template and
        // what the render loads. Held by the `self` and super() values that outlive the render (SharedTemplates), so
        // the trees stay while one does, and go with it (docs/tasks/0521)
        struct SharedTemplateTable
        {
            TemplateSlots slots;
            SmallVector<std::shared_ptr<const void>, 2> trees;
            // `trees` has the rendered template (SharedTemplates)
            bool ownsHost = false;
        };
        // The results a name, a statement or nothing but `replaced` holds
        [[nodiscard]] bool IsLiveLoad(const LoadTemplateResult* result) const
        {
            const auto& loaded = *m_loaded;
            return std::any_of(loaded.byName.begin(), loaded.byName.end(), [result](const auto& entry) { return entry.second.latest == result || &entry.second.first == result; })
                   || std::any_of(loaded.bySite.begin(), loaded.bySite.end(), [result](const auto& entry) { return entry.second == result; });
        }
        // EndReplacedSharedModules for the group of `root`, a shared module: whether it ended. Throws std::bad_alloc
        template<typename IsKept, typename Forget>
        bool EndReplacedSharedGroup(const std::pair<const LoadTemplateResult*, ImportedModule*> root, ModuleImports& imports, const SharedResults& results, const IsKept& isKept, const Forget& forget)
        {
            if (imports.ImportersOf(root.second) != 0 || IsLiveLoad(root.first) || isKept(root.second) || root.second->HoldsTemplateHandles())
            {
                return false;
            }
            const auto group = GroupOf(root.second, imports);
            const auto stays = StayingIn(group, imports, results);
            ImportedModule::Group ending;
            ImportedModule::Group staying;
            for (std::size_t i = 0; i != group.size(); ++i)
            {
                (stays[i] ? staying : ending).push_back(group[i]);
            }
            if (stays[0] || std::any_of(ending.begin(), ending.end(), [](const ImportedModule* module) { return module->HoldsTemplateHandles(); })
                || !ImportedModule::HeldOnlyBy(ending, staying) || !ImportedModule::TreesHeldOnlyBy(LoadsOf(ending), m_loaded->modules))
            {
                return false;
            }
            // Their values may hold themselves: the call's collector frees those cycles. Noting them allocates; when
            // that fails, the modules stay until a later call
            for (const auto* module : ending)
            {
                module->ForEachOwnValue([](const InternalValue& value) { CycleCollector::NoteStore(value); });
            }
            EndGroup(ending, staying, imports, forget);
            return true;
        }
        // The loads that hold each tree of `modules`: PruneReplaced may have let go of a replaced one. Throws std::bad_alloc
        ImportedModule::TreeLoads LoadsOf(const ImportedModule::Group& modules) const
        {
            const auto& loaded = *m_loaded;
            ImportedModule::TreeLoads loads;
            for (const auto* module : modules)
            {
                const void* tree = module->Tree();
                if (std::any_of(loads.begin(), loads.end(), [tree](const auto& entry) { return entry.first == tree; }))
                {
                    continue;
                }
                const auto holds = [tree](const LoadTemplateResult& result) { return TemplateOf(result) == tree; };
                // `latest` is `first` or one of `replaced`
                auto count = static_cast<long>(std::count_if(loaded.replaced.begin(), loaded.replaced.end(), holds));
                for (const auto& [name, entry] : loaded.byName)
                {
                    count += holds(entry.first) ? 1 : 0;
                }
                loads.emplace_back(tree, count);
            }
            return loads;
        }
        // The template of `result`, which a module's SetTreeOwner keeps; null when it failed
        static const void* TemplateOf(const LoadTemplateResult& result)
        {
            return std::visit(
                [](const auto& loaded) -> const void* {
                    if constexpr (std::is_same_v<std::decay_t<decltype(loaded)>, NoneValue>)
                    {
                        return nullptr;
                    }
                    else
                    {
                        return loaded ? static_cast<const void*>(loaded->get()) : nullptr;
                    }
                },
                result);
        }
        // `root` and what its top level imported, transitively. Throws std::bad_alloc
        static ImportedModule::Group GroupOf(const ImportedModule* root, const ModuleImports& imports)
        {
            ImportedModule::Group group;
            group.push_back(root);
            for (std::size_t i = 0; i != group.size(); ++i)
            {
                if (const auto* imported = imports.Of(group[i]))
                {
                    for (const auto* module : *imported)
                    {
                        if (std::find(group.begin(), group.end(), module) == group.end())
                        {
                            group.push_back(module);
                        }
                    }
                }
            }
            return group;
        }
        // Which of `group` stay: a module whose load is still the latest of its name, which a later import shares, one
        // a module outside the group imported, and what those imported. Throws std::bad_alloc
        SmallVector<bool, 8> StayingIn(const ImportedModule::Group& group, const ModuleImports& imports, const SharedResults& results) const
        {
            const auto indexOf = [&group](const ImportedModule* module) { return static_cast<std::size_t>(std::find(group.begin(), group.end(), module) - group.begin()); };
            // The importers each member has in the group
            SmallVector<unsigned, 8> inGroup(group.size(), 0U);
            for (const auto* importer : group)
            {
                if (const auto* imported = imports.Of(importer))
                {
                    for (const auto* module : *imported)
                    {
                        ++inGroup[indexOf(module)];
                    }
                }
            }
            SmallVector<bool, 8> stays(group.size(), false);
            for (std::size_t i = 1; i != group.size(); ++i)
            {
                const auto result = results.find(group[i]);
                stays[i] = imports.ImportersOf(group[i]) != inGroup[i] || (result != results.end() && IsLiveLoad(result->second));
            }
            SpreadStaying(group, imports, stays);
            return stays;
        }
        // Marks what a staying member of `group` imported as staying too, transitively
        static void SpreadStaying(const ImportedModule::Group& group, const ModuleImports& imports, SmallVector<bool, 8>& stays) noexcept
        {
            const auto indexOf = [&group](const ImportedModule* module) { return static_cast<std::size_t>(std::find(group.begin(), group.end(), module) - group.begin()); };
            for (bool changed = true; changed;)
            {
                changed = false;
                for (std::size_t i = 0; i != group.size(); ++i)
                {
                    const auto* imported = stays[i] ? imports.Of(group[i]) : nullptr;
                    if (!imported)
                    {
                        continue;
                    }
                    for (const auto* module : *imported)
                    {
                        changed = changed || !stays[indexOf(module)];
                        stays[indexOf(module)] = true;
                    }
                }
            }
        }
        // Ends the modules `ending`, telling `forget`, and lets go of the imports they took part in: a staying module
        // that nothing imports any more is forgotten too
        template<typename Forget>
        void EndGroup(const ImportedModule::Group& ending, const ImportedModule::Group& staying, ModuleImports& imports, const Forget& forget) noexcept
        {
            const auto isEnding = [&ending](const ImportedModule* module) { return std::find(ending.begin(), ending.end(), module) != ending.end(); };
            std::for_each(ending.begin(), ending.end(), forget);
            for (const auto* module : ending)
            {
                imports.Erase(module);
            }
            for (const auto* module : staying)
            {
                if (imports.ImportersOf(module) == 0)
                {
                    forget(module);
                }
            }
            auto& loaded = *m_loaded;
            loaded.sharedModules.erase(std::remove_if(loaded.sharedModules.begin(), loaded.sharedModules.end(), [&isEnding](const auto& entry) { return isEnding(entry.second); }),
                                       loaded.sharedModules.end());
            // Freed uncounted, as PruneReplaced frees the tree: the modules were made by an earlier call. The newest
            // first, as a render ends them
            const UncountedMemoryScope uncounted;
            auto& modules = loaded.modules;
            for (auto p = modules.size(); p-- != 0;)
            {
                if (isEnding(modules[p].get()))
                {
                    modules[p].reset();
                }
            }
            modules.erase(std::remove(modules.begin(), modules.end(), nullptr), modules.end());
        }

        struct LoadedTemplates
        {
            LoadedTemplates() = default;
            LoadedTemplates(const LoadedTemplates&) = delete;
            LoadedTemplates(LoadedTemplates&&) = delete;
            LoadedTemplates& operator=(const LoadedTemplates&) = delete;
            LoadedTemplates& operator=(LoadedTemplates&&) = delete;
            // Out of line, so that a render that loads nothing only checks for none
            JINJA2CPP_NOINLINE_INLINE ~LoadedTemplates() = default;

            // Templates() under a keeper, shared with the `self` and super() stacks the render ends (SharedTemplates)
            std::shared_ptr<SharedTemplateTable> sharedTable;
            // IncludingLoopUndefined
            std::optional<InternalValue> loopUndefined;
            // UnsetName
            InternalValueMap unsetNames;
            std::unordered_map<std::string, LoadedTemplate> byName;
            // Results that are not the first for their name: templates reloaded during the render
            std::list<LoadTemplateResult> replaced;
            // The trees PruneReplaced took out of `replaced` that a value still kept alive (TreeOwner)
            std::vector<std::pair<ArenaView, std::weak_ptr<const void>>> released;
            // The errors of names that are not strings, which no statement keeps past its throw
            std::list<LoadTemplateResult> invalidNames;
            // The trees of the templates above, and of the rendered one, that handles link to
            TemplateSlots templates;
            // What each `include` of a constant name loaded (FindLoadedBy). A render has few
            // such statements, so a list beats hashing
            std::vector<std::pair<const void*, const LoadTemplateResult*>> bySite;
            // The modules the render imported, freed before the trees their macros run in
            std::vector<std::unique_ptr<ImportedModule>> modules;
            // The name the last tag load joined (LoadJoined, docs/tasks/0410); empty when it joined none
            std::optional<std::string> joinedName;
            // The modules imported without context, by the template they were made from. A
            // render imports few templates, so a list beats hashing
            std::vector<std::pair<const LoadTemplateResult*, ImportedModule*>> sharedModules;
            // The modules host's calls made that a closure stored past them keeps (EndCall, docs/tasks/0312)
            std::vector<const ImportedModule*> storedKept;
            // A call noted a store since the last walk of EndCall
            bool mayHaveStored = false;
        };
        // Made on the first lookup or handle, so a render that loads nothing does not pay for it
        LoadedTemplates& Loaded() const
        {
            if (!m_loaded)
            {
                m_loaded = std::make_unique<LoadedTemplates>();
            }
            return *m_loaded;
        }
        // The name the tag in `from` is loaded by: the function's result for a name it was given. Names that are not
        // strings, and tags of a template without a name, are loaded as written
        JINJA2CPP_NOINLINE const LoadTemplateResult& LoadJoined(const JoinPathFunction& join, const InternalValue& name, const ArenaView& from, const void* /*site*/) const
        {
            auto& joined = Loaded().joinedName;
            joined.reset();
            const auto* origin = from.Origin();
            auto text = GetAsSameString(std::string(), name);
            if (!origin || !origin->name || !origin->isNamed || !text)
            {
                return LoadTemplate(name);
            }
            // Before the load registers anything: what the function throws leaves the render as it was
            joined = join(text.value(), *origin->name);
            return LoadTemplate(*joined);
        }
        mutable std::unique_ptr<LoadedTemplates> m_loaded;
        // SetKeeper's: null but for a render nested in another one that shares its globals
        CycleCollector* m_keeper = nullptr;
        // A template this render loaded, which a value it stores in a shared global may run in or
        // view once this render has ended (docs/tasks/0481). Throws std::bad_alloc
        void KeepLoaded(const LoadTemplateResult& result) const
        {
            if (!m_keeper)
            {
                return;
            }
            std::visit(
                [this](const auto& loaded) {
                    if constexpr (!std::is_same_v<std::decay_t<decltype(loaded)>, NoneValue>)
                    {
                        if (loaded)
                        {
                            // Owned before it is counted: a tree the budget refuses is still named by what the
                            // render made of it, which goes with the failure
                            Loaded().sharedTable->trees.push_back(std::shared_ptr<const void>(loaded.value()));
                            m_keeper->KeepNewTree(loaded.value());
                        }
                    }
                },
                result);
        }
        // lipsum's generator: default-seeded, so each render draws the same text
        std::minstd_rand m_random;
        RenderWorkspace* m_workspace = nullptr;
    };

    // Keeps the environment's state alive for as long as the template lives
    TemplateEnv m_envHandle;
    TemplateEnv* m_env{};
    // Shared with the other templates of the environment
    detail::LoadSettingsPtr m_settings;
public:
    // What a render that keeps this template past its own render counts against its memory budget: the object, its
    // nodes and the text they point into (CycleCollector::KeepTree, docs/tasks/0492)
    [[nodiscard]] std::uint64_t TreeBytes() const noexcept
    {
        std::uint64_t bytes = sizeof(*this) + m_nodes.Bytes() + (m_source.capacity() * sizeof(CharT));
        if (m_spilledSource)
        {
            bytes += sizeof(*m_spilledSource) + (m_spilledSource->capacity() * sizeof(CharT));
        }
        if (m_convertedTexts)
        {
            for (const auto& text : *m_convertedTexts)
            {
                bytes += sizeof(text) + (text.capacity() * sizeof(CharT));
            }
        }
        return bytes;
    }

private:
    // The source the tree points into: the one of a Load that ran inside or after the first (spilled), else the
    // first Load's own (Load)
    [[nodiscard]] const std::basic_string<CharT>* Source() const
    {
        if (m_spilledSource)
        {
            return m_spilledSource.get();
        }
        return m_hasSource ? &m_source : nullptr;
    }
    std::basic_string<CharT> m_source;
    std::unique_ptr<std::basic_string<CharT>> m_spilledSource;
    bool m_hasSource = false;
    // The first Load is running: a Load from host code it calls parses into a source of its own
    bool m_loading = false;
    // Host code the first Load called replaced this template, which the process-wide list keeps
    // until the Load returned (KeepWhileLoading)
    bool m_keptWhileLoading = false;
    // Text the tree points to besides the source (newline_sequence copies), if any
    std::unique_ptr<std::forward_list<std::basic_string<CharT>>> m_convertedTexts;
    std::string m_templateName;
    bool m_isNamed = false;
    // What the autoescapeSelector chose at Load, false without one
    bool m_selectedAutoescape = false;
    bool m_mayReadLoop = false;
    // Owns the tree
    SealedArena m_nodes;
    NodeRef<TemplateRenderer> m_renderer;
    // The size of the output to reserve. It has cache lines of its own, so that a store to it does
    // not evict the fields around it from the other cores rendering the template (docs/tasks/0138);
    // padded rather than aligned, which would need aligned allocation
    struct OutputSizeHint // NOLINT(cppcoreguidelines-pro-type-member-init): the padding is left uninitialized on purpose
    {
        static constexpr size_t CacheLineSize = 64;
        // Never read, so left uninitialized: a Load does not pay for zeroing them
        std::array<char, CacheLineSize> padBefore;
        std::atomic<size_t> value{ 0 };
        std::array<char, CacheLineSize> padAfter;
    };
    mutable OutputSizeHint m_outputSizeHint;
    mutable std::optional<GenericMap> m_metadata JINJA2CPP_GUARDED_BY(m_metadataMutex);
    mutable detail::Mutex m_metadataMutex;
    // The metadata block; its type is the settings' defaultMetadataType, left empty here (GetMetadataRaw fills it)
    MetadataInfo<CharT> m_metadataInfo;
    // The source and name the tree's render errors are located in; read on an error only
    detail::TemplateOrigin m_origin;
};

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_TEMPLATE_IMPL_H
