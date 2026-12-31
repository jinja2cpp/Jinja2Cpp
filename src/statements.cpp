#include "statements.h"

#include "call_stop.h"
#include "contracts.h"
#include "cycle_collector.h"
#include "render_failure.h"
#include "engine_errors.h"
#include "expression_evaluator.h"
#include "generation_tracker.h"
#include "generic_adapters.h"
#include "hash_map.h"
#include "host_object.h"
#include "internal_value.h"
#include "intrusive_ptr.h"
#include "load_settings.h"
#include "lookup_result.h"
#include "loop_attr.h"
#include "markup.h"
#include "name_resolver.h"
#include "node_arena.h"
#include "out_stream.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "render_workspace.h"
#include "renderer.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"
#include "template_dict.h"
#include "template_impl.h"
#include "template_slots.h"
#include "undefined.h"
#include "value_methods.h"
#include "value_visitors.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/utils/i_comparable.h>
#include <jinja2cpp/value.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

using namespace std::string_literals;

namespace jinja2
{
inline namespace v2
{

void ForStatement::Render(OutStream& os, RenderContext& values)
{
    InternalValue loopVal = values.Nodes()[m_value].Evaluate(values);

    if (m_isRecursive)
    {
        // Jinja2 renders a recursive loop into a buffer: loop(x) is a call of a macro, and generate()
        // yields the whole loop as one item
        const detail::GenerationFreeze freeze(values);
        {
            const OutStream::PieceHold pieceHold(os);
            RenderLoop(loopVal, os, values, 0);
        }
        // An item even when empty: Jinja2 yields the loop's buffer, Markup under the runtime autoescape
        if (os.WritesEachPiece())
        {
            os.MarkPiece(values.IsAutoescape());
            os.FlushPiece();
        }
        return;
    }
    RenderLoop(loopVal, os, values, 0);
}

namespace
{
// A loop over a value that is not a list: Python iterates an undefined value as empty
// (StrictUndefined refuses) and fails on anything else (`for x in none`)
void CheckIterable(const InternalValue& value)
{
    if (value.IsUndefined())
    {
        CheckUndefinedUse(value, UndefinedUse::Operator);
        return;
    }
    throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "'"s + Apply<visitors::PythonTypeNameGetter>(value) + "' object is not iterable");
}


// A target as the tree holds it: its root, then its items
using TargetNodes = Span<const TargetNode>;

// The name a target node binds, with its hash, as the tree `nodes` holds it
HashedName NameOf(const TargetNode& target, const ArenaView& nodes)
{
    return { nodes.Text(target.name), target.hash };
}

// Calls fn(item) for each item of the tuple `target`, each with its own items
template<typename Fn>
void ForEachItem(TargetNodes target, const Fn& fn)
{
    std::size_t at = 1;
    for (std::uint32_t idx = 0; idx != target[0].count; ++idx)
    {
        const auto item = target.subspan(at, target[at].size);
        fn(item);
        at += item.size();
    }
}

// A tuple of two plain names (`for k, v in ...`): its items are the two nodes after it
bool IsPairOfNames(TargetNodes target)
{
    return target[0].isTuple && target[0].count == 2 && target[1].IsPlainName() && target[2].IsPlainName();
}

// Binds `slot`, the value of a name in a scope, to `value`. An undefined value a frame bound to a name at its entry is
// one the frame did not store yet, which a block or an include passes over (UndefinedValue::atEntry); a copy of it that
// came back under its own name, through a namespace say, is a stored one (docs/tasks/0669)
JINJA2CPP_ALWAYS_INLINE void StoreName(InternalValue& slot, InternalValue&& value)
{
    slot = std::move(value);
    if (auto* undefined = GetIf<UndefinedValue>(&slot))
    {
        undefined->atEntry = false;
    }
}

// Whether a sink stores the attributes of a target itself (BlockTupleSink)
template<typename Sink, typename = void>
struct SinkSetsAttributes : std::false_type
{
};
template<typename Sink>
struct SinkSetsAttributes<Sink, std::void_t<decltype(Sink::SetsAttributes)>> : std::bool_constant<Sink::SetsAttributes>
{
};

// Where an assignment puts the names it binds: a scope, by name
struct ScopeSink
{
    ScopeRef scope;

    void Set(const TargetNode& target, InternalValue value, RenderContext& values) { StoreName(scope.ForName(NameOf(target, values.Nodes())), std::move(value)); }
};

// The slots of the names a loop binds, by each target name's place among them; `shift`
// moves past the loop's own slots to those of its filter
struct SlotSink
{
    // The loop's slots, from that of `loop`
    Span<Slot> slots;
    std::uint16_t shift = 0;

    void Set(const TargetNode& target, InternalValue value, RenderContext& values) const { values.BindSlot(slots[target.slot.value + shift], target.hash, std::move(value)); }
};

// A namespace attribute store finds the namespace through the lookup cache (AssignTo), which a
// body that makes no cached lookup must not do (HomeCall::Run): no set statement may run there
static_assert(!detail::NeedsNoContext(NodeKind::SetLineStmt) && !detail::NeedsNoContext(NodeKind::SetRawBlockStmt) && !detail::NeedsNoContext(NodeKind::SetFilteredBlockStmt));

// The items of a plain list or tuple the template owns, which a walk would give in this order; null for anything else
// (a set, a view, a generator, a host's list the template has not written to)
const InternalValueList* PlainListItems(const InternalValue& value)
{
    const auto list = AsList(value);
    if (!list || list->GetIteratorKind() != IteratorKind::None || !list->HasMutableItems())
    {
        return nullptr;
    }
    return list->GetMutableItems();
}

// Whether a filtered loop over a tuple of names can yield the item as it is, with nothing Jinja2 does differently: it
// is a tuple of its own already (a pair of dict.items() too), or a list that unpacks the same again and that no one can
// read as `loop.previtem` or `loop.nextitem` (`loopVisible`)
bool KeepsFilteredItem(TargetNodes target, const InternalValue& item, bool loopVisible)
{
    const auto& root = target[0];
    if (root.size != root.count + 1U)
    {
        return false;
    }
    if (GetIf<KeyValuePair>(&item))
    {
        return true;
    }
    if (const auto list = AsList(item))
    {
        return list->IsTuple() || (!loopVisible && PlainListItems(item) != nullptr);
    }
    const auto map = AsMap(item);
    const auto* host = map ? map->GetHostObject() : nullptr;
    return host != nullptr && (host->IsTuple() || (!loopVisible && host->IsSequence()));
}

// What Jinja2 yields for a filtered loop over a tuple of names (docs/tasks/0725): a tuple of what the filter unpacked,
// not the item, which may be read once only (a generator) and which the body unpacks again. One that cannot be unpacked
// stays for AssignTo to report
InternalValue TupleForTarget(TargetNodes target, const InternalValue& item, RenderContext& values)
{
    const auto& root = target[0];
    const auto map = AsMap(item);
    ListAdapter source;
    if (const auto* pair = GetIf<KeyValuePair>(&item))
    {
        source = ListAdapter::CreateAdapter(InternalValueList{ pair->key, pair->value });
    }
    else if (!map || !map->GetIteration(source))
    {
        // A host's struct whose names are read by attribute, or an object that is not iterable
        if (map && (map->GetObjectClass() || (map->HasAttributes() && std::all_of(target.begin() + 1, target.end(), [](const TargetNode& t) { return t.IsPlainName(); }))))
        {
            return item;
        }
        bool isConverted = false;
        source = ConvertToList(item, isConverted, false);
        if (!isConverted)
        {
            return item;
        }
    }
    // One item past the targets is enough to tell that there are too many
    InternalValueList items;
    for (const auto& element : source)
    {
        items.push_back(element);
        if (items.size() > root.count)
        {
            break;
        }
    }
    if (items.size() == root.count)
    {
        std::size_t idx = 0;
        ForEachItem(target, [&items, &idx, &values](TargetNodes sub) {
            // A nested tuple is part of the item the loop yields, which `loop` shows
            if (sub[0].isTuple && !KeepsFilteredItem(sub, items[idx], true))
            {
                items[idx] = TupleForTarget(sub, items[idx], values);
            }
            ++idx;
        });
    }
    auto tuple = ListAdapter::CreateAdapter(std::move(items));
    tuple.MarkAsTuple();
    InternalValue result(std::move(tuple));
    // What was taken out of the item may borrow from it
    result.SetParentData(item);
    return result;
}

// Python's assignment to a target: a name takes the value; a tuple `a, (b, c)` iterates
// the value, which must yield exactly as many items as the tuple has targets, and assigns
// them in turn, so a dict gives its keys. A host object (a reflected struct or another
// user-provided map, which Python could not unpack) is the exception: a tuple of names
// takes its values by name (`set first, last = person`), as Jinja2C++ always has
template<typename Sink>
void AssignTo(TargetNodes target, InternalValue value, Sink& sink, RenderContext& values) // NOLINT(readability-function-cognitive-complexity): score 32, kept whole (task 0600)
{
    const auto& root = target[0];
    const auto& nodes = values.Nodes();
    if (!root.attr.empty())
    {
        if constexpr (SinkSetsAttributes<Sink>::value)
        {
            sink.SetAttr(target, std::move(value), values);
        }
        else
        {
            // `set ns.attr = ...` changes a namespace() object wherever it is defined
            // Through the lookup cache, as a read of the name: a body that makes no cached lookup
            // (HomeCall::Run) has no set statement (detail::NeedsNoContext)
            const auto found = values.FindValueCached(nodes.KeyOf(root.name), root.cacheSlot, [&root, &nodes] { return NameOf(root, nodes); });
            const auto ns = found ? AsMap(*found) : std::nullopt;
            if (!ns || !ns->IsNamespace())
            {
                throw TemplateRuntimeError("cannot assign attribute on non-namespace object");
            }
            // The store may close a reference cycle, which the render frees when it ends
            methods::NoteContainerStore(*found, value);
            // A namespace keeps its attributes in a dict of its own (SharedDictAdapter): stored
            // there directly, the name is built only for one it has not and the value moves in (docs/tasks/0629)
            auto* items = ns->GetMutableItems();
            JINJA2CPP_ASSERT(items);
            const auto attr = nodes.Text(root.attr);
            // An attribute it has takes the value in place, with one lookup
            if (auto old = items->FindName(attr); old != items->end())
            {
                // ... and what it replaces may be one that a template module's earlier call made
                if (CycleCollector::InModuleCall())
                {
                    CycleCollector::NoteDropped(old->second);
                }
                old->second = std::move(value);
                return;
            }
            items->SetString(std::string(attr), std::move(value));
        }
        return;
    }
    if (!root.isTuple)
    {
        sink.Set(root, std::move(value), values);
        return;
    }

    const std::size_t count = root.count;
    // The items of a tuple of names are the nodes after it
    const bool allNames = root.size == count + 1 && std::all_of(target.begin() + 1, target.end(), [](const TargetNode& t) { return t.IsPlainName(); });
    const auto map = AsMap(value);
    // A host's list or tuple of two is read straight into the targets, with no list of the engine made of it
    // (docs/tasks/0713)
    if (const auto* host = map && count == 2 ? map->GetHostObject() : nullptr)
    {
        std::array<InternalValue, 2> pair;
        if (host->UnpackPair(pair[0], pair[1]))
        {
            std::size_t idx = 0;
            ForEachItem(target, [&pair, &idx, &sink, &values](TargetNodes item) { AssignTo(item, std::move(pair[idx++]), sink, values); });
            return;
        }
    }
    // An object (namespace(), cycler(), joiner()) is neither a mapping nor iterable; `loop`
    // is iterable
    if (ListAdapter items; map && map->GetIteration(items))
    {
        AssignTo(target, InternalValue(ListAdapter::CreateAdapter(items.ToValueList())), sink, values);
        return;
    }
    if (map && map->GetObjectClass())
    {
        throw TemplateRuntimeError("cannot unpack non-iterable "s + map->GetObjectClass() + " object");
    }
    if (allNames && map && map->HasAttributes())
    {
        for (const auto& t : target.subspan(1))
        {
            sink.Set(t, Subscript(value, std::string(nodes.Text(t.name)), &values), values);
        }
        return;
    }

    // On the stack for up to four targets, the common `for k, v in ...` (docs/tasks/0630)
    SmallVector<InternalValue, 4> items;
    if (const auto* pair = GetIf<KeyValuePair>(&value))
    {
        items.push_back(pair->key);
        items.push_back(pair->value);
    }
    else if (const auto* own = PlainListItems(value))
    {
        // A list or a tuple the template made (an item of dict.items() too): its items read in place, with no
        // enumerator made to walk them (docs/tasks/0673)
        const auto taken = std::min(own->size(), count + 1);
        items.assign(own->begin(), std::next(own->begin(), static_cast<std::ptrdiff_t>(taken)));
    }
    else
    {
        bool isConverted = false;
        auto list = ConvertToList(value, isConverted, false);
        if (!isConverted)
        {
            throw TemplateRuntimeError("cannot unpack non-iterable value");
        }
        // One item past the targets is enough to tell that there are too many
        for (const auto& item : list)
        {
            items.push_back(item);
            if (items.size() > count)
            {
                break;
            }
        }
    }

    if (items.size() > count)
    {
        throw TemplateRuntimeError("too many values to unpack (expected " + std::to_string(count) + ")");
    }
    if (items.size() < count)
    {
        throw TemplateRuntimeError("not enough values to unpack (expected " + std::to_string(count) + ", got " + std::to_string(items.size()) + ")");
    }

    std::size_t idx = 0;
    ForEachItem(target, [&items, &idx, &sink, &values](TargetNodes item) { AssignTo(item, std::move(items[idx++]), sink, values); });
}

// Jinja2 tests the namespace of every attribute a tuple stores into before the tuple assigns any of its names:
// `set n, n.v = namespace(), 7` finds `n` as it was before the statement (docs/tasks/0658). Jinja2 tests before it
// evaluates the value, which only changes the error a value that fails too reports. Out of line: few tuples store an
// attribute
JINJA2CPP_NOINLINE void CheckNamespaceTargets(TargetNodes target, RenderContext& values)
{
    const auto& nodes = values.Nodes();
    for (const auto& node : target)
    {
        if (node.attr.empty())
        {
            continue;
        }
        const auto found = values.FindValueCached(nodes.KeyOf(node.name), node.cacheSlot, [&node, &nodes] { return NameOf(node, nodes); });
        const auto ns = found ? AsMap(*found) : std::nullopt;
        if (!ns || !ns->IsNamespace())
        {
            throw TemplateRuntimeError("cannot assign attribute on non-namespace object");
        }
    }
}

void AssignTo(TargetNodes target, InternalValue value, ScopeRef scope, RenderContext& values)
{
    if (target[0].IsPlainName())
    {
        StoreName(scope.ForName(NameOf(target[0], values.Nodes())), std::move(value));
        return;
    }
    if (target[0].checksNamespaces)
    {
        CheckNamespaceTargets(target, values);
    }
    ScopeSink sink{ scope };
    AssignTo(target, std::move(value), sink, values);
}

} // namespace
namespace
{
// Where a loop stores its target names, found on the first item: the map keeps its
// nodes in place, so the slots survive other names being added
struct LoopTargetSlots
{
    InternalValue* single = nullptr;
    std::vector<InternalValue*> items;
};

struct LoopState;

// What the callables loop.cycle and loop.changed made share with their loop: the position
// loop.cycle cycles by and the loop their repr prints, <bound method LoopContext.cycle of
// <LoopContext 1/2>> (docs/tasks/0305). The callables do not keep the loop: one kept past a
// loop collects the rest of a filtered loop, which a callable that cycles needs not. The
// loop is read while it is in its frame, and its last position and length after
struct LoopCycleCell final : IBoundReceiver
{
    // index0 of the loop, kept up to date
    size_t index0 = 0;
    // The loop while its frame holds it; null once the frame is reused or freed
    LoopState* live = nullptr;
    // The length of the loop once it is let go of, if known by then
    std::optional<size_t> length;

    [[nodiscard]] const char* GetClassName() const override { return "LoopContext"; }
    [[nodiscard]] std::string Repr() const override;
    // The loop object while its frame holds it; undefined once it is let go of, as the cell does not keep the loop
    [[nodiscard]] InternalValue Self() const override;
};

// The state behind a loop object. The template can keep the object past the loop
// (`set ns.x = loop`), so it is shared with the loop object: the object's value owns it
struct LoopState : ValueObject
{
    ListAdapter indexedList;
    std::optional<ListAccessorEnumeratorPtr> enumerator;
    std::optional<size_t> listSize;
    // The index of the current item
    size_t index0 = 0;
    bool isLast = false;
    // Set while the loop moves to the next item, which runs the loop filter
    bool isAdvancing = false;
    int level = 0;
    // Whether the statement's body names `loop` (ForStatement::BodyReadsLoop)
    bool bodyReadsLoop = false;
    // The previous, current and next items, at index0 % 3 for the current one, so that
    // moving to the next item fetches one value and moves none
    std::array<InternalValue, 3> items;
    // A recursive loop renders its body for each loop(...) call; null otherwise
    ForStatement* recursiveStatement = nullptr;
    // The tree the recursive loop belongs to: loop(...) may be called from another template
    ArenaView recursiveNodes;
    // Where its outermost level runs, and so every level (MakeLoopRecursion)
    ClosureSite recursiveSite;
    // The output autoescape setting where the recursive loop is written: its levels escape
    // by it, and their results are Markup by it, wherever loop(...) is called
    bool recursiveAutoescape = false;
    // Whether the loop is in volatile code (RenderContext::IsVolatileAutoescape)
    bool recursiveVolatile = false;
    // Keeps recursiveNodes alive when a module frees replaced trees (docs/tasks/0482)
    std::shared_ptr<const void> recursiveOwner;
    // What the site keeps of the frames around the loop once they end (ClosureSite::CaptureOnEnd), held while the
    // loop is: a recursive loop stored past its include or macro call still resolves its body's names there
    // (docs/tasks/0502)
    std::shared_ptr<ClosureCapture> recursiveCapture;
    // The arguments of the last loop.changed() call, made on first use: a list [called,
    // *args] its callables hold as their receiver, where the cycle collector sees them
    InternalValue lastChanged;
    // Shared with the callables loop.cycle and loop.changed made, kept up to date once one
    // is made (LoopCycleCell)
    std::shared_ptr<LoopCycleCell> cycleCell;
    // The `loop` this loop runs over (IsLoopObject), whose len() is this loop's length once
    // read. It stays here once read, so that the cycle collector sees it while the
    // enumerator runs over it (docs/tasks/0390)
    InternalValue lengthOf;
    // The statement's list, asked on the first read of the length whether the template can
    // change it (HasLiveSize): then its len() at that read is the length, as Jinja2's
    // LoopContext.length takes len(iterable) then, not listSize from the start
    // (docs/tasks/0390). A view, let go of when the statement ends; asked only then, so that
    // a loop that never reads its length pays no call for it
    std::optional<ListRef> sizeOfList;
    // Whether the item after the current one is fetched, isLast telling if there is one
    bool isPeeked = false;
    // The failure of a walk over what a loop object kept past its statement had left (a dict changed in the body),
    // which Python raises only when the kept loop goes on: set by CollectRest of such a loop, thrown by the step that
    // would fetch the item after the last one collected
    std::exception_ptr keptFailure;
    // Whether the enumerator can run past the statement: over indexedList, the rest the state
    // collected (CollectRest), or over a `loop` object, which collects its own rest when kept
    // (docs/tasks/0390); not over a list of the statement
    bool keepsEnumerator = false;
    // A filtered loop over slots fetches its next item lazily, as Jinja2's LoopContext:
    // when the body is done with the current one, or earlier when the body reads `last`,
    // `nextitem`, `length` or `revindex` (docs/tasks/0091, 0154). So a namespace the body
    // writes reaches the filter of the next item. The filter then runs from wherever the
    // read was made, in the loop's frame and tree found again. Null for other loops,
    // which fetch the next item before the body runs
    const ForStatement* lazyFilter = nullptr;
    RenderContext* lazyContext = nullptr;
    // The scopes of lazyContext the filter sees: those below the body's
    size_t lazyDepth = 0;
    FrameHandle lazyFrame;
    ArenaView lazyNodes;
    // The filter's autoescape settings, which are not lazyContext's while that runs a macro of another template
    EvalContextPlace lazyPlace;

    InternalValue& Item(size_t idx) { return items[idx % items.size()]; }

    // The cell the loop.cycle and loop.changed callables share, made on first use
    const std::shared_ptr<LoopCycleCell>& CycleCell()
    {
        if (!cycleCell)
        {
            cycleCell = std::make_shared<LoopCycleCell>();
            cycleCell->index0 = index0;
            cycleCell->live = this;
        }
        return cycleCell;
    }

    void SetIndex(size_t idx)
    {
        index0 = idx;
        if (cycleCell)
        {
            cycleCell->index0 = idx;
        }
    }

    // Leaves the callables that share the cell the loop's last position and its length, if
    // known: a loop that ran out knows it without collecting the rest
    JINJA2CPP_NOINLINE_INLINE void DetachCycleCell()
    {
        cycleCell->live = nullptr;
        if (listSize)
        {
            cycleCell->length = listSize;
        }
        else if (isPeeked && isLast)
        {
            cycleCell->length = index0 + 1;
        }
        cycleCell = nullptr;
    }

    // Whether Peek runs no code of the template and does not fail: the next item is fetched, or comes from the rest the
    // loop collected when its statement ended. Not so for a loop over a `loop` (lengthOf), whose step moves that one on
    [[nodiscard]] bool KnowsNext() const { return isPeeked || !enumerator || (keepsEnumerator && !keptFailure && lengthOf.IsUndefined()); }
    // Whether GetLength collects nothing: the length is known, or that of the `loop` this one runs over is
    [[nodiscard]] bool KnowsLength() const;

    // Fetches the item after the current one, if not done yet
    void Peek()
    {
        if (!isPeeked)
        {
            PeekNow();
        }
    }
    JINJA2CPP_NOINLINE_INLINE void PeekNow()
    {
        // Peeking from inside the filter would run the filter that is running.
        // Jinja2 has no `loop` in the filter at all
        if (isAdvancing)
        {
            throw TemplateRuntimeError("'loop' is undefined in the loop filter");
        }
        // Most peeks are `loop.last` in an unfiltered loop: its enumerator alone, in this call
        if (!lazyFilter && enumerator)
        {
            auto& current = *enumerator;
            isAdvancing = true;
            isLast = !current->MoveNext();
            isAdvancing = false;
            if (!isLast)
            {
                Item(index0 + 1) = current->GetCurrent();
            }
            else if (keptFailure)
            {
                std::rethrow_exception(keptFailure);
            }
        }
        else
        {
            isLast = !FetchNext(Item(index0 + 1));
        }
        isPeeked = true;
    }

    // Moves the enumerator to the next item and stores it in `item`; false at the end
    JINJA2CPP_NOINLINE_INLINE bool FetchNext(InternalValue& item)
    {
        if (!enumerator)
        {
            return false;
        }
        isAdvancing = true;
        try
        {
            const bool hasNext = lazyFilter ? lazyFilter->FetchFiltered(*enumerator, item, *lazyContext, lazyDepth, lazyFrame, lazyNodes, lazyPlace) : (*enumerator)->MoveNext();
            if (hasNext && !lazyFilter)
            {
                item = (*enumerator)->GetCurrent();
            }
            isAdvancing = false;
            if (!hasNext && keptFailure)
            {
                std::rethrow_exception(keptFailure);
            }
            return hasNext;
        }
        catch (...)
        {
            isAdvancing = false;
            throw;
        }
    }

    // Out of line: the exception_ptr it releases gives the hot Recycle a stack protector's frame
    JINJA2CPP_NOINLINE_INLINE void ForgetKeptFailure() { keptFailure = nullptr; }

    // Readies a finished loop's state for the next loop entered on this thread
    // (docs/tasks/0133): lets go of everything the loop held, keeping the enumerator
    // only when the next loop can rebind it
    // Out of line, as are the other steps of entering and leaving a loop, to keep the
    // iteration in RenderLoop small enough to inline what it calls
    JINJA2CPP_NOINLINE_INLINE void Recycle()
    {
        // Before the length is forgotten
        if (cycleCell)
        {
            DetachCycleCell();
        }
        indexedList = ListAdapter();
        if (enumerator && !(*enumerator)->Rebind(nullptr))
        {
            enumerator.reset();
        }
        listSize.reset();
        sizeOfList.reset();
        if (keptFailure)
        {
            ForgetKeptFailure();
        }
        index0 = 0;
        isLast = false;
        isAdvancing = false;
        level = 0;
        items.fill(InternalValue());
        // Only a recursive loop has a site to let go of
        if (recursiveStatement)
        {
            recursiveSite = ClosureSite();
            recursiveCapture.reset();
        }
        recursiveStatement = nullptr;
        recursiveNodes = ArenaView();
        recursiveOwner.reset();
        // Most loops never read loop.changed: the reset is out of line, so that its temporary
        // gives this function no stack frame to guard
        if (!lastChanged.IsUndefined())
        {
            DropLastChanged();
        }
        isPeeked = false;
        keepsEnumerator = false;
        lazyFilter = nullptr;
        lazyContext = nullptr;
        lazyNodes = ArenaView();
        if (!lengthOf.IsUndefined())
        {
            DropLengthOf();
        }
    }

    JINJA2CPP_NOINLINE_INLINE void DropLastChanged() { lastChanged = InternalValue(); }
    JINJA2CPP_NOINLINE_INLINE void DropLengthOf() { lengthOf = InternalValue(); }

    // A loop object kept past a statement that ended without collecting its rest (an error
    // thrown in the body) can no longer fetch: its enumerator may run over a list the
    // statement owned, its filter in the render that failed
    void LetGoOfStatement()
    {
        // Nor read the size of its list, which may be gone
        sizeOfList.reset();
        if (!keepsEnumerator)
        {
            enumerator.reset();
        }
        lazyFilter = nullptr;
        lazyContext = nullptr;
        lazyNodes = ArenaView();
    }

    // The length of a filtered loop is known once the rest of the items are collected
    size_t GetLength()
    {
        if (listSize && !sizeOfList)
        {
            return *listSize;
        }
        return LengthOnFirstRead();
    }

    // len() of the list or the `loop` the loop runs over, kept as its length, or the length
    // the rest of the items gives
    JINJA2CPP_NOINLINE_INLINE size_t LengthOnFirstRead()
    {
        if (TakeLengthOf())
        {
            return listSize.value_or(0);
        }
        return CollectRest();
    }

    // Takes len() of the statement's list as the length if the template can change it, and
    // lets go of the list
    JINJA2CPP_NOINLINE_INLINE void TakeListSize()
    {
        if (sizeOfList->HasLiveSize()) // NOLINT(bugprone-unchecked-optional-access): asked only when set
        {
            listSize = sizeOfList->GetSize(); // NOLINT(bugprone-unchecked-optional-access): as above
        }
        sizeOfList.reset();
    }

    // Takes len() of sizeOfList or lengthOf into listSize; false when neither gives one
    JINJA2CPP_NOINLINE_INLINE bool TakeLengthOf()
    {
        if (sizeOfList)
        {
            TakeListSize();
            if (listSize)
            {
                return true;
            }
        }
        if (lengthOf.IsUndefined())
        {
            return false;
        }
        InternalValue length;
        const auto map = AsMap(lengthOf);
        // A host object: its len() when first read, as Jinja2 takes len(iterable) (docs/tasks/0441); counted from its
        // items when it has none
        if (const auto* host = map ? map->GetHostObject() : nullptr)
        {
            if (const auto hostLength = host->Len())
            {
                listSize = hostLength;
                return true;
            }
            lengthOf = InternalValue();
            return false;
        }
        if (map && map->GetLoopAttr(LoopAttr::Length, length))
        {
            if (const auto* count = GetIf<int64_t>(&length))
            {
                listSize = static_cast<size_t>(*count);
                return true;
            }
        }
        lengthOf = InternalValue();
        return false;
    }

    // Collects the items the loop has not fetched yet into a list of its own, which the loop
    // then moves through without the filter. For a filtered loop's length, and for a loop
    // object kept past its statement (`set ns.x = loop`), whose enumerator may run over a
    // list the statement owned: iterating the object goes on after the item it stopped at.
    // Returns the loop's length
    // `keptPastStatement`: the loop object outlives its statement, where a failing walk (a dict changed in the body) is
    // Python's only if the kept loop is iterated: the items collected up to it are kept, and the failure is thrown when
    // the loop goes past them (keptFailure)
    size_t CollectRest(bool keptPastStatement = false)
    {
        // Collecting the rest from inside the filter would replace the enumerator that is
        // running it. Jinja2 has no `loop` in the filter at all
        InternalValueList rest;
        try
        {
            Peek();
            // A length taken from what the loop runs over stays: Jinja2 keeps the first len()
            if (!listSize || sizeOfList)
            {
                TakeLengthOf();
            }
            // On the last item the enumerator has nothing left to collect
            if (isLast)
            {
                listSize = listSize.value_or(index0 + 1);
                enumerator.reset();
                lazyFilter = nullptr;
                return index0 + 1;
            }

            // The rest after the next item, which is fetched
            for (InternalValue item; FetchNext(item);)
            {
                CheckSequenceSize(rest.size() + 1, "a loop");
                rest.push_back(std::move(item));
            }
        }
        catch (const TemplateRuntimeError& error)
        {
            // Only the failure of a dict walk (RuntimeError in Python) waits for the loop to be iterated
            if (!keptPastStatement || lazyFilter != nullptr || std::string_view(error.what()).substr(0, 11) != "dictionary ")
            {
                throw;
            }
            // The item after the current one is fetched or not, as the failing step left it
            isAdvancing = false;
            keptFailure = std::current_exception();
            if (!listSize || sizeOfList)
            {
                try
                {
                    TakeLengthOf();
                }
                catch (const TemplateRuntimeError&) // NOLINT(bugprone-empty-catch): the length stays unknown
                {
                }
            }
        }

        const size_t length = listSize.value_or(index0 + rest.size() + 2);
        listSize = length;
        indexedList = ListAdapter::CreateAdapter(std::move(rest));
        enumerator = indexedList.GetEnumerator();
        keepsEnumerator = true;
        lazyFilter = nullptr;
        return length;
    }
};

// As Jinja2's LoopContext.__repr__, which counts the items a running loop has left. A loop
// let go of before its length was known (a `break` out of a filtered one) has no items left
// to count (docs/tasks/0366)
std::string LoopCycleCell::Repr() const
{
    if (live)
    {
        const auto loopLength = live->GetLength();
        return "<LoopContext " + std::to_string(live->index0 + 1) + "/" + std::to_string(loopLength) + ">";
    }
    if (length)
    {
        return "<LoopContext " + std::to_string(index0 + 1) + "/" + std::to_string(*length) + ">";
    }
    return "<LoopContext " + std::to_string(index0 + 1) + "/?>";
}

// Whether the loop runs over `loop`, whose len() is its length as Jinja2's LoopContext.length
// takes len(iterable): the length of the loop iterated, not the number of items it has left
// (docs/tasks/0304). Asked only of a list of unknown size
JINJA2CPP_NOINLINE_INLINE bool IsLoopObject(const InternalValue& loopVal)
{
    const auto map = AsMap(loopVal);
    if (!map || !map->Iterates())
    {
        return false;
    }
    const char* objectClass = map->GetObjectClass();
    return objectClass != nullptr && std::string_view(objectClass) == "LoopContext";
}

// Where the loop's length comes from: the size of the list, known at the start unless the
// template can change it (HasLiveSize), whose len() is taken when the length is first
// read, as Jinja2's LoopContext.length takes len(iterable) (docs/tasks/0390); or len() of
// the `loop` or the host object the loop runs over, read then too
// The length of a loop over items without a size is len() of the `loop` it runs over; a loop over a host object's
// items takes len() of the object, whatever its items give (a list subclass that overrides __iter__), as Jinja2 takes
// len(iterable) (docs/tasks/0390, 0441)
JINJA2CPP_NOINLINE_INLINE void SetLengthOfValue(LoopState& state, const InternalValue& loopVal, bool isHost)
{
    if (isHost)
    {
        state.listSize.reset();
        state.sizeOfList.reset();
        state.lengthOf = loopVal;
        return;
    }
    if (!state.listSize && IsLoopObject(loopVal))
    {
        state.lengthOf = loopVal;
    }
}

JINJA2CPP_ALWAYS_INLINE void SetLengthSource(LoopState& state, const ListAdapter& loopItems, const InternalValue& loopVal)
{
    state.sizeOfList = loopItems.Ref();
    state.listSize = loopItems.GetSize();
    const auto* map = std::get_if<detail::MapHandle>(&detail::InternalValueAccess::Data(loopVal));
    const bool isHost = map != nullptr && map->isHost;
    if (!state.listSize || isHost)
    {
        SetLengthOfValue(state, loopVal, isHost);
    }
}

// A loop object kept past the loop (`set ns.x = loop`) can no longer run the filter, which
// needs the render context, nor its enumerator, whose list the statement may own: the rest of
// the items is collected now. An unfiltered loop over `loop` goes on through the loop it runs
// over, as Jinja2's does: that loop is kept by this one's enumerator, and collects its own rest
// when it ends (docs/tasks/0390). The enumerator runs over the statement's adapter of it, which
// the state takes
JINJA2CPP_NOINLINE_INLINE void KeepLoopState(LoopState& state, bool isFiltered, const InternalValue& loopVal, ListAdapter&& loopItems)
{
    if (!isFiltered && IsLoopObject(loopVal))
    {
        // Moved: a copy of a generator's adapter would be a new generator
        state.indexedList = std::move(loopItems);
        state.keepsEnumerator = true;
        return;
    }
    state.CollectRest(true);
}

// Fetches the item after `itemIdx` once the body is done with it, through the enumerator
// alone (a loop that is not filtered lazily). True when there is one: the caller goes on to
// it, whose pass marks it not peeked again, so that only the end of the loop is stored
JINJA2CPP_ALWAYS_INLINE bool FetchAfterBody(LoopState& state, size_t itemIdx)
{
    // The loop's enumerator, which only the loop's end lets go of
    auto& enumerator = *state.enumerator; // NOLINT(bugprone-unchecked-optional-access): set while the loop runs
    state.isAdvancing = true;
    const bool hasNext = enumerator->MoveNext();
    state.isAdvancing = false;
    if (!hasNext)
    {
        state.isLast = true;
        state.isPeeked = true;
        return false;
    }
    state.Item(itemIdx + 1) = enumerator->GetCurrent();
    return true;
}

// Assigns the current item to the loop target. A plain name is stored straight into its
// slot, made by the first item so that the `else` body of an empty loop does not see the
// name. The map keeps its values in place, so the slot survives other names being added
void AssignLoopTarget(TargetNodes target, const InternalValue& item, ScopeRef scope, LoopTargetSlots& slots, RenderContext& values)
{
    static_assert(detail::KeepsValuesInPlace<InternalValueMap>::value);
    if (target[0].IsPlainName())
    {
        if (!slots.single)
        {
            slots.single = &scope.ForName(NameOf(target[0], values.Nodes()));
        }
        *slots.single = item;
        return;
    }
    // `for k, v in d|dictsort` (or d.items()): a pair goes straight into the slots of two
    // plain names, without the list of items that AssignTo unpacks through
    const auto* pair = GetIf<KeyValuePair>(&item);
    if (pair && IsPairOfNames(target))
    {
        if (slots.items.empty())
        {
            slots.items = { &scope.ForName(NameOf(target[1], values.Nodes())), &scope.ForName(NameOf(target[2], values.Nodes())) };
        }
        *slots.items[0] = pair->key;
        *slots.items[1] = pair->value;
        return;
    }
    AssignTo(target, item, scope, values);
}

// loop.changed(*values): whether the values differ from those of the previous call, kept in
// `state`, the list [called, *args] (LoopState::lastChanged)
InternalValue CallLoopChanged(const InternalValue& state, const CallParams& params, RenderContext&)
{
    if (!params.kwParams.empty())
    {
        throw TemplateRuntimeError("changed() got an unexpected keyword argument '" + params.kwParams.begin()->first + "'");
    }
    const auto list = AsList(state);
    auto* last = list ? list->GetMutableItems() : nullptr;
    // Emptied only by the cycle collector, once nothing can call this
    if (!last || last->empty())
    {
        return InternalValue();
    }
    auto isEqual = [](const InternalValue& lhs, const InternalValue& rhs) {
        return ConvertToBool(Apply2<visitors::BinaryMathOperation>(lhs, rhs, BinaryExpression::LogicalEq));
    };
    const auto& args = params.posParams;
    if (ConvertToBool(last->front()) && last->size() == args.size() + 1 && std::equal(args.begin(), args.end(), last->begin() + 1, isEqual))
    {
        return false;
    }
    // The list keeps the values, which may refer back to it through the loop's frame
    // (`loop.changed(loop)`): noted before the store, as a list's append is
    for (const auto& arg : args)
    {
        methods::NoteContainerStore(state, arg);
    }
    // In place: a loop calling with as many values each time allocates nothing past the first call
    ReserveCounted(*last, args.size() + 1);
    last->resize(args.size() + 1);
    last->front() = true;
    std::copy(args.begin(), args.end(), last->begin() + 1);
    return true;
}

// Out of line, as MakeLoopCycle: inlined, it grows the frame of every loop attribute lookup
JINJA2CPP_NOINLINE_INLINE Callable MakeLoopChanged(LoopState& state)
{
    if (state.lastChanged.IsUndefined())
    {
        state.lastChanged = ListAdapter::CreateAdapter(InternalValueList{ InternalValue(false) });
    }
    const auto& lastChanged = state.lastChanged;
    Callable result(Callable::GlobalFunc, BoundMethodCall{ lastChanged, &CallLoopChanged });
    // Each read of loop.changed is a new callable; reads on one loop compare equal
    if (const auto list = AsList(lastChanged))
    {
        result.SetBoundMethod(list->GetIdentity(), "changed", state.CycleCell());
    }
    return result;
}
// loop.cycle(*values): the value at the loop's position when it is called, as Jinja2's
// bound method, so a callable stored on one item cycles with the loop on later ones, and
// from its last position once the loop is over. Out of line, which keeps the attribute
// lookups that inline LoopAccessor::GetProperty small (Render/for_loop_vars)
JINJA2CPP_NOINLINE_INLINE Callable MakeLoopCycle(LoopState& state)
{
    std::shared_ptr<const LoopCycleCell> cell = state.CycleCell();
    Callable result(Callable::GlobalFunc, [cell](const CallParams& params, RenderContext&) -> InternalValue {
        if (!params.kwParams.empty())
        {
            throw TemplateRuntimeError("LoopContext.cycle() got an unexpected keyword argument '" + params.kwParams.begin()->first + "'");
        }
        const auto& args = params.posParams;
        if (args.empty())
        {
            throw TemplateRuntimeError("no items for cycling given");
        }
        return args[cell->index0 % args.size()];
    });
    result.SetBoundMethod(cell.get(), "cycle", cell);
    return result;
}

// loop(...): the recursion of a recursive loop; a loop without the recursive marker is
// callable in Jinja2, which then refuses
JINJA2CPP_NOINLINE_INLINE Callable MakeLoopCall(const LoopState& state)
{
    if (!state.recursiveStatement)
    {
        return Callable(Callable::GlobalFunc, [](const CallParams&, RenderContext&) -> InternalValue {
            throw TemplateRuntimeError("The loop must have the 'recursive' marker to be called recursively.");
        });
    }
    return ForStatement::MakeLoopRecursion(
        state.recursiveStatement, state.recursiveNodes, state.level, state.recursiveSite, state.recursiveAutoescape, state.recursiveVolatile, state.recursiveOwner);
}

// loop.__call__: loop(...) as the bound method it is in Jinja2, which prints
// <bound method LoopContext.__call__ of <LoopContext 1/2>> (docs/tasks/0474). The call slot
// stays a plain callable, so that a recursive loop shares no cell it does not need
JINJA2CPP_NOINLINE_INLINE Callable MakeLoopDunderCall(LoopState& state)
{
    auto result = MakeLoopCall(state);
    const auto& cell = state.CycleCell();
    result.SetBoundMethod(cell.get(), "__call__", cell);
    return result;
}

// The `loop` object. As in Jinja2's LoopContext, its attributes are computed from the
// loop state when they are looked up, so an iteration only advances the state
class LoopAccessor : public MapAccessorImpl<LoopAccessor>
{
public:
    // The accessor of a loop lives in its LoopFrame, which owns it
    explicit LoopAccessor(LoopState* state)
        : m_state(state)
    {
    }
    // A copy (the one a GenericMap keeps) owns the state on its own
    LoopAccessor(const LoopAccessor& other)
        : MapAccessorImpl<LoopAccessor>(other)
        , m_state(other.m_state)
        , m_owner(other.m_owner ? other.m_owner : ValueObjectPtr(other.m_state))
    {
    }
    LoopAccessor(LoopAccessor&&) = delete;
    LoopAccessor& operator=(const LoopAccessor&) = delete;
    LoopAccessor& operator=(LoopAccessor&&) = delete;
    ~LoopAccessor() override = default;

    [[nodiscard]] size_t GetSize() const override { return GetKeys().size(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override
    {
        auto prop = FindProperty(name);
        return prop && IsPresent(*prop);
    }
    [[nodiscard]] InternalValue GetItem(const std::string& name) const override
    {
        auto prop = FindProperty(name);
        if (!prop || !IsPresent(*prop))
        {
            return InternalValue();
        }
        return GetProperty(*prop);
    }
    [[nodiscard]] std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> result;
        for (const auto& [name, prop] : Properties())
        {
            if (IsPresent(prop))
            {
                result.emplace_back(name);
            }
        }
        return result;
    }
    [[nodiscard]] std::vector<std::string> GetKnownKeys() const override
    {
        const bool knowsNext = m_state->KnowsNext();
        const bool knowsLength = m_state->KnowsLength();
        std::vector<std::string> result;
        for (const auto& [name, prop] : Properties())
        {
            const bool needsNext = prop == Property::Last || prop == Property::NextItem;
            const bool needsLength = prop == Property::Length || prop == Property::RevIndex || prop == Property::RevIndex0;
            if ((!needsNext || knowsNext) && (!needsLength || knowsLength) && IsPresent(prop))
            {
                result.emplace_back(name);
            }
        }
        return result;
    }
    [[nodiscard]] GenericMap CreateGenericMap() const override;
    [[nodiscard]] bool ShouldExtendLifetime() const override { return true; }
    // An object, not a mapping: dictsort and items refuse it, pprint prints its repr
    [[nodiscard]] const char* GetObjectClass() const override { return "LoopContext"; }
    // Iterating it takes the rest of the loop's own items, each as (item, loop), so that the
    // running loop goes on after them: Jinja2's LoopContext.__next__ (docs/tasks/0219)
    [[nodiscard]] bool Iterates() const override { return true; }
    // `for a in loop`: (item, loop) pairs, made from the loop's state as it advances
    bool GetIteration(ListAdapter& items) const override;
    [[nodiscard]] const LoopState* State() const { return m_state; }
    [[nodiscard]] const void* GetIdentity() const override { return m_state; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const LoopAccessor*>(&other);
        if (!val)
        {
            return false;
        }
        return m_state == val->m_state;
    }

    // The numbers and flags are written straight into `value`, and a `last` already peeked
    // read in place; the rest is out of line (GetOtherLoopAttr), so that the common reads pay
    // no stack frame for the callables and temporaries the others make (docs/tasks/0391)
    bool GetLoopAttr(LoopAttr attr, InternalValue& value) const override
    {
        auto& state = *m_state;
        switch (attr)
        {
        // The neighbouring items share the loop's data, and `changed` makes a callable:
        // the generic lookup handles them
        case LoopAttr::None:
        case LoopAttr::PrevItem:
        case LoopAttr::NextItem:
        case LoopAttr::Changed:
        case LoopAttr::Call:
        case LoopAttr::DunderCall:
            return false;
        case LoopAttr::Index:
            value.SetImmediate(static_cast<int64_t>(state.index0 + 1));
            return true;
        case LoopAttr::Index0:
            value.SetImmediate(static_cast<int64_t>(state.index0));
            return true;
        case LoopAttr::First:
            value.SetImmediate(state.index0 == 0);
            return true;
        case LoopAttr::Last:
            state.Peek();
            value.SetImmediate(state.isLast);
            return true;
        case LoopAttr::Length:
            if (!state.listSize || state.sizeOfList)
            {
                break;
            }
            value.SetImmediate(static_cast<int64_t>(*state.listSize));
            return true;
        case LoopAttr::Depth:
            value.SetImmediate(static_cast<int64_t>(state.level) + 1);
            return true;
        case LoopAttr::Depth0:
            value.SetImmediate(static_cast<int64_t>(state.level));
            return true;
        default:
            break;
        }
        GetOtherLoopAttr(attr, value);
        return true;
    }

private:
    using Property = LoopAttr;

    static const std::vector<std::pair<std::string, Property>>& Properties()
    {
        static const std::vector<std::pair<std::string, Property>> properties = {
            { "index", Property::Index },
            { "index0", Property::Index0 },
            { "revindex", Property::RevIndex },
            { "revindex0", Property::RevIndex0 },
            { "first", Property::First },
            { "last", Property::Last },
            { "length", Property::Length },
            { "depth", Property::Depth },
            { "depth0", Property::Depth0 },
            { "previtem", Property::PrevItem },
            { "nextitem", Property::NextItem },
            { "cycle", Property::Cycle },
            { "changed", Property::Changed },
            { "operator()", Property::Call },
        };
        return properties;
    }

    static std::optional<Property> FindProperty(const std::string& name)
    {
        if (name == "operator()")
        {
            return Property::Call;
        }
        if (name == "__call__")
        {
            return Property::DunderCall;
        }
        const auto attr = FindLoopAttr(name);
        return attr != LoopAttr::None ? std::optional<Property>(attr) : std::nullopt;
    }

    [[nodiscard]] bool IsPresent(Property prop) const
    {
        switch (prop)
        {
        case Property::PrevItem:
            return m_state->index0 != 0;
        case Property::NextItem:
            m_state->Peek();
            return !m_state->isLast;
        default:
            return true;
        }
    }

    // Forced inline: each attribute lookup uses one property, which inlining folds the switch to
    [[nodiscard]] JINJA2CPP_ALWAYS_INLINE InternalValue GetProperty(Property prop) const
    {
        auto& state = *m_state;
        switch (prop)
        {
        case Property::Index:
            return static_cast<int64_t>(state.index0 + 1);
        case Property::Index0:
            return static_cast<int64_t>(state.index0);
        case Property::RevIndex:
            return static_cast<int64_t>(state.GetLength()) - static_cast<int64_t>(state.index0);
        case Property::RevIndex0:
            return static_cast<int64_t>(state.GetLength()) - static_cast<int64_t>(state.index0) - 1;
        case Property::First:
            return state.index0 == 0;
        case Property::Last:
            state.Peek();
            return state.isLast;
        case Property::Length:
            return static_cast<int64_t>(state.GetLength());
        case Property::Depth:
            return static_cast<int64_t>(state.level + 1);
        case Property::Depth0:
            return static_cast<int64_t>(state.level);
        case Property::PrevItem:
            return state.Item(state.index0 + 2);
        case Property::NextItem:
            state.Peek();
            return state.Item(state.index0 + 1);
        case Property::Cycle:
            return MakeLoopCycle(state);
        case Property::Changed:
            return MakeLoopChanged(state);
        case Property::Call:
            return MakeLoopCall(state);
        case Property::DunderCall:
            return MakeLoopDunderCall(state);
        case Property::None:
            break;
        }
        return InternalValue();
    }

    JINJA2CPP_NOINLINE_INLINE void GetOtherLoopAttr(LoopAttr attr, InternalValue& value) const { value = GetProperty(attr); }

    LoopState* m_state;
    // Null for the accessor of a LoopFrame, which the frame owns
    ValueObjectPtr m_owner;

    friend class LoopHostCopy;
};

// The host's copy of a `loop` that a render made (LoopAccessor::CreateGenericMap). A loop kept past its loop can be in
// a cycle through its frame (loop.changed(loop), a list the body appends `loop` to); while the host holds the copy,
// the render's walk counts the frame as held from outside, and once the render has ended nothing walks it again. So
// the host's last reference walks from the frame when it goes, as HostCopy does for a list or dict: a frame held by
// nothing but its own cycle then is freed (docs/tasks/0633). A copy made outside a render, or in a template module's
// call, which walks its values when it goes, is a plain LoopAccessor
class LoopHostCopy
{
public:
    LoopHostCopy(const LoopAccessor& accessor, std::weak_ptr<const void> token)
        : m_accessor(accessor)
        , m_token(std::move(token))
    {
    }
    LoopHostCopy(const LoopHostCopy&) = delete;
    LoopHostCopy(LoopHostCopy&&) = delete;
    LoopHostCopy& operator=(const LoopHostCopy&) = delete;
    LoopHostCopy& operator=(LoopHostCopy&&) = delete;
    ~LoopHostCopy()
    {
        // Read only once no render runs the loop: a render that still runs, on another thread too, walks the frame
        // when it ends
        if (!CycleCollector::HasEnded(m_token))
        {
            return;
        }
        std::vector<ValueObjectPtr> roots;
        try
        {
            roots.reserve(1);
        }
        catch (const std::bad_alloc&)
        {
            // The frame goes with the copy's reference; a cycle it closes leaks
            return;
        }
        // The walk's root holds the frame in place of the copy, so that the copy's reference is not counted as one
        // from outside
        roots.push_back(std::move(m_accessor.m_owner));
        CycleCollector::CollectExport(std::move(roots));
    }

    [[nodiscard]] const LoopAccessor& Get() const noexcept { return m_accessor; }

private:
    LoopAccessor m_accessor;
    std::weak_ptr<const void> m_token;
};

bool LoopState::KnowsLength() const
{
    if (sizeOfList)
    {
        return false;
    }
    if (listSize)
    {
        return true;
    }
    if (lengthOf.IsUndefined())
    {
        return !enumerator;
    }
    const auto map = AsMap(lengthOf);
    const auto* loop = map ? dynamic_cast<const LoopAccessor*>(map->GetAccessor()) : nullptr;
    return loop != nullptr && loop->State()->listSize && !loop->State()->sizeOfList;
}

GenericMap LoopAccessor::CreateGenericMap() const
{
    auto token = CycleCollector::ExportToken();
    if (!CycleCollector::IsToken(token))
    {
        return GenericMap(std::make_shared<const LoopAccessor>(*this));
    }
    // One allocation, as make_shared's: the accessor is the copy inside the holder
    auto holder = std::make_shared<const LoopHostCopy>(*this, std::move(token));
    return GenericMap(std::shared_ptr<const IMapItemAccessor>(holder, &holder->Get()));
}

} // namespace

namespace detail
{
// A loop's state and its `loop` object, made in one allocation. A frame put back into the
// pool also keeps the maps of the loop's two scopes, so that the same loop entered again
// finds its names and their nodes in place
struct LoopFrame : LoopState
{
    LoopFrame() noexcept { SetTraversable(); }
    LoopFrame(const LoopFrame&) = delete;
    LoopFrame(LoopFrame&&) = delete;
    LoopFrame& operator=(const LoopFrame&) = delete;
    LoopFrame& operator=(LoopFrame&&) = delete;
    // The callables loop.cycle made may outlive the frame
    ~LoopFrame() override
    {
        if (cycleCell)
        {
            DetachCycleCell();
        }
    }

    // A loop object the template keeps past its loop (`set ns.x = loop`) holds the list and
    // the items, which may hold it back (docs/tasks/0251)
    void Traverse(const TraverseFn& fn) const override
    {
        TraverseValue(lastChanged, fn);
        TraverseValue(lengthOf, fn);
        if (const auto* list = indexedList.Ref().GetOwner())
        {
            fn(list);
        }
        for (const auto& item : items)
        {
            TraverseValue(item, fn);
        }
        for (const auto& entry : loopScope)
        {
            TraverseValue(entry.second, fn);
        }
        for (const auto& entry : bodyScope)
        {
            TraverseValue(entry.second, fn);
        }
        for (const auto& entry : lastPassScope)
        {
            TraverseValue(entry.second, fn);
        }
    }

    // A frame the collector found garbage lets go of what Traverse passes: a cycle may close
    // through the frame alone, as a loop over a list that the body appends `loop` to holds
    // itself among its items (docs/tasks/0612)
    void Clear() const noexcept override
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): every frame is made non-const (LoopFramePool), the collector clears it through ValueObject's const interface
        auto& self = const_cast<LoopFrame&>(*this);
        // It may run over indexedList
        self.enumerator.reset();
        self.lastChanged = InternalValue();
        self.lengthOf = InternalValue();
        self.indexedList = ListAdapter();
        self.items.fill(InternalValue());
        for (auto* scope : { &self.loopScope, &self.bodyScope, &self.lastPassScope })
        {
            for (auto& entry : *scope)
            {
                entry.second = InternalValue();
            }
        }
    }

    LoopAccessor accessor{ this };
    // The loop whose names the scopes hold (ForStatement::m_loopId); 0 for none
    uint64_t loopId = 0;
    // The scope of `loop` and the loop target, and the body's scope, while the loop is
    // not running: emptied of values, but with their names
    InternalValueMap loopScope;
    InternalValueMap bodyScope;
    // A recursive loop's body scope as the last pass left it, which the closures defined in the body read once the
    // loop ends (ForStatement::KeepsLastPass, docs/tasks/0537); empty otherwise
    InternalValueMap lastPassScope;
    InternalValue* loopSlot = nullptr;
    LoopTargetSlots targetSlots;

    // Readies the frame for the loop `id`: the names another loop left would be visible
    // in this one
    JINJA2CPP_NOINLINE_INLINE void Claim(uint64_t id)
    {
        if (loopId == id)
        {
            return;
        }
        loopId = id;
        loopScope.clear();
        bodyScope.clear();
        loopSlot = nullptr;
        targetSlots = LoopTargetSlots();
    }

    // Lets go of the values in the loop's scope once it is left: the user data of the last
    // item, and `loop` itself, which would own its own frame
    void ReleaseScopeValues()
    {
        // The names the loop knows the slots of, unless unpacking added others
        const size_t known = (loopSlot ? 1U : 0U) + (targetSlots.single ? 1U : 0U) + targetSlots.items.size();
        if (loopScope.size() != known)
        {
            ReleaseAllScopeValues();
            return;
        }
        if (loopSlot)
        {
            *loopSlot = InternalValue();
        }
        if (targetSlots.single)
        {
            *targetSlots.single = InternalValue();
        }
        for (auto* slot : targetSlots.items)
        {
            *slot = InternalValue();
        }
    }
    JINJA2CPP_NOINLINE_INLINE void ReleaseAllScopeValues()
    {
        for (auto& entry : loopScope)
        {
            entry.second = InternalValue();
        }
    }
};

// The pool in RenderWorkspace holds frames where LoopFrame is incomplete (render_workspace.h)
void intrusive_ptr_add_ref(const LoopFrame* frame) noexcept
{
    intrusive_ptr_add_ref(static_cast<const ValueObject*>(frame));
}

void intrusive_ptr_release(const LoopFrame* frame) noexcept
{
    intrusive_ptr_release(static_cast<const ValueObject*>(frame));
}
} // namespace detail

InternalValue LoopCycleCell::Self() const
{
    if (!live)
    {
        return {};
    }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): every loop state is a frame's (LoopFramePool)
    auto& frame = *static_cast<detail::LoopFrame*>(live);
    return MapAdapter(&frame.accessor, ValueObjectPtr(&frame));
}

// It holds the loop object, the frame's own accessor, where the cycle collector sees it: in a
// std::function capture a kept loop over `loop` (`set ns.k = loop`) closed a cycle through the
// outer loop that nothing freed (docs/tasks/0400)
bool LoopAccessor::GetIteration(ListAdapter& items) const
{
    // Every loop state is a frame's (LoopFramePool)
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): every loop state is a frame's (LoopFramePool)
    auto& frame = *static_cast<detail::LoopFrame*>(m_state);
    items = ListAdapter::CreateGenerator(
        MapAdapter(&frame.accessor, ValueObjectPtr(&frame)),
        [state = m_state]() {
            state->Peek();
            if (state->isLast)
            {
                return false;
            }
            state->SetIndex(state->index0 + 1);
            state->isPeeked = false;
            return true;
        },
        [state = m_state](const InternalValue& loop) { return InternalValue(ListAdapter::CreateAdapter(InternalValueList{ state->Item(state->index0), loop }).MarkAsTuple()); });
    return true;
}

namespace
{
using detail::LoopFrame;

// Whether `frame` reaches itself within a few steps of what it holds: the cycle a frame kept past its loop can close
// with no container the template stored to between, as a loop over a list the body appends `loop` (or `[loop]`) to
// holds its own object among its items once the list is gone, and the rest a kept loop collects may hold it too
// (docs/tasks/0612). Bounded, as it runs at the end of every kept loop: a cycle that closes deeper goes through
// containers whose stores are noted. Allocates nothing
class FrameSelfReach
{
public:
    explicit FrameSelfReach(const LoopFrame& frame) noexcept
        : m_frame(frame)
    {
    }

    bool Found()
    {
        m_frame.Traverse([this](const ValueObject* child) { Visit(child, 1); });
        return m_found;
    }

private:
    static constexpr int MaxDepth = 3;
    static constexpr int MaxVisits = 64;

    void Visit(const ValueObject* object, int depth)
    {
        if (m_found || m_visits >= MaxVisits || !object)
        {
            return;
        }
        if (object == &m_frame)
        {
            m_found = true;
            return;
        }
        ++m_visits;
        if (depth < MaxDepth && object->IsTraversable())
        {
            object->Traverse([this, depth](const ValueObject* child) { Visit(child, depth + 1); });
        }
    }

    const LoopFrame& m_frame;
    int m_visits = 0;
    bool m_found = false;
};

bool FrameReachesItself(const LoopFrame& frame)
{
    return FrameSelfReach(frame).Found();
}

// Notes a kept frame that reaches itself, so that the collector walks from it at the render's end and its Clear
// breaks the cycle. Any other kept frame, the usual kept loop and a recursive loop over lists, is in no such cycle and
// stays unnoted, so that the notes keep no frame (and no tree it holds) past its owners. When the note cannot be
// made, out of memory, the frame lets go of what it holds: the render fails (`rethrow`) or is failing already (an
// error left the frame, LoopFramePool::Give), and a leak is not left behind
void NoteKeptFrame(LoopFrame& frame, bool rethrow)
{
    bool reaches = false;
    try
    {
        reaches = FrameReachesItself(frame);
        if (reaches)
        {
            CycleCollector::NoteStore(InternalValue(MapAdapter(&frame.accessor, ValueObjectPtr(&frame))));
        }
    }
    catch (...)
    {
        if (reaches)
        {
            frame.Clear();
        }
        if (rethrow)
        {
            throw;
        }
    }
}

// The frames of finished loops on this thread, reused by the loops entered next: an inner
// loop entered once per item of the outer one allocates nothing for its frame and inserts
// no names into its scope (docs/tasks/0133). A frame the template kept
// (`set ns.x = loop`) is never put back
class LoopFramePool
{
public:
    // A frame for the loop `id`, the one it ran in last if there is one
    static IntrusivePtr<LoopFrame> Take(uint64_t id)
    {
        // An inner loop entered again finds its frame on top
        auto& frames = Frames();
        if (!frames.empty() && frames.back()->loopId == id)
        {
            auto frame = std::move(frames.back());
            frames.pop_back();
            return frame;
        }
        return TakeOther(id);
    }

private:
    JINJA2CPP_NOINLINE_INLINE static IntrusivePtr<LoopFrame> TakeOther(uint64_t id)
    {
        auto& frames = Frames();
        if (frames.empty())
        {
            auto frame = MakeRef<LoopFrame>();
            frame->Claim(id);
            return frame;
        }
        auto found = std::find_if(frames.rbegin(), frames.rend(), [id](const auto& frame) { return frame->loopId == id; });
        auto pos = found == frames.rend() ? frames.end() - 1 : std::prev(found.base());
        auto frame = std::move(*pos);
        frames.erase(pos);
        frame->Claim(id);
        return frame;
    }

public:
    // Takes the frame back when the loop that ran in it was its only owner
    JINJA2CPP_NOINLINE_INLINE static void Give(IntrusivePtr<LoopFrame>& frame)
    {
        if (!frame)
        {
            return;
        }
        // Kept past the loop (ForStatement's collection of the rest, or an error)
        if (frame->use_count() != 1)
        {
            frame->LetGoOfStatement();
            // A loop that ended without an error noted its frame already (NoteKeptFrame); one an error left is noted
            // here, which cannot throw
            NoteKeptFrame(*frame, false);
            return;
        }
        auto& frames = Frames();
        if (frames.size() >= RenderWorkspace::MaxLoopFrames)
        {
            return;
        }
        frame->Recycle();
        frames.push_back(std::move(frame));
    }

private:
    // At most RenderWorkspace::MaxLoopFrames, deeper than any loop nesting a template has by
    // hand; recursive loops past it allocate
    static std::vector<IntrusivePtr<LoopFrame>>& Frames() { return RenderWorkspace::ForThisThread().LoopFrames(); }
};

// Gives the frame of a loop back to the pool when the loop ends, by any path
struct LoopFrameReturn
{
    explicit LoopFrameReturn(IntrusivePtr<LoopFrame>& loopFrame)
        : frame(loopFrame)
    {
    }
    LoopFrameReturn(const LoopFrameReturn&) = delete;
    LoopFrameReturn(LoopFrameReturn&&) = delete;
    LoopFrameReturn& operator=(const LoopFrameReturn&) = delete;
    LoopFrameReturn& operator=(LoopFrameReturn&&) = delete;
    ~LoopFrameReturn() { LoopFramePool::Give(frame); }

    IntrusivePtr<LoopFrame>& frame;
};

// A loop that a stopped call leaves (docs/tasks/0479) does what the end of the loop does: a loop object kept past it
// (`set ns.x = loop`) collects what it has not fetched, and the closures defined in its body keep the frame below it
// (CaptureClosures). The order is the loop's own: the scopes, then the slots, as each end has it. Collecting runs the
// filter of a filtered loop, which reads only the scopes below the loop's, as a peek from a macro does
JINJA2CPP_NOINLINE_INLINE void KeepStoppedLoop(const IntrusivePtr<LoopFrame>& state, bool isFiltered, const InternalValue& loopVal, ListAdapter& loopItems)
{
    if (state->use_count() > 2)
    {
        try
        {
            KeepLoopState(*state, isFiltered, loopVal, std::move(loopItems));
            // After the rest is collected, which may hold the frame
            NoteKeptFrame(*state, true);
        }
        catch (const std::bad_alloc&)
        {
            // Out of memory ends the render, as everywhere else: the stop does not hide it
            throw;
        }
        catch (...) // NOLINT(bugprone-empty-catch): the rest of a loop that stopped is best effort, the stop goes on
        {
        }
    }
}

} // namespace

namespace
{
// Whether a frame a failure leaves closes over its names first, as a stop does (docs/tasks/0479): a stop, or any
// failure in a context that ends before the render. There a render nested under a keeper may fail, its host swallow
// the failure and the outer render call a closure the frame stored in a shared global, which reads the names the
// frame held, as Jinja2's does (docs/tasks/0531); or in a module that ends with the host's call, whose closures later
// calls of its macros run (docs/tasks/0598); or in a host's call of a module's macro, whose later calls may run a closure
// the frame stored (docs/tasks/0608). Asked only on the failure path
bool ClosesOverOnFailure(const std::exception_ptr& failure, const RenderContext& context)
{
    if (detail::IsStop(failure) || context.EndsBeforeRender() || context.InEndingModule())
    {
        return true;
    }
    const auto* callback = context.GetRendererCallback();
    if (!callback)
    {
        return false;
    }
    return callback->InHostCall();
}

// The end of a block body or an included template that failed: the closures defined there close over its names first
// when `asked` says so (ClosesOverOnFailure). The rethrow is outside the handler, as in the body loops (renderer.h)
[[noreturn]] JINJA2CPP_NOINLINE void EndFailedFrame(RenderContext& context, const RenderContext& asked, const FrameEnd& end)
{
    auto failure = detail::TakeKept();
    if (ClosesOverOnFailure(failure, asked))
    {
        context.CaptureClosures(end);
    }
    std::rethrow_exception(std::move(failure));
}

// Renders `body`, a frame that `end` ends, in `context`: a failure ends it as EndFailedFrame says
template<typename Body, typename End>
void RenderFailingFrame(RenderContext& context, const RenderContext& asked, const Body& body, const End& end)
{
    try
    {
        body();
        return;
    }
    catch (...)
    {
        detail::KeepFailure();
    }
    EndFailedFrame(context, asked, end());
}

// The frame of slots of one call of a unit (0117 P1): taken from the thread's workspace and
// installed in the context for the call, then given back, with the frame it replaced
// installed again, on any exit. A unit without slots leaves the frame as it is
class UnitCall
{
public:
    UnitCall(RenderContext& values, UnitLayout layout)
        : m_values(values)
        , m_isActive(layout.size != 0)
    {
        if (m_isActive)
        {
            m_previous = values.InstallFrame(RenderWorkspace::ForThisThread().Take(layout));
        }
    }
    UnitCall(const UnitCall&) = delete;
    UnitCall(UnitCall&&) = delete;
    UnitCall& operator=(const UnitCall&) = delete;
    UnitCall& operator=(UnitCall&&) = delete;
    ~UnitCall()
    {
        if (m_isActive)
        {
            RenderWorkspace::ForThisThread().Release(m_values.InstallFrame(m_previous));
        }
    }

private:
    RenderContext& m_values;
    SlotFrame m_previous;
    bool m_isActive;
};

// The slots a loop or its filter bound and the view it pushed, let go of when it is left by
// an exception; a loop left normally lets go of them itself, in its own order
class SlotsGuard
{
public:
    // `names` are those of `slots`, one by one
    SlotsGuard(RenderContext& values, Span<Slot> slots, Span<const SlotName> names)
        : m_values(values)
        , m_slots(slots)
        , m_names(names)
        , m_viewCount(values.ViewCount())
    {
    }
    SlotsGuard(const SlotsGuard&) = delete;
    SlotsGuard(SlotsGuard&&) = delete;
    SlotsGuard& operator=(const SlotsGuard&) = delete;
    SlotsGuard& operator=(SlotsGuard&&) = delete;
    ~SlotsGuard() // NOLINT(bugprone-exception-escape): unbinding and dropping views free memory only
    {
        if (!m_isDone)
        {
            m_values.UnbindSlots(m_slots, m_names);
            m_values.TruncateViews(m_viewCount);
        }
    }

    // Unbinds the slots now, forgetting the cached lookups of their names
    void Unbind()
    {
        m_values.UnbindSlots(m_slots, m_names);
        m_isDone = true;
    }

private:
    RenderContext& m_values;
    Span<Slot> m_slots;
    Span<const SlotName> m_names;
    size_t m_viewCount;
    bool m_isDone = false;
};
} // namespace

Callable ForStatement::MakeLoopRecursion(ForStatement* statement,
                                         const ArenaView& nodes,
                                         int level,
                                         const ClosureSite& site,
                                         bool autoescape,
                                         bool isVolatile,
                                         std::shared_ptr<const void> treeOwner)
{
    return Callable(Callable::GlobalFunc, [statement, nodes, level, site, autoescape, isVolatile, treeOwner = std::move(treeOwner)](const CallParams& params, RenderContext& context) -> InternalValue {
        // As Python's LoopContext.__call__(iterable)
        for (const auto& kwParam : params.kwParams)
        {
            if (kwParam.first != "iterable")
            {
                throw TemplateRuntimeError("LoopContext.__call__() got an unexpected keyword argument '" + kwParam.first + "'");
            }
            if (!params.posParams.empty())
            {
                throw TemplateRuntimeError("LoopContext.__call__() got multiple values for argument 'iterable'");
            }
        }
        if (params.posParams.size() > 1)
        {
            throw TemplateRuntimeError("LoopContext.__call__() takes 2 positional arguments but " + std::to_string(params.posParams.size() + 1) + " were given");
        }
        bool isSucceeded = false;
        auto parsedParams = helpers::ParseCallParams({ { "iterable", true } }, params, isSucceeded);
        if (!isSucceeded)
        {
            throw TemplateRuntimeError("LoopContext.__call__() missing 1 required positional argument: 'iterable'");
        }

        auto var = parsedParams["iterable"];
        // Python iterates None not at all, and an undefined as empty: the level runs and renders its `else`
        // (RenderLoopInScopes, which refuses a strict undefined; docs/tasks/0654)
        if (var.IsNone())
        {
            throw TemplateRuntimeError("'NoneType' object is not iterable");
        }

        const RenderDepthGuard depthGuard;
        // Each level sees the names around the loop, wherever loop(...) is called from (a macro
        // the body calls), and not the ones of the level calling it. Under a fresh epoch:
        // what this level's body caches must not be found by the level that called it
        const HomeCall homeCall(site, context, true);
        auto& home = homeCall.Context();
        // The owner travels with the callable: what the body makes of the tree keeps it, wherever it runs (0521)
        const OwnedArenaSwitch nodesSwitch(home, nodes, &treeOwner);
        const bool isLinked = homeCall.HidesScopes(home.GetScopesCount());
        const OutputAutoescapeGuard autoescapeGuard(home, autoescape, isVolatile);
        home.EnterScope();
        if (isLinked)
        {
            home.PushFrameView({}, homeCall.Link());
        }
        // Jinja2's loop(...) returns Markup by the setting the loop is compiled under, the
        // runtime one in volatile code. A level that fails closes over the scopes it sees below the loop, through the
        // link, as a macro's body does (docs/tasks/0550)
        const size_t levelScopes = home.GetScopesCount();
        const size_t link = isLinked ? homeCall.Link() : ScopeView::NoLink;
        InternalValue result(RenderToString(home.GetRendererCallback(), [&](OutStream& stream) {
            RenderFailingFrame(home, home, [&] { statement->RenderLoop(var, stream, home, level + 1, &site); }, [levelScopes, link] { return FrameEnd::Call(levelScopes, link); });
        }));
        // So does one that ends: the closures of its body, kept by the level's loop end over this scope, see the scopes
        // below the loop through the link, as the outermost level's see them (docs/tasks/0651)
        home.CaptureClosures(FrameEnd::Call(levelScopes, link));
        result.SetMarkup(home.IsOutputAutoescape());
        if (isLinked)
        {
            home.PopFrameView();
        }
        home.ExitScope();
        return result;
    });
}

void ForStatement::RenderLoop(const InternalValue& loopVal, OutStream& os, RenderContext& values, int level, const ClosureSite* site)
{
    if (HasSlots())
    {
        // Every unit with slotted loops takes its frame when it is called (UnitCall)
        JINJA2CPP_ASSERT(values.Frame().unit == m_unit);
        RenderLoopInSlots(loopVal, os, values);
        return;
    }
    RenderLoopInScopes(loopVal, os, values, level, site);
}

// The `else` body runs in a scope of its own, as in Jinja2 (docs/tasks/0202)
void ForStatement::RenderElse(OutStream& os, RenderContext& values)
{
    values.EnterScope();
    values.Nodes()[m_elseBody].Render(os, values);
    values.CaptureClosures(FrameEnd::Soft(values.GetScopesCount(), values.Nodes()[m_elseResetsAtEnd]));
    values.ExitScope();
}

namespace
{
// The reads SetRecursiveBody put first in `names`, without a name, and the stores after them
std::size_t RecursiveReadsCount(Span<const SlotName> names)
{
    return static_cast<std::size_t>(std::find_if(names.begin(), names.end(), [](const SlotName& name) { return !name.name.empty(); }) - names.begin());
}

// The end of a recursive loop that keeps no last pass. Its body is a function in Jinja2, which resets nothing as it
// ends: its closures keep its names (docs/tasks/0526). With an `else` it resets the names the body bound before it, as
// any loop does: the ones `names` has after its reads (docs/tasks/0651)
FrameEnd RecursiveLoopEnd(size_t endScopes, bool hasElse, Span<const SlotName> names)
{
    if (!hasElse)
    {
        return FrameEnd::Stopped(endScopes);
    }
    return FrameEnd::Soft(endScopes, names.subspan(RecursiveReadsCount(names)));
}

// The end of a recursive loop whose body defines closures: they keep the names its last pass left, as Jinja2's body
// function does (docs/tasks/0537). Out of line: few loops are recursive
JINJA2CPP_NOINLINE void CaptureLastPass(RenderContext& values, ScopeRef& bodyScope, InternalValueMap& lastPass, size_t endScopes, Span<const SlotName> names)
{
    bodyScope.RestoreFrom(lastPass);
    // A name an earlier pass stored and the last one did not: Jinja2's body function resolved it at the start of the
    // pass, as the frame below had it then, which the body cannot have changed since; undefined when it had none
    // (docs/tasks/0551)
    values.BindFromBelow(bodyScope, names.subspan(RecursiveReadsCount(names)));
    values.CaptureClosures(FrameEnd::Stopped(endScopes));
    bodyScope.Clear();
}

// What the outermost level of a recursive loop keeps of the frames around it, which may end before a level stored past
// them runs: the names its body reads, `reads` by hash (ForStatement::SetRecursiveBody), or every name when
// `readsAll`. Out of line: few loops outlive their frames
JINJA2CPP_NOINLINE std::shared_ptr<ClosureCapture> CaptureRecursiveSite(ClosureSite& site, RenderContext& values, Span<const SlotName> names, bool readsAll)
{
    const auto reads = names.subspan(0, RecursiveReadsCount(names));
    SmallVector<std::size_t, 16> hashes;
    hashes.reserve(reads.size());
    for (const auto& name : reads)
    {
        hashes.push_back(name.hash);
    }
    return site.CaptureOnEnd(values, Span<const std::size_t>(hashes.data(), hashes.size()), readsAll);
}
} // namespace

void ForStatement::SetRecursiveBody(NodeArena& nodes, ArenaSpan<SlotName> stores, Span<const std::size_t> reads, bool hasElse)
{
    // With an `else`, Jinja2's body function resets the names the body bound before it, as any loop does: the
    // closures read them as undefined, not as the last pass left them (docs/tasks/0651)
    m_keepsLastPass = !stores.empty() && !hasElse;
    const auto stored = nodes[stores];
    SmallVector<SlotName, 8> names;
    names.reserve(reads.size() + stored.size());
    for (const auto hash : reads)
    {
        names.push_back(SlotName{ ArenaText(), hash });
    }
    names.insert(names.end(), stored.begin(), stored.end());
    m_resetsAtEnd = nodes.MakeSpan(Span<const SlotName>(names.data(), names.size()));
}


void ForStatement::RenderLoopInScopes(const InternalValue& loopVal, OutStream& os, RenderContext& values, int level, const ClosureSite* site) // NOLINT(readability-function-cognitive-complexity): score 41, kept whole (task 0600)
{
    bool isConverted = false;
    auto loopItems = ConvertToLoopList(loopVal, isConverted);
    if (!isConverted)
    {
        CheckIterable(loopVal);
        if (m_elseBody)
        {
            RenderElse(os, values);
        }
        return;
    }
    // The filter sees the `loop` around this one, found before this one's hides it
    InternalValue outerLoop;
    if (m_filterReadsLoop)
    {
        const HashedName loopName{ "loop", HashedName::Hash("loop") };
        const auto found = values.FindValue(loopName);
        outerLoop = found ? InternalValue(*found) : MakeUndefined(values, "loop");
    }

    auto state = LoopFramePool::Take(m_loopId);
    const LoopFrameReturn frameReturn{ state };
    state->level = level;
    state->bodyReadsLoop = m_bodyReadsLoop;
    if (m_isRecursive)
    {
        state->recursiveStatement = this;
        state->recursiveNodes = values.Nodes();
        // loop(...) runs every level where the outermost one runs (ClosureSite)
        if (site)
        {
            state->recursiveSite = *site;
            state->recursiveCapture = site->Capture();
        }
        else
        {
            state->recursiveSite = ClosureSite(values);
            // Only the names its body reads, as a macro's capture: a level stored past the loop keeps no more of the
            // frames around it, so that a chain of them through a name nothing reads does not hold each tree (0539)
            if (state->recursiveSite.OutlivesItsFrames(values))
            {
                state->recursiveCapture = CaptureRecursiveSite(state->recursiveSite, values, values.Nodes()[m_resetsAtEnd], static_cast<bool>(m_ifExpr));
            }
        }
        state->recursiveAutoescape = values.IsStaticAutoescape();
        state->recursiveVolatile = values.IsVolatileAutoescape();
        state->recursiveOwner = values.TreeOwner();
    }
    auto context = values.EnterScope(std::move(state->loopScope));
    if (!state->loopSlot)
    {
        state->loopSlot = &context["loop"s];
    }
    *state->loopSlot = MapAdapter(&state->accessor, ValueObjectPtr(state));

    ListAdapter filteredList;
    auto& enumerator = state->enumerator;
    if (m_ifExpr)
    {
        filteredList = CreateFilteredAdapter(loopItems, values, std::move(outerLoop));
        enumerator = filteredList.GetEnumerator();
    }
    else
    {
        loopItems.RebindEnumerator(enumerator);
        SetLengthSource(*state, loopItems, loopVal);
    }

    bool loopRendered = false;
    // The next item is fetched after the body, or when the body peeks (`loop.last`), as
    // Jinja2's LoopContext does: a body that changes the list or iterates `loop` sees the
    // items Jinja2's does (docs/tasks/0304). A filtered loop runs its filter then too
    bool hasItem = state->FetchNext(state->Item(0));
    // One scope for the body, emptied after each pass, so `set` in the body stays local
    // to one iteration without a map being made for each
    auto bodyScope = values.EnterScope(std::move(state->bodyScope));
    auto& targetSlots = state->targetSlots;
    const auto target = values.Nodes()[m_target];
    // The scopes of the loop's end, which a call that stops closes over as the end does
    const size_t endScopes = values.GetScopesCount() - 1;
    // A recursive loop's body is a function in Jinja2: its closures read the names the last pass left (docs/tasks/0537)
    const bool keepsLastPass = m_keepsLastPass;
    bool failed = false;
    try
    {
        for (size_t itemIdx = 0; hasItem; ++itemIdx)
        {
            state->SetIndex(itemIdx);
            state->isPeeked = false;
            const auto& curValue = state->Item(itemIdx);

            AssignLoopTarget(target, curValue, context, targetSlots, values);

            values.Nodes()[m_mainBody].Render(os, values);
            if (keepsLastPass)
            {
                bodyScope.MoveTo(state->lastPassScope);
            }
            else
            {
                bodyScope.Clear();
            }

            // As in Jinja2, the `else` body is skipped only once a pass through the body has
            // finished without `break` or `continue`
            auto control = values.TakeLoopControl();
            if (control == LoopControl::Break)
            {
                break;
            }
            if (control == LoopControl::None)
            {
                loopRendered = true;
            }
            // The body took items by iterating `loop` (LoopAccessor::GetIteration): go on after them
            itemIdx = state->index0;
            if (!state->isPeeked && FetchAfterBody(*state, itemIdx))
            {
                continue;
            }
            hasItem = !state->isLast;
        }
    }
    catch (...)
    {
        failed = true;
        detail::KeepFailure();
    }
    if (failed)
    {
        // Taken: the collecting below may run calls that are guarded in turn
        auto failure = detail::TakeKept();
        // The pooled frame keeps no values past the loop, also when a capture below fails to allocate; the closures
        // read the failing pass, in the body scope
        state->lastPassScope.clear();
        if (detail::IsStop(failure))
        {
            values.CaptureClosures(FrameEnd::Stopped(endScopes));
            KeepStoppedLoop(state, static_cast<bool>(m_ifExpr), loopVal, loopItems);
        }
        else if (ClosesOverOnFailure(failure, values))
        {
            values.CaptureClosures(FrameEnd::Stopped(endScopes));
        }
        std::rethrow_exception(std::move(failure));
    }
    // A closure defined in the body and kept past the loop sees the frame below it (0373). A recursive loop's body
    // is a function in Jinja2, which resets nothing as it ends: its closures keep its names (docs/tasks/0526)
    JINJA2CPP_ASSERT(values.GetScopesCount() - 1 == endScopes);
    if (keepsLastPass)
    {
        CaptureLastPass(values, bodyScope, state->lastPassScope, endScopes, values.Nodes()[m_resetsAtEnd]);
    }
    else
    {
        values.CaptureClosures(m_isRecursive ? RecursiveLoopEnd(endScopes, static_cast<bool>(m_elseBody), values.Nodes()[m_resetsAtEnd]) : FrameEnd::Soft(endScopes, values.Nodes()[m_resetsAtEnd]));
    }
    values.ExitScope(state->bodyScope);

    // A loop object kept past the loop (`set ns.x = loop`) can no longer run the filter,
    // which needs this render context, nor its enumerator, whose list the statement may own:
    // collect the rest of the items now (copies of `loop` and the accessor a GenericMap
    // copies from it all own the state: more owners than this function and the scope mean
    // it was kept)
    if (state->use_count() > 2)
    {
        KeepLoopState(*state, static_cast<bool>(m_ifExpr), loopVal, std::move(loopItems));
        NoteKeptFrame(*state, true);
    }
    // The list may go with the statement: loop.cycle callables kept past it print its size
    if (state->cycleCell && state->sizeOfList)
    {
        state->TakeListSize();
    }
    state->sizeOfList.reset();

    values.ExitScope(state->loopScope);
    state->ReleaseScopeValues();
    if (!loopRendered && m_elseBody)
    {
        RenderElse(os, values);
    }
}

namespace
{
// A loop over two names that walks pairs (dict.items()) and whose body cannot reach `loop`: it does not name it, the loop
// has no filter, and no node of the body can hand the context to host code, which would find `loop` and could peek
// at the walk (ForStatement::SetBodyReachesContext): each step binds the key and the value straight to the names, the
// item not made
// (docs/tasks/0673). An item of a host's iterator that is no pair is unpacked into `target` as in any other loop
// (docs/tasks/0713). True when a pass finished without `break` or `continue`
JINJA2CPP_NOINLINE bool RunPairWalk(LoopState& state, IRendererBase& body, OutStream& os, RenderContext& values, ScopeRef& bodyScope, const ForStatement& loop)
{
    // Read here and not handed over: the general loop, which most loops run, keeps its registers
    const auto slots = values.Frame().slots.subspan(loop.GetFirstSlot().value, values.Nodes()[loop.GetBinderNames()].size());
    const auto target = values.Nodes()[loop.GetTarget()];
    bool rendered = false;
    auto& firstSlot = slots[target[1].slot.value];
    auto& secondSlot = slots[target[2].slot.value];
    const auto firstHash = target[1].hash;
    const auto secondHash = target[2].hash;
    // An item that is no pair, held while the body runs: what it is unpacked into may borrow from it
    InternalValue item;
    // The loop's enumerator, which only the loop's end lets go of
    auto& enumerator = *state.enumerator; // NOLINT(bugprone-unchecked-optional-access): set while the loop runs
    for (size_t itemIdx = 0;; ++itemIdx)
    {
        InternalValue first;
        InternalValue second;
        state.isAdvancing = true;
        const auto step = enumerator->MoveNextPair(first, second);
        state.isAdvancing = false;
        if (step == IListAccessorEnumerator::PairStep::End)
        {
            break;
        }
        state.SetIndex(itemIdx);
        if (step == IListAccessorEnumerator::PairStep::Pair)
        {
            values.BindSlot(firstSlot, firstHash, std::move(first));
            values.BindSlot(secondSlot, secondHash, std::move(second));
        }
        else
        {
            SlotSink sink{ slots };
            item = std::move(first);
            AssignTo(target, item, sink, values);
        }
        body.Render(os, values);
        bodyScope.Clear();
        const auto control = values.TakeLoopControl();
        if (control == LoopControl::Break)
        {
            break;
        }
        if (control == LoopControl::None)
        {
            rendered = true;
        }
    }
    state.isLast = true;
    state.isPeeked = true;
    return rendered;
}
} // namespace

void ForStatement::RenderLoopInSlots(const InternalValue& loopVal, OutStream& os, RenderContext& values) // NOLINT(readability-function-cognitive-complexity): score 40, kept whole (task 0600)
{
    // Declared first, so that the loop's slots let go of `loop` before the frame is given back
    auto state = LoopFramePool::Take(m_loopId);
    const LoopFrameReturn frameReturn{ state };
    state->bodyReadsLoop = m_bodyReadsLoop;
    // `loop`, then the targets; the frame's slots never move during the call
    const auto names = values.Nodes()[m_slotNames];
    const auto frameSlots = values.Frame().slots;
    const auto slots = frameSlots.subspan(m_firstSlot.value, names.size());
    SlotsGuard guard(values, slots, names);
    values.BindSlot(slots[0], names[0].hash, MapAdapter(&state->accessor, ValueObjectPtr(state)));

    bool isConverted = false;
    auto loopItems = ConvertToLoopList(loopVal, isConverted);
    if (!isConverted)
    {
        CheckIterable(loopVal);
        // The `else` body sees the names outside the loop, as in Jinja2
        guard.Unbind();
        if (m_elseBody)
        {
            RenderElse(os, values);
        }
        return;
    }

    // One scope for the body, emptied after each pass, so `set` in the body stays local to
    // one iteration without a map being made for each. The loop's names are seen by name
    // right below it, from the filter too, which tells that `loop` is not there yet
    auto bodyScope = values.EnterScope(std::move(state->bodyScope));
    values.PushFrameView({ slots, names, values.Nodes() });

    auto& enumerator = state->enumerator;
    loopItems.RebindEnumerator(enumerator);
    if (m_ifExpr)
    {
        // Filtered lazily (LoopState::lazyFilter): run in place here, between two passes
        // through the body, and from anywhere when the body peeks
        state->lazyFilter = this;
        state->lazyContext = &values;
        state->lazyDepth = values.GetScopesCount() - 1;
        state->lazyFrame = values.Frame().handle;
        state->lazyNodes = values.Nodes();
        state->lazyPlace = values.PlaceHere();
    }
    else
    {
        SetLengthSource(*state, loopItems, loopVal);
    }
    // The next item, filtered in place while the filter is still lazy
    auto fetchNext = [this, &state, &values, frameSlots, slots, names](InternalValue& item) {
        if (!state->lazyFilter || !state->enumerator)
        {
            return state->FetchNext(item);
        }
        state->isAdvancing = true;
        bool hasNext = false;
        if (m_filterReadsLoop)
        {
            // As in Jinja2, `loop` in the filter is the one around this loop: this one's
            // is unbound meanwhile, so a lookup passes over it
            InternalValue loopObject = std::move(static_cast<InternalValue&>(slots[0]));
            values.UnbindSlots(slots.first(1), names.first(1));
            hasNext = FilterInFrame(**state->enumerator, frameSlots, item, values);
            values.BindSlot(slots[0], names[0].hash, std::move(loopObject));
        }
        else
        {
            hasNext = FilterInFrame(**state->enumerator, frameSlots, item, values);
        }
        state->isAdvancing = false;
        return hasNext;
    };

    bool loopRendered = false;
    const auto target = values.Nodes()[m_target];
    const auto& root = target[0];
    const bool isPair = IsPairOfNames(target);
    // Whether the loop walks pairs without making them (RunPairWalk), which takes its first step itself
    const bool pairWalk = isPair && !m_bodyReadsLoop && !m_bodyReachesContext && !m_ifExpr && enumerator && (*enumerator)->YieldsPairs();
    bool hasItem = !pairWalk && fetchNext(state->Item(0));
    SlotSink sink{ slots };
    // Read once: the body may write to anything the arena holds, as far as the compiler knows
    auto* const rootSlot = root.isTuple ? nullptr : &slots[root.slot.value];
    const auto rootHash = root.hash;
    // The scopes of the loop's end, which a call that stops closes over as the end does
    const size_t endScopes = values.GetScopesCount();
    bool failed = false;
    try
    {
        if (pairWalk)
        {
            loopRendered = RunPairWalk(*state, values.Nodes()[m_mainBody], os, values, bodyScope, *this);
        }
        for (size_t itemIdx = 0; hasItem; ++itemIdx)
        {
            state->SetIndex(itemIdx);
            // The next item is fetched after the body, or when the body peeks (docs/tasks/0304)
            state->isPeeked = false;
            const auto& curValue = state->Item(itemIdx);

            if (!root.isTuple)
            {
                values.BindSlot(*rootSlot, rootHash, curValue);
            }
            else if (const auto* pair = isPair ? GetIf<KeyValuePair>(&curValue) : nullptr)
            {
                // `for k, v in d|dictsort` (or d.items()): no list of items to unpack through
                values.BindSlot(slots[target[1].slot.value], target[1].hash, pair->key);
                values.BindSlot(slots[target[2].slot.value], target[2].hash, pair->value);
            }
            else if (const auto* own = isPair ? PlainListItems(curValue) : nullptr; own && own->size() == 2)
            {
                // A tuple of two the template made, as an item of dict.items() is (docs/tasks/0673)
                values.BindSlot(slots[target[1].slot.value], target[1].hash, (*own)[0]);
                values.BindSlot(slots[target[2].slot.value], target[2].hash, (*own)[1]);
            }
            else
            {
                AssignTo(target, curValue, sink, values);
            }

            values.Nodes()[m_mainBody].Render(os, values);
            bodyScope.Clear();

            // As in Jinja2, the `else` body is skipped only once a pass through the body has
            // finished without `break` or `continue`
            auto control = values.TakeLoopControl();
            if (control == LoopControl::Break)
            {
                break;
            }
            if (control == LoopControl::None)
            {
                loopRendered = true;
            }
            // The body took items by iterating `loop` (LoopAccessor::GetIteration): go on after them
            itemIdx = state->index0;
            if (!state->isPeeked)
            {
                if (state->lazyFilter)
                {
                    state->isLast = !fetchNext(state->Item(itemIdx + 1));
                    state->isPeeked = true;
                }
                else if (FetchAfterBody(*state, itemIdx))
                {
                    continue;
                }
            }
            hasItem = !state->isLast;
        }
    }
    catch (...)
    {
        failed = true;
        detail::KeepFailure();
    }
    if (failed)
    {
        // Taken: the collecting below may run calls that are guarded in turn
        auto failure = detail::TakeKept();
        const bool isStop = detail::IsStop(failure);
        if (ClosesOverOnFailure(failure, values))
        {
            if (isStop)
            {
                KeepStoppedLoop(state, static_cast<bool>(m_ifExpr), loopVal, loopItems);
            }
            // The closures keep the loop's targets too, still in their slots (FrameEnd::Stopped)
            values.CaptureClosures(FrameEnd::Stopped(endScopes));
            guard.Unbind();
        }
        std::rethrow_exception(std::move(failure));
    }

    // A loop object kept past the loop (`set ns.x = loop`) can no longer run the filter,
    // which needs this render context, nor its enumerator, whose list the statement may own:
    // collect the rest of the items now (more owners than this function and the slot of
    // `loop` mean it was kept)
    if (state->use_count() > 2)
    {
        KeepLoopState(*state, static_cast<bool>(m_ifExpr), loopVal, std::move(loopItems));
        NoteKeptFrame(*state, true);
    }
    // The list may go with the statement: loop.cycle callables kept past it print its size
    if (state->cycleCell && state->sizeOfList)
    {
        state->TakeListSize();
    }
    state->sizeOfList.reset();
    state->lazyFilter = nullptr;

    guard.Unbind();
    JINJA2CPP_ASSERT(values.GetScopesCount() == endScopes);
    values.CaptureClosures(FrameEnd::Soft(endScopes, values.Nodes()[m_resetsAtEnd]));
    values.PopFrameView();
    values.ExitScope(state->bodyScope);
    if (!loopRendered && m_elseBody)
    {
        RenderElse(os, values);
    }
}

ArenaSpan<SlotName> ForStatement::MakeBinderNames(NodeArena& nodes)
{
    // `loop`, then each target name at the place the parser gave it, met first there
    SmallVector<SlotName, 4> names{ SlotName{ nodes.MakeText("loop"), HashedName::Hash("loop") } };
    for (const auto& target : nodes[m_target])
    {
        if (target.IsPlainName() && target.slot.value == names.size())
        {
            names.push_back({ target.name, target.hash });
        }
    }
    m_slotNames = nodes.MakeSpan(names);
    return m_slotNames;
}

void ForStatement::BindSlots(SlotIndex first, UnitId unit)
{
    m_firstSlot = first;
    m_unit = unit;
}

uint64_t ForStatement::NewLoopId()
{
    static std::atomic<uint64_t> lastId{ 0 };
    return ++lastId;
}

ListAdapter ForStatement::CreateFilteredAdapter(const ListAdapter& loopItems, RenderContext& values, InternalValue outerLoop) const
{
    // Like the slotted one below, the filter may run while another template's code does
    return ListAdapter::CreateAdapter([eo = loopItems.GetEnumerator(), this, &values, nodes = values.Nodes(), place = values.PlaceHere(), outerLoop = std::move(outerLoop)]() mutable {
        using ResultType = std::optional<InternalValue>;

        const ArenaSwitch nodesSwitch(values, nodes);
        const EvalContextScope placeScope(values, place);
        auto tempContext = values.EnterScope();
        if (m_filterReadsLoop)
        {
            tempContext["loop"s] = outerLoop;
        }
        if (!eo.has_value())
        {
            return ResultType();
        }
        auto& e = *eo;
        // Jinja2 filters a loop in a generator: a StopIteration out of the condition is a RuntimeError, not a
        // stopped call (call_stop.h), so what fails here is sealed. One guard around the loop, outside the
        // per-item path; sealed after the handler (MSVC)
        bool failed = false;
        try
        {
            for (bool finish = !e->MoveNext(); !finish; finish = !e->MoveNext())
            {
                auto curValue = e->GetCurrent();
                try
                {
                    if (const auto target = values.Nodes()[m_target]; target[0].isTuple && !KeepsFilteredItem(target, curValue, m_bodyReadsLoop || m_bodyReachesContext))
                    {
                        curValue = TupleForTarget(target, curValue, values);
                    }
                    AssignTo(values.Nodes()[m_target], curValue, tempContext, values);
                }
                catch (...)
                {
                    values.ExitScope();
                    throw;
                }

                if (ConvertToBool(values.Nodes()[m_ifExpr].Evaluate(values)))
                {
                    values.ExitScope();
                    return ResultType(std::move(curValue));
                }
            }
        }
        catch (...)
        {
            failed = true;
            detail::KeepFailure();
        }
        if (failed)
        {
            detail::RethrowKeptSealed();
        }
        values.ExitScope();

        return ResultType();
    });
}

bool ForStatement::FilterInFrame(IListAccessorEnumerator& items, Span<Slot> frameSlots, InternalValue& item, RenderContext& values) const
{
    // The filter's own slots for the target names, seen by name above the loop's
    const auto targets = static_cast<std::uint16_t>(m_slotNames.size() - 1);
    const auto slots = frameSlots.subspan(m_firstSlot.value + 1U + targets, targets);
    const auto names = values.Nodes()[m_slotNames].subspan(1);
    SlotsGuard guard(values, slots, names);
    values.PushFrameView({ slots, names, values.Nodes() });
    SlotSink sink{ frameSlots.subspan(m_firstSlot.value), targets };
    const auto target = values.Nodes()[m_target];
    const auto& root = target[0];
    auto& filter = values.Nodes()[m_ifExpr];
    // Read once: the filter may write to anything the arena holds, as far as the compiler knows
    auto* const rootSlot = root.isTuple ? nullptr : &sink.slots[root.slot.value + sink.shift];
    const auto rootHash = root.hash;
    bool isFound = false;
    // Jinja2 filters a loop in a generator: a StopIteration out of the condition is a RuntimeError, not a stopped
    // call (call_stop.h), so what fails here is sealed. One guard around the loop, outside the per-item path;
    // sealed after the handler (MSVC)
    bool failed = false;
    try
    {
        while (items.MoveNext())
        {
            // The items the filter skips render no body, and a plain name or constant checks nothing: each item is a
            // render step here (Settings::Limits::maxRenderSteps), and reaches a host's poll (RenderOptions::poll) in a
            // template loaded without limits too
            CheckStack();
            // A plain name, the common case, takes the item into its slot and gives it back when
            // it is kept, without a copy
            if (rootSlot)
            {
                auto& slot = *rootSlot;
                values.BindSlot(slot, rootHash, items.GetCurrent());
                if (ConvertToBool(filter.Evaluate(values)))
                {
                    item = std::move(static_cast<InternalValue&>(slot));
                    isFound = true;
                    break;
                }
                continue;
            }
            auto curValue = items.GetCurrent();
            if (!KeepsFilteredItem(target, curValue, m_bodyReadsLoop || m_bodyReachesContext))
            {
                curValue = TupleForTarget(target, curValue, values);
            }
            AssignTo(target, curValue, sink, values);
            if (ConvertToBool(filter.Evaluate(values)))
            {
                item = std::move(curValue);
                isFound = true;
                break;
            }
        }
    }
    catch (...)
    {
        failed = true;
        detail::KeepFailure();
    }
    if (failed)
    {
        detail::RethrowKeptSealed();
    }
    guard.Unbind();
    values.PopFrameView();
    return isFound;
}

bool ForStatement::FetchFiltered(ListAccessorEnumeratorPtr& items,
                                 InternalValue& item,
                                 RenderContext& values,
                                 size_t depth,
                                 FrameHandle handle,
                                 const ArenaView& nodes,
                                 const EvalContextPlace& place) const
{
    // A peek runs the filter wherever the body read `loop`, which a macro the body calls can
    // do while the macro's frame and tree are installed: it installs the loop's frame again,
    // found by its handle, which fails loudly once the loop's unit call is over, and the
    // loop's tree. As in Jinja2, the filter sees the names around the loop, not the ones the
    // body set so far (nor this loop's `loop`): it runs in a context that sees only the
    // scopes below the body's
    const ArenaSwitch nodesSwitch(values, nodes);
    const auto frame = RenderWorkspace::ForThisThread().Resolve(handle);
    // On `values`: a `self` the filter is the first to read is made there, and stays (docs/tasks/0717)
    const EvalContextScope placeScope(values, place);
    RenderContext filterContext(values, depth);
    filterContext.InstallFrame(frame);
    return FilterInFrame(*items, frame.slots, item, filterContext);
}

void IfStatement::Render(OutStream& os, RenderContext& values)
{
    InternalValue val = values.Nodes()[m_expr].Evaluate(values);
    const bool isTrue = ConvertToBool(val);

    if (isTrue)
    {
        values.Nodes()[m_mainBody].Render(os, values);
        return;
    }

    const auto nodes = values.Nodes();
    for (const auto b : nodes[m_elseBranches])
    {
        auto& branch = nodes[b];
        if (branch.ShouldRender(values))
        {
            branch.Render(os, values);
            break;
        }
    }
}

bool ElseBranchStatement::ShouldRender(RenderContext& values) const
{
    if (!m_expr)
    {
        return true;
    }

    return ConvertToBool(values.Nodes()[m_expr].Evaluate(values));
}

void ElseBranchStatement::Render(OutStream& os, RenderContext& values)
{
    values.Nodes()[m_mainBody].Render(os, values);
}

void SetLineStatement::Render(OutStream&, RenderContext& values)
{
    if (!m_expr)
    {
        return;
    }
    auto value = values.Nodes()[m_expr].Evaluate(values);
    AssignTo(values.Nodes()[GetTarget()], std::move(value), values.GetCurrentScope(), values);
    if (Reexports() && values.HasModuleImports())
    {
        Reexport(values);
    }
}

namespace
{
// Assigns the result of a block `set`. Jinja2 compiles `{% set d.v %}...{% endset %}` to `d['v'] = ...` with no test for
// a namespace, so it stores into a dict too, as `d.update(v=...)` does (docs/tasks/0659)
void AssignBlockAttr(TargetNodes target, InternalValue value, RenderContext& values)
{
    const auto& root = target[0];
    const auto& nodes = values.Nodes();
    // A host object takes the write itself, or refuses it (IHostObject::SetItem, docs/tasks/0672)
    const auto found = values.FindValueCached(nodes.KeyOf(root.name), root.cacheSlot, [&root, &nodes] { return NameOf(root, nodes); });
    if (found && GetHostObject(*found))
    {
        // A copy keeps the object while its own code runs
        // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): the write may drop the variable's own value
        const InternalValue object = *found;
        const auto* host = GetHostObject(object);
        const auto attr = nodes.Text(root.attr);
        if (methods::IsReadOnlyContainers(values))
        {
            throw UndefinedError("assignment to item '" + std::string(attr) + "' of '" + host->TypeName() + "' object is unsafe.", true);
        }
        host::SetItem(*host, InternalValue(std::string(attr)), value);
        return;
    }
    const auto slot = values.FindForWrite(std::string(nodes.Text(root.name)));
    if (slot && methods::StoreIntoDict(*slot, nodes.Text(root.attr), value))
    {
        return;
    }
    AssignTo(target, std::move(value), values.GetCurrentScope(), values);
}

// A block `set` of a tuple: its attributes are assigned as one attribute is, in the order of the targets
struct BlockTupleSink
{
    static constexpr bool SetsAttributes = true;
    ScopeSink names;
    void Set(const TargetNode& target, InternalValue value, RenderContext& values) { names.Set(target, std::move(value), values); }
    static void SetAttr(TargetNodes target, InternalValue value, RenderContext& values) { AssignBlockAttr(target, std::move(value), values); }
};

JINJA2CPP_NOINLINE void AssignBlockTo(TargetNodes target, InternalValue value, RenderContext& values)
{
    const auto& root = target[0];
    if (!root.attr.empty())
    {
        AssignBlockAttr(target, std::move(value), values);
        return;
    }
    // An attribute in a tuple: with no test of the namespaces before the first store, as Jinja2 makes for a `set x =` only
    // (docs/tasks/0704)
    if (root.checksNamespaces)
    {
        BlockTupleSink sink{ ScopeSink{ values.GetCurrentScope() } };
        AssignTo(target, std::move(value), sink, values);
        return;
    }
    AssignTo(target, std::move(value), values.GetCurrentScope(), values);
}
} // namespace

InternalValue SetBlockStatement::RenderBody(RenderContext& values)
{
    auto innerValues = values.Clone(true);
    TargetString result = RenderToString(values.GetRendererCallback(), [&](OutStream& stream) { values.Nodes()[m_body].Render(stream, innerValues); });
    innerValues.CaptureClosuresAtSoftEnd(values.Nodes()[m_resetsAtEnd]);
    values.SetLoopControl(innerValues.GetLoopControl());
    return result;
}

void SetRawBlockStatement::Render(OutStream&, RenderContext& values)
{
    // A block set is Markup under autoescape
    auto body = RenderBody(values);
    // A `break` or `continue` in the body leaves the variable unassigned, as in Jinja2
    if (values.HasLoopControl())
    {
        return;
    }
    body.SetMarkup(values.IsAutoescape());
    AssignBlockTo(values.Nodes()[GetTarget()], std::move(body), values);
    if (Reexports() && values.HasModuleImports())
    {
        Reexport(values);
    }
}

void SetFilteredBlockStatement::Render(OutStream&, RenderContext& values)
{
    if (!m_expr)
    {
        return;
    }
    auto body = RenderBody(values);
    if (values.HasLoopControl())
    {
        return;
    }
    // The filter takes the body as Markup under autoescape where the block is written, and
    // Jinja2 wraps the filtered value: Markup(str(result)) under autoescape at run time
    body.SetMarkup(values.IsOutputAutoescape());
    auto result = values.Nodes()[m_expr].Evaluate(body, values);
    if (values.IsAutoescape())
    {
        result = MakeMarkup(result, values.GetRendererCallback());
    }
    AssignBlockTo(values.Nodes()[GetTarget()], std::move(result), values);
    if (Reexports() && values.HasModuleImports())
    {
        Reexport(values);
    }
}

namespace
{
// Renders the block at `depth` of the stack for `name` in `blockContext`, the context
// Jinja2 passes to a block function
void RenderBlockAt(const BlocksStack& stack, std::string_view name, size_t depth, OutStream& os, RenderContext& blockContext)
{
    auto p = stack.blocks.find(name);
    if (p == stack.blocks.end() || depth >= p->second.size())
    {
        return;
    }
    // An ended stack of a render that ended before this one resolves in that render's table (SelfBlocksOf)
    const auto block = (stack.endedSlots ? *stack.endedSlots : blockContext.GetRendererCallback()->Templates()).Resolve(p->second[depth]);
    blockContext.PassOverEntryBindings();
    // The table of an ended stack owns its trees, which what the block makes keeps alive (docs/tasks/0521)
    const std::shared_ptr<const void> tableOwner = stack.endedSlots;
    const OwnedArenaSwitch nodesSwitch(blockContext, block.nodes, &tableOwner);
    // Jinja2 renders a block through a generator: a StopIteration out of it is a RuntimeError, not a stopped call
    // Sealed outside the handler: MSVC runs a handler on top of the stack of the throw, and a rethrow from it
    // would keep that stack through every template boundary the failure passes
    bool failed = false;
    try
    {
        block.node.RenderBody(os, blockContext, depth);
    }
    catch (const detail::RenderFailure&)
    {
        failed = true;
        detail::KeepFailure();
    }
    if (failed)
    {
        detail::RethrowKeptSealed();
    }
}

class TemplateFrameGuard
{
public:
    TemplateFrameGuard(RenderContext& values, TemplateFrame* frame)
        : m_values(values)
        , m_prevFrame(values.SetTemplateFrame(frame))
    {
        frame->outer = m_prevFrame;
    }
    ~TemplateFrameGuard() { m_values.SetTemplateFrame(m_prevFrame); }

    TemplateFrameGuard(const TemplateFrameGuard&) = delete;
    TemplateFrameGuard& operator=(const TemplateFrameGuard&) = delete;

private:
    RenderContext& m_values;
    TemplateFrame* m_prevFrame;
};

// Jinja2's BlockReference.__call__ takes no arguments
void CheckBlockCallParams(const CallParams& params)
{
    // Python reports a keyword argument first
    if (!params.kwParams.empty())
    {
        throw TemplateRuntimeError("BlockReference.__call__() got an unexpected keyword argument '" + params.kwParams.begin()->first + "'");
    }
    if (!params.posParams.empty())
    {
        throw TemplateRuntimeError("BlockReference.__call__() takes 1 positional argument but " + std::to_string(params.posParams.size() + 1) + " were given");
    }
}

// `callable` keeping `keepAlive` (Callable::SetKeepAlive)
Callable WithKeepAlive(Callable&& callable, std::shared_ptr<const void> keepAlive)
{
    callable.SetKeepAlive(std::move(keepAlive));
    return std::move(callable);
}

// The capture of frame `idx` of `kept`, in the chain the call read it through; null when `kept` names none
const std::shared_ptr<ClosureCapture>* CaptureOfKept(const ClosureKept& kept, size_t idx)
{
    if (idx >= kept.captures.size())
    {
        return nullptr;
    }
    for (const auto* frame = &kept.head; *frame; frame = &(*frame)->outer)
    {
        if (frame->get() == kept.captures[idx])
        {
            return frame;
        }
    }
    return nullptr;
}

// What `kept` holds of the frames a closure was defined in, into `scope`, each closure keeping
// its capture again (StrengthenCapture)
void CopyCaptured(ScopeRef& scope, const ClosureKept& kept)
{
    // An inner frame's names hide those of the frames below it
    MacroStatement::SelfCopies copies;
    for (size_t idx = kept.frames.size(); idx-- != 0;)
    {
        const MacroStatement::ReadThrough through{ &kept, idx };
        for (const auto& [name, value] : *kept.frames[idx])
        {
            scope[name] = MacroStatement::StrengthenCapture(value, &copies, through);
        }
    }
}

// CopyCaptured into the current scope of `context`, when the call `home` of a block's reference sees what its `site`
// kept: one a child stored, what the context its chain shared held (docs/tasks/0672, 0716)
void CopyCaptured(RenderContext& context, const ClosureSite& site, const ClosureHome& home)
{
    if (home.kept == ClosureHome::Kept::None)
    {
        return;
    }
    auto capture = site.Capture();
    if (capture && capture->isOfChild)
    {
        capture = std::shared_ptr<ClosureCapture>(capture->outer);
    }
    auto scope = context.GetCurrentScope();
    CopyCaptured(scope, ClosureSite::KeptOf(std::move(capture)));
}

// `self` for the blocks of `stack`, Jinja2's TemplateReference printed with the context's
// `name`: a callable per block. A call renders the block in the template `self` came from
// while that template runs (the importer, for `self` passed to an imported macro), or while
// the context of its top level is the template's (a module's, for `self` a module's macro
// stored), else in the template running then. The block sees the names of the template's top
// level, `site`, wherever it is called from, as a block function sees its template's context
// in Jinja2 (docs/tasks/0194). Once the stack has ended, the call renders the blocks it held
// (SelfBlocks), seeing the names `site` still has. `keepsCapture` false: the `self` does not
// keep what the site keeps, which keeps it (the copy of an ended include's names,
// RenderContext::KeepEndedSelf)
InternalValue MakeTemplateSelf(const BlocksStack& stack, const ClosureSite& site, std::string_view templateName, IRendererCallback* callback, bool keepsCapture = true);
InternalValue MakeSelfOf(const BlocksStack& stack, const std::shared_ptr<SelfBlocks>& owner, const ClosureSite& site, std::string_view templateName, bool keepsCapture);

// The SelfBlocks of `stack`, made on first use. Its blocks are this render's, of the table `callback` resolves them in:
// one that ends before an outer render that may call them shares the table with them (SharedTemplates, 0491)
const std::shared_ptr<SelfBlocks>& SelfBlocksOf(const BlocksStack& stack, IRendererCallback* callback)
{
    if (!stack.self)
    {
        auto self = std::make_shared<SelfBlocks>(&stack);
        if (callback)
        {
            self->ended.endedSlots = callback->SharedTemplates();
            // A module, which frees replaced trees, frees none with a slot while it lives (docs/tasks/0503)
            if (callback->KeepsTreesByValue())
            {
                self->HoldHandlesOf(callback->Templates());
            }
        }
        stack.self = std::move(self);
    }
    return stack.self;
}

// What owns the blocks of `frame`, a running template's or, in a call of a closure kept past one, an ended one's
std::shared_ptr<SelfBlocks> OwnerOfBlocks(const TemplateFrame& frame, IRendererCallback* callback)
{
    auto owner = frame.blocks->endedOf ? frame.blocks->endedOf->shared_from_this() : SelfBlocksOf(*frame.blocks, callback);
    if (owner->name.empty())
    {
        owner->name = frame.name;
    }
    return owner;
}

// Gives `frame`, made for a call of a block of `site` whose template or frames have ended, the `self` of the blocks of
// `owner` that sees what the block does. Made once for the site, not on every call: a template with many blocks would
// make one callable per block on each call (docs/tasks/0639). A `self` of an ended stack (one stored past an include or
// a module) whose site keeps nothing has nothing to cache it in
void SetSelfOfSite(TemplateFrame& frame, const std::shared_ptr<SelfBlocks>& owner, const ClosureSite& site, std::string_view templateName)
{
    if (const auto capture = site.Capture())
    {
        if (IsEmpty(capture->frameSelf))
        {
            capture->frameSelf = MakeSelfOf(*frame.blocks, owner, site, templateName, false);
        }
        frame.self = capture->frameSelf;
        frame.selfKeepsNothing = true;
    }
    else
    {
        frame.self = MakeSelfOf(*frame.blocks, owner, site, templateName, true);
    }
}

// The scopes that a block a kept `self` or super() of `home` renders sees, up to this depth. For one that the child of the
// running parent `frame` stored, Jinja2's block reads the context the templates share, with what the parent set too
// (docs/tasks/0659)
size_t LinkOfBlock(const TemplateFrame* frame, const ClosureHome& home)
{
    if (!frame || frame->ChildScopes() == 0 || home.kept != ClosureHome::Kept::None)
    {
        return home.link;
    }
    const bool isOfChild = home.link < frame->baseDepth && home.link >= frame->baseDepth - frame->ChildScopes() && home.context->GetScopesCount() >= frame->baseDepth;
    return isOfChild ? frame->baseDepth : home.link;
}

// A block of `self` (MakeTemplateSelf), named `name`: renders it in the template `self` came
// from while that runs, else where the comment of MakeTemplateSelf says
struct SelfBlockCall
{
    // `self` may outlive the stack and the trees its names are in
    std::string name;
    std::shared_ptr<SelfBlocks> owner;
    ClosureSite site;
    // Owned: the name is the template's, whose tree has no slot when only its parent defines the blocks, so a module
    // may free it while `self` is stored (docs/tasks/0482)
    std::string templateName;

    void operator()(const CallParams& params, OutStream& stream, RenderContext& context) const
    {
        CheckBlockCallParams(params);
        auto* curFrame = context.GetTemplateFrame();
        const auto home = site.Resolve(context);
        TemplateFrame* frame = LiveFrame(curFrame, home);
        RenderContext blockContext(*home.context, LinkOfBlock(frame, home));
        WaitingEvalContext callerWaits;
        blockContext.EnterEvalContextOf(site, context, callerWaits);
        // The `self` of a scoped block call that still runs (TopLevelBlockSelf, DerivedBlockSelf): Jinja2 calls the block
        // with that call's derived context, so the block's end copies the top level for its closures, as an unscoped
        // block in the scoped one's body does (docs/tasks/0644)
        if (home.kept != ClosureHome::Kept::Frames && home.context->OwnsDerivedCaptures())
        {
            blockContext.SetSelfOf(*home.context);
        }
        // Its template has ended: the block sees what that saw (ClosureCapture, 0323)
        CopyCaptured(blockContext, site, home);
        if (home.kept == ClosureHome::Kept::Frames)
        {
            // The copy it sees goes with the call: a super() made in the block and kept past it takes its own (docs/tasks/0693)
            blockContext.SetEndsBeforeRender();
        }
        // The template has ended (an include that stored `self`): its blocks, in a frame
        // of their own
        TemplateFrame endedFrame;
        // So too, with its stack, a template that still runs when `self` sees what its top level held as a scoped block's
        // call ended (TopLevelBlockSelf, docs/tasks/0626): the frame of the template here, if any, sees the top level
        // live, and its `self`, made on first use, would be homed at this call's context
        if (!owner->live || home.kept == ClosureHome::Kept::Frames)
        {
            endedFrame.blocks = owner->live ? owner->live : &owner->ended;
            // Its top level is the copy CopyCaptured entered, if any: an unscoped block in the block sees it (docs/tasks/0626,
            // 0693)
            endedFrame.baseDepth = home.kept == ClosureHome::Kept::Frames ? blockContext.GetScopesCount() : home.link;
            endedFrame.name = templateName;
            endedFrame.SetEvalContext(blockContext.EvalContext());
            endedFrame.copy = home.kept == ClosureHome::Kept::Frames ? &blockContext.GetCurrentScope().Map() : nullptr;
            endedFrame.outer = curFrame;
            // Its scopes have ended too: a `self` in the block renders the ended blocks, seeing what this one sees. The
            // blocks' own owner renders them, which holds the table they resolve in: one made of the stack it ended
            // with would hold the calling render's, and the trees the blocks are in could go (docs/tasks/0580)
            SetSelfOfSite(endedFrame, owner, site, templateName);
            frame = &endedFrame;
        }
        if (!frame)
        {
            if (!curFrame || !curFrame->blocks)
            {
                return;
            }
            frame = curFrame;
        }
        blockContext.SetTemplateFrame(frame);
        // self.b() returns the block's output: one item of generate(), as a macro's output is
        const OutStream::PieceHold pieceHold(stream);
        RenderBlockAt(*frame->blocks, name, 0, stream, blockContext);
    }

    // The frame of the template `self` came from while that runs: one the call is in, else the frame of a context that
    // is alive, which is in place (its guard restores the one before)
    [[nodiscard]] TemplateFrame* LiveFrame(TemplateFrame* curFrame, const ClosureHome& home) const
    {
        if (!owner->live)
        {
            return nullptr;
        }
        auto* homeFrame = home.context->GetTemplateFrame();
        for (auto* f = curFrame; f; f = f->outer)
        {
            // One that sees a copy is of what is homed in its call only
            if (f->blocks == owner->live && (!f->copy || f == homeFrame))
            {
                return f;
            }
        }
        return homeFrame && homeFrame->blocks == owner->live ? homeFrame : nullptr;
    }
};

// super() of the block at `depth` of its chain: renders the block at `depth + 1` of the stack it came from, in the
// frame of that stack, wherever it is called from and once that stack has ended (stored past an include or a module
// call: SelfBlocks), as Jinja2's BlockReference does (docs/tasks/0501)
struct SuperBlockCall
{
    // Owned: super() may outlive the tree the name is in
    std::string name;
    size_t depth;
    std::shared_ptr<SelfBlocks> owner;
    ClosureSite site;

    void operator()(const CallParams& params, OutStream& stream, RenderContext& context) const
    {
        CheckBlockCallParams(params);
        // The value of the call, one item of generate() as a macro's output is
        const OutStream::PieceHold pieceHold(stream);
        const auto home = site.Resolve(context);
        const BlocksStack* stack = owner->live ? owner->live : &owner->ended;
        // Its chain's frame: the one running it, else one of its own, so that a super() in the parent block finds
        // the block above it in the same chain
        auto* chain = home.context->GetTemplateFrame();
        while (chain && chain->blocks != stack)
        {
            chain = chain->outer;
        }
        // The parent block sees the scopes below this block's, wherever super() is called from (a macro the block
        // passes it to): a context on them in the block's own
        const auto link = LinkOfBlock(chain, home);
        RenderContext superContext(*home.context, link);
        WaitingEvalContext callerWaits;
        superContext.EnterEvalContextOf(site, context, callerWaits);
        // The frames it was taken in have ended: it sees what they held (ClosureCapture)
        CopyCaptured(superContext, site, home);
        if (home.kept == ClosureHome::Kept::Frames)
        {
            // As for a block of a stored `self` (SelfBlockCall)
            superContext.SetEndsBeforeRender();
        }
        // The super() of a scoped block, or of an unscoped one in its body: Jinja2 renders the parent block with the
        // derived context, whose copy the names the parent block's body sets are not in (docs/tasks/0693)
        else if (home.context->OwnsDerivedCaptures() || home.context->ReadsSelfOfParent())
        {
            superContext.SetSelfOf(*home.context);
        }
        // Its own too when it sees the copy CopyCaptured entered, its top level then, as for a block of a stored `self`: the
        // `self` it makes sees that copy, and the running template's must not be it (docs/tasks/0693)
        const bool seesCopy = home.kept == ClosureHome::Kept::Frames;
        TemplateFrame ownFrame;
        if (!chain || seesCopy)
        {
            ownFrame.blocks = stack;
            ownFrame.baseDepth = seesCopy ? superContext.GetScopesCount() : link;
            ownFrame.outer = superContext.GetTemplateFrame();
            ownFrame.name = owner->name;
            ownFrame.SetEvalContext(superContext.EvalContext());
            ownFrame.copy = seesCopy ? &superContext.GetCurrentScope().Map() : nullptr;
            if (seesCopy)
            {
                SetSelfOfSite(ownFrame, owner, site, ownFrame.name);
            }
            superContext.SetTemplateFrame(&ownFrame);
        }
        else
        {
            // Not that of an ended template whose macro calls it back on this context (docs/tasks/0716)
            superContext.SetTemplateFrame(chain);
        }
        RenderBlockAt(*stack, name, depth + 1, stream, superContext);
    }
};

// `call`, a SelfBlockCall or a SuperBlockCall, as a value
template<typename Call>
Callable MakeBlockReference(Call&& call)
{
    Callable result(Callable::Macro, std::forward<Call>(call));
    result.SetBlockReference();
    return result;
}

// The attributes of Jinja2's BlockReference: `name`, and `super`, the reference to the block below in the chain
InternalValue AttributeOf(const std::string& name, std::size_t depth, const std::shared_ptr<SelfBlocks>& owner, const ClosureSite& site, const Callable& callable, std::string_view field)
{
    if (field == "name")
    {
        return InternalValue(name);
    }
    if (field != "super")
    {
        return {};
    }
    const auto& blocks = owner->Stack().blocks;
    const auto chain = blocks.find(name);
    if (chain == blocks.end() || depth + 1 >= chain->second.size())
    {
        // MakeUndefined says what is missing
        return {};
    }
    auto super = MakeBlockReference(SuperBlockCall{ name, depth, owner, site });
    super.SetKeepAlive(callable.ShareKeepAlive());
    return InternalValue(std::move(super));
}

// `self` of the blocks of `stack`, which `owner` renders (MakeTemplateSelf)
InternalValue MakeSelfOf(const BlocksStack& stack, const std::shared_ptr<SelfBlocks>& owner, const ClosureSite& site, std::string_view templateName, bool keepsCapture)
{
    // What the site keeps (ClosureSite::CaptureOnEnd), while the `self` lives; the caller holds it
    const std::shared_ptr<const void> keepAlive = keepsCapture ? site.Capture() : nullptr;
    InternalValueMap self;
    for (const auto& block : stack.blocks)
    {
        std::string blockName(block.first);
        self[blockName] = MakeWrapped(WithKeepAlive(MakeBlockReference(SelfBlockCall{ blockName, owner, site, std::string(templateName) }), keepAlive));
    }
    // Who it is, which a copy of it that a frame's copy rebuilds shares, to stay `sameas` it (docs/tasks/0529)
    return CreateObjectAdapter(
        std::move(self), "TemplateReference", templateName.empty() ? InternalValue(NoneValue()) : InternalValue(std::string(templateName)), std::make_shared<char>());
}

InternalValue MakeTemplateSelf(const BlocksStack& stack, const ClosureSite& site, std::string_view templateName, IRendererCallback* callback, bool keepsCapture)
{
    if (!stack.blocks.empty())
    {
        SelfBlocksOf(stack, callback);
    }
    return MakeSelfOf(stack, stack.self, site, templateName, keepsCapture);
}
} // namespace

namespace
{
const InternalValueMap* SelfBlocksOfValue(const InternalValue& value);
} // namespace

bool BlockResultIsMarkup(const Callable& callable, const RenderContext& context)
{
    const auto& function = callable.GetStatementCallable();
    if (const auto* block = function.target<SelfBlockCall>())
    {
        return context.AutoescapeOf(block->site);
    }
    const auto* super = function.target<SuperBlockCall>();
    JINJA2CPP_ASSERT(super);
    return context.AutoescapeOf(super->site);
}

InternalValue BlockReferenceAttribute(const Callable& callable, std::string_view field)
{
    if (callable.GetType() == Callable::Type::Statement)
    {
        const auto& function = callable.GetStatementCallable();
        if (const auto* block = function.target<SelfBlockCall>())
        {
            // The name the `self` of a block it renders prints, as super() takes it (OwnerOfBlocks)
            if (block->owner->name.empty())
            {
                block->owner->name = block->templateName;
            }
            return AttributeOf(block->name, 0, block->owner, block->site, callable, field);
        }
        if (const auto* super = function.target<SuperBlockCall>())
        {
            return AttributeOf(super->name, super->depth + 1, super->owner, super->site, callable, field);
        }
    }
    return {};
}

void EnterEndedTemplateFrame(RenderContext& context, std::shared_ptr<ClosureCapture> capture, HomeCallSaved& saved, size_t link)
{
    while (capture && IsEmpty(capture->endedSelf))
    {
        capture = std::shared_ptr<ClosureCapture>(capture->outer);
    }
    if (!capture)
    {
        return;
    }
    // The `self` of a template with no blocks has no stack: its frame has none either, so that a `self.b` its closures
    // read is undefined, not the caller's block (docs/tasks/0607)
    static const BlocksStack noBlocks{};
    const BlocksStack* blocks = &noBlocks;
    std::string_view templateName;
    if (const auto* items = SelfBlocksOfValue(capture->endedSelf))
    {
        // Callables, as SelfBlocksOfValue checked
        const auto* block = GetIf<Callable>(&items->begin()->second)->GetStatementCallable().target<SelfBlockCall>();
        // The template is still running (a `self` kept past a frame of it that ended): its frame is in place
        if (!block || block->owner->live)
        {
            return;
        }
        blocks = &block->owner->ended;
        templateName = block->templateName;
    }
    else if (const auto map = AsMap(capture->endedSelf); !map || !ObjectItemsOf(*map))
    {
        return;
    }
    // The copy of the template's top level, which the capture holding `self` keeps (CaptureClosures)
    auto topLevel = capture->names.lock();
    if (!topLevel)
    {
        return;
    }
    {
        auto scope = context.EnterScope();
        ClosureKept kept;
        kept.frames.push_back(std::move(topLevel));
        CopyCaptured(scope, kept);
    }
    // A block of the template called in the body has that scope below it: its closures kept past the call go on to the
    // template's capture, as those of the scope of a kept closure's frames do (docs/tasks/0668)
    context.NoteKeptScope(capture, {});
    if (link < context.GetScopesCount() - 1)
    {
        context.PushFrameView({}, link);
    }
    // A frame Enter made for the call is replaced: the new one is entered from the frame that one was (verifier)
    auto* outer = saved.callFrame ? saved.callFrame->outer : context.GetTemplateFrame();
    auto& frame = saved.callFrame.emplace();
    frame.blocks = blocks;
    frame.baseDepth = context.GetScopesCount();
    frame.name = templateName;
    frame.outer = outer;
    frame.self = capture->endedSelf;
    frame.isEnded = true;
    // HomeCall::Enter switched the context to the closure's
    frame.SetEvalContext(context.EvalContext());
    context.SetTemplateFrame(&frame);
}

bool RenderContext::ClosuresRead(size_t count, std::size_t hash) const
{
    if (!m_captures)
    {
        return false;
    }
    const auto& sites = m_captures->sites;
    return std::any_of(sites.begin(), sites.end(), [count, hash, this](const auto& site) {
        const auto capture = site.lock();
        return capture && !capture->ended && capture->depth >= count && HasScopeBelow(capture->depth, capture->serial) && capture->Reads(hash);
    });
}

void RenderContext::CaptureBlockClosures(const FrameEnd& end)
{
    if (!m_captures)
    {
        return;
    }
    // Only when a closure the end copies the names for reads `self`: making it may capture what the block sees
    if (ClosuresRead(end.count, HashedName::Hash("self")))
    {
        if (const auto self = FindSelf("self"s))
        {
            m_captures->blockSelf = std::make_unique<InternalValue>(*self);
        }
    }
    CaptureClosuresImpl(end);
}

RenderContext* RenderContext::SelfHome(size_t depth)
{
    auto* home = this;
    while (home->m_parentDepth >= depth && home->m_parent)
    {
        home = home->m_parent;
    }
    return home;
}

LookupResult RenderContext::FindSelf(const std::string& name)
{
    auto* frame = m_templateFrame;
    // A frame with no scopes of its own is an ended template's, whose `self` is made with it
    if (!frame || !frame->blocks || (frame->baseDepth == 0 && !frame->self))
    {
        return FindValue(name);
    }
    // A macro of a child that a running parent calls: the `self` the child's top level set, else the template's, never
    // one the parent set (docs/tasks/0704)
    const auto child = frame->ChildScopes() != 0 && m_selfDepth <= frame->baseDepth ? FindChildSelf(name) : ChildSelf{ frame, {} };
    if (child.value)
    {
        return child.value;
    }
    // A body that stores `self` before reading it has none of its own: Jinja2 reads it from
    // the context, where a parent finds what its child set
    if (m_selfDepth > frame->baseDepth ? m_selfFromContext : child.frame->selfFromContext)
    {
        if (auto value = FindValue(name); value || !frame->ChildSelf())
        {
            return value;
        }
        return LookupResult(*frame->ChildSelf());
    }
    // The template's base scope is its own: a `set self` at its top level wins, except in a
    // block, which sets `self` from its own scope up
    if (const auto value = FindInScopesFrom(name, frame->baseDepth == 0 ? m_selfDepth : std::max(frame->baseDepth - 1, m_selfDepth)))
    {
        return value;
    }
    // An unscoped block in a scoped one's body reads that one's `self`, as Jinja2 passes it the derived context
    auto* owner = this;
    while (owner->m_selfOwner && owner->m_selfDepth > frame->baseDepth)
    {
        owner = owner->m_selfOwner;
        if (owner->m_selfFromContext)
        {
            return owner->FindSelf(name);
        }
        // Among the scopes this context sees: a macro kept from an ended template that calls the block back runs on the
        // owner too, in scopes above those, whose `self` is that template's (docs/tasks/0716)
        if (const auto value = FindInScopesFrom(name, std::max(frame->baseDepth, owner->m_selfDepth)))
        {
            return value;
        }
    }
    // ... and in the frame of that macro's template
    auto* own = owner->m_templateFrame;
    return owner->MadeSelf(own && own->evalContextId == frame->evalContextId ? *own : *frame);
}

LookupResult RenderContext::MadeSelf(TemplateFrame& frame)
{
    // In a block that sees more than the template's top level (a scoped one in a loop, or one
    // such a block's `self` renders), `self` passes on what it sees: Jinja2's TemplateReference
    // of the block's derived context. One per block call, kept by its context
    if (m_selfDepth > frame.baseDepth + 1)
    {
        return DerivedBlockSelf(frame);
    }
    // In a scoped block called at the top level, `self` is the TemplateReference of the block's derived context too: a
    // snapshot of the top level once the call has ended (docs/tasks/0626)
    if (m_selfDepth == frame.baseDepth + 1)
    {
        auto* block = this;
        while (block->m_parentDepth > frame.baseDepth && block->m_parent)
        {
            block = block->m_parent;
        }
        if (block->m_ownsDerivedCaptures && block->m_parentDepth == frame.baseDepth && block->RunsTemplateOf(frame))
        {
            return TopLevelBlockSelf(frame, *block);
        }
    }
    if (!frame.self)
    {
        frame.self = MakeSelfAt(frame, frame.baseDepth, nullptr);
    }
    else if (frame.selfKeepsNothing)
    {
        // Strong for this call only: the capture holds the cached one, which must not hold it (docs/tasks/0639)
        frame.self = MacroStatement::StrengthenCapture(*frame.self);
        frame.selfKeepsNothing = false;
    }
    return LookupResult(*frame.self);
}

bool RenderContext::RunsTemplateOf(const TemplateFrame& frame) const
{
    const auto* own = m_templateFrame;
    while (own && (own->blocks != frame.blocks || own->baseDepth != frame.baseDepth))
    {
        own = own->outer;
    }
    return own != nullptr;
}

RenderContext::ChildSelf RenderContext::FindChildSelf(const std::string& name) const
{
    const HashedName hashed{ name, HashedName::Hash(name) };
    size_t count = m_scopes.size();
    size_t limit = m_parentDepth;
    size_t entryPassDepth = m_entryPassDepth;
    // The walk of FindValueWithViews, up to the link of a closure body the code is in
    for (const auto* ctx = this; ctx;)
    {
        size_t link = ScopeView::NoLink;
        if (ctx->FindInScopesWithViews(count, hashed, link, entryPassDepth))
        {
            // A name of the macro's own, or of a frame in it
            return { m_templateFrame, {} };
        }
        if (link != ScopeView::NoLink)
        {
            if (ctx->HidesParentScopes(link))
            {
                // The frame of that template, past those of its parents and of the includes that call the code
                const auto* child = m_templateFrame->outer;
                while (child && (child->blocks != m_templateFrame->blocks || child->baseDepth > link))
                {
                    child = child->outer;
                }
                return { child ? child : m_templateFrame, ctx->FindChainAlias(link, hashed) };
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
    return { m_templateFrame, {} };
}

InternalValue RenderContext::MakeSelfAt(const TemplateFrame& frame, size_t depth, RenderContext* derivedHome)
{
    // The context whose scopes the template's top level set, or a scoped block saw, which may
    // run below this one (a `with` or a block): `self` outlives those
    auto* home = derivedHome ? derivedHome : SelfHome(depth);
    ClosureSite site(*home, depth);
    site.SetEvalContextOf(frame);
    // An included template's `self` stored past the include sees what the include saw (0323)
    std::shared_ptr<const void> keepAlive;
    if (site.OutlivesItsFrames(*home))
    {
        // Its blocks read any name
        const auto capture = site.CaptureOnEnd(*home, {}, true);
        // The top level of a block in a kept closure is the derived context the closure kept (BlockStatement::Render):
        // its blocks are that one's, and its `self` is made once, not on every call (docs/tasks/0639)
        if (capture && capture->ended && capture->blocks && frame.blocks == &capture->blocks->Stack())
        {
            if (IsEmpty(capture->frameSelf))
            {
                capture->frameSelf = MakeSelfOf(*frame.blocks, capture->blocks, site, frame.name, false);
            }
            return MacroStatement::StrengthenCapture(capture->frameSelf);
        }
        keepAlive = capture;
    }
    // The blocks keep it (MakeTemplateSelf)
    return MakeTemplateSelf(*frame.blocks, site, frame.name, GetRendererCallback());
}

LookupResult RenderContext::DerivedBlockSelf(const TemplateFrame& frame)
{
    const size_t depth = m_selfDepth - 1;
    auto* block = this;
    while (block->m_parentDepth > depth && block->m_parent && !block->OwnsDerivedCapture(depth))
    {
        block = block->m_parent;
    }
    // A scoped block call's own context: the derived context's frames end before the render, and its `self` keeps
    // what they held then (docs/tasks/0596)
    auto& blockSelf = block->MakeExtras().blockSelf;
    if (IsEmpty(blockSelf))
    {
        blockSelf = MakeSelfAt(frame, depth, block->OwnsDerivedCapture(depth) ? block : nullptr);
    }
    return LookupResult(blockSelf);
}

LookupResult RenderContext::TopLevelBlockSelf(const TemplateFrame& frame, RenderContext& block)
{
    auto& blockSelf = block.MakeExtras().blockSelf;
    if (IsEmpty(blockSelf))
    {
        // Homed at the call's context, it reads the top level live while the call runs; the call's end copies the top
        // level for it (BlockStatement::Render), as it does the frames a scoped block in a loop sees (docs/tasks/0596)
        ClosureSite site(block, frame.baseDepth);
        site.SetEvalContextOf(frame);
        const auto capture = site.CaptureOwnedBy(block);
        blockSelf = MakeTemplateSelf(*frame.blocks, site, frame.name, GetRendererCallback());
    }
    return LookupResult(blockSelf);
}

BlocksStack::~BlocksStack()
{
    if (self)
    {
        self->live = nullptr;
        self->ended.blocks = std::move(blocks);
        // The blocks of an ended stack resolve in the table it has
        if (endedSlots)
        {
            self->ended.endedSlots = endedSlots;
        }
    }
}

ClosureSite::ClosureSite(RenderContext& context, size_t depth)
    : m_home(context.Anchor())
    , m_depth(static_cast<uint32_t>(depth))
    , m_serial(context.SerialBelow(depth))
    , m_endsWithCall(context.m_endsWithCall)
    , m_evalContextSetting(context.m_evalContext.setting)
    , m_evalContextId(context.m_evalContext.id)
{
    // A template's top-level scope lives as long as the context it runs in
    if (const auto* frame = context.GetTemplateFrame())
    {
        const size_t rootDepth = std::min(frame->baseDepth, depth);
        m_rootDepth = static_cast<uint32_t>(rootDepth);
        m_rootSerial = context.SerialBelow(rootDepth);
        if (frame->baseDepth == depth)
        {
            m_state = TopLevel;
        }
    }
    if (m_endsWithCall && (context.m_topLevelRun || m_state != TopLevel))
    {
        context.m_madeOtherClosures = true;
    }
    // Made on such a module's context (a `with` body at its top level): it outlives this context and runs in the
    // module's (RunsInEndingModule, docs/tasks/0586)
    else if (auto* module = !m_endsWithCall ? context.EndingModule() : nullptr)
    {
        module->m_madeOtherClosures = true;
    }
    // On a module the render may end early (docs/tasks/0609)
    if (context.m_inReleasableModule)
    {
        context.NoteClosure();
    }
}

bool ClosureSite::RunsInEndingModule(const RenderContext& context) const
{
    if (m_endsWithCall || !context.m_anchor)
    {
        return m_endsWithCall && IsDefinedIn(context);
    }
    // Defined on a context made on the module's, which has ended: a call runs on the frames it kept, the module's top
    // level among them (ResolveKept)
    for (auto capture = m_capture.lock(); capture; capture = capture->outer)
    {
        if (!capture->home.owner_before(context.m_anchor) && !context.m_anchor.owner_before(capture->home))
        {
            return true;
        }
    }
    return false;
}

std::shared_ptr<RenderContext> ClosureSite::LiveHome(const ClosureCapture& capture)
{
    auto home = capture.home.lock();
    if (home && !capture.ended && home->HasScopeBelow(capture.depth, capture.serial))
    {
        return home;
    }
    return nullptr;
}

ClosureHome ClosureSite::ResolveKept(RenderContext& caller) const
{
    const auto capture = m_capture.lock();
    bool inBlock = false;
    for (const auto* frame = capture.get(); frame; frame = frame->outer.get())
    {
        auto home = LiveHome(*frame);
        if (!home)
        {
            inBlock = inBlock || frame->isOfBlock;
            continue;
        }
        ClosureHome result;
        // The caller is alive: no lock
        if (home.get() == &caller)
        {
            result.context = &caller;
        }
        else
        {
            result.context = home.get();
            result.lock = std::move(home);
        }
        result.link = inBlock ? result.context->ChainTopOf(frame->depth) : frame->depth;
        result.isContextBelow = inBlock;
        result.epoch = ClosureHome::Epoch::Fresh;
        result.kept = ClosureHome::Kept::Frames;
        return result;
    }
    auto ended = Ended(caller);
    ended.kept = ClosureHome::Kept::Frames;
    return ended;
}

ClosureKept ClosureSite::Kept(const ClosureHome& home) const
{
    return home.kept == ClosureHome::Kept::None ? ClosureKept() : KeptOf(m_capture.lock());
}

ClosureKept ClosureSite::KeptOf(std::shared_ptr<ClosureCapture> capture)
{
    ClosureKept kept;
    kept.head = std::move(capture);
    // The copies of the ended frames, down to the first one still there (ResolveKept)
    bool inBlock = false;
    for (const auto* frame = kept.head.get(); frame; frame = frame->outer.get())
    {
        if (LiveHome(*frame))
        {
            break;
        }
        // The names of a child in an ended chain (CaptureChain) are none of its context's
        if (inBlock && frame->isOfChild)
        {
            continue;
        }
        inBlock = inBlock || frame->isOfBlock;
        if (auto names = frame->names.lock())
        {
            kept.frames.push_back(std::move(names));
            kept.captures.push_back(frame);
        }
    }
    return kept;
}

std::shared_ptr<ClosureCapture> ClosureSite::CaptureOnEnd(RenderContext& context, Span<const std::size_t> reads, bool readsAll)
{
    // The closures of one scope share its capture: each sees the others in its copy, and the
    // copy lives while any of them is held outside it
    auto capture = context.CaptureOfScope(m_depth);
    if (capture)
    {
        if (readsAll)
        {
            capture->readsAll = true;
        }
        else
        {
            capture->AddReads(reads);
        }
    }
    m_capture = capture;
    return capture;
}

std::shared_ptr<ClosureCapture> ClosureSite::CaptureOwnedBy(RenderContext& owner)
{
    // Counted against the render's memory budget, with the copies it keeps (docs/tasks/0508)
    auto capture = std::allocate_shared<ClosureCapture>(CountedAllocator<ClosureCapture>());
    capture->home = owner.Anchor();
    capture->depth = m_depth;
    capture->serial = owner.SerialBelow(m_depth);
    capture->readsAll = true;
    owner.AddClosureCapture(capture);
    m_capture = capture;
    return capture;
}

void ClosureCapture::AddReads(Span<const std::size_t> hashes)
{
    if (readsAll || hashes.empty())
    {
        return;
    }
    // Sorted, so the sentinel comes last
    if (hashes.back() == NameResolver::AllNames)
    {
        readsAll = true;
        reads.clear();
        return;
    }
    if (reads.empty())
    {
        reads.assign(hashes.begin(), hashes.end());
        return;
    }
    // The closures of a scope defined again (in a loop, by each call) read the same names
    if (std::includes(reads.begin(), reads.end(), hashes.begin(), hashes.end()))
    {
        return;
    }
    SmallVector<std::size_t, 8> merged;
    merged.reserve(reads.size() + hashes.size());
    std::set_union(reads.begin(), reads.end(), hashes.begin(), hashes.end(), std::back_inserter(merged));
    reads = std::move(merged);
}

void MacroStatement::SetBodyReads(NodeArena& nodes, Span<const std::size_t> reads)
{
    m_bodyReads = nodes.MakeSpan(reads);
}

std::shared_ptr<ClosureCapture> RenderContext::CaptureOfScope(size_t depth)
{
    if (depth == 0)
    {
        return nullptr;
    }
    // The context whose own scope it is, or the scoped block call's that holds it in its derived context
    auto* owner = this;
    while (depth <= owner->m_parentDepth && owner->m_parent && !owner->OwnsDerivedCapture(depth))
    {
        owner = owner->m_parent;
    }
    if (depth <= owner->m_parentDepth && !owner->OwnsDerivedCapture(depth))
    {
        return nullptr;
    }
    const uint32_t serial = owner->SerialBelow(depth);
    if (owner->m_captures)
    {
        // A scope holding what a call of a kept closure sees stands for the closure's frames
        for (const auto& kept : owner->m_captures->kept)
        {
            if (kept.depth == depth && kept.serial == serial)
            {
                if (auto capture = kept.capture.lock())
                {
                    return capture;
                }
            }
        }
        const auto& sites = owner->m_captures->sites;
        for (auto site = sites.rbegin(); site != sites.rend(); ++site)
        {
            auto capture = site->lock();
            if (capture && capture->depth == depth && capture->serial == serial && !capture->ended)
            {
                return capture;
            }
        }
    }
    // Counted against the render's memory budget, with the copies it keeps (docs/tasks/0508)
    auto capture = std::allocate_shared<ClosureCapture>(CountedAllocator<ClosureCapture>());
    capture->home = owner->Anchor();
    capture->depth = static_cast<uint32_t>(depth);
    capture->serial = serial;
    owner->AddClosureCapture(capture);
    return capture;
}

void RenderContext::AddClosureCapture(const std::shared_ptr<ClosureCapture>& capture)
{
    if (!m_captures)
    {
        m_captures = std::make_unique<ClosureCaptures>();
    }
    auto& sites = m_captures->sites;
    if (sites.size() >= m_captures->pruneAt)
    {
        // A macro defined in a loop leaves one per iteration, whose frame is gone
        sites.erase(std::remove_if(sites.begin(), sites.end(),
                                   [this](const std::weak_ptr<ClosureCapture>& site) {
                                       const auto p = site.lock();
                                       return !p || p->ended || !HasScopeBelow(p->depth, p->serial);
                                   }),
                    sites.end());
        auto& kept = m_captures->kept;
        kept.erase(std::remove_if(kept.begin(), kept.end(), [this](const ClosureCaptures::Kept& k) { return k.capture.expired() || !HasScopeBelow(k.depth, k.serial); }),
                   kept.end());
        m_captures->pruneAt = std::max(ClosureCaptures{}.pruneAt, sites.size() * 2);
    }
    sites.push_back(capture);
}

void RenderContext::CaptureClosuresImpl(const FrameEnd& end) // NOLINT(readability-function-cognitive-complexity): score 48, kept whole (task 0600)
{
    // The frame's scopes: from `count - 1` up, all of this context's own when it ends
    const size_t count = end.count != 0 ? end.count : m_parentDepth + 1;
    // The `self` of an included template that ends, made before its blocks went (KeepEndedSelf)
    const auto endedSelf = end.count == 0 ? std::move(m_captures->endedSelf) : nullptr;
    auto endedSelfCapture = end.count == 0 ? std::move(m_captures->endedSelfCapture) : nullptr;
    // An `extends` chain that ends: the templates below the last parent have names of their own (docs/tasks/0672)
    const size_t chainDepth = end.count == 0 && m_captures->chainDepth < GetScopesCount() ? m_captures->chainDepth : 0;
    const auto blockSelf = std::move(m_captures->blockSelf);
    auto& sites = m_captures->sites;
    // Most frames end with one capture, or a few: no allocation on the macro call path
    SmallVector<std::shared_ptr<ClosureCapture>, 4> ending;
    size_t kept = 0;
    for (auto& site : sites)
    {
        auto capture = site.lock();
        if (!capture || capture->ended || !HasScopeBelow(capture->depth, capture->serial))
        {
            continue;
        }
        if (capture->depth < count)
        {
            sites[kept++] = std::move(site);
            continue;
        }
        ending.push_back(std::move(capture));
    }
    sites.resize(kept);
    // Among `ending` now, where it is no holder from outside
    endedSelfCapture.reset();
    // Something outside the frame holds one of its closures, or a capture of a frame above
    // it: those see what the frame held. The others are dropped with the frame
    if (ending.empty() || std::none_of(ending.begin(), ending.end(), [this](const auto& capture) { return CaptureEscapes(capture); }))
    {
        if (sites.empty() && m_captures->kept.empty())
        {
            m_captures.reset();
        }
        return;
    }
    // What the closures of the frame and of the frames above it read there: the copy keeps
    // those, the frame below sees them read too. An included template's top level keeps every
    // name, as Jinja2's context of the include does. A render's own context, or a module's, that ends before an outer
    // render (CaptureClosuresForOuter) keeps what its closures read only: a value stored at its top level that only
    // a name nothing reads holds, such as the `loop` of an earlier nested render, would keep that render's tree
    // (docs/tasks/0539)
    ClosureCapture keeps;
    keeps.readsAll = end.count == 0 && static_cast<bool>(m_parent);
    for (const auto& capture : ending)
    {
        keeps.AddReads(*capture);
    }
    // One copy for the frame, holding its closures weakly
    std::shared_ptr<InternalValueMap> names;
    // The names a scoped block's own scopes set, in a copy over that of its derived context, which holds none of them:
    // an include in a closure kept past a loop in the block reads the context's (docs/tasks/0668)
    std::shared_ptr<InternalValueMap> bodyNames;
    // The hashes of the names in that copy which are aliases (ClosureCapture::aliases)
    std::shared_ptr<const std::vector<std::size_t>> aliases;
    // What the copy stands for (EnterCapturedScope)
    auto kind = !end.copies                              ? CapturedFrame::Reset
                : end.copyFrom != 0                      ? CapturedFrame::Locals
                : (m_ownsDerivedCaptures || m_selfOwner) ? CapturedFrame::Derived
                                                         : CapturedFrame::Context;
    // The body of a block, whose scopes are above the first of its context. The names it set are in no context: apart
    // from what the block's call sees when that is one, or when a capture sees that only, the block's super()
    const size_t bodyDepth = m_parentDepth + 1;
    const auto seesBody = [bodyDepth](const auto& capture) { return capture->depth > bodyDepth; };
    const bool isBlockContext = kind == CapturedFrame::Derived || (kind == CapturedFrame::Context && end.count != 0);
    const bool isSplit = end.copies && (isBlockContext || (end.count == bodyDepth && !std::all_of(ending.begin(), ending.end(), seesBody)));
    if (end.copies)
    {
        names = std::allocate_shared<InternalValueMap>(CountedAllocator<InternalValueMap>());
        const auto* const reads = keeps.readsAll ? nullptr : &keeps;
        CollectNamesDownTo(*names, isSplit ? std::max(bodyDepth, end.copyFrom) : end.copyFrom, ending, reads);
        // The names the block resolved as it started: the template may set them later (docs/tasks/0703)
        if (end.isBlock && !end.resets.empty())
        {
            aliases = AddBlockAliases(*names, end.resets, ending, reads);
        }
        if (isSplit)
        {
            if (!names->empty())
            {
                bodyNames = std::exchange(names, std::allocate_shared<InternalValueMap>(CountedAllocator<InternalValueMap>()));
            }
            CollectNamesDownTo(*names, end.copyFrom, ending, reads, bodyDepth);
        }
        // A render's own context that ends while its closures are stored in an outer render's globals
        // (SetEndsBeforeRender, docs/tasks/0491): they read its params too, below its names
        if (end.count == 0 && m_params && !m_parent)
        {
            for (const auto& param : *m_params)
            {
                names->emplace(std::string(param.name), param.value);
            }
        }
        // A scoped block call's copy of every name it saw (BlockStatement::Render): also the render's params and an
        // imported module's importer names, below the scopes and in that order, as context.derived() copies them: a
        // `self` stored in a global and called by an outer render reads them there (docs/tasks/0626)
        // So too the copy of an unscoped block's context that reads such a call's `self` (SetSelfOf, docs/tasks/0644)
        // And the copy of an include's context: a closure kept past it may be called from a module that sees neither
        else if ((m_ownsDerivedCaptures || m_selfOwner || end.count == 0) && end.copyFrom == 0)
        {
            if (m_params)
            {
                for (const auto& param : *m_params)
                {
                    if (keeps.readsAll || keeps.Reads(HashedName::Hash(param.name)))
                    {
                        names->emplace(std::string(param.name), param.value);
                    }
                }
            }
            if (m_externalScope)
            {
                for (const auto& entry : *m_externalScope)
                {
                    if (keeps.readsAll || keeps.Reads(HashedName::Hash(entry.first)))
                    {
                        names->emplace(entry.first, entry.second);
                    }
                }
            }
        }
        // Read as `self` in the scopes over the caller's top level (FindSelf), unless set there
        if (endedSelf)
        {
            // Also where the template's blocks are found for its closures, whatever `self` names (0552)
            for (const auto& capture : ending)
            {
                capture->endedSelf = *endedSelf;
            }
            // A `self` a child set is no local of the last parent's, nor is the one an includer's kept closure saw
            if (m_scopes.back().find("self") == m_scopes.back().end())
            {
                (*names)["self"] = std::move(*endedSelf);
            }
            else
            {
                names->emplace("self", std::move(*endedSelf));
            }
        }
        // A scoped block's: its closures read `self` from the copy, below a `self` the frame set (CaptureBlockClosures)
        else if (blockSelf)
        {
            // Over a variable of that name the block's call sees, an includer's or a loop's: `self` is the block's own
            // (docs/tasks/0704). One the body set is what the block's `self` is
            bool isSet = false;
            for (std::size_t idx = 0; idx != m_scopes.size() && !isSet; ++idx)
            {
                isSet = m_scopes[idx].find("self") != m_scopes[idx].end();
            }
            if (!isSet)
            {
                (*names)["self"] = *blockSelf;
            }
            else
            {
                names->emplace("self", *blockSelf);
            }
        }
    }
    else
    {
        // Jinja2 resets the names a loop or `with`, `filter` or `autoescape` body bound as it ends, so its
        // closures read them as undefined rather than the frame's below (docs/tasks/0526)
        names = std::allocate_shared<InternalValueMap>(CountedAllocator<InternalValueMap>());
        HideNamesDownTo(*names, count - 1, keeps.readsAll ? nullptr : &keeps);
        // And those it stored before: a loop's body scope is emptied after each pass, a branch may not have run
        // Then the context names it read (docs/tasks/0655), after a marker. A closure that includes or imports with
        // context keeps them too: the include passes over the reset to the frames below or the context, as over
        // Jinja2's `missing` (EnterCapturedScope, docs/tasks/0663)
        bool isContextName = false;
        for (const auto& name : end.resets)
        {
            // One Resolve blanked: a frame around reads the name, which the body aliased
            if (name.name.empty())
            {
                continue;
            }
            if (name.hash == SlotName::ReadsMarker && Nodes().Text(name.name) == SlotName::ReadsMarkerName)
            {
                isContextName = true;
                continue;
            }
            if (keeps.readsAll || keeps.Reads(name.hash))
            {
                const auto text = Nodes().Text(name.name);
                names->emplace(std::string(text), MakeResetUndefined(*this, std::string(text), isContextName));
            }
        }
        if (names->empty())
        {
            names.reset();
        }
    }
    // Made before the frame's captures leave the list: the frame below is another scope
    auto outer = CaptureOfScope(end.continuation);
    if (outer)
    {
        outer->AddReads(keeps);
    }
    // A block in a closure kept past a scoped block call renders with the call's derived context, which has the
    // template's blocks (FindKeptDerived)
    std::shared_ptr<SelfBlocks> blocks;
    if (isBlockContext && keeps.readsAll && m_templateFrame && m_templateFrame->blocks && !m_templateFrame->blocks->blocks.empty())
    {
        blocks = OwnerOfBlocks(*m_templateFrame, m_rendererCallback);
    }
    if (bodyNames)
    {
        // What the block's call sees, a scoped block's derived context, as a frame of its own, ended too, below the
        // body's. A capture whose site sees none of the body's scopes, the block's super(), homed below its body, stands
        // for it: Jinja2 renders the parent block with that context, never with the names the child block set
        // (docs/tasks/0687), also in a block rendered through super() (docs/tasks/0693). The captures of the body's
        // closures hold it as their frame below, so a super() a kept macro reads keeps its own copy; that copy holds no
        // closure of the body, so no cycle (0542). A closure whose capture went takes its copy's (StrengthenCapture,
        // docs/tasks/0677)
        auto* const firstBelow = std::partition(ending.begin(), ending.end(), seesBody);
        std::shared_ptr<ClosureCapture> derived;
        for (auto* it = firstBelow; it != ending.end(); ++it)
        {
            auto& capture = *it;
            capture->ended = true;
            capture->kind = kind;
            capture->isOfBlock = end.isBlock;
            capture->outer = outer;
            capture->blocks = blocks;
            if (CycleCollector::KeepUntilEnd(names, capture, names.get()))
            {
                capture->names = names;
            }
            if (!derived)
            {
                derived = capture;
            }
        }
        ending.erase(firstBelow, ending.end());
        if (!derived)
        {
            derived = std::allocate_shared<ClosureCapture>(CountedAllocator<ClosureCapture>());
            derived->ended = true;
            derived->kind = kind;
            derived->isOfBlock = end.isBlock;
            derived->outer = std::move(outer);
            derived->blocks = std::move(blocks);
            if (CycleCollector::KeepUntilEnd(names, derived, names.get()))
            {
                derived->names = names;
            }
        }
        derived->AddReads(keeps);
        blocks.reset();
        outer = std::move(derived);
        names = std::move(bodyNames);
        kind = CapturedFrame::Locals;
    }
    if (chainDepth != 0 && names)
    {
        CaptureChain(ending, chainDepth, keeps, names);
    }
    for (auto& capture : ending)
    {
        capture->ended = true;
        capture->kind = kind;
        capture->isOfBlock = end.isBlock;
        capture->outer = outer;
        capture->blocks = blocks;
        if (!names)
        {
            continue;
        }
        // The ones held outside keep the copy; the others, which only closures in the copy
        // reach, live as long as it does. Outside a render nothing would release the copy:
        // the closures read the frame as one whose names are undefined
        const bool isHeld = CaptureEscapes(capture);
        if (isHeld ? CycleCollector::KeepUntilEnd(names, capture, names.get()) : CycleCollector::KeepUntilEnd(capture, names))
        {
            capture->names = names;
            capture->aliases = aliases;
        }
    }
}

bool RenderContext::CaptureEscapes(const std::shared_ptr<ClosureCapture>& capture) const
{
    // The boxes of the closures that keep `capture` in the frame that ends, and how many of the
    // frame's values hold each: a value copied elsewhere shares its box (RecursiveWrapper)
    struct Held
    {
        const ValueObject* box;
        unsigned count;
    };
    std::array<Held, 32> held{};
    size_t boxes = 0;
    bool overflow = false;
    const auto note = [&held, &boxes, &overflow, &capture](const InternalValue& value) {
        const auto* callable = GetIf<Callable>(&value);
        if (!callable || callable->GetKeepAlive() != capture.get())
        {
            return;
        }
        const auto* box = detail::InternalValueAccess::Object(value);
        // data(): std::array's iterator is a class in MSVC's library
        Held* const end = held.data() + boxes;
        if (Held* const found = std::find_if(held.data(), end, [box](const Held& h) { return h.box == box; }); found != end)
        {
            ++found->count;
        }
        else if (boxes != held.size())
        {
            held[boxes++] = Held{ box, 1 };
        }
        else
        {
            overflow = true;
        }
    };
    const size_t frame = capture->depth - 1;
    VisitScopes(
        *this,
        [&note, frame](const InternalValueMap* scope, size_t depth) {
            if (depth < frame)
            {
                return true;
            }
            for (const auto& entry : *scope)
            {
                note(entry.second);
            }
            return false;
        },
        [&note](const FrameView& view, size_t /*depth*/) {
            for (size_t idx = 0; idx != view.names.size(); ++idx)
            {
                if (view.slots[idx].IsBound())
                {
                    note(static_cast<const InternalValue&>(view.slots[idx]));
                }
            }
            return false;
        });
    if (overflow)
    {
        return true;
    }
    // The callables in their boxes hold `capture`, and so does the caller: a count never below
    // the holders, so a higher one (another thread's, say) only makes a copy that was not needed
    if (capture.use_count() > static_cast<long>(boxes) + 1) // use_count: a lower count than the holders is impossible
    {
        return true;
    }
    // use_count: as above, a box is held at least by the frame's values that hold it
    return std::any_of(held.data(), held.data() + boxes, [](const Held& h) { return !h.box || h.box->use_count() > h.count; });
}

namespace
{
// Adds `name` to a copy of frames (RenderContext::CollectNamesDownTo), weakened when it is a
// closure keeping one of `captures`
void AddCollected(InternalValueMap& collected,
                  std::string name,
                  const InternalValue& value,
                  Span<const std::shared_ptr<ClosureCapture>> captures,
                  MacroStatement::SelfCopies& copies)
{
    if (auto weakened = MacroStatement::WeakenCapture(value, captures, &copies))
    {
        collected.emplace(std::move(name), std::move(*weakened));
        return;
    }
    collected.emplace(std::move(name), value);
}
} // namespace

void RenderContext::CollectNamesDownTo(InternalValueMap& collected, size_t lowest, Span<const std::shared_ptr<ClosureCapture>> captures, const ClosureCapture* keeps, size_t end) const // NOLINT(readability-function-cognitive-complexity): score 32, kept whole (task 0600)
{
    const size_t entryPassDepth = m_entryPassDepth;
    MacroStatement::SelfCopies copies;
    VisitScopes(
        *this,
        [this, &collected, &copies, lowest, end, entryPassDepth, captures, keeps](const InternalValueMap* scope, size_t depth) {
            if (depth < lowest)
            {
                return true;
            }
            if (depth >= end)
            {
                return false;
            }
            for (const auto& [name, value] : *scope)
            {
                const auto hash = HashedName::Hash(name);
                if (keeps && !keeps->Reads(hash))
                {
                    continue;
                }
                // The names an include's context passes over (PassOverEntryBindings)
                if (depth < entryPassDepth && IsPassedOverAt(depth, value, hash))
                {
                    continue;
                }
                AddCollected(collected, name, value, captures, copies);
            }
            return false;
        },
        [&collected, &copies, end, captures, keeps](const FrameView& view, size_t depth) {
            if (depth >= end)
            {
                return false;
            }
            for (size_t idx = 0; idx != view.names.size(); ++idx)
            {
                if (!view.slots[idx].IsBound())
                {
                    continue;
                }
                if (keeps && !keeps->Reads(view.names[idx].hash))
                {
                    continue;
                }
                AddCollected(collected, std::string(view.nodes.Text(view.names[idx].name)), static_cast<const InternalValue&>(view.slots[idx]), captures, copies);
            }
            return false;
        });
    // Below the first scope of a context of its own, the names it sees outside: a module imported with context sees
    // its importer's there (CloneWith), which go when the module's render ends (docs/tasks/0533)
    if (lowest == 0 && !m_parent && m_externalScope)
    {
        for (const auto& [name, value] : *m_externalScope)
        {
            if (!keeps || keeps->Reads(HashedName::Hash(name)))
            {
                AddCollected(collected, name, value, captures, copies);
            }
        }
    }
}

InternalValue RenderContext::AliasValue(const HashedName& name) const
{
    const auto found = FindValue(name);
    InternalValue value = found                ? InternalValue(*found)
                          : m_rendererCallback ? m_rendererCallback->UnsetName(*this, name)
                                               : MakeUndefined(*this, std::string(name.name));
    // In the copy a macro kept past an include reads, an include or a scoped block passes over it (BindFromBelow)
    if (auto* undefined = GetIf<UndefinedValue>(&value))
    {
        undefined->atEntry = !found || IsPassedOver(name);
        undefined->entryHash = static_cast<std::uint32_t>(name.hash);
    }
    return value;
}

namespace
{
// Whether `name` is SlotName::StoresMarker
bool IsStoresMarker(const HashedName& name)
{
    return name.hash == SlotName::StoresMarker && name.name == SlotName::StoresMarkerName;
}
} // namespace

std::shared_ptr<const std::vector<std::size_t>> RenderContext::AddBlockAliases(InternalValueMap& copy, Span<const SlotName> names, Span<const std::shared_ptr<ClosureCapture>> captures, const ClosureCapture* keeps) const
{
    auto hashes = std::make_shared<std::vector<std::size_t>>();
    MacroStatement::SelfCopies copies;
    bool isStored = false;
    for (const auto& slotName : names)
    {
        const HashedName name{ Nodes().Text(slotName.name), slotName.hash };
        if (IsStoresMarker(name))
        {
            isStored = true;
            continue;
        }
        if (copy.find(name) != copy.end())
        {
            continue;
        }
        if (keeps && !keeps->Reads(name.hash))
        {
            continue;
        }
        AddCollected(copy, std::string(name.name), AliasValue(name), captures, copies);
        if (!isStored)
        {
            hashes->push_back(name.hash);
        }
    }
    std::sort(hashes->begin(), hashes->end());
    return hashes->empty() ? nullptr : hashes;
}

void RenderContext::BindChainSelf(const InternalValue& self)
{
    auto& first = MakeExtras().chainAliases;
    if (!first || first->depth != GetScopesCount())
    {
        first = std::make_unique<ChainAliases>(ChainAliases{ GetScopesCount(), {}, {}, std::move(first) });
    }
    first->names.insert_or_assign("self", self);
}

void RenderContext::BindChainAliases(Span<const SlotName> names)
{
    InternalValueMap aliases;
    std::vector<std::size_t> stored;
    bool isStored = false;
    for (const auto& slotName : names)
    {
        const HashedName name{ Nodes().Text(slotName.name), slotName.hash };
        if (IsStoresMarker(name))
        {
            isStored = true;
        }
        // One the top level did store is its own
        else if (m_currentScope->find(name) == m_currentScope->end())
        {
            aliases.emplace(std::string(name.name), AliasValue(name));
            if (isStored)
            {
                stored.push_back(name.hash);
            }
        }
    }
    std::sort(stored.begin(), stored.end());
    if (!aliases.empty())
    {
        auto& first = MakeExtras().chainAliases;
        first = std::make_unique<ChainAliases>(ChainAliases{ GetScopesCount(), std::move(aliases), std::move(stored), std::move(first) });
        // A closure's lookup of a name may be cached from before (IsSame with the scopes' value)
        NewEpoch();
        // An include or a block in a macro passes over them
        SetHasEntryBindings();
    }
}

std::shared_ptr<InternalValueMap> RenderContext::NamesOfChainTemplate(size_t depth, Span<const std::shared_ptr<ClosureCapture>> captures, const ClosureCapture* keeps) const
{
    auto names = std::allocate_shared<InternalValueMap>(CountedAllocator<InternalValueMap>());
    CollectNamesDownTo(*names, depth - 1, captures, keeps, depth);
    if (const auto* aliases = FindChainAliases(depth))
    {
        MacroStatement::SelfCopies copies;
        for (const auto& [name, value] : aliases->names)
        {
            AddCollected(*names, name, value, captures, copies);
        }
    }
    return names;
}

std::shared_ptr<const std::vector<std::size_t>> RenderContext::AliasHashes(size_t depth) const
{
    const auto* aliases = FindChainAliases(depth);
    if (!aliases)
    {
        return nullptr;
    }
    auto hashes = std::make_shared<std::vector<std::size_t>>();
    hashes->reserve(aliases->names.size());
    for (const auto& entry : aliases->names)
    {
        // The `self` the top level set is in the context too, and an include gets a name the template stores
        const auto hash = HashedName::Hash(entry.first);
        if (entry.first != "self" && !std::binary_search(aliases->stored.begin(), aliases->stored.end(), hash))
        {
            hashes->push_back(hash);
        }
    }
    std::sort(hashes->begin(), hashes->end());
    return hashes;
}

void RenderContext::CaptureChain(SmallVector<std::shared_ptr<ClosureCapture>, 4>& ending,
                                 size_t chainDepth,
                                 const ClosureCapture& keeps,
                                 const std::shared_ptr<InternalValueMap>& names)
{
    const size_t top = GetScopesCount();
    const auto isOfParent = [chainDepth, top](const auto& capture) { return capture->depth < chainDepth || capture->depth >= top; };
    auto* const firstOfChild = std::partition(ending.begin(), ending.end(), isOfParent);
    if (firstOfChild == ending.end())
    {
        return;
    }
    // The same for all of them
    const InternalValue endedSelf = (*firstOfChild)->endedSelf;
    // What their context holds, as an ended frame below theirs. The one for a capture that something outside holds keeps
    // the names: the last parent's when it has one, which the template's `self` finds the names by. The others, which
    // only closures in `names` reach, live as long as those do, and must not keep them
    std::shared_ptr<ClosureCapture> keptContext;
    std::shared_ptr<ClosureCapture> lentContext;
    const auto contextOf = [&](bool isHeld) -> const std::shared_ptr<ClosureCapture>& {
        auto& context = isHeld ? keptContext : lentContext;
        if (context)
        {
            return context;
        }
        if (auto* const parent = std::find_if(ending.begin(), firstOfChild, [top](const auto& capture) { return capture->depth == top; }); isHeld && parent != firstOfChild)
        {
            context = *parent;
        }
        else
        {
            context = std::allocate_shared<ClosureCapture>(CountedAllocator<ClosureCapture>());
            context->endedSelf = endedSelf;
        }
        context->ended = true;
        context->kind = CapturedFrame::Context;
        context->AddReads(keeps);
        if (!isHeld || CycleCollector::KeepUntilEnd(names, context, names.get()))
        {
            context->names = names;
        }
        return context;
    };
    for (auto* it = firstOfChild; it != ending.end(); ++it)
    {
        auto& capture = *it;
        const auto own = NamesOfChainTemplate(capture->depth, ending, keeps.readsAll ? nullptr : &keeps);
        if (!IsEmpty(endedSelf))
        {
            own->emplace("self", endedSelf);
        }
        const bool isHeld = CaptureEscapes(capture);
        capture->ended = true;
        capture->isOfChild = true;
        capture->kind = CapturedFrame::Locals;
        capture->outer = contextOf(isHeld);
        capture->endedSelf = InternalValue();
        if ((isHeld || CycleCollector::KeepUntilEnd(capture, names)) && CycleCollector::KeepUntilEnd(own, capture, own.get()))
        {
            capture->names = own;
            capture->aliases = AliasHashes(capture->depth);
        }
    }
    ending.erase(firstOfChild, ending.end());
    if (keptContext)
    {
        ending.erase(std::remove(ending.begin(), ending.end(), keptContext), ending.end());
    }
}

void RenderContext::HideNamesDownTo(InternalValueMap& hidden, size_t lowest, const ClosureCapture* keeps) const
{
    const size_t entryPassDepth = m_entryPassDepth;
    const auto hide = [this, &hidden, keeps](std::string_view name, size_t hash) {
        if (!keeps || keeps->Reads(hash))
        {
            hidden.emplace(std::string(name), MakeResetUndefined(*this, std::string(name), false));
        }
    };
    VisitScopes(
        *this,
        [&hide, lowest, entryPassDepth](const InternalValueMap* scope, size_t depth) {
            if (depth < lowest)
            {
                return true;
            }
            for (const auto& [name, value] : *scope)
            {
                const auto hash = HashedName::Hash(name);
                // The names an include's context passes over (PassOverEntryBindings)
                if (depth >= entryPassDepth || !IsEntryBinding(value, hash))
                {
                    hide(name, hash);
                }
            }
            return false;
        },
        // A loop's names in slots, unbound already as it ends
        [&hide](const FrameView& view, size_t /*depth*/) {
            for (const auto& slotName : view.names)
            {
                hide(view.nodes.Text(slotName.name), slotName.hash);
            }
            return false;
        });
}

namespace
{
// Whether `capture`'s copy stands for a context (ContextValueIn)
bool IsContextCopy(const ClosureCapture& capture)
{
    return capture.kind == CapturedFrame::Context || capture.kind == CapturedFrame::Derived;
}

// What Jinja2's context holds for `name` in `names`, the copy of an ended frame `capture` stands for: a copy of a
// template's top level holds its context, a copy of a scoped block call its derived context. Null for any other copy,
// or when it does not hold the name
const InternalValue* ContextValueIn(const InternalValueMap& names, const ClosureCapture& capture, const std::string& name)
{
    if (!IsContextCopy(capture))
    {
        return nullptr;
    }
    const auto found = names.find(name);
    return found != names.end() ? &found->second : nullptr;
}

// ContextValueIn of the copies of the ended frames from `first` outwards; `isContext` is set when one of them stands
// for a context, so that the caller looks no further than the render's params and globals
const InternalValue* ContextValueInChain(const ClosureCapture* first, const std::string& name, bool& isContext)
{
    for (const auto* frame = first; frame && frame->ended; frame = frame->outer.get())
    {
        if (const auto names = frame->names.lock())
        {
            if (const auto* value = ContextValueIn(*names, *frame, name))
            {
                return value;
            }
            isContext = isContext || IsContextCopy(*frame);
        }
    }
    return nullptr;
}

// Whether `value`, copied from a macro's frame under `name`, is one the frame bound at its entry, Jinja2's `missing`:
// a name it stores later, or an alias of one that a frame around had reset (BindUndefinedStatement)
bool IsMissingCopy(const std::string& name, const InternalValue& value)
{
    const auto* undefined = GetIf<UndefinedValue>(&value);
    return undefined != nullptr && undefined->atEntry && undefined->entryHash == static_cast<std::uint32_t>(HashedName::Hash(name));
}

// The names of the frames a closure kept whose innermost copy is a reset (CapturedFrame::Reset), IsMissingCopy or an
// alias (ClosureCapture::aliases)
SmallVector<const std::string*, 4> CapturedResetNames(const ClosureKept& kept)
{
    SmallVector<const std::string*, 4> names;
    for (size_t idx = 0; idx != kept.frames.size(); ++idx)
    {
        const auto kind = kept.captures[idx]->kind;
        if (IsContextCopy(*kept.captures[idx]))
        {
            continue;
        }
        const auto* aliases = kept.captures[idx]->aliases.get();
        for (const auto& entry : *kept.frames[idx])
        {
            const bool isAlias = aliases != nullptr && std::binary_search(aliases->begin(), aliases->end(), HashedName::Hash(entry.first));
            if (kind != CapturedFrame::Reset && !isAlias && !IsMissingCopy(entry.first, entry.second))
            {
                continue;
            }
            // A frame inside that bound the name hides this reset
            const auto* const end = kept.frames.begin() + static_cast<std::ptrdiff_t>(idx);
            if (std::none_of(kept.frames.begin(), end, [&entry](const auto& inner) { return inner->find(entry.first) != inner->end(); }))
            {
                names.push_back(&entry.first);
            }
        }
    }
    return names;
}
} // namespace

const RenderContext::ClosureCaptures::Kept* RenderContext::KeptScopeBelow(size_t link) const
{
    if (!m_captures || link <= m_parentDepth)
    {
        return nullptr;
    }
    const ClosureCaptures::Kept* found = nullptr;
    for (const auto& kept : m_captures->kept)
    {
        if (kept.depth > m_parentDepth && kept.depth <= link && (!found || kept.depth > found->depth) && HasScopeBelow(kept.depth, kept.serial))
        {
            found = &kept;
        }
    }
    return found;
}

namespace
{
// Gives `context` back the template frame it has now
class FrameRestorer
{
public:
    explicit FrameRestorer(RenderContext& context)
        : m_context(context)
        , m_frame(context.GetTemplateFrame())
    {
    }
    ~FrameRestorer() { m_context.SetTemplateFrame(m_frame); }
    FrameRestorer(const FrameRestorer&) = delete;
    FrameRestorer(FrameRestorer&&) = delete;
    FrameRestorer& operator=(const FrameRestorer&) = delete;
    FrameRestorer& operator=(FrameRestorer&&) = delete;

private:
    RenderContext& m_context;
    TemplateFrame* m_frame;
};
} // namespace

const InternalValue* RenderContext::FindContextValue(const std::string& name, std::size_t hash, size_t link)
{
    // The template running may be one whose top level the closure does not see, an ended include's whose macro makes the
    // call (EnterEndedTemplateFrame): the closure's own is the first one below its link (docs/tasks/0668)
    const FrameRestorer restorer(*this);
    // A parent that runs is the closure's when it sees the scope of one of the parent's children (docs/tasks/0672)
    while (m_templateFrame && m_templateFrame->baseDepth - m_templateFrame->ChildScopes() > link && m_templateFrame->outer)
    {
        m_templateFrame = m_templateFrame->outer;
    }
    // A call below the template's top level is its includer's, whose variables the template's context holds
    const size_t topLevel = m_templateFrame ? m_templateFrame->baseDepth : 0;
    // A closure called in a call of a kept closure has that one's context: what the outer call found for its own reset,
    // in the scope below its copies, or what its copies hold for the context; when its copies end at the live frame of
    // a call of another kept closure, that one's (EnterCapturedScope)
    for (const auto* ctx = this; ctx; ctx = ctx->m_parent)
    {
        for (size_t below = link;;)
        {
            const auto* outer = ctx->KeptScopeBelow(below);
            if (!outer || outer->depth < topLevel)
            {
                break;
            }
            if (std::binary_search(outer->resets.begin(), outer->resets.end(), hash) && outer->depth >= 2 + ctx->m_parentDepth)
            {
                if (const auto* p = FindIn(ctx->m_scopes[outer->depth - 2 - ctx->m_parentDepth], HashedName{ name, hash }))
                {
                    return &p->second;
                }
            }
            bool isContext = false;
            if (const auto* value = ContextValueInChain(outer->capture.lock().get(), name, isContext))
            {
                return value;
            }
            if (isContext)
            {
                return FindInOuterLevels(name);
            }
            below = outer->depth - 1;
        }
    }
    if (const auto* value = FindTopLevelName(name))
    {
        return value;
    }
    return FindParentName(name);
}

InternalValue RenderContext::ResetContextValue(const ClosureKept& kept, const std::string& name, std::size_t hash, size_t link)
{
    bool isContext = false;
    for (size_t idx = 0; idx != kept.frames.size(); ++idx)
    {
        if (const auto* copied = ContextValueIn(*kept.frames[idx], *kept.captures[idx], name))
        {
            return MacroStatement::StrengthenCapture(*copied, nullptr, MacroStatement::ReadThrough{ &kept, idx });
        }
        isContext = isContext || IsContextCopy(*kept.captures[idx]);
    }
    const auto* live = isContext ? FindInOuterLevels(name) : FindContextValue(name, hash, link);
    // A value of a copy holds its closures weakly
    return live ? MacroStatement::StrengthenCapture(*live) : MakeUndefined(*this, name);
}

bool RenderContext::IsOutsideFrame(const TemplateFrame& frame) const
{
    return frame.isEnded ? IsOutsideEndedFrame(frame.baseDepth) : !SeesScope(frame.copy);
}

bool RenderContext::SeesScope(const InternalValueMap* scope) const
{
    return VisitScopes(
        *this, [scope](const InternalValueMap* seen, size_t /*depth*/) { return seen == scope; }, [](const FrameView& /*view*/, size_t /*depth*/) { return false; });
}

bool RenderContext::IsOutsideEndedFrame(size_t baseDepth) const
{
    const auto isKept = [this](size_t depth) {
        const auto& kept = m_captures->kept;
        return std::any_of(kept.begin(), kept.end(), [this, depth](const ClosureCaptures::Kept& k) { return k.depth == depth && HasScopeBelow(k.depth, k.serial); });
    };
    if (!m_captures || !isKept(baseDepth))
    {
        return false;
    }
    bool isSeen = false;
    VisitScopes(
        *this,
        [&isSeen, &isKept, baseDepth](const InternalValueMap* /*scope*/, size_t depth) {
            isSeen = depth + 1 >= baseDepth && isKept(depth + 1);
            return isSeen || depth + 1 < baseDepth;
        },
        [](const FrameView& /*view*/, size_t /*depth*/) { return false; });
    return !isSeen;
}

void RenderContext::NoteKeptScope(const std::shared_ptr<ClosureCapture>& capture, SmallVector<std::size_t, 4> resets)
{
    const auto depth = static_cast<uint32_t>(GetScopesCount());
    const uint32_t serial = SerialBelow(depth);
    if (!m_captures)
    {
        m_captures = std::make_unique<ClosureCaptures>();
    }
    m_captures->kept.push_back({ depth, serial, capture, std::move(resets) });
}

RenderContext::KeptDerived RenderContext::FindKeptDerivedImpl() const
{
    KeptDerived result;
    const size_t topLevel = TopLevelDepth();
    VisitScopes(
        *this,
        [this, &result, topLevel](const InternalValueMap* /*scope*/, size_t depth) {
            // The running template's own context
            if (depth <= topLevel)
            {
                return true;
            }
            const auto* owner = this;
            while (depth < owner->m_parentDepth)
            {
                owner = owner->m_parent;
            }
            if (!owner->m_captures)
            {
                return false;
            }
            const auto& kept = owner->m_captures->kept;
            const auto found = std::find_if(kept.begin(), kept.end(), [owner, depth](const ClosureCaptures::Kept& k) { return k.depth == depth + 1 && owner->HasScopeBelow(k.depth, k.serial); });
            if (found == kept.end())
            {
                return false;
            }
            for (auto capture = found->capture.lock(); capture; capture = capture->outer)
            {
                if (!capture->ended)
                {
                    // On in the frames still there, below the scope's link
                    return false;
                }
                if (IsContextCopy(*capture))
                {
                    if (capture->blocks)
                    {
                        result = { std::move(capture), depth };
                    }
                    return true;
                }
            }
            return true;
        },
        [](const FrameView& /*view*/, size_t /*depth*/) { return false; });
    return result;
}

void RenderContext::EnterCapturedScope(const ClosureKept& kept, const ClosureHome& home, const std::shared_ptr<ClosureCapture>& capture)
{
    const size_t link = home.link;
    // A closure of a block that has ended passes over the names the template bound at its entry, as the block did
    // (docs/tasks/0729)
    const bool passesOver = home.isContextBelow && m_hasEntryBindings;
    const auto linkBelow = [this, link, passesOver] {
        if (passesOver || link < GetScopesCount() - 1)
        {
            PushFrameView({}, link, passesOver);
        }
    };
    // The names a loop or `with` body around the closure reset read as undefined there, but an include or import with
    // context passes over them, as over Jinja2's `missing`, to the context: not to frame locals around (docs/tasks/0663).
    // A scope below the closure's holds what the include finds for them there: the copy of the template's top level the
    // closure kept, once that has ended (an included template's), with the names it held for the template's context,
    // else the context now (the top level, a scoped block's derived context, the render's params and globals), else
    // undefined
    // Only an include or import with context reads that scope, which makes the closures of the frame read every name
    // (ClosureCapture::readsAll): the others pay nothing
    const auto resets = capture && capture->readsAll ? CapturedResetNames(kept) : SmallVector<const std::string*, 4>{};
    SmallVector<std::size_t, 4> hashes;
    if (!resets.empty())
    {
        // Linked before the lookups, which see what the closure does, not what a link of the caller's scopes hides
        auto lower = EnterScope();
        linkBelow();
        SmallVector<InternalValue, 4> values;
        for (const auto* name : resets)
        {
            const auto hash = HashedName::Hash(*name);
            values.push_back(ResetContextValue(kept, *name, hash, link));
            hashes.push_back(hash);
        }
        for (size_t idx = 0; idx != resets.size(); ++idx)
        {
            lower[*resets[idx]] = std::move(values[idx]);
        }
        std::sort(hashes.begin(), hashes.end());
        hashes.erase(std::unique(hashes.begin(), hashes.end()), hashes.end());
        SetHasEntryBindings();
    }
    {
        auto scope = EnterScope();
        CopyCaptured(scope, kept);
    }
    // A frame of the call that ends sees the closure's frames below it (CaptureOfScope)
    if (capture)
    {
        NoteKeptScope(capture, std::move(hashes));
    }
    if (resets.empty())
    {
        linkBelow();
    }
}

namespace
{
// The scoped block call at its template's top level whose derived context the block of `values` runs with: that call's
// own context, or the one an unscoped block called in its body reads `self` of (SetSelfOf). Null for any other block
RenderContext* TopLevelDerivedCall(RenderContext& values, const TemplateFrame& frame)
{
    auto* call = &values;
    while (call && !call->OwnsDerivedCaptures())
    {
        call = call->SelfOwner();
    }
    if (!call || call->GetTemplateFrame() != &frame || call->DerivedDepth() != frame.baseDepth || call->FirstOwnScope() != frame.baseDepth + 1)
    {
        return nullptr;
    }
    return call;
}

// The context an unscoped block's super() is homed at: its template's top level, which Jinja2 renders the parent block
// with, so that a super() stored past the block reads it live while the template runs, not the block's context, which
// has gone (docs/tasks/0645). Not in a frame of a call's own (a stored super() or `self` of a template that has ended
// renders in one, over the copy of what its top level held): there the block's context is the only home
RenderContext* TopLevelSuperHome(RenderContext& values, const TemplateFrame& frame)
{
    if (values.InDerivedBlock() || values.ReadsSelfOfParent() || values.FirstOwnScope() != frame.baseDepth + 1)
    {
        return nullptr;
    }
    auto* topLevel = values.SelfHome(frame.baseDepth);
    return topLevel != &values && topLevel->GetTemplateFrame() == &frame ? topLevel : nullptr;
}

// super() of the block `name` at `depth` of `stack`, made in the context `values` of the block's call
// (BlockStatement::RenderBody)
InternalValue MakeSuperBlock(RenderContext& values, const TemplateFrame& frame, const BlocksStack& stack, std::string_view name, size_t depth, bool escapes)
{
    // super() may outlive the stack (stored past an include): it renders what the
    // stack held then, as `self` does
    // One that may be stored prints the template's name in its own block's `self` too
    auto owner = escapes ? OwnerOfBlocks(frame, values.GetRendererCallback()) : SelfBlocksOf(stack, values.GetRendererCallback());
    auto* topLevel = TopLevelSuperHome(values, frame);
    auto& siteHome = topLevel ? *topLevel : values;
    ClosureSite site = topLevel ? ClosureSite(siteHome, frame.baseDepth) : ClosureSite(values);
    // Stored past an include, it sees what the include's top level held as it ended (0373), as `self` does;
    // elsewhere the frames it sees end with the render, and nothing is kept
    std::shared_ptr<const void> capture;
    // So too in the derived context of a scoped block in a loop, whose frames end before the render, when the
    // body names `super` (0596)
    const bool inDerivedFrames = values.InDerivedBlock() && values.DerivedDepth() > frame.baseDepth;
    if ((siteHome.EndsBeforeRender() || inDerivedFrames) && site.OutlivesItsFrames(siteHome))
    {
        capture = site.CaptureOnEnd(siteHome, {}, true);
    }
    // In a scoped block called at the top level, or an unscoped one in its body: the derived context is a snapshot of
    // the top level once the call has ended, which the call's own capture holds, as for its `self` (TopLevelBlockSelf,
    // docs/tasks/0645). Only for a `super` that may outlive the call: one called on the spot needs no capture
    else if (auto* call = escapes ? TopLevelDerivedCall(values, frame) : nullptr)
    {
        site = ClosureSite(*call, frame.baseDepth);
        capture = site.CaptureOwnedBy(*call);
    }
    site.SetEvalContextOf(frame);
    auto super = MakeBlockReference(SuperBlockCall{ std::string(name), depth, std::move(owner), std::move(site) });
    super.SetKeepAlive(std::move(capture));
    return InternalValue(std::move(super));
}
} // namespace

JINJA2CPP_HOT_INLINE void BlockStatement::RenderCall(OutStream& os, RenderContext& values, const TemplateFrame& frame, std::string_view name) const
{
    auto p = frame.blocks->blocks.find(name);
    if (m_isRequired && (p == frame.blocks->blocks.end() || p->second.size() <= 1))
    {
        throw TemplateRuntimeError("Required block '" + std::string(name) + "' not found");
    }

    // An unscoped block sees the template-level names only, not the loop variables or
    // other locals around it; in a scoped block's body, what that block's derived context holds (docs/tasks/0584)
    const size_t unscopedDepth = values.InDerivedBlock() ? std::max<size_t>(values.DerivedDepth(), frame.baseDepth) : frame.baseDepth;
    RenderContext blockContext = m_isScoped ? RenderContext(values, values.GetScopesCount()) : RenderContext(values, unscopedDepth);
    if (!m_isScoped && values.InDerivedBlock())
    {
        blockContext.SetSelfOf(values);
    }
    if (m_isScoped)
    {
        // Jinja2 calls the block with context.derived(locals), which a host's callable then sees (docs/tasks/0558)
        blockContext.MarkDerived();
        // That context is a snapshot of the frames around the block: a `self` or super() made in the call and kept
        // past it (`set ns.f = self.b`, called after the loop) renders with what they held, also once they ended
        // (docs/tasks/0596). Its captures end with the call, its body's scopes gone (OwnsDerivedCapture), and so does
        // the one of a `self` made at the top level (TopLevelBlockSelf, docs/tasks/0626): the only capture of the
        // top level this context has
        // The copy holds every name the call saw, as context.derived() copies context.get_all(): a module or an include
        // with context sees the importer's names below its top level (docs/tasks/0626)
        const auto derivedEnd = [&frame] { return FrameEnd{ frame.baseDepth, true, 0, 0 }; };
        RenderFailingFrame(blockContext, blockContext, [&] { RenderBlockAt(*frame.blocks, name, 0, os, blockContext); }, derivedEnd);
        blockContext.CaptureClosures(derivedEnd());
        return;
    }
    RenderBlockAt(*frame.blocks, name, 0, os, blockContext);
}

JINJA2CPP_NOINLINE void BlockStatement::RenderInKept(OutStream& os, RenderContext& values, const RenderContext::KeptDerived& kept, std::string_view name) const
{
    const auto& blocks = *kept.capture->blocks;
    TemplateFrame keptFrame;
    keptFrame.blocks = &blocks.Stack();
    keptFrame.name = blocks.name;
    keptFrame.SetEvalContext(values.EvalContext());
    if (m_isScoped)
    {
        keptFrame.baseDepth = kept.depth + 1;
        const TemplateFrameGuard frameGuard(values, &keptFrame);
        RenderCall(os, values, keptFrame, name);
        return;
    }
    // As an included template's context, whose closures outlive it: they go on to the capture
    RenderContext keptContext(values, 0);
    keptContext.SetEndsBeforeRender();
    {
        auto scope = keptContext.GetCurrentScope();
        CopyCaptured(scope, ClosureSite::KeptOf(kept.capture));
    }
    keptContext.NoteKeptScope(kept.capture, {});
    keptFrame.baseDepth = keptContext.GetScopesCount();
    const TemplateFrameGuard frameGuard(keptContext, &keptFrame);
    RenderCall(os, keptContext, keptFrame, name);
}

void BlockStatement::Render(OutStream& os, RenderContext& values)
{
    auto* frame = values.GetTemplateFrame();
    if (!frame || !frame->blocks)
    {
        RenderContext innerContext = values.Clone(true);
        innerContext.PassOverEntryBindings();
        innerContext.EnterScope();
        const UnitCall unitCall(innerContext, m_unitLayout);
        // Sealed outside the handler: MSVC runs a handler on top of the stack of the throw, and a rethrow from it
        // would keep that stack through every template boundary the failure passes
        bool failed = false;
        try
        {
            values.Nodes()[m_mainBody].Render(os, innerContext);
        }
        catch (const detail::RenderFailure&)
        {
            failed = true;
            detail::KeepFailure();
        }
        if (failed)
        {
            detail::RethrowKeptSealed();
        }
        return;
    }

    // A macro of the template running here that a closure of an ended one calls: its blocks are its own template's, not
    // those of the frame entered for that closure (docs/tasks/0675), nor those of a kept `self` or super() (0703)
    const FrameRestorer restorer(values);
    while ((frame->isEnded || frame->copy) && frame->outer && values.IsOutsideFrame(*frame))
    {
        frame = frame->outer;
        values.SetTemplateFrame(frame);
    }

    const auto name = GetName(values.Nodes());
    // In a macro kept past the scoped block it is in, Jinja2 calls the block with that block's derived context, wherever
    // the macro is called from, also once its template has ended: with the template's blocks, an unscoped one seeing
    // what that context held only (docs/tasks/0675)
    if (const auto kept = values.FindKeptDerived(); kept.capture)
    {
        RenderInKept(os, values, kept, name);
        return;
    }

    // A top-level block after `extends` is only a definition: the parent decides where it
    // goes. Jinja2 calls one in a scoped statement where it stands as well (docs/tasks/0389)
    if (frame->parent && !m_inPlace)
    {
        return;
    }

    RenderCall(os, values, *frame, name);
}

void BlockStatement::RenderBody(OutStream& os, RenderContext& values, size_t depth) const
{
    const RenderDepthGuard depthGuard;
    const UnitCall unitCall(values, m_unitLayout);
    auto* frame = values.GetTemplateFrame();
    std::optional<InternalValue> parentBlock;
    // Bound only for a body that names `super`: nothing else sees it, an include in the body neither, as Jinja2 passes
    // an include the frame's stores, not the block's `super` parameter (docs/tasks/0609)
    if (frame && frame->blocks && m_readsSuper)
    {
        const auto* stack = frame->blocks;
        // In the block's tree, which the render keeps as long as the block
        const auto name = GetName(values.Nodes());
        auto p = stack->blocks.find(name);
        if (p != stack->blocks.end() && depth + 1 < p->second.size())
        {
            parentBlock.emplace(MakeSuperBlock(values, *frame, *stack, name, depth, m_superEscapes));
        }
        else
        {
            // Jinja2's Context.super gives an undefined value: false when tested, an UndefinedError when called
            parentBlock.emplace(MakeUndefinedWithHint(values, NoParentBlock(name)));
        }
    }
    const size_t prevSelfDepth = values.SetSelfDepth(values.GetScopesCount());
    const bool prevSelfFromContext = values.SetSelfFromContext(m_selfFromContext);
    auto scope = values.EnterScope();
    if (parentBlock)
    {
        scope["super"] = std::move(*parentBlock);
    }
    // A block body escapes its output as the template it is written in does, whatever
    // `{% autoescape %}` surrounds it; the runtime setting stays the caller's, as Jinja2's
    // derived context shares its EvalContext
    OutputAutoescapeGuard autoescapeGuard(values, m_autoescape);
    // A closure defined in the block and kept past it sees what the block saw above its
    // template's top level, as Jinja2's block function sees its derived context (0373). The
    // frame is all of the block context's own scopes (RenderBlockAt makes it), so that it ends
    // the capture of super() too, whose site is below the block's scope (0501). A failure ends it so too (0531)
    const auto blockEnd = [&values, frame, aliases = values.Nodes()[m_aliases]] {
        const size_t count = values.GetScopesCount();
        const size_t first = std::min(values.FirstOwnScope(), count);
        size_t root = frame ? std::min(frame->baseDepth, first - 1) : first - 1;
        // A scoped block's derived context is a snapshot of every name the call sees, as context.derived() copies
        // context.get_all() (docs/tasks/0596), and so is the context of an unscoped block called in its body, which
        // Jinja2 passes that derived context (docs/tasks/0638). In an included template that is what the includer
        // passed it too, not only its top level, which may set a name the call read from the includer later
        // (docs/tasks/0650)
        if (frame && (values.OwnsDerivedCaptures() || values.ReadsSelfOfParent()))
        {
            root = 0;
        }
        return FrameEnd{ first, true, root, root, aliases, true };
    };
    RenderFailingFrame(values, values, [&] { values.Nodes()[m_mainBody].Render(os, values); }, blockEnd);
    // So does one of a kept `self` or super(), which sees a copy: no frame below has the `self` its closures read
    if (values.OwnsDerivedCaptures() || values.ReadsSelfOfParent() || values.EndsWithItsCall())
    {
        values.CaptureBlockClosures(blockEnd());
    }
    else
    {
        values.CaptureClosures(blockEnd());
    }
    values.ExitScope();
    values.SetSelfFromContext(prevSelfFromContext);
    values.SetSelfDepth(prevSelfDepth);
}

void TemplateRenderer::PushBlocks(IRendererCallback& callback, const ArenaView& nodes, BlocksStack& stack) const
{
    if (m_blocks.empty())
    {
        return;
    }
    const auto tpl = callback.Templates().Add(nodes);
    const auto blocks = nodes[m_blocks];
    stack.blocks.reserve(stack.blocks.size() + blocks.size());
    for (const auto block : blocks)
    {
        stack.blocks[nodes[block].GetName(nodes)].push_back({ tpl, block });
    }
}

void TemplateRenderer::RenderWithBlocks(OutStream& os, RenderContext& values, std::string_view name)
{
    BlocksStack stack;
    PushBlocks(*values.GetRendererCallback(), values.Nodes(), stack);
    RenderBody(os, values, &stack, name);
}

void TemplateRenderer::RenderAsParent(OutStream& os, RenderContext& values, BlocksStack& stack, std::string_view childName)
{
    // A `self` the child set at its top level is not
    // the parent's: in Jinja2 `self` is a local of each template's root function. It is still
    // in the context, for a parent with no `self` of its own, and the module's export when the
    // parent sets none
    auto scope = values.GetCurrentScope();
    std::optional<InternalValue> childSelf;
    if (const auto p = scope.Map().find("self"); p != scope.Map().end())
    {
        childSelf.emplace(p->second);
        scope.Erase("self");
        // Its macros read it still
        values.BindChainSelf(*childSelf);
    }
    // Its blocks are on the stack already: `extends` pushed them (ExtendsStatement::Render).
    // A grandparent sees the `self` the first template of the chain set
    const auto* frame = values.GetTemplateFrame();
    // The parent's top level has a scope of its own above the child's, as Jinja2's root functions have locals of their
    // own: what it stores is not what the child's macros read, and a name it stores later is undefined in a frame inside
    // it until then, whatever the child set. What it does not store it reads from the child's scope, as Jinja2 reads the
    // context they share. A child that set nothing leaves its scope to the parent
    const bool ownScope = frame != nullptr && (!scope.Map().empty() || values.HasChainAliases());
    if (ownScope)
    {
        values.EnterScope();
    }
    const ParentRender asParent{ childSelf ? &*childSelf : (frame ? frame->ChildSelf() : nullptr), (frame ? frame->ChildScopes() : 0) + (ownScope ? 1U : 0U) };
    RenderBody(os, values, &stack, childName, &asParent);
    // Closures kept past the context's end keep the names of both scopes, which end with it (CaptureClosures). So does a
    // module, whose macros run in its context (ImportedModule::KeepChain)
    if (ownScope && !values.KeepsClosures() && !values.IsModuleContext())
    {
        values.ExitScope();
        if (values.HasChainAliases())
        {
            values.DropChainAliases();
        }
    }
    if (childSelf && scope.Map().find("self") == scope.Map().end())
    {
        scope["self"] = std::move(*childSelf);
    }
}

void TemplateRenderer::RenderAsModule(OutStream& os, RenderContext& values, BlocksStack& stack, std::string_view name)
{
    PushBlocks(*values.GetRendererCallback(), values.Nodes(), stack);
    RenderBody(os, values, &stack, name);
}

void TemplateRenderer::RenderBody(OutStream& os, RenderContext& values, BlocksStack* stack, std::string_view name, const ParentRender* asParent)
{
    // Nothing adds to the stack of a template that extends nothing, so those share one
    static const BlocksStack noBlocks{};

    const RenderDepthGuard depthGuard;
    const UnitCall unitCall(values, m_unitLayout);
    // A template escapes its output by its own setting (Settings::autoescapeSelector). An
    // included or imported one runs in a context of its own, whose runtime setting is the
    // template's too; a parent runs in its child's and keeps the child's runtime setting, as
    // Jinja2's EvalContext belongs to the context
    AutoescapeGuard autoescapeGuard(values, asParent ? values.IsAutoescape() : m_autoescape, m_autoescape);
    if (!asParent)
    {
        values.SetEvalContextSetting(m_autoescape);
    }
    TemplateFrame frame;
    frame.blocks = stack ? stack : &noBlocks;
    frame.extendable = stack;
    frame.baseDepth = values.GetScopesCount();
    frame.name = name;
    frame.selfFromContext = m_selfFromContext;
    frame.SetEvalContext(values.EvalContext());
    frame.asParent = asParent;
    TemplateFrameGuard frameGuard(values, &frame);

    // A template renders through a generator in Jinja2: a StopIteration out of an included, imported or extended
    // one is a RuntimeError, not a stopped call (call_stop.h)
    // Sealed outside the handler: MSVC runs a handler on top of the stack of the throw, and a rethrow from it
    // would keep that stack through every template boundary the failure passes
    bool failed = false;
    try
    {
        if (!m_hasExtends)
        {
            values.Nodes()[m_body].Render(os, values);
            if (values.KeepsClosures())
            {
                KeepEndedSelf(values, frame);
            }
            return;
        }
        // The output tags after an `extends` are dropped or skipped (OutputCheckStatement); what
        // an include or a call block writes there comes out before the parent's, as in Jinja2
        values.Nodes()[m_body].Render(os, values);
        if (frame.parent)
        {
            const auto parent = values.GetRendererCallback()->Templates().Resolve(frame.parent);
            const ArenaSwitch nodesSwitch(values, parent.nodes);
            // A template that extends another has a stack of its own
            JINJA2CPP_ASSERT(stack);
            parent.node.RenderAsParent(os, values, *stack, name);
        }
        if (values.KeepsClosures())
        {
            KeepEndedSelf(values, frame);
        }
    }
    catch (const detail::RenderFailure&)
    {
        failed = true;
        detail::KeepFailure();
    }
    if (failed)
    {
        // A failure in a context that ends before the render keeps the `self` of the template too: a macro a nested
        // render stored before it failed renders its blocks from it (docs/tasks/0560), and its closures the names of
        // its top level
        if (values.KeepsClosures())
        {
            KeepFailedSelf(values, frame);
        }
        detail::RethrowKeptSealed();
    }
}

JINJA2CPP_NOINLINE void TemplateRenderer::KeepFailedSelf(RenderContext& values, const TemplateFrame& frame)
{
    // The scopes the failure left above the template's top level end first, as RenderForOuter ends them, so that
    // the capture of the top level is the last of the chain and a name a loop the failure left rebound does not hide
    // the top level's from its closures (also without blocks). A capture that fails to allocate throws
    // std::bad_alloc instead of the render's failure, as there, and lets go of the failure kept
    try
    {
        values.EndScopesLeftByFailure(frame.baseDepth);
        KeepEndedSelf(values, frame, true);
    }
    catch (...)
    {
        [[maybe_unused]] const auto failure = detail::TakeKept();
        throw;
    }
}

void TemplateRenderer::KeepEndedSelf(RenderContext& values, const TemplateFrame& frame, bool failed)
{
    // An included template whose closures something outside holds: they read `self` once it
    // has ended, as Jinja2's macros read the template's root function's (docs/tasks/0373)
    // One with no blocks too: its closures' `self` is its own, with none (docs/tasks/0607)
    // The scopes of the parents it extends are still open above its own (RenderAsParent)
    if (!frame.blocks || frame.baseDepth > values.GetScopesCount())
    {
        return;
    }
    values.NoteEndedTopLevel(failed ? 0 : frame.baseDepth);
    // The last parent, which ends first, made it for the chain: its blocks see the names of all the templates, as
    // Jinja2's context holds them (docs/tasks/0672)
    if (!failed && values.HasEndedSelf())
    {
        return;
    }
    // With no blocks it renders nothing, and needs none of the names: made only for a closure that reads `self`
    if (frame.blocks->blocks.empty())
    {
        if (values.ClosuresRead(frame.baseDepth, HashedName::Hash("self")))
        {
            ClosureSite site(values, values.GetScopesCount());
            values.KeepEndedSelf(MakeTemplateSelf(*frame.blocks, site, frame.name, values.GetRendererCallback(), false), nullptr);
        }
        return;
    }
    // Held by the copy of the template's names, which its site's capture keeps: it holds the
    // capture weakly, so that the copy does not keep itself
    ClosureSite site(values, values.GetScopesCount());
    // The capture of the top level, shared with its closures and held by the frames above it
    // that something outside holds; the context's end drops it when nothing outside holds a closure
    auto capture = site.CaptureOnEnd(values, {}, true);
    auto self = MakeTemplateSelf(*frame.blocks, site, frame.name, values.GetRendererCallback(), false);
    values.KeepEndedSelf(std::move(self), std::move(capture));
}

template<typename Result, typename Fn>
struct TemplateImplVisitor
{
    // ExtendsStatement::BlocksCollection* m_blocks;
    const Fn& m_fn;
    bool m_throwError{};

    explicit TemplateImplVisitor(const Fn& fn, bool throwError)
        : m_fn(fn)
        , m_throwError(throwError)
    {
    }

    // By reference: the result lives in the render's table of loaded templates, and copying the pointer would
    // bump a reference count every thread rendering the same template shares
    template<typename CharT>
    Result operator()(const nonstd::expected<std::shared_ptr<TemplateImpl<CharT>>, BasicErrorInfo<CharT>>& tpl) const
    {
        if (!m_throwError && !tpl)
        {
            return Result{};
        }
        if (!tpl)
        {
            throw BasicErrorInfo<CharT>(tpl.error()); // NOLINT(bugprone-exception-copy-constructor-throws)
        }
        return m_fn(tpl.value());
    }

    Result operator()(NoneValue) const { return Result(); }
};

template<typename Result, typename Fn, typename Arg>
Result VisitTemplateImpl(Arg&& tpl, bool throwError, const Fn& fn)
{
    return visit(TemplateImplVisitor<Result, Fn>(fn, throwError), std::forward<Arg>(tpl));
}

namespace
{
// Adds the blocks of `parent`, just loaded into the stack of `frame`, to the `self` of each template of its chain that has
// one: Jinja2's TemplateReference finds a block when it is asked for it (docs/tasks/0704). Few templates read `self`
// before their `extends`, or load a third template. Makes the new blocks only: a chain is as long as the templates say
template<typename Parent>
void CompleteSelfs(RenderContext& values, TemplateFrame& frame, const Parent& parent)
{
    if (parent.node.Blocks().empty())
    {
        return;
    }
    const FrameRestorer restorer(values);
    for (auto* child = &frame; child && child->blocks == frame.blocks; child = child->outer)
    {
        const auto map = child->self ? AsMap(*child->self) : std::nullopt;
        if (!map)
        {
            continue;
        }
        const auto* items = ObjectItemsOf(*map);
        if (!items)
        {
            continue;
        }
        if (items->empty())
        {
            // No block to make the others from: all of them are the parent's
            values.SetTemplateFrame(child);
            const auto complete = values.MakeSelfAt(*child, child->baseDepth, nullptr);
            const auto* blocks = SelfBlocksOfValue(complete);
            JINJA2CPP_ASSERT(blocks);
            for (const auto& [name, block] : *blocks)
            {
                map->SetValue(name, block);
            }
            continue;
        }
        const auto model = *GetIf<Callable>(&items->begin()->second);
        for (const auto block : parent.nodes[parent.node.Blocks()])
        {
            std::string name(parent.nodes[block].GetName(parent.nodes));
            if (map->HasValue(name))
            {
                continue;
            }
            auto call = *model.GetStatementCallable().template target<SelfBlockCall>();
            call.name = name;
            auto added = MakeBlockReference(std::move(call));
            added.SetKeepAlive(model.ShareKeepAlive());
            map->SetValue(std::move(name), InternalValue(std::move(added)));
        }
    }
}
} // namespace

void ExtendsStatement::Render(OutStream& /*os*/, RenderContext& values)
{
    auto* frame = values.GetTemplateFrame();
    if (!frame)
    {
        return;
    }
    if (frame->parent)
    {
        throw TemplateRuntimeError("extended multiple times");
    }

    auto name = values.Nodes()[m_templateExpr].Evaluate(values);
    const auto& tpl = values.GetRendererCallback()->LoadTemplateAt(name, values.Nodes(), this);
    auto& templates = values.GetRendererCallback()->Templates();
    frame->parent = VisitTemplateImpl<TemplateNode<TemplateRenderer>>(tpl, true, [&templates](const auto& tplPtr) {
        return TemplateNode<TemplateRenderer>{ templates.Add(tplPtr->Nodes()), tplPtr->GetRenderer() };
    });
    // Jinja2 adds the parent's blocks to the context when `extends` runs, so that the rest of the
    // child's top level (a `self.name()` call) already finds them below the child's own
    if (frame->extendable)
    {
        const auto parent = templates.Resolve(frame->parent);
        parent.node.PushBlocks(*values.GetRendererCallback(), parent.nodes, *frame->extendable);
        CompleteSelfs(values, *frame, parent);
    }
}

const LoopAccessor* AsLoopAccessor(const InternalValue& value)
{
    const auto map = AsMap(value);
    return map ? dynamic_cast<const LoopAccessor*>(map->GetAccessor()) : nullptr;
}

bool IsLoopObject(const InternalValue& value)
{
    return AsLoopAccessor(value) != nullptr;
}

// Takes the `loop` of a running for loop out of sight of the template included from it, and puts
// it back when the include is done
class LoopHiding
{
public:
    LoopHiding() = default;
    LoopHiding(const LoopHiding&) = delete;
    LoopHiding& operator=(const LoopHiding&) = delete;
    ~LoopHiding()
    {
        if (m_binding && m_saved)
        {
            *m_binding = std::move(*m_saved);
        }
    }
    // The binding of the loop itself becomes `undefined` in place. The scopes that hold it do not
    // change while the include renders in a scope of its own
    void Hide(InternalValue& binding, InternalValue undefined)
    {
        m_saved.emplace(std::move(binding));
        binding = std::move(undefined);
        m_binding = &binding;
    }

private:
    // Empty unless the loop is hidden: most includes hide nothing, and then cost no more than this
    std::optional<InternalValue> m_saved;
    InternalValue* m_binding = nullptr;
};

namespace
{
// The `loop` a template rendered with the context of `values` sees in Jinja2, which hands it the frame's stores: an
// enclosing loop whose body names it, or a value of that name set outside the loops
std::optional<InternalValue> LoopSeenWithContextOf(const RenderContext& values)
{
    return values.FindValueWhere("loop"s, [](const InternalValue& value) {
        const auto* accessor = AsLoopAccessor(value);
        return !accessor || accessor->State()->bodyReadsLoop;
    });
}
} // namespace

InternalValue IRendererCallback::IncludingLoopUndefined(const RenderContext& context)
{
    return MakeUndefined(context, "loop");
}

InternalValue IRendererCallback::UnsetName(const RenderContext& context, const HashedName& name)
{
    return MakeUndefined(context, std::string(name.name));
}

// `loop` as the included template of `values` sees it. With a `loop` of the same name outside the
// loop (a render parameter, a global, a top-level set) that one is shadowed in the include's own
// scope; otherwise the loop's binding is hidden for the length of the include
void HideIncludingLoop(RenderContext& values, RenderContext& innerContext, LoopHiding& hidden)
{
    static const HashedName loopName{ "loop", HashedName::Hash("loop") };
    const auto found = values.FindValue(loopName);
    if (!found)
    {
        return;
    }
    // Jinja2 passes the loop to the include only when the body names `loop`
    const auto* loopAccessor = AsLoopAccessor(*found);
    if (!loopAccessor || loopAccessor->State()->bodyReadsLoop)
    {
        return;
    }
    if (auto outer = LoopSeenWithContextOf(values))
    {
        innerContext.GetCurrentScope()["loop"s] = *outer;
        return;
    }
    if (const auto binding = values.FindForWrite("loop"))
    {
        // The undefined a missing `loop` is: one that carries the name, which `loop.index` reports as Jinja2 does
        // (docs/tasks/0609); a plain one only prints and tests as undefined
        auto* callback = values.GetRendererCallback();
        hidden.Hide(*binding, callback ? callback->IncludingLoopUndefined(values) : MakeUndefined(values, "loop"));
    }
}

namespace
{
// A context without the caller's names sees the engine's globals also in a module that leaves them out
// (ModuleOptions::builtinGlobals), as Jinja2's include and import without context read the environment's
void RestoreBuiltins(RenderContext& context)
{
    if (const auto* callback = context.GetRendererCallback(); callback && !context.HasBuiltins())
    {
        context.SetBuiltins(&GetBuiltinGlobals(callback->GetSettings().extensions));
    }
}
} // namespace

// Renders `tpl` for `include` in `innerContext`, made from `values`: the names it sets stay its own
template<typename CharT>
JINJA2CPP_ALWAYS_INLINE void RenderIncludedIn(const TemplateImpl<CharT>& tpl, bool withContext, OutStream& os, RenderContext& values, RenderContext& innerContext, LoopHiding& hidden)
{
    if (withContext)
    {
        // Jinja2 renders it in a new Context, with an EvalContext of its own
        innerContext.NewEvalContext();
        innerContext.PassOverEntryBindings();
        innerContext.EnterScope();
        // The names of the including loop are visible, `loop` is not (Jinja2's include context
        // takes the loop's targets, not its LoopContext); a `loop` set outside it is
        if (tpl.MayReadLoop())
        {
            HideIncludingLoop(values, innerContext, hidden);
            innerContext.SetNodes(tpl.Nodes());
            innerContext.Nodes()[tpl.GetRenderer()].RenderNamed(os, innerContext, tpl.SelfName());
            return;
        }
    }
    innerContext.SetNodes(tpl.Nodes());
    innerContext.Nodes()[tpl.GetRenderer()].RenderNamed(os, innerContext, tpl.SelfName());
}

// Renders `tpl` for `include`. Its closures keep what it saw, its parents' names too: Jinja2 renders it with a copy
// of the context. Also when it fails: something outside may still hold them, a nested render's host that swallows the
// failure (docs/tasks/0531) or a module whose macro the include ran in, which a later call reads (0581)
template<typename CharT>
void RenderIncludedTemplate(const TemplateImpl<CharT>& tpl, bool withContext, OutStream& os, RenderContext& values)
{
    RenderContext innerContext = values.Clone(withContext);
    if (!withContext)
    {
        RestoreBuiltins(innerContext);
    }
    // Its macros and `self` kept past the include see what it saw (0323)
    innerContext.SetEndsBeforeRender();
    WaitingEvalContext includerWaits;
    innerContext.CalledFrom(values, includerWaits);
    // Declared after the context: the loop is put back once the closures of the include took what it saw
    LoopHiding hidden;
    bool failed = false;
    try
    {
        RenderIncludedIn(tpl, withContext, os, values, innerContext, hidden);
    }
    catch (...)
    {
        failed = true;
        detail::KeepFailure();
    }
    if (failed)
    {
        EndFailedFrame(innerContext, innerContext, FrameEnd{ 0, true, 0, 0 });
    }
    innerContext.CaptureClosures(FrameEnd{ 0, true, 0, 0 });
}

void IncludeStatement::Render(OutStream& os, RenderContext& values)
{
    // Only a template that is not found is skipped, as Python's `ignore missing` and select_template
    // skip it: what fails once it is found, while it loads or renders, fails the include
    auto doRender = [this, &values, &os](const IRendererCallback::LoadTemplateResult& tpl) -> bool {
        const bool missing = std::visit(
            [](const auto& loaded) {
                if constexpr (std::is_same_v<std::decay_t<decltype(loaded)>, NoneValue>)
                {
                    return false;
                }
                else
                {
                    return !loaded && loaded.error().GetCode() == ErrorCode::FileNotFound;
                }
            },
            tpl);
        if (missing)
        {
            return false;
        }
        return VisitTemplateImpl<bool>(tpl, true, [this, &values, &os](const auto& tplPtr) {
            RenderIncludedTemplate(*tplPtr, m_withContext, os, values);
            return true;
        });
    };

    // A constant name found in this render is not looked up again
    auto* callback = values.GetRendererCallback();
    if (m_isConstant)
    {
        if (const auto* tpl = callback->FindLoadedBy(this); tpl && doRender(*tpl))
        {
            return;
        }
    }

    RenderByNames(values, doRender);
}

namespace
{
// A name for the error, which outlives the render's data: a view of host text is copied
InternalValue OwnedName(InternalValue name)
{
    if (IsStringView(name))
    {
        if (const auto text = AsStringView<char>(name))
        {
            return InternalValue(std::string(*text));
        }
        if (const auto text = AsStringView<wchar_t>(name))
        {
            return InternalValue(std::wstring(*text));
        }
    }
    return name;
}
} // namespace

JINJA2CPP_NOINLINE
void IncludeStatement::RenderByNames(RenderContext& values, FunctionRef<bool(const IRendererCallback::LoadTemplateResult&)> doRender) const // NOLINT(readability-function-cognitive-complexity): score 31, kept whole (task 0600)
{
    auto* callback = values.GetRendererCallback();
    auto templateNames = values.Nodes()[m_expr].Evaluate(values);
    // Python's get_or_select_template: an undefined name fails as it is used, whatever its policy
    CheckUndefinedUse(templateNames, UndefinedUse::Call);
    bool isConverted = false;
    ListAdapter list = ConvertToList(templateNames, isConverted);
    // A host sequence is stored as a map and iterates: Python's select_template takes any iterable
    if (!isConverted && AsMap(templateNames))
    {
        list = ConvertToList(templateNames, isConverted, false);
    }
    // None selects from an empty list; what is neither a name nor iterable fails, `ignore missing` or not
    if (!isConverted && templateNames.IsNone())
    {
        list = ListAdapter::CreateAdapter(InternalValueList{});
        isConverted = true;
    }
    else if (!isConverted && !templateNames.IsUndefined() && !IsStringValue(templateNames) && !IsStringView(templateNames))
    {
        CheckIterable(templateNames);
    }

    bool rendered = false;
    // The names tried, for the error: a host iterable may iterate once, and stops at the first found
    // name as Python's select_template does
    InternalValueList tried;
    // The messages of the undefined names among them, by their index; empty when there are none
    ValuesList undefinedMessages;
    if (isConverted)
    {
        list.ForEach([&](InternalValue&& name) {
            CheckSequenceSize(tried.size() + 1, "a list");
            const auto& tryName = tried.emplace_back(std::move(name));
            // Jinja2's template cache hashes the name first: a list or a dict fails, `ignore missing` or not (docs/tasks/0494)
            if (const char* unhashable = UnhashableType(tryName))
            {
                throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, std::string("unhashable type: '") + unhashable + "'");
            }
            // TemplatesNotFound reports an undefined name by its message (docs/tasks/0498)
            if (const auto* info = GetUndefinedInfo(tryName))
            {
                undefinedMessages.resize(tried.size());
                undefinedMessages.back() = UndefinedMessage(*info);
            }
            // Python's select_template finds no template by a name that is not a string and tries the next
            if (!GetAsSameString(std::string(), tryName))
            {
                return true;
            }
            rendered = doRender(callback->LoadTemplateAt(tryName, values.Nodes(), this));
            return !rendered;
        });
    }
    else
    {
        const auto& tpl = callback->LoadTemplateAt(templateNames, values.Nodes(), this);
        rendered = doRender(tpl);
        if (rendered && m_isConstant)
        {
            callback->SetLoadedBy(this, tpl);
        }
    }

    if (!rendered && !m_ignoreMissing)
    {
        InternalValueList files;
        ValuesList extraParams;
        if (isConverted)
        {
            // A list of names is Python's select_template, which raises TemplatesNotFound
            const auto count = tried.size();
            for (auto& name : tried)
            {
                name = OwnedName(std::move(name));
            }
            extraParams.push_back(IntValue2Value(ListAdapter::CreateAdapter(std::move(tried))));
            extraParams.emplace_back(std::string("list"));
            if (!undefinedMessages.empty())
            {
                undefinedMessages.resize(count);
                extraParams.emplace_back(std::move(undefinedMessages));
            }
        }
        else
        {
            const auto* joined = callback->LastJoinedName();
            files.push_back(joined ? InternalValue(*joined) : OwnedName(templateNames));
            extraParams.push_back(IntValue2Value(ListAdapter::CreateAdapter(std::move(files))));
        }

        values.GetRendererCallback()->ThrowRuntimeError(ErrorCode::TemplateNotFound, std::move(extraParams));
    }
}

namespace
{
// The names an imported module sees: what `importer` sees now, with `withContext`
InternalValueMap ImporterNames(const RenderContext& importer, bool withContext)
{
    InternalValueMap names;
    if (withContext)
    {
        // Jinja2's module context takes the frame's locals, `loop` among them as an include sees it (docs/tasks/0597)
        if (auto loop = LoopSeenWithContextOf(importer))
        {
            names.emplace("loop"s, std::move(*loop));
        }
        importer.CollectVisibleNames(names);
    }
    return names;
}
} // namespace

ImportedModule::ImportedModule(const RenderContext& importer, bool withContext)
    : m_importerNames(ImporterNames(importer, withContext))
    , m_context(importer.CloneWith(m_importerNames))
{
    m_context.SetModuleImports(&m_imports);
    if (!withContext)
    {
        RestoreBuiltins(m_context);
    }
    // Its context ends with a render an outer one outlives: RenderCore closes over it (CaptureModuleClosures)
    if (const auto* callback = m_context.GetRendererCallback(); callback && callback->EndsBeforeOuterRender())
    {
        m_context.SetEndsBeforeRender();
    }
}

ImportedModule::ImportedModule(InternalValueMap names, const InternalValueMap& globals, IRendererCallback* callback, const InternalValueMap* builtins)
    : m_importerNames(std::move(names))
    , m_context(m_importerNames, globals, callback, builtins)
{
    m_context.SetModuleImports(&m_imports);
    // As CloneWith: the template rendered sets its own (Render)
    m_context.ResetAutoescape(callback->GetSettings().autoescape);
}

template<typename Tpl>
void ImportedModule::Render(const Tpl& tpl)
{
    m_output = InternalValue(RenderToString(m_context.GetRendererCallback(), [this, &tpl](OutStream& stream) { Render(tpl, stream); }));
}

InternalValue ImportedModule::MakeObject(InternalValueMap&& exports) const
{
    if (m_object.IsUndefined())
    {
        m_object = CreateModuleAdapter(std::move(exports), m_frame.name.empty() ? InternalValue(NoneValue()) : InternalValue(std::string(m_frame.name)), m_output);
    }
    return m_object;
}

template<typename Tpl>
void ImportedModule::Render(const Tpl& tpl, OutStream& os)
{
    // The module's macros run in its template, whose blocks their `self` has: its own and,
    // once its top level has run, those of the templates it extends
    m_frame.blocks = &m_blocks;
    m_frame.baseDepth = m_context.GetScopesCount();
    m_frame.name = tpl.SelfName();
    m_context.SetTemplateFrame(&m_frame);
    m_context.SetNodes(tpl.Nodes());
    m_context.SetEvalContextSetting(m_context.Nodes()[tpl.GetRenderer()].IsAutoescape());
    m_frame.SetEvalContext(m_context.EvalContext());
    // The module's context is its template's: its macros run with the template's runtime
    // autoescape setting wherever they are called
    m_context.ResetAutoescape(m_context.Nodes()[tpl.GetRenderer()].IsAutoescape());
    // Only the names the template, and the ones it extends, define are imported, as in Jinja2
    m_context.Nodes()[tpl.GetRenderer()].RenderAsModule(os, m_context, m_blocks, tpl.SelfName());
    if (m_context.GetScopesCount() != m_frame.baseDepth)
    {
        KeepChain(m_frame.baseDepth);
    }
}

void ImportedModule::KeepChain(size_t firstDepth)
{
    auto chain = std::make_unique<Chain>();
    chain->names = m_context.NamesOfOwnScopes();
    chain->asParent.childScopes = static_cast<std::uint32_t>(m_context.GetScopesCount() - firstDepth);
    m_chain = std::move(chain);
    // From now on the module is as its last parent running: a macro of it reads the names of all, one of a child its own
    m_frame.asParent = &m_chain->asParent;
    m_frame.baseDepth = m_context.GetScopesCount();
}

template void ImportedModule::Render(const TemplateImpl<char>& tpl, OutStream& os);
template void ImportedModule::Render(const TemplateImpl<wchar_t>& tpl, OutStream& os);

void ImportStatement::Render(OutStream& /*os*/, RenderContext& values)
{
    // The names to import are in this tree, which rendering the module does not change
    const auto& nodes = values.Nodes();
    auto name = nodes[m_nameExpr].Evaluate(values);

    // Resolved on every render: the name may change between renders or loop iterations
    auto& callback = *values.GetRendererCallback();
    const auto& tpl = callback.LoadTemplateAt(name, nodes, this);
    // A missing name is reported as join_path made it (docs/tasks/0410), before the module's own loads join others
    if (const auto* joined = callback.LastJoinedName())
    {
        name = InternalValue(*joined);
    }
    // Throws if the template failed to load
    if (!VisitTemplateImpl<bool>(tpl, true, [](const auto& /*tplPtr*/) { return true; }))
    {
        return;
    }

    // Without context the module sees nothing of the importer, so the render's imports of the
    // template share it, as in Jinja2: its namespaces count across them
    if (!m_withContext)
    {
        if (const auto* shared = callback.FindModule(tpl))
        {
            ImportNames(values, nodes, *shared, name);
            return;
        }
    }
    // Owned by the render, so that its macros find their names wherever they are called
    auto& module = callback.AddModule(std::make_unique<ImportedModule>(values, m_withContext));
    // A module that frees the trees a source change replaced: this one's tree stays while its names do
    if (callback.KeepsTreesByValue())
    {
        module.SetTreeOwner(VisitTemplateImpl<std::shared_ptr<const void>>(tpl, true, [](const auto& tplPtr) { return std::shared_ptr<const void>(tplPtr); }));
    }
    // The importer waits only while the module renders, which outlives this statement
    const auto render = [&module, &values, &tpl] {
        class ImporterWaits
        {
        public:
            ImporterWaits(RenderContext& context, const RenderContext& importer)
                : m_context(context)
            {
                context.CalledFrom(importer, m_waiting);
            }
            ImporterWaits(const ImporterWaits&) = delete;
            ImporterWaits(ImporterWaits&&) = delete;
            ImporterWaits& operator=(const ImporterWaits&) = delete;
            ImporterWaits& operator=(ImporterWaits&&) = delete;
            ~ImporterWaits() { m_context.EndCalledFrom(); }

        private:
            RenderContext& m_context;
            WaitingEvalContext m_waiting;
        };
        const ImporterWaits importerWaits(module.Context(), values);
        VisitTemplateImpl<bool>(tpl, true, [&module](const auto& tplPtr) {
            module.Render(*tplPtr);
            return true;
        });
    };
    // Made by a host's call of a module's macro, it ends with that call (docs/tasks/0301);
    // one imported without context is shared on for the module's life, and so is what its
    // top level imports
    if (m_withContext)
    {
        if (callback.ModulesEndWithCall())
        {
            module.Context().SetEndsWithCall();
        }
        else if (callback.ReleasesModules())
        {
            module.SetImporter(this);
        }
        render();
        module.Context().SetTopLevelRun();
        ImportNames(values, nodes, module, name);
        // The modules imported before, in a loop's earlier pass, go once nothing reaches them: a loop of imports that
        // stores nothing keeps one (docs/tasks/0609)
        if (module.Importer())
        {
            callback.ReleaseModule();
        }
        return;
    }
    class SharedModuleScope
    {
    public:
        explicit SharedModuleScope(IRendererCallback& owner)
            : m_callback(owner)
            , m_token(owner.EnterSharedModule())
        {
        }
        SharedModuleScope(const SharedModuleScope&) = delete;
        SharedModuleScope(SharedModuleScope&&) = delete;
        SharedModuleScope& operator=(const SharedModuleScope&) = delete;
        SharedModuleScope& operator=(SharedModuleScope&&) = delete;
        ~SharedModuleScope() { m_callback.LeaveSharedModule(m_token, m_shared); }
        void Shared() { m_shared = true; }

    private:
        IRendererCallback& m_callback;
        std::size_t m_token;
        bool m_shared = false;
    };
    SharedModuleScope scope(callback);
    render();
    // Shared once complete: a module that imports itself recurses, as in Jinja2
    callback.ShareModule(tpl, module);
    scope.Shared();
    ImportNames(values, nodes, module, name);
}

bool ImportedModule::ExportsToObject(std::string_view name, const InternalValue& /*value*/) const noexcept
{
    // Jinja2 exports no name that starts with an underline. Any value, a callable that is not a macro too: a bound
    // method or a global function the module set (`{% set f = c.next %}`) is the object it stored (docs/tasks/0640)
    return !name.empty() && name[0] != '_' && Exports(name);
}

namespace
{
// Python's repr() of a value
std::string ReprOf(const InternalValue& value)
{
    std::string result;
    Apply<visitors::ValueRenderer<char>>(value, result, true);
    return result;
}

// An import at a module's top level hides the name from the module's exports, until a `set`
// binds it again (SetStatement::SetReexports)
void NoteModuleImport(const RenderContext& values, std::string_view name)
{
    auto* imports = values.TopLevelModuleImports();
    if (!imports)
    {
        return;
    }
    if (std::find(imports->begin(), imports->end(), name) == imports->end())
    {
        imports->emplace_back(name);
    }
}
} // namespace

// Copies: the module keeps every name, which its own macros read in its context
void ImportStatement::ImportNames(RenderContext& values, const ArenaView& nodes, const ImportedModule& module, const InternalValue& moduleName) const
{
    const auto& moduleNames = module.Names();
    if (m_namespace.empty())
    {
        auto scope = values.GetCurrentScope();
        for (const auto& name : nodes[m_namesToImport])
        {
            const auto p = moduleNames.find(HashedName{ nodes.Text(name.name), name.nameHash });
            // A name the module does not export (one it imported is not its own) is bound
            // undefined, as Jinja2 binds it, hiding the same name outside. Either way the alias
            // is an import, which this module does not export
            auto& bound = scope.ForName({ nodes.Text(name.alias), name.aliasHash });
            const bool exported = p != moduleNames.end() && module.Exports(p->first);
            if (exported)
            {
                bound = p->second;
            }
            else
            {
                // Jinja2's message names the module and the import's position
                bound = MakeUndefinedWithHint(values,
                                              "the template " + ReprOf(moduleName) + " (imported on " + std::string(nodes.Text(m_position)) + ") does not export the requested name "
                                                  + ReprOf(InternalValue(std::string(nodes.Text(name.name)))));
            }
            NoteModuleImport(values, nodes.Text(name.alias));
        }
        return;
    }

    InternalValueMap importedNs;
    for (const auto& [name, value] : moduleNames)
    {
        if (!module.ExportsToObject(name, value))
        {
            continue;
        }
        importedNs[name] = value;
    }
    auto& bound = values.GetCurrentScope().ForName({ nodes.Text(m_namespace), m_namespaceHash });
    bound = module.MakeObject(std::move(importedNs));
    NoteModuleImport(values, nodes.Text(m_namespace));
}

void SetStatement::Reexport(RenderContext& values) const
{
    auto* imports = values.TopLevelModuleImports();
    if (!imports)
    {
        return;
    }
    const auto& nodes = values.Nodes();
    for (const auto& node : nodes[m_target])
    {
        if (node.IsPlainName())
        {
            const auto text = nodes.Text(node.name);
            imports->erase(std::remove(imports->begin(), imports->end(), text), imports->end());
        }
    }
}

MacroStatement::MacroStatement(NodeArena& nodes, std::string_view name, const MacroParamsInfo& params)
    : MacroStatement(nodes, nodes.MakeText(name), params)
{
}

MacroStatement::MacroStatement(NodeArena& nodes, ArenaText name, const MacroParamsInfo& params)
    : m_name(name)
    , m_nameHash(HashedName::Hash(nodes.Text(name)))
    , m_attributes(std::make_shared<InternalValueMap>())
{
    SmallVector<MacroParam, 8> arenaParams;
    arenaParams.reserve(params.size());
    InternalValueList arguments;
    arguments.reserve(params.size());
    for (const auto& p : params)
    {
        arenaParams.push_back({ nodes.MakeText(p.paramName), HashedName::Hash(p.paramName), p.defaultValue, p.defaultRefersToArgs });
        m_hasArgDefaults = m_hasArgDefaults || (p.defaultValue && p.defaultRefersToArgs);
        arguments.emplace_back(p.paramName);
        if (p.paramName == "caller")
        {
            m_declaredNames |= UsesCaller;
            m_callerWithoutDefault = !p.defaultValue;
        }
        else if (p.paramName == "varargs")
        {
            m_declaredNames |= UsesVarargs;
        }
        else if (p.paramName == "kwargs")
        {
            m_declaredNames |= UsesKwargs;
        }
    }
    m_params = nodes.MakeSpan(arenaParams);

    const auto nameText = nodes.Text(name);
    (*m_attributes)["name"s] = nameText.empty() ? InternalValue(NoneValue()) : InternalValue(std::string(nameText));
    auto argumentNames = ListAdapter::CreateAdapter(std::move(arguments));
    argumentNames.MarkAsTuple();
    (*m_attributes)["arguments"s] = std::move(argumentNames);
}

struct MacroStatement::CallableBody
{
    const MacroStatement* macro;
    ArenaView nodes;
    bool autoescape;
    // Defined in volatile code: the body's output follows the runtime setting where it is
    // called (RenderContext::IsVolatileAutoescape)
    bool isVolatile;
    // The body resolves its names where the macro is defined, not through its caller
    // (docs/design/0038-lexical-scoping-plan.md)
    ClosureSite site;
    // MacroStatement::ReadsSlotsOnly
    bool readsSlotsOnly;
    // Keeps `nodes` alive when a module frees the trees a source change replaced; null in a plain render
    // (docs/tasks/0482)
    std::shared_ptr<const void> treeOwner;

    void operator()(const CallParams& callParams, OutStream& stream, RenderContext& context) const
    {
        HomeCall::Run(site, context, readsSlotsOnly, *this, callParams, stream);
    }
    // The call on its home. Inline in the call that runs it, the macro call's hot path
    JINJA2CPP_HOT_INLINE void operator()(RenderContext& home, size_t link, const CallParams& callParams, OutStream& stream) const
    {
        // A macro called from another template (imported, or passed as `caller`) runs in its own tree, which what it
        // makes there keeps alive, also on the context of a render that is not the one the tree is of (docs/tasks/0521)
        const OwnedArenaSwitch nodesSwitch(home, nodes, &treeOwner);
        const OutputAutoescapeGuard autoescapeGuard(home, autoescape, isVolatile);
        macro->InvokeMacroRenderer(callParams, stream, home, link);
    }
};

Callable MacroStatement::MakeCallable(RenderContext& values) const
{
    // The body escapes its output as where the macro is defined; the runtime setting where it
    // is called decides whether its results are Markup, its own and those of `caller()` and
    // `join` in it (RenderContext::IsAutoescape). The defaults are evaluated by each call
    // (BindMacroDefaults)
    ClosureSite site(values);
    // Defined in a frame that may end before it is called: it keeps what it sees there (0326)
    std::shared_ptr<const void> capture;
    if ((m_bodyNameRefs != 0 || m_bodyReachesContext) && site.OutlivesItsFrames(values))
    {
        capture = site.CaptureOnEnd(values, values.Nodes()[m_bodyReads], false);
    }
    Callable result(Callable::Macro,
                    CallableBody{ this, values.Nodes(), values.IsStaticAutoescape(), values.IsVolatileAutoescape(), std::move(site), m_readsSlotsOnly, values.TreeOwner() },
                    // std::function keeps a body this large on the heap, past the holder's own block (docs/tasks/0530)
                    sizeof(CallableBody));
    result.SetAttributes(m_attributes);
    result.SetKeepAlive(std::move(capture));
    return result;
}

namespace
{
// The body of `value` when it is a macro (MacroStatement::MakeCallable), else null
template<typename Body>
const Body* MacroBodyOf(const InternalValue& value)
{
    const auto* callable = GetIf<Callable>(&value);
    if (!callable || callable->GetKind() != Callable::Macro || callable->GetType() != Callable::Type::Statement)
    {
        return nullptr;
    }
    return callable->GetStatementCallable().target<Body>();
}

// The site of `value` when it is a closure that may keep a capture: a macro (MacroBody), or super() (SuperBlockCall), which the
// copy of its block's names holds as `super` (docs/tasks/0501)
template<typename MacroBody>
const ClosureSite* ClosureSiteOf(const InternalValue& value)
{
    if (const auto* body = MacroBodyOf<MacroBody>(value))
    {
        return &body->site;
    }
    if (const auto* super = MacroBodyOf<SuperBlockCall>(value))
    {
        return &super->site;
    }
    return nullptr;
}
} // namespace

const void* MacroStatement::TreeOwnerOf(const InternalValue& value, const void*& body) noexcept
{
    const auto* callable = GetIf<Callable>(&value);
    const auto* function = callable && callable->GetKind() == Callable::Macro ? std::get_if<Callable::StatementCallable>(&callable->GetCallable()) : nullptr;
    const auto* macro = function ? function->target<CallableBody>() : nullptr;
    body = macro;
    return macro ? macro->treeOwner.get() : nullptr;
}

const ClosureSite* MacroStatement::SiteOf(const Callable::StatementCallable& function) noexcept
{
    const auto* macro = function.target<CallableBody>();
    return macro ? &macro->site : nullptr;
}

template<typename Note>
void ImportedModule::ForEachHeldValue(const Note& note) const
{
    // The object holds itself once, and each export it has
    const bool hasObject = detail::InternalValueAccess::Object(m_object) != nullptr;
    if (hasObject)
    {
        note(m_object);
    }
    ForEachOwnValue(note);
    if (hasObject)
    {
        for (const auto& [name, value] : Names())
        {
            if (ExportsToObject(name, value))
            {
                note(value);
            }
        }
    }
    for (const auto& [name, value] : m_importerNames)
    {
        note(value);
    }
}

bool ImportedModule::TreeHeldOnlyByModules(const void* tree, long loads, const std::vector<std::unique_ptr<ImportedModule>>& all)
{
    // Its loads hold it, and each module made from it and each body of a macro of those modules, however many boxes
    // share the body. A closure a call made in the tree and stored (a nested macro, a caller, a recursive loop) holds
    // it too, and so it stays
    long holders = loads;
    const std::shared_ptr<const void>* owner = nullptr;
    SmallVector<const void*, 8> bodies;
    const auto noteBody = [tree, &bodies](const InternalValue& value) {
        const void* body = nullptr;
        if (MacroStatement::TreeOwnerOf(value, body) == tree && std::find(bodies.begin(), bodies.end(), body) == bodies.end())
        {
            bodies.push_back(body);
        }
    };
    for (const auto& module : all)
    {
        if (!module || module->m_treeOwner.get() != tree)
        {
            continue;
        }
        owner = &module->m_treeOwner;
        ++holders;
        module->ForEachOwnValue(noteBody);
        for (const auto& [name, value] : module->m_importerNames)
        {
            noteBody(value);
        }
    }
    if (!owner)
    {
        return false;
    }
    return owner->use_count() == holders + static_cast<long>(bodies.size()); // use_count: read on the thread that runs the module's calls, which holds its lock
}

bool ImportedModule::HeldOnlyBy(const Group& ending, const Group& staying)
{
    // The objects of the modules' values, each with the holders it has among the ending modules
    struct Held
    {
        const ValueObject* object;
        unsigned count;
        // The tree the value holds, if it is a macro
        const void* tree;
        // A staying module holds it
        bool stays;
    };
    SmallVector<Held, 16> held;
    const auto noter = [&held](bool stays) {
        return [&held, stays](const InternalValue& value) {
            const auto* object = detail::InternalValueAccess::Object(value);
            if (!object)
            {
                return;
            }
            if (auto* found = std::find_if(held.begin(), held.end(), [object](const Held& h) { return h.object == object; }); found != held.end())
            {
                ++found->count;
                found->stays = found->stays || stays;
                return;
            }
            const void* body = nullptr;
            held.push_back(Held{ object, 1, MacroStatement::TreeOwnerOf(value, body), stays });
        };
    };
    for (const auto* module : staying)
    {
        module->ForEachHeldValue(noter(true));
    }
    SmallVector<const void*, 4> trees;
    for (const auto* module : ending)
    {
        if (!module->m_treeOwner)
        {
            return false;
        }
        module->ForEachHeldValue(noter(false));
        if (std::find(trees.begin(), trees.end(), module->m_treeOwner.get()) == trees.end())
        {
            trees.push_back(module->m_treeOwner.get());
        }
    }
    const auto isEndingTree = [&trees](const void* tree) { return tree && std::find(trees.begin(), trees.end(), tree) != trees.end(); };
    // What stays may be held from anywhere, but not with a macro that runs in a module about to end
    // use_count: as in TreeHeldOnlyByModules
    return std::all_of(held.begin(), held.end(), [&isEndingTree](const Held& h) { return h.stays ? !isEndingTree(h.tree) : h.object->use_count() == h.count; });
}

bool ImportedModule::TreesHeldOnlyBy(const TreeLoads& loads, const std::vector<std::unique_ptr<ImportedModule>>& all)
{
    return std::all_of(loads.begin(), loads.end(), [&all](const auto& entry) { return TreeHeldOnlyByModules(entry.first, entry.second, all); });
}

void ImportedModule::AppendHeldObjects(std::vector<const ValueObject*>& objects) const
{
    ForEachHeldValue([&objects](const InternalValue& value) {
        if (const auto* object = detail::InternalValueAccess::Object(value))
        {
            objects.push_back(object);
        }
    });
}

void ImportedModule::NoteHeldValues() const
{
    ForEachHeldValue([](const InternalValue& value) { CycleCollector::NoteStore(value); });
}

namespace
{
// The site of the closure `object` is, when it is one: a macro or a caller, super() or a block of `self`
const ClosureSite* ClosureSiteOfObject(const ValueObject& object)
{
    const auto* box = dynamic_cast<const ValueBox<Callable>*>(&object);
    if (!box || box->Get().GetType() != Callable::Type::Statement)
    {
        return nullptr;
    }
    const auto& function = box->Get().GetStatementCallable();
    if (const auto* site = MacroStatement::SiteOf(function))
    {
        return site;
    }
    if (const auto* super = function.target<SuperBlockCall>())
    {
        return &super->site;
    }
    if (const auto* block = function.target<SelfBlockCall>())
    {
        return &block->site;
    }
    return nullptr;
}
} // namespace

namespace
{
// Appends the objects of the names `site`'s capture kept of the closure's ended frames, and their `self`, each capture
// once: the closures of a frame share its capture, and a capture walked has had its `outer` walked too
void AppendCapturedObjects(const ClosureSite& site, std::unordered_set<const ClosureCapture*>& walked, std::vector<const ValueObject*>& objects)
{
    const auto capture = site.Capture();
    for (const auto* frame = capture.get(); frame; frame = frame->outer.get())
    {
        if (!walked.insert(frame).second)
        {
            return;
        }
        if (const auto names = frame->names.lock())
        {
            for (const auto& entry : *names)
            {
                if (const auto* object = detail::InternalValueAccess::Object(entry.second))
                {
                    objects.push_back(object);
                }
            }
        }
        if (const auto* object = detail::InternalValueAccess::Object(frame->endedSelf))
        {
            objects.push_back(object);
        }
    }
}
} // namespace

bool ImportedModule::MayBeReached(const std::vector<const ImportedModule*>& candidates)
{
    // The objects the candidates' held values hold, each with the number of those holding it
    SmallVector<std::pair<const ValueObject*, unsigned>, 16> held;
    for (const auto* module : candidates)
    {
        // Its top level failed in a scope it left on its context (a loop, a `with`): Names() is that scope's
        if (module->m_context.MadeOtherClosures() || module->m_context.GetScopesCount() != module->m_frame.baseDepth)
        {
            return true;
        }
        if (module->m_frame.self && detail::InternalValueAccess::Object(*module->m_frame.self))
        {
            return true;
        }
        module->ForEachHeldValue([&held](const InternalValue& value) {
            const auto* object = detail::InternalValueAccess::Object(value);
            if (!object)
            {
                return;
            }
            if (auto* found = std::find_if(held.begin(), held.end(), [object](const auto& entry) { return entry.first == object; }); found != held.end())
            {
                ++found->second;
                return;
            }
            held.emplace_back(object, 1U);
        });
    }
    const auto isCandidateObject = [&candidates](const ValueObject* object) {
        return std::any_of(candidates.begin(), candidates.end(), [object](const ImportedModule* module) { return detail::InternalValueAccess::Object(module->m_object) == object; });
    };
    return std::any_of(held.begin(), held.end(), [&candidates, &isCandidateObject](const auto& entry) {
        const auto* object = entry.first;
        const auto* site = ClosureSiteOfObject(*object);
        const bool ofCandidate = isCandidateObject(object)
                                 || (site && std::any_of(candidates.begin(), candidates.end(), [site](const ImportedModule* module) { return site->RunsInEndingModule(module->m_context); }));
        if (!ofCandidate)
        {
            return false;
        }
        if (object->use_count() != entry.second) // use_count: as in TreeHeldOnlyByModules
        {
            return true;
        }
        const auto* box = site ? dynamic_cast<const ValueBox<Callable>*>(object) : nullptr;
        return box && box->Get().SharesBody();
    });
}

bool ImportedModule::ReachedFromOutside() const
{
    // Its top level failed in a scope it left (a loop, a `with`), or its `self` was read: what holds those is not among
    // the values below. A module with many names stays, so that the check costs little on each import
    constexpr std::size_t maxNames = 64;
    std::size_t names = m_chain ? m_chain->names.size() : 0;
    m_context.ForEachOwnScope([&names](const InternalValueMap& scope) { names += scope.size(); });
    if (m_context.GetScopesCount() != m_frame.baseDepth || (m_frame.self && detail::InternalValueAccess::Object(*m_frame.self)) || names > maxNames)
    {
        return true;
    }
    // Its object and the closures among its names, each with the number of its own values holding it. A value of
    // another kind keeps nothing of the module: its owners keep it alive. The importer's names it sees are the
    // importer's. Sized for the most it holds, the object and one per name, so that the check never allocates
    SmallVector<std::pair<const ValueObject*, unsigned>, maxNames + 1> held;
    const auto note = [&held](const InternalValue& value) {
        const auto* object = detail::InternalValueAccess::Object(value);
        if (!object)
        {
            return;
        }
        if (auto* found = std::find_if(held.begin(), held.end(), [object](const auto& entry) { return entry.first == object; }); found != held.end())
        {
            ++found->second;
            return;
        }
        held.emplace_back(object, 1U);
    };
    const auto* moduleObject = detail::InternalValueAccess::Object(m_object);
    if (moduleObject)
    {
        note(m_object);
    }
    ForEachOwnValue(note);
    if (moduleObject)
    {
        for (const auto& [name, value] : Names())
        {
            if (ExportsToObject(name, value))
            {
                note(value);
            }
        }
    }
    // Every closure made on it is one of its names: a macro set again, a `caller`, a `self` or one of its blocks, a
    // closure in a list it set, is held where these do not show (RenderContext::NoteClosure)
    const auto closures = static_cast<std::size_t>(std::count_if(held.begin(), held.end(), [](const auto& entry) { return ClosureSiteOfObject(*entry.first) != nullptr; }));
    if (closures != m_context.ClosuresMade())
    {
        return true;
    }
    return std::any_of(held.begin(), held.end(), [moduleObject](const auto& entry) {
        const auto* object = entry.first;
        const auto* site = ClosureSiteOfObject(*object);
        if (object != moduleObject && !site)
        {
            return false;
        }
        if (object->use_count() != entry.second) // use_count: as in TreeHeldOnlyByModules
        {
            return true;
        }
        const auto* box = site ? dynamic_cast<const ValueBox<Callable>*>(object) : nullptr;
        return box && box->Get().SharesBody();
    });
}

void ImportedModule::MarkReached(std::vector<const ValueObject*> roots, const std::vector<const ImportedModule*>& candidates, std::vector<bool>& reached)
{
    auto& pending = roots;
    std::unordered_set<const ValueObject*> seen;
    std::unordered_set<const ClosureCapture*> walkedCaptures;
    while (!pending.empty())
    {
        const auto* object = pending.back();
        pending.pop_back();
        // Strings, numbers and host adapters hold no closure
        if (!object->IsTraversable() || !seen.insert(object).second)
        {
            continue;
        }
        if (const auto* site = ClosureSiteOfObject(*object))
        {
            for (std::size_t index = 0; index != candidates.size(); ++index)
            {
                if (!reached[index] && site->RunsInEndingModule(candidates[index]->m_context))
                {
                    reached[index] = true;
                    // The module stays: what its macros see stays reachable, and so do the modules it reaches
                    candidates[index]->AppendHeldObjects(pending);
                }
            }
            // What the closure kept of its ended frames, which Traverse does not show (it is behind the callable's
            // keep-alive): a module named there stays with the closure (docs/tasks/0567). Only from a closure reached:
            // a copy no closure of a value that lives on reaches does not keep what it names
            AppendCapturedObjects(*site, walkedCaptures, pending);
        }
        object->Traverse([&pending](const ValueObject* held) { pending.push_back(held); });
    }
}

namespace
{
// The blocks of `value` when it is a `self` (MakeTemplateSelf) with blocks, else null: one with none keeps nothing,
// and every macro call of a template copies its `self`
const InternalValueMap* SelfBlocksOfValue(const InternalValue& value)
{
    const auto map = AsMap(value);
    if (!map)
    {
        return nullptr;
    }
    const auto* items = ObjectItemsOf(*map);
    if (!items || items->empty())
    {
        return nullptr;
    }
    const char* objectClass = map->GetObjectClass();
    if (!objectClass || std::strcmp(objectClass, "TemplateReference") != 0)
    {
        return nullptr;
    }
    return std::all_of(items->begin(), items->end(), [](const auto& item) { return MacroBodyOf<SelfBlockCall>(item.second) != nullptr; }) ? items : nullptr;
}

// `value`, a `self`, with each block keeping what `keepAliveOf` gives for it; nothing when no block changes. Throws
// std::bad_alloc
template<typename KeepAliveOf>
std::optional<InternalValue> RekeptSelf(const InternalValue& value, const KeepAliveOf& keepAliveOf, MacroStatement::SelfCopies* copies)
{
    const auto* items = SelfBlocksOfValue(value);
    if (!items)
    {
        return std::nullopt;
    }
    const void* original = detail::InternalValueAccess::Object(value);
    if (copies)
    {
        const auto copy = std::find_if(copies->begin(), copies->end(), [original](const auto& entry) { return entry.first == original; });
        if (copy != copies->end())
        {
            return copy->second;
        }
    }
    // Find the first block that changes before allocating anything: a self whose blocks already keep what they should
    // (a stored macro's capture strengthened on every call) costs no copy
    auto first = items->end();
    std::shared_ptr<const void> firstKeepAlive;
    for (auto item = items->begin(); item != items->end(); ++item)
    {
        if (auto keepAlive = keepAliveOf(*GetIf<Callable>(&item->second)))
        {
            first = item;
            firstKeepAlive = std::move(*keepAlive);
            break;
        }
    }
    if (first == items->end())
    {
        return std::nullopt;
    }
    InternalValueMap blocks;
    for (auto item = items->begin(); item != first; ++item)
    {
        blocks.emplace(item->first, item->second);
    }
    blocks.emplace(first->first, MakeWrapped(WithKeepAlive(Callable(*GetIf<Callable>(&first->second)), std::move(firstKeepAlive))));
    for (auto item = std::next(first); item != items->end(); ++item)
    {
        const auto& callable = *GetIf<Callable>(&item->second);
        auto keepAlive = keepAliveOf(callable);
        if (!keepAlive)
        {
            blocks.emplace(item->first, item->second);
            continue;
        }
        blocks.emplace(item->first, MakeWrapped(WithKeepAlive(Callable(callable), std::move(*keepAlive))));
    }
    const auto map = AsMap(value);
    if (!map)
    {
        return std::nullopt;
    }
    const auto* repr = map->GetReprArgument();
    // The same object as `value` for `is` and ==
    InternalValue rebuilt(CreateObjectAdapter(std::move(blocks), map->GetObjectClass(), repr ? *repr : InternalValue(NoneValue()), ObjectIdentityOf(*map)));
    if (copies)
    {
        copies->emplace_back(original, rebuilt);
    }
    return rebuilt;
}
} // namespace

std::optional<InternalValue> MacroStatement::WeakenCapture(const InternalValue& value, Span<const std::shared_ptr<ClosureCapture>> captures, SelfCopies* copies)
{
    if (!ClosureSiteOf<CallableBody>(value))
    {
        // A `self` the frame's names hold, whose blocks keep the capture of its template's top level: the copy holds it
        // with blocks that keep nothing, or the capture would keep the copy that holds it (docs/tasks/0529)
        const auto weakened = [captures](const Callable& callable) -> std::optional<std::shared_ptr<const void>> {
            const void* keepAlive = callable.GetKeepAlive();
            if (keepAlive && std::any_of(captures.begin(), captures.end(), [keepAlive](const auto& capture) { return capture.get() == keepAlive; }))
            {
                return std::shared_ptr<const void>();
            }
            return std::nullopt;
        };
        return RekeptSelf(value, weakened, copies);
    }
    const auto& callable = *GetIf<Callable>(&value);
    const void* keepAlive = callable.GetKeepAlive();
    if (!keepAlive || std::none_of(captures.begin(), captures.end(), [keepAlive](const auto& capture) { return capture.get() == keepAlive; }))
    {
        return std::nullopt;
    }
    // A copy of the same callable: `sameas` it (Callable::IsSame)
    Callable weakened = callable;
    weakened.SetKeepAlive(nullptr);
    return InternalValue(std::move(weakened));
}

InternalValue MacroStatement::StrengthenCapture(const InternalValue& value, SelfCopies* copies, ReadThrough through)
{
    const auto* site = ClosureSiteOf<CallableBody>(value);
    if (!site)
    {
        // The render keeps the copy for the next call that strengthens this `self`, which a loop of calls of a stored
        // one would make again: one callable per block on each call (docs/tasks/0639). Looked up first, as telling a
        // `self` (SelfBlocksOfValue) reads every block too
        if (const auto* kept = CycleCollector::Memo(value))
        {
            return *kept;
        }
        // A `self` WeakenCapture weakened keeps what its site keeps again (docs/tasks/0529)
        const auto strengthened = [](const Callable& callable) -> std::optional<std::shared_ptr<const void>> {
            if (callable.GetKeepAlive())
            {
                return std::nullopt;
            }
            auto capture = callable.GetStatementCallable().target<SelfBlockCall>()->site.Capture();
            if (!capture)
            {
                return std::nullopt;
            }
            return std::shared_ptr<const void>(std::move(capture));
        };
        auto strong = RekeptSelf(value, strengthened, copies);
        if (strong)
        {
            CycleCollector::SetMemo(value, *strong);
            return std::move(*strong);
        }
        return value;
    }
    const auto& callable = *GetIf<Callable>(&value);
    if (callable.GetKeepAlive())
    {
        return value;
    }
    auto capture = site->Capture();
    if (!capture)
    {
        // The captures that ended with one frame share its copy, frame below and kind: a closure the copy holds, whose
        // own capture another holder let go, reads the frame through the capture it was read through (docs/tasks/0677).
        // Holding the captures through each other instead would be a cycle that only the render's end releases (0542).
        // A scoped block's frame whose body set names holds super()'s capture from the body's (CaptureClosuresImpl,
        // docs/tasks/0687); a block rendered through super() has no such split and needs this. Looked for only then: the walk is rare
        const auto* const shared = through.kept && site->CaptureExpired() ? CaptureOfKept(*through.kept, through.frame) : nullptr;
        if (!shared || !*shared)
        {
            return value;
        }
        site->AdoptCapture(*shared);
        capture = *shared;
    }
    Callable strong = callable;
    strong.SetKeepAlive(std::move(capture));
    return InternalValue(std::move(strong));
}

void MacroStatement::Render(OutStream&, RenderContext& values)
{
    values.GetCurrentScope().ForName({ values.Nodes().Text(m_name), m_nameHash }) = MakeCallable(values);
    if (m_reexports && values.HasModuleImports())
    {
        if (auto* imports = values.TopLevelModuleImports())
        {
            const auto text = values.Nodes().Text(m_name);
            imports->erase(std::remove(imports->begin(), imports->end(), text), imports->end());
        }
    }
}

void MacroStatement::CompleteAttributes()
{
    (*m_attributes)["catch_kwargs"s] = InternalValue((m_caughtNames & UsesKwargs) != 0);
    (*m_attributes)["catch_varargs"s] = InternalValue((m_caughtNames & UsesVarargs) != 0);
    (*m_attributes)["caller"s] = InternalValue((m_specialNames & UsesCaller) != 0);
}

ArenaSpan<SlotName> MacroStatement::MakeBinderNames(NodeArena& nodes) const
{
    const auto nameOf = [&nodes](std::string_view name) { return SlotName{ nodes.MakeText(name), HashedName::Hash(name) }; };
    SmallVector<SlotName, 8> names;
    for (const auto& p : nodes[m_params])
    {
        names.push_back({ p.name, p.hash });
    }
    // In the order InvokeMacroRenderer binds them
    const auto caught = m_caughtNames;
    if ((caught & UsesCaller) != 0)
    {
        names.push_back(nameOf("caller"));
    }
    if ((caught & UsesKwargs) != 0)
    {
        names.push_back(nameOf("kwargs"));
    }
    if ((caught & UsesVarargs) != 0)
    {
        names.push_back(nameOf("varargs"));
    }
    return nodes.MakeSpan(names);
}

namespace
{
// The arguments of one macro call, read in place rather than copied first: a keyword
// argument binds a parameter that no positional argument filled, the others are extra (kwargs)
struct MacroArgBinder
{
    MacroArgBinder(const ArenaView& macroNodes, ArenaSpan<MacroParam> macroParams, const CallParams& call, bool isCatchingCaller)
        : nodes(macroNodes)
        , params(macroNodes[macroParams])
        , callParams(call)
        , catchCaller(isCatchingCaller)
    {
        // Each argument's keyword value, found in one pass over the keywords, which also
        // counts the extra ones; none for the positional arguments
        if (!call.kwParams.empty())
        {
            keywordValues.resize(params.size());
            for (const auto& [name, value] : call.kwParams)
            {
                const auto idx = BoundIndex(name);
                if (idx < params.size())
                {
                    keywordValues[idx] = &value;
                }
                else if (!(catchCaller && name == "caller"))
                {
                    ++extraKeywords;
                }
            }
        }
    }

    // The tree of the macro, which binding the defaults may switch the context away from
    ArenaView nodes;
    Span<const MacroParam> params;
    const CallParams& callParams;
    bool catchCaller = false;
    SmallVector<const InternalValue*, 8> keywordValues;
    // The keywords that bind no argument (kwargs), caller left out when the macro catches it
    std::size_t extraKeywords = 0;

    [[nodiscard]] HashedName Name(std::size_t idx) const { return { nodes.Text(params[idx].name), params[idx].hash }; }
    [[nodiscard]] const InternalValue* KeywordValue(std::size_t idx) const { return idx < keywordValues.size() ? keywordValues[idx] : nullptr; }

    // The argument a keyword `name` binds: one no positional argument filled; params.size() for none
    [[nodiscard]] std::size_t BoundIndex(std::string_view name) const
    {
        for (auto idx = callParams.posParams.size(); idx < params.size(); ++idx)
        {
            if (nodes.Text(params[idx].name) == name)
            {
                return idx;
            }
        }
        return params.size();
    }
    [[nodiscard]] bool IsBoundKeyword(std::string_view name) const { return BoundIndex(name) < params.size(); }
    [[nodiscard]] bool IsExtraKeyword(std::string_view name) const { return !IsBoundKeyword(name) && !(catchCaller && name == "caller"); }
    // Keywords or positional arguments the macro does not catch
    [[nodiscard]] bool HasExtraArgs(bool catchKwargs, bool catchVarargs) const
    {
        return (!catchKwargs && extraKeywords != 0) || (!catchVarargs && callParams.posParams.size() > params.size());
    }
    [[nodiscard]] bool IsProvided(std::size_t idx) const { return idx < callParams.posParams.size() || KeywordValue(idx) != nullptr; }
};

// Throws for the extra arguments the macro does not catch, which HasExtraArgs found;
// displayName() names the macro
template<typename DisplayName>
[[noreturn]] void ThrowExtraMacroArgs(const MacroArgBinder& binder, bool catchKwargs, const DisplayName& displayName)
{
    const auto& kwParams = binder.callParams.kwParams;
    const auto argsCount = binder.params.size();
    if (!catchKwargs && binder.extraKeywords != 0)
    {
        for (const auto& [name, value] : kwParams)
        {
            if (!binder.IsExtraKeyword(name))
            {
                continue;
            }
            if (kwParams.find("caller"s) != kwParams.end() && binder.IsExtraKeyword("caller"))
            {
                throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "macro " + displayName() + " was invoked with two values for the special caller argument. This is most likely a bug.");
            }
            throw TemplateRuntimeError("macro " + displayName() + " takes no keyword argument '" + name + "'");
        }
    }

    throw TemplateRuntimeError("macro " + displayName() + " takes not more than " + std::to_string(argsCount) + " argument(s)");
}

// The slots of the special names: they follow the arguments, in this order, the ones the
// macro does not catch left out
struct SpecialSlots
{
    std::size_t caller = 0;
    std::size_t kwargs = 0;
    std::size_t varargs = 0;

    SpecialSlots(std::size_t params, bool catchCaller, bool catchKwargs)
        : caller(params)
        , kwargs(params + (catchCaller ? 1U : 0U))
        , varargs(kwargs + (catchKwargs ? 1U : 0U))
    {
    }
};

// Binds the given arguments, and the missing ones as undefined unless their default is bound
// later without seeing the other arguments
// Where a call's names go: `bind(slot, name, value)` binds the argument or special name
// `name`, a HashedName, which has slot `slot` when the macro binds its names in slots
template<typename Bind>
void BindMacroArgs(const MacroArgBinder& binder, bool hasArgDefaults, const RenderContext& context, const Bind& bind)
{
    const auto& posParams = binder.callParams.posParams;
    for (std::size_t idx = 0; idx < binder.params.size(); ++idx)
    {
        const auto name = binder.Name(idx);
        if (idx < posParams.size())
        {
            bind(idx, name, posParams[idx]);
            continue;
        }
        if (const auto* value = binder.KeywordValue(idx))
        {
            bind(idx, name, *value);
            continue;
        }
        if (binder.params[idx].defaultValue && !hasArgDefaults)
        {
            continue;
        }
        bind(idx, name, MakeUndefinedWithHint(context, "parameter '" + std::string(name.name) + "' was not provided"));
    }
}

// Binds caller, kwargs and varargs for a macro that uses them
template<typename Bind>
void BindSpecialMacroArgs(const MacroArgBinder& binder, bool catchKwargs, bool catchVarargs, const RenderContext& context, const Bind& bind)
{
    static const HashedName callerName{ "caller", HashedName::Hash("caller") };
    static const HashedName kwargsName{ "kwargs", HashedName::Hash("kwargs") };
    static const HashedName varargsName{ "varargs", HashedName::Hash("varargs") };
    const auto& posParams = binder.callParams.posParams;
    const auto& kwParams = binder.callParams.kwParams;
    const SpecialSlots slots(binder.params.size(), binder.catchCaller, catchKwargs);
    if (binder.catchCaller)
    {
        // Jinja2: a macro called without a call block, or with caller=None, gets a caller that
        // fails when called
        auto p = kwParams.find(callerName.name);
        const bool hasCaller = p != kwParams.end() && !p->second.IsNone();
        bind(slots.caller, callerName, hasCaller ? p->second : MakeUndefinedWithHint(context, "No caller defined"));
    }
    if (catchKwargs)
    {
        InternalDict kwArgs;
        for (const auto& [name, value] : kwParams)
        {
            if (binder.IsExtraKeyword(name))
            {
                kwArgs[name] = value;
            }
        }
        bind(slots.kwargs, kwargsName, CreateMapAdapter(std::move(kwArgs)));
    }
    if (catchVarargs)
    {
        InternalValueList varArgs;
        for (auto idx = binder.params.size(); idx < posParams.size(); ++idx)
        {
            varArgs.push_back(posParams[idx]);
        }
        bind(slots.varargs, varargsName, ListAdapter::CreateAdapter(std::move(varArgs)).MarkAsTuple());
    }
}

// Binds the defaults of the arguments that were not provided. Jinja2 evaluates every default
// on each call, in the body's scope where the macro is defined (0038 plan, section 4.3), so a
// default sees the names there as they are now, and `acc=[]` is a new list each time
template<typename Bind>
void BindMacroDefaults(const MacroArgBinder& binder, RenderContext& context, const Bind& bind)
{
    for (std::size_t idx = 0; idx < binder.params.size(); ++idx)
    {
        const auto& p = binder.params[idx];
        if (p.defaultValue && !binder.IsProvided(idx))
        {
            bind(idx, binder.Name(idx), binder.nodes[p.defaultValue].Evaluate(context));
        }
    }
}

template<typename Bind>
void BindMacroCall(const MacroArgBinder& binder, bool catchKwargs, bool catchVarargs, bool hasArgDefaults, RenderContext& context, const Bind& bind)
{
    // Missing arguments and the special ones are bound before the defaults are evaluated, so
    // a default sees them and never an outer variable named like a later argument. When no
    // default refers to the arguments nothing is evaluated in between, and a missing argument
    // with a default gets only the default.
    BindMacroArgs(binder, hasArgDefaults, context, bind);
    if (binder.catchCaller || catchKwargs || catchVarargs)
    {
        BindSpecialMacroArgs(binder, catchKwargs, catchVarargs, context, bind);
    }
    BindMacroDefaults(binder, context, bind);
}
} // namespace

// Binds the call arguments the way Jinja2's Macro.__call__ does
namespace
{
// Renders the body of a macro. A stop out of it (docs/tasks/0479) ends the frame as the end of the body does, before
// the guards of the call let go of what the frame held: a closure made in it that something outside holds keeps the
// names the frame had. The rethrow is outside the handler, as in the body loops (renderer.h)
// The end of a body that failed: a stop is closed over as the end of the body is
[[noreturn]] JINJA2CPP_NOINLINE void EndFailedMacroBody(RenderContext& context, size_t link, size_t endScopes)
{
    auto failure = detail::TakeKept();
    if (ClosesOverOnFailure(failure, context))
    {
        context.CaptureClosures(FrameEnd::Call(endScopes, link));
    }
    std::rethrow_exception(std::move(failure));
}

template<typename Body>
void RenderMacroBody(RenderContext& context, size_t link, size_t endScopes, const Body& body)
{
    try
    {
        body();
        return;
    }
    catch (...)
    {
        detail::KeepFailure();
    }
    EndFailedMacroBody(context, link, endScopes);
}
} // namespace

void MacroStatement::InvokeMacroRenderer(const CallParams& callParams, OutStream& stream, RenderContext& context, size_t link) const
{
    const RenderDepthGuard depthGuard;
    const OutStream::PieceHold pieceHold(stream);

    const auto caught = m_caughtNames;
    const bool catchCaller = (caught & UsesCaller) != 0;
    const bool catchKwargs = (caught & UsesKwargs) != 0;
    const bool catchVarargs = (caught & UsesVarargs) != 0;

    const MacroArgBinder binder{ context.Nodes(), m_params, callParams, catchCaller };
    if (binder.HasExtraArgs(catchKwargs, catchVarargs))
    {
        ThrowExtraMacroArgs(binder, catchKwargs, [this, &binder]() { return GetDisplayName(binder.nodes); });
    }

    // The body's `set`s go to the macro's scope, searched before its arguments. A scope or
    // view left by an exception is dropped by the HomeCall. A link that hides no scope is
    // harmless on the view of the arguments, which is pushed anyway
    auto scope = context.EnterScope();
    // The scopes of the body's end, which the call closes over, also when a stop leaves the body
    const size_t endScopes = context.GetScopesCount();
    const UnitCall unitCall(context, m_unitLayout);
    if (m_slotNames.empty())
    {
        // Only the link, which hides the scopes between the body's and the definition
        const bool isLinked = link < context.GetScopesCount() - 1;
        if (isLinked)
        {
            context.PushFrameView({}, link);
        }
        BindMacroCall(binder, catchKwargs, catchVarargs, m_hasArgDefaults, context, [&scope](std::size_t /*slot*/, const HashedName& name, auto&& value) {
            scope.ForName(name) = std::forward<decltype(value)>(value);
        });
        RenderMacroBody(context, link, endScopes, [&] { context.Nodes()[m_mainBody].Render(stream, context); });
        // A macro defined in the body and kept past the call sees what the call had (0326)
        JINJA2CPP_ASSERT(context.GetScopesCount() == endScopes);
        context.CaptureClosures(FrameEnd::Call(endScopes, link));
        if (isLinked)
        {
            context.PopFrameView();
        }
        context.ExitScope();
        return;
    }

    // The arguments in the first slots of the frame (0117 P2), seen by name below the scope,
    // and the link below them
    const auto names = context.Nodes()[m_slotNames];
    const auto slots = context.Frame().slots.first(names.size());
    SlotsGuard guard(context, slots, names);
    context.PushFrameView({ slots, names, context.Nodes() }, link);
    BindMacroCall(binder, catchKwargs, catchVarargs, m_hasArgDefaults, context, [&context, slots, names](std::size_t slot, const HashedName& /*name*/, auto&& value) {
        context.BindSlot(slots[slot], names[slot].hash, std::forward<decltype(value)>(value));
    });
    RenderMacroBody(context, link, endScopes, [&] { context.Nodes()[m_mainBody].Render(stream, context); });
    JINJA2CPP_ASSERT(context.GetScopesCount() == endScopes);
    context.CaptureClosures(FrameEnd::Call(endScopes, link));

    guard.Unbind();
    context.PopFrameView();
    context.ExitScope();
}

namespace
{
// A call block whose call stopped (docs/tasks/0479): Jinja2 yields the undefined value the call gives, which the
// output cannot join (docs/tasks/0362). A failure that is no stop goes on
[[noreturn]] void ThrowStoppedCallBlock(RenderContext& values, HomeCall::Snapshot& snapshot, bool stopped)
{
    if (!stopped)
    {
        detail::RethrowKept();
    }
    detail::DropKept();
    snapshot.Undo();
    const auto undefined = detail::MakeStopUndefined(values);
    throw TemplateRuntimeError("expected str instance, "s + Apply<visitors::PythonTypeNameGetter>(undefined) + " found");
}
} // namespace

void MacroCallStatement::Render(OutStream& os, RenderContext& values)
{
    const auto& call = values.Nodes()[m_call];
    auto fnVal = values.Nodes()[call.GetValueRef()].Evaluate(values);
    // An object of the host language that is callable takes caller= as any call, and so does
    // an engine object with a call operator (joiner()), which refuses it as Python's does
    if (const auto* host = GetHostObject(fnVal))
    {
        fnVal = host::MakeCall(fnVal, *host);
    }
    else if (!GetIf<Callable>(&fnVal))
    {
        if (auto callOperator = Subscript(fnVal, "operator()"s, nullptr); GetIf<Callable>(&callOperator))
        {
            fnVal = std::move(callOperator);
        }
    }
    const auto* callable = GetIf<Callable>(&fnVal);
    if (!callable)
    {
        // Calling a name that does not exist is an UndefinedError under every policy
        CheckUndefinedUse(fnVal, UndefinedUse::Call);
        throw TemplateRuntimeError("'"s + Apply<visitors::PythonTypeNameGetter>(fnVal) + "' object is not callable");
    }

    auto callParams = helpers::EvaluateCallParams(call.GetParams(), values);
    // The macro called may store `caller` where no value of the module shows it (ImportedModule::MayBeReached)
    values.NoteOtherClosure();
    helpers::AddCallerParam(callParams, MakeCallable(values));
    if (callable->GetType() == Callable::Type::Expression)
    {
        // Jinja2 yields the result into the output as it is: only a string joins it, anything
        // else is the TypeError of joining the output (docs/tasks/0362). A plain string is
        // escaped under autoescape, where Jinja2 writes it raw: a deliberate divergence that
        // keeps a callable's data escaped (Ruslan, 2026-11-02); Markup, as a macro's, is not
        InternalValue result;
        bool failed = false;
        HomeCall::Snapshot snapshot(values);
        try
        {
            result = callable->GetExpressionCallable()(callParams, values);
        }
        catch (...)
        {
            failed = true;
            detail::KeepFailure();
        }
        if (failed)
        {
            ThrowStoppedCallBlock(values, snapshot, detail::KeptIsStop());
        }
        if (!IsStringValue(result))
        {
            throw TemplateRuntimeError("expected str instance, "s + Apply<visitors::PythonTypeNameGetter>(result) + " found");
        }
        WriteOutput(os, result, values);
        if (os.WritesEachPiece())
        {
            // generate() yields the call's result as it is (docs/tasks/0493); a plain string escaped here is Markup
            os.MarkPiece(result.IsMarkup() || values.IsOutputAutoescape());
        }
        return;
    }
    // A call block's caller runs into a buffer in Jinja2
    const detail::GenerationFreeze freeze(values);
    const auto mark = os.GetMark(); // NOLINT(clang-analyzer-deadcode.DeadStores): read on the failure path
    HomeCall::Snapshot snapshot(values);
    try
    {
        callable->GetStatementCallable()(callParams, os, values);
        if (os.WritesEachPiece())
        {
            // A macro's result: Markup under the runtime autoescape (docs/tasks/0493)
            os.MarkPiece(values.IsAutoescape());
        }
        return;
    }
    catch (...)
    {
        detail::KeepFailure();
    }
    if (!detail::KeptIsStop() || !os.RollbackTo(mark))
    {
        detail::RethrowKept();
    }
    ThrowStoppedCallBlock(values, snapshot, true);
}

namespace
{
// A `with`, `filter` or generation body rendered by `body` in `inner`, its context: a stop out of it closes over the
// body's names first (FrameEnd::Stopped), and so does a failure a later call can see past (ClosesOverOnFailure). The
// rethrow is outside the handler, as in RenderMacroBody
[[noreturn]] JINJA2CPP_NOINLINE void EndStoppedSoftBody(RenderContext& inner)
{
    auto failure = detail::TakeKept();
    if (ClosesOverOnFailure(failure, inner))
    {
        inner.CaptureClosuresAtStop();
    }
    std::rethrow_exception(std::move(failure));
}

template<typename Body>
void RenderSoftBody(RenderContext& inner, const Body& body)
{
    try
    {
        body();
        return;
    }
    catch (...)
    {
        detail::KeepFailure();
    }
    EndStoppedSoftBody(inner);
}
} // namespace

void DoStatement::Render(OutStream& /*os*/, RenderContext& values)
{
    values.Nodes()[m_expr].Evaluate(values);
}

void WithStatement::Render(OutStream& os, RenderContext& values)
{
    auto innerValues = values.Clone(true);
    auto scope = innerValues.EnterScope();

    const auto& nodes = values.Nodes();
    for (const auto& var : nodes[m_scopeVars])
    {
        StoreName(scope.ForName({ nodes.Text(var.name), var.hash }), nodes[var.value].Evaluate(values));
    }

    RenderSoftBody(innerValues, [&] { values.Nodes()[m_mainBody].Render(os, innerValues); });

    innerValues.CaptureClosuresAtSoftEnd(values.Nodes()[m_resetsAtEnd]);
    innerValues.ExitScope();
    values.SetLoopControl(innerValues.GetLoopControl());
}

void GenerationStatement::Render(OutStream& os, RenderContext& values)
{
    auto innerValues = values.Clone(true);
    auto scope = innerValues.EnterScope();
    // transformers' body is a call block's, with no caller and no extra arguments of its own: they hide the
    // enclosing macro's (docs/tasks/0448)
    if (m_specialNames != 0)
    {
        BindOwnSpecialNames(scope, innerValues);
    }

    auto* tracker = values.GetRendererCallback()->GetGenerationTracker();
    if (!tracker)
    {
        values.Nodes()[m_mainBody].Render(os, innerValues);
    }
    else
    {
        // A nested block is frozen at the start of the outer one's body: transformers measures what the generator has
        // yielded, and the outer block yields nothing until it ends
        const size_t start = tracker->StartPos();
        const size_t before = os.Written();
        {
            const detail::GenerationFreeze freeze(values);
            values.Nodes()[m_mainBody].Render(os, innerValues);
        }
        tracker->Push(start, start + (os.Written() - before));
    }

    innerValues.CaptureClosuresAtSoftEnd(values.Nodes()[m_resetsAtEnd]);
    innerValues.ExitScope();
    values.SetLoopControl(innerValues.GetLoopControl());
}

void GenerationStatement::BindOwnSpecialNames(ScopeRef& scope, const RenderContext& values) const
{
    static const HashedName callerName{ "caller", HashedName::Hash("caller") };
    static const HashedName kwargsName{ "kwargs", HashedName::Hash("kwargs") };
    static const HashedName varargsName{ "varargs", HashedName::Hash("varargs") };
    if ((m_specialNames & MacroStatement::UsesCaller) != 0)
    {
        scope.ForName(callerName) = MakeUndefinedWithHint(values, "No caller defined");
    }
    if ((m_specialNames & MacroStatement::UsesKwargs) != 0)
    {
        scope.ForName(kwargsName) = CreateMapAdapter(InternalDict());
    }
    if ((m_specialNames & MacroStatement::UsesVarargs) != 0)
    {
        scope.ForName(varargsName) = ListAdapter::CreateAdapter(InternalValueList()).MarkAsTuple();
    }
}

void TransStatement::Render(OutStream& os, RenderContext& values)
{
    std::vector<InternalValue> evaluated;
    evaluated.reserve(m_variables.size());
    for (const auto var : values.Nodes()[m_variables])
    {
        evaluated.push_back(values.Nodes()[var].Evaluate(values));
    }

    auto scope = values.EnterScope();
    for (size_t idx = 0; idx < evaluated.size(); ++idx)
    {
        scope[VariableSlot(idx)] = std::move(evaluated[idx]);
    }
    values.Nodes()[m_output].Render(os, values);
    values.ExitScope();
}

void FilterStatement::Render(OutStream& os, RenderContext& values)
{
    auto innerValues = values.Clone(true);
    TargetString arg = RenderToString(values.GetRendererCallback(), [&](OutStream& stream) { RenderSoftBody(innerValues, [&] { values.Nodes()[m_body].Render(stream, innerValues); }); });
    innerValues.CaptureClosuresAtSoftEnd(values.Nodes()[m_resetsAtEnd]);
    // A `break` or `continue` in the body drops its output, as in Jinja2
    values.SetLoopControl(innerValues.GetLoopControl());
    if (values.HasLoopControl())
    {
        return;
    }
    // The body is Markup under autoescape where the block is written; the filtered output is
    // written as is
    InternalValue body(arg);
    body.SetMarkup(values.IsOutputAutoescape());
    const auto result = values.Nodes()[m_expr].Evaluate(body, values);
    os.WriteValue(result);
    if (os.WritesEachPiece())
    {
        // generate() yields the filter's result: Markup when it is (docs/tasks/0493)
        os.MarkPiece(result.IsMarkup());
    }
}

namespace
{
const UndefinedInfo* ResetInfo(const InternalValue& value)
{
    const auto* info = GetUndefinedInfo(value);
    return info && info->isReset ? info : nullptr;
}
} // namespace

// A closure kept past a body does not know what a name of that body held, nor what the body's next run gives it, which
// Jinja2 may read: its output is escaped rather than let through by an undefined value (docs/tasks/0724). `value`, false,
// is the tag's
bool AutoescapeStatement::EscapesForResetName(const InternalValue& value, const RenderContext& values) const
{
    const auto names = values.Nodes()[m_reads];
    return std::any_of(names.begin(), names.end(), [&value, &values](const SlotName& slotName) {
        const auto name = values.Nodes().Text(slotName.name);
        const auto read = values.FindValue(HashedName{ name, slotName.hash });
        const auto* info = read ? ResetInfo(*read) : nullptr;
        if (!info || !info->isContextName)
        {
            return info != nullptr;
        }
        // The body only read the name: the context has what its next run reads. Undefined there, the tag has computed with
        // the right value; else that decides when the tag's value is the name's
        const auto inContext = values.FindValueWhere(std::string(name), [](const InternalValue& found) { return !ResetInfo(found); });
        return inContext && !inContext->IsUndefined() && (!ResetInfo(value) || ConvertToBool(*inContext));
    });
}

void AutoescapeStatement::Render(OutStream& os, RenderContext& values)
{
    const auto value = values.Nodes()[m_expr].Evaluate(values);
    const bool isOn = ConvertToBool(value) || EscapesForResetName(value, values);
    const auto autoescapeGuard = AutoescapeGuard::Statement(values, isOn, m_isVolatile);
    values.EnterScope();
    values.Nodes()[m_body].Render(os, values);
    values.CaptureClosures(FrameEnd::Soft(values.GetScopesCount(), values.Nodes()[m_resetsAtEnd]));
    values.ExitScope();
}

void OutputCheckStatement::Render(OutStream& os, RenderContext& values)
{
    if (const auto* frame = values.GetTemplateFrame(); frame && frame->parent)
    {
        return;
    }
    values.Nodes()[m_output].Render(os, values);
}

void ChainAliasesStatement::Render(OutStream& /*os*/, RenderContext& values)
{
    if (const auto* frame = values.GetTemplateFrame(); frame && frame->parent)
    {
        values.BindChainAliases(values.Nodes()[m_names]);
    }
}

void BindUndefinedStatement::Render(OutStream& /*os*/, RenderContext& values)
{
    const auto& nodes = values.Nodes();
    if (!nodes[m_aliases].empty())
    {
        auto scope = values.GetCurrentScope();
        values.BindFromBelow(scope, nodes[m_aliases]);
    }
    if (nodes[m_names].empty())
    {
        return;
    }
    values.SetHasEntryBindings();
    auto scope = values.GetCurrentScope();
    for (const auto& name : nodes[m_names])
    {
        const auto text = nodes.Text(name.name);
        auto& value = scope.ForName({ text, name.hash });
        if (value.IsUndefined())
        {
            value = MakeUndefined(values, std::string(text));
            auto* undefined = GetIf<UndefinedValue>(&value);
            undefined->atEntry = true;
            undefined->entryHash = static_cast<std::uint32_t>(name.hash);
        }
    }
}
} // namespace v2
} // namespace jinja2
