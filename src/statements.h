#ifndef JINJA2CPP_SRC_STATEMENTS_H
#define JINJA2CPP_SRC_STATEMENTS_H

#include "expression_evaluator.h"
#include "hash_map.h"
#include "internal_value.h"
#include "node_arena.h"
#include "out_stream.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "template_slots.h"
#include "renderer.h"
#include "shared_value.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
class Statement : public IRendererBase
{
public:
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement& operator=(Statement&&) = delete;

protected:
    Statement() = default;
    // Only the arena moves a node, when it seals the tree into one buffer
    Statement(Statement&&) = default;
    ~Statement() = default;
};

template<typename CharT>
class TemplateImpl;

// A macro argument as the parser reads it
struct MacroParamInfo
{
    std::string paramName;
    NodeRef<Expression> defaultValue;
    // The default names an argument of the macro, so the missing arguments are bound as
    // undefined before any default is evaluated (BindMacroCall)
    bool defaultRefersToArgs = false;
};

using MacroParamsInfo = std::vector<MacroParamInfo>;

// A macro argument the tree keeps
struct MacroParam
{
    ArenaText name;
    std::size_t hash = 0;
    NodeRef<Expression> defaultValue;
    bool defaultRefersToArgs = false;
};

// A name `from ... import` takes, and the name it gets: `name as alias`
struct ImportName
{
    ArenaText name;
    std::size_t nameHash = 0;
    ArenaText alias;
    std::size_t aliasHash = 0;
};

// A name a statement assigns and the expression of its value: `with a = 1`
struct NamedExpr
{
    ArenaText name;
    std::size_t hash = 0;
    NodeRef<Expression> value;
};

// One node of the target of `for` and `set`: a name, a tuple of targets (`a, (b, c)`) or,
// for `set`, a namespace attribute (`ns.attr`)
struct TargetNode
{
    // The name, or the namespace of `ns.attr`; empty for a tuple
    ArenaText name;
    // Set on a namespace attribute target: the attribute of the namespace `name`
    ArenaText attr;
    std::size_t hash = 0;
    // A tuple's items
    std::uint32_t count = 0;
    // The nodes of this target, itself and its items' included
    std::uint32_t size = 1;
    // A namespace attribute target: the lookup cache entry of the name of its namespace, the
    // one every read of that name uses (ArenaSymbol::cacheSlot, docs/tasks/0628)
    std::uint32_t cacheSlot = 0;
    // A plain name's place among the distinct names of the whole target, from 1 (a loop's
    // slots start with `loop`)
    SlotIndex slot;
    bool isTuple = false;
    // A tuple with a namespace attribute among its items, whose namespaces `set` tests before it assigns any item
    // (CheckNamespaceTargets, docs/tasks/0658)
    bool checksNamespaces = false;

    [[nodiscard]] bool IsPlainName() const { return !isTuple && attr.empty(); }
};

// A target, flattened in pre-order: the root first, then each item with its own items
// right after it
using AssignTarget = ArenaSpan<TargetNode>;

namespace detail
{
inline void VisitTargetRefs(RefChecker& refs, AssignTarget target)
{
    refs(target, [](RefChecker& checker, const TargetNode& node) {
        checker(node.name);
        checker(node.attr);
    });
}
inline void VisitSlotNameRefs(RefChecker& refs, ArenaSpan<SlotName> names)
{
    refs(names, [](RefChecker& checker, const SlotName& name) { checker(name.name); });
}
} // namespace detail

class ForStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::ForStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_value);
        refs(m_ifExpr);
        refs(m_mainBody);
        refs(m_elseBody);
        detail::VisitTargetRefs(refs, m_target);
        detail::VisitSlotNameRefs(refs, m_slotNames);
        detail::VisitSlotNameRefs(refs, m_resetsAtEnd);
        detail::VisitSlotNameRefs(refs, m_elseResetsAtEnd);
    }

    ForStatement(AssignTarget target, NodeRef<Expression> expr, NodeRef<Expression> ifExpr, bool isRecursive)
        : m_target(target)
        , m_value(expr)
        , m_ifExpr(ifExpr)
        , m_isRecursive(isRecursive)
    {
    }

    void SetMainBody(NodeRef<IRendererBase> renderer)
    {
        m_mainBody = renderer;
    }

    void SetElseBody(NodeRef<IRendererBase> renderer)
    {
        m_elseBody = renderer;
    }

    // The filter may read `loop`, which there is the loop around this one, as in Jinja2
    void SetFilterReadsLoop(bool reads) { m_filterReadsLoop = reads; }
    // The body, the else branch and what is nested in them name `loop`, or the loop is recursive: only
    // then does Jinja2 make a `loop` that a template included from the body can see
    void SetBodyReadsLoop(bool reads) { m_bodyReadsLoop = reads; }
    // Whether the body has a node that may hand the context to host code (a call, a filter, an include, finalize, an
    // intercepted operator: NodeArena::Marks), which then finds `loop` though the body does not name it
    void SetBodyReachesContext(bool reaches) { m_bodyReachesContext = reaches; }
    [[nodiscard]] bool BodyReadsLoop() const { return m_bodyReadsLoop; }

    void Render(OutStream& os, RenderContext& values) override;

    // The loop(...) callable of a recursive loop at depth0 `level`, whose outermost level
    // runs at `site`
    // `treeOwner` keeps `nodes` alive in a module that frees replaced trees (RenderContext::TreeOwner)
    static Callable MakeLoopRecursion(ForStatement* statement,
                                      const ArenaView& nodes,
                                      int level,
                                      const ClosureSite& site,
                                      bool autoescape,
                                      bool isVolatile,
                                      std::shared_ptr<const void> treeOwner);

    [[nodiscard]] bool IsRecursive() const { return m_isRecursive; }
    [[nodiscard]] AssignTarget GetTarget() const { return m_target; }
    [[nodiscard]] bool HasFilter() const { return static_cast<bool>(m_ifExpr); }
    // Makes the list of the names the loop binds: `loop`, then its target names in order,
    // each once. Called once, before BindSlots
    ArenaSpan<SlotName> MakeBinderNames(NodeArena& nodes);
    // The names the body stores, which its closures kept past it read as undefined (NameResolver::NamesResetAtEnd)
    [[nodiscard]] ArenaSpan<SlotName> GetResetsAtEnd() const { return m_resetsAtEnd; }
    void SetResetsAtEnd(ArenaSpan<SlotName> names) { m_resetsAtEnd = names; }
    // The same for the `else` body
    void SetElseResetsAtEnd(ArenaSpan<SlotName> names) { m_elseResetsAtEnd = names; }
    // A recursive loop's body is a function in Jinja2, which resets nothing: the names the body stores when a closure
    // is defined there (NameResolver::NamesResetAtEnd), which its closures read as the last pass left them (docs/tasks/0537)
    // or, when that pass did not store one, as the frame below had it (docs/tasks/0551); and, for an unfiltered loop,
    // the hashes of the names the body reads (NameResolver::EndReads), what its levels keep of the frames around it
    // (docs/tasks/0539). Those take the place of the resets, which a recursive loop has none of: the reads first, without
    // a name, then the stores, so that the node stays as large. Defined in statements.cpp
    void SetRecursiveBody(NodeArena& nodes, ArenaSpan<SlotName> stores, Span<const std::size_t> reads, bool hasElse);
    [[nodiscard]] ArenaSpan<SlotName> GetBinderNames() const { return m_slotNames; }
    // Gives the names the loop binds slots of its unit's frame from `first`: `loop`, the
    // target names, then the target names again for the filter (docs/design/0117-name-slots-plan.md)
    void BindSlots(SlotIndex first, UnitId unit);
    [[nodiscard]] bool HasSlots() const { return !m_firstSlot.IsDynamic(); }
    [[nodiscard]] SlotIndex GetFirstSlot() const { return m_firstSlot; }
    // As FilterInFrame, from wherever the loop's body peeks at its next item (`loop.last`
    // read in the body or a macro it calls): the loop's frame and tree are found again
    bool FetchFiltered(ListAccessorEnumeratorPtr& items,
                       InternalValue& item,
                       RenderContext& values,
                       size_t depth,
                       FrameHandle handle,
                       const ArenaView& nodes,
                       const EvalContextPlace& place) const;

private:
    // `site`: where the outermost level of a recursive loop runs; null for that level
    void RenderLoop(const InternalValue& loopVal, OutStream& os, RenderContext& values, int level, const ClosureSite* site = nullptr);
    // A loop whose names live in a scope of their own: recursive loops, and loops in a
    // recursive one
    void RenderLoopInScopes(const InternalValue& loopVal, OutStream& os, RenderContext& values, int level, const ClosureSite* site);
    // A loop whose names live in slots of its unit's frame (0117 P1)
    void RenderLoopInSlots(const InternalValue& loopVal, OutStream& os, RenderContext& values);
    void RenderElse(OutStream& os, RenderContext& values);
    // `outerLoop`: what `loop` is in the filter
    ListAdapter CreateFilteredAdapter(const ListAdapter& loopItems, RenderContext& values, InternalValue outerLoop) const;
    // Moves `items` to the next item the filter keeps and stores it in `item`; false at the
    // end. Runs in the loop's own frame and tree, installed
    bool FilterInFrame(IListAccessorEnumerator& items, Span<Slot> frameSlots, InternalValue& item, RenderContext& values) const;

    AssignTarget m_target;
    NodeRef<Expression> m_value;
    NodeRef<Expression> m_ifExpr;
    bool m_isRecursive{};
    bool m_filterReadsLoop{};
    bool m_bodyReadsLoop{};
    // SetRecursiveBody's
    bool m_keepsLastPass{};
    NodeRef<IRendererBase> m_mainBody;
    NodeRef<IRendererBase> m_elseBody;
    // Unique for the process, unlike the address: a reused loop frame keeps the names this
    // loop put in its scope (docs/tasks/0133)
    uint64_t m_loopId = NewLoopId();
    // The slots of the names the loop binds, from m_firstSlot, and their names; Dynamic for
    // a loop that keeps its names in scopes
    SlotIndex m_firstSlot;
    UnitId m_unit;
    ArenaSpan<SlotName> m_slotNames;
    // A recursive loop's: the names its body reads, by hash only, then the names it stores (SetRecursiveBody); a
    // filtered one reads any name, as its filter's reads are not recorded
    ArenaSpan<SlotName> m_resetsAtEnd;
    ArenaSpan<SlotName> m_elseResetsAtEnd;
    // SetBodyReachesContext's; last, in what was the node's tail padding
    bool m_bodyReachesContext = true;

    static uint64_t NewLoopId();
};

class ElseBranchStatement; // NOLINT(cppcoreguidelines-virtual-class-destructor): forward declaration of a final class

class IfStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::IfStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
        refs(m_mainBody);
        refs(m_elseBranches);
    }

    explicit IfStatement(NodeRef<Expression> expr)
        : m_expr(expr)
    {
    }

    void SetMainBody(NodeRef<IRendererBase> renderer)
    {
        m_mainBody = renderer;
    }

    void SetElseBranches(ArenaSpan<NodeRef<ElseBranchStatement>> branches)
    {
        m_elseBranches = branches;
    }

    void Render(OutStream& os, RenderContext& values) override;
private:
    NodeRef<Expression> m_expr;
    NodeRef<IRendererBase> m_mainBody;
    ArenaSpan<NodeRef<ElseBranchStatement>> m_elseBranches;
};

class ElseBranchStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::ElseBranchStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
        refs(m_mainBody);
    }

    explicit ElseBranchStatement(NodeRef<Expression> expr)
        : m_expr(expr)
    {
    }

    bool ShouldRender(RenderContext& values) const;
    // A plain `else`, as opposed to an `elif`
    [[nodiscard]] bool IsElse() const { return !m_expr; }
    void SetMainBody(NodeRef<IRendererBase> renderer)
    {
        m_mainBody = renderer;
    }
    void Render(OutStream& os, RenderContext& values) override;

private:
    NodeRef<Expression> m_expr;
    NodeRef<IRendererBase> m_mainBody;
};

class SetStatement : public Statement
{
public:
    void VisitRefs(detail::RefChecker& refs) const
    {
        detail::VisitTargetRefs(refs, m_target);
    }

    explicit SetStatement(AssignTarget target)
        : m_target(target)
    {
    }
    SetStatement(const SetStatement&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    SetStatement(SetStatement&&) = default;
    SetStatement& operator=(const SetStatement&) = delete;
    SetStatement& operator=(SetStatement&&) = delete;

    [[nodiscard]] AssignTarget GetTarget() const { return m_target; }
    // A top-level `set`: at a module's top level its names are exported again, an import's too
    // (Jinja2's exported_vars, docs/tasks/0299)
    void SetReexports() { m_reexports = true; }

protected:
    ~SetStatement() = default;
    [[nodiscard]] bool Reexports() const { return m_reexports; }
    // After the names are bound
    void Reexport(RenderContext& values) const;

private:
    const AssignTarget m_target;
    bool m_reexports = false;
};

class SetLineStatement final : public SetStatement
{
public:
    static constexpr NodeKind Kind = NodeKind::SetLineStmt;
    // The arena calls each class's own: this one adds the value to its base's handles
    void VisitRefs(detail::RefChecker& refs) const // NOLINT(bugprone-derived-method-shadowing-base-method)
    {
        SetStatement::VisitRefs(refs);
        refs(m_expr);
    }

    SetLineStatement(AssignTarget target, NodeRef<Expression> expr)
        : SetStatement(target), m_expr(expr)
    {
    }

    void Render(OutStream& os, RenderContext& values) override;
private:
    const NodeRef<Expression> m_expr;
};

class SetBlockStatement : public SetStatement
{
public:
    static bool MatchesKind(NodeKind kind) { return kind == NodeKind::SetRawBlockStmt || kind == NodeKind::SetFilteredBlockStmt; }
    // The arena calls each class's own: this one adds the body to its base's handles
    void VisitRefs(detail::RefChecker& refs) const // NOLINT(bugprone-derived-method-shadowing-base-method)
    {
        SetStatement::VisitRefs(refs);
        refs(m_body);
        detail::VisitSlotNameRefs(refs, m_resetsAtEnd);
    }

    using SetStatement::SetStatement;
    SetBlockStatement(const SetBlockStatement&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    SetBlockStatement(SetBlockStatement&&) = default;
    SetBlockStatement& operator=(const SetBlockStatement&) = delete;
    SetBlockStatement& operator=(SetBlockStatement&&) = delete;

    void SetBody(NodeRef<IRendererBase> renderer)
    {
        m_body = renderer;
    }
    // The names the body stores, which its closures kept past it read as undefined (NameResolver::NamesResetAtEnd)
    void SetResetsAtEnd(ArenaSpan<SlotName> names) { m_resetsAtEnd = names; }
protected:
    ~SetBlockStatement() = default;
    InternalValue RenderBody(RenderContext&);

private:
    NodeRef<IRendererBase> m_body;
    ArenaSpan<SlotName> m_resetsAtEnd;
};

class SetRawBlockStatement final : public SetBlockStatement
{
public:
    static constexpr NodeKind Kind = NodeKind::SetRawBlockStmt;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    using SetBlockStatement::SetBlockStatement;

    void Render(OutStream&, RenderContext&) override;
};

class SetFilteredBlockStatement final : public SetBlockStatement
{
public:
    static constexpr NodeKind Kind = NodeKind::SetFilteredBlockStmt;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }
    // The arena calls each class's own: this one adds the filter to its base's handles
    void VisitRefs(detail::RefChecker& refs) const // NOLINT(bugprone-derived-method-shadowing-base-method)
    {
        SetBlockStatement::VisitRefs(refs);
        refs(m_expr);
    }

    explicit SetFilteredBlockStatement(AssignTarget target, NodeRef<ExpressionFilter> expr)
        : SetBlockStatement(target), m_expr(expr)
    {
    }

    void Render(OutStream&, RenderContext&) override;

private:
    const NodeRef<ExpressionFilter> m_expr;
};

class BlockStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::BlockStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_name);
        refs(m_mainBody);
        detail::VisitSlotNameRefs(refs, m_aliases);
    }

    BlockStatement(ArenaText name, bool isScoped, bool isRequired)
        : m_name(name)
        , m_isScoped(isScoped)
        , m_isRequired(isRequired)
        , m_autoescape(false)
        , m_selfFromContext(false)
        , m_inPlace(false)
        , m_readsSuper(false)
        , m_superEscapes(false)
    {
    }

    // `nodes` is the block's tree
    template<typename Nodes>
    [[nodiscard]] std::string_view GetName(const Nodes& nodes) const
    {
        return nodes.Text(m_name);
    }
    [[nodiscard]] bool IsRequired() const { return m_isRequired; }
    [[nodiscard]] bool IsScoped() const { return m_isScoped; }
    // Whether the body escapes its output: its template's autoescape setting
    void SetAutoescape(bool autoescape) { m_autoescape = autoescape; }

    void SetMainBody(NodeRef<IRendererBase> renderer)
    {
        m_mainBody = renderer;
    }
    // Renders the block that overrides this one most (the top of the block stack), as Jinja2 does
    void Render(OutStream& os, RenderContext& values) override;
    // Renders this definition's own body; `super()` refers to the block at depth + 1
    void RenderBody(OutStream& os, RenderContext& values, size_t depth) const;
    // Calls the block `name` of `frame`, the one `values` runs in, seeing what a block written there sees
    void RenderCall(OutStream& os, RenderContext& values, const TemplateFrame& frame, std::string_view name) const;
    // The same in a closure kept past the scoped block call `kept`, whose derived context it renders with
    void RenderInKept(OutStream& os, RenderContext& values, const RenderContext::KeptDerived& kept, std::string_view name) const;
    // The slots a call of the body takes (0117 P1)
    void SetUnitLayout(UnitLayout layout) { m_unitLayout = layout; }
    // The body stores `self` before it reads it: it has no `self` of its own (NodeArena::SelfUse)
    void SetSelfFromContext(bool fromContext) { m_selfFromContext = fromContext; }
    // The body names `super`, so a super() it makes may be stored past the call (docs/tasks/0596)
    void SetReadsSuper(bool readsSuper) { m_readsSuper = readsSuper; }
    // Whether a `super` its body names may outlive the call (NodeArena::SuperEscapes)
    void SetSuperEscapes(bool superEscapes) { m_superEscapes = superEscapes; }
    // The block sits in a statement that opens a frame of its own in Jinja2's compiler (`with`,
    // `autoescape`, `for`, `filter`, a call block, a macro, a set block or another block):
    // there it is called in place even after an `extends` (`frame.toplevel`, docs/tasks/0389)
    void SetInPlace(bool inPlace) { m_inPlace = inPlace; }
    // The names the body reads outside its macros that a macro of it reads too (NameResolver::MakeAliases)
    void SetAliases(ArenaSpan<SlotName> aliases) { m_aliases = aliases; }

private:
    ArenaText m_name;
    // Bits, for the size of the node: a block of a page costs its load no second arena block
    bool m_isScoped : 1;
    bool m_isRequired : 1;
    bool m_autoescape : 1;
    bool m_selfFromContext : 1;
    bool m_inPlace : 1;
    bool m_readsSuper : 1;
    bool m_superEscapes : 1;
    NodeRef<IRendererBase> m_mainBody;
    UnitLayout m_unitLayout;
    ArenaSpan<SlotName> m_aliases;
};

class ExtendsStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::ExtendsStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_templateExpr);
    }

    explicit ExtendsStatement(NodeRef<Expression> templateExpr)
        : m_templateExpr(templateExpr)
    {
    }

    // Like Jinja2, only loads the parent and remembers it: the parent is rendered when the
    // child template ends, and the child's own output after this point is dropped
    void Render(OutStream& os, RenderContext& values) override;

private:
    NodeRef<Expression> m_templateExpr;
};

class TemplateRenderer; // NOLINT(cppcoreguidelines-virtual-class-destructor): forward declaration of a final class

struct SelfBlocks;

// Blocks of one template rendering, by name, the most derived first (Jinja2's
// context.blocks). A parent template appends its blocks when it is extended
struct BlocksStack
{
    // A block, in the template that defines it. The render keeps that template alive
    using Entry = TemplateNode<BlockStatement>;

    BlocksStack() = default;
    BlocksStack(const BlocksStack&) = delete;
    BlocksStack(BlocksStack&&) = delete;
    BlocksStack& operator=(const BlocksStack&) = delete;
    BlocksStack& operator=(BlocksStack&&) = delete;
    // Hands the blocks to the `self` made of them, if any, which may outlive the stack
    ~BlocksStack();

    // A block name's hash: the library's keyed one, as names from template text take (HashName)
    struct BlockNameHash
    {
        using is_avalanching = void;
        std::size_t operator()(std::string_view name) const noexcept { return HashedName::Hash(name); }
    };
    // The blocks of one name, the most derived first: a page and its parent override a block once
    using Chain = SmallVector<Entry, 2>;

    // The names are the blocks' own, in the trees the render keeps alive: a stack must not
    // outlive the render that made it, and what may (`self`) copies them. A flat map with the chains inline: a node and
    // a vector for each name took two allocations a block on every render of a page that extends (docs/tasks/0674)
    detail::FlatMap<std::string_view, Chain, BlockNameHash> blocks;
    // What `self` made of these blocks renders, made with the first one (MakeTemplateSelf)
    mutable std::shared_ptr<SelfBlocks> self;
    // The table the blocks of an ended stack resolve in, when it is not that of the render calling them: a render that
    // ended before an outer one, which calls a `self` or super() it stored (docs/tasks/0491); null otherwise
    std::shared_ptr<const TemplateSlots> endedSlots;
    // For the stack that holds the blocks of an ended one (SelfBlocks::ended), what it is in; else null
    SelfBlocks* endedOf = nullptr;
};

// The blocks a template's `self` renders (docs/tasks/0207): the stack while the template
// runs, then what the stack held, so that a `self` stored by an include renders the
// include's blocks once it has ended, as in Jinja2, where `self` keeps the include's context
struct SelfBlocks : std::enable_shared_from_this<SelfBlocks>
{
    explicit SelfBlocks(const BlocksStack* stack)
        : live(stack)
    {
        ended.endedOf = this;
    }
    SelfBlocks(const SelfBlocks&) = delete;
    SelfBlocks(SelfBlocks&&) = delete;
    SelfBlocks& operator=(const SelfBlocks&) = delete;
    SelfBlocks& operator=(SelfBlocks&&) = delete;
    ~SelfBlocks()
    {
        if (holders)
        {
            holders->fetch_sub(1, std::memory_order_release);
        }
    }

    // Counts this one among the holders of handles of `slots`, the table its blocks resolve in, so that a module
    // does not clear that table while it lives (TemplateSlots::Clear, docs/tasks/0503). Throws std::bad_alloc
    void HoldHandlesOf(TemplateSlots& slots)
    {
        holders = slots.Holders();
        holders->fetch_add(1, std::memory_order_relaxed);
    }

    // The stack, until it ends; only compared then, to find the frames of its template
    const BlocksStack* live;
    // Its blocks once it has ended. Made with the `self`: the stack's destructor, which fills
    // it, must not allocate, and MSVC's unordered_map allocates when default constructed
    BlocksStack ended;
    // The stack that runs or the one it ended with
    [[nodiscard]] const BlocksStack& Stack() const { return live ? *live : ended; }
    // The name the `self` of the stack's template prints (TemplateFrame::name), once a capture keeps the blocks
    // (ClosureCapture::blocks). Owned: the tree it is in may go first
    std::string name;
    // The count of the table's holders this one is among (HoldHandlesOf)
    std::shared_ptr<std::atomic<std::size_t>> holders;
};

// The root of a parsed template
class TemplateRenderer final : public IRendererBase
{
public:
    static constexpr NodeKind Kind = NodeKind::TemplateRoot;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_body);
        refs(m_blocks);
    }

    TemplateRenderer() = default;

    void SetBody(NodeRef<ComposedRenderer> body) { m_body = body; }
    // The blocks the template defines, each name once
    void SetBlocks(ArenaSpan<NodeRef<BlockStatement>> blocks) { m_blocks = blocks; }
    void SetHasExtends() { m_hasExtends = true; }
    // The source has the word `loop` somewhere, or `extends`: only then can the template (or its
    // parent) read the `loop` of an including loop
    void SetMentionsLoop() { m_mentionsLoop = true; }
    [[nodiscard]] bool MayReadLoop() const { return m_mentionsLoop; }
    // The top level stores `self` before it reads it: it has no `self` of its own (NodeArena::SelfUse)
    void SetSelfFromContext() { m_selfFromContext = true; }
    // The template's autoescape setting (Settings::autoescape or autoescapeSelector)
    void SetAutoescape(bool autoescape) { m_autoescape = autoescape; }
    [[nodiscard]] bool IsAutoescape() const { return m_autoescape; }
    // The slots a render of the body takes (0117 P1)
    void SetUnitLayout(UnitLayout layout) { m_unitLayout = layout; }
    // Renders the template on its own (for Template::Render and include); `name` is the one
    // `self` prints (TemplateImpl::SelfName)
    // Inline: most included templates define no blocks and extend nothing, so that their stack
    // stays empty and the caller goes straight to the body (docs/tasks/0513)
    void RenderNamed(OutStream& os, RenderContext& values, std::string_view name)
    {
        if (m_blocks.empty() && !m_hasExtends)
        {
            RenderBody(os, values, nullptr, name);
            return;
        }
        RenderWithBlocks(os, values, name);
    }
    void Render(OutStream& os, RenderContext& values) override { RenderNamed(os, values, {}); }
    // Gives `values`, an included template's context, the `self` of `frame` for the closures
    // kept past the include (RenderContext::KeepEndedSelf)
    static void KeepEndedSelf(RenderContext& values, const TemplateFrame& frame, bool failed = false);
    // Ends the scopes a failure left, then KeepEndedSelf (docs/tasks/0560)
    static void KeepFailedSelf(RenderContext& values, const TemplateFrame& frame);
    // Renders the template as the parent of the one rendering now: its blocks go below
    // the child's on the child's `stack`; `childName` is the name of the first template
    // of the chain, which `self` prints in every template of it, as in Jinja2
    void RenderAsParent(OutStream& os, RenderContext& values, BlocksStack& stack, std::string_view childName);
    // Renders the template as an imported module, whose blocks, and those of the templates
    // it extends, go on `stack`, the module's own (its `self`); `name` as for RenderNamed
    void RenderAsModule(OutStream& os, RenderContext& values, BlocksStack& stack, std::string_view name);
    // Adds this template's blocks below the ones already on `stack`; `nodes` is its tree
    void PushBlocks(IRendererCallback& callback, const ArenaView& nodes, BlocksStack& stack) const;
    [[nodiscard]] ArenaSpan<NodeRef<BlockStatement>> Blocks() const { return m_blocks; }

private:
    // `stack` is null for a template that defines no blocks and extends nothing
    // `name` is the one `self` prints (TemplateFrame::name)
    void RenderBody(OutStream& os, RenderContext& values, BlocksStack* stack, std::string_view name, const ParentRender* asParent = nullptr);
    // RenderNamed of a template with blocks or `extends`: with a stack of its own
    void RenderWithBlocks(OutStream& os, RenderContext& values, std::string_view name);

    NodeRef<ComposedRenderer> m_body;
    ArenaSpan<NodeRef<BlockStatement>> m_blocks;
    bool m_hasExtends = false;
    bool m_mentionsLoop = false;
    bool m_selfFromContext = false;
    bool m_autoescape = false;
    UnitLayout m_unitLayout;
};

// A module an `import` made: the context its template's top level rendered into, where its
// macros run wherever they are called (docs/tasks/0167). The render owns it until it ends
// (IRendererCallback::AddModule). Its exports are plain closures, which hold its context
// weakly (ClosureSite), so no export keeps it alive and no cycle can form
class ImportedModule
{
public:
    // With `withContext` the module sees a snapshot of the names `importer` sees now, as
    // Jinja2 does: a name set later is not seen, a namespace changed in place is
    ImportedModule(const RenderContext& importer, bool withContext);
    // A module made for the host (Template::MakeModule): it sees `names`, then `globals` and
    // `builtins`, and loads templates through `callback`, which must outlive it
    ImportedModule(InternalValueMap names, const InternalValueMap& globals, IRendererCallback* callback, const InternalValueMap* builtins);
    ImportedModule(const ImportedModule&) = delete;
    ImportedModule(ImportedModule&&) = delete;
    ImportedModule& operator=(const ImportedModule&) = delete;
    ImportedModule& operator=(ImportedModule&&) = delete;
    ~ImportedModule() = default;

    // A module counts against the memory budget of the render that imports it, which keeps it until it ends: a
    // with-context import in a loop makes one per iteration (docs/tasks/0508)
    static void* operator new(std::size_t size)
    {
        // Not over-aligned: aligned new would pair with this class's operator delete
        static_assert(alignof(ImportedModule) <= detail::CountedBlockHeader);
        return detail::AllocateCountedBlock(size);
    }
    static void operator delete(void* ptr) noexcept { detail::FreeCountedBlock(ptr); }

    // Renders the template `tpl` (a TemplateImpl) into the module's context, dropping its output
    template<typename Tpl>
    void Render(const Tpl& tpl);
    // As above, writing the output to `os` (Template::MakeModule)
    template<typename Tpl>
    void Render(const Tpl& tpl, OutStream& os);
    // The names the module's top level set, those of the templates it extends over its own
    [[nodiscard]] const InternalValueMap& Names() const { return m_chain ? m_chain->names : m_context.GetCurrentScope(); }
    // Calls `note` with each value the module's names hold: those of each template of an `extends` chain, which the
    // macros of that template read, and those of Names() where that is a map of its own (docs/tasks/0672)
    template<typename Note>
    void ForEachOwnValue(const Note& note) const
    {
        const auto noteAll = [&note](const InternalValueMap& names) {
            for (const auto& entry : names)
            {
                note(entry.second);
            }
        };
        m_context.ForEachOwnScope(noteAll);
        if (m_chain)
        {
            noteAll(m_chain->names);
        }
    }
    // The number of its context's scopes once its top level has run, one before
    [[nodiscard]] size_t TopLevelScopes() const noexcept { return std::max(m_frame.baseDepth, m_context.FirstOwnScope()); }
    // The module's context is about to end, before an outer render (RenderContext::CaptureClosures)
    void NoteContextEnds()
    {
        if (m_chain)
        {
            m_context.NoteEndedTopLevel(m_frame.baseDepth - m_frame.ChildScopes());
        }
    }
    // Whether the module exports `name`, one of Names(): not when its top level imported it and
    // did not set it again, as Jinja2 does not (docs/tasks/0299). Names that start with an
    // underscore are the caller's to leave out
    [[nodiscard]] bool Exports(std::string_view name) const { return std::find(m_imports.begin(), m_imports.end(), name) == m_imports.end(); }
    // Whether the `import ... as m` object has `name`, one of Names() holding `value`: an export that does not start
    // with an underscore, as Jinja2 exports. Defined in statements.cpp
    [[nodiscard]] bool ExportsToObject(std::string_view name, const InternalValue& value) const noexcept;
    // The `import ... as m` object: the exported names as attributes, which prints as
    // Jinja2's TemplateModule, its output as str() and <TemplateModule 'name'> as repr()
    // (docs/tasks/0309). Made once: a module two imports share is one object, equal to itself
    [[nodiscard]] InternalValue MakeObject(InternalValueMap&& exports) const;
    // The context the module's macros run in
    [[nodiscard]] RenderContext& Context() { return m_context; }
    // The import statement that made it, with context, in a render that may end it before it ends once nothing reaches
    // it (IRendererCallback::ReleaseModule, docs/tasks/0609); null for the others
    void SetImporter(const void* importer)
    {
        m_importer = importer;
        m_context.SetReleasable();
    }
    [[nodiscard]] const void* Importer() const noexcept { return m_importer; }
    // Whether something outside the module may still run in its context: a value besides its own holds its object or
    // one of its closures, or a closure was made on it that is not one of its names. Throws std::bad_alloc
    [[nodiscard]] bool ReachedFromOutside() const;
    // Keeps the tree the module's template runs in alive, while a module frees replaced trees (docs/tasks/0482)
    void SetTreeOwner(std::shared_ptr<const void> owner) { m_treeOwner = std::move(owner); }
    // Whether the module holds handles of a render's table of templates: its blocks, or the parent
    // its template extends, which a module's slots must keep (docs/tasks/0503)
    [[nodiscard]] bool HoldsTemplateHandles() const noexcept { return !m_blocks.blocks.empty() || static_cast<bool>(m_frame.parent); }
    // Modules that end or stay together (HeldOnlyBy): a group is small, and found at the end of every call
    using Group = SmallVector<const ImportedModule*, 8>;
    // Each tree of a group with the number of loads that hold it
    using TreeLoads = SmallVector<std::pair<const void*, long>, 4>;
    // Whether only the modules `ending` hold what they made: each value of their names, of the importer's names one
    // imported with context sees and their `import ... as` objects is held by them alone. What a module of `staying`
    // holds stays with it and may be held from anywhere, but must not be a macro of an ending module. With
    // TreesHeldOnlyBy, nothing else can reach the ending modules or view their trees, and they may end together
    // (docs/tasks/0528, 0541). False when one's tree is not kept by value. Throws std::bad_alloc
    [[nodiscard]] static bool HeldOnlyBy(const Group& ending, const Group& staying);
    // Whether each tree of `loads` is held only by its loads, the modules of `all` (every module of the render) made
    // from it and their macros. Throws std::bad_alloc
    [[nodiscard]] static bool TreesHeldOnlyBy(const TreeLoads& loads, const std::vector<std::unique_ptr<ImportedModule>>& all);
    // The tree SetTreeOwner keeps alive; null when none
    [[nodiscard]] const void* Tree() const noexcept { return m_treeOwner.get(); }
    // Appends the objects the module holds (ForEachHeldValue), where a walk from it starts. Throws std::bad_alloc
    void AppendHeldObjects(std::vector<const ValueObject*>& objects) const;
    // Notes the values the module holds, its names and the importer's names it sees, to the collector running on this
    // thread, which frees a cycle among them once the module goes (docs/tasks/0312). Throws std::bad_alloc
    void NoteHeldValues() const;
    // Sets reached[i] for each of `candidates`, modules that end with the host's call that made them, that a closure
    // found from `roots` through ValueObject::Traverse runs in, and the walk goes on from what such a module holds: a
    // value that outlives the call keeps it, as Jinja2 keeps a module while a stored macro reaches it (docs/tasks/0312).
    // What Traverse does not show (a std::function capture, a host's map) is not walked, so a closure only that
    // reaches leaves its module to end. Throws std::bad_alloc
    static void MarkReached(std::vector<const ValueObject*> roots, const std::vector<const ImportedModule*>& candidates, std::vector<bool>& reached);
    // Whether a value outside `candidates` may reach a closure of one of them, so that MarkReached has to look: one
    // made a closure that is not a top-level name of its own (MadeOtherClosures), its `self` or `import ... as` object
    // or a top-level macro of one is held from elsewhere than their held values, or another Callable shares such a
    // macro's body. False lets them end without a walk of what lives on (docs/tasks/0312). Throws std::bad_alloc
    [[nodiscard]] static bool MayBeReached(const std::vector<const ImportedModule*>& candidates);

private:
    // Calls `note` with each value whose object the module holds: its `import ... as` object, its names (twice when the
    // object exports one) and the importer's names it sees (HeldOnlyBy)
    template<typename Note>
    void ForEachHeldValue(const Note& note) const;
    // Keeps the scopes the templates of the module's chain left for their macros, and makes Names() of them
    void KeepChain(size_t firstDepth);

    // Whether only its `loads` loads, the modules of `all` made from it and their macros hold the tree `tree`. Throws
    // std::bad_alloc
    [[nodiscard]] static bool TreeHeldOnlyByModules(const void* tree, long loads, const std::vector<std::unique_ptr<ImportedModule>>& all);

    // Declared first, so that it goes last: the module's names and macros view the tree it keeps
    std::shared_ptr<const void> m_treeOwner;
    // The importer's names, the external scope of the module's context
    InternalValueMap m_importerNames;
    BlocksStack m_blocks;
    // The module's template, for its macros' `self`
    TemplateFrame m_frame;
    // Of a module whose template extends others, each of which has names of its own; null for the others
    struct Chain
    {
        // As a running parent's frame has it (TemplateFrame::asParent)
        ParentRender asParent;
        // What the templates' context holds
        InternalValueMap names;
    };
    std::unique_ptr<Chain> m_chain;
    // What its top level imported (RenderContext::SetModuleImports); before the context, which
    // refers to it
    ModuleImports m_imports;
    RenderContext m_context;
    // SetImporter
    const void* m_importer = nullptr;
    // The output of the module's top level, which str() of its object prints (Render(tpl))
    InternalValue m_output;
    // The object MakeObject made; the exports of a module do not change once it is rendered
    mutable InternalValue m_object;
};

class IncludeStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::IncludeStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
    }

    IncludeStatement(bool ignoreMissing, bool withContext)
        : m_ignoreMissing(ignoreMissing)
        , m_withContext(withContext)
    {}

    // isConstant: the names are a constant, so a render loads them once (docs/tasks/0154)
    void SetIncludeNamesExpr(NodeRef<Expression> expr, bool isConstant)
    {
        m_expr = expr;
        m_isConstant = isConstant;
    }

    void Render(OutStream& os, RenderContext& values) override;
private:
    // The lookup by the value of the name expression, out of Render's fast path for a constant name found before
    void RenderByNames(RenderContext& values, FunctionRef<bool(const IRendererCallback::LoadTemplateResult&)> doRender) const;

    bool m_ignoreMissing{};
    bool m_withContext{};
    bool m_isConstant{};
    NodeRef<Expression> m_expr;
};

class ImportStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::ImportStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_nameExpr);
        refs(m_namespace);
        refs(m_position);
        refs(m_namesToImport, [](detail::RefChecker& checker, const ImportName& name) {
            checker(name.name);
            checker(name.alias);
        });
    }

    explicit ImportStatement(bool withContext)
        : m_withContext(withContext)
    {}

    void SetImportNameExpr(NodeRef<Expression> expr)
    {
        m_nameExpr = expr;
    }

    // Where the statement is, as Jinja2 words it: `line 1`
    void SetPosition(ArenaText position) { m_position = position; }

    // `import 'm' as namespace`
    void SetNamespace(ArenaText name, std::size_t hash)
    {
        m_namespace = name;
        m_namespaceHash = hash;
    }

    // `from 'm' import ...`: each name once, in the order they are written
    void SetNamesToImport(ArenaSpan<ImportName> names) { m_namesToImport = names; }

    void Render(OutStream& os, RenderContext& values) override;
private:
    void ImportNames(RenderContext& values, const ArenaView& nodes, const ImportedModule& module, const InternalValue& moduleName) const;

    bool m_withContext{};
    ArenaText m_position;
    NodeRef<Expression> m_nameExpr;
    // Empty for `from ... import`
    ArenaText m_namespace;
    std::size_t m_namespaceHash = 0;
    ArenaSpan<ImportName> m_namesToImport;
};

class MacroStatement : public Statement
{
public:
    [[nodiscard]] ArenaSpan<MacroParam> GetParams() const { return m_params; }
    // The macro's name; empty for the caller of a call block
    [[nodiscard]] ArenaText GetNameText() const { return m_name; }
    static constexpr NodeKind Kind = NodeKind::MacroStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_name);
        refs(m_params, [](detail::RefChecker& r, const MacroParam& param) {
            r(param.name);
            r(param.defaultValue);
        });
        refs(m_mainBody);
        refs(m_bodyReads);
        detail::VisitSlotNameRefs(refs, m_slotNames);
    }
    // A call block's caller is a macro too
    static bool MatchesKind(NodeKind kind) { return kind == NodeKind::MacroStmt || kind == NodeKind::MacroCallStmt; }

    // Special names a macro body refers to. Like Jinja2, a macro accepts a caller, extra
    // positional or extra keyword arguments only when its body uses the matching name
    enum SpecialName : unsigned
    {
        UsesCaller = 1,
        UsesVarargs = 2,
        UsesKwargs = 4
    };

    // The name and the arguments go to the tree; a call block's caller has no name
    MacroStatement(NodeArena& nodes, std::string_view name, const MacroParamsInfo& params);
    // `name` is text of `nodes` already
    MacroStatement(NodeArena& nodes, ArenaText name, const MacroParamsInfo& params);
    MacroStatement(const MacroStatement&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    MacroStatement(MacroStatement&&) = default;
    MacroStatement& operator=(const MacroStatement&) = delete;
    MacroStatement& operator=(MacroStatement&&) = delete;
    // Virtual while it owns its attributes: MacroCallStatement derives from it
    virtual ~MacroStatement() = default;

    void SetMainBody(NodeRef<IRendererBase> renderer)
    {
        m_mainBody = renderer;
        // A declared argument named like a special name is an ordinary argument
        m_caughtNames = m_specialNames & ~m_declaredNames;
        CompleteAttributes();
    }

    // The body reads these names (counts only before they are assigned)
    void AddSpecialNames(unsigned names)
    {
        m_specialNames |= names & ~m_assignedNames;
    }

    // Whether the body used or assigned each of these names already: a later use changes nothing
    [[nodiscard]] bool KnowsSpecialNames(unsigned names) const { return (names & ~(m_specialNames | m_assignedNames)) == 0; }

    // The body assigns these names
    void DiscardSpecialNames(unsigned names)
    {
        m_assignedNames |= names & ~m_specialNames;
    }

    // Jinja2: a declared `caller` argument of a macro that uses caller needs a default
    [[nodiscard]] bool HasInvalidCallerParam() const { return (m_specialNames & UsesCaller) != 0 && m_callerWithoutDefault; }
    // As SetStatement::SetReexports
    void SetReexports() { m_reexports = true; }

    void Render(OutStream& os, RenderContext& values) override;
    // The slots a call of the body takes (0117 P1)
    void SetUnitLayout(UnitLayout layout) { m_unitLayout = layout; }
    // Makes the list of the names a call binds: the arguments in order, then the special
    // names the body catches (caller, kwargs, varargs). Called once the body is parsed
    ArenaSpan<SlotName> MakeBinderNames(NodeArena& nodes) const;
    // Binds `names`, from MakeBinderNames, to the first slots of the frame of each call
    // (docs/design/0117-name-slots-plan.md, phase P2)
    ArenaSpan<SlotName> BindSlots(ArenaSpan<SlotName> names)
    {
        m_slotNames = names;
        return names;
    }
    // The tree's marks before the parameters, less what the tags between them and the body
    // made, and after the body: what the parameters and the body made (NodeArena::Marks). The
    // statement's own node is the one that may reach the context by itself
    void SetBodyMarks(NodeArena::ContextMarks before, NodeArena::ContextMarks after)
    {
        m_bodyNameRefs = after.nameRefs - before.nameRefs;
        m_bodyReachesContext = after.contextNodes - before.contextNodes != 1;
    }
    // The hashes of the names the parameters' defaults and the body read (NameResolver::EndReads, sorted and unique):
    // what a closure keeps of the frames it was defined in (ClosureCapture::reads, 0375).
    // Defined in statements.cpp
    void SetBodyReads(NodeArena& nodes, Span<const std::size_t> reads);
    // Set by the resolver once every name is placed: whether the body reads names only from
    // its own arguments' slots and can reach the context in no other way, so that a call
    // inside another body needs no lookup cache epoch of its own (HomeCall::Run)
    void SetReadsSlotsOnly(std::uint32_t slotReads) { m_readsSlotsOnly = !m_bodyReachesContext && slotReads == m_bodyNameRefs; }
    [[nodiscard]] bool ReadsSlotsOnly() const { return m_readsSlotsOnly; }
    // For `value`, a macro that keeps one of `captures` (ClosureSite::CaptureOnEnd): the same
    // macro without keeping it (Callable::SetKeepAlive), for a copy of the frames to hold.
    // Else nothing. Throws std::bad_alloc
    // The `self` objects one copy or read of frames rebuilt (WeakenCapture, StrengthenCapture), by the object they were
    // made of: two names holding one `self` hold one copy of it, which stays `sameas` itself (docs/tasks/0529)
    using SelfCopies = std::vector<std::pair<const void*, InternalValue>>;
    [[nodiscard]] static std::optional<InternalValue> WeakenCapture(const InternalValue& value, Span<const std::shared_ptr<ClosureCapture>> captures, SelfCopies* copies = nullptr);
    // The frame of a kept call's frames (ClosureKept) a value was read from, whose capture a macro whose own capture has
    // gone takes (docs/tasks/0677); none for a value read elsewhere
    struct ReadThrough
    {
        const ClosureKept* kept;
        size_t frame;
    };
    // `value` as a call reads it out of a copy of the frames: a macro WeakenCapture made keeps
    // its capture again, so that what the call stores elsewhere keeps it; else `value`. Throws
    // std::bad_alloc
    [[nodiscard]] static InternalValue StrengthenCapture(const InternalValue& value, SelfCopies* copies = nullptr, ReadThrough through = { nullptr, 0 });
    // The owner of the tree `value` runs in when it is a macro of a module that frees replaced trees
    // (RenderContext::TreeOwner), else null; `body` gets the callable's body, which holds it (docs/tasks/0528)
    [[nodiscard]] static const void* TreeOwnerOf(const InternalValue& value, const void*& body) noexcept;
    // The site of a macro's or caller's body `function`, else null (docs/tasks/0312)
    [[nodiscard]] static const ClosureSite* SiteOf(const Callable::StatementCallable& function) noexcept;

protected:
    // What MakeCallable's callable holds; defined in statements.cpp
    struct CallableBody;

    Callable MakeCallable(RenderContext& values) const;
    // Runs the body in `context`, its home (HomeCall), in a scope linked below `link`
    // (ScopeView::linkBelow)
    void InvokeMacroRenderer(const CallParams& callParams, OutStream& stream, RenderContext& context, size_t link) const;
    // Adds the attributes that depend on the body to the ones the constructor made
    void CompleteAttributes();
    // The macro's name in messages: none for the caller of a call block
    template<typename Nodes>
    [[nodiscard]] std::string GetDisplayName(const Nodes& nodes) const
    {
        return m_name.empty() ? "None" : "'" + std::string(nodes.Text(m_name)) + "'";
    }

    ArenaText m_name;
    std::size_t m_nameHash = 0;
    ArenaSpan<MacroParam> m_params;
    NodeRef<IRendererBase> m_mainBody;
    unsigned m_specialNames = 0;
    unsigned m_assignedNames = 0;
    // The special names declared as arguments
    unsigned m_declaredNames = 0;
    // The special names bound when the macro is called, once the body is parsed
    unsigned m_caughtNames = 0;
    // A `caller` argument without a default
    bool m_callerWithoutDefault = false;
    // A default names another argument, so the missing arguments are bound as undefined first
    bool m_hasArgDefaults = false;
    // What the parameters and the body made (SetBodyMarks), and the verdict (SetReadsSlotsOnly)
    std::uint32_t m_bodyNameRefs = 0;
    bool m_bodyReachesContext = true;
    bool m_readsSlotsOnly = false;
    // The hashes of the names the body reads, sorted, unique (SetBodyReads)
    ArenaSpan<std::size_t> m_bodyReads;
    // A top-level macro: as SetStatement::SetReexports
    bool m_reexports = false;
    // `macro.name`, `macro.arguments` and the others, complete once the body is parsed
    SharedValue<InternalValueMap> m_attributes;
    UnitLayout m_unitLayout;
    // The names bound in the first slots of the frame; empty for a macro whose arguments
    // live in its scope. They share the texts of m_params
    ArenaSpan<SlotName> m_slotNames;
};

class MacroCallStatement final : public MacroStatement
{
public:
    static constexpr NodeKind Kind = NodeKind::MacroCallStmt;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }
    // The arena calls each class's own: this one adds the call's arguments to its base's
    void VisitRefs(detail::RefChecker& refs) const // NOLINT(bugprone-derived-method-shadowing-base-method)
    {
        MacroStatement::VisitRefs(refs);
        refs(m_call);
    }

    // The call after `call`: the block's caller is passed to it as one more keyword argument
    MacroCallStatement(NodeArena& nodes, NodeRef<CallExpression> call, const MacroParamsInfo& callbackParams)
        : MacroStatement(nodes, std::string_view(), callbackParams)
        , m_call(call)
    {
    }

    void Render(OutStream& os, RenderContext& values) override;

private:
    NodeRef<CallExpression> m_call;
};

class DoStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::DoStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
    }

    explicit DoStatement(NodeRef<Expression> expr)
        : m_expr(expr) {}

    void Render(OutStream& os, RenderContext& values) override;
private:
    NodeRef<Expression> m_expr;
};

// `{% trans %}` (Jinja2's i18n extension). Output renders the gettext call that Jinja2 makes of
// the block; its arguments refer to the variables of the block by VariableSlot(index), which
// Render sets in a scope of their own, so each variable is evaluated once, before the call.
class TransStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::TransStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_variables);
        refs(m_output);
    }

    // The gettext call already names the variables: the statement keeps their values only
    TransStatement(ArenaSpan<NodeRef<Expression>> variables, NodeRef<IRendererBase> output)
        : m_variables(variables)
        , m_output(output)
    {
    }

    static std::string VariableSlot(size_t index) { return "$trans" + std::to_string(index); }

    void Render(OutStream& os, RenderContext& values) override;
private:
    ArenaSpan<NodeRef<Expression>> m_variables;
    NodeRef<IRendererBase> m_output;
};

// `break` or `continue` (Jinja2's loopcontrols extension)
class LoopControlStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::LoopControlStmt;
    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    void VisitRefs(detail::RefChecker& /*refs*/) const {}

    explicit LoopControlStatement(LoopControl control)
        : m_control(control)
    {
    }

    void Render(OutStream&, RenderContext& values) override { values.SetLoopControl(m_control); }

private:
    LoopControl m_control;
};

class WithStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::WithStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_scopeVars, [](detail::RefChecker& checker, const NamedExpr& var) {
            checker(var.name);
            checker(var.value);
        });
        refs(m_mainBody);
        detail::VisitSlotNameRefs(refs, m_resetsAtEnd);
    }

    // Assigned in this order, so that the last of two equal names wins
    void SetScopeVars(ArenaSpan<NamedExpr> vars) { m_scopeVars = vars; }
    void SetMainBody(NodeRef<IRendererBase> renderer)
    {
        m_mainBody = renderer;
    }

    // The names the body stores, which its closures kept past it read as undefined (NameResolver::NamesResetAtEnd)
    void SetResetsAtEnd(ArenaSpan<SlotName> names) { m_resetsAtEnd = names; }

    void Render(OutStream& os, RenderContext& values) override;
private:
    ArenaSpan<NamedExpr> m_scopeVars;
    NodeRef<IRendererBase> m_mainBody;
    ArenaSpan<SlotName> m_resetsAtEnd;
};

// transformers' `{% generation %}` (docs/tasks/0377): renders its body in a scope of its own as `{% with %}` does and,
// when the render asks (RenderOptions::generationSpans), records where the body's text lands in the output
class GenerationStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::GenerationStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_mainBody);
        detail::VisitSlotNameRefs(refs, m_resetsAtEnd);
    }

    void SetMainBody(NodeRef<IRendererBase> renderer) { m_mainBody = renderer; }
    // The names the body stores, which its closures kept past it read as undefined (NameResolver::NamesResetAtEnd)
    void SetResetsAtEnd(ArenaSpan<SlotName> names) { m_resetsAtEnd = names; }
    // As MacroStatement's: the body is a call block's in transformers, whose own `caller`, `varargs` and
    // `kwargs` hide the enclosing macro's when the body reads them before assigning them (docs/tasks/0448)
    [[nodiscard]] bool KnowsSpecialNames(unsigned names) const { return (names & ~(m_specialNames | m_assignedNames)) == 0; }
    void AddSpecialNames(unsigned names) { m_specialNames |= names & ~m_assignedNames; }
    void DiscardSpecialNames(unsigned names) { m_assignedNames |= names & ~m_specialNames; }

    void Render(OutStream& os, RenderContext& values) override;

private:
    void BindOwnSpecialNames(ScopeRef& scope, const RenderContext& values) const;

    NodeRef<IRendererBase> m_mainBody;
    ArenaSpan<SlotName> m_resetsAtEnd;
    // MacroStatement::SpecialName flags
    unsigned m_specialNames = 0;
    unsigned m_assignedNames = 0;
};

class FilterStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::FilterStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
        refs(m_body);
        detail::VisitSlotNameRefs(refs, m_resetsAtEnd);
    }

    explicit FilterStatement(NodeRef<ExpressionFilter> expr)
        : m_expr(expr) {}

    void SetBody(NodeRef<IRendererBase> renderer)
    {
        m_body = renderer;
    }
    // The names the body stores, which its closures kept past it read as undefined (NameResolver::NamesResetAtEnd)
    void SetResetsAtEnd(ArenaSpan<SlotName> names) { m_resetsAtEnd = names; }

    void Render(OutStream&, RenderContext&) override;
private:
    NodeRef<ExpressionFilter> m_expr;
    NodeRef<IRendererBase> m_body;
    ArenaSpan<SlotName> m_resetsAtEnd;
};

// {% autoescape expr %}: turns output escaping on or off for its body, in a new scope
class AutoescapeStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::AutoescapeStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
        refs(m_body);
        detail::VisitSlotNameRefs(refs, m_reads);
        detail::VisitSlotNameRefs(refs, m_resetsAtEnd);
    }

    // isVolatile: the value is not constant, as Jinja2 decides it at compile time; the
    // code inside is volatile (RenderContext::IsVolatileAutoescape)
    AutoescapeStatement(NodeRef<Expression> expr, bool isVolatile)
        : m_expr(expr)
        , m_isVolatile(isVolatile)
    {
    }
    [[nodiscard]] bool IsVolatile() const { return m_isVolatile; }

    // The names `expr` reads (NameResolver::NamesRead)
    void SetReads(ArenaSpan<SlotName> names) { m_reads = names; }
    void SetBody(NodeRef<IRendererBase> renderer) { m_body = renderer; }
    // The names the body stores, which its closures kept past it read as undefined (NameResolver::NamesResetAtEnd)
    void SetResetsAtEnd(ArenaSpan<SlotName> names) { m_resetsAtEnd = names; }

    void Render(OutStream&, RenderContext&) override;

private:
    [[nodiscard]] bool EscapesForResetName(const InternalValue& value, const RenderContext& values) const;

    NodeRef<Expression> m_expr;
    NodeRef<IRendererBase> m_body;
    ArenaSpan<SlotName> m_reads;
    ArenaSpan<SlotName> m_resetsAtEnd;
    bool m_isVolatile;
};

// The names a frame stores later, read before that from a frame inside it: bound as
// undefined in the frame's scope as the frame starts, so that those reads do not find the
// value outside, as Jinja2's idtracking binds them (docs/tasks/0168). The first statement of
// the frame's body; NameResolver decides the names. A name the scope already holds (a parent
// template shares its child's) is kept. A macro's also copies the values outside of the names it
// may store that the macros in it see, as Jinja2's alias of an outer variable does (docs/tasks/0668)
class BindUndefinedStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::BindUndefinedStmt;
    void VisitRefs(detail::RefChecker& refs) const
    {
        detail::VisitSlotNameRefs(refs, m_names);
        detail::VisitSlotNameRefs(refs, m_aliases);
    }

    void SetNames(ArenaSpan<SlotName> names) { m_names = names; }
    void SetAliases(ArenaSpan<SlotName> names) { m_aliases = names; }

    void Render(OutStream&, RenderContext&) override;

private:
    ArenaSpan<SlotName> m_names;
    ArenaSpan<SlotName> m_aliases;
};

// The last statement of a template with an `extends` whose macros read names its top level reads and does not store:
// once the template has a parent, which runs next, what the parents set is not what those macros read
// (RenderContext::BindChainAliases, docs/tasks/0672). A statement, so that the other templates pay nothing for it
class ChainAliasesStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::ChainAliasesStmt;
    void VisitRefs(detail::RefChecker& refs) const { detail::VisitSlotNameRefs(refs, m_names); }

    explicit ChainAliasesStatement(ArenaSpan<SlotName> names)
        : m_names(names)
    {
    }

    void Render(OutStream&, RenderContext&) override;

private:
    // NameResolver::TopLevelAliases
    ArenaSpan<SlotName> m_names;
};

// An output tag (text, `{{ }}`, `trans`) at a template's top level after an `extends` in an
// `if`: skipped, not evaluated, once the template has a parent, as Jinja2 guards it with
// `if parent_template is None` (require_output_check). After a top-level `extends` the
// parser drops such a tag instead (docs/tasks/0203)
class OutputCheckStatement final : public Statement
{
public:
    static constexpr NodeKind Kind = NodeKind::OutputCheckStmt;
    void VisitRefs(detail::RefChecker& refs) const { refs(m_output); }

    explicit OutputCheckStatement(NodeRef<IRendererBase> output)
        : m_output(output)
    {
    }

    void Render(OutStream& os, RenderContext& values) override;

private:
    NodeRef<IRendererBase> m_output;
};

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_STATEMENTS_H
