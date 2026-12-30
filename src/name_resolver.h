#ifndef JINJA2CPP_SRC_NAME_RESOLVER_H
#define JINJA2CPP_SRC_NAME_RESOLVER_H

#include "internal_value.h"
#include "node_arena.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
class BindUndefinedStatement; // NOLINT(cppcoreguidelines-virtual-class-destructor): forward declaration of a final class
class CallExpression;
class ForStatement; // NOLINT(cppcoreguidelines-virtual-class-destructor): forward declaration of a final class
class IRendererBase;
class MacroStatement;
class ValueRefExpression;
struct TargetNode;

// Decides at Load which names a render reads from slots (docs/design/0117-name-slots-plan.md,
// phases P1 and P2). The parsers tell it the frames they enter (units, loops, loop filters,
// `with` bodies), the names stored in each, and the name expressions made in a frame that may
// bind names. Once the template has parsed, Resolve gives each macro and call block its
// arguments' slots and each loop its slots in its unit's frame, and each name expression read
// inside the macro or loop that binds it, with no store of the name in between, the slot of
// that binding. Every other name stays a lookup by name.
//
// It also finds the names a frame binds at its entry, as Jinja2's idtracking does
// (docs/tasks/0168): a name the frame stores, outside every branch, and does not read itself
// before that store is the frame's own from the start, so a frame inside it that reads the
// name before the store sees it undefined, not the value outside. A frame's body starts with a
// BindUndefinedStatement for those names (EntryBinding); Resolve drops the ones a frame around
// it reads or binds, which Jinja2 aliases to the outer value. A block, and a template included
// or imported with context, pass over those bindings at render (docs/tasks/0201). A macro that
// defines macros copies such an outer value instead as it is called, as Jinja2 does for every name a
// frame stores (VAR_LOAD_ALIAS): its closures keep the copy when the frame around has reset or
// changed its own (docs/tasks/0668). The other frames end before the one around them runs on.
class NameResolver
{
public:
    using FrameId = std::uint32_t;
    static constexpr FrameId NoFrame = 0xFFFFFFFF;

    // A template body, a macro, a call block's body or a block: a new frame of slots per call
    FrameId PushUnit(FrameId parent, NodeRef<IRendererBase> owner);
    // A macro or a call block's body: a unit that binds its arguments, the special names it
    // catches (caller, kwargs, varargs) among them, in slots of its frame
    FrameId PushMacro(FrameId parent, NodeRef<MacroStatement> macro);
    // The body of `loop`. A recursive loop and everything in it up to the next unit keep
    // their names in scopes: its body runs again for each loop(...) call
    FrameId PushFor(FrameId parent, NodeRef<ForStatement> loop, bool isRecursive);
    // The filter of a loop being parsed: its targets are the loop's, bound to slots of their
    // own while the filter looks ahead; `loop` is not bound there
    FrameId PushFilter(FrameId parent, bool isRecursive);
    void LinkFilter(FrameId filter, FrameId loop);
    // The body of `with`, whose targets are stores, or another body run in a scope of its own
    // (a block `set`, `filter`, `autoescape`)
    FrameId PushWith(FrameId parent);
    // Expressions evaluated where no frame of the template is known (macro defaults)
    FrameId PushDynamic(FrameId parent);
    [[nodiscard]] FrameId Parent(FrameId frame) const { return m_frames[frame].parent; }

    // How a frame comes to hold a name
    enum class StoreKind : std::uint8_t
    {
        // `set`, a macro, an import alias, in the frame's own body
        Store,
        // The same inside a branch (SetInBranch): never bound at entry
        Branch,
        // A `with` target: bound as the frame starts (a loop's targets and a macro's arguments
        // are found on their statements, BindsName)
        Target,
        // A name the frame may hold that Jinja2 does not store (an imported name besides its
        // alias): never bound at entry, and not a declaration (UndeclaredNames)
        Hidden
    };
    // `name` is set in a scope of `frame`'s statement (`set`, a macro, an import alias), in a
    // branch of the body when the parser says so (SetInBranch). The resolver keeps the view:
    // `name` is text of the arena, which outlives it (docs/tasks/0205)
    void AddStore(FrameId frame, std::string_view name) { AddStore(frame, name, m_inBranch ? StoreKind::Branch : StoreKind::Store); }
    void AddStore(FrameId frame, std::string_view name, StoreKind kind)
    {
        if (frame != NoFrame)
        {
            DoAddStore(frame, name, kind, false, {});
        }
    }
    // The names a `set` or `with` target stores; namespace attributes store none, and read their namespace's name in
    // `frame` as a name expression there does, so that a later store of the name in a frame around it binds it at
    // that frame's entry (EntryBinding, docs/tasks/0658). `target` is in the arena, whose blocks do not move while
    // it grows
    void AddStores(FrameId frame, Span<const TargetNode> target, NodeArena& nodes, StoreKind kind);
    void AddStores(FrameId frame, Span<const TargetNode> target, NodeArena& nodes) { AddStores(frame, target, nodes, m_inBranch ? StoreKind::Branch : StoreKind::Store); }

    [[nodiscard]] FrameId Current() const { return m_current; }
    // A call expression made in the current frame (docs/tasks/0558). Jinja2 hands a `pass_context` callable the
    // context derived with the names `set` stored so far in the loop or block body the call is written in
    // directly. Resolve gives the call those names, `set`s before it in the frame; only those can be in the body's
    // scope when it runs, which a pass empties. Inline: most frames store nothing by `set`
    void NoteCall(NodeRef<CallExpression> call)
    {
        if (m_current != NoFrame && m_frames[m_current].hasSets)
        {
            NoteBodyCall(call);
        }
    }
    // Calls made while it lives are not in the body: Jinja2 parses a `filter` statement's arguments and an
    // `autoescape` value in a frame of their own, which the engine parses before it enters the body's frame
    class NoBodyCalls
    {
    public:
        explicit NoBodyCalls(NameResolver& names)
            : m_names(names)
        {
            ++m_names.m_noBodyCalls;
        }
        ~NoBodyCalls() { --m_names.m_noBodyCalls; }
        NoBodyCalls(const NoBodyCalls&) = delete;
        NoBodyCalls(NoBodyCalls&&) = delete;
        NoBodyCalls& operator=(const NoBodyCalls&) = delete;
        NoBodyCalls& operator=(NoBodyCalls&&) = delete;

    private:
        NameResolver& m_names;
    };
    // The hashes of the names read inside a macro or call block, wherever: by a name expression
    // (AddUse), or as the namespace of a `set ns.attr` target (AddStores). BeginReads before its
    // parameters and EndReads after its body give the names they read (MacroStatement::SetBodyReads);
    // outside every macro nothing is recorded
    [[nodiscard]] std::uint32_t BeginReads()
    {
        ++m_readsOpen;
        return static_cast<std::uint32_t>(m_readHashes.size());
    }
    // The reads since `mark`, sorted and unique in place: the enclosing macros read them too
    [[nodiscard]] Span<const std::size_t> EndReads(std::uint32_t mark)
    {
        auto* const first = m_readHashes.begin() + mark;
        std::sort(first, m_readHashes.end());
        m_readHashes.erase(std::unique(first, m_readHashes.end()), m_readHashes.end());
        if (m_readsOpen != 0)
        {
            --m_readsOpen;
        }
        return Span<const std::size_t>(m_readHashes.data() + mark, m_readHashes.size() - mark);
    }
    // Whether a macro or call block is being parsed: the reads are recorded only then
    [[nodiscard]] bool ReadsOpen() const { return m_readsOpen != 0; }
    // A read of the name with hash `hash` that no name expression makes: a filter or test that
    // falls back to a value of its name, the gettext function a `trans` calls
    void AddRead(std::size_t hash)
    {
        if (m_readsOpen != 0)
        {
            RecordRead(hash);
        }
    }
    // The read of the name expression `ref`, while ReadsOpen. Out of line, so that the parse of
    // a name expression keeps its own code small
    void AddReadOf(const NodeArena& nodes, NodeRef<ValueRefExpression> ref);
    // AddRead of the name `name`, while ReadsOpen. Out of line, hashing there: another call of
    // the name hash in the expression parser made GCC stop inlining it into the parse of every
    // name expression (bench/count.py, Load rows)
    void AddReadOfName(std::string_view name);
    // A read of every name in sight: an include or import with context, `applymacro`, a block
    void AddReadOfAll() { AddRead(AllNames); }
    // An include or import with context is parsed: a macro around it passes it the names it stores later too, as they
    // are when it is called (AddAliases)
    void NotePassOfNames()
    {
        if (m_readsOpen != 0)
        {
            m_namePasses.push_back(static_cast<std::uint32_t>(m_stores.size()));
        }
    }
    // The hash AddReadOfAll records; a name of the same hash only keeps a closure's every name
    static constexpr std::size_t AllNames = ~std::size_t{ 0 };
    void SetCurrent(FrameId frame) { m_current = frame; }
    // The statements parsed next are in a branch of the current frame's body (`if`, `elif`,
    // `else`, a loop's `else`)
    void SetInBranch(bool inBranch) { m_inBranch = inBranch; }
    // A name expression made in the current frame; its read is noted apart (AddRead)
    void AddUse(NodeRef<ValueRefExpression> ref)
    {
        if (m_current == NoFrame)
        {
            return;
        }
        m_reads.emplace_back(ref, m_current);
        if (m_frames[m_current].mayBind)
        {
            m_uses.emplace_back(ref, m_current);
        }
    }
    // `self` read in the current frame, by no name expression (SelfRefExpression): for UndeclaredNames only
    void NoteSelfRead()
    {
        if (m_current != NoFrame)
        {
            RecordSelfRead();
        }
    }
    // Called when the body of `frame` (a template, block, macro, call block, loop or `with`)
    // ends: the statement that binds the names the frame holds from its entry, to put first in
    // the body, or none
    NodeRef<BindUndefinedStatement> EntryBinding(FrameId frame, NodeArena& nodes) { return MayBindAtEntry(frame) ? MakeEntryBinding(frame, nodes) : NodeRef<BindUndefinedStatement>(); }
    // False when EntryBinding of `frame` surely finds none: a name needs a store in the frame
    // and a read in a frame inside it (or a tuple's, Store::readByTuple). Most frames have neither, and the check stays inline,
    // as the call costs more than it (docs/tasks/0205)
    [[nodiscard]] bool MayBindAtEntry(FrameId frame) const { return m_frames[frame].firstStore != m_stores.size() && (m_frames.size() != std::size_t{ frame } + 1 || m_hasTupleReads || !m_namePasses.empty()); }
    // Called when the body of `frame` (a loop or a `with`, `filter`, `autoescape`, block `set` or `generation`
    // body) ends: the names it stores, in a branch too, which Jinja2 resets as the body ends, so that a closure
    // defined inside and kept past it reads them as undefined (FrameEnd::resets, docs/tasks/0526). Empty when
    // no macro or call block is defined inside, which most frames are. With `withReads`, also the names the body
    // reads from the context that no frame around it reads, stores or binds: Jinja2 resolves them into the body's
    // frame and resets them too (docs/tasks/0655). Whether a frame around reads one is known once the template has
    // parsed: Resolve blanks the ones it does (an entry with an empty name, which no reset uses)
    [[nodiscard]] ArenaSpan<SlotName> NamesResetAtEnd(FrameId frame, NodeArena& nodes, bool withReads = true);
    // The names `frame` itself has read so far
    [[nodiscard]] ArenaSpan<SlotName> NamesRead(FrameId frame, NodeArena& nodes) const;
    // A recursive loop's resets are copied after its reads (ForStatement::SetRecursiveBody): the copy at `to`, whose
    // first `shift` entries are not from `from`, is the one Resolve finishes
    void MoveResets(ArenaSpan<SlotName> from, ArenaSpan<SlotName> to, std::size_t shift);
    // The names a template that extends another reads at its top level, or stores in a branch there, that a macro of it
    // reads too: Jinja2 resolves each as the template starts, into a local of its root function, which its macros read
    // whatever a parent sets later (ChainAliasesStatement, docs/tasks/0672). `root` is the template's own frame, NoFrame
    // for one that extends none. Gives each block the same names of its own, which the template may set once the block
    // has ended (BlockStatement::SetAliases, docs/tasks/0703). Called after the parse. Empty without a macro
    [[nodiscard]] ArenaSpan<SlotName> TopLevelAliases(FrameId root, NodeArena& nodes) const { return m_lastMacro == NoFrame ? ArenaSpan<SlotName>() : MakeAliases(root, nodes); }

    // Assigns the slots; called once, after a parse without errors. A template with no entry
    // binding and no macro or loop that binds slots has nothing to resolve
    void Resolve(NodeArena& nodes)
    {
        if (!m_entryNames.empty() || !m_pendingResets.empty())
        {
            ResolveOutward(nodes);
        }
        if (m_hasSlots)
        {
            ResolveSlots(nodes);
        }
        if (!m_bodyCalls.empty())
        {
            ResolveBodySets(nodes);
        }
    }
    // The names a render looks up in the context, as jinja2.meta.find_undeclared_variables
    // finds them (docs/tasks/0236), in parse order and with repeats: the names read, and the
    // names stored in a branch, where no store before them in their frame, no frame around
    // them and no binder (a loop target, `loop`, a macro's argument, `self`, a block's `super`)
    // declares them. Called after a parse without errors; the views are text of the arena
    [[nodiscard]] std::vector<std::string_view> UndeclaredNames(const NodeArena& nodes) const;
    // The name expressions made where a slot may be bound, in parse order (for the tests)
    [[nodiscard]] Span<const std::pair<NodeRef<ValueRefExpression>, FrameId>> Uses() const { return m_uses; }
    // How many stores the resolution of slots looked at, for a check that it stays linear in the template
    // (docs/tasks/0592)
    [[nodiscard]] std::size_t StoresScanned() const { return m_storesScanned; }
    // How many reads and binders the entry bindings looked at, for a check that it stays linear in the template
    // (docs/tasks/0676)
    [[nodiscard]] std::size_t EntryWork() const { return m_entryWork; }

private:
    enum class Kind : std::uint8_t
    {
        Unit,
        For,
        Filter,
        With,
        Dynamic
    };

    struct Frame
    {
        FrameId parent = NoFrame;
        Kind kind = Kind::Unit;
        // Inside a recursive loop: nothing binds slots
        bool isDynamicRegion = false;
        // Inside a loop of this unit, where a name may resolve to a slot
        bool mayBind = false;
        // The loop of a For frame, the owner of a Unit frame
        NodeRef<IRendererBase> node;
        // A Filter frame's loop
        FrameId loop = NoFrame;
        FrameId unit = NoFrame;
        // A name is stored in the frame (m_stores)
        bool hasStores = false;
        // A name is stored by `set` in the frame
        bool hasSets = false;
        // A Unit frame of a macro: its arguments are bound in slots
        bool isMacro = false;
        // Resolve: a For frame's names, `loop` first, or a macro's arguments, and their slot
        // range (a macro's from the first slot of its frame)
        Span<const SlotName> binders;
        std::uint32_t offset = 0;
        std::uint32_t size = 0;
        bool isSlotted = false;
        // Resolve: a Unit frame's number in the template, and the number of slots of its
        // frame: its own names', then its loops'
        UnitId unitId;
        std::uint32_t frameSize = 0;
        // A macro's: the names its body reads from its arguments' slots
        std::uint32_t argReads = 0;
        // The reads and stores made from the frame's start on (m_reads, m_stores)
        std::uint32_t firstRead = 0;
        std::uint32_t firstStore = 0;
        // A Unit frame of a block: it sees the names of the frames around it through the
        // context only, as a Jinja2 block does
        bool isBlock = false;
        // The statement that binds names at the frame's entry (EntryBinding)
        NodeRef<BindUndefinedStatement> entry;
    };
    static_assert(std::is_trivially_destructible_v<Frame>);

    FrameId Push(FrameId parent, Kind kind);
    // Gives a loop its slot range in its unit's frame
    void PlaceLoop(NodeArena& nodes, Frame& frame);
    // Gives a macro's arguments the first slots of its frame
    static void PlaceMacroArgs(NodeArena& nodes, Frame& frame);
    static void SetUnitLayout(NodeArena& nodes, NodeRef<IRendererBase> owner, UnitLayout layout);
    // `setText` is the arena's text of `name` when a `set` stores it (`bySet`, AddStores)
    void DoAddStore(FrameId frame, std::string_view name, StoreKind kind, bool bySet, ArenaText setText);
    void NoteBodyCall(NodeRef<CallExpression> call);
    // Gives the calls NoteBodyCall found the names of their frame's `set`s before them
    void ResolveBodySets(NodeArena& nodes);
    struct BodyCall;
    void ResolveFrameBodySets(NodeArena& nodes, const BodyCall* first, const BodyCall* last);
    // A name a frame may bind at its entry (EntryBinding)
    struct EntryCandidate
    {
        std::size_t hash = 0;
        std::string_view name;
        std::uint32_t readsBefore = 0;
        // The store's place in m_stores
        std::uint32_t order = 0;
        bool isDropped = false;
        bool isReadInside = false;
    };
    struct EntryName;
    // The name of read `idx` of m_reads. Inline: the scans of the reads call it for each
    template<typename Nodes>
    [[nodiscard]] HashedName ReadName(std::size_t idx, const Nodes& nodes) const
    {
        if (const auto ref = m_reads[idx].first)
        {
            return nodes[ref].GetHashedName(nodes);
        }
        return TargetReadName(idx);
    }
    // ... of a read of m_targetReads
    [[nodiscard]] HashedName TargetReadName(std::size_t idx) const;
    void MarkCandidateReads(FrameId frameId, Span<EntryCandidate> candidates, const NodeArena& nodes) const;
    // ... from ReadIndex, once the scans of the reads have looked at more than a few times the template's
    void MarkIndexedReads(FrameId frameId, Span<EntryCandidate> candidates, const NodeArena& nodes) const;
    // Whether `frame` binds `name` as it starts: a loop target, `loop`, a macro's argument
    [[nodiscard]] bool BindsName(FrameId frame, std::string_view name, const NodeArena& nodes) const;
    // What UndeclaredNames looks up for every name, made once so that the check is linear in
    // the reads and stores (times the depth of frames): the first store of a name in each frame,
    // and the frames that read a special name (`caller`, `varargs`, `kwargs`) or hold one that does
    using FrameName = std::pair<FrameId, std::string_view>;
    struct FrameNameHash
    {
        std::size_t operator()(const FrameName& key) const noexcept;
    };
    struct DeclarationIndex
    {
        std::unordered_map<FrameName, std::size_t, FrameNameHash> firstStores;
        std::unordered_set<FrameName, FrameNameHash> specialReads;
    };
    [[nodiscard]] DeclarationIndex MakeDeclarationIndex(const NodeArena& nodes) const;
    // The frames' stored names, by frame, for a body of many stores (ResolveSlots, docs/tasks/0592)
    using StoreIndex = std::unordered_set<FrameName, FrameNameHash>;
    // Whether `frame` stores `name`; `index` holds every store when not null. The test of a frame with no store is
    // inline: most frames a read passes have none
    [[nodiscard]] bool IsStored(FrameId frame, std::string_view name, const StoreIndex* index) const { return m_frames[frame].hasStores && IsStoredIn(frame, name, index); }
    [[nodiscard]] bool IsStoredIn(FrameId frame, std::string_view name, const StoreIndex* index) const;
    [[nodiscard]] const StoreIndex* IndexStores(std::optional<StoreIndex>& index) const;
    // The reads made so far, for MarkIndexedReads (docs/tasks/0676). A read counts for an entry binding of a frame
    // around it when no block lies between them, that is when the innermost block around the read's frame, or the
    // frame itself, is the frame's own innermost one: by that block and the name, the places of the reads; by the
    // read's frame and the name, the place of the first. Grows as the parse goes on, reads made after `indexed`
    // being added at the next use
    struct ReadIndex
    {
        std::unordered_map<FrameName, std::vector<std::uint32_t>, FrameNameHash> byBlock;
        std::unordered_map<FrameName, std::uint32_t, FrameNameHash> firstInFrame;
        // By frame, the innermost block that is the frame or around it, NoFrame when none is
        std::vector<FrameId> blocks;
        std::size_t indexed = 0;
    };
    void UpdateReadIndex(ReadIndex& index, const NodeArena& nodes) const;
    // Whether `name`, read or stored in `frame`, is declared there: the stores of the frame
    // before `storeEnd` (an index of m_stores) and every store of the frames around it count, as
    // Jinja2 analyses a frame's body in order and the frames inside it after it (idtracking)
    [[nodiscard]] bool IsDeclared(FrameId frame, std::string_view name, std::size_t storeEnd, const DeclarationIndex& index, const NodeArena& nodes) const;
    // Whether `frame` binds `name` as it starts, for UndeclaredNames: BindsName, a filter's
    // loop targets, the arguments of the macro whose defaults the frame evaluates
    [[nodiscard]] bool DeclaresAtEntry(FrameId frame, std::string_view name, const DeclarationIndex& index, const NodeArena& nodes) const;
    [[nodiscard]] bool IsBoundOutside(FrameId frameId, const EntryName& entry, const NodeArena& nodes) const;
    // Gives each entry binding the names no frame around its own reads or binds, and those one does that a macro
    // copies (EntryName::isAlias); `isIndexed` when ResolveOuterNames has told which
    void ResolveEntryBindings(NodeArena& nodes, bool isIndexed);
    // MakeEntryBinding's: the stores of `frame` that may bind a name at its entry, each name once, sorted by hash
    [[nodiscard]] SmallVector<EntryCandidate, 4> FindCandidates(FrameId frame, const NodeArena& nodes) const;
    // Adds to m_entryNames, whose names of the frame are from `firstEntry` on, the names the macro `frame`, which has a
    // macro inside, copies from a frame around it that holds them (EntryName::isAlias). Throws std::bad_alloc
    void AddAliases(FrameId frame, std::size_t firstEntry, const NodeArena& nodes);
    // The first NotePassOfNames in `frame`, the innermost one that has not ended, the end of m_namePasses when none
    [[nodiscard]] const std::uint32_t* FirstPassOfNames(FrameId frame) const;
    // Whether `frame` stores a name after it
    [[nodiscard]] bool PassesNamesBeforeStore(FrameId frame) const;
    // The part of Resolve for the names that depend on the frames around: entry bindings and resets
    void ResolveOutward(NodeArena& nodes);
    // Blanks the reads NamesResetAtEnd added that a frame around reads, stores or binds (docs/tasks/0655), and with
    // `withEntries` finds IsBoundOutside for every one of m_entryNames, in time linear in the template
    void ResolveOuterNames(NodeArena& nodes, bool withEntries);
    // Calls `visit(frameId, name)` with each name `frame` binds as it starts (BindsName)
    static void VisitBinders(const Frame& frame, FrameId frameId, const NodeArena& nodes, FunctionRef<void(FrameId, std::string_view)> visit);
    // The frame of read `idx` of m_reads: a macro's defaults are read in its frame, as in Jinja2, next after theirs
    // (ParseMacroParams)
    [[nodiscard]] FrameId ReadFrame(std::size_t idx) const
    {
        const auto frame = m_reads[idx].second;
        const auto next = std::size_t{ frame } + 1;
        const bool isDefault = m_frames[frame].kind == Kind::Dynamic && next < m_frames.size() && m_frames[next].isMacro && m_frames[next].parent == m_frames[frame].parent;
        return isDefault ? static_cast<FrameId>(next) : frame;
    }
    NodeRef<BindUndefinedStatement> MakeEntryBinding(FrameId frameId, NodeArena& nodes);
    [[nodiscard]] ArenaSpan<SlotName> MakeAliases(FrameId root, NodeArena& nodes) const;
    // The frame whose locals a frame sees (MakeAliases): the block it is in, else the template's own, NoFrame when that is
    // not `root`, and whether it does from inside a macro
    struct Home
    {
        FrameId frame = NoFrame;
        bool inMacro = false;
    };
    // By frame; empty when none sees them from inside a macro
    [[nodiscard]] std::vector<Home> HomesInMacros(FrameId root) const;
    // The names read in the macros of each home
    [[nodiscard]] std::unordered_set<FrameName, FrameNameHash> NamesInMacros(const std::vector<Home>& homes, const NodeArena& nodes) const;
    void ResolveSlots(NodeArena& nodes);
    // The slot `ref` reads, Dynamic when it is looked up by name
    [[nodiscard]] std::pair<SlotIndex, UnitId> Find(const NodeArena& nodes, NodeRef<ValueRefExpression> ref, FrameId frame, const StoreIndex* stores) const;
    // Find in the frame of a macro's unit
    [[nodiscard]] std::pair<SlotIndex, UnitId> FindInMacro(const NodeArena& nodes, const HashedName& name, FrameId frameId, const StoreIndex* stores) const;
    static constexpr std::size_t NoSlot = ~std::size_t{ 0 };
    [[nodiscard]] static std::size_t LoopSlotOf(const NodeArena& nodes, const HashedName& name, const Frame& loop, bool isFilter);
    // The slot of the binder at `place` of `loop`, NoSlot when `place` is past its binders
    [[nodiscard]] static std::size_t SlotOfPlace(const Frame& loop, bool isFilter, std::size_t place)
    {
        return place == loop.binders.size() ? NoSlot : loop.offset + (isFilter ? loop.binders.size() - 1 : 0) + place;
    }
    // The place of `name` among the binders of a loop or macro of more than FewBinders from `first` on (LoopSlotOf,
    // FindInMacro), by RareState::binders
    static constexpr std::size_t FewBinders = 16;
    // Indexes the binders of `frameId`, which has more than FewBinders, as ResolveSlots places them
    void IndexBinders(const NodeArena& nodes, FrameId frameId);
    [[nodiscard]] std::size_t IndexedBinderPlace(const HashedName& name, FrameId frameId, std::size_t first) const;

    // Inline room for a template with a few loops, so that most parses allocate nothing here
    SmallVector<Frame, 8> m_frames;
    SmallVector<std::pair<NodeRef<ValueRefExpression>, FrameId>, 16> m_uses;
    struct Store
    {
        FrameId frame = NoFrame;
        StoreKind kind = StoreKind::Store;
        // Stored by `set`, not by a macro, an import or `with`
        bool bySet = false;
        // A namespace attribute of the same `set` tuple stores into the name after it (`set n, n.v = ...`): Jinja2
        // tests that namespace as the frame's own name before the statement, which binds the name at the frame's
        // entry as a read inside would (EntryBinding, docs/tasks/0658)
        bool readByTuple = false;
        // The reads made before the store (m_reads)
        std::uint32_t readsBefore = 0;
        // Text of the arena
        std::string_view name;
        // A `set`'s name as the arena keeps it, which the calls of a body share (ResolveFrameBodySets)
        ArenaText setText;
    };
    // A call that may be in a loop or block body (NoteCall), and the stores made before it
    struct BodyCall
    {
        NodeRef<CallExpression> call;
        FrameId frame = NoFrame;
        std::uint32_t storesBefore = 0;
    };
    // A name a frame binds at its entry: to undefined unless a frame around it reads or binds it (`isUndefined`), to
    // that frame's value if one does (`isAlias`)
    struct EntryName
    {
        FrameId frame = NoFrame;
        std::size_t hash = 0;
        // Text of the arena, as Store's
        std::string_view name;
        bool isUndefined = false;
        bool isAlias = false;
        // An alias of a name stored in a branch, which Jinja2 resolves as the frame starts whether a frame around holds
        // it or not: what a block or a child's macro finds in the context may change after (docs/tasks/0729)
        bool isInBranch = false;
        // ResolveOuterNames: IsBoundOutside
        bool isBoundOutside = false;
    };
    // Every name expression made in a frame, in parse order
    // Inline room for a page of expressions, then doubling: most templates read fewer names, and
    // a long one reads thousands (docs/tasks/0205)
    // ... and the reads of the namespaces of `set ns.attr` targets, whose entries there have no expression: their names
    // by their place in m_reads (AddStores, docs/tasks/0658)
    SmallVector<std::pair<NodeRef<ValueRefExpression>, FrameId>, 64, SmallVectorDoubling> m_reads;
    SmallVector<std::pair<std::uint32_t, HashedName>, 16, SmallVectorDoubling> m_targetReads;
    // The resets NamesResetAtEnd made with reads, from entry `firstRead` on, that Resolve finishes
    struct PendingResets
    {
        ArenaSpan<SlotName> names;
        std::uint32_t firstRead = 0;
        FrameId frame = NoFrame;
    };
    std::vector<PendingResets> m_pendingResets;
    // The last macro frame pushed: frames are numbered as they start, so a frame holds a macro if it came after it
    FrameId m_lastMacro = NoFrame;
    // The names stored in frames, in parse order; most templates store a few
    SmallVector<Store, 8, SmallVectorDoubling> m_stores;
    std::vector<EntryName> m_entryNames;
    // The stores made before each NotePassOfNames (m_stores)
    SmallVector<std::uint32_t, 4> m_namePasses;
    // The calls after a `set` of their loop or block body; most templates have a few, none on the heap
    SmallVector<BodyCall, 32, SmallVectorDoubling> m_bodyCalls;
    std::uint32_t m_noBodyCalls = 0;
    // Out of line: the parse of every name expression inlines the check of AddRead
    void RecordRead(std::size_t hash);
    void RecordSelfRead();

    // BeginReads. Inline: a template's macros read a few dozen names, and a heap buffer showed
    // in Load/macros (bench/count.py)
    SmallVector<std::size_t, 32> m_readHashes;
    std::uint32_t m_readsOpen = 0;
    FrameId m_current = NoFrame;
    bool m_inBranch = false;
    // A Store has readByTuple: a frame inside is no longer the only way to bind a name at entry (MayBindAtEntry)
    bool m_hasTupleReads = false;
    bool m_hasSlots = false;
    // StoresScanned
    mutable std::size_t m_storesScanned = 0;
    // EntryWork
    mutable std::size_t m_entryWork = 0;
    // What few templates need, made on first use, behind one pointer that every Load tests once (docs/tasks/0711)
    struct RareState
    {
        // The frames NoteSelfRead was called in; one repeated in turn is there once
        std::vector<FrameId> selfReads;
        // The indexes of a big template (docs/tasks/0676): the reads, once the scans pass their budget
        // (MarkCandidateReads), and by loop or macro and name, the places of the binders of those of more than
        // FewBinders (IndexBinders, m_hasBinderIndex)
        ReadIndex reads;
        bool hasReads = false;
        std::unordered_map<FrameName, std::size_t, FrameNameHash> binders;
    };
    [[nodiscard]] RareState& Rare() const;
    mutable std::unique_ptr<RareState> m_rare;
    bool m_hasBinderIndex = false;
};
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_NAME_RESOLVER_H
