#ifndef JINJA2CPP_SRC_RENDERER_H
#define JINJA2CPP_SRC_RENDERER_H

#include "engine_errors.h"
#include "expression_evaluator.h"
#include "internal_value.h"
#include "lexertk.h"
#include "markup.h"
#include "contracts.h"
#include "node_arena.h"
#include "out_stream.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "render_failure.h"
#include "span.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <new>
#include <optional>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
class IRendererBase : public ArenaNode
{
public:
    static constexpr KindRange Family{ NodeKind::ComposedBody, NodeKind::OutputCheckStmt };
    using FamilyOwner = IRendererBase;

    IRendererBase() = default;
    IRendererBase(const IRendererBase&) = delete;
    IRendererBase& operator=(const IRendererBase&) = delete;
    IRendererBase& operator=(IRendererBase&&) = delete;
    virtual void Render(OutStream& os, RenderContext& values) = 0;
protected:
    // Only the arena moves a node, when it seals the tree into one buffer
    IRendererBase(IRendererBase&&) = default;
    // Nothing destroys a node through its base: the arena destroys only the nodes that own
    // something, each as its own class, and leaves the others (0118 P5b). An imported
    // module's renderer is made with make_shared, which destroys it as its own class
    ~IRendererBase() = default;
};

// A renderer made during a render (an included or parent template); parse-tree renderers are
// NodeRefs into their template's arena
using RendererPtr = std::shared_ptr<IRendererBase>;

// A body: the arena keeps its children right after the node (NodeArena::MakeWithItems), so
// rendering it reads no separate list, and after them where each child's tag starts in the
// template's source, which only an error reads
// What a node of a body is as a piece of generate()'s output (RenderOptions::writeEachPiece): a statement,
// whose own bodies make its pieces; output Jinja2 evaluates at run time, a piece of its own even when empty;
// or output Jinja2's compiler folds into one string with the folded output next to it (template text and
// constant `{{ }}`, CodeGenerator.visit_Output)
enum class PieceKind : unsigned char
{
    Statement,
    Output,
    Folded
};
PieceKind PieceOf(NodeRef<IRendererBase> node, RenderContext& values);
// Marks the output piece `node` just wrote as Markup where Jinja2's generate() yields it so (docs/tasks/0493)
void MarkOutputPiece(NodeRef<IRendererBase> node, OutStream& os, RenderContext& values);

class ComposedRenderer final : public IRendererBase
{
public:
    static constexpr NodeKind Kind = NodeKind::ComposedBody;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs.All(Children());
    }

    using Child = NodeRef<IRendererBase>;

    explicit ComposedRenderer(std::uint32_t count)
        : m_count(count)
    {
    }

    void Render(OutStream& os, RenderContext& values) override
    {
        // Every statement body: nested blocks recurse through here. A render that writes each piece
        // (RenderOptions::writeEachPiece) takes the check's slow path (EachPieceScope), so the usual
        // render tests nothing more
        if (CheckStackTookSlowPath() && os.WritesEachPiece())
        {
            RenderEachPiece(os, values);
            return;
        }
        RenderNodes<false>(os, values);
    }

    [[nodiscard]] Span<const Child> Children() const
    {
        // NodeArena::MakeWithItems put them one past this node
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): NodeArena::MakeWithItems put the children one past this node
        return { std::launder(reinterpret_cast<const Child*>(this + 1)), m_count };
    }

private:
    JINJA2CPP_NOINLINE
    void RenderEachPiece(OutStream& os, RenderContext& values)
    {
        RenderNodes<true>(os, values);
    }

    template<bool flushEach>
    void RenderNodes(OutStream& os, RenderContext& values) // NOLINT(readability-function-cognitive-complexity): score 30, kept whole (task 0600)
    {
        const auto& nodes = values.Nodes();
        const auto children = Children();
        const auto* const end = children.data() + children.size();
        const auto* child = children.data();
        // An error gets the location of the statement it came out of here, unless a body in
        // that statement gave it one (docs/api-2.0.md, 2.1 rule 8). Table-based unwinding: the
        // try costs nothing until something throws, and the handler needs nothing the loop
        // does not keep anyway
        bool failed = false;
        // flushEach: what the node rendered last is (PieceOf)
        [[maybe_unused]] PieceKind piece = PieceKind::Statement;
        try
        {
            for (; child != end; ++child)
            {
                if constexpr (flushEach)
                {
                    piece = child == children.data() ? PieceOf(*child, values) : piece;
                }
                nodes[*child].Render(os, values);
                if constexpr (flushEach)
                {
                    // Each node's output is a piece of its own, but a run of folded output is one. After a
                    // break or continue nothing renders the next node, so nothing asks how it folds
                    const auto next = child + 1 != end && !values.HasLoopControl() ? PieceOf(child[1], values) : PieceKind::Statement;
                    if (piece != PieceKind::Folded || next != PieceKind::Folded)
                    {
                        if (piece == PieceKind::Statement)
                        {
                            os.FlushStatement();
                        }
                        else
                        {
                            if (piece == PieceKind::Output)
                            {
                                MarkOutputPiece(*child, os, values);
                            }
                            os.FlushPiece();
                        }
                    }
                    piece = next;
                }
                if (values.HasLoopControl())
                {
                    return;
                }
            }
        }
        catch (...)
        {
            // Thrown on once the handler is left (ThrowRenderFailure). A flag, not the
            // exception_ptr itself: a local that needs destroying would cost every body
            detail::KeepRenderFailure();
            failed = true;
        }
        if (failed)
        {
            detail::ThrowRenderFailure(values.Nodes(), child, OffsetOf(child, end));
        }
    }

    // Where the tag of `child` starts in the source: the offsets follow the children, last
    // child first, so that the end of the children finds them
    static std::uint32_t OffsetOf(const Child* child, const Child* end)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the offsets follow the children in the same allocation
        const auto* offsets = std::launder(reinterpret_cast<const std::uint32_t*>(end));
        return offsets[end - child - 1];
    }

    std::uint32_t m_count;
};

class RawTextRenderer final : public IRendererBase
{
public:
    static constexpr NodeKind Kind = NodeKind::RawText;
    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    void VisitRefs(detail::RefChecker& /*refs*/) const {}

    // The text lives in the template's source, or in a converted copy the template keeps
    // with it
    RawTextRenderer(const void* ptr, size_t len)
        : m_ptr(ptr)
        , m_length(len)
        , m_isLong(len >= OutStream::LongLength)
    {
    }

    void Render(OutStream& os, RenderContext&) override
    {
        if (m_isLong)
        {
            os.WriteLong(m_ptr, m_length);
        }
        else
        {
            os.WriteBuffer(m_ptr, m_length);
        }
    }
private:
    const void* m_ptr{};
    size_t m_length{};
    bool m_isLong = false;
};

class ExpressionRenderer : public IRendererBase
{
public:
    static constexpr NodeKind Kind = NodeKind::ExprRenderer;
    static bool MatchesKind(NodeKind kind)
    {
        return kind == NodeKind::ExprRenderer || kind == NodeKind::FinalizedExprRenderer || kind == NodeKind::StaticExprRenderer || kind == NodeKind::FoldedExprRenderer || kind == NodeKind::FoldedByChoiceExprRenderer;
    }
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expression);
    }

    explicit ExpressionRenderer(NodeRef<Expression> expr)
        : m_expression(expr)
    {
    }
    ExpressionRenderer(const ExpressionRenderer&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    ExpressionRenderer(ExpressionRenderer&&) = default;
    ExpressionRenderer& operator=(const ExpressionRenderer&) = delete;
    ExpressionRenderer& operator=(ExpressionRenderer&&) = delete;

    void Render(OutStream& os, RenderContext& values) override { values.Nodes()[m_expression].Render(os, values); }

protected:
    // FinalizedExpressionRenderer derives from it
    ~ExpressionRenderer() = default;

    NodeRef<Expression> m_expression;
};

// finalize(value), finalize being Settings::finalize as a callable
inline InternalValue CallFinalize(const InternalValue& finalize, InternalValue value, RenderContext& values)
{
    CallParams params;
    params.posParams.push_back(std::move(value));
    return GetIf<Callable>(&finalize)->GetExpressionCallable()(params, values);
}

// `{{ ... }}` when Settings::finalize is set: only such templates pay for the callable.
// Jinja2 writes escape(finalize(value)), escaped by the output setting, for a value it
// evaluates at run time, and str(finalize(escape(value))), escaped by the static setting, for
// a value it folds (CodeGenerator._output_child_to_const, docs/tasks/0288)
class FinalizedExpressionRenderer final : public ExpressionRenderer
{
public:
    static constexpr NodeKind Kind = NodeKind::FinalizedExprRenderer;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    // How Jinja2 folds the value: always, never, or by the side a foldable test picks
    // (Expression::IsFoldableAt)
    enum class Fold
    {
        Never,
        Always,
        ByChoice
    };

    // finalize: Settings::finalize as a callable
    FinalizedExpressionRenderer(NodeRef<Expression> expr, InternalValue finalize, Fold fold)
        : ExpressionRenderer(expr)
        , m_finalize(std::move(finalize))
        , m_finalFold(fold)
    {
    }

    // Whether Jinja2 folds the value at compile time
    [[nodiscard]] bool FoldsAt(RenderContext& values) const
    {
        return m_finalFold == Fold::Always || (m_finalFold == Fold::ByChoice && values.Nodes()[m_expression].IsFoldableAt(values));
    }

    void Render(OutStream& os, RenderContext& values) override
    {
        const bool isFolded = FoldsAt(values);
        auto value = values.Nodes()[m_expression].Evaluate(values);
        if (isFolded && values.IsStaticAutoescape())
        {
            // Jinja2 evaluates the value at run time when finalizing its escaped form raises
            // (CodeGenerator.visit_Output, docs/tasks/0292)
            if (auto folded = TryFinalize(MarkupEscape(value, values.GetRendererCallback()), values))
            {
                os.WriteValue(*folded);
                return;
            }
        }
        else if (isFolded)
        {
            os.WriteValue(Finalize(std::move(value), values));
            return;
        }
        WriteOutput(os, Finalize(std::move(value), values), values);
    }

private:
    InternalValue Finalize(InternalValue value, RenderContext& values) const
    {
        // Jinja2 hands finalize the undefined object itself. A host Value cannot hold one, so
        // the callable gets its str(): empty, DebugUndefined's text, or StrictUndefined's error
        // (docs/tasks/0293)
        if (GetIf<UndefinedValue>(&value))
        {
            value = TextValue(value, values.GetRendererCallback());
        }
        return CallFinalize(m_finalize, std::move(value), values);
    }

    // Finalize, or nothing when the callable raises an error of its own or of its call, as
    // Jinja2's `except Exception` around the fold does. A host object's callable (a Python
    // function through the module) throws its own exception rather than a HostCallableFailure
    // (host_object.h); a limit, the recursion guard, an allocation failure and a host error marked
    // unrecoverable (Python's KeyboardInterrupt, SystemExit) still end the render
    std::optional<InternalValue> TryFinalize(InternalValue value, RenderContext& values) const
    {
        try
        {
            return Finalize(std::move(value), values);
        }
        catch (const detail::HostUnrecoverableError&)
        {
            throw;
        }
        catch (const detail::HostCallableFailure&)
        {
            return std::nullopt;
        }
        catch (const std::bad_alloc&)
        {
            throw;
        }
        catch (const ResourceLimitError&)
        {
            throw;
        }
        catch (const RecursionLimitError&)
        {
            throw;
        }
        catch (const std::exception&)
        {
            return std::nullopt;
        }
    }

    InternalValue m_finalize;
    Fold m_finalFold;
};

// `{{ ... }}` of a value Jinja2 folds, in volatile code (RenderContext::IsVolatileAutoescape):
// Jinja2 escapes the folded value by the setting the code is compiled under, not by the
// runtime one the rest of the output follows (docs/tasks/0216)
class StaticOutputRenderer final : public ExpressionRenderer
{
public:
    static constexpr NodeKind Kind = NodeKind::StaticExprRenderer;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    // byChoice: the value folds only by the side a foldable test picks (Expression::IsFoldableAt)
    StaticOutputRenderer(NodeRef<Expression> expr, bool byChoice)
        : ExpressionRenderer(expr)
        , m_byChoice(byChoice)
    {
    }

    // Whether Jinja2 folds the value at compile time
    [[nodiscard]] bool FoldsAt(RenderContext& values) const { return !m_byChoice || values.Nodes()[m_expression].IsFoldableAt(values); }

    void Render(OutStream& os, RenderContext& values) override
    {
        if (!FoldsAt(values))
        {
            values.Nodes()[m_expression].Render(os, values);
            return;
        }
        const OutputAutoescapeGuard autoescapeGuard(values, values.IsStaticAutoescape());
        values.Nodes()[m_expression].Render(os, values);
    }

private:
    bool m_byChoice;
};

// `{{ ... }}` of a value Jinja2's compiler folds into the text around it (CodeGenerator.visit_Output): a
// constant, or with byChoice one by the side a foldable test picks (Expression::IsFoldableAt). It renders as
// an ExpressionRenderer; only a render that writes each piece asks how it folds (generate()'s pieces,
// PieceOf). A kind of its own for each, so that no `{{ }}` grows a field for it (docs/tasks/0505)
template<bool byChoice>
class FoldedOutputRenderer final : public ExpressionRenderer
{
public:
    static constexpr NodeKind Kind = byChoice ? NodeKind::FoldedByChoiceExprRenderer : NodeKind::FoldedExprRenderer;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    explicit FoldedOutputRenderer(NodeRef<Expression> expr)
        : ExpressionRenderer(expr)
    {
    }

    // Whether Jinja2 folds the value at compile time, which takes evaluating it (OutputFoldsAt). Volatile code
    // makes a folded value a StaticOutputRenderer, so what is left there does not fold
    [[nodiscard]] bool FoldsAt(RenderContext& values) const
    {
        return !values.IsVolatileAutoescape() && OutputFoldsAt(values, m_expression, byChoice, this);
    }

    // The value FoldsAt evaluated, when it just asked; otherwise the expression renders itself, as a tail call that
    // keeps no value on this frame (docs/tasks/0579)
    void Render(OutStream& os, RenderContext& values) override
    {
        if (values.KeptFoldedValue(this))
        {
            RenderKeptValue(os, values);
            return;
        }
        ExpressionRenderer::Render(os, values);
    }

private:
    JINJA2CPP_COLD_INLINE void RenderKeptValue(OutStream& os, RenderContext& values)
    {
        if (auto value = values.TakeFoldedValue(this))
        {
            WriteOutput(os, *value, values);
        }
    }
};
using FoldedExpressionRenderer = FoldedOutputRenderer<false>;
using FoldedByChoiceRenderer = FoldedOutputRenderer<true>;

// Template text in volatile code (RenderContext::IsVolatileAutoescape) when Settings::finalize
// is set. Jinja2 cannot fold the text there, so it writes
// (escape if autoescape else str)(finalize((Markup if autoescape else identity)(text))) at run
// time, by the runtime setting (CodeGenerator.visit_TemplateData, docs/tasks/0369). Elsewhere
// the text is a RawTextRenderer and never meets finalize
class FinalizedTextRenderer final : public IRendererBase
{
public:
    static constexpr NodeKind Kind = NodeKind::FinalizedText;
    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    void VisitRefs(detail::RefChecker& /*refs*/) const {}

    // text: the template text as a string of the template's character type; finalize:
    // Settings::finalize as a callable
    FinalizedTextRenderer(InternalValue text, InternalValue finalize)
        : m_text(std::move(text))
        , m_finalize(std::move(finalize))
    {
    }

    void Render(OutStream& os, RenderContext& values) override
    {
        InternalValue text = m_text;
        text.SetMarkup(values.IsOutputAutoescape());
        WriteOutput(os, CallFinalize(m_finalize, std::move(text), values), values);
    }

private:
    InternalValue m_text;
    InternalValue m_finalize;
};

// MakeExpressionRenderer of a value that may fold: one Settings::finalize finalizes, one in volatile code, or
// one the parser found may fold (mayFold). Out of line, so that the usual `{{ }}` pays nothing for it
JINJA2CPP_NOINLINE inline NodeRef<IRendererBase> MakeFoldingExpressionRenderer(NodeArena& nodes, NodeRef<Expression> expr, const InternalValue& finalize, bool isVolatile)
{
    const auto fold = nodes[expr].PrepareFold(nodes);
    if (GetIf<Callable>(&finalize))
    {
        using Fold = FinalizedExpressionRenderer::Fold;
        return nodes.Make<FinalizedExpressionRenderer>(expr, finalize, fold == FoldAlways ? Fold::Always : (fold == FoldByChoice ? Fold::ByChoice : Fold::Never));
    }
    if (fold == 0)
    {
        return nodes.Make<ExpressionRenderer>(expr);
    }
    if (isVolatile)
    {
        return nodes.Make<StaticOutputRenderer>(expr, fold == FoldByChoice);
    }
    // Its fold only says how generate() splits the output
    if (fold == FoldByChoice)
    {
        return nodes.Make<FoldedByChoiceRenderer>(expr);
    }
    return nodes.Make<FoldedExpressionRenderer>(expr);
}

// finalize: Settings::finalize as a callable, or undefined. isVolatile: in volatile code
// (RenderContext::IsVolatileAutoescape), where a folded value is a StaticOutputRenderer. mayFold: false when
// the parser knows the expression does not fold (ExpressionParser::m_foldChoice)
inline NodeRef<IRendererBase> MakeExpressionRenderer(NodeArena& nodes, NodeRef<Expression> expr, const InternalValue& finalize, bool isVolatile = false, bool mayFold = false)
{
    if (mayFold || isVolatile || GetIf<Callable>(&finalize))
    {
        return MakeFoldingExpressionRenderer(nodes, expr, finalize, isVolatile);
    }
    // The parser skips the walk only where it finds nothing to fold
    JINJA2CPP_ASSERT(nodes[expr].PrepareFold(nodes) == 0);
    return nodes.Make<ExpressionRenderer>(expr);
}

inline PieceKind PieceOf(NodeRef<IRendererBase> node, RenderContext& values)
{
    const auto& nodes = values.Nodes();
    switch (nodes[node].GetKind())
    {
    case NodeKind::RawText:
        // Jinja2 folds no text in volatile code (TemplateData.as_const)
        return values.IsVolatileAutoescape() ? PieceKind::Output : PieceKind::Folded;
    case NodeKind::FinalizedText:
    // A filter block and a call block write one value, the filtered output or the macro's (an empty one too)
    case NodeKind::FilterStmt:
    case NodeKind::MacroCallStmt:
    // A value Jinja2 evaluates at run time
    case NodeKind::ExprRenderer:
        return PieceKind::Output;
    case NodeKind::FoldedExprRenderer:
        return nodes[nodes.As<FoldedExpressionRenderer>(node)].FoldsAt(values) ? PieceKind::Folded : PieceKind::Output;
    case NodeKind::FoldedByChoiceExprRenderer:
        return nodes[nodes.As<FoldedByChoiceRenderer>(node)].FoldsAt(values) ? PieceKind::Folded : PieceKind::Output;
    case NodeKind::FinalizedExprRenderer:
        return nodes[nodes.As<FinalizedExpressionRenderer>(node)].FoldsAt(values) ? PieceKind::Folded : PieceKind::Output;
    case NodeKind::StaticExprRenderer:
        return nodes[nodes.As<StaticOutputRenderer>(node)].FoldsAt(values) ? PieceKind::Folded : PieceKind::Output;
    default:
        return PieceKind::Statement;
    }
}

inline void MarkOutputPiece(NodeRef<IRendererBase> node, OutStream& os, RenderContext& values)
{
    switch (values.Nodes()[node].GetKind())
    {
    case NodeKind::FilterStmt:
    case NodeKind::MacroCallStmt:
        // Jinja2 yields the filter's or the call's result as it is: the statement marks it
        return;
    default:
        // escape(value) under autoescape, str(value) without; in volatile code text too, by the runtime setting
        os.MarkPiece(values.IsOutputAutoescape());
        return;
    }
}
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_RENDERER_H
