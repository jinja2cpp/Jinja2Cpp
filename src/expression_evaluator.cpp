#include "expression_evaluator.h"
#include "host_call_context.h"

#include "call_stop.h"
#include "engine_errors.h"
#include "filters.h"
#include "generation_tracker.h"
#include "host_object.h"
#include "internal_value.h"
#include "lookup_result.h"
#include "loop_attr.h"
#include "markup.h"
#include "node_arena.h"
#include "out_stream.h"
#include "python_format.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "sandbox_policy.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"
#include "template_dict.h"
#include "testers.h"
#include "undefined.h"
#include "value_methods.h"
#include "value_visitors.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/sandbox_policy.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/value.h>

#include <algorithm>
#include <array>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std::string_literals;

namespace jinja2
{
inline namespace v2
{

// Out of line, so that the paths without autoescape stay small
void WriteEscaped(OutStream& stream, const InternalValue& val, IRendererCallback* callback)
{
    // The escape buffer is the thread's: a sink called while the stream still holds the escaped text could render, and
    // escape, into it. Prompt mode neutralizes instead (MarkupEscape)
    const auto view = callback->IsWideTarget() || stream.ReachesSink() || callback->IsPromptMode() ? std::nullopt : AsStringView<char>(val);
    if (view && view->size() <= detail::maxBufferedHtmlEscape)
    {
        auto escaped = detail::EscapeHtmlToBuffer(*view);
        stream.WriteBuffer(escaped.data(), escaped.size());
        return;
    }
    // A bool or a number prints letters, digits, signs and dots, none of which escapes: written as it is, where its
    // str() was made, escaped and made again (`{{ loop.index }}` under autoescape; docs/tasks/0674). Prompt mode
    // neutralizes text by its own patterns and keeps the general path
    if (const auto kind = val.Kind(); (kind == ValueKind::Int || kind == ValueKind::Double || kind == ValueKind::Bool) && !callback->IsPromptMode())
    {
        stream.WriteValue(val);
        return;
    }
    stream.WriteValue(MarkupEscape(val, callback));
}

void ExpressionEvaluatorBase::Render(OutStream& stream, RenderContext& values)
{
    WriteOutput(stream, Evaluate(values), values);
}

InternalValue FullExpressionEvaluator::Evaluate(RenderContext& values)
{
    CheckStack();
    if (!m_expression)
    {
        return InternalValue();
    }

    // Python evaluates the condition first, then only the branch it picks
    if (m_tester && !values.Nodes()[m_tester].Evaluate(values))
    {
        return values.Nodes()[m_tester].EvaluateAltValue(values);
    }

    return values.Nodes()[m_expression].Evaluate(values);
}

namespace
{
// Out of line: inlined into a final class's Render, the value's temporaries cost every
// render of a plain expression a larger frame
JINJA2CPP_NOINLINE_INLINE void RenderEvaluated(Expression& expr, OutStream& stream, RenderContext& values)
{
    expr.Expression::Render(stream, values);
}
} // namespace

void FullExpressionEvaluator::Render(OutStream& stream, RenderContext& values)
{
    if (!m_tester)
    {
        values.Nodes()[m_expression].Render(stream, values);
    }
    else if (m_expression && values.Nodes()[m_tester].GetAltValue())
    {
        // The branch the condition picks renders itself, a variable without a copy
        CheckStack();
        if (values.Nodes()[m_tester].Evaluate(values))
        {
            values.Nodes()[m_expression].Render(stream, values);
        }
        else
        {
            values.Nodes()[values.Nodes()[m_tester].GetAltValue()].Render(stream, values);
        }
    }
    else
    {
        RenderEvaluated(*this, stream, values);
    }
}

#ifdef JINJA2CPP_CHECK_SLOTS
namespace
{
// A name read from its slot must be what a lookup by name finds: the resolver kept every
// store of the name, every frame and every view in mind, or this aborts with the name
JINJA2CPP_NOINLINE_INLINE void CheckSlotRead(RenderContext& values, const HashedName& name, LookupResult fromSlot)
{
    const auto byName = values.FindValue(name);
    if (!byName.IsSame(fromSlot))
    {
        std::fprintf(stderr, "jinja2cpp: the slot of '%.*s' differs from its lookup by name\n", static_cast<int>(name.name.size()), name.name.data());
        std::abort();
    }
}
} // namespace
#endif

LookupResult ValueRefExpression::ReadSlot(RenderContext& values) const
{
    const auto value = values.ReadSlot(m_slot, m_unit);
#ifdef JINJA2CPP_CHECK_SLOTS
    if (value)
    {
        CheckSlotRead(values, GetHashedName(values.Nodes()), value);
    }
#endif
    return value;
}

LookupResult ValueRefExpression::EvaluateRef(RenderContext& values)
{
    if (!m_slot.IsDynamic())
    {
        if (const auto value = ReadSlot(values))
        {
            return value;
        }
    }
    return FindByName(values);
}

bool RenderContext::IsPassedOver(const HashedName& name) const
{
    bool isPassed = true;
    VisitScopes(
        *this,
        [this, &name, &isPassed](const InternalValueMap* scope, size_t depth) {
            const auto* p = FindIn(*scope, name);
            if (p)
            {
                isPassed = IsPassedOverAt(depth, p->second, name.hash);
            }
            return p != nullptr;
        },
        [&name, &isPassed](const FrameView& view, size_t /*depth*/) {
            const bool isFound = FindInView(view, name) != view.names.size();
            isPassed = isPassed && !isFound;
            return isFound;
        });
    return isPassed;
}

void RenderContext::BindFromBelow(ScopeRef& scope, Span<const SlotName> names)
{
    for (const auto& slotName : names)
    {
        const HashedName name{ Nodes().Text(slotName.name), slotName.hash };
        if (scope.Map().find(name) != scope.Map().end())
        {
            continue;
        }
        const auto found = FindValue(name);
        InternalValue value = found ? InternalValue(*found) : MakeUndefined(*this, std::string(name.name));
        // A copy of no value, Jinja2's `missing`, is one too: an include passes over it (docs/tasks/0668)
        if (auto* undefined = GetIf<UndefinedValue>(&value))
        {
            // Also of an alias of a chain's template, which is in no scope (BindChainAliases, docs/tasks/0672)
            undefined->atEntry = !found || IsEntryBinding(*undefined, name.hash) || IsPassedOver(name);
            undefined->entryHash = static_cast<std::uint32_t>(name.hash);
            if (undefined->atEntry)
            {
                SetHasEntryBindings();
            }
        }
        scope.ForName(name) = std::move(value);
    }
}

JINJA2CPP_NOINLINE LookupResult ValueRefExpression::FindByName(RenderContext& values) const
{
    return values.FindValueCached(values.Nodes().KeyOf(m_valueName), m_cacheSlot, [this, &values] { return GetHashedName(values.Nodes()); });
}

// A value read in place needs none on the stack, nor the canary that one brings (docs/tasks/0454)
void ValueRefExpression::Render(OutStream& stream, RenderContext& values)
{
    if (const auto value = EvaluateRef(values))
    {
        WriteOutput(stream, *value, values);
        return;
    }
    RenderEvaluated(*this, stream, values);
}

void ConstantExpression::Render(OutStream& stream, RenderContext& values)
{
    WriteOutput(stream, m_constant, values);
}

void ScalarConstantExpression::Render(OutStream& stream, RenderContext& values)
{
    WriteOutput(stream, m_constant.Get(), values);
}

InternalValue ValueRefExpression::Evaluate(RenderContext& values)
{
    // EvaluateRef's steps spelled out, so that the lookup by name inlines here as before
    if (!m_slot.IsDynamic())
    {
        if (const auto value = ReadSlot(values))
        {
            return *value;
        }
    }
    if (const auto value = values.FindValueCached(values.Nodes().KeyOf(m_valueName), m_cacheSlot, [this, &values] { return GetHashedName(values.Nodes()); }))
    {
        return *value;
    }

    InternalValue result;
    MakeMissing(result, values);
    return result;
}

JINJA2CPP_NOINLINE void ValueRefExpression::MakeMissing(InternalValue& result, RenderContext& values) const
{
    result = MakeUndefined(values, std::string(GetName(values.Nodes())));
}

LookupResult SelfRefExpression::EvaluateRef(RenderContext& values)
{
    // Short enough for the string's own buffer: no allocation
    const std::string self = "self";
    return values.FindSelf(self);
}

InternalValue SelfRefExpression::Evaluate(RenderContext& values)
{
    const std::string self = "self";
    if (const auto value = values.FindSelf(self))
    {
        return *value;
    }

    return MakeUndefined(values, self);
}

namespace
{
// A missing attribute: an undefined that knows where it came from, out of line
JINJA2CPP_NOINLINE_INLINE void MakeMissingAttr(InternalValue& result, const InternalValue& cur, const std::string& attrName, RenderContext& values)
{
    if (!GetUndefinedInfo(result))
    {
        result = MakeUndefined(&values, cur, InternalValue(attrName));
    }
}
} // namespace

void SubscriptExpression::AddIndex(const NodeArena& nodes, NodeRef<Expression> value, std::string attrName)
{
    Index idx;
    idx.expr = value;
    idx.isAttr = !attrName.empty();
    idx.maybeMethod = idx.isAttr && methods::IsMethodName(attrName);
    // A map's __class__ is its class, not an item (docs/tasks/0476)
    idx.maybeDictMethod = idx.maybeMethod && (methods::IsDictMethodName(attrName) || attrName == "__class__" || attrName == "__mro__" || attrName == "__bases__" || attrName == "mro");
    // x.name of a map is then no plain item lookup either: the policy is asked first
    idx.sandboxed = detail::t_parseLimits.sandboxed;
    idx.maybeDictMethod = idx.maybeDictMethod || (idx.sandboxed && idx.isAttr);
    if (m_subscriptExprs.empty())
    {
        m_firstIndexIsPure = idx.isAttr || nodes[idx.expr].IsPure(nodes);
    }
    idx.attrName = std::move(attrName);
    m_subscriptExprs.push_back(std::move(idx));
}

namespace
{
// The parser builds chains of operators, postfixes and filters without recursing, so a
// foldability check that recurses through one can reach the end of the stack: such an
// expression is not folded, which leaves it to the evaluator, which reports its depth
// (docs/tasks/0216)
bool FoldWalkTooDeep()
{
    return StackNearlyExhausted();
}

std::uint8_t PrepareOperandFold(const NodeArena& nodes, NodeRef<Expression> expr)
{
    return expr ? nodes[expr].PrepareFold(nodes) : std::uint8_t{ 0 };
}

bool OperandFoldsAt(RenderContext& values, NodeRef<Expression> expr, std::uint8_t fold)
{
    return (fold & FoldAlways) != 0 || ((fold & FoldByChoice) != 0 && values.Nodes()[expr].IsFoldableAt(values));
}

// The truth of a foldable value, or nothing when evaluating it fails: Jinja2 then does not fold. What fails the
// render whenever it happens fails it here too, as in OutputFoldsAt (docs/tasks/0570)
std::optional<bool> TryFoldTruth(RenderContext& values, NodeRef<Expression> expr)
{
    try
    {
        return ConvertToBool(values.Nodes()[expr].Evaluate(values));
    }
    catch (const detail::HostUnrecoverableError&)
    {
        throw;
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
    // A filter's value error (`"abc"|abs`), as TryFoldValue and OutputFoldsAt take it
    catch (const ErrorInfo&)
    {
        return std::nullopt;
    }
    catch (const ErrorInfoW&)
    {
        return std::nullopt;
    }
}
} // namespace

bool OutputFoldsAt(RenderContext& values, NodeRef<Expression> expr, bool byChoice, const void* key)
{
    try
    {
        if (byChoice && !values.Nodes()[expr].IsFoldableAt(values))
        {
            return false;
        }
        auto value = values.Nodes()[expr].Evaluate(values);
        if (value.IsUndefined())
        {
            if (const auto* info = GetUndefinedInfo(value); info && info->policy == UndefinedPolicy::Strict)
            {
                return false;
            }
        }
        // The render writes this value next (FoldedOutputRenderer::Render)
        values.KeepFoldedValue(key, std::move(value));
        return true;
    }
    // What fails the render whenever it happens, rather than what Jinja2's as_const turns into a run-time
    // evaluation (FinalizedExpressionRenderer::TryFinalize)
    catch (const detail::HostUnrecoverableError&)
    {
        throw;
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
        return false;
    }
    catch (const ErrorInfo&)
    {
        return false;
    }
    catch (const ErrorInfoW&)
    {
        return false;
    }
}

std::uint8_t Expression::PrepareFold(const NodeArena& nodes)
{
    return IsFoldable(nodes) ? FoldAlways : 0;
}

// A node without an override folds always when PrepareFold says it folds at all
bool Expression::IsFoldableAt(RenderContext& /*values*/) const
{
    return true;
}

namespace
{
// Jinja2 folds a composite (`~`, unary operators, subscripts, slices, comparisons, tests,
// filters, literals) by folding each operand, so one that folds by a choice makes the whole
// fold by it (docs/tasks/0307). `operands(f)` calls f with each operand; a null one, an
// omitted slice part, folds. Stops at the first that does not fold: the node then never asks
// its operands IsFoldableAt
class AllOperandsFold
{
public:
    explicit AllOperandsFold(const NodeArena& nodes)
        : m_nodes(nodes)
    {
    }
    void operator()(NodeRef<Expression> expr)
    {
        if (m_fold == 0 || !expr)
        {
            return;
        }
        const auto fold = PrepareOperandFold(m_nodes, expr);
        m_fold = fold == FoldAlways ? m_fold : (fold == 0 ? std::uint8_t{ 0 } : std::uint8_t{ FoldByChoice });
    }
    [[nodiscard]] std::uint8_t Result() const { return m_fold; }

private:
    const NodeArena& m_nodes;
    std::uint8_t m_fold = FoldAlways;
};

// A literal, the common operand of a literal list or `~` chain, is told by its kind without
// a virtual call
bool OperandFoldsAt(RenderContext& values, NodeRef<Expression> expr)
{
    return !expr || values.Nodes().Is<ConstantExpression>(expr) || values.Nodes()[expr].IsFoldableAt(values);
}
} // namespace

std::uint8_t UnaryExpression::PrepareFold(const NodeArena& nodes)
{
    return FoldWalkTooDeep() ? std::uint8_t{ 0 } : PrepareOperandFold(nodes, m_expr);
}

bool UnaryExpression::IsFoldableAt(RenderContext& values) const
{
    return !FoldWalkTooDeep() && OperandFoldsAt(values, m_expr);
}

std::uint8_t IsExpression::PrepareFold(const NodeArena& nodes)
{
    return !m_foldable || FoldWalkTooDeep() ? std::uint8_t{ 0 } : PrepareOperandFold(nodes, m_value);
}

bool IsExpression::IsFoldableAt(RenderContext& values) const
{
    return m_foldable && !FoldWalkTooDeep() && OperandFoldsAt(values, m_value);
}

std::uint8_t SubscriptExpression::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    AllOperandsFold fold(nodes);
    fold(m_value);
    for (const auto& idx : m_subscriptExprs)
    {
        fold(idx.isAttr ? NodeRef<Expression>() : idx.expr);
    }
    return fold.Result();
}

bool SubscriptExpression::IsFoldableAt(RenderContext& values) const
{
    return !FoldWalkTooDeep() && OperandFoldsAt(values, m_value) && IndicesFoldAt(values);
}

bool SubscriptExpression::IndicesFoldAt(RenderContext& values) const
{
    return std::all_of(m_subscriptExprs.begin(), m_subscriptExprs.end(), [&values](const Index& idx) { return idx.isAttr || OperandFoldsAt(values, idx.expr); });
}

bool UnaryExpression::IsFoldable(const NodeArena& nodes) const
{
    return !FoldWalkTooDeep() && nodes[m_expr].IsFoldable(nodes);
}

bool IsExpression::IsFoldable(const NodeArena& nodes) const
{
    return m_foldable && !FoldWalkTooDeep() && nodes[m_value].IsFoldable(nodes);
}

bool SubscriptExpression::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    return nodes[m_value].IsFoldable(nodes) && std::all_of(m_subscriptExprs.begin(), m_subscriptExprs.end(), [&nodes](const Index& idx) { return idx.isAttr || nodes[idx.expr].IsFoldable(nodes); });
}

InternalValue SubscriptExpression::ApplyIndex(const InternalValue& cur, const Index& idx, RenderContext& values)
{
    if (idx.isAttr)
    {
        return LookupIndex(cur, idx, nullptr, values);
    }
    const InternalValue key = values.Nodes()[idx.expr].Evaluate(values);
    return LookupIndex(cur, idx, &key, values);
}

// An attribute or item of a named undefined fails unless it is chainable; a missing one is
// an undefined that knows where it came from
InternalValue SubscriptExpression::LookupIndex(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values)
{
    if (const auto* info = GetUndefinedInfo(cur))
    {
        // Jinja2's Undefined has fields, which getattr finds before __getattr__
        return UndefinedAttribute(cur, *info, idx.isAttr ? &idx.attrName : nullptr, values);
    }
    return LookupDefinedIndex(cur, idx, key, values);
}

InternalValue SubscriptExpression::LookupDefinedIndex(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values)
{
    return idx.sandboxed ? LookupSandboxed(cur, idx, key, values) : LookupPlainIndex(cur, idx, key, values);
}

JINJA2CPP_NOINLINE InternalValue SubscriptExpression::LookupSandboxed(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values)
{
    // x.name, and x["name"] of an object that has no __getitem__ in Python (loop, a cycler, a macro, a namespace)
    if (auto replacement = !key ? methods::SandboxedSyntheticAttribute(&values, cur, idx.attrName) : IsStringValue(*key) ? methods::SandboxedSyntheticAttribute(&values, cur, AsString(*key))
                                                                                                                         : std::nullopt)
    {
        return std::move(*replacement);
    }
    return LookupPlainIndex(cur, idx, key, values);
}

namespace
{
// A missing attribute or item (`key`), as MakeMissingAttr
JINJA2CPP_NOINLINE_INLINE void MakeMissingIndex(InternalValue& result, const InternalValue& cur, const std::string& attrName, const InternalValue* key, RenderContext& values)
{
    result = MakeUndefined(&values, cur, key ? *key : InternalValue(attrName));
}
} // namespace

// One returned object, so that it is constructed in the caller's storage
InternalValue SubscriptExpression::LookupPlainIndex(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values)
{
    auto result = !key ? (idx.maybeMethod ? methods::GetAttr(cur, idx.attrName, &values) : SubscriptRead(cur, idx.attrName, values))
                       : methods::GetItem(cur, *key, &values);
    if (result.IsUndefined() && !GetUndefinedInfo(result))
    {
        MakeMissingIndex(result, cur, idx.attrName, key, values);
    }
    else if (key || idx.maybeMethod)
    {
        NoteItemRead(result, cur);
    }
    return result;
}

InternalValue SubscriptExpression::EvaluateIndices(InternalValue cur, size_t first, size_t count, RenderContext& values, bool forMutation) const
{
    for (size_t n = first; n < count; ++n)
    {
        const auto& idx = m_subscriptExprs[n];
        InternalValue newVal;
        if (!forMutation)
        {
            newVal = ApplyIndex(cur, idx, values);
        }
        else
        {
            InternalValue key = idx.isAttr ? InternalValue(idx.attrName) : values.Nodes()[idx.expr].Evaluate(values);
            newVal = LookupIndex(cur, idx, idx.isAttr ? nullptr : &key, values);
            // A borrowed list or dict inside one the template owns is replaced by its own copy
            if (methods::IsContainer(newVal) && !methods::IsMutable(newVal) && methods::IsMutable(cur))
            {
                newVal = methods::MakeMutable(newVal);
                methods::StoreItem(cur, key, newVal);
            }
        }
        if (cur.ShouldExtendLifetime())
        {
            newVal.SetParentData(cur);
        }
        cur = std::move(newVal);
    }

    return cur;
}

// One returned object, as ApplyFirstIndex. `root` holds `map`
JINJA2CPP_HOT_INLINE InternalValue SubscriptExpression::ReadMapAttribute(const MapRef& map, const InternalValue& root, const Index& idx, RenderContext& values)
{
    auto result = SubscriptRead(map, root, idx.attrName, values);
    if (result.IsUndefined())
    {
        MakeMissingAttr(result, root, idx.attrName, values);
    }
    if (root.ShouldExtendLifetime())
    {
        result.SetParentData(root);
    }
    return result;
}

InternalValue SubscriptExpression::Evaluate(RenderContext& values)
{
    CheckStack();
    const auto root = m_firstIndexIsPure ? values.Nodes()[m_value].EvaluateRef(values) : LookupResult();
    if (!root)
    {
        return EvaluateIndices(values.Nodes()[m_value].Evaluate(values), 0, m_subscriptExprs.size(), values, false);
    }
    // The first index is applied to the variable in place, without copying it
    if (m_subscriptExprs.size() == 1)
    {
        // x.name of a mapping, the common case, straight to the map's lookup (docs/tasks/0154)
        const auto& idx = m_subscriptExprs[0];
        if (idx.isAttr && !idx.maybeDictMethod)
        {
            if (const auto map = AsMap(*root))
            {
                return ReadMapAttribute(*map, *root, idx, values);
            }
        }
        return ApplyFirstIndex(*root, values);
    }
    return EvaluateIndices(ApplyFirstIndex(*root, values), 1, m_subscriptExprs.size(), values, false);
}

InternalValue SubscriptExpression::EvaluateWithValue(InternalValue value, RenderContext& values) const
{
    return EvaluateIndices(std::move(value), 0, m_subscriptExprs.size(), values, false);
}

// One returned object, so that it is constructed in the caller's storage
InternalValue SubscriptExpression::ApplyFirstIndex(const InternalValue& root, RenderContext& values) const
{
    InternalValue cur = ApplyIndex(root, m_subscriptExprs[0], values);
    if (root.ShouldExtendLifetime())
    {
        cur.SetParentData(root);
    }
    return cur;
}

InternalValue LoopAttrExpression::Evaluate(RenderContext& values)
{
    CheckStack();
    // One returned object, which GetLoopAttr fills in the caller's storage
    InternalValue value;
    bool isRead = false;
    if (const auto root = values.Nodes()[m_value].EvaluateRef(values))
    {
        const auto loop = AsMap(*root);
        isRead = loop && loop->GetLoopAttr(m_attr, value);
    }
    if (!isRead || m_subscriptExprs.size() != 1)
    {
        ReadOther(value, isRead, values);
    }
    return value;
}

// More indices after the loop's attribute, or a map that is no loop's object
JINJA2CPP_NOINLINE void LoopAttrExpression::ReadOther(InternalValue& value, bool isRead, RenderContext& values)
{
    value = isRead ? EvaluateIndices(std::move(value), 1, m_subscriptExprs.size(), values, false) : SubscriptExpression::Evaluate(values);
}

bool LoopAttrExpression::TryCallCycle(RenderContext& values, const ArenaCallParams& params, InternalValue& result) const
{
    // loop.cycle(*items) takes the general call
    if (m_attr != LoopAttr::Cycle || m_subscriptExprs.size() != 1 || params.HasUnpacking())
    {
        return false;
    }
    const auto root = values.Nodes()[m_value].EvaluateRef(values);
    const auto loop = root ? AsMap(*root) : std::nullopt;
    InternalValue index0;
    if (!loop || !loop->GetLoopAttr(LoopAttr::Index0, index0))
    {
        return false;
    }
    // As loop.cycle(...) called on a loop found by name (MakeLoopCycle)
    const auto nodes = values.Nodes();
    if (!params.kwParams.empty())
    {
        throw TemplateRuntimeError("LoopContext.cycle() got an unexpected keyword argument '" + std::string(nodes.Text(nodes[params.kwParams][0].name)) + "'");
    }
    const auto items = nodes[params.posParams];
    if (items.empty())
    {
        throw TemplateRuntimeError("no items for cycling given");
    }
    const auto idx = static_cast<size_t>(Apply<visitors::IntegerEvaluator>(index0)) % items.size();
    result = nodes[items[idx]].Evaluate(values);
    return true;
}

namespace
{
// The value of expr for a method that changes it in place: a list or dict stored in a
// variable becomes one the template owns, stored back in the variable
InternalValue EvaluateMutableRoot(NodeRef<Expression> expr, RenderContext& values)
{
    const auto nodes = values.Nodes();
    if (const auto subscript = nodes.As<SubscriptExpression>(expr))
    {
        return nodes[subscript].EvaluateMutable(values);
    }
    if (const auto ref = nodes.As<ValueRefExpression>(expr))
    {
        if (const auto slot = values.FindForWrite(std::string(nodes[ref].GetName(nodes))))
        {
            if (methods::IsContainer(*slot) && !methods::IsMutable(*slot))
            {
                *slot = methods::MakeMutable(*slot);
            }
            return *slot;
        }
    }
    return nodes[expr].Evaluate(values);
}
} // namespace

InternalValue SubscriptExpression::EvaluateReceiver(RenderContext& values, bool forMutation)
{
    auto root = forMutation ? EvaluateMutableRoot(m_value, values) : values.Nodes()[m_value].Evaluate(values);
    return EvaluateIndices(std::move(root), 0, m_subscriptExprs.size() - 1, values, forMutation);
}

InternalValue SubscriptExpression::EvaluateMutable(RenderContext& values)
{
    return EvaluateIndices(EvaluateMutableRoot(m_value, values), 0, m_subscriptExprs.size(), values, true);
}

FilteredExpression::FilteredExpression(const NodeArena& nodes, NodeRef<Expression> expression, NodeRef<ExpressionFilter> filter)
    : m_expression(expression)
    , m_filter(filter)
{
    if (const auto* constant = nodes[m_expression].GetConstant(nodes); constant && m_filter)
    {
        nodes[m_filter].SetConstantBase(nodes, *constant);
    }
}

bool FilteredExpression::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    return nodes[m_expression].IsFoldable(nodes) && nodes[m_filter].IsFoldable(nodes);
}

std::uint8_t FilteredExpression::PrepareFold(const NodeArena& nodes)
{
    // The filter and its arguments fold always or not at all (ExpressionFilter::Make)
    if (FoldWalkTooDeep() || !nodes[m_filter].IsFoldable(nodes))
    {
        return 0;
    }
    return PrepareOperandFold(nodes, m_expression);
}

bool FilteredExpression::IsFoldableAt(RenderContext& values) const
{
    return !FoldWalkTooDeep() && OperandFoldsAt(values, m_expression);
}

InternalValue FilteredExpression::Evaluate(RenderContext& values)
{
    CheckStack();
    auto origResult = values.Nodes()[m_expression].Evaluate(values);
    return values.Nodes()[m_filter].Evaluate(origResult, values);
}

InternalValue UnaryExpression::Evaluate(RenderContext& values)
{
    CheckStack();
    return EvaluateWith(values.Nodes()[m_expr].Evaluate(values));
}

InternalValue UnaryExpression::EvaluateWith(const InternalValue& value) const
{
    if (m_oper == LogicalNot)
    {
        return !ConvertToBool(value);
    }
    CheckUndefinedUse(value, UndefinedUse::Arithmetic);
    return Apply<visitors::UnaryOperation>(value, m_oper, value);
}

namespace
{
// A value no template code can change in place: copies of it are independent
bool IsImmutableScalar(const InternalValue& value)
{
    switch (value.Kind())
    {
    case ValueKind::None:
    case ValueKind::Bool:
    case ValueKind::Int:
    case ValueKind::BigInt:
    case ValueKind::Double:
        return true;
    case ValueKind::String:
        // A view is not a copy: it reads text someone else owns
        return !IsStringView(value);
    default:
        return false;
    }
}
} // namespace

BinaryExpression::BinaryExpression(const NodeArena& nodes, BinaryExpression::Operation oper, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr)
    : m_oper(oper)
    , m_leftExpr(leftExpr)
    , m_rightExpr(rightExpr)
    , m_rightByRef(nodes[rightExpr].IsPure(nodes))
{
    m_leftByRef = (m_rightByRef && nodes[m_leftExpr].IsPure(nodes)) || nodes.Is<ConstantExpression>(m_leftExpr);
}

bool BinaryExpression::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    // `and` and `or` stop at a literal left operand that decides them, as Python's do
    if (m_oper == LogicalAnd || m_oper == LogicalOr)
    {
        const auto* left = nodes[m_leftExpr].GetConstant(nodes);
        if (left && ConvertToBool(*left) == (m_oper == LogicalOr))
        {
            return true;
        }
    }
    return nodes[m_leftExpr].IsFoldable(nodes) && nodes[m_rightExpr].IsFoldable(nodes);
}

std::uint8_t BinaryExpression::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    const bool isLogical = m_oper == LogicalAnd || m_oper == LogicalOr;
    m_leftFold = PrepareOperandFold(nodes, m_leftExpr);
    m_rightFold = PrepareOperandFold(nodes, m_rightExpr);
    // As IsFoldable: a literal left operand that decides `and`/`or`, or two folded operands
    const auto* left = isLogical ? nodes[m_leftExpr].GetConstant(nodes) : nullptr;
    if ((left && ConvertToBool(*left) == (m_oper == LogicalOr)) || (m_leftFold == FoldAlways && m_rightFold == FoldAlways))
    {
        return FoldAlways;
    }
    return m_leftFold != 0 && (isLogical || m_rightFold != 0) ? FoldByChoice : 0;
}

bool BinaryExpression::IsFoldableAt(RenderContext& values) const
{
    if (FoldWalkTooDeep() || !OperandFoldsAt(values, m_leftExpr, m_leftFold))
    {
        return false;
    }
    if (m_oper == LogicalAnd || m_oper == LogicalOr)
    {
        const auto left = TryFoldTruth(values, m_leftExpr);
        if (!left)
        {
            return false;
        }
        if (*left == (m_oper == LogicalOr))
        {
            return true;
        }
    }
    return OperandFoldsAt(values, m_rightExpr, m_rightFold);
}

bool BinaryExpression::LeftFoldsAt(RenderContext& values) const
{
    return OperandFoldsAt(values, m_leftExpr, m_leftFold);
}

bool BinaryExpression::RightFoldsAt(RenderContext& values) const
{
    return OperandFoldsAt(values, m_rightExpr, m_rightFold);
}

namespace
{
// Whether the sandbox of the template being loaded intercepts `op`
bool IsIntercepted(SandboxOperator op)
{
    return (detail::t_parseLimits.interceptedOperators & SandboxOperatorBit(op)) != 0;
}

std::optional<SandboxOperator> InterceptableOperator(BinaryExpression::Operation oper)
{
    switch (oper)
    {
    case BinaryExpression::Plus:
        return SandboxOperator::Add;
    case BinaryExpression::Minus:
        return SandboxOperator::Subtract;
    case BinaryExpression::Mul:
        return SandboxOperator::Multiply;
    case BinaryExpression::Div:
        return SandboxOperator::Divide;
    case BinaryExpression::DivInteger:
        return SandboxOperator::FloorDivide;
    case BinaryExpression::Pow:
        return SandboxOperator::Power;
    case BinaryExpression::DivRemainder:
        return SandboxOperator::Modulo;
    default:
        return std::nullopt;
    }
}
} // namespace

NodeRef<Expression> UnaryExpression::Make(NodeArena& nodes, Operation oper, NodeRef<Expression> expr)
{
    const NodeRef<Expression> plain = nodes.Make<UnaryExpression>(oper, expr);
    const auto op = oper == UnaryPlus ? SandboxOperator::UnaryPlus : SandboxOperator::UnaryMinus;
    if (oper == LogicalNot || !IsIntercepted(op))
    {
        return plain;
    }
    return nodes.Make<InterceptedExpression>(op, plain);
}

InternalValue InterceptedExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    const auto& nodes = context.Nodes();
    const bool isUnary = m_op == SandboxOperator::UnaryPlus || m_op == SandboxOperator::UnaryMinus;
    CallParams params;
    if (isUnary)
    {
        params.posParams.push_back(nodes[nodes.Get<UnaryExpression>(m_operation).GetOperand()].Evaluate(context));
    }
    else
    {
        const auto& binary = nodes.Get<BinaryExpression>(m_operation);
        params.posParams.reserve(2);
        params.posParams.push_back(nodes[binary.GetLeftExpr()].Evaluate(context));
        params.posParams.push_back(nodes[binary.GetRightExpr()].Evaluate(context));
    }
    // Null only for a tree loaded with the sandbox and run by a render without one (a host that changed
    // Settings::sandboxPolicy between loads): the operator was to be judged, so it fails closed, never applied unasked
    const auto* sandbox = context.GetSandboxPolicy();
    if (!sandbox)
    {
        throw UndefinedError("an intercepted operator is used in a render without the sandbox policy it was loaded with", true);
    }
    if (auto result = sandbox->CallOperator(m_op, params, context))
    {
        return std::move(*result);
    }
    if (isUnary)
    {
        return nodes.Get<UnaryExpression>(m_operation).EvaluateWith(params.posParams[0]);
    }
    return nodes.Get<BinaryExpression>(m_operation).Apply(params.posParams[0], params.posParams[1], context);
}

NodeRef<BinaryExpression> BinaryExpression::MakePlain(NodeArena& nodes, Operation oper, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr)
{
    const auto leftOperation = nodes.As<BinaryExpression>(leftExpr);
    if (leftOperation && !nodes[leftOperation].m_leftByRef)
    {
        return nodes.Make<OperatorChainExpression>(nodes, oper, leftExpr, rightExpr);
    }
    return nodes.Make<BinaryExpression>(nodes, oper, leftExpr, rightExpr);
}

NodeRef<Expression> BinaryExpression::Make(NodeArena& nodes, Operation oper, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr)
{
    if (const auto op = InterceptableOperator(oper); op && IsIntercepted(*op))
    {
        const NodeRef<Expression> plain = MakePlain(nodes, oper, leftExpr, rightExpr);
        return nodes.Make<InterceptedExpression>(*op, plain);
    }
    if (oper == DivRemainder)
    {
        // Markup and wide literals keep the general path
        const auto* constant = nodes[leftExpr].GetConstant(nodes);
        auto format = constant ? AsStringView<char>(*constant) : std::nullopt;
        if (format && !constant->IsMarkup())
        {
            return nodes.Make<ConstFormatExpression>(nodes, leftExpr, rightExpr, std::make_unique<const CompiledPercentFormat>(std::string(*format)));
        }
    }
    const auto literal = oper == In ? nodes.As<TupleCreator>(rightExpr) : NodeRef<TupleCreator>();
    if (!literal)
    {
        return MakePlain(nodes, oper, leftExpr, rightExpr);
    }
    const auto literalItems = nodes[nodes[literal].GetItems()];
    InternalValueList items;
    items.reserve(literalItems.size());
    for (const auto item : literalItems)
    {
        const auto* constant = nodes[item].GetConstant(nodes);
        if (!constant || !IsImmutableScalar(*constant))
        {
            return MakePlain(nodes, oper, leftExpr, rightExpr);
        }
        items.push_back(*constant);
    }
    return nodes.Make<InLiteralExpression>(nodes, leftExpr, rightExpr, std::move(items));
}

template<typename F>
InternalValue BinaryExpression::WithLeft(RenderContext& context, const F& f)
{
    // A plain variable or constant is read in place when the right operand cannot change it
    if (m_leftByRef)
    {
        if (const auto leftVal = context.Nodes()[m_leftExpr].EvaluateRef(context))
        {
            return f(*leftVal);
        }
    }
    return f(context.Nodes()[m_leftExpr].Evaluate(context));
}

template<typename F>
InternalValue BinaryExpression::WithRight(RenderContext& context, const F& f)
{
    if (m_rightByRef)
    {
        if (const auto rightVal = context.Nodes()[m_rightExpr].EvaluateRef(context))
        {
            return f(*rightVal);
        }
    }
    return f(context.Nodes()[m_rightExpr].Evaluate(context));
}

InternalValue InLiteralExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    return WithLeft(context, [this](const InternalValue& leftVal) {
        // Each item compares with ==, which a StrictUndefined refuses but for itself (docs/tasks/0495)
        return InternalValue(testers::IsValueInList(leftVal, m_items));
    });
}

ConstFormatExpression::ConstFormatExpression(const NodeArena& nodes, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr, std::unique_ptr<const CompiledPercentFormat> format)
    : BinaryExpression(nodes, DivRemainder, leftExpr, rightExpr)
    , m_format(std::move(format))
{
}
ConstFormatExpression::ConstFormatExpression(ConstFormatExpression&&) noexcept = default;
ConstFormatExpression::~ConstFormatExpression() = default;

InternalValue ConstFormatExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    return WithRight(context, [this](const InternalValue& rightVal) {
        // What Apply does for a narrow string on the left: the directives check an undefined
        return InternalValue(TargetString(m_format->Format(rightVal)));
    });
}

namespace
{
// str % values is Python's printf-style formatting; the result keeps the string's width.
// Empty when the left operand is not a string
std::optional<InternalValue> ApplyPercentFormat(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context)
{
    bool isWide = false;
    bool isString = ApplyStringConverter(leftVal, [&isWide](auto str) {
        isWide = sizeof(str[0]) != sizeof(char);
        return true;
    });
    if (!isString)
    {
        return std::nullopt;
    }

    // Markup % args escapes what the arguments convert to and stays Markup
    bool markup = leftVal.IsMarkup();
    const auto* prompt = markup ? context.GetRendererCallback()->GetPromptEscaper() : nullptr;
    auto narrow = AsStringView<char>(leftVal);
    auto formatted = narrow ? PythonPercentFormat(*narrow, rightVal, markup, prompt)
                            : PythonPercentFormat(ApplyStringConverter(leftVal, [](auto str) { return ConvertString<std::string>(str); }), rightVal, markup, prompt);
    InternalValue formattedVal = isWide ? TargetString(ConvertString<std::wstring>(formatted)) : TargetString(std::move(formatted)); // NOLINT(performance-move-const-arg): a real move into the variant (clang-tidy misreads the converting constructor), task 0600
    formattedVal.SetMarkup(leftVal.IsMarkup());
    return formattedVal;
}

} // namespace

namespace
{
// Python's Undefined has no ordering or arithmetic (its __lt__ and __add__ raise), so an
// undefined operand of one is an UndefinedError rather than a TypeError (docs/tasks/0297)
void CheckUndefinedOperands(BinaryExpression::Operation oper, const InternalValue& leftVal, const InternalValue& rightVal)
{
    if (oper != BinaryExpression::LogicalEq && oper != BinaryExpression::LogicalNe)
    {
        CheckUndefinedUse(leftVal, UndefinedUse::Arithmetic);
        CheckUndefinedUse(rightVal, UndefinedUse::Arithmetic);
    }
}

// The comparison and arithmetic operators on values that are not both numbers
namespace
{
// Markup * n is str.__mul__(n) (MarkupSafe 3), which takes an index only: anything else is a TypeError naming its
// type, not the "can't multiply sequence" of str * x. An undefined count fails as its own use does (docs/tasks/0475)
void CheckMarkupRepeatCount(const InternalValue& count)
{
    switch (count.Kind())
    {
    case ValueKind::Int:
    case ValueKind::BigInt:
    case ValueKind::Bool:
    case ValueKind::Undefined:
    case ValueKind::HostValue:
        return;
    default:
        break;
    }
    throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, std::string("'") + visitors::PythonTypeName(count) + "' object cannot be interpreted as an integer");
}
} // namespace

InternalValue ApplyMathOperation(BinaryExpression::Operation oper, const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context)
{
    // Markup + str escapes the other operand, Markup * n stays Markup
    if (oper == BinaryExpression::Plus && (leftVal.IsMarkup() || rightVal.IsMarkup()) && IsStringValue(leftVal) && IsStringValue(rightVal))
    {
        auto* callback = context.GetRendererCallback();
        InternalValue result = Apply2<visitors::BinaryMathOperation>(MarkupEscape(leftVal, callback), MarkupEscape(rightVal, callback), oper);
        result.SetMarkup();
        return result;
    }
    if (oper == BinaryExpression::Mul && (leftVal.IsMarkup() || rightVal.IsMarkup()))
    {
        // `host * Markup` asks the host first, as Python calls x.__mul__; `Markup * host` raises before the host is asked
        if (rightVal.IsMarkup() && !leftVal.IsMarkup())
        {
            if (const auto* leftHost = GetHostObject(leftVal))
            {
                if (auto hostResult = host::Operate(HostOperator::Multiply, leftHost, leftVal, nullptr, rightVal))
                {
                    return std::move(*hostResult);
                }
            }
        }
        CheckMarkupRepeatCount(leftVal.IsMarkup() ? rightVal : leftVal);
    }
    InternalValue result = Apply2<visitors::BinaryMathOperation>(leftVal, rightVal, oper);
    if (oper == BinaryExpression::Mul && (leftVal.IsMarkup() || rightVal.IsMarkup()))
    {
        result.SetMarkup(IsStringValue(result));
    }
    return result;
}

// The operands of a `~` chain as one string of the template's width, built once
template<typename CharT>
InternalValue JoinAsStrings(Span<const LookupResult> values)
{
    // Strings of the template's width are copied into the result, allocated once (docs/tasks/0151)
    size_t size = 0;
    bool allText = true;
    for (const auto& value : values)
    {
        if (const auto text = AsStringView<CharT>(*value))
        {
            size += text->size();
        }
        else
        {
            allText = false;
        }
    }
    if (allText)
    {
        CheckSequenceSize(size, "a string");
        return InternalValue::MakeText<CharT>(size, [&values](Span<CharT> chars) {
            auto out = chars.begin();
            for (const auto& value : values)
            {
                const auto text = *AsStringView<CharT>(*value);
                out = std::copy(text.begin(), text.end(), out);
            }
        });
    }

    // The others are rendered straight onto the text before them
    CheckSequenceSize(size, "a string");
    std::basic_string<CharT> result;
    result.reserve(size);
    for (const auto& value : values)
    {
        Apply<visitors::ValueRenderer<CharT>>(*value, result);
        CheckSequenceSize(result.size(), "a string");
    }
    return InternalValue(TargetString(std::move(result)));
}

// Kept out of line so that the plain join stays small
JINJA2CPP_NOINLINE_INLINE InternalValue MarkupJoin(Span<const LookupResult> values, RenderContext& context)
{
    auto* callback = context.GetRendererCallback();
    SmallVector<InternalValue, 4> escaped;
    SmallVector<LookupResult, 4> parts;
    escaped.reserve(values.size());
    for (const auto& value : values)
    {
        parts.emplace_back(escaped.emplace_back(MarkupEscape(*value, callback)));
    }
    InternalValue result = callback->IsWideTarget() ? JoinAsStrings<wchar_t>(parts) : JoinAsStrings<char>(parts);
    result.SetMarkup();
    return result;
}
} // namespace

JINJA2CPP_HOT_INLINE InternalValue BinaryExpression::ApplyToDefined(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const
{
    CheckUndefinedUse(rightVal, UndefinedUse::Operator);

    switch (m_oper)
    {
    case jinja2::BinaryExpression::LogicalEq:
    case jinja2::BinaryExpression::LogicalNe:
    case jinja2::BinaryExpression::LogicalGt:
    case jinja2::BinaryExpression::LogicalLt:
    case jinja2::BinaryExpression::LogicalGe:
    case jinja2::BinaryExpression::LogicalLe:
    case jinja2::BinaryExpression::Plus:
    case jinja2::BinaryExpression::Minus:
    case jinja2::BinaryExpression::Mul:
    case jinja2::BinaryExpression::Div:
    case jinja2::BinaryExpression::DivRemainder:
    case jinja2::BinaryExpression::DivInteger:
    case jinja2::BinaryExpression::Pow:
        CheckUndefinedOperands(m_oper, leftVal, rightVal);
        return ApplyMathOperation(m_oper, leftVal, rightVal, context);
    case jinja2::BinaryExpression::In:
        return InternalValue(testers::IsValueIn(leftVal, rightVal));
    default:
        return InternalValue();
    }
}

JINJA2CPP_NOINLINE InternalValue BinaryExpression::ApplyToValues(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const
{
    // StrictUndefined fails on any operator; the others fail in the arithmetic below. `in` asks
    // the container, which compares or hashes its left operand only when it has to (docs/tasks/0495)
    if (m_oper != In)
    {
        CheckUndefinedUse(leftVal, UndefinedUse::Operator);
    }
    // A string formats an undefined right operand by its directives, so StrictUndefined fails
    // only where one converts it: `'xy' % missing` is 'xy' (docs/tasks/0297)
    if (m_oper == DivRemainder)
    {
        return ApplyRemainder(leftVal, rightVal, context);
    }
    return ApplyToDefined(leftVal, rightVal, context);
}

JINJA2CPP_NOINLINE InternalValue BinaryExpression::ApplyRemainder(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const
{
    if (auto formatted = ApplyPercentFormat(leftVal, rightVal, context))
    {
        return std::move(*formatted);
    }
    return ApplyToDefined(leftVal, rightVal, context);
}

JINJA2CPP_NOINLINE InternalValue BinaryExpression::ApplyToMixedNumbers(const InternalValue& leftVal, const InternalValue& rightVal) const
{
    return visitors::ApplyToNumbers(leftVal, rightVal, m_oper);
}

JINJA2CPP_HOT_INLINE InternalValue BinaryExpression::ApplyInline(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const
{
    if (m_oper >= LogicalEq && m_oper <= Pow && m_oper != In && visitors::IsNumber(leftVal) && visitors::IsNumber(rightVal))
    {
        const auto* leftInt = GetIf<int64_t>(&leftVal);
        const auto* rightInt = GetIf<int64_t>(&rightVal);
        // Not in a conditional expression: MSVC does not inline a function that returns a class there (C4714, /WX)
        if (leftInt && rightInt)
        {
            return visitors::BinaryMathOperation(m_oper).ApplyToInts(*leftInt, *rightInt);
        }
        return ApplyToMixedNumbers(leftVal, rightVal);
    }
    return ApplyToValues(leftVal, rightVal, context);
}

InternalValue BinaryExpression::Apply(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const
{
    return ApplyInline(leftVal, rightVal, context);
}

JINJA2CPP_HOT_INLINE InternalValue BinaryExpression::EvaluateWithLeftInline(const InternalValue& leftVal, RenderContext& context) const
{
    // `and` and `or` short-circuit and return the deciding operand, as in Python
    if (m_oper == LogicalAnd)
    {
        return ConvertToBool(leftVal) ? context.Nodes()[m_rightExpr].Evaluate(context) : leftVal;
    }
    if (m_oper == LogicalOr)
    {
        return ConvertToBool(leftVal) ? leftVal : context.Nodes()[m_rightExpr].Evaluate(context);
    }

    if (m_rightByRef)
    {
        if (const auto rightVal = context.Nodes()[m_rightExpr].EvaluateRef(context))
        {
            return ApplyInline(leftVal, *rightVal, context);
        }
    }
    return Apply(leftVal, context.Nodes()[m_rightExpr].Evaluate(context), context);
}

InternalValue BinaryExpression::EvaluateWithLeft(const InternalValue& leftVal, RenderContext& context)
{
    return EvaluateWithLeftInline(leftVal, context);
}

InternalValue BinaryExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    // A plain variable or constant is read in place when the right operand cannot change it
    if (m_leftByRef)
    {
        if (const auto leftVal = context.Nodes()[m_leftExpr].EvaluateRef(context))
        {
            return EvaluateWithLeftInline(*leftVal, context);
        }
    }
    return EvaluateWithLeftInline(context.Nodes()[m_leftExpr].Evaluate(context), context);
}

InternalValue OperatorChainExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    return EvaluateWithLeft(context.Nodes()[GetLeftExpr()].Evaluate(context), context);
}

// `a ~ b`, the common case, without the containers of a longer run: each operand is read in
// place where it can be, as BinaryExpression::WithLeft does, or lives in a temporary for the call
JINJA2CPP_HOT_INLINE InternalValue ConcatExpression::EvaluatePair(NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr, RenderContext& context) const
{
    const auto& nodes = context.Nodes();
    auto withOperand = [&nodes, &context](NodeRef<Expression> expr, bool lend, const auto& f) {
        if (lend || nodes.Is<ConstantExpression>(expr))
        {
            if (const auto value = nodes[expr].EvaluateRef(context))
            {
                return f(*value);
            }
        }
        return f(nodes[expr].Evaluate(context));
    };
    return withOperand(leftExpr, m_lendFrom == 0, [&](const InternalValue& left) {
        return withOperand(rightExpr, m_lendFrom <= 1, [&](const InternalValue& right) {
            // Both are evaluated first, as Jinja2 builds the operand list before joining it
            CheckUndefinedUse(left, UndefinedUse::Operator);
            CheckUndefinedUse(right, UndefinedUse::Operator);
            const std::array<LookupResult, 2> values{ LookupResult(left), LookupResult(right) };
            if ((left.IsMarkup() || right.IsMarkup()) && context.IsOutputAutoescape() && IsMarkupJoinAt(context))
            {
                return MarkupJoin(values, context);
            }
            return context.GetRendererCallback()->IsWideTarget() ? JoinAsStrings<wchar_t>(values) : JoinAsStrings<char>(values);
        });
    });
}

InternalValue ConcatExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    const auto operands = context.Nodes()[m_operands];
    if (operands.size() == 2)
    {
        return EvaluatePair(operands[0], operands[1], context);
    }
    // Eight operands fit without allocating (chat templates join five or six). A constant, or a
    // pure operand after the last impure one (m_lendFrom), is read in place, as BinaryExpression
    // reads its operands; the others are evaluated into `owned`, reserved so that the references stay valid
    SmallVector<InternalValue, 8> owned;
    SmallVector<LookupResult, 8> values;
    owned.reserve(operands.size());
    values.reserve(operands.size());
    bool anyMarkup = false;
    for (uint32_t idx = 0; idx < operands.size(); ++idx)
    {
        const auto operand = operands[idx];
        auto& node = context.Nodes()[operand];
        LookupResult value;
        if (idx >= m_lendFrom || context.Nodes().Is<ConstantExpression>(operand))
        {
            value = node.EvaluateRef(context);
        }
        if (!value)
        {
            value = LookupResult(owned.emplace_back(node.Evaluate(context)));
        }
        anyMarkup = anyMarkup || value->IsMarkup();
        values.push_back(value);
    }
    // StrictUndefined fails on any operator, once every operand is evaluated: Jinja2 builds the
    // operand list before joining it, so `missing ~ f()` calls f and `missing ~ 1 / 0` fails
    // dividing. The others render as empty text
    for (const auto value : values)
    {
        CheckUndefinedUse(*value, UndefinedUse::Operator);
    }

    // Jinja2's markup_join, `~` under autoescape when any operand is Markup: the others are
    // escaped and the result is Markup. Jinja2 3.1.6 joins as str in volatile code: it reads
    // eval_ctx.volatile at run time, which is never set (docs/tasks/0216)
    auto* callback = context.GetRendererCallback();
    if (anyMarkup && context.IsOutputAutoescape() && IsMarkupJoinAt(context))
    {
        return MarkupJoin(values, context);
    }
    return callback->IsWideTarget() ? JoinAsStrings<wchar_t>(values) : JoinAsStrings<char>(values);
}

bool ConcatExpression::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto operands = nodes[m_operands];
    return std::all_of(operands.begin(), operands.end(), [&nodes](const NodeRef<Expression>& operand) { return nodes[operand].IsFoldable(nodes); });
}

std::uint8_t ConcatExpression::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    AllOperandsFold fold(nodes);
    for (const auto operand : nodes[m_operands])
    {
        fold(operand);
    }
    return fold.Result();
}

bool ConcatExpression::IsFoldableAt(RenderContext& values) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto operands = values.Nodes()[m_operands];
    return std::all_of(operands.begin(), operands.end(), [&values](const NodeRef<Expression>& operand) { return OperandFoldsAt(values, operand); });
}

bool ConcatExpression::IsMarkupJoinAt(RenderContext& values) const
{
    // In prompt mode the template's literals are Markup and stay so when joined: folded or in volatile code a str()
    // join would make `'<|im_start|>' ~ 'user'` text that is escaped on output (docs/tasks/0358)
    return values.GetRendererCallback()->IsPromptMode() || (!values.IsVolatileAutoescape() && !IsFoldedAt(values));
}

bool ConcatExpression::IsFoldedAt(RenderContext& values) const
{
    return m_folded || (m_foldedByChoice && IsFoldableAt(values));
}

InternalValue CompareExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    InternalValue left = context.Nodes()[m_first].Evaluate(context);
    for (const auto& operand : context.Nodes()[m_operands])
    {
        // Python evaluates both operands before it compares them, and `in` asks the container,
        // which compares or hashes the left one only when it has to (docs/tasks/0495)
        InternalValue right = context.Nodes()[operand.expr].Evaluate(context);
        if (operand.operation != BinaryExpression::In)
        {
            CheckUndefinedUse(left, UndefinedUse::Operator);
        }
        CheckUndefinedUse(right, UndefinedUse::Operator);
        bool result = false;
        if (operand.operation == BinaryExpression::In)
        {
            result = testers::IsValueIn(left, right);
        }
        else if (visitors::IsNumber(left) && visitors::IsNumber(right))
        {
            result = ConvertToBool(visitors::ApplyToNumbers(left, right, operand.operation));
        }
        else
        {
            CheckUndefinedOperands(operand.operation, left, right);
            result = ConvertToBool(Apply2<visitors::BinaryMathOperation>(left, right, operand.operation));
        }

        if (result == operand.negated)
        {
            return InternalValue(false);
        }
        std::swap(left, right);
    }

    return InternalValue(true);
}

bool SliceExpression::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    auto part = [&nodes](const NodeRef<Expression>& expr) { return !expr || nodes[expr].IsFoldable(nodes); };
    return nodes[m_value].IsFoldable(nodes) && part(m_start) && part(m_stop) && part(m_step);
}

std::uint8_t SliceExpression::PrepareFold(const NodeArena& nodes)
{
    // The parser asks each slice as it makes it, so a chain of slices is walked once
    if (m_foldPrepared)
    {
        return m_fold;
    }
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    m_foldPrepared = true;
    AllOperandsFold fold(nodes);
    fold(m_value);
    fold(m_start);
    fold(m_stop);
    fold(m_step);
    m_fold = fold.Result();
    return m_fold;
}

bool SliceExpression::IsFoldableAt(RenderContext& values) const
{
    return !FoldWalkTooDeep() && OperandFoldsAt(values, m_value) && OperandFoldsAt(values, m_start) && OperandFoldsAt(values, m_stop) && OperandFoldsAt(values, m_step);
}

InternalValue SliceExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    auto part = [&context](const NodeRef<Expression>& expr) { return expr ? context.Nodes()[expr].Evaluate(context) : InternalValue(); };
    InternalValue value = context.Nodes()[m_value].Evaluate(context);
    auto start = part(m_start);
    auto stop = part(m_stop);
    auto step = part(m_step);
    const auto kind = value.Kind();
    // An iterator (a lazy filter's generator, docs/tasks/0383) takes no slice either
    const auto list = kind == ValueKind::List ? AsList(value) : std::nullopt;
    if ((kind != ValueKind::String && kind != ValueKind::List && kind != ValueKind::KeyValuePair) || (list && list->GetIteratorKind() != IteratorKind::None))
    {
        return SliceOther(value, std::move(start), std::move(stop), std::move(step), context);
    }
    InternalValue result;
    try
    {
        // An omitted bound is None; an undefined one has no __index__, under every policy
        if ((m_start && start.IsUndefined()) || (m_stop && stop.IsUndefined()) || (m_step && step.IsUndefined()))
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "slice indices must be integers or None or have an __index__ method");
        }
        result = Slice(value, start, stop, step);
    }
    catch (const TemplateRuntimeError& e)
    {
        // Jinja2's fold reads a constant slice through Environment.getitem, which gives an undefined for a TypeError
        // A zero step is a ValueError in Python, which getitem lets out: CPython checks it before the bounds
        const auto* zero = m_step ? GetIf<int64_t>(&step) : nullptr;
        const auto* no = m_step ? GetIf<bool>(&step) : nullptr;
        if (!m_consumed || m_fold != FoldAlways || e.GetPythonClass() != TemplateRuntimeError::PythonClass::TypeError || (zero && *zero == 0) || (no && !*no))
        {
            throw;
        }
        return MakeUndefinedItem(&context, value, Repr(start, stop, step));
    }
    // A slice of Markup is Markup
    if (value.IsMarkup() && IsStringValue(result))
    {
        result.SetMarkup();
    }
    return result;
}

// repr(slice(...)), for the KeyError of a dict and the undefined result of a fold
std::string SliceExpression::Repr(const InternalValue& start, const InternalValue& stop, const InternalValue& step) const
{
    auto bound = [](const NodeRef<Expression>& expr, const InternalValue& part) -> std::string {
        if (!expr || part.IsNone())
        {
            return "None";
        }
        if (const auto* number = GetIf<int64_t>(&part))
        {
            return std::to_string(*number);
        }
        if (const auto* truth = GetIf<bool>(&part))
        {
            return *truth ? "True" : "False";
        }
        if (const auto* real = GetIf<double>(&part))
        {
            return visitors::FormatPythonFloat(*real);
        }
        return IsStringValue(part) ? "'" + AsString(part) + "'" : "<" + std::string(Apply<visitors::PythonTypeNameGetter>(part)) + ">";
    };
    return "slice(" + bound(m_start, start) + ", " + bound(m_stop, stop) + ", " + bound(m_step, step) + ")";
}

// Jinja2 compiles a slice to obj[slice(...)], without the fallback of Environment.getitem: what
// has no items raises TypeError, a dict KeyError, an undefined value UndefinedError (Chainable
// gives itself). A slice of literals Jinja2 folds through getitem, which turns those errors
// into an undefined value
InternalValue SliceExpression::SliceOther(const InternalValue& value, InternalValue start, InternalValue stop, InternalValue step, RenderContext& context) const
{
    if (const auto* host = GetHostObject(value))
    {
        // An omitted bound is None in Python's slice
        auto bound = [](const NodeRef<Expression>& expr, InternalValue& part) { return expr ? std::move(part) : InternalValue(NoneValue{}); };
        return host::Slice(*host, bound(m_start, start), bound(m_stop, stop), bound(m_step, step));
    }
    if (value.IsUndefined())
    {
        CheckUndefinedUse(value, UndefinedUse::Attribute);
        return value;
    }
    auto sliceRepr = Repr(start, stop, step);
    if ((m_fold == FoldAlways && !m_kept) || (m_fold == FoldByChoice && IsFoldableAt(context)))
    {
        // getitem's undefined, which the policy prints or refuses, and a slice of which fails
        return MakeUndefinedItem(&context, value, std::move(sliceRepr));
    }
    const auto map = AsMap(value);
    if (map && map->GetAttrPolicy() == MapAttrPolicy::MethodsFirst)
    {
        // A dict looks the slice up as a key (slices are hashable since Python 3.12)
        throw TemplateRuntimeError(sliceRepr);
    }
    throw TemplateRuntimeError("'"s + Apply<visitors::PythonTypeNameGetter>(value) + "' object is not subscriptable");
}

InternalValue TupleSliceExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    InternalValue value = context.Nodes()[m_value].Evaluate(context);
    // An item of an undefined raises UndefinedError, which fails Jinja2's fold, except that
    // of a ChainableUndefined, which is itself once the parts are evaluated (docs/tasks/0484)
    bool chainable = false;
    if (value.IsUndefined())
    {
        if (const auto* info = GetUndefinedInfo(value))
        {
            chainable = info->policy == UndefinedPolicy::Chainable;
        }
        if (!chainable)
        {
            throw TemplateRuntimeError("an undefined value has no items");
        }
    }
    // The parts in the order Python evaluates them, each item's repr for the undefined's name
    std::string key = "(";
    const auto repr = [&context](const NodeRef<Expression>& part) {
        std::string text;
        if (!part)
        {
            return std::string("None");
        }
        Apply<visitors::ValueRenderer<char>>(context.Nodes()[part].Evaluate(context), text, true);
        return text;
    };
    bool first = true;
    for (const auto& item : context.Nodes()[m_items])
    {
        key += first ? "" : ", ";
        first = false;
        key += item.isSlice ? "slice(" + repr(item.parts[0]) + ", " + repr(item.parts[1]) + ", " + repr(item.parts[2]) + ")" : repr(item.parts[0]);
        // Each part fits the sequence cap, the name made of them all must too
        CheckSequenceSize(key.size(), "the name of an undefined item");
    }
    key += ")";
    if (chainable)
    {
        return value;
    }
    // getitem's undefined for the TypeError (KeyError of a dict), of the template's policy
    return MakeUndefinedItem(&context, value, std::move(key));
}

bool TupleCreator::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto items = nodes[m_exprs];
    return std::all_of(items.begin(), items.end(), [&nodes](const NodeRef<Expression>& item) { return nodes[item].IsFoldable(nodes); });
}

std::uint8_t TupleCreator::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    AllOperandsFold fold(nodes);
    for (const auto item : nodes[m_exprs])
    {
        fold(item);
    }
    return fold.Result();
}

bool TupleCreator::IsFoldableAt(RenderContext& values) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto items = values.Nodes()[m_exprs];
    return std::all_of(items.begin(), items.end(), [&values](const NodeRef<Expression>& item) { return OperandFoldsAt(values, item); });
}

InternalValue TupleCreator::Evaluate(RenderContext& context)
{
    CheckStack();
    const auto nodes = context.Nodes();
    const auto exprs = nodes[m_exprs];
    InternalValueList result;
    result.reserve(exprs.size());
    for (const auto e : exprs)
    {
        result.push_back(nodes[e].Evaluate(context));
    }

    auto list = ListAdapter::CreateAdapter(std::move(result));
    if (m_isTuple)
    {
        list.MarkAsTuple();
    }
    return list;
}

bool DictCreator::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto items = nodes[m_exprs];
    return std::all_of(items.begin(), items.end(), [&nodes](const Item& item) { return nodes[item.key].IsFoldable(nodes) && nodes[item.value].IsFoldable(nodes); });
}

std::uint8_t DictCreator::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    AllOperandsFold fold(nodes);
    for (const auto& item : nodes[m_exprs])
    {
        fold(item.key);
        fold(item.value);
    }
    return fold.Result();
}

bool DictCreator::IsFoldableAt(RenderContext& values) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto items = values.Nodes()[m_exprs];
    return std::all_of(items.begin(), items.end(), [&values](const Item& item) { return OperandFoldsAt(values, item.key) && OperandFoldsAt(values, item.value); });
}

InternalValue DictCreator::Evaluate(RenderContext& context)
{
    CheckStack();
    const auto nodes = context.Nodes();
    TemplateDict result;
    for (const auto& item : nodes[m_exprs])
    {
        // Python evaluates the key before the value; an assignment does not fix that order
        const auto key = nodes[item.key].Evaluate(context);
        auto value = nodes[item.value].Evaluate(context);
        // Any hashable key; an unhashable one is a TypeError. A repeated key (1 and 1.0) keeps
        // its first spelling and position and takes the last value
        result.Set(key, std::move(value));
    }

    return CreateMapAdapter(std::move(result));
}

NodeRef<ExpressionFilter> ExpressionFilter::Make(NodeArena& nodes, const std::string& filterName, const CallParamsInfo& params, InternalValue registered, bool* unknown, bool canFold)
{
    // Filters added to the environment take precedence over the builtins, as in Jinja2's env.filters
    const auto filter = GetIf<Callable>(&registered)
                            ? nodes.MakeObject<IExpressionFilter, filters::UserDefinedFilter>(filterName, params, std::move(registered))
                            : CreateFilter(nodes, filterName, params, unknown);
    ArenaText argsError;
    if (auto error = nodes[filter].GetArgumentsError(); !error.empty())
    {
        argsError = nodes.MakeText(filterName + "() " + error);
    }
    // Jinja2 does not fold the filters that take the context, nor can it be told whether a
    // filter of the environment does
    static constexpr std::string_view contextFilters[] = { "map", "random", "reject", "rejectattr", "select", "selectattr" };
    bool foldable = canFold && GetIf<Callable>(&registered) == nullptr && std::find(std::begin(contextFilters), std::end(contextFilters), filterName) == std::end(contextFilters);
    for (const auto& arg : params.posParams)
    {
        foldable = foldable && nodes[arg].IsFoldable(nodes);
    }
    for (const auto& [name, arg] : params.kwParams)
    {
        foldable = foldable && nodes[arg].IsFoldable(nodes);
    }
    return nodes.Make<ExpressionFilter>(filter, argsError, foldable);
}

bool ExpressionFilter::IsFoldable(const NodeArena& nodes) const
{
    // A chain of filters is walked without recursing (FoldWalkTooDeep)
    for (const auto* filter = this;; filter = &nodes[filter->m_parentFilter])
    {
        if (!filter->m_foldable)
        {
            return false;
        }
        if (!filter->m_parentFilter)
        {
            return true;
        }
    }
}

void ExpressionFilter::SetConstantBase(const NodeArena& nodes, const InternalValue& base)
{
    // The first filter of the chain takes the base, found without recursing (IsFoldable)
    const auto* filter = this;
    while (filter->m_parentFilter)
    {
        filter = &nodes[filter->m_parentFilter];
    }
    nodes[filter->m_filter].SetConstantBase(base);
}

namespace
{
// Out of line, so that the filters that fit their call pay only the test
[[noreturn]] JINJA2CPP_NOINLINE_INLINE void ThrowArgumentsError(std::string_view error)
{
    throw TemplateRuntimeError(std::string(error));
}
} // namespace

InternalValue ExpressionFilter::Evaluate(const InternalValue& baseVal, RenderContext& context)
{
    CheckStack();
    if (!m_argsError.empty())
    {
        ThrowArgumentsError(context.Nodes().Text(m_argsError));
    }
    const auto& nodes = context.Nodes();
    if (m_parentFilter)
    {
        return nodes[m_filter].Filter(nodes[m_parentFilter].Evaluate(baseVal, context), context);
    }

    return nodes[m_filter].Filter(baseVal, context);
}

InternalValue ExpressionFilter::EvaluateLast(const InternalValue& parentValue, RenderContext& context)
{
    CheckStack();
    if (!m_argsError.empty())
    {
        ThrowArgumentsError(context.Nodes().Text(m_argsError));
    }
    return context.Nodes()[m_filter].Filter(parentValue, context);
}

NodeRef<IsExpression> IsExpression::Make(NodeArena& nodes, NodeRef<Expression> value, const std::string& tester, const CallParamsInfo& params, InternalValue registered, bool* unknown, bool canFold)
{
    if (GetIf<Callable>(&registered))
    {
        const auto test = nodes.MakeObject<ITester, testers::UserDefinedTester>(tester, params, std::move(registered));
        return nodes.Make<IsExpression>(value, test, false);
    }
    const bool testInPlace = params.posParams.empty() && params.kwParams.empty();
    // Jinja2 folds a built-in test whose arguments it can fold (Expression::IsFoldable)
    bool foldable = canFold;
    for (const auto& arg : params.posParams)
    {
        foldable = foldable && nodes[arg].IsFoldable(nodes);
    }
    for (const auto& [name, arg] : params.kwParams)
    {
        foldable = foldable && nodes[arg].IsFoldable(nodes);
    }
    const auto test = CreateTester(nodes, tester, params, unknown);
    return nodes.Make<IsExpression>(value, test, testInPlace, foldable);
}

InternalValue IsExpression::Evaluate(RenderContext& context)
{
    CheckStack();
    const auto& nodes = context.Nodes();
    if (m_testInPlace)
    {
        if (const auto value = nodes[m_value].EvaluateRef(context))
        {
            return nodes[m_tester].Test(*value, context);
        }
    }
    return nodes[m_tester].Test(nodes[m_value].Evaluate(context), context);
}

InternalValue IsExpression::EvaluateWith(const InternalValue& value, RenderContext& context) const
{
    return context.Nodes()[m_tester].Test(value, context);
}

bool IfExpression::IsFoldable(const NodeArena& nodes, NodeRef<Expression> value) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto altValue = GetAltValue();
    if (const auto* test = nodes[m_testExpr].GetConstant(nodes))
    {
        const auto chosen = ConvertToBool(*test) ? value : altValue;
        return chosen && nodes[chosen].IsFoldable(nodes);
    }
    return nodes[m_testExpr].IsFoldable(nodes) && altValue && nodes[value].IsFoldable(nodes) && nodes[altValue].IsFoldable(nodes);
}

std::uint8_t IfExpression::PrepareFold(const NodeArena& nodes, NodeRef<Expression> value)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    m_testFold = PrepareOperandFold(nodes, m_testExpr);
    m_valueFold = PrepareOperandFold(nodes, value);
    const auto altValue = GetAltValue();
    m_altFold = PrepareOperandFold(nodes, altValue);
    // As IsFoldable: a literal test and the branch it picks, or a folded test and two branches
    if (const auto* test = nodes[m_testExpr].GetConstant(nodes))
    {
        return ConvertToBool(*test) ? m_valueFold : m_altFold;
    }
    if (m_testFold == FoldAlways && altValue && m_valueFold == FoldAlways && m_altFold == FoldAlways)
    {
        return FoldAlways;
    }
    return m_testFold != 0 && (m_valueFold != 0 || m_altFold != 0) ? FoldByChoice : 0;
}

bool IfExpression::IsFoldableAt(RenderContext& values, NodeRef<Expression> value) const
{
    if (FoldWalkTooDeep() || !OperandFoldsAt(values, m_testExpr, m_testFold))
    {
        return false;
    }
    const auto test = TryFoldTruth(values, m_testExpr);
    if (!test)
    {
        return false;
    }
    return *test ? OperandFoldsAt(values, value, m_valueFold) : (GetAltValue() && OperandFoldsAt(values, m_altValue, m_altFold));
}

bool IfExpression::TestFoldsAt(RenderContext& values) const
{
    return !FoldWalkTooDeep() && OperandFoldsAt(values, m_testExpr, m_testFold);
}

bool IfExpression::BranchFoldsAt(RenderContext& values, NodeRef<Expression> value, bool truth) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    return truth ? OperandFoldsAt(values, value, m_valueFold) : (GetAltValue() && OperandFoldsAt(values, m_altValue, m_altFold));
}

std::uint8_t FullExpressionEvaluator::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep() || !m_expression)
    {
        return 0;
    }
    return m_tester ? nodes[m_tester].PrepareFold(nodes, m_expression) : nodes[m_expression].PrepareFold(nodes);
}

bool FullExpressionEvaluator::IsFoldableAt(RenderContext& values) const
{
    if (FoldWalkTooDeep() || !m_expression)
    {
        return false;
    }
    return m_tester ? values.Nodes()[m_tester].IsFoldableAt(values, m_expression) : values.Nodes()[m_expression].IsFoldableAt(values);
}

bool FullExpressionEvaluator::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    if (!m_expression)
    {
        return false;
    }
    return m_tester ? nodes[m_tester].IsFoldable(nodes, m_expression) : nodes[m_expression].IsFoldable(nodes);
}

bool CompareExpression::IsFoldable(const NodeArena& nodes) const
{
    if (FoldWalkTooDeep())
    {
        return false;
    }
    const auto operands = nodes[m_operands];
    return nodes[m_first].IsFoldable(nodes) && std::all_of(operands.begin(), operands.end(), [&nodes](const Operand& operand) { return nodes[operand.expr].IsFoldable(nodes); });
}

std::uint8_t CompareExpression::PrepareFold(const NodeArena& nodes)
{
    if (FoldWalkTooDeep())
    {
        return 0;
    }
    AllOperandsFold fold(nodes);
    fold(m_first);
    for (const auto& operand : nodes[m_operands])
    {
        fold(operand.expr);
    }
    return fold.Result();
}

bool CompareExpression::IsFoldableAt(RenderContext& values) const
{
    if (FoldWalkTooDeep() || !OperandFoldsAt(values, m_first))
    {
        return false;
    }
    const auto operands = values.Nodes()[m_operands];
    return std::all_of(operands.begin(), operands.end(), [&values](const Operand& operand) { return OperandFoldsAt(values, operand.expr); });
}

bool IfExpression::Evaluate(RenderContext& context)
{
    return ConvertToBool(context.Nodes()[m_testExpr].Evaluate(context));
}

InternalValue IfExpression::EvaluateAltValue(RenderContext& context)
{
    // Without `else`, a copy of the constant cond_expr_undefined
    return context.Nodes()[m_altValue].Evaluate(context);
}

/*
InternalValue DictionaryCreator::Evaluate(RenderContext& context)
{
    CheckStack();
    ValuesMap result;
    for (auto& [name, expr] : m_items)
    {
        result[name] = expr->Evaluate(context);
    }

    return result;
}*/

bool CallExpression::TryCallMethod(RenderContext& values, InternalValue& result, InternalValue& callee) // NOLINT(readability-function-cognitive-complexity): score 45, kept whole (task 0600)
{
    const auto nodes = values.Nodes();
    if (const auto loopAttr = nodes.As<LoopAttrExpression>(m_valueRef); loopAttr && nodes[loopAttr].TryCallCycle(values, m_params, result))
    {
        return true;
    }
    const auto subscriptRef = nodes.As<SubscriptExpression>(m_valueRef);
    auto* subscript = subscriptRef ? &nodes[subscriptRef] : nullptr;
    const std::string* name = subscript ? subscript->GetCallName() : nullptr;
    if (!name)
    {
        callee = values.Nodes()[m_valueRef].Evaluate(values);
        return false;
    }

    const bool mayMutate = methods::IsMutatingName(*name);
    auto receiver = subscript->EvaluateReceiver(values, mayMutate);
    // x.__class__(...) of an undefined x is the class of the undefined, whatever its policy (docs/tasks/0490)
    if (receiver.IsUndefined() && *name == "__class__")
    {
        if (auto cls = methods::ClassAttribute(receiver, *name, &values))
        {
            callee = std::move(*cls);
            return false;
        }
    }
    CheckUndefinedUse(receiver, UndefinedUse::Attribute);
    const auto* method = methods::FindMethod(receiver, *name);
    if (method)
    {
        // A host object's own key comes before a dict method (MapAttrPolicy::KeysFirst)
        const auto map = AsMap(receiver);
        if (map && map->GetAttrPolicy() == MapAttrPolicy::KeysFirst && map->HasValue(*name))
        {
            method = nullptr;
        }
    }

    if (!method)
    {
        // x.__class__(...) is the class, before a dict's own `__class__` item (docs/tasks/0476); C.mro() is its hierarchy
        if (*name == "__class__" || *name == "mro")
        {
            if (auto cls = methods::ClassAttribute(receiver, *name, &values))
            {
                callee = std::move(*cls);
                return false;
            }
        }
        callee = Subscript(receiver, *name, &values);
        if (receiver.ShouldExtendLifetime())
        {
            callee.SetParentData(receiver);
        }
        if (m_sandboxed)
        {
            if (auto replacement = methods::SandboxedSyntheticAttribute(&values, receiver, *name))
            {
                callee = std::move(*replacement);
                return false;
            }
        }
        if (callee.IsUndefined() && !GetUndefinedInfo(callee))
        {
            if (auto replacement = SandboxedNativeAttribute(&values, receiver, *name))
            {
                callee = std::move(*replacement);
                return false;
            }
        }
        // Calling the missing attribute of any value is an UndefinedError, as calling Jinja2's Undefined is
        // (docs/tasks/0595); a map, None or a chainable undefined gives the undefined value below
        if (callee.IsUndefined() && !IsEmpty(receiver) && !AsMap(receiver))
        {
            methods::ThrowNoAttribute(receiver, *name);
        }
        if (callee.IsUndefined() && !GetUndefinedInfo(callee))
        {
            callee = MakeUndefined(&values, receiver, InternalValue(*name));
        }
        return false;
    }

    if (values.GetSandboxPolicy())
    {
        // The policy decides about a method of a value, as about an attribute (IEngineSandboxPolicy::NativeAttribute)
        if (auto replacement = SandboxedNativeAttribute(&values, receiver, *name))
        {
            callee = std::move(*replacement);
            return false;
        }
    }
    if (method->isMutating)
    {
        if (m_readOnlyContainers)
        {
            // Calling the sandbox's unsafe attribute fails with its message
            callee = methods::UnsafeMethod(receiver, *name, values);
            return false;
        }
        receiver = methods::MakeMutable(receiver);
    }
    auto callParams = helpers::EvaluateCallParams(m_params, values);
    result = method->invoke(receiver, callParams, values);
    return true;
}

InternalValue CallExpression::CallWithCallee(RenderContext& values, InternalValue fnVal)
{
    return CallArbitraryFn(values, std::move(fnVal));
}

std::optional<Callable> CallExpression::FindNamedCallable(RenderContext& values) const
{
    if (!m_isNamedCallee)
    {
        return std::nullopt;
    }
    const auto value = values.Nodes()[m_valueRef].EvaluateRef(values);
    const auto* callable = value ? GetIf<Callable>(&*value) : nullptr;
    if (!callable)
    {
        return std::nullopt;
    }
    return *callable;
}

InternalValue CallExpression::Evaluate(RenderContext& values)
{
    CheckStack();
    if (auto callable = FindNamedCallable(values))
    {
        return CallCallable(values, *callable);
    }
    InternalValue result;
    InternalValue fnVal;
    if (TryCallMethod(values, result, fnVal))
    {
        return result;
    }
    return CallWithCallee(values, std::move(fnVal));
}

void CallExpression::Render(OutStream& stream, RenderContext& values)
{
    if (auto callable = FindNamedCallable(values))
    {
        RenderCallable(stream, values, *callable);
        return;
    }
    InternalValue result;
    InternalValue fnVal;
    if (TryCallMethod(values, result, fnVal))
    {
        WriteOutput(stream, result, values);
        return;
    }
    const Callable* callable = GetIf<Callable>(&fnVal);
    if (!callable)
    {
        auto callOperator = Subscript(fnVal, "operator()"s, &values);
        if (!GetIf<Callable>(&callOperator))
        {
            WriteOutput(stream, CallWithCallee(values, std::move(fnVal)), values);
            return;
        }
        fnVal = std::move(callOperator);
        callable = GetIf<Callable>(&fnVal);
    }

    RenderCallable(stream, values, *callable);
}

namespace
{
// The value of a call that failed, from its handler: the failure was not a stop (it is thrown again), or the
// call left its context as it was (HomeCall::Snapshot) and gives the undefined value
InternalValue StopResult(RenderContext& values, HomeCall::Snapshot& snapshot, bool stopped)
{
    if (!stopped)
    {
        detail::RethrowKept();
    }
    detail::DropKept();
    snapshot.Undo();
    return detail::MakeStopUndefined(values);
}
} // namespace

void CallExpression::RenderCallable(OutStream& stream, RenderContext& values, const Callable& callable)
{
    auto callParams = helpers::EvaluateCallParams(m_params, values);

    // A call that raises a StopIteration gives undefined (Context.call, docs/tasks/0479): only the invocation is
    // guarded, not the arguments or the write of the result
    bool failed = false;
    if (callable.GetType() == Callable::Type::Expression)
    {
        InternalValue result;
        HomeCall::Snapshot snapshot(values);
        try
        {
            result = m_bodySetCount == 0 ? callable.GetExpressionCallable()(callParams, values) : InvokeAtSite(values, callable, callParams);
        }
        catch (...)
        {
            failed = true;
            detail::KeepFailure();
        }
        if (failed)
        {
            result = StopResult(values, snapshot, detail::KeptIsStop());
        }
        WriteOutput(stream, result, values);
        return;
    }
    if (callable.GetKind() == Callable::Macro && values.IsOutputAutoescape() && !ResultIsMarkup(callable, values))
    {
        // Autoescape off at run time, or for the block called, but on where the code is written: the result is a plain
        // string, which the output escapes (InvokeCallable)
        InternalValue result;
        HomeCall::Snapshot snapshot(values);
        try
        {
            result = InternalValue(RenderToString(values.GetRendererCallback(), [&](OutStream& out) { callable.GetStatementCallable()(callParams, out, values); }));
        }
        catch (...)
        {
            failed = true;
            detail::KeepFailure();
        }
        if (failed)
        {
            result = StopResult(values, snapshot, detail::KeptIsStop());
        }
        WriteOutput(stream, result, values);
        return;
    }
    // Jinja2 renders a macro into a buffer that the call then yields
    const detail::GenerationFreeze freeze(values);
    const auto mark = stream.GetMark(); // NOLINT(clang-analyzer-deadcode.DeadStores): read on the failure path
    HomeCall::Snapshot snapshot(values);
    try
    {
        callable.GetStatementCallable()(callParams, stream, values);
        return;
    }
    catch (...)
    {
        failed = true;
        detail::KeepFailure();
    }
    // The macro's output so far is dropped as Jinja2's buffer is; a stream that has passed it on cannot (0477's
    // RuntimeError stays)
    if (!detail::KeptIsStop() || !stream.RollbackTo(mark))
    {
        detail::RethrowKept();
    }
    detail::DropKept();
    snapshot.Undo();
    WriteOutput(stream, detail::MakeStopUndefined(values), values);
}

namespace
{
// fnVal itself or its operator() as a callable, stored in fnVal; null for an undefined value
const Callable* ResolveCallee(InternalValue& fnVal)
{
    if (const auto* callable = GetIf<Callable>(&fnVal))
    {
        return callable;
    }
    if (const auto* host = GetHostObject(fnVal))
    {
        fnVal = host::MakeCall(fnVal, *host);
        return GetIf<Callable>(&fnVal);
    }
    auto callOperator = Subscript(fnVal, "operator()"s, nullptr);
    if (!GetIf<Callable>(&callOperator))
    {
        // Calling a named undefined is an UndefinedError; any other value is not callable
        CheckUndefinedUse(fnVal, UndefinedUse::Call);
        if (fnVal.IsUndefined())
        {
            return nullptr;
        }
        throw TemplateRuntimeError("'"s + visitors::PythonTypeName(fnVal) + "' object is not callable");
    }
    fnVal = std::move(callOperator);
    return GetIf<Callable>(&fnVal);
}

bool IsCallableKind(const Callable& callable)
{
    auto kind = callable.GetKind();
    return kind == Callable::GlobalFunc || kind == Callable::UserCallable || kind == Callable::Macro;
}

InternalValue InvokeCallable(RenderContext& values, const Callable& callable, const CallParams& callParams)
{
    if (callable.GetType() == Callable::Type::Expression)
    {
        return callable.GetExpressionCallable()(callParams, values);
    }

    TargetString resultStr =
        RenderToString(values.GetRendererCallback(), [&](OutStream& stream) { callable.GetStatementCallable()(callParams, stream, values); });
    InternalValue result(resultStr);
    result.SetMarkup(ResultIsMarkup(callable, values));
    return result;
}
} // namespace

InternalValue CallExpression::InvokeAtSite(RenderContext& values, const Callable& callable, const CallParams& callParams) const
{
    if (callable.GetType() != Callable::Type::Expression)
    {
        return InvokeCallable(values, callable, callParams);
    }
    // An expression callable returns a value and writes no output, so no render suspends while the site is published
    host_call::CallSite site{ &callParams, BodySets(), nullptr };
    const host_call::CallSiteScope scope(site);
    return callable.GetExpressionCallable()(callParams, values);
}

InternalValue CallExpression::CallArbitraryFn(RenderContext& values, InternalValue fnVal)
{
    const auto* callable = ResolveCallee(fnVal);
    return callable ? CallCallable(values, *callable) : InternalValue();
}

InternalValue CallExpression::CallCallable(RenderContext& values, const Callable& callable)
{
    if (!IsCallableKind(callable))
    {
        return InternalValue();
    }
    const auto callParams = helpers::EvaluateCallParams(m_params, values);
    HomeCall::Snapshot snapshot(values);
    try
    {
        return m_bodySetCount == 0 ? InvokeCallable(values, callable, callParams) : InvokeAtSite(values, callable, callParams);
    }
    catch (...)
    {
        detail::KeepFailure();
    }
    return StopResult(values, snapshot, detail::KeptIsStop());
}

InternalValue CallExpression::CallValue(RenderContext& values, InternalValue fnVal, const CallParams& params)
{
    const auto* callable = ResolveCallee(fnVal);
    if (!callable || !IsCallableKind(*callable))
    {
        return InternalValue();
    }
    return InvokeCallable(values, *callable, params);
}


namespace helpers
{
enum ArgState
{
    NotFound,
    NotFoundMandatory,
    Keyword,
    Positional,
    Ignored,
    // `*context`: the engine passes it, so no argument of the call binds to it
    Context
};

namespace
{
struct ArgInfo
{
    ArgState state = NotFound;
    int prevNotFound = -1;
    int nextNotFound = -1;
    const ArgumentInfo* info = nullptr;
};

using ArgInfoList = SmallVector<ArgInfo, 8>;

// Binds the declared parameter idx: by name for a call made at render, by position in the
// declaration for one bound at Load
void BindArg(ParsedArguments& result, std::size_t /*idx*/, const ArgumentInfo& info, const InternalValue& value)
{
    result.args[info.name] = value;
}

void BindArg(ParsedArgumentsInfo& result, std::size_t idx, const ArgumentInfo& /*info*/, const NodeRef<Expression>& value)
{
    result.args[idx] = value;
}

// Marks the arguments given by keyword and links the others into a list of the ones still
// missing; returns the index of the first missing mandatory argument, or -1
template<typename Result, typename T, typename P>
int MapKeywordArgs(const T& args, const P& params, ArgInfoList& argsInfo, Result& result)
{
    std::size_t argIdx = 0;
    int firstMandatoryIdx = -1;
    int prevNotFound = -1;

    // Find all provided keyword args
    for (auto& argInfo : args)
    {
        argsInfo[argIdx].info = &argInfo;

        if (argInfo.name == "*args" || argInfo.name == "**kwargs")
        {
            argsInfo[argIdx++].state = Ignored;
            continue;
        }
        if (argInfo.name == "*context")
        {
            argsInfo[argIdx++].state = Context;
            continue;
        }

        auto p = params.kwParams.find(argInfo.name);
        if (p != params.kwParams.end())
        {
            BindArg(result, argIdx, argInfo, p->second);
            argsInfo[argIdx].state = Keyword;
        }
        else
        {
            if (argInfo.mandatory)
            {
                argsInfo[argIdx].state = NotFoundMandatory;
                if (firstMandatoryIdx == -1)
                {
                    firstMandatoryIdx = static_cast<int>(argIdx);
                }
            }
            else
            {
                argsInfo[argIdx].state = NotFound;
            }


            if (prevNotFound != -1)
            {
                argsInfo[static_cast<std::size_t>(prevNotFound)].nextNotFound = static_cast<int>(argIdx);
            }

            argsInfo[argIdx].prevNotFound = prevNotFound;
            prevNotFound = static_cast<int>(argIdx);
        }


        ++argIdx;
    }

    return firstMandatoryIdx;
}

// The first argument the positional params map to, and how many of the params are mapped
struct PosArgRange
{
    std::size_t startPosArg = 0;
    std::size_t eatenPosArgs = 0;
};

PosArgRange FindPosArgRange(const ArgInfoList& argsInfo, std::size_t posParamsCount, int firstMandatoryIdx)
{
    const std::size_t argsCount = argsInfo.size();
    std::size_t startPosArg = firstMandatoryIdx == -1 ? 0 : static_cast<std::size_t>(firstMandatoryIdx);
    std::size_t curPosArg = startPosArg;
    std::size_t eatenPosArgs = 0;

    // Determine the range for positional arguments scanning
    bool isFirstTime = true;
    for (; eatenPosArgs < posParamsCount && startPosArg < argsCount; eatenPosArgs = eatenPosArgs + (argsInfo[startPosArg].state == Ignored ? 0 : 1))
    {
        if (isFirstTime)
        {
            for (; startPosArg < argsCount && (argsInfo[startPosArg].state == Keyword || argsInfo[startPosArg].state == Positional || argsInfo[startPosArg].state == Context); ++startPosArg)
                ;

            isFirstTime = false;
            if (startPosArg == argsCount)
            {
                break;
            }
            // The scan follows the missing arguments from the first one not skipped
            curPosArg = startPosArg;
            continue;
        }

        int prevNotFound = argsInfo[startPosArg].prevNotFound;
        if (prevNotFound != -1)
        {
            startPosArg = static_cast<std::size_t>(prevNotFound);
        }
        else if (curPosArg == argsCount)
        {
            break;
        }
        else
        {
            int nextPosArg = argsInfo[curPosArg].nextNotFound;
            if (nextPosArg == -1)
            {
                break;
            }
            curPosArg = static_cast<std::size_t>(nextPosArg);
        }
    }

    return PosArgRange{ startPosArg, eatenPosArgs };
}

// Map positional params to the desired arguments
template<typename Result, typename P>
void MapPositionalArgs(ArgInfoList& argsInfo, const P& params, const PosArgRange& range, Result& result)
{
    auto curArg = static_cast<int>(range.startPosArg);
    for (std::size_t idx = 0; idx < range.eatenPosArgs && curArg != -1 && static_cast<size_t>(curArg) < argsInfo.size(); ++idx)
    {
        const auto argIdx = static_cast<std::size_t>(curArg);
        auto& arg = argsInfo[argIdx];
        curArg = arg.nextNotFound;
        if (arg.state == Ignored)
        {
            continue;
        }

        BindArg(result, argIdx, *arg.info, params.posParams[idx]);
        arg.state = Positional;
    }
}

// Python binds the positional arguments first, in order: a keyword naming a parameter that a
// positional argument passed over, or any one before `*args` when positional arguments are left
// over for it, gives that parameter two values (TypeError "got multiple values for argument").
// The parameters after `*args` take keywords only, and so do all of a callable that takes extra
// positional arguments without declaring `*args` (applymacro's `macro`)
template<typename Result>
JINJA2CPP_COLD_INLINE void CheckMultipleValues(const ArgInfoList& argsInfo, std::size_t posParamsCount, std::size_t eatenPosArgs, Result& result, bool& isSucceeded)
{
    std::size_t varArgs = argsInfo.size();
    std::size_t end = 0;
    for (std::size_t idx = 0; idx != argsInfo.size(); ++idx)
    {
        if (argsInfo[idx].state == Ignored && argsInfo[idx].info->name == "*args")
        {
            varArgs = std::min(varArgs, idx);
        }
        if (argsInfo[idx].state == Positional)
        {
            end = idx + 1;
        }
    }
    if (eatenPosArgs < posParamsCount && varArgs != argsInfo.size())
    {
        end = varArgs;
    }
    end = std::min(end, varArgs);
    for (std::size_t idx = 0; idx != end; ++idx)
    {
        if (argsInfo[idx].state == Keyword)
        {
            result.multipleValues = argsInfo[idx].info;
            isSucceeded = false;
            return;
        }
    }
}

// Fill default arguments (if missing) and check for mandatory. A call bound at Load leaves
// them unbound: whoever reads the parameter takes the default from the declaration, so no
// node is made for it
template<typename Result>
void FillDefaultArgs(const ArgInfoList& argsInfo, Result& result, bool& isSucceeded)
{
    for (const auto& argInfo : argsInfo)
    {
        switch (argInfo.state)
        {
        case Positional:
        case Keyword:
        case Ignored:
        case Context:
            continue;
        case NotFound:
        {
            if constexpr (std::is_same_v<Result, ParsedArguments>)
            {
                if (!IsEmpty(argInfo.info->defaultVal))
                {
                    result.args[argInfo.info->name] = argInfo.info->defaultVal;
                }
            }
            break;
        }
        case NotFoundMandatory:
            isSucceeded = false;
            break;
        }
    }
}

// Fill the extra positional and kw-args
template<typename Result, typename P>
void FillExtraArgs(const ArgInfoList& argsInfo, const P& params, std::size_t eatenPosArgs, Result& result)
{
    for (auto& [name, value] : params.kwParams)
    {
        // A keyword that names a declared parameter is bound to it
        const auto& kwName = name;
        if (std::any_of(argsInfo.begin(), argsInfo.end(), [&kwName](const ArgInfo& arg) { return arg.state == Keyword && arg.info->name == kwName; }))
        {
            continue;
        }

        result.extraKwArgs[name] = value;
    }

    // At their size: a filter that passes them on keeps them (docs/tasks/0637)
    if (eatenPosArgs < params.posParams.size())
    {
        result.extraPosArgs.reserve(params.posParams.size() - eatenPosArgs);
    }
    for (auto idx = eatenPosArgs; idx < params.posParams.size(); ++idx)
    {
        result.extraPosArgs.push_back(params.posParams[idx]);
    }
}
} // namespace

template<typename Result, typename T, typename P>
JINJA2CPP_HOT_INLINE Result ParseCallParamsImpl(const T& args, const P& params, bool& isSucceeded)
{
    ArgInfoList argsInfo(args.size());

    isSucceeded = true;

    Result result;
    if constexpr (std::is_same_v<Result, ParsedArgumentsInfo>)
    {
        result.args.resize(args.size());
    }

    int firstMandatoryIdx = MapKeywordArgs(args, params, argsInfo, result);
    auto posArgRange = FindPosArgRange(argsInfo, params.posParams.size(), firstMandatoryIdx);
    MapPositionalArgs(argsInfo, params, posArgRange, result);
    // Only a call with both kinds of argument can name one parameter twice
    if (!params.posParams.empty() && !params.kwParams.empty())
    {
        CheckMultipleValues(argsInfo, params.posParams.size(), posArgRange.eatenPosArgs, result, isSucceeded);
    }
    FillDefaultArgs(argsInfo, result, isSucceeded);
    FillExtraArgs(argsInfo, params, posArgRange.eatenPosArgs, result);

    return result;
}

ParsedArguments ParseCallParams(const std::initializer_list<ArgumentInfo>& args, const CallParams& params, bool& isSucceeded)
{
    return ParseCallParamsImpl<ParsedArguments>(args, params, isSucceeded);
}

ParsedArguments ParseCallParams(const std::vector<ArgumentInfo>& args, const CallParams& params, bool& isSucceeded)
{
    return ParseCallParamsImpl<ParsedArguments>(args, params, isSucceeded);
}

ParsedArgumentsInfo ParseCallParamsInfo(const std::vector<ArgumentInfo>& args, const CallParamsInfo& params, bool& isSucceeded)
{
    return ParseCallParamsImpl<ParsedArgumentsInfo>(args, params, isSucceeded);
}

CallParams EvaluateCallParams(const CallParamsInfo& info, RenderContext& context)
{
    CallParams result;

    result.posParams.reserve(info.posParams.size());
    for (const auto& p : info.posParams)
    {
        result.posParams.push_back(context.Nodes()[p].Evaluate(context));
    }

    for (const auto& [name, expr] : info.kwParams)
    {
        result.kwParams[name] = context.Nodes()[expr].Evaluate(context);
    }

    return result;
}

namespace
{
// f(*value): its items after the positional arguments. Python iterates an undefined value as
// empty (StrictUndefined refuses) and raises TypeError for a value that is not iterable
void AppendUnpackedArgs(const InternalValue& value, std::vector<InternalValue>& posParams)
{
    if (value.IsUndefined())
    {
        CheckUndefinedUse(value, UndefinedUse::Operator);
        return;
    }
    // A mapping converts to its keys all at once: check its size before they are copied
    if (const auto map = AsMap(value); map && !map->GetObjectClass())
    {
        CheckSequenceSize(uint64_t{ posParams.size() } + map->GetSize(), "a list");
    }
    bool isConverted = false;
    const auto items = ConvertToList(value, isConverted, false);
    if (!isConverted)
    {
        throw TemplateRuntimeError("Value after * must be an iterable, not "s + Apply<visitors::PythonTypeNameGetter>(value));
    }
    // The arguments are a sequence the template builds: f(*range(10**9)) is held to the cap
    if (const auto size = items.GetSize())
    {
        ReserveHint(posParams, posParams.size() + *size);
    }
    // An item may borrow from the value, a temporary such as a host callable's result: it keeps
    // the value alive, as an item read through a subscript does
    const bool borrows = value.ShouldExtendLifetime();
    for (auto&& item : items)
    {
        CheckSequenceSize(posParams.size() + 1, "a list");
        posParams.push_back(std::forward<decltype(item)>(item));
        if (borrows)
        {
            posParams.back().SetParentData(value);
        }
    }
}

[[noreturn]] void ThrowMultipleValues(const std::string& name)
{
    throw TemplateRuntimeError("got multiple values for keyword argument '" + name + "'");
}

// f(**value): its items after the keyword arguments, each name given once. An undefined value
// fails as Python's Undefined does when its keys are read
void AddUnpackedKwargs(const InternalValue& value, InternalDict& kwParams)
{
    CheckUndefinedUse(value, UndefinedUse::Attribute);
    const auto map = AsMap(value);
    if (!map || map->GetObjectClass() || value.IsUndefined())
    {
        throw TemplateRuntimeError("argument after ** must be a mapping, not "s + Apply<visitors::PythonTypeNameGetter>(value));
    }
    // The keyword arguments are a dict the template builds, held to the cap as one
    CheckSequenceSize(static_cast<uint64_t>(kwParams.size()) + map->GetSize(), "a dict");
    const bool borrows = value.ShouldExtendLifetime();
    for (auto& [key, item] : map->GetEntries())
    {
        if (borrows)
        {
            item.SetParentData(value);
        }
        if (!IsStringValue(key))
        {
            throw TemplateRuntimeError("keywords must be strings");
        }
        auto name = AsString(key);
        if (kwParams.find(name) != kwParams.end())
        {
            ThrowMultipleValues(name);
        }
        kwParams.emplace(std::move(name), std::move(item));
    }
}
} // namespace

CallParams EvaluateCallParams(const ArenaCallParams& info, RenderContext& context)
{
    CallParams result;
    // A copy of the view: evaluating an argument may switch the context's
    const auto nodes = context.Nodes();

    const auto posParams = nodes[info.posParams];
    result.posParams.reserve(posParams.size());
    for (const auto p : posParams)
    {
        result.posParams.push_back(nodes[p].Evaluate(context));
    }
    // Python takes *args before the keywords, wherever it is written
    if (info.dynArgs)
    {
        AppendUnpackedArgs(nodes[info.dynArgs].Evaluate(context), result.posParams);
    }

    for (const auto& param : nodes[info.kwParams])
    {
        result.kwParams[std::string(nodes.Text(param.name))] = nodes[param.value].Evaluate(context);
    }
    if (info.dynKwargs)
    {
        AddUnpackedKwargs(nodes[info.dynKwargs].Evaluate(context), result.kwParams);
    }

    return result;
}

void AddCallerParam(CallParams& params, InternalValue caller)
{
    // `{% call m(**{'caller': x}) %}` passes caller twice
    if (!params.kwParams.emplace("caller"s, std::move(caller)).second)
    {
        ThrowMultipleValues("caller");
    }
}

} // namespace helpers

NodeRef<Expression> MakeConstant(NodeArena& nodes, InternalValue constant)
{
    if (InlineScalar::Holds(constant))
    {
        return nodes.Make<ScalarConstantExpression>(constant);
    }
    return nodes.Make<ConstantExpression>(std::move(constant));
}

template<typename Params>
ArenaCallParams ArenaCallParams::Make(NodeArena& nodes, const Params& params)
{
    ArenaCallParams result;
    result.posParams = nodes.MakeSpan(params.posParams);
    if constexpr (std::is_same_v<Params, CallArgsInfo>)
    {
        result.dynArgs = params.dynArgs;
        result.dynKwargs = params.dynKwargs;
    }
    if (params.kwParams.empty())
    {
        return result;
    }
    SmallVector<ArenaKwParam, 4> kwParams;
    kwParams.reserve(params.kwParams.size());
    for (const auto& [name, expr] : params.kwParams)
    {
        kwParams.push_back({ nodes.MakeText(name), expr });
    }
    result.kwParams = nodes.MakeSpan(kwParams);
    return result;
}

template ArenaCallParams ArenaCallParams::Make(NodeArena& nodes, const CallParamsInfo& params);
template ArenaCallParams ArenaCallParams::Make(NodeArena& nodes, const CallArgsInfo& params);
} // namespace v2
} // namespace jinja2
