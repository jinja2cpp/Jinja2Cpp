#ifndef JINJA2CPP_SRC_RENDER_CONTEXT_H
#define JINJA2CPP_SRC_RENDER_CONTEXT_H

#include "contracts.h"
#include "dialect.h"
#include "hash_map.h"
#include "internal_value.h"
#include "load_settings.h"
#include "lookup_result.h"
#include "node_arena.h"
#include "params_table.h"
#include "sandbox_policy.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"
#include "template_slots.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/prompt.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/value.h>

#include <nonstd/expected.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

// A name lookup is inlined whole into the name expression that makes it: compilers otherwise
// split it at different points, and a lookup made out of line takes the address of the
// name, which costs the caller a stack protector (docs/tasks/0129)
// The rare paths it calls stay in the header too, out of line: the library exports nothing
// from src/, and the tests use RenderContext against the shared library as well
#ifdef _MSC_VER
#define JINJA2CPP_ALWAYS_INLINE __forceinline
#define JINJA2CPP_NOINLINE_INLINE __declspec(noinline) inline
#else
#define JINJA2CPP_ALWAYS_INLINE inline __attribute__((always_inline))
#define JINJA2CPP_NOINLINE_INLINE __attribute__((noinline)) inline
#endif

namespace jinja2
{
inline namespace v2
{
template<typename CharT>
class TemplateImpl;

struct BlocksStack;
struct SelfBlocks;
class TemplateRenderer; // NOLINT(cppcoreguidelines-virtual-class-destructor): forward declaration, the class is defined elsewhere (task 0600)
class ImportedModule;
class RenderContext;
namespace detail
{
struct GenerationTracker;
}

// A render of a template as the parent of the one that extends it (TemplateRenderer::RenderAsParent)
struct ParentRender
{
    // The `self` the child set at its top level, which a parent with no `self` of its own reads
    const InternalValue* childSelf = nullptr;
    // How many scopes below the parent's own top scope hold the names the templates that extend it set at their top
    // levels (docs/tasks/0659)
    std::uint32_t childScopes = 0;
};

// Which of Jinja2's EvalContexts a context runs under, one per rendered template and its parents
struct EvalContextRef
{
    // Two contexts with the same id share the EvalContext (RenderContext::NewEvalContext)
    std::uint32_t id = 0;
    // The template's own setting, which eval_ctx.autoescape has again once the template has ended
    bool setting = false;
};

// One template's code running, in an inheritance chain: Jinja2's root render function
struct TemplateFrame
{
    const BlocksStack* blocks = nullptr;
    // The same stack where `extends` may add the parent's blocks to it; null for a template that extends nothing
    BlocksStack* extendable = nullptr;
    // A parent's: what its children left it, which outlives the frame; else null
    const ParentRender* asParent = nullptr;
    // Set by `extends`; from then on this template's top-level output is dropped
    TemplateNode<TemplateRenderer> parent;
    // The top level has no `self` of its own: it reads the name as any other (NodeArena::SelfUse).
    // In the padding after `parent`: a field that grows the zeroed part of the frame turns its
    // initialisation in TemplateRenderer::RenderBody into a `rep stos`, a dozen instructions
    bool selfFromContext = false;
    // Scopes visible to the template's top level, and so to unscoped blocks
    size_t baseDepth = 0;
    // The template's `self`, made when a name first asks for it (docs/tasks/0139)
    std::optional<InternalValue> self;
    // `self` is a stored self's cached one (ClosureCapture::frameSelf), whose blocks keep nothing: a name reading it gets
    // one whose blocks keep the capture, so a block stored from it outlives the callable that ran (docs/tasks/0639)
    bool selfKeepsNothing = false;
    // Of an ended template, entered for a call of one of its closures on the caller's own context, whose frame is
    // `outer` (EnterEndedTemplateFrame)
    bool isEnded = false;
    // The template's EvalContextRef, in the padding. What is made for the template's `self` and super() takes it from
    // here: the context they are homed at may be running a macro of another template (docs/tasks/0717)
    bool evalContextSetting = false;
    std::uint32_t evalContextId = 0;
    void SetEvalContext(const EvalContextRef& evalContext)
    {
        evalContextId = evalContext.id;
        evalContextSetting = evalContext.setting;
    }
    // Of one call of a kept `self` or super(), whose top level is this copy, which that call sees: not the frame of the
    // template, which may run still, for what sees that live (SelfBlockCall::LiveFrame); else null
    const InternalValueMap* copy = nullptr;
    // The name `self` prints (Jinja2's context name): the template's own, the first of an
    // inheritance chain's for its parents; empty for a template loaded from a string. In the
    // tree of that template, which the render keeps
    std::string_view name;
    [[nodiscard]] const InternalValue* ChildSelf() const { return asParent ? asParent->childSelf : nullptr; }
    [[nodiscard]] std::uint32_t ChildScopes() const { return asParent ? asParent->childScopes : 0; }
    // The frame this one was entered from (an importer, for a macro it imported); only
    // compared, so that `self` finds the template it came from
    TemplateFrame* outer = nullptr;
};


// A `break` or `continue` on its way to the loop it belongs to: set by the statement, it
// stops the bodies that enclose it until the loop takes it
enum class LoopControl
{
    None,
    Break,
    Continue
};

struct IRendererCallback : IComparable
{
    // `settings`, which outlive the callback, are those of the template it renders
    explicit IRendererCallback(const detail::LoadSettings& settings) noexcept
        : m_loadSettings(&settings)
    {
    }
    IRendererCallback(const IRendererCallback&) = delete;
    IRendererCallback(IRendererCallback&&) = delete;
    IRendererCallback& operator=(const IRendererCallback&) = delete;
    IRendererCallback& operator=(IRendererCallback&&) = delete;
    ~IRendererCallback() override = default;
    virtual TargetString GetAsTargetString(const InternalValue& val) = 0;
    // Whether the template renders to std::wstring, so that a string value of that width can be
    // escaped or written without rendering it first
    [[nodiscard]] virtual bool IsWideTarget() const = 0;
    virtual OutStream GetStreamOnString(TargetString& str) = 0;
    using LoadTemplateResult = std::variant<NoneValue,
                                            nonstd::expected<std::shared_ptr<TemplateImpl<char>>, ErrorInfo>,
                                            nonstd::expected<std::shared_ptr<TemplateImpl<wchar_t>>, ErrorInfoW>>;
    // The template `include`, `extends` or `import` names. A render resolves each name once and keeps the result
    // until it ends, so the reference stays valid for the rest of the render (docs/tasks/0105)
    [[nodiscard]] virtual const LoadTemplateResult& LoadTemplate(const std::string& fileName) const = 0;
    [[nodiscard]] virtual const LoadTemplateResult& LoadTemplate(const InternalValue& fileName) const = 0;
    // The template an `include`, `import`, `from` or `extends` tag in the tree `from` names, loaded as LoadTemplate loads
    // it, but joined with the name of the template `from` belongs to first when the environment has a join-path
    // function (TemplateEnv::SetJoinPath, docs/tasks/0410). `site` is the statement
    [[nodiscard]] virtual const LoadTemplateResult& LoadTemplateAt(const InternalValue& name, const ArenaView& /*from*/, const void* /*site*/) const { return LoadTemplate(name); }
    // The name the last LoadTemplateAt joined, null when it joined none
    [[nodiscard]] virtual const std::string* LastJoinedName() const { return nullptr; }
    // What the statement `site`, whose template name is a constant, loaded earlier in this
    // render, so that it does not look the name up again (docs/tasks/0154); null before its
    // first use, and always with TemplateLookup::EveryUse, where each use looks it up
    [[nodiscard]] virtual const LoadTemplateResult* FindLoadedBy(const void* /*site*/) const { return nullptr; }
    virtual void SetLoadedBy(const void* /*site*/, const LoadTemplateResult& /*tpl*/) const {}
    // Always throws: callers rely on it not returning (docs/tasks/0055)
    [[noreturn]] virtual void ThrowRuntimeError(ErrorCode code, ValuesList extraParams) = 0;
    // The settings, the dialect, the sandbox and the prompt escaper are the template's, read through the one pointer
    // the callback is made with: not virtuals, and not a field each, which every render would store (docs/tasks/0164)
    [[nodiscard]] const Settings& GetSettings() const noexcept { return m_loadSettings->settings; }
    // What a preset changed besides the settings (load_settings.h)
    [[nodiscard]] detail::Dialect GetDialect() const noexcept { return m_loadSettings->dialect; }
    // The sandbox policy of the template (src/sandbox_policy.h), null for none. The methods of a value ask it each time
    // one is found
    [[nodiscard]] const IEngineSandboxPolicy* GetSandboxPolicy() const noexcept { return m_loadSettings->sandboxPolicy.get(); }
    // The environment the template was loaded in, if any
    [[nodiscard]] virtual TemplateEnv* GetEnv() const { return nullptr; }
    // The random generator of lipsum, one per render
    virtual std::minstd_rand& GetRandomEngine() = 0;
    // A value of the global scope is about to be changed in place: the scope must not be
    // reused by a later render (docs/tasks/0139)
    virtual void GlobalScopeWritten() {}

    // The templates this render runs, for the handles that link to their nodes (0118 P4b)
    virtual TemplateSlots& Templates() = 0;
    // Keeps `module`, made by an `import`, until the render ends (docs/tasks/0167)
    virtual ImportedModule& AddModule(std::unique_ptr<ImportedModule> module) = 0;
    // Whether the render may end a module imported with context before it ends (ReleaseModule): a render of its own, not
    // a call of a module's export nor one an outer render outlives
    [[nodiscard]] virtual bool ReleasesModules() const { return false; }
    // Ends the modules imported with context just before the one made last that nothing reaches any more
    // (ImportedModule::ReachedFromOutside): an import in a loop keeps one module (docs/tasks/0609)
    virtual void ReleaseModule() {}
    // The undefined an include in a loop binds `loop` to when the loop is not its own (HideIncludingLoop): one that
    // carries the name, which the render may make once and reuse
    [[nodiscard]] virtual InternalValue IncludingLoopUndefined(const RenderContext& context);
    // The undefined that stands for the unset `name` in the copies that kept closures read: a block called many times
    // copies its unset names each time, which the render may make once and share (docs/tasks/0729)
    [[nodiscard]] virtual InternalValue UnsetName(const RenderContext& context, const HashedName& name);
    // Lets the render's later imports of `tpl` without context share `module`, one of the
    // render's that rendered `tpl` to its end, as Jinja2 shares it (FindModule)
    virtual void ShareModule(const LoadTemplateResult& tpl, ImportedModule& module) = 0;
    // The module of `tpl` imported without context earlier in this render; null when none
    [[nodiscard]] virtual ImportedModule* FindModule(const LoadTemplateResult& tpl) const = 0;
    // Whether a module imported with context now ends with the host's call that imports it,
    // not with the render: a call of a Template::MakeModule export (docs/tasks/0301)
    [[nodiscard]] virtual bool ModulesEndWithCall() const { return false; }
    // Whether a host's call of a module's macro runs (Template::MakeModule): a failure out of it reaches the host, and a
    // later call may run a closure a frame that failed stored, which sees the names that frame held (docs/tasks/0608)
    [[nodiscard]] virtual bool InHostCall() const { return false; }
    // Whether the render ends before an outer render that shares its globals, which may call the closures it
    // stores there: its modules' closures keep what they see, as an include's do (docs/tasks/0491)
    [[nodiscard]] virtual bool EndsBeforeOuterRender() const { return false; }
    // The table Templates() gives, shared with the `self` and super() values that may outlive this render while an
    // outer one calls them (EndsBeforeOuterRender); null when nothing outlives the render
    [[nodiscard]] virtual std::shared_ptr<TemplateSlots> SharedTemplates() const { return nullptr; }
    // A module imported without context renders its top level, which is shared on: what it
    // imports with context lives as long as it does, not with the call (docs/tasks/0301).
    // Returns a token for LeaveSharedModule, told whether the module was shared
    virtual std::size_t EnterSharedModule() { return 0; }
    virtual void LeaveSharedModule(std::size_t /*token*/, bool /*shared*/) {}

    // Whether a value that views a template's tree (a macro, a recursive loop, an imported module) holds the tree's
    // owner, because a module's callback frees the trees a source change replaced (docs/tasks/0482). A plain field,
    // read where such a value is made: a render that does not free trees pays one branch there
    [[nodiscard]] bool KeepsTreesByValue() const noexcept { return m_keepsTreesByValue; }
    // What keeps the tree `nodes` of a template this render loaded alive: null when nothing frees it (a plain render,
    // which keeps every tree until it ends) or for a tree this render does not know. Asked only if KeepsTreesByValue
    [[nodiscard]] virtual std::shared_ptr<const void> TreeOwner(const ArenaView& /*nodes*/) const { return nullptr; }

    // The escaper of AutoescapeMode::Prompt, null in HTML mode. Read where a value is escaped (MarkupEscape,
    // WriteEscaped), so that it costs a load, not a virtual call (docs/tasks/0358)
    [[nodiscard]] const detail::PromptEscaperImpl* GetPromptEscaper() const noexcept { return m_loadSettings->promptEscaper; }
    [[nodiscard]] bool IsPromptMode() const noexcept { return m_loadSettings->promptEscaper != nullptr; }
    // Where the render records its `{% generation %}` blocks (RenderOptions::generationSpans), null for none. A field,
    // as the sandbox policy is: GenerationFreeze asks it where a macro or a call block runs (docs/tasks/0377)
    [[nodiscard]] detail::GenerationTracker* GetGenerationTracker() const noexcept { return m_generationTracker; }
    void SetGenerationTracker(detail::GenerationTracker* tracker) noexcept { m_generationTracker = tracker; }
    // The filter policies urlize, truncate and tojson read: the render's own (RenderOptions::filterPolicies) or the
    // template's settings. Asked where a filter runs, never per node
    [[nodiscard]] const FilterPolicies& GetFilterPolicies() const { return m_filterPolicies ? *m_filterPolicies : GetSettings().filterPolicies; }
    void SetFilterPolicies(const FilterPolicies* policies) noexcept { m_filterPolicies = policies; }
    // The render's own policies (SetFilterPolicies), null for the template's settings
    [[nodiscard]] const FilterPolicies* OwnFilterPolicies() const noexcept { return m_filterPolicies; }

protected:
    // Called once, by the callback of a module that frees replaced trees
    void SetKeepsTreesByValue() noexcept { m_keepsTreesByValue = true; }

private:
    const detail::LoadSettings* m_loadSettings;
    detail::GenerationTracker* m_generationTracker = nullptr;
    const FilterPolicies* m_filterPolicies = nullptr;
    bool m_keepsTreesByValue = false;
};

// The slots where names were last found (docs/tasks/0100 idea 7). An entry holds the slot
// a name expression resolved to and the epoch of the context it was looked up in; a context
// takes a new epoch whenever any lookup could resolve elsewhere (a module scope bound, a
// scope entered with names in it) and on each copy, so an entry of an older epoch is never
// used. Epochs never repeat, so one cache serves every render on a thread, and a render
// does not pay for clearing it. A change that can move the lookups of some names only (a
// name added to or removed from a scope, a scope with names cleared or left, a slot bound
// for the first time or unbound) drops the entries of those names instead (Forget,
// docs/tasks/0158), so that the other names stay cached.
//
// Nothing drops the entries of a template that goes away (0118 P5b): an entry is keyed by the
// address of a name expression, and a render keeps every template whose nodes it runs alive
// until it ends (TemplateSlots, LoadedTemplates), while each render starts with an epoch of
// its own. So another tree at the same addresses is seen only under a later epoch, which
// no entry of the freed one holds. A render must not make nodes, nor run a tree it does not
// keep alive, under an epoch that outlives the tree.
// A render nested in another one that shares its globals (docs/tasks/0521) may end before the
// outer one runs its code, which then runs under the outer render's epoch or a fresh one, as a
// closure it was handed is called: the nested render's own epochs went with its contexts, and the
// callable that runs the tree holds it (TreeOwner), so the rule holds.
class LookupCache
{
public:
    // The entries, in Buckets groups of Ways by the hash of the name. The entries of a bucket
    // are dropped together, which costs a lookup, never a wrong slot
    static constexpr uint32_t Ways = 4;
    static constexpr uint32_t Buckets = 32;
    static constexpr uint32_t Size = Buckets * Ways;
    // A scope keeps the buckets of its names as one bit each (ScopeStack::Buckets)
    static_assert(Buckets <= 32);

    static LookupCache& ForThisThread()
    {
#ifdef JINJA2CPP_HOT_TLS_INITIAL_EXEC
        // On the heap: with the initial-exec TLS model the library's thread-locals then fit the
        // loader's static TLS reserve (JINJA2CPP_TLS_INITIAL_EXEC, docs/tasks/0514)
        thread_local std::unique_ptr<LookupCache> cache;
        if (!cache)
        {
            cache = std::make_unique<LookupCache>();
        }
        return *cache;
#else
        thread_local LookupCache cache;
        return cache;
#endif
    }

    // An entry is kept as its key, in an array of the keys, and the rest: dropping the
    // entries of a bucket then clears Ways keys side by side
    struct Entry
    {
        uint64_t epoch = 0;
        LookupResult slot;
    };

    uint64_t NewEpoch() { return ++m_lastEpoch; }
    // The entry a new name expression for a name with hash `hash` uses: one of the Ways
    // entries of the name's bucket, so that Forget finds the entries of a name without a
    // search. Expressions of a bucket take its entries in turn, so the names of a template
    // share none until more than Ways of them fall in one bucket. Hashing the address of the
    // expression made two names in one loop share an entry or not depending on where the
    // heap put them, and the work of a loop with it (up to +3.5% instructions, docs/tasks/0139)
    static uint32_t NewSlot(size_t hash)
    {
        static std::array<std::atomic<uint32_t>, Buckets> next{};
        const auto bucket = BucketOf(hash);
        return (bucket * Ways) + (next[bucket].fetch_add(1, std::memory_order_relaxed) % Ways);
    }
    // The bucket of the names with hash `hash`
    static uint32_t BucketOf(size_t hash) { return static_cast<uint32_t>(hash % Buckets); }
    // Drops the entries of the names of `bucket`
    void Forget(uint32_t bucket) { std::fill_n(&m_keys[static_cast<size_t>(bucket) * Ways], Ways, nullptr); }
    // The key of entry `slot`: the expression that looked the name up, null when the entry
    // holds none. `slot` is the expression's NewSlot
    [[nodiscard]] const void* KeyAt(uint32_t slot) const { return m_keys[slot]; }
    Entry& At(uint32_t slot) { return m_entries[slot]; }
    void Store(uint32_t slot, const void* key, const Entry& entry)
    {
        m_keys[slot] = key;
        m_entries[slot] = entry;
    }

private:
    uint64_t m_lastEpoch = 0;
    std::array<const void*, Size> m_keys{};
    std::array<Entry, Size> m_entries{};
};

class RenderContext;
class ClosureSite;
struct ClosureCapture;
struct ClosureHome;
// What the copy of an ended frame stands for (ClosureCapture::kind, RenderContext::EnterCapturedScope)
enum class CapturedFrame : uint8_t
{
    // The names of frames a closure saw: a macro's, a branch's, those a scoped block's body set
    Locals,
    // The names a loop, `with`, `filter`, `autoescape` or block `set` body reset as it ended (FrameEnd::Soft):
    // undefined to the closure, which an include or import with context passes over (docs/tasks/0663)
    Reset,
    // Every name from the first scope up at an included or imported template's top level: what its context held
    Context,
    // Every name from the first scope up in a scoped block call but its body's: its derived context
    Derived,
};
// What a call of a closure sees of the frames it was defined in, which have ended
// (ClosureCapture, ClosureSite::Kept): their copies, the innermost frame's first, each over
// the ones after it
struct ClosureKept
{
    SmallVector<std::shared_ptr<const InternalValueMap>, 2> frames;
    // The capture of each of `frames`, which the call's capture holds while it enters them (EnterCapturedScope)
    SmallVector<const ClosureCapture*, 2> captures;
    // The capture the call read them through, whose chain (ClosureCapture::outer) holds each of `captures`: a closure
    // of a copy whose own capture has gone takes the one of its copy (MacroStatement::StrengthenCapture, docs/tasks/0677)
    std::shared_ptr<ClosureCapture> head;
};
// How a frame that may hold closures ends (RenderContext::CaptureClosures)
struct FrameEnd
{
    // The frame's scopes are the ones from `count` up (scope `count - 1` and those above it);
    // 0: every scope of the context, which ends
    size_t count = 0;
    // Whether the closures keep the names the frame holds (a call of a macro, a block, an
    // included template), and those of the scopes from `copyFrom` up below them; else their
    // names read as undefined once the frame has ended (a loop or a `with`: Jinja2 prints its
    // `missing` sentinel there)
    bool copies = false;
    size_t copyFrom = 0;
    // The scopes below the frame the closures see, live while those run, kept when they end
    // (ClosureCapture::outer); 0 for none: the copy has all
    size_t continuation = 0;
    // The names a loop or a `with`, `filter` or `autoescape` body stores, which its closures read as
    // undefined once it has ended, besides those its scopes hold then (NameResolver::NamesResetAtEnd)
    // A block call's: the names Jinja2 resolves into locals of the block as it starts, which its closures keep
    // (NameResolver::MakeAliases)
    Span<const SlotName> resets{}; // NOLINT(readability-redundant-member-init): GCC warns of the aggregate inits that omit it
    // A block call's: below it is its template's context (ClosureCapture::isOfBlock)
    bool isBlock = false;

    // A macro call's scope `count - 1`, which sees the scopes below `link`
    // (ScopeView::NoLink: below its own)
    static FrameEnd Call(size_t count, size_t link) { return { count, true, count - 1, std::min(link, count - 1), {} }; }
    // A loop's scopes from `count - 1` up, or a `with`, `filter` or `autoescape` body's
    static FrameEnd Soft(size_t count, Span<const SlotName> resets = {}) { return { count, false, 0, count - 1, resets }; }
    // A loop's or a `with`, `filter` or `autoescape` body's, when a stop leaves it (docs/tasks/0479): Jinja2 never
    // reaches the end of the body, which resets the names it bound, so its closures keep them (docs/tasks/0504)
    static FrameEnd Stopped(size_t count) { return { count, true, count - 1, count - 1, {} }; }
};
// The names a module's top level imported and has not set again since: Jinja2 exports none of
// them (docs/tasks/0299)
using ModuleImports = std::vector<std::string>;
class HomeCall;
class EvalContextScope;

// A scope of a RenderContext open for writing. Every write to a scope goes through it, so
// that adding a name forgets the cached lookups of that name and records its bucket for when
// the scope is cleared or left; changing the value of a name already there forgets none, since
// its slot stays in place. Nor does adding a name move the values of the others: a scope keeps
// its values in segments that never move (detail::StableMap); an erase moves one, Erase forgets it
static_assert(detail::KeepsValuesInPlace<InternalValueMap>::value, "the lookup cache keeps pointers to scope values (docs/tasks/0158)");
class ScopeRef
{
public:
    // `buckets` are those of the names added to `map` (ScopeStack::Buckets)
    ScopeRef(RenderContext& context, InternalValueMap& map, uint32_t& buckets)
        : m_context(&context)
        , m_map(&map)
        , m_buckets(&buckets)
    {
    }

    template<typename Key>
    InternalValue& operator[](Key&& name);
    // By a name the parse tree holds, with its hash
    InternalValue& ForName(const HashedName& name);
    void Erase(const std::string& name);
    void Clear();
    // Empties the scope as Clear does, handing what it held to `kept` (what `kept` held goes): the last pass of a
    // recursive loop's body, which its closures read once the loop ends (docs/tasks/0537)
    void MoveTo(InternalValueMap& kept);
    // Puts back what MoveTo handed to `kept` in the empty scope, emptying `kept`
    void RestoreFrom(InternalValueMap& kept);
    [[nodiscard]] bool empty() const { return m_map->empty(); }
    [[nodiscard]] const InternalValueMap& Map() const { return *m_map; }

private:
    RenderContext* m_context;
    InternalValueMap* m_map;
    uint32_t* m_buckets;
};

// The scopes of a RenderContext, innermost last, in chunks of ChunkSize. The first chunk
// lives inside the context, so a nested context (an include, a block, a `with`) allocates
// nothing for its scopes (docs/tasks/0129); deeper scopes go to chunks allocated on first
// use and kept until the context ends. A scope stays where it is until it is removed: the
// macro code and ScopeRef hold references to a scope across EnterScope, and lookups keep
// pointers to the values in it (docs/tasks/0088, 0104). A scope a closure is defined in gets
// a serial (Stamp), so that the closure can tell it from another scope pushed later at the
// same index (docs/design/0038-lexical-scoping-plan.md)
class ScopeStack
{
public:
    // Enough for a loop in a loop in a macro called in a loop, with a `with` or two
    static constexpr size_t ChunkSize = 8;

    ScopeStack() noexcept = default;
    // Delegates, so that the scopes copied so far are destroyed if a copy throws
    ScopeStack(const ScopeStack& other)
        : ScopeStack()
    {
        for (size_t idx = 0; idx != other.m_size; ++idx)
        {
            Push(other[idx]);
            // A copy is another stack: its scopes have no serial yet
            Buckets(idx) = other.Buckets(idx);
        }
    }
    ScopeStack(ScopeStack&&) = delete;
    ScopeStack& operator=(const ScopeStack&) = delete;
    ScopeStack& operator=(ScopeStack&&) = delete;
    ~ScopeStack()
    {
        while (m_size)
        {
            pop_back();
        }
    }

    [[nodiscard]] size_t size() const { return m_size; }
    [[nodiscard]] bool empty() const { return m_size == 0; }

    template<typename... Args>
    JINJA2CPP_HOT_INLINE InternalValueMap& Push(Args&&... args)
    {
        if (m_size < ChunkSize)
        {
            // One store for the buckets and the serial
            m_first.marks[m_size] = {};
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): ScopeStack keeps its first chunk of scopes as raw storage in a union with the marks
        auto* slot = m_size < ChunkSize ? &m_first.maps[m_size] : DeepSlot();
        // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): placement new into the stack's own storage
        auto* result = new (slot) InternalValueMap(std::forward<Args>(args)...);
        ++m_size;
        return *result;
    }
    void pop_back()
    {
        --m_size;
        (*this)[m_size].~InternalValueMap();
    }
    InternalValueMap& back() { return (*this)[m_size - 1]; }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): ScopeStack's chunked storage
    InternalValueMap& operator[](size_t idx) { return idx < ChunkSize ? m_first.maps[idx] : m_more[(idx / ChunkSize) - 1]->maps[idx % ChunkSize]; }
    const InternalValueMap& operator[](size_t idx) const
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): ScopeStack's chunked storage
        return idx < ChunkSize ? m_first.maps[idx] : m_more[(idx / ChunkSize) - 1]->maps[idx % ChunkSize];
    }

    // The lookup cache buckets (LookupCache::BucketOf) of the names added to scope `idx` since it
    // was pushed or last cleared, one bit each: the lookups of these names are forgotten when
    // the scope is cleared or left, without hashing its names (docs/tasks/0158)
    uint32_t& Buckets(size_t idx) { return Marks(idx).buckets; }
    [[nodiscard]] uint32_t Buckets(size_t idx) const { return Marks(idx).buckets; }

    // The serial of scope `idx`, given on first use: never the same for two scopes (until the
    // count wraps after 2^32 stamps), so that a scope recorded by its serial is
    // known to be gone once its index holds another one. 0 for a scope not stamped yet
    uint32_t Stamp(size_t idx)
    {
        auto& serial = Marks(idx).serial;
        if (serial == 0)
        {
            // Rare: once per scope a closure is defined in. One count for every stack, so
            // that a copied stack shares no serial with its source either
            static std::atomic<uint32_t> lastSerial{ 0 };
            serial = lastSerial.fetch_add(1, std::memory_order_relaxed) + 1;
        }
        return serial;
    }
    [[nodiscard]] uint32_t Serial(size_t idx) const { return Marks(idx).serial; }

    // The scopes of the first chunk, the first min(size(), ChunkSize) of the stack
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): ScopeStack's chunked storage
    [[nodiscard]] const InternalValueMap* FirstChunk() const { return m_first.maps; }

    bool operator==(const ScopeStack& other) const
    {
        if (m_size != other.m_size)
        {
            return false;
        }
        for (size_t idx = 0; idx != m_size; ++idx)
        {
            if ((*this)[idx] != other[idx])
            {
                return false;
            }
        }
        return true;
    }
    bool operator!=(const ScopeStack& other) const { return !(*this == other); }

private:
    // What a scope keeps beside its map. No initialisers: Push sets them, so that a chunk is
    // not cleared when made
    struct ScopeMarks
    {
        uint32_t buckets; // NOLINT(cppcoreguidelines-pro-type-member-init)
        uint32_t serial;  // NOLINT(cppcoreguidelines-pro-type-member-init)
    };
    // Raw storage: only the scopes below m_size are constructed
    struct Chunk
    {
        Chunk() noexcept {} // NOLINT(cppcoreguidelines-pro-type-member-init): raw storage, filled by Push
        ~Chunk() {}
        Chunk(const Chunk&) = delete;
        Chunk(Chunk&&) = delete;
        Chunk& operator=(const Chunk&) = delete;
        Chunk& operator=(Chunk&&) = delete;
        union
        {
            InternalValueMap maps[ChunkSize];
        };
        // Set by Push: a context that never goes deep pays for no more
        std::array<ScopeMarks, ChunkSize> marks; // NOLINT(cppcoreguidelines-pro-type-member-init)
    };

    ScopeMarks& Marks(size_t idx) { return idx < ChunkSize ? m_first.marks[idx] : m_more[(idx / ChunkSize) - 1]->marks[idx % ChunkSize]; }
    [[nodiscard]] const ScopeMarks& Marks(size_t idx) const
    {
        return idx < ChunkSize ? m_first.marks[idx] : m_more[(idx / ChunkSize) - 1]->marks[idx % ChunkSize];
    }

    // Where scope m_size goes when it is past the first chunk, with no buckets; allocates the
    // chunk if needed
    JINJA2CPP_NOINLINE_INLINE InternalValueMap* DeepSlot()
    {
        const size_t chunk = m_size / ChunkSize;
        if (chunk > m_more.size())
        {
            m_more.push_back(std::make_unique<Chunk>());
        }
        auto& deep = *m_more[chunk - 1];
        deep.marks[m_size % ChunkSize] = {};
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access): ScopeStack's chunked storage
        return &deep.maps[m_size % ChunkSize];
    }

    Chunk m_first;
    size_t m_size = 0;
    std::vector<std::unique_ptr<Chunk>> m_more;
};

// The autoescape modes of the running code (RenderContext::IsAutoescape): four bytes, which
// a guard saves and restores at once
struct AutoescapeModes
{
    // Jinja2's eval_ctx.autoescape at run time
    bool runtime = false;
    // The setting non-constant output follows: runtime in volatile code, isStatic elsewhere
    bool output = false;
    // The setting the code is compiled under (frame.eval_ctx.autoescape)
    bool isStatic = false;
    // frame.eval_ctx.volatile
    bool isVolatile = false;

    bool operator==(const AutoescapeModes& other) const
    {
        return runtime == other.runtime && output == other.output && isStatic == other.isStatic && isVolatile == other.isVolatile;
    }
};

// Where an expression that may run later, inside code of another template, is written: a loop's filter, which a macro
// can run by reading ahead (`loop.length`; docs/tasks/0717)
struct EvalContextPlace
{
    EvalContextRef evalContext;
    AutoescapeModes modes;
};

// An EvalContext whose code waits for code of another one it called (an include, an import, a macro or a block of
// another template). Lives on the C++ stack of that call, for as long as it (docs/tasks/0717)
struct WaitingEvalContext
{
    std::uint32_t id = 0;
    // Its eval_ctx.autoescape, which nothing changes while it waits
    bool runtime = false;
    // The one that called it, else null
    const WaitingEvalContext* outer = nullptr;
};

class RenderContext
{
public:
    // `builtins`, when given, is the last scope: the default globals shared by all renders
    RenderContext(const InternalValueMap& extValues,
                  const InternalValueMap& globalValues,
                  IRendererCallback* rendererCallback,
                  const InternalValueMap* builtins = nullptr)
        : m_rendererCallback(rendererCallback)
        , m_externalScope(&extValues)
        , m_globalScope(&globalValues)
        , m_builtinScope(builtins)
        , m_evalContext{ NewEvalContextId() }
    {
        EnterScope();
    }
    // With the table of `topScope`, an empty map an earlier render left, as the first scope
    // (docs/tasks/0160)
    RenderContext(const InternalValueMap& extValues,
                  const InternalValueMap& globalValues,
                  IRendererCallback* rendererCallback,
                  const InternalValueMap* builtins,
                  InternalValueMap& topScope,
                  ParamsTable* params = nullptr)
        : m_rendererCallback(rendererCallback)
        , m_externalScope(&extValues)
        , m_params(params)
        , m_globalScope(&globalValues)
        , m_builtinScope(builtins)
    {
        // A render's top context keeps EvalContext id 0, with no atomic count in every
        // render: the other ids are counted from 1
        JINJA2CPP_ASSERT(topScope.empty());
        // A map that never had a table has nothing to lend
        auto& scope = m_scopes.Push();
        if (detail::HasStorage(topScope))
        {
            scope.swap(topScope);
        }
        UpdateCurrentScope();
    }

    RenderContext(const RenderContext& other)
        : m_rendererCallback(other.m_rendererCallback)
        , m_externalScope(other.m_externalScope)
        , m_params(other.m_params)
        , m_globalScope(other.m_globalScope)
        , m_builtinScope(other.m_builtinScope)
        , m_templateFrame(other.m_templateFrame)
        , m_nodes(other.m_nodes)
        , m_ownerNodes(other.m_ownerNodes)
        , m_nodesOwner(other.m_nodesOwner)
        , m_parent(other.m_parent)
        , m_parentDepth(other.m_parentDepth)
        , m_selfDepth(other.m_selfDepth)
        , m_selfFromContext(other.m_selfFromContext)
        , m_inEndingModule(other.m_inEndingModule)
        , m_inReleasableModule(other.m_inReleasableModule)
        , m_scopes(other.m_scopes)
        , m_frame(other.m_frame)
        , m_views(other.m_views)
        , m_fullWalk(other.m_fullWalk)
        , m_inheritsViews(other.m_inheritsViews)
        , m_hasEntryBindings(other.m_hasEntryBindings)
        , m_derivedDepth(other.m_derivedDepth)
        , m_entryPassDepth(other.m_entryPassDepth)
        , m_autoescapeModes(other.m_autoescapeModes)
        , m_evalContext(other.m_evalContext)
        , m_waiting(other.m_waiting)
        , m_lookupCache(other.m_lookupCache)
    {
        // The closures defined in `other` stay at home there: a copy is another context. Only
        // a context that defined none is copied (Clone returns one before its first use)
        JINJA2CPP_ASSERT(!other.m_anchor);
        UpdateCurrentScope();
        NewEpoch();
    }
    // A move is the copy above: m_currentScope must point into this object's m_scopes.
    // NOLINTNEXTLINE(performance-noexcept-move-constructor,bugprone-exception-escape): copying the scopes can throw
    RenderContext(RenderContext&& other)
        : RenderContext(static_cast<const RenderContext&>(other)) // NOLINT(performance-move-constructor-init)
    {
    }
    RenderContext& operator=(const RenderContext&) = delete;
    RenderContext& operator=(RenderContext&&) = delete;
    // Nothing holds the context's anchor beyond a call nested in its lifetime (HomeCall)
    ~RenderContext() { JINJA2CPP_ASSERT_NOEXCEPT(!m_anchor || m_anchor.use_count() == 1); } // use_count: an assertion on the render's own thread

    // A context that sees the first `depth` scopes of `other`, plus a fresh one of its own on
    // top. It refers to those scopes instead of copying them (docs/tasks/0108), so it must
    // not outlive `other`: the child is always rendered inside the call that made it. While
    // it is alive `other` keeps those scopes, and the views attached to them, in place: every
    // scope and view `other` pushes after this point, and pops before the child ends, lies
    // above the child's prefix. That holds because pushes and pops on one context are nested
    // on the C++ stack, whichever context's code makes them: a closure's body runs on its
    // home context (HomeCall), which may be a parent of the running code, and pushes its
    // scope on top there (docs/design/0038-lexical-scoping-plan.md). Debug builds check it
    // at each lookup (CheckPrefix). Names it sets go to its own scopes; a value changed in
    // place (`d.update(...)`) is changed where it is stored, as in Jinja2, where the context
    // is a shallow copy.
    RenderContext(RenderContext& other, size_t depth)
        : m_rendererCallback(other.m_rendererCallback)
        , m_externalScope(other.m_externalScope)
        , m_params(other.m_params)
        , m_globalScope(other.m_globalScope)
        , m_builtinScope(other.m_builtinScope)
        , m_templateFrame(other.m_templateFrame)
        , m_nodes(other.m_nodes)
        , m_ownerNodes(other.m_ownerNodes)
        , m_nodesOwner(other.m_nodesOwner)
        , m_parent(&other)
        , m_parentDepth(std::min(depth, other.GetScopesCount()))
        , m_selfDepth(std::min(other.m_selfDepth, m_parentDepth))
        , m_selfFromContext(other.m_selfFromContext)
        , m_inEndingModule(other.m_inEndingModule)
        , m_inReleasableModule(other.m_inReleasableModule)
        , m_frame(other.m_frame)
        , m_inheritsViews(other.m_inheritsViews || !other.m_views.empty())
        , m_hasEntryBindings(other.m_hasEntryBindings)
        // Never beyond the scopes this one sees
        , m_derivedDepth(static_cast<std::uint32_t>(std::min<size_t>(other.m_derivedDepth, m_parentDepth)))
        , m_entryPassDepth(other.m_entryPassDepth)
        , m_autoescapeModes(other.m_autoescapeModes)
        , m_evalContext(other.m_evalContext)
        , m_waiting(other.m_waiting)
        , m_lookupCache(other.m_lookupCache)
    {
        m_fullWalk = m_inheritsViews || m_entryPassDepth != 0;
        // Skip the parents whose own scopes are all hidden, so chains stay short
        while (m_parent->m_parent && m_parentDepth <= m_parent->m_parentDepth)
        {
            m_parent = m_parent->m_parent;
        }
        NewEpoch();
        EnterScope();
    }

    // The code this context runs is a `scoped` block's, which Jinja2 calls with `context.derived(locals)`: it sees the
    // scopes below as the derived context's parent, and none as its top level (docs/tasks/0558). Set once, by the
    // block statement, on the context it makes for the call
    void MarkDerived()
    {
        m_derivedDepth = static_cast<std::uint32_t>(m_parentDepth);
        m_ownsDerivedCaptures = true;
    }
    // The code this context runs is an unscoped block's, called in the body of a scoped one (InDerivedBlock): Jinja2
    // passes it the derived context, whose `self` it reads (FindSelf, docs/tasks/0607)
    void SetSelfOf(RenderContext& owner) { m_selfOwner = &owner; }
    [[nodiscard]] bool ReadsSelfOfParent() const { return m_selfOwner != nullptr; }
    // The context whose `self` an unscoped block's reads (SetSelfOf), else null
    [[nodiscard]] RenderContext* SelfOwner() const { return m_selfOwner; }
    // Whether this context is such a call's own (MarkDerived), not one made from it: it owns the captures of the scopes
    // its derived context holds, which a `self` or super() made in the block keeps (CaptureOfScope), and copies them
    // when the call ends, as Jinja2's derived context is a snapshot of them (EndDerivedCaptures, docs/tasks/0596)
    [[nodiscard]] bool OwnsDerivedCaptures() const { return m_ownsDerivedCaptures; }
    // Whether it owns the capture of scope `depth - 1`: one of the derived context's above the template's top level
    [[nodiscard]] bool OwnsDerivedCapture(size_t depth) const
    {
        if (!m_ownsDerivedCaptures || depth > m_parentDepth || !m_templateFrame)
        {
            return false;
        }
        return depth > m_templateFrame->baseDepth;
    }
    // Whether the code runs in a `scoped` block of its own template: an include or an import with context has a top
    // level of its own, deeper than the block's scopes
    [[nodiscard]] bool InDerivedBlock() const { return m_derivedDepth > TopLevelDepth(); }
    // The scopes a `scoped` block's derived context holds, when InDerivedBlock: an unscoped block called in its body sees
    // them, as Jinja2 calls it with that context (docs/tasks/0584)
    [[nodiscard]] size_t DerivedDepth() const { return m_derivedDepth; }

    // A frame bound names at its entry in a scope of this context (BindUndefinedStatement)
    void SetHasEntryBindings() { m_hasEntryBindings = true; }
    // Called on a context just made from another one for a block, or for a template included
    // with context: its lookups pass over the names the frames it sees of the other bound at
    // their entry, which Jinja2 hands a block or an include only once stored (docs/tasks/0201).
    // They take FindValueWithViews then; a render that binds no name at entry pays nothing
    void PassOverEntryBindings()
    {
        if (m_hasEntryBindings && m_parentDepth > m_entryPassDepth)
        {
            m_entryPassDepth = m_parentDepth;
            m_fullWalk = true;
        }
    }

    // Lookups in this context and the ones copied from it are cached in `cache`
    void SetLookupCache(LookupCache* cache)
    {
        m_lookupCache = cache;
        NewEpoch();
    }
    // Forgets the cached lookups: a name may now resolve to another slot. The closures defined
    // here forget theirs too, seeing another epoch here (ClosureSite::EpochIn)
    void NewEpoch()
    {
        if (m_lookupCache)
        {
            m_epoch = m_lookupCache->NewEpoch();
        }
    }
    // Forgets the cached lookups of the name with hash `hash`: it may now resolve to another
    // slot, while the other names may not (docs/tasks/0158)
    void ForgetName(size_t hash) { ForgetBucket(LookupCache::BucketOf(hash)); }
    // `value`, held by a scope of this context under the name with hash `hash`, is about to be replaced. When it is an
    // entry binding, a closure of a template that extends this one passed over it and cached what it found (docs/tasks/0729)
    void ForgetEntryBinding(const InternalValue& value, size_t hash)
    {
        if (m_hasEntryBindings && IsEntryBinding(value, hash))
        {
            ForgetName(hash);
        }
    }
    // Forgets the cached lookups of the names of `bucket` (LookupCache::BucketOf)
    void ForgetBucket(uint32_t bucket)
    {
        if (m_lookupCache)
        {
            m_lookupCache->Forget(bucket);
        }
    }
    // Forgets the cached lookups of the names of `buckets` (ScopeStack::Buckets)
    void ForgetBuckets(uint32_t buckets)
    {
        if (!m_lookupCache)
        {
            return;
        }
        for (; buckets != 0; buckets &= buckets - 1)
        {
            m_lookupCache->Forget(detail::CountTrailingZeros(buckets));
        }
    }

    // An empty scope changes no lookup until a name is added to it
    JINJA2CPP_ALWAYS_INLINE ScopeRef EnterScope()
    {
        auto& scope = m_scopes.Push();
        if (m_spareScope)
        {
            // Swapped, not moved: a move of the map costs several times a swap
            scope.swap(*m_spareScope);
            m_spareScope.reset();
        }
        UpdateCurrentScope();
        return CurrentScopeRef();
    }

    // Enters a scope made of `map`, names and all: the scope a loop kept from its last run
    // (docs/tasks/0133)
    ScopeRef EnterScope(InternalValueMap&& map) // NOLINT(cppcoreguidelines-rvalue-reference-param-not-moved): swapped into the scope, which is a move (task 0600)
    {
        auto& scope = m_scopes.Push();
        // A map without storage is empty: the pushed scope is already what it holds. A swap of
        // the segmented map costs about 19 instructions, four times a loop run (docs/tasks/0518)
        if (detail::HasStorage(map))
        {
            scope.swap(map);
        }
        m_currentScope = &scope;
        if (!scope.empty())
        {
            // Names whose buckets the scope does not know: they are forgotten as names of any
            // bucket when it goes
            NewEpoch();
            CurrentBuckets() = ~uint32_t{ 0 };
        }
        return CurrentScopeRef();
    }

    // Leaves the innermost scope, handing its map with its names and storage to `map`. Inline: every loop ends with it
    JINJA2CPP_HOT_INLINE void ExitScope(InternalValueMap& map)
    {
        // A view attached to the scope would attach to the next scope pushed at its index
        JINJA2CPP_ASSERT(m_views.empty() || m_views.back().scopeIndex < m_scopes.size() - 1);
        auto& scope = *m_currentScope;
        if (!scope.empty())
        {
            ForgetBuckets(CurrentBuckets());
        }
        // The scope takes what `map` held, and lets it go. A scope without storage is empty and
        // has nothing to hand back; `map` was handed to the scope when it was entered, so it
        // holds no storage to let go either
        JINJA2CPP_ASSERT(!detail::HasStorage(map));
        if (detail::HasStorage(scope))
        {
            map.swap(scope);
        }
        m_scopes.pop_back();
        UpdateCurrentScope();
    }

    // Moves the first scope, with its names, into `map` when it is the only one left and has a
    // table: at the end of a render, so that the next one reuses the table (docs/tasks/0160)
    JINJA2CPP_ALWAYS_INLINE void TakeTopScope(InternalValueMap& map)
    {
        if (m_scopes.size() == 1 && m_views.empty() && detail::HasStorage(m_scopes.back()))
        {
            ExitScope(map);
        }
    }

    void ExitScope()
    {
        // A view attached to the scope would attach to the next scope pushed at its index
        JINJA2CPP_ASSERT_NOEXCEPT(m_views.empty() || m_views.back().scopeIndex < m_scopes.size() - 1);
        auto& scope = *m_currentScope;
        if (!scope.empty())
        {
            ForgetBuckets(CurrentBuckets());
            scope.clear();
        }
        // The emptied map keeps its index and segments for the next scope: a loop inside a loop
        // or a macro called in a loop then allocates nothing for its scope. A big table is
        // let go, since clearing it costs its size
        if (detail::HasStorage(scope) && scope.bucket_count() <= MaxSpareScopeBuckets && !m_spareScope)
        {
            m_spareScope.emplace().swap(scope);
        }
        m_scopes.pop_back();
        UpdateCurrentScope();
    }

    // Binds in `scope` each of `names` it does not have, to the value the scopes below it give the name, or to undefined
    // (docs/tasks/0551). Defined in expression_evaluator.cpp, out of the translation unit of the statements: the inline
    // lookup there shifts how the compiler inlines a macro call (Render/macros +0.5%). Throws std::bad_alloc
    void BindFromBelow(ScopeRef& scope, Span<const SlotName> names);
    // As a template's top level, whose scope is the innermost, ends and the parent it extends is to run: gives its
    // macros what the names `names`, which it reads and does not store, stand for now, as Jinja2 resolves them into
    // locals of its root function when it starts. Not in the scope: an include, a block, the parents and a module's
    // exports see what the context holds (docs/tasks/0672). Throws std::bad_alloc
    void BindChainAliases(Span<const SlotName> names);
    // As a template's top level ends and the parent it extends is to run: keeps the `self` it set, which the parent has
    // not, for its macros (FindChildSelf, docs/tasks/0704). Throws std::bad_alloc
    void BindChainSelf(const InternalValue& self);
    // Whether the innermost scope has such aliases
    [[nodiscard]] bool HasChainAliases() const { return m_extras && m_extras->chainAliases && m_extras->chainAliases->depth == GetScopesCount(); }
    void DropChainAliases()
    {
        m_extras->chainAliases = std::move(m_extras->chainAliases->next);
        NewEpoch();
    }
    // Whether the innermost scope that has `name` holds an undefined value there that stands for Jinja2's `missing`
    // (IsPassedOverAt), or none has it. Defined in expression_evaluator.cpp
    [[nodiscard]] bool IsPassedOver(const HashedName& name) const;
    // The value of the name `val` (a std::string or a HashedName) in the innermost scope that
    // has it; none when no scope does
    template<typename Key>
    [[nodiscard]] JINJA2CPP_ALWAYS_INLINE LookupResult FindValue(const Key& val) const
    {
        CheckPrefix();
        if (m_fullWalk)
        {
            return FindValueWithViews(ToHashedName(val));
        }
        const auto* p = FindEntry(val);
        return p ? LookupResult(*p) : LookupResult();
    }

    // FindValue for the name expression `key`, through the lookup cache. Only names that are
    // found are cached: an undefined name is rare and may be defined by the next statement.
    JINJA2CPP_ALWAYS_INLINE LookupResult FindValueCached(const void* key, uint32_t slot, const HashedName& name)
    {
        return FindValueCached(key, slot, [&name] { return name; });
    }
    // nameOf() gives the HashedName, read only on a miss
    template<typename NameOf>
    JINJA2CPP_ALWAYS_INLINE LookupResult FindValueCached(const void* key, uint32_t slot, const NameOf& nameOf)
    {
        // A body called under its caller's epoch reads no name through the cache
        // (HomeCall::Run)
#if JINJA2CPP_FULL_CONTRACT_CHECKS // the counter exists only at FULL
        JINJA2CPP_ASSERT(m_noCachedLookups == 0);
#endif
        if (m_lookupCache)
        {
            // Epochs are unique per cache, not across caches: a context is used only on the
            // thread whose cache it holds
            JINJA2CPP_ASSERT(m_lookupCache == &LookupCache::ForThisThread());
            const auto& entry = m_lookupCache->At(slot);
            if (m_lookupCache->KeyAt(slot) == key && entry.epoch == m_epoch)
            {
                JINJA2CPP_ASSERT(FindValue(nameOf()).IsSame(entry.slot));
                return entry.slot;
            }
        }
        const auto result = FindValue(nameOf());
        if (result && m_lookupCache)
        {
            m_lookupCache->Store(slot, key, { m_epoch, result });
        }
        return result;
    }

    // The variable `self` (docs/tasks/0139): a name set in the scopes of the running template
    // wins, else the template itself, made on first use (Jinja2's TemplateReference). Defined
    // with TemplateFrame in statements.cpp
    LookupResult FindSelf(const std::string& name);
    // FindSelf's last part: the `self` that the body run here, of the template of `frame`, has when nothing set the name
    LookupResult MadeSelf(TemplateFrame& frame);
    // Whether `frame`, or a copy of it (HomeCall::Enter), is the frame here or one it was entered from
    [[nodiscard]] bool RunsTemplateOf(const TemplateFrame& frame) const;
    // `self` for code of a child template that a running parent calls: the child's frame, the running one for other
    // code, and the `self` the child's top level set, if any (BindChainSelf)
    struct ChildSelf
    {
        const TemplateFrame* frame = nullptr;
        LookupResult value;
    };
    [[nodiscard]] ChildSelf FindChildSelf(const std::string& name) const;
    // The context a `self` made here at `depth` runs in (FindSelf): the one whose scopes the template's top level set,
    // or a scoped block saw, which may run below this one. Defined in statements.cpp
    RenderContext* SelfHome(size_t depth);
    // FindSelf's parts: the `self` of `frame` made at `depth`, homed at `derivedHome` when not null, else at SelfHome; and
    // the one of the scoped block call whose derived context this block sees. Defined in statements.cpp
    InternalValue MakeSelfAt(const TemplateFrame& frame, size_t depth, RenderContext* derivedHome);
    LookupResult DerivedBlockSelf(const TemplateFrame& frame);
    // The `self` of a scoped block called at its template's top level (`block`, MarkDerived there), which the call's
    // context keeps (TopLevelBlockSelf). Defined in statements.cpp
    LookupResult TopLevelBlockSelf(const TemplateFrame& frame, RenderContext& block);
    // Whether the block running in the scopes from the self depth up has no `self` of its own
    // (BlockStatement::SetSelfFromContext); returns the previous setting
    bool SetSelfFromContext(bool fromContext) { return std::exchange(m_selfFromContext, fromContext); }
    // The context is an imported module's that ends with the host's call that imports it
    // (IRendererCallback::ModulesEndWithCall): a closure defined here and called after that
    // call fails with TemplateExpired (ClosureSite::Resolve)
    void SetEndsWithCall()
    {
        m_endsWithCall = true;
        m_inEndingModule = true;
    }
    // The context is a module's imported with context that the render may end once nothing reaches it, before the render
    // ends (IRendererCallback::ReleaseModule, docs/tasks/0609): it counts the closures made on it (NoteClosure), which
    // may run in it while nothing the module holds shows them
    void SetReleasable()
    {
        m_releasableModule = true;
        m_inReleasableModule = true;
    }
    // A closure made here (ClosureSite), on such a module or a context made on it: the module counts them, and stays
    // while one is not among its names (ImportedModule::ReachedFromOutside)
    void NoteClosure()
    {
        auto* context = this;
        while (!context->m_releasableModule && context->m_parent)
        {
            context = context->m_parent;
        }
        if (context->m_releasableModule)
        {
            ++context->m_closuresMade;
        }
    }
    [[nodiscard]] std::size_t ClosuresMade() const { return m_closuresMade; }
    // The top level of such a module has run: a closure made in it from now on (in a call of its macro) may be stored
    // where no value of the module shows it (ImportedModule::MayBeReached, docs/tasks/0312)
    void SetTopLevelRun() { m_topLevelRun = true; }
    [[nodiscard]] bool TopLevelRun() const { return m_topLevelRun; }
    // Whether such a module made a closure that is not one of its top-level names: in a call of its macro, or below its
    // top-level scope
    [[nodiscard]] bool MadeOtherClosures() const { return m_madeOtherClosures; }
    // A closure that is no top-level name was made in this context at its top level too: a call block's `caller`, which
    // the macro it calls may store (docs/tasks/0567)
    void NoteOtherClosure()
    {
        if (auto* module = EndingModule())
        {
            module->m_madeOtherClosures = true;
        }
    }
    // The context of such a module this context is, or is made on (a `with` body at its top level): a closure made
    // here runs in the module once its own frame has ended (docs/tasks/0586); null elsewhere
    [[nodiscard]] RenderContext* EndingModule()
    {
        if (!m_inEndingModule)
        {
            return nullptr;
        }
        auto* context = this;
        while (!context->m_endsWithCall && context->m_parent)
        {
            context = context->m_parent;
        }
        return context->m_endsWithCall ? context : nullptr;
    }
    // Whether EndingModule finds one: a failure out of a frame here leaves the module's closures to later calls of its
    // macros, which see the frame as the failure left it (docs/tasks/0598)
    [[nodiscard]] bool InEndingModule() const
    {
        if (!m_inEndingModule)
        {
            return false;
        }
        const auto* context = this;
        while (!context->m_endsWithCall && context->m_parent)
        {
            context = context->m_parent;
        }
        return context->m_endsWithCall;
    }
    // The context of an included template, which ends with the include: the closures defined
    // at its top level keep the names they see (ClosureCapture), which CaptureClosures copies
    // when the include ends
    void SetEndsBeforeRender() { m_endsBeforeRender = true; }
    // The context of a module, whose top level records the names it imports in `imports`,
    // which the module owns with the context (ImportedModule)
    void SetModuleImports(ModuleImports* imports) { m_moduleImports = imports; }
    // Whether it is such a context: a module's own, which outlives the module's top level
    [[nodiscard]] bool IsModuleContext() const { return m_moduleImports != nullptr; }
    // That record while the module's top level runs; null elsewhere
    // Whether a module's top level imported a name it has not bound again: one test for the rest
    [[nodiscard]] bool HasModuleImports() const { return m_moduleImports != nullptr && !m_moduleImports->empty(); }
    [[nodiscard]] ModuleImports* TopLevelModuleImports() const { return m_moduleImports && GetScopesCount() == TopLevelDepth() + 1 ? m_moduleImports : nullptr; }
    // The names of this context's own scopes, an inner one's over those around it, but not one bound only at the entry
    // of its template, which no context holds. Throws std::bad_alloc
    [[nodiscard]] InternalValueMap NamesOfOwnScopes() const
    {
        InternalValueMap names;
        for (size_t idx = m_scopes.size(); idx-- != 0;)
        {
            for (const auto& [name, value] : m_scopes[idx])
            {
                if (!IsEntryBinding(value, HashedName::Hash(name)))
                {
                    names.emplace(name, value);
                }
            }
        }
        return names;
    }
    // Calls `visit` with each map of values this context's own scopes hold: the scopes, and the aliases of the templates
    // of a chain (BindChainAliases)
    template<typename Visit>
    void ForEachOwnScope(const Visit& visit) const
    {
        for (size_t idx = 0; idx != m_scopes.size(); ++idx)
        {
            visit(m_scopes[idx]);
        }
        for (const auto* aliases = FirstChainAliases(); aliases; aliases = aliases->next.get())
        {
            visit(aliases->names);
        }
    }
    // The frame `end` ends: the closures defined in it that something outside holds keep
    // what they see there (ClosureCapture). Cheap when none was defined: a macro call's or a
    // loop's end checks it inline
    void CaptureClosures(const FrameEnd& end)
    {
        if (m_captures)
        {
            CaptureClosuresImpl(end);
        }
    }
    // The end of a scoped block's body, `end`: a closure defined there that reads `self` reads the block's own, the
    // `self` of the derived context, once the block has ended (docs/tasks/0607). Defined in statements.cpp
    void CaptureBlockClosures(const FrameEnd& end);
    // Whether a closure whose capture is still open at `count` or above reads the name of `hash`. Defined in
    // statements.cpp
    [[nodiscard]] bool ClosuresRead(size_t count, std::size_t hash) const;
    // The first of the context's own scopes, below which it sees another context's
    [[nodiscard]] size_t FirstOwnScope() const { return m_parentDepth + 1; }
    [[nodiscard]] bool EndsWithItsCall() const { return m_endsBeforeRender; }
    // Whether this context, or one it was made from, ends before the render (SetEndsBeforeRender): a closure made
    // here may be called once its frames have ended
    [[nodiscard]] bool EndsBeforeRender() const
    {
        for (const auto* context = this; context; context = context->m_parent)
        {
            if (context->m_endsBeforeRender)
            {
                return true;
            }
        }
        return false;
    }
    // An included template's context whose closures may be kept past it: those defined at its
    // top level, or in a frame that ended while something outside still holds them
    [[nodiscard]] bool KeepsClosures() const { return m_endsBeforeRender && m_captures; }
    // The `self` the closures kept past the include read (TemplateRenderer::KeepEndedSelf),
    // until CaptureClosures at the include's end puts it in their copy. Throws std::bad_alloc
    void KeepEndedSelf(InternalValue self, std::shared_ptr<ClosureCapture> capture)
    {
        m_captures->endedSelf = std::make_unique<InternalValue>(std::move(self));
        m_captures->endedSelfCapture = std::move(capture);
    }
    // Whether a parent of the template that ends made it
    [[nodiscard]] bool HasEndedSelf() const { return m_captures && m_captures->endedSelf; }
    // The template whose top level is at `depth` has ended, its parents before it (ClosureCaptures::chainDepth); 0 for
    // one that failed, whose parents' scopes have ended
    void NoteEndedTopLevel(size_t depth)
    {
        if (m_captures)
        {
            m_captures->chainDepth = depth;
        }
    }
    // Whether this context entered the frame of an ended template at `baseDepth` (EnterEndedTemplateFrame) and the running
    // code is none of that template's closures: it sees neither the frame's scope nor one of a closure's copies above it
    // (EnterCapturedScope). Defined in statements.cpp
    [[nodiscard]] bool IsOutsideEndedFrame(size_t baseDepth) const;
    // The same of the frame of a call of a kept `self` or super() too (TemplateFrame::copy)
    [[nodiscard]] bool IsOutsideFrame(const TemplateFrame& frame) const;
    // Whether a name looked up here is looked for in `scope`
    [[nodiscard]] bool SeesScope(const InternalValueMap* scope) const;
    // The end of the context's own scopes, of a `with` or `filter` body
    void CaptureClosuresAtSoftEnd(Span<const SlotName> resets = {})
    {
        if (m_captures)
        {
            CaptureClosuresImpl(FrameEnd::Soft(m_parentDepth + 1, resets));
        }
    }
    // The same when a stop leaves the body (FrameEnd::Stopped)
    void CaptureClosuresAtStop()
    {
        if (m_captures)
        {
            CaptureClosuresImpl(FrameEnd::Stopped(m_parentDepth + 1));
        }
    }
    // A block body sets `self` only in its own scopes, from `depth` up: in Jinja2 a block
    // function that reads `self` declares it, which hides the template's top-level `set self`.
    // Returns the depth it replaces
    size_t SetSelfDepth(size_t depth)
    {
        std::swap(depth, m_selfDepth);
        return depth;
    }

    // Where the variable `name` is stored, so that a list or dict the template changes in
    // place can be stored back (docs/tasks/0020); none when it is not found or cannot be
    // written. The external and global scopes are copies made for this render, so writing
    // to them never changes the caller's data; the global scope is kept for the next render
    // on the thread, so its renderer is told (docs/tasks/0139). The built-in scope is shared
    // and never written.
    MutableLookupResult FindForWrite(const std::string& name)
    {
        MutableLookupResult result;
        const auto hashed = ToHashedName(name);
        const bool isFound = VisitScopes(
            *this,
            [&](InternalValueMap* scope, size_t depth, size_t entryPassDepth) {
                auto valP = scope->find(name);
                // A block passes over a name bound at entry (PassOverEntryBindings)
                if (valP == scope->end() || (depth < entryPassDepth && IsPassedOverAt(depth, valP->second, hashed.hash)))
                {
                    return false;
                }
                result = MutableLookupResult(valP->second);
                return true;
            },
            [&](const FrameView& view, size_t /*depth*/) {
                const auto idx = FindInView(view, hashed);
                if (idx == view.names.size())
                {
                    return false;
                }
                result = MutableLookupResult(view.slots[idx]);
                return true;
            });
        if (isFound)
        {
            return result;
        }
        if (m_params)
        {
            if (auto* param = m_params->FindMutable(name))
            {
                return MutableLookupResult(*param);
            }
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): the scope is held through a pointer to const on the read path, and is the render's own, non-const map
        auto* external = const_cast<InternalValueMap*>(m_externalScope);
        auto valP = external->find(name);
        if (valP != external->end())
        {
            return MutableLookupResult(valP->second);
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): the scope is held through a pointer to const on the read path, and is the render's own, non-const map
        auto* global = const_cast<InternalValueMap*>(m_globalScope);
        auto globalP = global->find(name);
        if (globalP == global->end())
        {
            return {};
        }
        if (m_rendererCallback)
        {
            m_rendererCallback->GlobalScopeWritten();
        }
        return MutableLookupResult(globalP->second);
    }

    [[nodiscard]] const InternalValueMap& GetCurrentScope() const
    {
        return *m_currentScope;
    }

    ScopeRef GetCurrentScope()
    {
        return CurrentScopeRef();
    }
    // Adds to `names` each name this context sees in its scopes, frame views and external
    // scope (not the global and built-in ones, which every context shares), with the value a
    // lookup here finds: what a module imported "with context" sees (docs/tasks/0167; Jinja2's
    // get_all() and the importer's locals, which leave out `loop`). A shallow copy: a namespace
    // changed later is seen
    void CollectVisibleNames(InternalValueMap& names) const
    {
        VisitScopes(
            *this,
            [this, &names](const InternalValueMap* scope, size_t depth) {
                for (const auto& [name, value] : *scope)
                {
                    // Jinja2 hands an import a name bound at entry only once stored (docs/tasks/0201), and leaves out
                    // a name a frame around a kept closure reset (docs/tasks/0663)
                    if (name != "loop" && !IsPassedOverAt(depth, value, HashedName::Hash(name)))
                    {
                        names.emplace(name, value);
                    }
                }
                return false;
            },
            [&names](const FrameView& view, size_t /*depth*/) {
                for (size_t idx = 0; idx != view.names.size(); ++idx)
                {
                    if (view.slots[idx].IsBound() && view.nodes.Text(view.names[idx].name) != "loop")
                    {
                        names.emplace(std::string(view.nodes.Text(view.names[idx].name)), static_cast<const InternalValue&>(view.slots[idx]));
                    }
                }
                return false;
            });
        if (m_params)
        {
            for (const auto& param : *m_params)
            {
                names.emplace(std::string(param.name), param.value);
            }
        }
        for (const auto& [name, value] : *m_externalScope)
        {
            names.emplace(name, value);
        }
    }
    // Every name FindValue finds from here, once and in alphabetical order: CollectVisibleNames' names, `loop`,
    // and the global and built-in names (a callable's context, ContextMapper::GetKeys)
    [[nodiscard]] std::vector<std::string> CollectLookupNames() const
    {
        InternalValueMap visible;
        CollectVisibleNames(visible);
        std::vector<std::string> names;
        for (const auto& entry : visible)
        {
            names.emplace_back(entry.first);
        }
        names.emplace_back("loop");
        for (const auto* map : { m_globalScope, m_builtinScope })
        {
            if (map)
            {
                for (const auto& entry : *map)
                {
                    names.emplace_back(entry.first);
                }
            }
        }
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
        names.erase(std::remove_if(names.begin(), names.end(), [this](const std::string& name) { return !FindValue(name); }), names.end());
        return names;
    }
    // Python Jinja2's Context of a call made from here (docs/tasks/0416) splits what it sees in two. Its `vars` are
    // the names the running template's top level binds (`set`, `import`, macros): those of its top scope
    // (TopLevelDepth) and its frame views, not the loop variables, `with` names and macro locals of the
    // scopes above it. Its `parent` holds what the template was given: the scopes below (an including template's),
    // the params, the external scope, the globals and the built-ins. Neither has a name bound at entry only, or `loop`
    // but the one the top level sets itself. In a `scoped` block, whose context Jinja2 derives, `vars` is empty and
    // `parent` holds every scope below the block, the loop around it too
    [[nodiscard]] const InternalValue* FindTopLevelName(const std::string& name) const
    {
        return FindInPart(name, true);
    }
    [[nodiscard]] const InternalValue* FindParentName(const std::string& name) const
    {
        if (const auto* value = FindInPart(name, false))
        {
            return value;
        }
        return name == "loop" ? nullptr : FindInOuterLevels(name);
    }
    // The value `name` has in `scope`, unless it is not bound there or only bound at entry (ContextNames::BodyVars)
    [[nodiscard]] static const InternalValue* FindStoredName(const InternalValueMap& scope, const std::string& name)
    {
        const auto hashed = ToHashedName(name);
        const auto* found = FindIn(scope, hashed);
        return found && !IsEntryBinding(found->second, hashed.hash) ? &found->second : nullptr;
    }
    // The names FindTopLevelName finds, in alphabetical order
    [[nodiscard]] std::vector<std::string> CollectTopLevelNames() const { return CollectPartNames(true); }
    // The names FindParentName finds, in alphabetical order
    [[nodiscard]] std::vector<std::string> CollectParentNames() const { return CollectPartNames(false); }

    // The innermost value of `name` among the scopes, the external scope and the globals for which `accepts`
    // is true: a lookup that passes over the values it refuses (the `loop` of an including loop)
    template<typename Accepts>
    [[nodiscard]] std::optional<InternalValue> FindValueWhere(const std::string& name, const Accepts& accepts) const
    {
        std::optional<InternalValue> result;
        const auto hashed = ToHashedName(name);
        VisitScopes(
            *this,
            [&](const InternalValueMap* scope, size_t /*depth*/) {
                const auto* p = FindIn(*scope, hashed);
                if (p && accepts(p->second))
                {
                    result = p->second;
                }
                return result.has_value();
            },
            [&](const FrameView& view, size_t /*depth*/) {
                const auto idx = FindInView(view, hashed);
                if (idx != view.names.size() && view.slots[idx].IsBound() && accepts(static_cast<const InternalValue&>(view.slots[idx])))
                {
                    result = static_cast<const InternalValue&>(view.slots[idx]);
                }
                return result.has_value();
            });
        if (!result && m_params)
        {
            const auto* param = m_params->Find(hashed);
            if (param && accepts(*param))
            {
                result = *param;
            }
        }
        if (!result)
        {
            const auto* external = FindIn(*m_externalScope, hashed);
            if (external && accepts(external->second))
            {
                result = external->second;
            }
        }
        if (!result)
        {
            const auto* global = FindIn(*m_globalScope, hashed);
            if (global && accepts(global->second))
            {
                result = global->second;
            }
        }
        return result;
    }
    // The scopes this context sees, its parents' included
    [[nodiscard]] size_t GetScopesCount() const
    {
        return m_parentDepth + m_scopes.size();
    }
    // Resolves the parse-tree handles of the template whose code runs here (0118)
    [[nodiscard]] const ArenaView& Nodes() const { return m_nodes; }
    // Switches to another template's tree; returns the previous view (ArenaSwitch)
    ArenaView SetNodes(ArenaView nodes)
    {
        std::swap(nodes, m_nodes);
        return nodes;
    }
    // Makes `*owner` the owner of the tree `nodes` for TreeOwner(); returns the previous pair (OwnedArenaSwitch)
    std::pair<ArenaView, const std::shared_ptr<const void>*> SetNodesOwner(const ArenaView& nodes, const std::shared_ptr<const void>* owner) noexcept
    {
        std::pair<ArenaView, const std::shared_ptr<const void>*> previous(m_ownerNodes, m_nodesOwner);
        m_ownerNodes = nodes;
        m_nodesOwner = owner;
        return previous;
    }
    [[nodiscard]] const std::shared_ptr<const void>* NodesOwner() const noexcept { return m_nodesOwner; }

    auto GetRendererCallback()
    {
        return m_rendererCallback;
    }
    [[nodiscard]] const IRendererCallback* GetRendererCallback() const { return m_rendererCallback; }
    // What keeps the tree the code runs in alive, for a value that outlives the call (a macro, a recursive loop): the
    // owner the call that runs the code brought (OwnedArenaSwitch), else the render callback's, which is null unless it
    // frees replaced trees or ends before an outer render (IRendererCallback::KeepsTreesByValue, docs/tasks/0482, 0521)
    [[nodiscard]] std::shared_ptr<const void> TreeOwner() const
    {
        if (m_nodesOwner && m_ownerNodes == m_nodes)
        {
            // OwnedArenaSwitch sets only an owner that holds something
            JINJA2CPP_ASSERT(*m_nodesOwner);
            return *m_nodesOwner;
        }
        return m_rendererCallback && m_rendererCallback->KeepsTreesByValue() ? m_rendererCallback->TreeOwner(m_nodes) : nullptr;
    }
    // The environment the template was loaded in, if any
    [[nodiscard]] TemplateEnv* GetEnv() const
    {
        return m_rendererCallback ? m_rendererCallback->GetEnv() : nullptr;
    }
    // The sandbox policy of the template (src/sandbox_policy.h), null for none
    [[nodiscard]] const IEngineSandboxPolicy* GetSandboxPolicy() const noexcept { return m_rendererCallback ? m_rendererCallback->GetSandboxPolicy() : nullptr; }
    [[nodiscard]] detail::Dialect GetDialect() const { return m_rendererCallback ? m_rendererCallback->GetDialect() : detail::Dialect::Jinja2; }
    // Settings::userCallablesAsFilters of the template: whether a name that is no filter or test
    // of the template may be a callable among the values
    [[nodiscard]] bool UserCallablesAsFilters() const { return m_rendererCallback ? m_rendererCallback->GetSettings().userCallablesAsFilters : false; }
    // The external scope of a context that has none: a top-level render's, whose params are a
    // ParamsTable, and a nested render's without context. Shared, and never written: FindForWrite
    // finds nothing in an empty map
    static const InternalValueMap& EmptyScope()
    {
        static const InternalValueMap empty;
        return empty;
    }
    // A context for a nested render: with `includeCurrentContext` it sees all of this
    // context's names (see the constructor above for how long it may live), otherwise only
    // the global ones
    [[nodiscard]] RenderContext Clone(bool includeCurrentContext)
    {
        if (!includeCurrentContext)
        {
            return CloneWith(EmptyScope());
        }

        return { *this, GetScopesCount() };
    }
    // Whether the engine's own globals are the last scope (ModuleOptions::builtinGlobals leaves them out)
    [[nodiscard]] bool HasBuiltins() const noexcept { return m_builtinScope != nullptr; }
    void SetBuiltins(const InternalValueMap* builtins) noexcept { m_builtinScope = builtins; }
    // A context of its own, which sees `external` and the global names: an imported module's
    // (docs/tasks/0167). It refers to `external`, which must outlive it, and to nothing else
    // of this context but what the render keeps
    [[nodiscard]] RenderContext CloneWith(const InternalValueMap& external) const
    {
        RenderContext result(external, *m_globalScope, m_rendererCallback, m_builtinScope);
        result.m_templateFrame = m_templateFrame;
        result.m_nodes = m_nodes;
        // A new Context in Jinja2, whose EvalContext starts from the environment's setting
        // wherever the import or include is; the template it renders sets its own
        // (TemplateRenderer::RenderBody, ImportedModule::Render)
        result.ResetAutoescape(m_rendererCallback ? m_rendererCallback->GetSettings().autoescape : false);
        result.SetLookupCache(m_lookupCache);
        return result;
    }

    // The template whose code is running: its blocks and the parent set by `extends`
    [[nodiscard]] TemplateFrame* GetTemplateFrame() const
    {
        return m_templateFrame;
    }
    TemplateFrame* SetTemplateFrame(TemplateFrame* frame)
    {
        std::swap(frame, m_templateFrame);
        return frame;
    }

    [[nodiscard]] LoopControl GetLoopControl() const { return m_loopControl; }
    [[nodiscard]] bool HasLoopControl() const { return m_loopControl != LoopControl::None; }
    void SetLoopControl(LoopControl control) { m_loopControl = control; }
    // Takes the pending loop control, leaving none
    LoopControl TakeLoopControl() { return std::exchange(m_loopControl, LoopControl::None); }
    // Jinja2 decides two things by autoescape (docs/tasks/0179). Whether code escapes its
    // output, `{{ }}`, `~` and `{% filter %}`, is fixed where the code is written: the setting
    // the code is compiled under (IsOutputAutoescape). Whether a result is Markup, of a macro,
    // `caller()`, `{% set %}` block or a filter such as `join`, is the setting in force when it
    // runs, Jinja2's eval_ctx.autoescape (IsAutoescape). `{% autoescape %}` and a new template
    // set both; a macro or block body sets only the first, and runs with its caller's runtime
    // setting (HomeCall). The runtime setting is one per rendered template, as Jinja2's
    // EvalContext is one per Context: an imported macro runs with its module's.
    // `{% autoescape %}` with a value that is not constant (docs/tasks/0216) leaves the
    // compile-time setting (IsStaticAutoescape) as it is and makes the code inside volatile
    // (IsVolatileAutoescape): there the output follows the runtime setting, except a `{{ }}`
    // Jinja2 folds (StaticOutputRenderer), and `~` joins as str. IsOutputAutoescape is the
    // setting the output follows: the runtime one in volatile code, the static one elsewhere
    [[nodiscard]] bool IsAutoescape() const { return m_autoescapeModes.runtime; }
    bool SetAutoescape(bool autoescape)
    {
        std::swap(autoescape, m_autoescapeModes.runtime);
        return autoescape;
    }
    [[nodiscard]] bool IsOutputAutoescape() const { return m_autoescapeModes.output; }
    bool SetOutputAutoescape(bool autoescape)
    {
        std::swap(autoescape, m_autoescapeModes.output);
        return autoescape;
    }
    [[nodiscard]] bool IsStaticAutoescape() const { return m_autoescapeModes.isStatic; }
    // Sets every mode: a module's context, which its template's code runs in
    void ResetAutoescape(bool autoescape) { m_autoescapeModes = { autoescape, autoescape, autoescape, false }; }
    [[nodiscard]] bool IsVolatileAutoescape() const { return m_autoescapeModes.isVolatile; }
    // The value a folded `{{ }}` (key: its renderer) was evaluated to when a render that writes each piece asked
    // whether it folds (OutputFoldsAt), so that rendering it next writes that value instead of evaluating it again
    void KeepFoldedValue(const void* key, InternalValue value)
    {
        m_foldedKey = key;
        m_foldedValue = std::move(value);
    }
    // Whether KeepFoldedValue kept a value for key, which is not null: one comparison, for the renders that kept none
    [[nodiscard]] bool KeptFoldedValue(const void* key) const { return m_foldedKey == key; }
    // The value KeepFoldedValue kept for key, which it gives up; nullopt when it kept none for key
    std::optional<InternalValue> TakeFoldedValue(const void* key)
    {
        if (m_foldedKey != key || !key)
        {
            return std::nullopt;
        }
        m_foldedKey = nullptr;
        return std::exchange(m_foldedValue, InternalValue());
    }
    // Makes this context the root of a new runtime autoescape setting: an included
    // template's, which Jinja2 renders in a new Context
    void NewEvalContext() { m_evalContext.id = NewEvalContextId(); }
    // The code this context runs is of a template whose own autoescape setting is `setting`
    void SetEvalContextSetting(bool setting) { m_evalContext.setting = setting; }
    // This context, made for a template that `caller` includes or imports, runs while `caller` waits. `waiting` must
    // live until it has rendered
    void CalledFrom(const RenderContext& caller, WaitingEvalContext& waiting)
    {
        waiting = { caller.m_evalContext.id, caller.IsAutoescape(), caller.m_waiting };
        m_waiting = &waiting;
    }
    // Nothing waits for this context any more: a module's, which outlives its import
    void EndCalledFrom() { m_waiting = nullptr; }
    // The runtime autoescape setting of the EvalContext of the closure of `site`, called from this context: Jinja2's
    // `context.eval_ctx.autoescape` of the context the closure keeps, which is not the caller's when that runs another
    // template (docs/tasks/0717)
    [[nodiscard]] bool AutoescapeOf(const ClosureSite& site) const;
    // The same of the EvalContext `id`, when code of it runs or waits
    [[nodiscard]] std::optional<bool> OpenAutoescape(std::uint32_t id) const;
    // This context, a call of the closure of `site` made from `caller`, runs under the closure's EvalContext. `waiting`
    // must live as long as the call; `caller` may be this context
    void EnterEvalContextOf(const ClosureSite& site, const RenderContext& caller, WaitingEvalContext& waiting);
    // The same with the setting AutoescapeOf gave
    void EnterEvalContextOf(const ClosureSite& site, const RenderContext& caller, WaitingEvalContext& waiting, bool runtime);

    [[nodiscard]] const EvalContextRef& EvalContext() const { return m_evalContext; }
    // For an EvalContextScope that runs later code written here
    [[nodiscard]] EvalContextPlace PlaceHere() const { return { m_evalContext, m_autoescapeModes }; }

    // The slots of the unit running here (docs/design/0117-name-slots-plan.md)
    [[nodiscard]] const SlotFrame& Frame() const { return m_frame; }
    // The value of slot `index` of `unit`'s frame (0117 P1). Nothing when another unit's
    // frame is installed or the slot is unbound: the caller then looks the name up, so a
    // read that misses costs a lookup, never a wrong value. Never an unbound slot's value
    [[nodiscard]] LookupResult ReadSlot(SlotIndex index, UnitId unit) const
    {
        if (m_frame.unit != unit || index.value >= m_frame.slots.size())
        {
            return {};
        }
        const Slot& slot = m_frame.slots[index.value];
        return slot.IsBound() ? LookupResult(slot) : LookupResult();
    }
    // Makes `frame` the unit's frame, returning the one it replaces
    SlotFrame InstallFrame(const SlotFrame& frame) { return std::exchange(m_frame, frame); }
    // Lets lookups by name see the slots of `view`, as if they were names of the current
    // scope set below the ones its map has. The slots are unbound until engaged, so pushing
    // changes no lookup. With `linkBelow` (ScopeView), the first view of a closure body's
    // scope also hides the scopes from that index up to the current one. `isContextBelow`: ScopeView's
    void PushFrameView(const FrameView& view, size_t linkBelow = ScopeView::NoLink, bool isContextBelow = false)
    {
        JINJA2CPP_ASSERT(!m_scopes.empty() && (m_views.empty() || m_views.back().scopeIndex <= m_scopes.size() - 1));
        // A lookup by name reads the slot of each name
        JINJA2CPP_ASSERT(view.slots.size() >= view.names.size());
        // A link hides scopes below its own, and is the first view of its scope
        JINJA2CPP_ASSERT(linkBelow == ScopeView::NoLink || (linkBelow < GetScopesCount() && (m_views.empty() || m_views.back().scopeIndex < m_scopes.size() - 1)));
        m_views.push_back({ view, static_cast<std::uint32_t>(m_scopes.size() - 1), isContextBelow, linkBelow });
        m_fullWalk = true;
    }
    // Removes the view pushed last; its slots are unbound by then
    void PopFrameView()
    {
        m_views.pop_back();
        UpdateFullWalk();
    }
    // Ends the scopes above the first `scopes` that a failure left, with the views on them, innermost first: the
    // closures defined there keep the names the scopes held, as Jinja2 never reaches their ends (FrameEnd::Stopped).
    // For a render that fails while an outer one may still call its closures (docs/tasks/0525): its own context, a
    // module's, or a template's above its top level (docs/tasks/0560). Throws std::bad_alloc
    void EndScopesLeftByFailure(size_t scopes)
    {
        // `scopes` counts the parents' scopes too (GetScopesCount); the views count this context's own
        JINJA2CPP_ASSERT(scopes >= m_parentDepth);
        const size_t own = scopes - m_parentDepth;
        auto views = m_views.size();
        while (views != 0 && m_views[views - 1].scopeIndex >= own)
        {
            --views;
        }
        TruncateViews(views);
        while (m_scopes.size() > own)
        {
            CaptureClosures(FrameEnd::Stopped(GetScopesCount()));
            ExitScope();
        }
    }
    // The views pushed here, so that a statement leaving by an exception can drop its own
    [[nodiscard]] size_t ViewCount() const { return m_views.size(); }
    void TruncateViews(size_t count)
    {
        m_views.resize(std::min(count, m_views.size()));
        UpdateFullWalk();
    }
    // Binds `slot`, whose name has hash `nameHash`. A slot bound for the first time may hide
    // a name found before, so the lookups of its name are forgotten; giving a bound slot
    // another value forgets none
    template<typename Value>
    void BindSlot(Slot& slot, size_t nameHash, Value&& value)
    {
        if (!slot.IsBound())
        {
            ForgetName(nameHash);
        }
        slot.Bind(std::forward<Value>(value));
    }
    // Unbinds `slots`, whose names are `names`, forgetting the lookups of each that was bound
    void UnbindSlots(Span<Slot> slots, Span<const SlotName> names)
    {
        JINJA2CPP_ASSERT_NOEXCEPT(slots.size() == names.size());
        for (size_t idx = 0; idx != slots.size(); ++idx)
        {
            if (slots[idx].IsBound())
            {
                slots[idx].Unbind();
                ForgetName(names[idx].hash);
            }
        }
    }

    [[nodiscard]] bool IsEqual(const RenderContext& other) const
    {
        if (!IsEqual(m_rendererCallback, other.m_rendererCallback))
        {
            return false;
        }
        if (!IsEqual(this->m_currentScope, other.m_currentScope))
        {
            return false;
        }
        if (!IsEqual(m_externalScope, other.m_externalScope))
        {
            return false;
        }
        if ((m_params == nullptr) != (other.m_params == nullptr) || (m_params && !(*m_params == *other.m_params)))
        {
            return false;
        }
        if (!IsEqual(m_globalScope, other.m_globalScope))
        {
            return false;
        }
        if (m_builtinScope != other.m_builtinScope)
        {
            return false;
        }
        if (m_parent != other.m_parent || m_parentDepth != other.m_parentDepth)
        {
            return false;
        }
        if (m_scopes != other.m_scopes || m_views != other.m_views)
        {
            return false;
        }
        return m_autoescapeModes == other.m_autoescapeModes;
    }

    // Records that the innermost scope holds what a kept closure of `capture` saw, `resets` being the hashes of the
    // names its frames reset, sorted (ClosureCaptures::Kept). Throws std::bad_alloc
    void NoteKeptScope(const std::shared_ptr<ClosureCapture>& capture, SmallVector<std::size_t, 4> resets);
    // The derived context of a scoped block call that has ended, when the code running here is of a closure kept past
    // it, called now, or of one defined in such a call: its capture, and the depth of the scope that holds the
    // closure's copies. Found in the scopes the code sees, so not for a closure of the caller that the kept one calls.
    // Null when the code's context is live, or an ended template's (EnterEndedTemplateFrame)
    struct KeptDerived
    {
        std::shared_ptr<ClosureCapture> capture;
        size_t depth = 0;
    };
    [[nodiscard]] KeptDerived FindKeptDerived() const { return HasKeptScopes() ? FindKeptDerivedImpl() : KeptDerived{}; }

private:
    // Defined in statements.cpp
    [[nodiscard]] KeptDerived FindKeptDerivedImpl() const;

    // A closure records where it was defined, and its calls run there
    friend class ClosureSite;
    friend class EvalContextScope;
    friend class HomeCall;
    friend class AutoescapeGuard;
    friend class OutputAutoescapeGuard;

    // The control block of a context's anchor: it owns nothing, the anchor points at the context
    struct ContextAnchor
    {
    };
    // The anchor, made on first use
    const std::shared_ptr<RenderContext>& Anchor()
    {
        if (!m_anchor)
        {
            m_anchor = std::shared_ptr<RenderContext>(std::make_shared<ContextAnchor>(), this);
        }
        return m_anchor;
    }
    // CaptureClosures for a context that defined such closures. Defined in statements.cpp
    void CaptureClosuresImpl(const FrameEnd& end);
    // A copy of what the template of a chain whose top level is at `depth` stored there, and of what it read there
    // without storing it (BindChainAliases), as CollectNamesDownTo copies names. Throws std::bad_alloc
    [[nodiscard]] std::shared_ptr<InternalValueMap> NamesOfChainTemplate(size_t depth, Span<const std::shared_ptr<ClosureCapture>> captures, const ClosureCapture* keeps) const;
    // The names of the aliases of that template, as ClosureCapture::aliases; null when it has none. Throws std::bad_alloc
    [[nodiscard]] std::shared_ptr<const std::vector<std::size_t>> AliasHashes(size_t depth) const;
    // Adds to `copy`, the copy of the names a block's body set, what the names `names` stand for that the block resolved
    // as it started and its body has none of its own of (FrameEnd::resets); gives their hashes, as AliasHashes. Throws
    // std::bad_alloc
    [[nodiscard]] std::shared_ptr<const std::vector<std::size_t>> AddBlockAliases(InternalValueMap& copy, Span<const SlotName> names, Span<const std::shared_ptr<ClosureCapture>> captures, const ClosureCapture* keeps) const;
    // What `name`, which no scope of its own binds, stands for as an alias: a value an include passes over when it is
    // no value (BindFromBelow)
    [[nodiscard]] InternalValue AliasValue(const HashedName& name) const;
    // Ends the captures among `ending` of the templates of an `extends` chain below the last parent, from `chainDepth`:
    // each takes a copy of its template's names, over that of the context the chain shared, `names` of `context`.
    // Leaves the others in `ending`
    void CaptureChain(SmallVector<std::shared_ptr<ClosureCapture>, 4>& ending, size_t chainDepth, const ClosureCapture& keeps, const std::shared_ptr<InternalValueMap>& names);
    // Whether this context, or one it sees scopes of, holds what a kept closure sees (NoteKeptScope)
    [[nodiscard]] bool HasKeptScopes() const
    {
        for (const auto* ctx = this; ctx; ctx = ctx->m_parent)
        {
            if (ctx->m_captures && !ctx->m_captures->kept.empty())
            {
                return true;
            }
        }
        return false;
    }
    // Adds to `collected` what a lookup here sees in the scopes from the innermost down to
    // scope `lowest`, frame views included, as CollectVisibleNames does but keeping `loop` and
    // the names bound at entry this context does not pass over: the copy for `captures`. The
    // closures that keep one of them go in weakened (MacroStatement::WeakenCapture): holding
    // them as they are, the copy would keep them alive, and they the copy, until the render
    // ends. Defined in statements.cpp
    // Only the names `keeps` reads (ClosureCapture::Reads) when it is not null, and of the scopes below `end`
    void CollectNamesDownTo(InternalValueMap& collected, size_t lowest, Span<const std::shared_ptr<ClosureCapture>> captures, const ClosureCapture* keeps, size_t end = ~size_t{ 0 }) const;
    // Adds to `hidden` the names the scopes from the innermost down to scope `lowest` hold, frame views
    // included, each as an undefined value: what the closures of a loop or `with` body that ended read
    // there (FrameEnd::Soft). Only the names `keeps` reads when it is not null. Defined in statements.cpp
    void HideNamesDownTo(InternalValueMap& hidden, size_t lowest, const ClosureCapture* keeps) const;
    // The capture of scope `depth - 1`, which this context or one it was made from has: the one
    // its closures share, else a new one there (ClosureSite::CaptureOnEnd), or what a call of a
    // kept closure sees there (EnterCapturedScope). Null for depth 0. Defined in statements.cpp.
    // Throws std::bad_alloc
    std::shared_ptr<ClosureCapture> CaptureOfScope(size_t depth);
    // Adds a capture of one of this context's scopes (CaptureOfScope). Defined in statements.cpp
    void AddClosureCapture(const std::shared_ptr<ClosureCapture>& capture);
    // A scope holding what a closure kept (ClosureSite::Kept), linked below `link`
    // (HomeCall::EnterCaptured); `capture` is the closure's (CaptureOfScope finds it for the
    // scope). Defined in statements.cpp. Throws std::bad_alloc
    void EnterCapturedScope(const ClosureKept& kept, const ClosureHome& home, const std::shared_ptr<ClosureCapture>& capture);
    // What Jinja2's context holds for `name` here: the template's top level, a scoped block's derived context, the
    // render's params and globals (FindTopLevelName, FindParentName); null when none has it. Defined in statements.cpp
    // A closure whose body links below `link` (EnterCapturedScope) and is called in a call of a kept closure has that
    // one's context
    [[nodiscard]] const InternalValue* FindContextValue(const std::string& name, std::size_t hash, size_t link);
    // What an include in a call of a closure that kept `kept` finds for `name`, a name one of its frames reset: what
    // Jinja2's context holds (EnterCapturedScope)
    [[nodiscard]] InternalValue ResetContextValue(const ClosureKept& kept, const std::string& name, std::size_t hash, size_t link);
    // Forgets the scopes of what kept closures saw (EnterCapturedScope) from `depth` up, which
    // a call leaves
    void DropKeptAbove(size_t depth) noexcept
    {
        auto& kept = m_captures->kept;
        while (!kept.empty() && kept.back().depth > depth)
        {
            kept.pop_back();
        }
    }
    // Whether something outside the innermost scope, the frame of `capture` that ends, holds
    // one of the closures that keep `capture`: else no call can read the copy. Defined in
    // statements.cpp
    [[nodiscard]] bool CaptureEscapes(const std::shared_ptr<ClosureCapture>& capture) const;
    // The serial of scope `depth - 1` (ScopeStack::Stamp), when it is one of this context's
    // own; 0 otherwise
    uint32_t SerialBelow(size_t depth)
    {
        return depth > m_parentDepth && depth - m_parentDepth <= m_scopes.size() ? m_scopes.Stamp(depth - 1 - m_parentDepth) : 0;
    }
    // Whether scope `depth - 1` is still the one whose SerialBelow was `serial`. The scopes of
    // the parents this context sees never change while it is alive
    [[nodiscard]] bool HasScopeBelow(size_t depth, uint32_t serial) const
    {
        return depth <= m_parentDepth || (depth - m_parentDepth <= m_scopes.size() && m_scopes.Serial(depth - 1 - m_parentDepth) == serial);
    }

    // The entry of the name `val` in the innermost scope that has it; null when none does
    template<typename Key>
    [[nodiscard]] JINJA2CPP_ALWAYS_INLINE const InternalValue* FindEntry(const Key& val) const
    {
        return FindEntryFrom(this, m_scopes.size(), m_parentDepth, val);
    }
    // FindEntry from the `count` innermost scopes of `ctx` (this context or a parent it sees
    // `limit` scopes of) outwards
    template<typename Key>
    [[nodiscard]] JINJA2CPP_ALWAYS_INLINE const InternalValue* FindEntryFrom(const RenderContext* ctx, size_t count, size_t limit, const Key& val) const
    {
        auto finder = [&val](const InternalValueMap& map) -> const InternalValue* {
            const auto* p = FindIn(map, val);
            return p ? &p->second : nullptr;
        };

        // The scopes of this context, then the ones it sees of its parents. Scopes past the
        // first chunk are rare and searched out of line
        for (; ctx;)
        {
            if (count > ScopeStack::ChunkSize)
            {
                const auto* result = FindInDeepScopes(ctx->m_scopes, count, ToHashedName(val));
                if (result)
                {
                    return result;
                }
                count = ScopeStack::ChunkSize;
            }
            const auto* first = ctx->m_scopes.FirstChunk();
            for (const auto* p = first + count; p != first;)
            {
                --p;
                const auto* result = finder(*p);
                if (result)
                {
                    return result;
                }
            }
            ctx = ctx->m_parent;
            if (ctx)
            {
                count = ctx->VisibleScopesCount(limit);
                limit = std::min(limit, ctx->m_parentDepth);
            }
        }

        return FindInOuterLevels(val);
    }
    // FindEntryFrom past the scopes: the params, the external, global and built-in scopes
    template<typename Key>
    [[nodiscard]] JINJA2CPP_ALWAYS_INLINE const InternalValue* FindInOuterLevels(const Key& val) const
    {
        if (m_params && !m_params->empty())
        {
            if (const auto* result = m_params->Find(ToParamName(val)))
            {
                return result;
            }
        }
        const InternalValueMap* map = m_externalScope;
        for (int idx = 0; map; ++idx)
        {
            if (const auto* p = FindIn(*map, val))
            {
                return &p->second;
            }
            map = idx == 0 ? m_globalScope : (idx == 1 ? m_builtinScope : nullptr);
        }
        return nullptr;
    }

    // The depth of the scope the running template's top level binds its names in: the last of those its frame starts
    // with (TemplateFrame::baseDepth counts them)
    [[nodiscard]] size_t TopLevelDepth() const
    {
        const size_t base = m_templateFrame ? m_templateFrame->baseDepth : 0;
        return base == 0 ? 0 : base - 1;
    }
    // The depth of the last template's top level that has started in the chain the top level at `depth` is of: what a
    // block called there sees, as its context (docs/tasks/0659)
    [[nodiscard]] size_t ChainTopOf(size_t depth) const
    {
        for (const auto* frame = m_templateFrame; frame; frame = frame->outer)
        {
            if (depth < frame->baseDepth && depth + frame->ChildScopes() >= frame->baseDepth && GetScopesCount() >= frame->baseDepth)
            {
                return frame->baseDepth;
            }
        }
        return depth;
    }
    // The depth of the first scope the templates of the running one's chain bind their top-level names in: TopLevelDepth,
    // or below it in a parent whose child set names (ParentRender::childScopes)
    [[nodiscard]] size_t ChainDepth() const { return TopLevelDepth() - (m_templateFrame ? m_templateFrame->ChildScopes() : 0); }
    // Whether a closure body's link, on below scope `link` of this context, hides top-level scopes of the running parent
    // templates: the closure is of a template that extends them. Jinja2's templates of a chain share one context, where
    // the closure's names that its own template does not bind are looked up, so a walk that takes the link goes on in
    // the scopes VisitChainOfLink visits (docs/tasks/0659)
    [[nodiscard]] bool HidesParentScopes(size_t link) const
    {
        if (!m_templateFrame || m_templateFrame->ChildScopes() == 0)
        {
            return false;
        }
        const size_t first = ChainDepth();
        return link > first && link <= TopLevelDepth() && first >= m_parentDepth && TopLevelDepth() < m_parentDepth + m_scopes.size();
    }
    // The top-level scopes of the chain for such a closure: its own template's, whose names are its locals, then as the
    // context binds them the running parents', innermost first, and those of its template's children. Calls
    // `visit(scope, depth)` with each until one returns true; returns whether one did
    template<typename Context, typename Visit>
    static bool VisitChainOfLink(Context& ctx, size_t link, const Visit& visit)
    {
        const auto visitAt = [&ctx, &visit](size_t depth) { return visit(&ctx.m_scopes[depth - ctx.m_parentDepth], depth); };
        if (visitAt(link - 1))
        {
            return true;
        }
        for (size_t depth = ctx.TopLevelDepth(); depth >= link; --depth)
        {
            if (visitAt(depth))
            {
                return true;
            }
        }
        for (size_t depth = link - 1; depth > ctx.ChainDepth(); --depth)
        {
            if (visitAt(depth - 1))
            {
                return true;
            }
        }
        return false;
    }
    // `val` in those scopes, or the alias the closure's template has of it (BindChainAliases), which no context holds.
    // A name a running parent only bound at its entry is in no context yet
    [[nodiscard]] JINJA2CPP_NOINLINE_INLINE LookupResult FindInChainOfLink(size_t link, const HashedName& val, size_t entryPassDepth) const
    {
        LookupResult result;
        VisitChainOfLink(*this, link, [&](const InternalValueMap* scope, size_t depth) {
            const auto* p = FindIn(*scope, val);
            if (!p || (depth >= link ? IsEntryBinding(p->second, val.hash) : depth < entryPassDepth && IsPassedOverAt(depth, p->second, val.hash)))
            {
                // An include passes over an alias, unless the template stores the name in a branch
                result = depth + 1 == link ? FindChainAlias(link, val, depth < entryPassDepth) : LookupResult();
                return static_cast<bool>(result);
            }
            result = LookupResult(p->second);
            return true;
        });
        return result;
    }
    struct ChainAliases;
    // The alias `val` has in the template whose top-level scope is `depth - 1`. `passesOver`: only one that a context
    // passed on by the template holds, ChainAliases::stored
    [[nodiscard]] LookupResult FindChainAlias(size_t depth, const HashedName& val, bool passesOver = false) const
    {
        const auto* aliases = FindChainAliases(depth);
        const auto* p = aliases ? FindIn(aliases->names, val) : nullptr;
        if (!p || (passesOver && (IsEntryBinding(p->second, val.hash) || !std::binary_search(aliases->stored.begin(), aliases->stored.end(), val.hash))))
        {
            return {};
        }
        return LookupResult(p->second);
    }
    // All of them, null when it has none
    [[nodiscard]] const ChainAliases* FindChainAliases(size_t depth) const
    {
        for (const auto* aliases = FirstChainAliases(); aliases; aliases = aliases->next.get())
        {
            if (aliases->depth == depth)
            {
                return aliases;
            }
        }
        return nullptr;
    }
    // The scope at `depth` below the running template's top level, in the context that owns it
    [[nodiscard]] const InternalValueMap& ScopeAt(size_t depth) const
    {
        const auto* owner = this;
        while (owner->m_parentDepth > depth)
        {
            owner = owner->m_parent;
        }
        return owner->m_scopes[depth - owner->m_parentDepth];
    }
    // Whether the scope at `depth` is in the part of Python's Context FindTopLevelName (`topLevel`) or FindParentName reads,
    // `limit` being where it ends (PartLimit)
    [[nodiscard]] bool InPart(size_t depth, size_t limit, bool topLevel) const { return topLevel ? depth <= limit && depth >= ChainDepth() : depth < limit; }
    // The depth the part ends at: the top level's, or in a scoped block, where the context is the derived one, every
    // scope below the block's (MarkDerived)
    [[nodiscard]] size_t PartLimit(bool topLevel) const
    {
        if (topLevel)
        {
            return TopLevelDepth();
        }
        return InDerivedBlock() ? m_derivedDepth : ChainDepth();
    }
    // The innermost value of `name` among the scopes of a part of Python's Context (FindTopLevelName)
    [[nodiscard]] const InternalValue* FindInPart(const std::string& name, bool topLevel) const
    {
        // A scoped block's top level is empty: its context is derived, which holds everything in its parent
        if (topLevel && InDerivedBlock())
        {
            return nullptr;
        }
        // `loop` is no name of a part, except the one a scoped block's parent shows (the loop around the block) and one
        // the template's top level itself sets
        const bool isLoop = name == "loop";
        const InternalValue* result = nullptr;
        const auto hashed = ToHashedName(name);
        const size_t top = TopLevelDepth();
        // The names of a chain's templates, whichever of them the code running is of: a closure of a child does not see
        // its parents' scopes (docs/tasks/0659)
        for (size_t depth = top; topLevel && depth > ChainDepth(); --depth)
        {
            if (const auto* p = FindIn(ScopeAt(depth), hashed); p && !IsEntryBinding(p->second, hashed.hash))
            {
                return &p->second;
            }
        }
        const size_t limit = PartLimit(topLevel);
        const bool loopInParent = !topLevel && InDerivedBlock();
        VisitScopes(
            *this,
            [&](const InternalValueMap* scope, size_t depth) {
                if (!InPart(depth, limit, topLevel))
                {
                    return false;
                }
                const auto* p = FindIn(*scope, hashed);
                if (!p || IsPassedOverAt(depth, p->second, hashed.hash) || (isLoop && !loopInParent && (!topLevel || depth != top)))
                {
                    return false;
                }
                result = &p->second;
                return true;
            },
            [&](const FrameView& view, size_t depth) {
                if (!InPart(depth, limit, topLevel) || (isLoop && !loopInParent))
                {
                    return false;
                }
                const auto idx = FindInView(view, hashed);
                if (idx == view.names.size())
                {
                    return false;
                }
                result = &static_cast<const InternalValue&>(view.slots[idx]);
                return true;
            });
        return result;
    }
    // Adds the names of the params, the external, global and built-in scopes (FindInOuterLevels)
    void AddOuterLevelNames(std::vector<std::string>& names) const
    {
        if (m_params)
        {
            for (const auto& param : *m_params)
            {
                names.emplace_back(param.name);
            }
        }
        for (const auto* map : { m_externalScope, m_globalScope, m_builtinScope })
        {
            if (!map)
            {
                continue;
            }
            for (const auto& entry : *map)
            {
                names.emplace_back(entry.first);
            }
        }
    }
    // The names a part of Python's Context holds (CollectTopLevelNames), sorted, each once
    [[nodiscard]] std::vector<std::string> CollectPartNames(bool topLevel) const
    {
        std::vector<std::string> names;
        if (topLevel && InDerivedBlock())
        {
            return names;
        }
        const size_t limit = PartLimit(topLevel);
        VisitScopes(
            *this,
            [&](const InternalValueMap* scope, size_t depth) {
                if (InPart(depth, limit, topLevel))
                {
                    for (const auto& entry : *scope)
                    {
                        names.emplace_back(entry.first);
                    }
                }
                return false;
            },
            [&](const FrameView& view, size_t depth) {
                if (InPart(depth, limit, topLevel))
                {
                    for (size_t idx = 0; idx != view.names.size(); ++idx)
                    {
                        names.emplace_back(view.nodes.Text(view.names[idx].name));
                    }
                }
                return false;
            });
        if (!topLevel)
        {
            AddOuterLevelNames(names);
        }
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
        // What a lookup of the part finds: a bound slot, not a name bound at entry only, never `loop`
        names.erase(std::remove_if(names.begin(), names.end(),
                                   [this, topLevel](const std::string& name) { return !(topLevel ? FindTopLevelName(name) : FindParentName(name)); }),
                    names.end());
        return names;
    }

    template<typename Key>
    JINJA2CPP_ALWAYS_INLINE static const InternalValueMap::value_type* FindIn(const InternalValueMap& map, const Key& name)
    {
        // An empty scope (a loop body without `set`) is skipped without hashing the name
        if (map.empty())
        {
            return nullptr;
        }
        auto p = map.find(name);
        return p != map.end() ? &*p : nullptr;
    }
    // The innermost of the scopes this context sees from index `minDepth` up that has `name`
    [[nodiscard]] LookupResult FindInScopesFrom(const std::string& name, size_t minDepth) const
    {
        LookupResult result;
        const auto hashed = ToHashedName(name);
        VisitScopes(
            *this,
            [&](const InternalValueMap* scope, size_t depth) {
                if (depth < minDepth)
                {
                    return true;
                }
                const auto* p = FindIn(*scope, hashed);
                if (p)
                {
                    result = LookupResult(p->second);
                }
                return p != nullptr;
            },
            [&](const FrameView& view, size_t depth) {
                if (depth < minDepth)
                {
                    return true;
                }
                const auto idx = FindInView(view, hashed);
                if (idx == view.names.size())
                {
                    return false;
                }
                result = LookupResult(view.slots[idx]);
                return true;
            });
        return result;
    }
    // `name` is taken by value: a pointer to the caller's copy would make it a stack variable
    // The innermost of the scopes [ScopeStack::ChunkSize, count) of `scopes` that has `name`
    JINJA2CPP_NOINLINE_INLINE static const InternalValue* FindInDeepScopes(const ScopeStack& scopes, size_t count, HashedName name)
    {
        for (; count > ScopeStack::ChunkSize; --count)
        {
            const auto& scope = scopes[count - 1];
            auto p = scope.find(name);
            if (p != scope.end())
            {
                return &p->second;
            }
        }
        return nullptr;
    }
    // Calls `onMap` with each scope `ctx` sees, innermost first, and `onView` with the views of
    // each scope right after its map, until one returns true; returns whether one did. Both
    // also get the scope's index among the scopes `ctx` sees
    // A closure body's link (ScopeView::linkBelow) passes over the scopes between its own and
    // the place the closure was defined, but for those HidesParentScopes tells, visited out of order
    // An `onMap` that takes a third argument also gets the depth below which `ctx` passes over the names bound at entry
    template<typename Context, typename OnMap, typename OnView>
    static bool VisitScopes(Context& ctx, const OnMap& onMap, const OnView& onView) // NOLINT(readability-function-cognitive-complexity): score 34, kept whole (task 0659)
    {
        ctx.CheckPrefix();
        size_t limit = ctx.GetScopesCount();
        size_t entryPassDepth = ctx.m_entryPassDepth;
        const auto visitMap = [&onMap, &entryPassDepth](auto* scope, size_t depth) {
            if constexpr (std::is_invocable_v<const OnMap&, decltype(scope), size_t, size_t>)
            {
                return onMap(scope, depth, entryPassDepth);
            }
            else
            {
                static_cast<void>(entryPassDepth);
                return onMap(scope, depth);
            }
        };
        for (auto* cur = &ctx; cur; cur = cur->m_parent)
        {
            // The views of the scopes not visited yet are below this index
            size_t views = cur->m_views.size();
            for (size_t idx = cur->VisibleScopesCount(limit); idx != 0; --idx)
            {
                const size_t depth = cur->m_parentDepth + idx - 1;
                if (visitMap(&cur->m_scopes[idx - 1], depth))
                {
                    return true;
                }
                // The views of a scope a child does not see are passed over
                size_t link = ScopeView::NoLink;
                for (; views != 0 && cur->m_views[views - 1].scopeIndex >= idx - 1; --views)
                {
                    const auto& view = cur->m_views[views - 1];
                    if (view.scopeIndex != idx - 1)
                    {
                        continue;
                    }
                    if (onView(view.view, depth))
                    {
                        return true;
                    }
                    link = std::min(link, view.linkBelow);
                    if (view.isContextBelow)
                    {
                        entryPassDepth = std::max(entryPassDepth, view.linkBelow);
                    }
                }
                if (link != ScopeView::NoLink)
                {
                    JINJA2CPP_ASSERT(link <= depth);
                    if (cur->HidesParentScopes(link))
                    {
                        if (VisitChainOfLink(*cur, link, visitMap))
                        {
                            return true;
                        }
                        link = cur->ChainDepth();
                    }
                    if (link > cur->m_parentDepth)
                    {
                        // On at scope `link - 1` of this context, after the decrement
                        idx = link - cur->m_parentDepth + 1;
                        continue;
                    }
                    limit = std::min(limit, link);
                    break;
                }
            }
            limit = std::min(limit, cur->m_parentDepth);
        }
        return false;
    }
    // The index of the bound slot of `view` named `name`; the size of the view when none is
    template<typename Name>
    static size_t FindInView(const FrameView& view, const Name& name)
    {
        for (size_t idx = 0; idx != view.names.size(); ++idx)
        {
            const auto& slotName = view.names[idx];
            if (slotName.hash == name.hash && NameEqual::Equal(view.nodes.Text(slotName.name), name.name) && view.slots[idx].IsBound())
            {
                return idx;
            }
        }
        return view.names.size();
    }
    // FindValue for a context that sees frame views: each scope with the views attached to it,
    // innermost first, through the parents, then the external, global and built-in scopes.
    // Out of line, so that the common path stays short; `val` is taken by value for the same
    // reason as in FindInDeepScopes
    [[nodiscard]] JINJA2CPP_NOINLINE_INLINE LookupResult FindValueWithViews(HashedName val) const
    {
        size_t count = m_scopes.size();
        size_t limit = m_parentDepth;
        size_t entryPassDepth = m_entryPassDepth;
        for (const auto* ctx = this; ctx;)
        {
            size_t link = ScopeView::NoLink;
            if (const auto result = ctx->FindInScopesWithViews(count, val, link, entryPassDepth))
            {
                return result;
            }
            // A closure body's link: on below scope `link`, in this context or a parent
            if (link != ScopeView::NoLink)
            {
                if (ctx->HidesParentScopes(link))
                {
                    if (const auto result = ctx->FindInChainOfLink(link, val, entryPassDepth))
                    {
                        return result;
                    }
                    link = ctx->ChainDepth();
                }
                if (link > ctx->m_parentDepth)
                {
                    count = link - ctx->m_parentDepth;
                    continue;
                }
                limit = std::min(limit, link);
            }
            ctx = ctx->m_parent;
            if (ctx)
            {
                count = ctx->VisibleScopesCount(limit);
                limit = std::min(limit, ctx->m_parentDepth);
            }
        }
        const auto* p = FindEntryFrom(static_cast<const RenderContext*>(nullptr), 0, 0, val);
        return p ? LookupResult(*p) : LookupResult();
    }
    // The innermost of the `count` innermost scopes of this context, and the views attached to
    // them, that has `val`. Stops at a closure body's link, which it stores in `link`. Passes
    // over a name bound at entry in a scope below `entryPassDepth` (PassOverEntryBindings), which a link raises to its
    // own depth when the scopes below are a context (ScopeView::isContextBelow)
    [[nodiscard]] LookupResult FindInScopesWithViews(size_t count, const HashedName& val, size_t& link, size_t& entryPassDepth) const
    {
        // A context that holds no kept closure has no reset to pass over (IsOwnReset): its loop stays as short
        // as one that checks the entry bindings only
        return m_captures ? FindInScopesWithViews<true>(count, val, link, entryPassDepth) : FindInScopesWithViews<false>(count, val, link, entryPassDepth);
    }
    template<bool hasKept>
    [[nodiscard]] LookupResult FindInScopesWithViews(size_t count, const HashedName& val, size_t& link, size_t& entryPassDepth) const
    {
        // The views of the scopes a child does not see are passed over
        size_t views = m_views.size();
        for (size_t idx = count; idx != 0; --idx)
        {
            if (const auto* p = FindIn(m_scopes[idx - 1], val); p && (m_parentDepth + idx > entryPassDepth || !IsPassedOverHere<hasKept>(m_parentDepth + idx, p->second, val.hash)))
            {
                return LookupResult(p->second);
            }
            for (; views != 0 && m_views[views - 1].scopeIndex >= idx - 1; --views)
            {
                const auto& view = m_views[views - 1];
                if (view.scopeIndex != idx - 1)
                {
                    continue;
                }
                const auto slot = FindInView(view.view, val);
                if (slot != view.view.names.size())
                {
                    return LookupResult(view.view.slots[slot]);
                }
                // A link is on the first view of its scope (PushFrameView): the scope is done
                if (view.linkBelow != ScopeView::NoLink)
                {
                    JINJA2CPP_ASSERT(view.linkBelow < m_parentDepth + idx);
                    link = view.linkBelow;
                    if (view.isContextBelow)
                    {
                        entryPassDepth = std::max(entryPassDepth, link);
                    }
                    return {};
                }
            }
        }
        return {};
    }
    // Whether a context passing over entry bindings (PassOverEntryBindings) passes over `value`, found under the
    // name with hash `hash` in the scope at `index` of the stack this context sees: the undefined a frame bound
    // there at its entry, or a value a frame around a kept closure reset (EnterCapturedScope, docs/tasks/0663) or its
    // template only had an alias of (ClosureCapture::aliases)
    [[nodiscard]] bool IsPassedOverAt(size_t index, const InternalValue& value, std::size_t hash) const
    {
        return IsEntryBinding(value, hash) || IsResetAt(index, hash);
    }
    // IsPassedOverAt for the scope `depth - 1`, which this context owns; `hasKept` when it has kept-closure scopes
    template<bool hasKept>
    [[nodiscard]] bool IsPassedOverHere(size_t depth, const InternalValue& value, std::size_t hash) const
    {
        if constexpr (hasKept)
        {
            return IsEntryBinding(value, hash) || (m_captures && IsOwnReset(depth, hash));
        }
        else
        {
            static_cast<void>(depth);
            return IsEntryBinding(value, hash);
        }
    }
    // Whether the value under `hash` in the scope at `index` of the stack this context sees is one an include in a kept
    // closure passes over (EnterCapturedScope). Out of line: only a render that keeps closures past a
    // loop finds one
    [[nodiscard]] JINJA2CPP_NOINLINE_INLINE bool IsResetAt(size_t index, std::size_t hash) const
    {
        for (const auto* ctx = this; ctx; ctx = ctx->m_parent)
        {
            if (index >= ctx->m_parentDepth)
            {
                return ctx->m_captures && ctx->IsOwnReset(index + 1, hash);
            }
        }
        return false;
    }
    // IsResetAt for the scope `depth - 1` of this context, which has kept-closure scopes
    [[nodiscard]] JINJA2CPP_NOINLINE_INLINE bool IsOwnReset(size_t depth, std::size_t hash) const
    {
        const auto& kept = m_captures->kept;
        return std::any_of(kept.begin(), kept.end(), [depth, hash, this](const ClosureCaptures::Kept& k) {
            return k.depth == depth && HasScopeBelow(k.depth, k.serial) && std::binary_search(k.resets.begin(), k.resets.end(), hash);
        });
    }
    // Whether `value`, found under the name with hash `hash`, is the undefined a frame bound
    // to that name at its entry
    static bool IsEntryBinding(const InternalValue& value, std::size_t hash)
    {
        const auto* undefined = GetIf<UndefinedValue>(&value);
        return undefined != nullptr && IsEntryBinding(*undefined, hash);
    }
    static bool IsEntryBinding(const UndefinedValue& undefined, std::size_t hash)
    {
        return undefined.atEntry && undefined.entryHash == static_cast<std::uint32_t>(hash);
    }
    // The scopes a child sees of its parent are still there (see the constructor): the
    // parent pushes and pops only above them
    void CheckPrefix() const { JINJA2CPP_ASSERT(!m_parent || m_parent->GetScopesCount() >= m_parentDepth); }
    // The current scope is the innermost one
    ScopeRef CurrentScopeRef() { return { *this, m_scopes.back(), CurrentBuckets() }; }
    uint32_t& CurrentBuckets() { return m_scopes.Buckets(m_scopes.size() - 1); }
    void UpdateCurrentScope() { m_currentScope = m_scopes.empty() ? nullptr : &m_scopes.back(); }
    void UpdateFullWalk() { m_fullWalk = m_inheritsViews || m_entryPassDepth != 0 || !m_views.empty(); }
    static HashedName ToHashedName(const HashedName& name) { return name; }
    static HashedName ToHashedName(const std::string& name) { return { name, HashedName::Hash(name) }; }
    // The params take a HashedName as it is, and hash a std::string only past ParamsTable::LinearMax
    static HashedName ToParamName(const HashedName& name) { return name; }
    static std::string_view ToParamName(const std::string& name) { return name; }

    // How many of the scopes of this context a child seeing `limit` scopes sees
    [[nodiscard]] size_t VisibleScopesCount(size_t limit) const
    {
        if (limit >= m_parentDepth + m_scopes.size())
        {
            return m_scopes.size();
        }
        return limit > m_parentDepth ? limit - m_parentDepth : 0;
    }

    static bool IsEqual(const IRendererCallback* lhs, const IRendererCallback* rhs)
    {
        if (lhs && rhs)
        {
            return lhs->IsEqual(*rhs);
        }
        if ((!lhs && rhs) || (lhs && !rhs))
        {
            return false;
        }
        return true;
    }

    static bool IsEqual(const InternalValueMap* lhs, const InternalValueMap* rhs)
    {
        if (lhs && rhs)
        {
            return *lhs == *rhs;
        }
        if ((!lhs && rhs) || (lhs && !rhs))
        {
            return false;
        }
        return true;
    }

    IRendererCallback* m_rendererCallback{};
    InternalValueMap* m_currentScope{};
    const InternalValueMap* m_externalScope{};
    // The params of a top-level render, searched where the external scope is (docs/tasks/0513);
    // null in the contexts CloneWith makes, which do not see them
    ParamsTable* m_params{};
    const InternalValueMap* m_globalScope{};
    const InternalValueMap* m_builtinScope{};
    TemplateFrame* m_templateFrame{};
    ArenaView m_nodes;
    // The owner of the tree `m_ownerNodes`, which a call of code of another render runs on this context holds
    // (OwnedArenaSwitch): TreeOwner() uses it while `m_nodes` is that tree. Not owning: the call's own object. Copied
    // by the contexts a call makes, which end within it; not by CloneWith's, which may outlive it (docs/tasks/0521)
    ArenaView m_ownerNodes;
    const std::shared_ptr<const void>* m_nodesOwner = nullptr;
    LoopControl m_loopControl = LoopControl::None;
    // The context this one was made from and how many of its scopes this one sees, below
    // its own; null for a context that copies no scopes
    RenderContext* m_parent{};
    size_t m_parentDepth{};
    // The scopes below it do not set `self` (SetSelfDepth)
    size_t m_selfDepth{};
    // NoteClosure; not copied
    std::size_t m_closuresMade = 0;
    // The context of the scoped block an unscoped block is called in the body of, which Jinja2 calls with that block's
    // derived context: its `self` is that block's (SetSelfOf); it outlives this one
    RenderContext* m_selfOwner = nullptr;
    // Read by FindSelf in a block (SetSelfFromContext)
    bool m_selfFromContext = false;
    // An imported module's context that ends with the host's call that made it, before the
    // render (SetEndsWithCall); not copied
    bool m_endsWithCall = false;
    // This context is such a module's or one made on it (EndingModule); copied
    bool m_inEndingModule = false;
    // SetTopLevelRun and MadeOtherClosures; not copied
    bool m_topLevelRun = false;
    bool m_madeOtherClosures = false;
    // A module imported with context that the render may end before it ends (SetReleasable); not copied
    bool m_releasableModule = false;
    // This context is such a module's or one made on it (NoteClosure); copied
    bool m_inReleasableModule = false;
    // An included template's context, which ends before the render (SetEndsBeforeRender); not copied
    bool m_endsBeforeRender = false;
    // A module's context: the names its top level imported (SetModuleImports); not copied
    ModuleImports* m_moduleImports = nullptr;
    // The captures of this context's scopes (ClosureCapture), of the closures defined here
    // that keep what they see of their frames when those end and of the frames below them,
    // made with the first; not copied
    struct ClosureCaptures
    {
        std::vector<std::weak_ptr<ClosureCapture>> sites;
        // The scopes holding what a call of a kept closure sees (EnterCapturedScope), each
        // with the closure's capture, whose frames they stand for
        struct Kept
        {
            uint32_t depth;
            uint32_t serial;
            std::weak_ptr<ClosureCapture> capture;
            // The hashes of the names its scope holds the undefined values of the frames that reset them, sorted
            // (CapturedFrame::Reset): an include or import with context passes over them
            SmallVector<std::size_t, 4> resets;
        };
        std::vector<Kept> kept;
        // KeepEndedSelf
        std::unique_ptr<InternalValue> endedSelf;
        // The capture its blocks find the names by, until the closures that end take theirs: none of them shares it when
        // they are all of another scope of an `extends` chain (docs/tasks/0659)
        std::shared_ptr<ClosureCapture> endedSelfCapture;
        // The depth of the top level of the outermost child of the template that ended, 0 before: the scopes from there
        // up are those of the templates of an `extends` chain, each with names of its own (docs/tasks/0672)
        size_t chainDepth = 0;
        // The `self` of a scoped block's call for the closures its body's end copies the names for (CaptureBlockClosures)
        std::unique_ptr<InternalValue> blockSelf;
        // The ones whose closure or frame is gone are dropped when there are this many
        size_t pruneAt = 16;

        ClosureCaptures() = default;
        ClosureCaptures(const ClosureCaptures&) = delete;
        ClosureCaptures(ClosureCaptures&&) = delete;
        ClosureCaptures& operator=(const ClosureCaptures&) = delete;
        ClosureCaptures& operator=(ClosureCaptures&&) = delete;
        // Few contexts have one: kept out of the context's own destructor, which every render runs (docs/tasks/0709)
        JINJA2CPP_COLD_INLINE ~ClosureCaptures() = default;
    };
    std::unique_ptr<ClosureCaptures> m_captures;
    // The aliases of the templates of a chain (BindChainAliases), by the depth of their top-level scope, the innermost
    // first, as many as the chain has templates
    struct ChainAliases
    {
        size_t depth;
        InternalValueMap names;
        // The hashes, sorted, of those the template also stores in a branch (SlotName::StoresMarker)
        std::vector<std::size_t> stored;
        std::unique_ptr<ChainAliases> next;
    };
    // What few contexts have, out of line for the others; not copied
    struct Extras
    {
        // The `self` of the block call this context runs, when it sees more than its template's top level (FindSelf);
        // empty until made
        InternalValue blockSelf;
        std::unique_ptr<ChainAliases> chainAliases;

        Extras() = default;
        Extras(const Extras&) = delete;
        Extras(Extras&&) = delete;
        Extras& operator=(const Extras&) = delete;
        Extras& operator=(Extras&&) = delete;
        // Few contexts have one: kept out of the context's own destructor, which every render runs (docs/tasks/0709)
        JINJA2CPP_COLD_INLINE ~Extras() = default;
    };
    std::unique_ptr<Extras> m_extras;
    Extras& MakeExtras()
    {
        if (!m_extras)
        {
            m_extras = std::make_unique<Extras>();
        }
        return *m_extras;
    }
    [[nodiscard]] const ChainAliases* FirstChainAliases() const { return m_extras ? m_extras->chainAliases.get() : nullptr; }
    // The innermost of this context's own among the first `link` scopes that a call of a kept closure entered its
    // copies in; null when none. Defined in statements.cpp
    [[nodiscard]] const ClosureCaptures::Kept* KeptScopeBelow(size_t link) const;
    ScopeStack m_scopes;
    SlotFrame m_frame;
    // The frame views attached to this context's scopes, by scope index
    SmallVector<ScopeView, 3> m_views;
    // Whether lookups take FindValueWithViews: there is a frame view in sight
    bool m_fullWalk = false;
    // Whether a parent this context sees scopes of has frame views. Set once, when the
    // context is made: while this context is alive the parent pushes and pops views only
    // above the scopes this one sees (see the constructor), which it never searches
    bool m_inheritsViews = false;
    // A scope of this context, or of one it was made from, holds names bound at entry
    bool m_hasEntryBindings = false;
    // The scopes below this depth are the parent of the derived context of a `scoped` block call (MarkDerived); 0 outside
    std::uint32_t m_derivedDepth = 0;
    // Set by MarkDerived on the block call's own context, and copied to none made from it
    bool m_ownsDerivedCaptures = false;
    // Lookups pass over the names bound at entry in the scopes below this depth
    // (PassOverEntryBindings)
    size_t m_entryPassDepth = 0;
    static constexpr size_t MaxSpareScopeBuckets = 64;
    // A scope left empty, kept for the next EnterScope; copies do not take it
    std::optional<InternalValueMap> m_spareScope;
    AutoescapeModes m_autoescapeModes;
    // KeepFoldedValue: a copy does not take it
    const void* m_foldedKey = nullptr;
    InternalValue m_foldedValue;
    EvalContextRef m_evalContext;
    // The innermost EvalContext that waits for this one's code, else null
    const WaitingEvalContext* m_waiting = nullptr;
    static uint32_t NewEvalContextId()
    {
        static std::atomic<uint32_t> next{ 0 };
        return next.fetch_add(1, std::memory_order_relaxed) + 1;
    }
    LookupCache* m_lookupCache{};
    uint64_t m_epoch{};
#if JINJA2CPP_FULL_CONTRACT_CHECKS
    // Calls running that must not read the lookup cache (HomeCall::NoCachedLookups)
    int m_noCachedLookups = 0;
#endif
    // The only owner of this context's anchor, made when a closure is first defined here: the
    // closures hold weak references to it, and a call locks one for its duration only
    // (docs/design/0038-lexical-scoping-plan.md, section 11). It aliases this context, so
    // that nothing else has to point back at it; copies of the context do not share it
    std::shared_ptr<RenderContext> m_anchor;
};

template<typename Key>
InternalValue& ScopeRef::operator[](Key&& name) // NOLINT(cppcoreguidelines-missing-std-forward): only read as a string_view (task 0600)
{
    // Hashed once, for the scope and for the lookup cache
    const std::string_view text(name);
    return ForName({ text, HashedName::Hash(text) });
}

inline InternalValue& ScopeRef::ForName(const HashedName& name)
{
    // With the hash the name has: the key's string is made only when the name is new
    // With the placement of a new name inline: a `set` of a new name is the common case here
    auto [p, isAdded] = m_map->try_emplace_placing_inline(name);
    if (isAdded)
    {
        const auto bucket = LookupCache::BucketOf(name.hash);
        *m_buckets |= uint32_t{ 1 } << bucket;
        m_context->ForgetBucket(bucket);
    }
    else
    {
        m_context->ForgetEntryBinding(p->second, name.hash);
    }
    return p->second;
}

inline void ScopeRef::Erase(const std::string& name)
{
    const auto p = m_map->find(name);
    if (p == m_map->end())
    {
        return;
    }
    // The map moves its last value into the gap (detail::StableMap): the lookups of that
    // name are forgotten as well
    m_context->ForgetName(HashedName::Hash(name));
    m_context->ForgetName(HashedName::Hash(m_map->values().back().first));
    m_map->erase(p);
}

inline void ScopeRef::Clear()
{
    if (!m_map->empty())
    {
        m_context->ForgetBuckets(std::exchange(*m_buckets, 0));
        m_map->clear();
    }
}

inline void ScopeRef::MoveTo(InternalValueMap& kept)
{
    m_context->ForgetBuckets(std::exchange(*m_buckets, 0));
    m_map->swap(kept);
    m_map->clear();
}

inline void ScopeRef::RestoreFrom(InternalValueMap& kept)
{
    JINJA2CPP_ASSERT(m_map->empty());
    if (kept.empty())
    {
        return;
    }
    m_map->swap(kept);
    // Names whose buckets the scope does not know, as RenderContext::EnterScope(map) has
    m_context->NewEpoch();
    *m_buckets = ~uint32_t{ 0 };
}

// Sets the autoescape modes (RenderContext::IsAutoescape) for a scope and restores the
// previous ones when it ends: `{% autoescape %}` and a template's top level
class AutoescapeGuard
{
public:
    AutoescapeGuard(RenderContext& context, bool autoescape)
        : AutoescapeGuard(context, autoescape, autoescape)
    {
    }
    // The runtime and the output modes apart, for a parent template, which keeps its child's runtime mode
    AutoescapeGuard(RenderContext& context, bool autoescape, bool outputAutoescape)
        : AutoescapeGuard(context, autoescape, outputAutoescape, false)
    {
    }
    // `{% autoescape %}`, whose value is not constant when isVolatile: the code inside keeps
    // the static mode and is volatile; a constant one inside volatile code keeps it volatile
    static AutoescapeGuard Statement(RenderContext& context, bool autoescape, bool isVolatile)
    {
        if (isVolatile || context.IsVolatileAutoescape())
        {
            return { context, autoescape, isVolatile ? context.IsStaticAutoescape() : autoescape, true };
        }
        return { context, autoescape, autoescape, false };
    }
    ~AutoescapeGuard() { m_context.m_autoescapeModes = m_prev; }
    AutoescapeGuard(const AutoescapeGuard&) = delete;
    AutoescapeGuard& operator=(const AutoescapeGuard&) = delete;

private:
    AutoescapeGuard(RenderContext& context, bool autoescape, bool staticAutoescape, bool isVolatile)
        : m_context(context)
        , m_prev(std::exchange(context.m_autoescapeModes, { autoescape, isVolatile ? autoescape : staticAutoescape, staticAutoescape, isVolatile }))
    {
    }

    RenderContext& m_context;
    AutoescapeModes m_prev;
};

// Sets the output autoescape mode only, for the body of a macro, a block or a recursive
// loop: the static mode it is written under, and whether it is volatile, when its output
// follows the runtime mode in force (RenderContext::IsVolatileAutoescape)
class OutputAutoescapeGuard
{
public:
    OutputAutoescapeGuard(RenderContext& context, bool autoescape, bool isVolatile = false)
        : m_context(context)
        , m_prev(context.m_autoescapeModes)
    {
        context.m_autoescapeModes.output = isVolatile ? m_prev.runtime : autoescape;
        context.m_autoescapeModes.isStatic = autoescape;
        context.m_autoescapeModes.isVolatile = isVolatile;
    }
    ~OutputAutoescapeGuard() { m_context.m_autoescapeModes = m_prev; }
    OutputAutoescapeGuard(const OutputAutoescapeGuard&) = delete;
    OutputAutoescapeGuard& operator=(const OutputAutoescapeGuard&) = delete;

private:
    RenderContext& m_context;
    AutoescapeModes m_prev;
};

// Runs another template's code (an include, a parent, a block or macro defined elsewhere):
// resolves handles through that template's tree until the scope ends. Most calls stay in
// their own template, and those leave the context untouched
class ArenaSwitch
{
public:
    ArenaSwitch(RenderContext& context, const ArenaView& nodes)
        : m_context(context)
        , m_prev(context.Nodes())
        , m_switched(m_prev != nodes)
    {
        if (m_switched)
        {
            context.SetNodes(nodes);
        }
    }
    ~ArenaSwitch()
    {
        if (m_switched)
        {
            m_context.SetNodes(m_prev);
        }
    }
    ArenaSwitch(const ArenaSwitch&) = delete;
    ArenaSwitch& operator=(const ArenaSwitch&) = delete;

private:
    RenderContext& m_context;
    ArenaView m_prev;
    bool m_switched;
};

// ArenaSwitch for code that may outlive the render that owns its tree: a macro, loop recursion or block of a
// nested render's template, run on the context of another render (the outer one's, a module's) after the nested one
// has ended. `owner`, the closure's own keep-alive, outlives the switch and keeps `nodes` alive: a value the code
// makes that names the tree (RenderContext::TreeOwner) takes it, and holds it however the closure goes. Null, or
// holding nothing, for a closure that has none: then it is ArenaSwitch (docs/tasks/0521)
class OwnedArenaSwitch
{
public:
    OwnedArenaSwitch(RenderContext& context, const ArenaView& nodes, const std::shared_ptr<const void>* owner)
        : m_switch(context, nodes)
        , m_context(context)
        , m_owner(owner && *owner ? owner : nullptr)
    {
        if (m_owner)
        {
            std::tie(m_prevNodes, m_prevOwner) = context.SetNodesOwner(nodes, m_owner);
        }
    }
    ~OwnedArenaSwitch()
    {
        if (m_owner)
        {
            // Switches nest: whatever the code in between set, is restored by now
            JINJA2CPP_ASSERT_NOEXCEPT(m_context.NodesOwner() == m_owner);
            m_context.SetNodesOwner(m_prevNodes, m_prevOwner);
        }
    }
    OwnedArenaSwitch(const OwnedArenaSwitch&) = delete;
    OwnedArenaSwitch& operator=(const OwnedArenaSwitch&) = delete;

private:
    // First: restored after the owner, which names the tree it switched to
    ArenaSwitch m_switch;
    RenderContext& m_context;
    const std::shared_ptr<const void>* m_owner;
    ArenaView m_prevNodes;
    const std::shared_ptr<const void>* m_prevOwner = nullptr;
};

// What a closure keeps of the frames it was defined in once they end before it is called: a
// macro defined in a macro call or a loop and stored past it, a macro or `self` of an included
// template (docs/tasks/0326, 0323, 0373). In Jinja2 such a function closes over the variables
// of the functions around it, which keep their last values, and reads them live while those
// run. Here each scope a closure sees has this record, shared by the closures defined there
// (RenderContext::CaptureOfScope): while the scope is there, a call reads it live; when its
// frame ends, the defining context copies the names the frame held (RenderContext::
// CaptureClosures), and the record leads on to the frame below, live or ended in turn
// (ClosureSite::Resolve). The site holds the record weakly and the closures strongly
// (Callable::SetKeepAlive); the record holds the copy weakly: the render owns the copy
// (CycleCollector::KeepUntilEnd), so a namespace that stores the closure and is among the
// names copied forms no cycle
struct ClosureCapture
{
    // The copy, once a frame that keeps its names has ended; for a frame whose names read as
    // undefined once ended (a loop's, FrameEnd::Soft), those names bound to undefined values, or
    // empty when it bound none of the names its closures read; empty before, and once the render has ended
    std::weak_ptr<const InternalValueMap> names;
    // The frame below, the closures see once this one has ended; null when the copy has all
    std::shared_ptr<ClosureCapture> outer;
    // The context of the scope, its anchor
    std::weak_ptr<RenderContext> home;
    // The scope is `depth - 1` of `home`, with that serial (ScopeStack::Stamp)
    uint32_t depth = 0;
    uint32_t serial = 0;
    // Its frame has ended (CaptureClosures)
    bool ended = false;
    // The closures that see the scope read every name there (an include with context, `self`):
    // the copy keeps them all, else only `reads`
    bool readsAll = false;
    // The scope is the top level of a template that another one of its chain extended, whose copy holds that template's
    // names over those of the context, `outer` (RenderContext::CaptureChain)
    bool isOfChild = false;
    // The frame is a block call's, below which the closures see the context, with the names of every template of the
    // chain, not those of the template the block ran in (docs/tasks/0672)
    bool isOfBlock = false;
    // What its copy stands for (EnterCapturedScope)
    CapturedFrame kind = CapturedFrame::Locals;
    // The hashes of the names the closures that see the scope read, sorted, unique: the closures
    // of the scope, and those of the frames above it that ended (docs/tasks/0375)
    // Inline: most closures read a few names, and a capture that never escapes allocates nothing more
    SmallVector<std::size_t, 8> reads;
    // The `self` of the template whose top level is the frame, once it has ended with closures that something outside
    // holds (TemplateRenderer::KeepEndedSelf): a block in one of its macros renders from its blocks (docs/tasks/0552).
    // Its blocks keep no capture, so it does not keep this one
    InternalValue endedSelf;
    // The `self` that a call of a block of a `self` kept here renders with, made on the first call (SelfBlockCall,
    // docs/tasks/0639): one per kept site, not one per call. Its blocks keep no capture either, as the call's `self`
    // keeps this one while it runs
    InternalValue frameSelf;
    // A scoped block call's (CapturedFrame::Derived), when its closures read every name: the blocks of its template.
    // Jinja2's derived context has them, and a block in a macro kept past the call renders with that context
    // (BlockStatement::Render, docs/tasks/0675). Holds no value, so no cycle
    std::shared_ptr<SelfBlocks> blocks;
    // The hashes, sorted, of the names in the copy that are aliases (RenderContext::BindChainAliases), which are in no
    // context: an include or a block in one of the closures passes over them. Null when it has none
    std::shared_ptr<const std::vector<std::size_t>> aliases;

    // Adds the names of `hashes`, sorted and unique; NameResolver::AllNames among them reads all
    void AddReads(Span<const std::size_t> hashes);
    void AddReads(const ClosureCapture& other)
    {
        if (other.readsAll)
        {
            readsAll = true;
            return;
        }
        AddReads(Span<const std::size_t>(other.reads.data(), other.reads.size()));
    }
    // Whether the copy keeps the name of hash `hash`
    [[nodiscard]] bool Reads(std::size_t hash) const { return readsAll || std::binary_search(reads.begin(), reads.end(), hash); }
};

// Where a call of a closure runs its body (ClosureSite::Resolve)
struct ClosureHome
{
    // The lookup cache epoch the body runs under
    enum class Epoch : uint8_t
    {
        // The home context's: every call sees the same scopes there (a closure defined at
        // its template's top level), or what the caller sees (a macro of an ended module)
        Home,
        // The closure's own, shared by its calls, which all link to the same scope
        Closure,
        // A new one: the call sees scopes the other calls may not
        Fresh
    };

    RenderContext* context = nullptr;
    // Keeps a home other than the caller alive for the call; never stored past it
    std::shared_ptr<RenderContext> lock;
    // The body sees the scopes of `context` below this index (ScopeView::linkBelow), all of
    // them for ScopeView::NoLink
    size_t link = ScopeView::NoLink;
    Epoch epoch = Epoch::Home;
    // The scopes below `link` are a context to the body: the closure is of a block that has ended (ClosureCapture::isOfBlock)
    bool isContextBelow = false;
    // Whether the body sees what the closure kept of the frames it was defined in, which have
    // ended (ClosureCapture, read through the site: ClosureSite::Kept). A marker rather than the
    // copies, so that the calls that have none, nearly all, do not make or release references
    enum class Kept : uint8_t
    {
        None,
        // The copies of the ended frames, down to the first one still there
        Frames
    };
    Kept kept = Kept::None;
};

// Where a closure (a macro, a call block's caller, a recursive loop's loop(), super()) was
// defined: its body resolves the names it does not bind there, live, as in Jinja2, not
// through whoever calls it (docs/design/0038-lexical-scoping-plan.md, sections 4.2, 10, 11).
// It holds the defining context weakly, through the context's anchor, with the scopes the
// closure saw there. Opaque, so that the representation can change (0117 P4)
class ClosureSite
{
public:
    ClosureSite() = default;
    // The site of a closure defined now in `context`, which sees the scopes `context` sees
    explicit ClosureSite(RenderContext& context)
        : ClosureSite(context, context.GetScopesCount())
    {
    }
    // The site of a closure defined in `context` that sees its first `depth` scopes (a
    // template's top level, for `self`). Defined with TemplateFrame in statements.cpp
    ClosureSite(RenderContext& context, size_t depth);
    // Belongs to the template of `frame`, whatever its home runs now
    void SetEvalContextOf(const TemplateFrame& frame)
    {
        m_evalContextId = frame.evalContextId;
        m_evalContextSetting = frame.evalContextSetting;
    }

    // Where a call made from `caller` runs:
    // 1. the home is the caller when it is the defining context (no lock), else the defining
    //    context, locked for the call;
    // 2. alive, with the scope the closure was defined in still there: the body links to it;
    // 3. alive, but that scope has ended (a closure kept past its loop or macro call), or
    //    ended (the include, `with` or block defining it is over): the body runs on the
    //    context of the first scope still there below the ended frames, linked to it, seeing
    //    what the closure kept of each ended frame (ClosureCapture, docs/tasks/0326, 0323,
    //    0373): the names of a macro call, a block or an included template; those of a loop
    //    or a `with` read as undefined (Jinja2 prints its `missing` sentinel there). With
    //    none there, it runs on the caller with every scope hidden, seeing what it kept, the
    //    params, globals and built-ins. An imported module's context lives as long as the
    //    render (docs/tasks/0167). One that ended with the host's call that made it
    //    (docs/tasks/0301) fails with TemplateExpired
    [[nodiscard]] JINJA2CPP_HOT_INLINE ClosureHome Resolve(RenderContext& caller) const
    {
        ClosureHome home;
        if (IsDefinedIn(caller))
        {
            home.context = &caller;
        }
        else
        {
            home.lock = m_home.lock();
            home.context = home.lock.get();
            if (!home.context)
            {
                if (m_endsWithCall)
                {
                    ThrowEndedWithCall(caller);
                }
                if (!m_capture.expired())
                {
                    return ResolveKept(caller);
                }
                return Ended(caller);
            }
        }
        home.link = m_depth;
        if ((m_state & TopLevel) != 0)
        {
            // Called inside another body on the home: the link hides that body's scopes, whose
            // names the home's epoch may have cached
            if (home.context->GetScopesCount() != m_depth)
            {
                home.epoch = ClosureHome::Epoch::Closure;
            }
            return home;
        }
        auto& context = *home.context;
        if (context.HasScopeBelow(m_depth, m_serial))
        {
            home.epoch = ClosureHome::Epoch::Closure;
            return home;
        }
        if (!m_capture.expired())
        {
            return ResolveKept(caller);
        }
        home.link = context.HasScopeBelow(m_rootDepth, m_rootSerial) ? m_rootDepth : context.m_parentDepth;
        home.epoch = ClosureHome::Epoch::Fresh;
        return home;
    }
    // Whether a call made after the frames the closure is defined in have ended should see
    // what they held (ClosureCapture): the closure is defined in a frame inside its template's
    // top level, or in a context that ends before the render (RenderContext::SetEndsBeforeRender)
    [[nodiscard]] bool OutlivesItsFrames(const RenderContext& context) const { return (m_state & TopLevel) == 0 || context.m_endsBeforeRender; }
    // The capture CaptureOnEnd gave the closure, while a copy of the closure keeps it
    [[nodiscard]] std::shared_ptr<ClosureCapture> Capture() const { return m_capture.lock(); }
    // Whether the capture CaptureOnEnd gave the closure has gone: no callable keeps it any more
    [[nodiscard]] bool CaptureExpired() const
    {
        // A site never given one shares no control block with an empty reference
        return m_capture.expired() && (m_capture.owner_before(std::weak_ptr<ClosureCapture>()) || std::weak_ptr<ClosureCapture>().owner_before(m_capture));
    }
    // Makes the closure, whose capture has gone (CaptureExpired), read its frames through `capture`, which ended with
    // its own and has the same copy, frame below and kind (RenderContext::CaptureClosures, docs/tasks/0677). The
    // copies of the site share it, as they would the capture
    void AdoptCapture(const std::shared_ptr<ClosureCapture>& capture) const { m_capture = capture; }
    // Resolve for a call made once the closure's scope has ended, when it has a capture: the
    // first scope of its frames still there, and what it kept of the ended ones. Defined in
    // statements.cpp
    [[nodiscard]] ClosureHome ResolveKept(RenderContext& caller) const;
    // The context of the scope of `capture` while it has it (ClosureCapture::home), else null
    [[nodiscard]] static std::shared_ptr<RenderContext> LiveHome(const ClosureCapture& capture);
    // What a call `home` resolved to sees of the closure's ended frames (ClosureHome::kept)
    [[nodiscard]] ClosureKept Kept(const ClosureHome& home) const;
    // The copies of the ended frames from `capture`'s on, down to the first one still there
    [[nodiscard]] static ClosureKept KeptOf(std::shared_ptr<ClosureCapture> capture);
    // Makes the closure keep what it sees of its frames when they end (ClosureCapture). For a
    // site OutlivesItsFrames, made in `context` just now. The site holds the capture weakly:
    // the callable made of it keeps the result (Callable::SetKeepAlive), so that the copy of
    // the frames can hold the closure without holding itself (MacroStatement::WeakenCapture).
    // The closure reads the names of `reads` (ClosureCapture::reads), every name for `readsAll`.
    // Throws std::bad_alloc
    [[nodiscard]] std::shared_ptr<ClosureCapture> CaptureOnEnd(RenderContext& context, Span<const std::size_t> reads, bool readsAll);
    // CaptureOnEnd with a capture of its own that `owner` ends: the `self` of a scoped block called at its template's
    // top level, whose derived context is a snapshot of the top level when the call ends, while the other closures
    // there see it live (RenderContext::TopLevelBlockSelf, docs/tasks/0626). Reads every name. Defined in
    // statements.cpp. Throws std::bad_alloc
    [[nodiscard]] std::shared_ptr<ClosureCapture> CaptureOwnedBy(RenderContext& owner);
    // Whether the closure runs in `context`, a module's that ends with the host's call that made it
    // (RenderContext::SetEndsWithCall): a value that outlives that call and reaches the closure keeps the module
    // (docs/tasks/0312), and so does one defined on a context made on the module's (docs/tasks/0586). Defined in
    // statements.cpp
    [[nodiscard]] bool RunsInEndingModule(const RenderContext& context) const;

private:
    friend class HomeCall;
    friend class RenderContext;

    // Whether the closure was defined in `caller`: the weak and the strong reference share a
    // control block when they name one anchor
    [[nodiscard]] bool IsDefinedIn(const RenderContext& caller) const { return caller.m_anchor && HasOwner(caller.m_anchor); }
    // Whether `context` runs under the EvalContext of the closure's template now
    [[nodiscard]] bool SharesEvalContextOf(const RenderContext& context) const { return m_evalContextId == context.m_evalContext.id; }
    // IsDefinedIn for a site defined somewhere, whose reference is not empty
    [[nodiscard]] bool HasOwner(const std::shared_ptr<RenderContext>& anchor) const { return !m_home.owner_before(anchor) && !anchor.owner_before(m_home); }
    // The home was a module that ended with the host's call that made it: its names are gone,
    // and a body that saw none of them would print them as undefined. Without a name, which
    // the module call that reports it adds (TemplateModuleState::Call)
    JINJA2CPP_NOINLINE_INLINE static void ThrowEndedWithCall(RenderContext& caller)
    {
        caller.GetRendererCallback()->ThrowRuntimeError(ErrorCode::TemplateExpired, {});
    }
    [[nodiscard]] static ClosureHome Ended(RenderContext& caller)
    {
        ClosureHome home;
        home.context = &caller;
        home.link = 0;
        home.epoch = ClosureHome::Epoch::Fresh;
        return home;
    }
    // The epoch of the closure's own cached lookups in `home`, its defining context, whose
    // epoch is `homeEpoch` at the call: a new one once `home` has forgotten all of its own
    // (RenderContext::NewEpoch, which never gives an epoch twice) since the last call. A
    // call inside another closure's call on `home` sees that closure's epoch, so it takes a
    // new one too, which costs lookups, never a wrong slot. A home without a lookup cache
    // keeps its own epoch, which nothing reads
    uint64_t EpochIn(const RenderContext& home, uint64_t homeEpoch) const
    {
        if (m_homeEpoch != homeEpoch)
        {
            m_epoch = home.m_lookupCache ? home.m_lookupCache->NewEpoch() : homeEpoch;
            m_homeEpoch = homeEpoch;
        }
        return m_epoch;
    }

    std::weak_ptr<RenderContext> m_home;
    // The scopes the closure saw, and the serial of the innermost of them
    uint32_t m_depth = 0;
    uint32_t m_serial = 0;
    // The scopes its template's top level saw (TemplateFrame::baseDepth)
    uint32_t m_rootDepth = 0;
    uint32_t m_rootSerial = 0;
    // Its own lookup cache epoch, taken at the first call, and the home context's epoch then:
    // none before the first call
    mutable uint64_t m_epoch = 0;
    mutable uint64_t m_homeEpoch = std::numeric_limits<uint64_t>::max();
    enum State : uint8_t
    {
        // Defined at its template's top level, whose scope lives as long as the context:
        // every call links there, under the context's own epoch
        TopLevel = 1,
        // A call of the closure is running: a call made inside it (recursion) links to the
        // same scope, but must not find what the outer call cached in its own scope
        Active = 2
    };
    mutable uint8_t m_state = 0;
    // Defined in a module that ends with the host's call that made it (RenderContext::SetEndsWithCall)
    bool m_endsWithCall = false;
    // The EvalContext of the context it was defined in, which its body runs under wherever it is called from: an
    // EvalContextRef, in the padding
    bool m_evalContextSetting = false;
    std::uint32_t m_evalContextId = 0;
    // Set by CaptureOnEnd, shared by the copies of the site; kept by the callables (CaptureOnEnd). Mutable: a site
    // whose capture has gone takes another of the same frame (AdoptCapture)
    mutable std::weak_ptr<ClosureCapture> m_capture;
};

inline std::optional<bool> RenderContext::OpenAutoescape(std::uint32_t id) const
{
    if (id == m_evalContext.id)
    {
        return IsAutoescape();
    }
    // `{% autoescape %}` around the call that waits may be set on any context of its template: the closure's home does
    // not have it when that is another one
    for (const auto* waiting = m_waiting; waiting; waiting = waiting->outer)
    {
        if (waiting->id == id)
        {
            return waiting->runtime;
        }
    }
    return std::nullopt;
}

inline bool RenderContext::AutoescapeOf(const ClosureSite& site) const
{
    const auto id = site.m_evalContextId;
    if (const auto open = OpenAutoescape(id))
    {
        return *open;
    }
    // Its template has ended, or is a module: no `{% autoescape %}` of it is open. An outer render's, which this one
    // shares its globals with, may have one
    const auto home = site.m_home.lock();
    return home && home->m_evalContext.id == id ? home->IsAutoescape() : site.m_evalContextSetting;
}

// `context` runs an expression of `place` in this scope
class EvalContextScope
{
public:
    EvalContextScope(RenderContext& context, const EvalContextPlace& place)
        : m_context(context)
        , m_prev(context.PlaceHere())
        , m_prevWaiting(context.m_waiting)
    {
        const auto& modes = place.modes;
        const bool runtime = context.OpenAutoescape(place.evalContext.id).value_or(modes.runtime);
        if (place.evalContext.id != context.m_evalContext.id)
        {
            context.CalledFrom(context, m_waiting);
            context.m_evalContext = place.evalContext;
        }
        // In volatile code Jinja2 asks the runtime setting for the output too
        context.m_autoescapeModes = { runtime, modes.isVolatile ? runtime : modes.output, modes.isStatic, modes.isVolatile };
    }
    EvalContextScope(const EvalContextScope&) = delete;
    EvalContextScope(EvalContextScope&&) = delete;
    EvalContextScope& operator=(const EvalContextScope&) = delete;
    EvalContextScope& operator=(EvalContextScope&&) = delete;
    ~EvalContextScope()
    {
        m_context.m_evalContext = m_prev.evalContext;
        m_context.m_autoescapeModes = m_prev.modes;
        m_context.m_waiting = m_prevWaiting;
    }

private:
    RenderContext& m_context;
    EvalContextPlace m_prev;
    const WaitingEvalContext* m_prevWaiting;
    WaitingEvalContext m_waiting;
};

inline void RenderContext::EnterEvalContextOf(const ClosureSite& site, const RenderContext& caller, WaitingEvalContext& waiting)
{
    EnterEvalContextOf(site, caller, waiting, caller.AutoescapeOf(site));
}

inline void RenderContext::EnterEvalContextOf(const ClosureSite& site, const RenderContext& caller, WaitingEvalContext& waiting, bool runtime)
{
    if (site.m_evalContextId == caller.m_evalContext.id)
    {
        m_waiting = caller.m_waiting;
    }
    else
    {
        CalledFrom(caller, waiting);
    }
    m_evalContext = { site.m_evalContextId, site.m_evalContextSetting };
    m_autoescapeModes.runtime = runtime;
}

// What a HomeCall that switches the home saves; at namespace scope, as Clang does not take
// member initialisers in a nested class that std::optional constructs
struct HomeCallSaved
{
    // Keeps a home other than the caller alive for the call
    std::shared_ptr<RenderContext> lock;
    // The home's own scopes when the call started
    size_t scopes = 0;
    uint64_t epoch = 0;
    // The epoch installed for the body: another one at the end means the home forgot its
    // cached lookups during the call
    uint64_t bodyEpoch = 0;
    TemplateFrame* templateFrame = nullptr;
    // The frame the body runs in when its template is not its caller's (HomeCall::Enter)
    std::optional<TemplateFrame> callFrame;
    LoopControl loopControl = LoopControl::None;
    AutoescapeModes autoescape;
    EvalContextRef evalContext;
    const WaitingEvalContext* waiting = nullptr;
    // The caller's, while the body runs under another one (RenderContext::EnterEvalContextOf)
    WaitingEvalContext callerWaits;
};

// For a call of a closure that sees the copy of an ended template's names (HomeCall::EnterCaptured), before the scope
// of that copy: a frame of that template's blocks in `saved.callFrame`, made the frame of `context`, when `capture` or
// a frame below it kept its `self` (ClosureCapture::endedSelf), so that a block in the closure's body renders from them
// as in its template (docs/tasks/0552). Its top level is a scope of its own, of the copy of the template's top-level
// names only, linked below `link`: an unscoped block sees those, not the names of the frames around the closure
// (docs/tasks/0560). Defined in statements.cpp. Throws std::bad_alloc
void EnterEndedTemplateFrame(RenderContext& context, std::shared_ptr<ClosureCapture> capture, HomeCallSaved& saved, size_t link);
// Whether the result of `callable`, a statement callable called from `context`, is Markup: under the caller's runtime
// autoescape for a macro, as Jinja2 passes it the caller's EvalContext, under that of the context it belongs to for a
// block's reference, `self.b` or super(), as BlockReference.__call__ asks its own (docs/tasks/0717)
[[nodiscard]] bool BlockResultIsMarkup(const Callable& callable, const RenderContext& context);
[[nodiscard]] inline bool ResultIsMarkup(const Callable& callable, const RenderContext& context)
{
    return callable.IsBlockReference() ? BlockResultIsMarkup(callable, context) : context.IsAutoescape();
}
// `name` or `super` of a block's reference, `self.b` or super() (Jinja2's BlockReference); empty for the `super` of the
// last block of its chain, and for any other callable (docs/tasks/0704). Defined in statements.cpp
InternalValue BlockReferenceAttribute(const Callable& callable, std::string_view field);

// Runs a closure's body on its home context (ClosureSite::Resolve) for the duration of one
// call: switches the lookup cache epoch, the loop control, the template frame and the
// autoescape mode, and restores them on any exit, with the scopes and views the body pushed
// there, so that a body left by an exception leaves a home other than the caller as it found
// it. The body's
// code pushes its scope, linked with Link(); its unit frame (UnitCall) and tree
// (ArenaSwitch) are restored by their own guards. The common call, of a closure defined at
// its template's top level made from the context that defined it, switches nothing and
// stays inline (docs/design/0038-lexical-scoping-plan.md, section 6)
class HomeCall
{
public:
    // `isFresh`: under a new epoch whatever the site (a recursive loop's level)
    HomeCall(const ClosureSite& site, RenderContext& caller, bool isFresh = false)
        : m_site(site)
        , m_context(&caller)
        , m_link(site.m_depth)
        , m_state(site.m_state)
    {
        // A caller running a closure of an ended template on its own context is under that template's EvalContext: a
        // closure of its own the body calls goes back to the closure's (docs/tasks/0717)
        // No lock: the caller is alive. No epoch to switch: a call of a top-level closure made
        // at the top level links to the scopes the caller sees, unless it runs inside
        // another call of itself
        if (isFresh || m_state != ClosureSite::TopLevel || caller.GetScopesCount() != site.m_depth || !site.HasOwner(caller.m_anchor) || !site.SharesEvalContextOf(caller))
        {
            Enter(isFresh);
        }
        site.m_state = static_cast<uint8_t>(m_state | ClosureSite::Active);
#if JINJA2CPP_FULL_CONTRACT_CHECKS
        m_debugScopes = m_context->m_scopes.size();
        m_debugExceptions = std::uncaught_exceptions();
#endif
    }
    HomeCall(const HomeCall&) = delete;
    HomeCall(HomeCall&&) = delete;
    HomeCall& operator=(const HomeCall&) = delete;
    HomeCall& operator=(HomeCall&&) = delete;
    ~HomeCall() // NOLINT(bugprone-exception-escape): Leave frees memory only
    {
        m_site.m_state = m_state;
        // A body that ends normally has left its scope and dropped its views. On the caller,
        // one left by an exception leaves them there, as any statement does: the render is over
#if JINJA2CPP_FULL_CONTRACT_CHECKS
        JINJA2CPP_ASSERT_NOEXCEPT(m_saved || std::uncaught_exceptions() != m_debugExceptions || m_context->m_scopes.size() == m_debugScopes);
#endif
        if (m_saved)
        {
            Leave(*m_context, *m_saved);
        }
    }

    // Leaves a context as it was, on any exit: the scopes and views a body pushed, its loop
    // control, template frame, autoescape mode and epoch. For a host's call of a module's
    // macro, which runs on the module's context outside any render: a body left by an
    // exception leaves its scopes there, which nothing else would end (docs/tasks/0301)
    class Restore
    {
    public:
        explicit Restore(RenderContext& context)
            : m_context(context)
        {
            m_saved.scopes = context.m_scopes.size();
            m_saved.epoch = context.m_epoch;
            m_saved.bodyEpoch = context.m_epoch;
            m_saved.templateFrame = context.m_templateFrame;
            m_saved.loopControl = context.m_loopControl;
            m_saved.autoescape = context.m_autoescapeModes;
            m_saved.evalContext = context.m_evalContext;
            m_saved.waiting = context.m_waiting;
        }
        Restore(const Restore&) = delete;
        Restore(Restore&&) = delete;
        Restore& operator=(const Restore&) = delete;
        Restore& operator=(Restore&&) = delete;
        ~Restore() { Leave(m_context, m_saved); } // NOLINT(bugprone-exception-escape): Leave frees memory only

    private:
        RenderContext& m_context;
        HomeCallSaved m_saved;
    };

    // What Restore records, applied on demand: a call that stops (docs/tasks/0479) leaves the scopes and views its
    // body pushed and its loop control, which the render goes on from. The template frame and the autoescape modes
    // the body changed are put back by the guards the exception unwinds (TemplateFrameGuard, AutoescapeGuard), and
    // the epoch by Undo itself. Records two words, which every call pays for, and never applies them unless Undo
    // is called
    class Snapshot
    {
    public:
        explicit Snapshot(RenderContext& context)
            : m_context(context)
            , m_scopes(context.m_scopes.size())
            , m_loopControl(context.m_loopControl)
        {
        }
        Snapshot(const Snapshot&) = delete;
        Snapshot(Snapshot&&) = delete;
        Snapshot& operator=(const Snapshot&) = delete;
        Snapshot& operator=(Snapshot&&) = delete;
        ~Snapshot() = default;

        void Undo()
        {
            HomeCallSaved saved;
            saved.scopes = m_scopes;
            // A new epoch forgets the cached lookups of the scopes the body had
            saved.epoch = m_context.m_epoch;
            saved.bodyEpoch = m_context.m_epoch;
            saved.templateFrame = m_context.m_templateFrame;
            saved.loopControl = m_loopControl;
            saved.autoescape = m_context.m_autoescapeModes;
            saved.evalContext = m_context.m_evalContext;
            saved.waiting = m_context.m_waiting;
            Leave(m_context, saved);
            m_context.NewEpoch();
        }

    private:
        RenderContext& m_context;
        size_t m_scopes;
        LoopControl m_loopControl;
    };

    // Where the body runs
    [[nodiscard]] RenderContext& Context() const { return *m_context; }
    // The link of the body's scope, pushed on Context() (RenderContext::PushFrameView):
    // ScopeView::NoLink, or a link that may hide no scope (HidesScopes)
    [[nodiscard]] size_t Link() const { return m_link; }
    // Whether the link hides scopes of Context(), whose scope count is `count` before the
    // body's scope is pushed
    [[nodiscard]] bool HidesScopes(size_t count) const { return m_link < count; }

    // Runs `body(home, link, args...)` as a HomeCall would. The calls that switch nothing (the
    // common one, of a closure defined at its template's top level made at the top level of
    // the context that defined it) only mark the site as running, inline; the others take a
    // HomeCall out of line. The body and the arguments are passed by reference, so that the
    // direct calls make nothing in memory
    // `readsSlotsOnly`: the body makes no cached lookup by name (MacroStatement::ReadsSlotsOnly)
    template<typename Body, typename... Args>
    static void Run(const ClosureSite& site, RenderContext& caller, bool readsSlotsOnly, const Body& body, Args&... args)
    {
        if (site.m_state == ClosureSite::TopLevel && site.HasOwner(caller.m_anchor) && site.SharesEvalContextOf(caller))
        {
            // Made at the top level, or by a body nothing of which can be a stale cached lookup
            if (readsSlotsOnly || caller.GetScopesCount() == site.m_depth)
            {
                const Direct direct(site, caller, ClosureSite::TopLevel);
                const NoCachedLookups noLookups(caller, readsSlotsOnly);
                body(caller, static_cast<size_t>(site.m_depth), args...);
                return;
            }
            // Made inside another body on the caller: the link hides that body's scopes, so
            // the call takes the closure's own epoch (ClosureSite::Resolve), and switches
            // nothing else
            const Direct direct(site, caller, ClosureSite::TopLevel);
            const ClosureEpoch epoch(site, caller);
            body(caller, static_cast<size_t>(site.m_depth), args...);
            return;
        }
        RunSwitched(site, caller, body, args...);
    }

private:
    // The site of a call that switches nothing, marked as running (ClosureSite::Active) for
    // its duration
    class Direct
    {
    public:
        // `state`: the site's, known to the caller
        Direct(const ClosureSite& site, [[maybe_unused]] const RenderContext& caller, uint8_t state)
            : m_site(site)
            , m_state(state)
#if JINJA2CPP_FULL_CONTRACT_CHECKS
            , m_caller(caller)
            , m_scopes(caller.m_scopes.size())
            , m_exceptions(std::uncaught_exceptions())
#endif
        {
            site.m_state = static_cast<uint8_t>(m_state | ClosureSite::Active);
        }
        Direct(const Direct&) = delete;
        Direct(Direct&&) = delete;
        Direct& operator=(const Direct&) = delete;
        Direct& operator=(Direct&&) = delete;
        ~Direct()
        {
            // A body that ends normally has left its scope and dropped its views
#if JINJA2CPP_FULL_CONTRACT_CHECKS
            JINJA2CPP_ASSERT_NOEXCEPT(std::uncaught_exceptions() != m_exceptions || m_caller.m_scopes.size() == m_scopes);
#endif
            m_site.m_state = m_state;
        }

    private:
        const ClosureSite& m_site;
        uint8_t m_state;
#if JINJA2CPP_FULL_CONTRACT_CHECKS
        const RenderContext& m_caller;
        size_t m_scopes;
        int m_exceptions;
#endif
    };

    // At FULL contract checks: the lookup cache stays unused for the duration of a call (FindValueCached)
    class NoCachedLookups
    {
    public:
        NoCachedLookups([[maybe_unused]] RenderContext& context, [[maybe_unused]] bool isOn)
#if JINJA2CPP_FULL_CONTRACT_CHECKS
            : m_context(context)
            , m_isOn(isOn)
        {
            m_context.m_noCachedLookups += m_isOn ? 1 : 0;
        }
#else
        {
        }
#endif
        NoCachedLookups(const NoCachedLookups&) = delete;
        NoCachedLookups(NoCachedLookups&&) = delete;
        NoCachedLookups& operator=(const NoCachedLookups&) = delete;
        NoCachedLookups& operator=(NoCachedLookups&&) = delete;
#if JINJA2CPP_FULL_CONTRACT_CHECKS
        ~NoCachedLookups() { m_context.m_noCachedLookups -= m_isOn ? 1 : 0; }

    private:
        RenderContext& m_context;
        bool m_isOn;
#else
        ~NoCachedLookups() = default;
#endif
    };

    // The closure's own epoch on the caller, its home, for the duration of a call
    class ClosureEpoch
    {
    public:
        ClosureEpoch(const ClosureSite& site, RenderContext& home)
            : m_home(home)
            , m_epoch(home.m_epoch)
            , m_bodyEpoch(site.EpochIn(home, m_epoch))
        {
            home.m_epoch = m_bodyEpoch;
        }
        ClosureEpoch(const ClosureEpoch&) = delete;
        ClosureEpoch(ClosureEpoch&&) = delete;
        ClosureEpoch& operator=(const ClosureEpoch&) = delete;
        ClosureEpoch& operator=(ClosureEpoch&&) = delete;
        ~ClosureEpoch()
        {
            // Another epoch at the end: the home forgot its cached lookups during the call
            if (m_home.m_epoch != m_bodyEpoch)
            {
                m_home.NewEpoch();
            }
            else
            {
                m_home.m_epoch = m_epoch;
            }
        }

    private:
        RenderContext& m_home;
        uint64_t m_epoch;
        uint64_t m_bodyEpoch;
    };

    template<typename Body, typename... Args>
    JINJA2CPP_NOINLINE_INLINE static void RunSwitched(const ClosureSite& site, RenderContext& caller, const Body& body, Args&... args)
    {
        const HomeCall homeCall(site, caller);
        body(homeCall.Context(), homeCall.Link(), args...);
    }

    JINJA2CPP_NOINLINE_INLINE void Enter(bool isFresh)
    {
        const auto* caller = m_context;
        auto home = m_site.Resolve(*m_context);
        if (isFresh || (m_state & ClosureSite::Active) != 0)
        {
            home.epoch = ClosureHome::Epoch::Fresh;
        }
        auto& context = *home.context;
        m_link = home.link;
        if (&context == m_context && home.epoch == ClosureHome::Epoch::Home && m_site.SharesEvalContextOf(context))
        {
            return;
        }
        m_context = &context;
        auto& saved = m_saved.emplace();
        saved.lock = std::move(home.lock);
        saved.scopes = context.m_scopes.size();
        saved.epoch = context.m_epoch;
        saved.templateFrame = context.m_templateFrame;
        // A body of another template than its caller's (an imported macro) runs in a frame of
        // its template entered from the caller's, so that `self` the caller passes still finds
        // the caller's template (MakeTemplateSelf). One per call: the caller's frames may lead
        // back to the template's own
        auto* own = OwnFrame(context.m_templateFrame, home.link);
        if (own && own != caller->m_templateFrame)
        {
            auto& frame = saved.callFrame.emplace(*own);
            frame.outer = caller->m_templateFrame;
            own = &frame;
        }
        context.m_templateFrame = own;
        saved.loopControl = context.TakeLoopControl();
        saved.autoescape = context.m_autoescapeModes;
        saved.evalContext = context.m_evalContext;
        saved.waiting = context.m_waiting;
        // As AutoescapeOf, without locking the home again: it is `context`, unless it has gone
        const auto open = caller->OpenAutoescape(m_site.m_evalContextId);
        const bool ownsContext = m_site.SharesEvalContextOf(context);
        const bool runtime = open ? *open : ownsContext ? context.IsAutoescape()
                                                        : m_site.m_evalContextSetting;
        context.EnterEvalContextOf(m_site, *caller, saved.callerWaits, runtime);
        if (context.m_lookupCache)
        {
            if (home.epoch == ClosureHome::Epoch::Closure)
            {
                context.m_epoch = m_site.EpochIn(context, saved.epoch);
            }
            else if (home.epoch == ClosureHome::Epoch::Fresh)
            {
                context.m_epoch = context.m_lookupCache->NewEpoch();
            }
        }
        saved.bodyEpoch = context.m_epoch;
        if (home.kept != ClosureHome::Kept::None)
        {
            // No destructor runs when the constructor throws: the context must not be left with pointers into this call
            try
            {
                EnterCaptured(context, home, saved);
            }
            catch (...)
            {
                Leave(context, saved);
                throw;
            }
        }
    }
    // The frame of the closure's template among `frame`, its home's, and those it was entered from. A closure of an ended
    // template runs in a frame of that one on its caller's context (EnterEndedTemplateFrame): a closure of the caller's
    // it calls back is not of that template, and one it made is, wherever that is called from (docs/tasks/0716). An
    // ended template may be entered more than once: the closure's is the one whose top level it sees. `frame` when there
    // is none: the template has ended, and EnterCaptured enters its frame
    [[nodiscard]] TemplateFrame* OwnFrame(TemplateFrame* frame, size_t link) const
    {
        for (auto* own = frame; own; own = own->outer)
        {
            if (own->evalContextId == m_site.m_evalContextId && (!own->isEnded || link >= own->baseDepth))
            {
                return own;
            }
        }
        return frame;
    }
    // The names a closure kept of its ended frames (ClosureHome::captured), in a scope of
    // their own on `context`, linked below `link`: the body's scope links to that scope,
    // which Leave removes
    JINJA2CPP_NOINLINE_INLINE void EnterCaptured(RenderContext& context, const ClosureHome& home, HomeCallSaved& saved)
    {
        auto kept = m_site.Kept(home);
        if (!kept.frames.empty())
        {
            const auto capture = m_site.Capture();
            EnterEndedTemplateFrame(context, capture, saved, home.link);
            context.EnterCapturedScope(kept, home, capture);
            m_link = context.GetScopesCount();
        }
    }
    JINJA2CPP_NOINLINE_INLINE static void Leave(RenderContext& context, const HomeCallSaved& saved) // NOLINT(bugprone-exception-escape): leaving scopes and dropping views free memory only
    {
        const size_t scopes = saved.scopes;
        // The scope of what a kept closure saw, if the call entered one (EnterCapturedScope)
        if (context.m_captures && !context.m_captures->kept.empty())
        {
            context.DropKeptAbove(context.m_parentDepth + scopes);
        }
        // Left by an exception: the scopes and views the body pushed are still there
        if (context.m_scopes.size() != scopes)
        {
            JINJA2CPP_ASSERT_NOEXCEPT(context.m_scopes.size() > scopes);
            auto views = context.m_views.size();
            while (views != 0 && context.m_views[views - 1].scopeIndex >= scopes)
            {
                --views;
            }
            context.TruncateViews(views);
            while (context.m_scopes.size() > scopes)
            {
                context.ExitScope();
            }
        }
        // The body's own `break` or `continue` never reaches the home's loops
        context.m_loopControl = saved.loopControl;
        context.m_templateFrame = saved.templateFrame;
        context.m_autoescapeModes = saved.autoescape;
        context.m_evalContext = saved.evalContext;
        context.m_waiting = saved.waiting;
        if (context.m_epoch != saved.bodyEpoch)
        {
            context.NewEpoch();
        }
        else
        {
            context.m_epoch = saved.epoch;
        }
    }

    const ClosureSite& m_site;
    RenderContext* m_context;
    size_t m_link;
    // The site's state before the call
    uint8_t m_state;
    // Set by a call that switched the home: Leave restores it
    std::optional<HomeCallSaved> m_saved;
#if JINJA2CPP_FULL_CONTRACT_CHECKS
    size_t m_debugScopes = 0;
    int m_debugExceptions = 0;
#endif
};
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_RENDER_CONTEXT_H
