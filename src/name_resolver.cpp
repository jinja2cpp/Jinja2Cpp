#include "name_resolver.h"
#include "contracts.h"

#include "expression_evaluator.h"
#include "expression_parser.h"
#include "internal_value.h"
#include "node_arena.h"
#include "renderer.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"
#include "statements.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
NameResolver::FrameId NameResolver::Push(FrameId parent, Kind kind)
{
    const auto id = static_cast<FrameId>(m_frames.size());
    FrameId unit = id;
    bool isDynamicRegion = false;
    bool mayBind = false;
    if (parent != NoFrame && kind != Kind::Unit)
    {
        const auto& outer = m_frames[parent];
        unit = outer.unit;
        isDynamicRegion = outer.isDynamicRegion;
        mayBind = outer.mayBind;
    }
    auto& frame = m_frames.emplace_back();
    frame.parent = parent;
    frame.kind = kind;
    frame.unit = unit;
    frame.isDynamicRegion = isDynamicRegion;
    frame.mayBind = mayBind;
    frame.firstRead = static_cast<std::uint32_t>(m_reads.size());
    frame.firstStore = static_cast<std::uint32_t>(m_stores.size());
    return id;
}

NameResolver::FrameId NameResolver::PushUnit(FrameId parent, NodeRef<IRendererBase> owner)
{
    const auto id = Push(parent, Kind::Unit);
    m_frames[id].node = owner;
    // The template's own body has no frame around it; any other unit that is not a macro is a block
    m_frames[id].isBlock = parent != NoFrame;
    return id;
}

NameResolver::FrameId NameResolver::PushMacro(FrameId parent, NodeRef<MacroStatement> macro)
{
    const auto id = Push(parent, Kind::Unit);
    auto& frame = m_frames[id];
    frame.node = macro;
    frame.isMacro = true;
    frame.mayBind = true;
    m_hasSlots = true;
    m_lastMacro = id;
    return id;
}

NameResolver::FrameId NameResolver::PushFor(FrameId parent, NodeRef<ForStatement> loop, bool isRecursive)
{
    const auto id = Push(parent, Kind::For);
    auto& frame = m_frames[id];
    frame.node = loop;
    frame.isDynamicRegion = frame.isDynamicRegion || isRecursive;
    frame.mayBind = !frame.isDynamicRegion;
    m_hasSlots = m_hasSlots || frame.mayBind;
    return id;
}

NameResolver::FrameId NameResolver::PushFilter(FrameId parent, bool isRecursive)
{
    const auto id = Push(parent, Kind::Filter);
    auto& frame = m_frames[id];
    frame.isDynamicRegion = frame.isDynamicRegion || isRecursive;
    frame.mayBind = !frame.isDynamicRegion;
    return id;
}

void NameResolver::LinkFilter(FrameId filter, FrameId loop)
{
    m_frames[filter].loop = loop;
}

NameResolver::FrameId NameResolver::PushWith(FrameId parent)
{
    return Push(parent, Kind::With);
}

NameResolver::FrameId NameResolver::PushDynamic(FrameId parent)
{
    const auto id = Push(parent, Kind::Dynamic);
    m_frames[id].mayBind = false;
    return id;
}

void NameResolver::DoAddStore(FrameId frame, std::string_view name, StoreKind kind, bool bySet, ArenaText setText)
{
    m_frames[frame].hasStores = true;
    m_frames[frame].hasSets = m_frames[frame].hasSets || bySet;
    m_stores.push_back(Store{ frame, kind, bySet, false, static_cast<std::uint32_t>(m_reads.size()), name, setText });
}

void NameResolver::AddStores(FrameId frame, Span<const TargetNode> target, NodeArena& nodes, StoreKind kind)
{
    const auto firstStore = m_stores.size();
    // The names a tuple stores so far, by name, made at its first attribute: most targets have none, and a `set` of a
    // name builds no map
    std::optional<std::unordered_map<std::string_view, std::size_t>> stored;
    // The first store not in the map yet: a name stored twice is in it once
    auto next = firstStore;
    for (const auto& node : target)
    {
        if (node.IsPlainName())
        {
            if (frame != NoFrame)
            {
                DoAddStore(frame, nodes.Text(node.name), kind, true, node.name);
            }
            continue;
        }
        if (node.attr.empty())
        {
            continue;
        }
        const auto name = nodes.Text(node.name);
        // `set n, n.v = ...`: the namespace is tested as the frame's own `n` before the statement (docs/tasks/0658)
        if (target.front().checksNamespaces)
        {
            if (!stored)
            {
                stored.emplace();
            }
            for (; next < m_stores.size(); ++next)
            {
                stored->emplace(m_stores[next].name, next);
                ++m_storesScanned;
            }
            if (const auto found = stored->find(name); found != stored->end())
            {
                m_stores[found->second].readByTuple = true;
                m_hasTupleReads = true;
            }
        }
        // `set ns.attr` reads `ns`, before the names the target stores after it, as Jinja2's idtracking visits them:
        // a read with no name expression, whose name m_targetReads keeps (ReadName)
        if (m_readsOpen != 0)
        {
            AddRead(node.hash);
        }
        if (frame != NoFrame)
        {
            m_targetReads.emplace_back(static_cast<std::uint32_t>(m_reads.size()), HashedName{ name, node.hash });
            m_reads.emplace_back(NodeRef<ValueRefExpression>(), frame);
        }
    }
}

HashedName NameResolver::TargetReadName(std::size_t idx) const
{
    const auto* const found = std::lower_bound(m_targetReads.begin(), m_targetReads.end(), idx, [](const std::pair<std::uint32_t, HashedName>& read, std::size_t at) { return read.first < at; });
    JINJA2CPP_ASSERT(found != m_targetReads.end() && found->first == idx);
    return found->second;
}

namespace
{
// Whether frame `inner` is `outer` or inside it, and whether the way out passes a block,
// which sees the frames around it through the context only
template<typename Frames>
std::pair<bool, bool> IsInside(const Frames& frames, std::uint32_t inner, std::uint32_t outer, std::uint32_t none)
{
    bool viaBlock = false;
    for (auto id = inner; id != none; id = frames[id].parent)
    {
        if (id == outer)
        {
            return { true, viaBlock };
        }
        viaBlock = viaBlock || frames[id].isBlock;
    }
    return { false, false };
}
} // namespace

void NameResolver::NoteBodyCall(NodeRef<CallExpression> call)
{
    const auto& frame = m_frames[m_current];
    // The frames Jinja2 gives a loop_frame or block_frame: a loop's body and a block's, not a macro's
    const bool inBody = frame.kind == Kind::For || (frame.kind == Kind::Unit && frame.isBlock && !frame.isMacro);
    if (m_noBodyCalls != 0 || !inBody)
    {
        return;
    }
    m_bodyCalls.push_back(BodyCall{ call, m_current, static_cast<std::uint32_t>(m_stores.size()) });
}

namespace
{
// The names met so far, found by a scan while few, as most bodies store a few, then by a set
class SeenNames
{
public:
    // Whether `name` is new, and then remembered
    bool Insert(std::string_view name)
    {
        bool known = false;
        if (m_list.size() < MaxScanned)
        {
            known = std::find(m_list.begin(), m_list.end(), name) != m_list.end();
        }
        else
        {
            if (m_set.empty())
            {
                m_set.insert(m_list.begin(), m_list.end());
            }
            known = !m_set.insert(name).second;
        }
        if (!known)
        {
            m_list.push_back(name);
        }
        return !known;
    }

private:
    static constexpr std::size_t MaxScanned = 16;
    SmallVector<std::string_view, 8> m_list;
    std::unordered_set<std::string_view> m_set;
};
} // namespace

void NameResolver::ResolveFrameBodySets(NodeArena& nodes, const BodyCall* first, const BodyCall* last)
{
    // One list for the frame, each call taking the prefix of the names stored before it: linear in the stores,
    // where a list per call is quadratic in a body of many `set`s
    SmallVector<SlotName, 8> names;
    SmallVector<std::size_t, 8> counts;
    SeenNames seen;
    auto idx = static_cast<std::size_t>(m_frames[first->frame].firstStore);
    for (const auto* call = first; call != last; ++call)
    {
        for (; idx < call->storesBefore; ++idx)
        {
            const auto& store = m_stores[idx];
            if (store.frame == first->frame && store.bySet && seen.Insert(store.name))
            {
                names.push_back({ store.setText, HashedName::Hash(store.name) });
            }
        }
        counts.push_back(names.size());
    }
    const auto all = nodes.MakeSpan(names);
    // The counts only grow: the last call has the longest prefix, and checks the items for all (CallExpression::VisitRefs)
    const auto* const longest = last - 1;
    for (const auto* call = first; call != last; ++call)
    {
        if (const auto count = counts[static_cast<std::size_t>(call - first)]; count != 0)
        {
            nodes.Get<CallExpression>(call->call).SetBodySets(NodeArena::Prefix(all, count), call == longest);
        }
    }
}

void NameResolver::ResolveBodySets(NodeArena& nodes)
{
    // The calls of a frame together, still in parse order: frames start and end around each other
    // (Already so without nested bodies; stable_sort allocates its buffer even then)
    const auto byFrame = [](const BodyCall& left, const BodyCall& right) { return left.frame < right.frame; };
    if (!std::is_sorted(m_bodyCalls.begin(), m_bodyCalls.end(), byFrame))
    {
        std::stable_sort(m_bodyCalls.begin(), m_bodyCalls.end(), byFrame);
    }
    const auto* const end = m_bodyCalls.data() + m_bodyCalls.size();
    for (const auto* first = m_bodyCalls.data(); first != end;)
    {
        const auto* last = first;
        while (last != end && last->frame == first->frame)
        {
            ++last;
        }
        ResolveFrameBodySets(nodes, first, last);
        first = last;
    }
}

SmallVector<NameResolver::EntryCandidate, 4> NameResolver::FindCandidates(FrameId frameId, const NodeArena& nodes) const
{
    // The names the frame stores, first store first: those it stores first outside a branch
    // are the candidates. A name the frame binds as it starts or stores first in a branch is
    // never one: Jinja2 resolves it outward
    SmallVector<EntryCandidate, 8> stores;
    bool hasCandidate = false;
    for (auto idx = static_cast<std::size_t>(m_frames[frameId].firstStore); idx < m_stores.size(); ++idx)
    {
        const auto& store = m_stores[idx];
        if (store.frame == frameId)
        {
            const bool isCandidate = store.kind == StoreKind::Store;
            stores.push_back(EntryCandidate{ HashedName::Hash(store.name), store.name, store.readsBefore, static_cast<std::uint32_t>(idx), !isCandidate, store.readByTuple });
            hasCandidate = hasCandidate || isCandidate;
        }
    }
    if (!hasCandidate)
    {
        return {};
    }
    std::sort(stores.begin(), stores.end(), [](const EntryCandidate& lhs, const EntryCandidate& rhs) { return std::tie(lhs.hash, lhs.order) < std::tie(rhs.hash, rhs.order); });
    SmallVector<EntryCandidate, 4> candidates;
    // The names of one hash met so far, each once: one, but for a collision (docs/tasks/0659)
    SmallVector<std::string_view, 2> met;
    // A frame of many binders looks them up by hash, not by a search for each name (docs/tasks/0676)
    const auto& frame = m_frames[frameId];
    std::size_t binderCount = 0;
    if (frame.kind == Kind::For)
    {
        binderCount = nodes[nodes.Get<ForStatement>(frame.node).GetTarget()].size() + 1;
    }
    else if (frame.isMacro)
    {
        binderCount = nodes[nodes.Get<MacroStatement>(frame.node).GetParams()].size() + 3;
    }
    constexpr std::size_t fewBinders = 8;
    std::unordered_set<std::string_view> binders;
    if (binderCount > fewBinders)
    {
        binders.reserve(binderCount);
        VisitBinders(frame, frameId, nodes, [&binders](FrameId /*frame*/, std::string_view name) { binders.insert(name); });
        m_entryWork += binderCount;
    }
    const auto bindsName = [&](std::string_view name) {
        if (binderCount > fewBinders)
        {
            ++m_entryWork;
            return binders.count(name) != 0;
        }
        m_entryWork += binderCount;
        return BindsName(frameId, name, nodes);
    };
    for (const auto* pos = stores.begin(); pos != stores.end(); ++pos)
    {
        if (pos != stores.begin() && std::prev(pos)->hash != pos->hash)
        {
            met.clear();
        }
        if (std::find(met.begin(), met.end(), pos->name) != met.end())
        {
            continue;
        }
        met.push_back(pos->name);
        if (!pos->isDropped && !bindsName(pos->name))
        {
            candidates.push_back(*pos);
        }
    }
    return candidates;
}

NodeRef<BindUndefinedStatement> NameResolver::MakeEntryBinding(FrameId frameId, NodeArena& nodes)
{
    const auto& frame = m_frames[frameId];
    // Frames are numbered as they start, so every frame after this one is inside it, and a
    // read inside comes at or after the first of them starts. A store with no read before it
    // from there on has nothing to bind; most frames have only such stores (docs/tasks/0205)
    const auto innerReads = std::size_t{ frameId } + 1 < m_frames.size() ? m_frames[std::size_t{ frameId } + 1].firstRead : static_cast<std::uint32_t>(m_reads.size());
    const auto mayBeReadInside = [frameId, innerReads](const Store& store) { return store.frame == frameId && store.kind == StoreKind::Store && (store.readsBefore > innerReads || store.readByTuple); };
    // A macro with a macro inside also copies the names it stores that a frame around holds (EntryName::isAlias)
    const bool hasAliases = frame.isMacro && m_lastMacro != frameId;
    const bool mayBindUndefined = std::any_of(m_stores.begin() + frame.firstStore, m_stores.end(), mayBeReadInside);
    if (!hasAliases && !mayBindUndefined)
    {
        return {};
    }
    auto candidates = mayBindUndefined ? FindCandidates(frameId, nodes) : SmallVector<EntryCandidate, 4>{};
    MarkCandidateReads(frameId, candidates, nodes);

    const auto before = m_entryNames.size();
    for (const auto& candidate : candidates)
    {
        if (!candidate.isDropped && candidate.isReadInside)
        {
            m_entryNames.push_back(EntryName{ frameId, candidate.hash, candidate.name, true });
        }
    }
    if (hasAliases)
    {
        AddAliases(frameId, before, nodes);
    }
    if (m_entryNames.size() == before)
    {
        return {};
    }
    const auto statement = nodes.Make<BindUndefinedStatement>();
    m_frames[frameId].entry = statement;
    return statement;
}

void NameResolver::AddAliases(FrameId frameId, std::size_t firstEntry, const NodeArena& nodes)
{
    // A name the body stores, outside a branch, before the first macro inside is no closure's to see before that
    std::size_t inside = std::size_t{ frameId } + 1;
    while (!m_frames[inside].isMacro)
    {
        ++inside;
    }
    const std::size_t firstInside = m_frames[inside].firstStore;
    std::unordered_map<std::string_view, std::size_t> entries;
    for (auto idx = firstEntry; idx < m_entryNames.size(); ++idx)
    {
        entries.emplace(m_entryNames[idx].name, idx);
    }
    // The macro's arguments are its own from the start
    std::unordered_set<std::string_view> done;
    VisitBinders(m_frames[frameId], frameId, nodes, [&done](FrameId /*frame*/, std::string_view name) { done.insert(name); });
    for (auto idx = static_cast<std::size_t>(m_frames[frameId].firstStore); idx < m_stores.size(); ++idx)
    {
        const auto& store = m_stores[idx];
        // `self` is the template's, which no frame around holds
        if (store.frame != frameId || store.kind == StoreKind::Hidden || store.name == "self")
        {
            continue;
        }
        if (store.kind == StoreKind::Store && idx < firstInside)
        {
            done.insert(store.name);
            continue;
        }
        if (!done.insert(store.name).second)
        {
            continue;
        }
        if (const auto entry = entries.find(store.name); entry != entries.end())
        {
            m_entryNames[entry->second].isAlias = true;
            continue;
        }
        m_entryNames.push_back(EntryName{ frameId, HashedName::Hash(store.name), store.name, false, true });
    }
}

// A candidate the frame reads before its store is resolved outward there (Jinja2 loads it
// first). One no frame inside reads before the store needs no binding: the body runs in
// order, so a frame that comes after the store, or a closure defined after it, runs after it.
// A read in a block inside does not count: the block reads the context, passing over the
// binding at render (RenderContext::PassOverEntryBindings), as does an include or import with
// context (docs/tasks/0201)
void NameResolver::MarkCandidateReads(FrameId frameId, Span<EntryCandidate> candidates, const NodeArena& nodes) const
{
    std::uint32_t lastStore = 0;
    for (const auto& candidate : candidates)
    {
        lastStore = std::max(lastStore, candidate.readsBefore);
    }
    const auto byHash = [](const EntryCandidate& candidate, std::size_t hash) { return candidate.hash < hash; };
    // A macro's defaults are read in its frame, before it starts (ReadFrame): `macro m(y=x)` reads the `x` outside first
    const auto firstRead = m_frames[m_frames[frameId].isMacro ? frameId - 1 : frameId].firstRead;
    // Each frame that ends scans the reads inside it, which nested frames that store a name read in the innermost
    // made quadratic (docs/tasks/0676): once the scans pass a few times the reads made, an index answers
    constexpr std::size_t scansPerRead = 4;
    constexpr std::size_t freeScans = 4096;
    if (m_readIndex || (lastStore > firstRead && m_entryWork + (lastStore - firstRead) > (scansPerRead * m_reads.size()) + freeScans))
    {
        MarkIndexedReads(frameId, candidates, nodes);
        return;
    }
    if (lastStore > firstRead)
    {
        m_entryWork += lastStore - firstRead;
    }
    for (auto idx = firstRead; idx < lastStore; ++idx)
    {
        const auto readFrame = ReadFrame(idx);
        const auto name = ReadName(idx, nodes);
        for (auto* pos = std::lower_bound(candidates.begin(), candidates.end(), name.hash, byHash); pos != candidates.end() && pos->hash == name.hash; ++pos)
        {
            auto& candidate = *pos;
            if (candidate.isDropped || idx >= candidate.readsBefore || candidate.name != name.name)
            {
                continue;
            }
            if (readFrame == frameId)
            {
                candidate.isDropped = true;
                continue;
            }
            const auto [isInside, viaBlock] = IsInside(m_frames, readFrame, frameId, NoFrame);
            candidate.isReadInside = candidate.isReadInside || (isInside && !viaBlock);
        }
    }
}

void NameResolver::UpdateReadIndex(ReadIndex& index, const NodeArena& nodes) const
{
    for (auto frame = index.blocks.size(); frame < m_frames.size(); ++frame)
    {
        const auto& info = m_frames[frame];
        auto block = info.parent == NoFrame ? NoFrame : index.blocks[info.parent];
        if (info.isBlock)
        {
            block = static_cast<FrameId>(frame);
        }
        index.blocks.push_back(block);
    }
    m_entryWork += m_reads.size() - index.indexed;
    // Every frame the reads made so far are in has started, the macro of a default's frame too (ReadFrame): a frame
    // ends after its defaults' macro starts
    for (; index.indexed < m_reads.size(); ++index.indexed)
    {
        const auto idx = static_cast<std::uint32_t>(index.indexed);
        const auto frame = ReadFrame(idx);
        const auto name = ReadName(idx, nodes).name;
        index.byBlock[FrameName{ index.blocks[frame], name }].push_back(idx);
        index.firstInFrame.try_emplace(FrameName{ frame, name }, idx);
    }
}

// MarkCandidateReads by the index: a read of the frame before the store drops the candidate; one inside, before it,
// with no block between, is a read inside. The reads from the frame's start on are its own or inside it, as frames
// start and end around each other
void NameResolver::MarkIndexedReads(FrameId frameId, Span<EntryCandidate> candidates, const NodeArena& nodes) const
{
    if (!m_readIndex)
    {
        m_readIndex = std::make_unique<ReadIndex>();
    }
    auto& index = *m_readIndex;
    UpdateReadIndex(index, nodes);
    const auto innerFirst = m_frames[frameId].firstRead;
    const auto block = index.blocks[frameId];
    for (auto& candidate : candidates)
    {
        if (candidate.isDropped)
        {
            continue;
        }
        ++m_entryWork;
        if (const auto own = index.firstInFrame.find(FrameName{ frameId, candidate.name }); own != index.firstInFrame.end() && own->second < candidate.readsBefore)
        {
            candidate.isDropped = true;
            continue;
        }
        if (const auto reads = index.byBlock.find(FrameName{ block, candidate.name }); reads != index.byBlock.end())
        {
            const auto inside = std::lower_bound(reads->second.begin(), reads->second.end(), innerFirst);
            candidate.isReadInside = candidate.isReadInside || (inside != reads->second.end() && *inside < candidate.readsBefore);
        }
    }
}

bool NameResolver::BindsName(FrameId frameId, std::string_view name, const NodeArena& nodes) const
{
    const auto& frame = m_frames[frameId];
    if (frame.kind == Kind::For)
    {
        const auto target = nodes[nodes.Get<ForStatement>(frame.node).GetTarget()];
        return name == "loop" || std::any_of(target.begin(), target.end(), [name, &nodes](const TargetNode& node) { return node.IsPlainName() && nodes.Text(node.name) == name; });
    }
    if (frame.isMacro)
    {
        const auto params = nodes[nodes.Get<MacroStatement>(frame.node).GetParams()];
        return name == "caller" || name == "varargs" || name == "kwargs" || std::any_of(params.begin(), params.end(), [name, &nodes](const MacroParam& param) { return nodes.Text(param.name) == name; });
    }
    return false;
}

// Whether a frame around `frameId`, up to a block, reads, stores or binds `entry`: Jinja2
// aliases the frame's name to that outer one, which a lookup finds anyway
bool NameResolver::IsBoundOutside(FrameId frameId, const EntryName& entry, const NodeArena& nodes) const
{
    // A block sees no frame around it
    if (m_frames[frameId].isBlock)
    {
        return false;
    }
    for (auto outer = m_frames[frameId].parent; outer != NoFrame; outer = m_frames[outer].parent)
    {
        const auto& frame = m_frames[outer];
        const auto isStore = [outer, &entry](const Store& store) { return store.frame == outer && store.kind != StoreKind::Hidden && store.name == entry.name; };
        if (std::any_of(m_stores.begin() + frame.firstStore, m_stores.end(), isStore) || BindsName(outer, entry.name, nodes))
        {
            return true;
        }
        // A macro's defaults are read before its frame starts (ReadFrame)
        const auto firstRead = frame.isMacro ? m_frames[outer - 1].firstRead : frame.firstRead;
        for (auto idx = static_cast<std::size_t>(firstRead); idx < m_reads.size(); ++idx)
        {
            if (ReadFrame(idx) != outer)
            {
                continue;
            }
            const auto name = ReadName(idx, nodes);
            if (name.hash == entry.hash && name.name == entry.name)
            {
                return true;
            }
        }
        // A block sees no frame around it
        if (frame.isBlock)
        {
            return false;
        }
    }
    return false;
}

void NameResolver::ResolveEntryBindings(NodeArena& nodes, bool isIndexed)
{
    std::vector<SlotName> names;
    std::vector<SlotName> aliases;
    for (auto first = m_entryNames.begin(); first != m_entryNames.end();)
    {
        const auto frameId = first->frame;
        const auto last = std::find_if(first, m_entryNames.end(), [frameId](const EntryName& entry) { return entry.frame != frameId; });
        names.clear();
        aliases.clear();
        for (auto entry = first; entry != last; ++entry)
        {
            const bool isOutside = isIndexed ? entry->isBoundOutside : IsBoundOutside(frameId, *entry, nodes);
            if (isOutside ? entry->isAlias : entry->isUndefined)
            {
                (isOutside ? aliases : names).push_back(SlotName{ nodes.MakeText(entry->name), entry->hash });
            }
        }
        auto& binding = nodes[m_frames[frameId].entry];
        binding.SetNames(nodes.MakeSpan(Span<const SlotName>(names.data(), names.size())));
        binding.SetAliases(nodes.MakeSpan(Span<const SlotName>(aliases.data(), aliases.size())));
        first = last;
    }
}

// A read looks for a store of its name in each frame around it, up to its slot: with many stores, in an index made
// once, so that a body of many `set`s and reads loads in linear time (docs/tasks/0592); a few are searched where they
// are, which allocates nothing. Returns `index`, filled, or null
const NameResolver::StoreIndex* NameResolver::IndexStores(std::optional<StoreIndex>& index) const
{
    constexpr std::size_t indexedStores = 64;
    if (m_stores.size() <= indexedStores || m_uses.empty())
    {
        return nullptr;
    }
    auto& stores = index.emplace();
    stores.reserve(m_stores.size());
    for (const auto& store : m_stores)
    {
        stores.emplace(store.frame, store.name);
    }
    return &stores;
}

// Only with a macro or a loop that binds slots: without one every name is a lookup, and no
// unit needs a frame
void NameResolver::ResolveSlots(NodeArena& nodes)
{
    // The units, numbered in parse order, with their arguments' slots, and the slot ranges of
    // their loops: a unit comes before the frames inside it
    std::uint16_t unitCount = 0;
    for (auto& frame : m_frames)
    {
        if (frame.kind == Kind::Unit)
        {
            frame.unitId = UnitId{ unitCount++ };
            if (frame.isMacro)
            {
                PlaceMacroArgs(nodes, frame);
            }
        }
        else if (frame.kind == Kind::For && !frame.isDynamicRegion)
        {
            PlaceLoop(nodes, frame);
        }
    }

    // Made only when it is used: a template of few stores pays for no empty set
    std::optional<StoreIndex> storeIndex;
    const StoreIndex* index = IndexStores(storeIndex);

    // The names each macro's body reads, itself and not from a frame inside it, from the
    // slots of its own arguments, which every call binds (MacroStatement::SetReadsSlotsOnly)
    for (const auto& [ref, frameId] : m_uses)
    {
        const auto [slot, unit] = Find(nodes, ref, frameId, index);
        if (!slot.IsDynamic())
        {
            nodes[ref].SetSlot(slot, unit);
            auto& frame = m_frames[frameId];
            if (frame.isMacro && unit == frame.unitId && slot.value < frame.binders.size())
            {
                ++frame.argReads;
            }
        }
    }
    for (const auto& frame : m_frames)
    {
        if (frame.isMacro)
        {
            nodes.Get<MacroStatement>(frame.node).SetReadsSlotsOnly(frame.argReads);
        }
    }

    for (const auto& frame : m_frames)
    {
        // A unit with no slots takes no frame: its default layout says so
        if (frame.kind == Kind::Unit && frame.frameSize != 0 && frame.node)
        {
            SetUnitLayout(nodes, frame.node, UnitLayout{ frame.unitId, static_cast<std::uint16_t>(frame.frameSize) });
        }
    }
}

void NameResolver::PlaceMacroArgs(NodeArena& nodes, Frame& frame)
{
    auto& macro = nodes.Get<MacroStatement>(frame.node);
    const auto names = macro.MakeBinderNames(nodes);
    // A frame indexes its slots with 16 bits; a macro past that keeps its arguments in scopes
    if (names.size() >= SlotIndex::Dynamic)
    {
        return;
    }
    frame.binders = nodes[macro.BindSlots(names)];
    frame.size = static_cast<std::uint32_t>(frame.binders.size());
    frame.frameSize = frame.size;
    frame.isSlotted = true;
}

// A loop's range starts where the range of the loop around it in the same unit ends, or
// after its macro's arguments, so sibling loops share slots
void NameResolver::PlaceLoop(NodeArena& nodes, Frame& frame)
{
    auto& loop = nodes.Get<ForStatement>(frame.node);
    frame.binders = nodes[loop.MakeBinderNames(nodes)];
    const auto targets = static_cast<std::uint32_t>(frame.binders.size() - 1);
    frame.size = 1 + targets + (loop.HasFilter() ? targets : 0);
    for (auto outer = frame.parent; outer != NoFrame; outer = m_frames[outer].parent)
    {
        if (m_frames[outer].isSlotted)
        {
            frame.offset = m_frames[outer].offset + m_frames[outer].size;
            break;
        }
        if (m_frames[outer].kind == Kind::Unit)
        {
            break;
        }
    }
    // A frame indexes its slots with 16 bits; a loop past that keeps its names in scopes
    if (frame.offset + frame.size >= SlotIndex::Dynamic)
    {
        return;
    }
    frame.isSlotted = true;
    auto& unit = m_frames[frame.unit];
    unit.frameSize = std::max(unit.frameSize, frame.offset + frame.size);
    loop.BindSlots(SlotIndex{ static_cast<std::uint16_t>(frame.offset) }, unit.unitId);
}

void NameResolver::SetUnitLayout(NodeArena& nodes, NodeRef<IRendererBase> owner, UnitLayout layout)
{
    if (const auto root = nodes.As<TemplateRenderer>(owner))
    {
        nodes[root].SetUnitLayout(layout);
    }
    else if (const auto macro = nodes.As<MacroStatement>(owner))
    {
        nodes[macro].SetUnitLayout(layout);
    }
    else if (const auto block = nodes.As<BlockStatement>(owner))
    {
        nodes[block].SetUnitLayout(layout);
    }
}

bool NameResolver::IsStoredIn(FrameId frame, std::string_view name, const StoreIndex* index) const
{
    const auto& stores = m_frames[frame];
    if (index)
    {
        ++m_storesScanned;
        return index->count({ frame, name }) != 0;
    }
    m_storesScanned += m_stores.size() - stores.firstStore;
    return std::any_of(m_stores.begin() + stores.firstStore, m_stores.end(), [frame, name](const Store& store) { return store.frame == frame && store.name == name; });
}

// The place of `name` among the binders of `frameId` from `first` on, binders.size() when none: by a search while
// few, by hash past that (docs/tasks/0676). Each read searched the arguments of a macro of 10000, or the targets of a
// loop, before
JINJA2CPP_HOT_INLINE std::size_t NameResolver::BinderPlace(const NodeArena& nodes, const HashedName& name, FrameId frameId, std::size_t first) const
{
    const auto binders = m_frames[frameId].binders;
    if (binders.size() > FewBinders)
    {
        return IndexedBinderPlace(nodes, name, frameId, first);
    }
    const auto* const pos = std::find_if(binders.begin() + first, binders.end(), [&name, &nodes](const SlotName& binder) { return binder.hash == name.hash && nodes.Text(binder.name) == name.name; });
    m_storesScanned += static_cast<std::size_t>(pos - binders.begin()) - first;
    return static_cast<std::size_t>(pos - binders.begin());
}

std::size_t NameResolver::IndexedBinderPlace(const NodeArena& nodes, const HashedName& name, FrameId frameId, std::size_t first) const
{
    const auto binders = m_frames[frameId].binders;
    if (!m_binderIndex)
    {
        m_binderIndex = std::make_unique<std::unordered_map<FrameName, std::size_t, FrameNameHash>>();
    }
    auto& index = *m_binderIndex;
    // The first binder goes in first: a frame without it is not indexed yet
    if (index.count(FrameName{ frameId, nodes.Text(binders[0].name) }) == 0)
    {
        m_storesScanned += binders.size();
        for (std::size_t idx = 0; idx != binders.size(); ++idx)
        {
            index.try_emplace(FrameName{ frameId, nodes.Text(binders[idx].name) }, idx);
        }
    }
    ++m_storesScanned;
    const auto found = index.find(FrameName{ frameId, name.name });
    if (found == index.end())
    {
        return binders.size();
    }
    if (found->second >= first)
    {
        return found->second;
    }
    // A loop target named `loop`, which its filter binds past the loop's own `loop`
    const auto* const pos = std::find_if(binders.begin() + first, binders.end(), [&name, &nodes](const SlotName& binder) { return binder.hash == name.hash && nodes.Text(binder.name) == name.name; });
    return static_cast<std::size_t>(pos - binders.begin());
}

// A macro's arguments are its frame's first slots; a name it does not bind is read from another unit, and one its
// body stores from the macro's scope
std::pair<SlotIndex, UnitId> NameResolver::FindInMacro(const NodeArena& nodes, const HashedName& name, FrameId frameId, const StoreIndex* stores) const
{
    const auto& frame = m_frames[frameId];
    const auto slot = BinderPlace(nodes, name, frameId, 0);
    if (slot == frame.binders.size() || IsStored(frameId, name.name, stores))
    {
        return { SlotIndex{}, UnitId{} };
    }
    return { SlotIndex{ static_cast<std::uint16_t>(slot) }, frame.unitId };
}

// The slot of `loop`'s frame its target `name` takes, past the loop's own for its filter's; NoSlot when it binds none
JINJA2CPP_HOT_INLINE std::size_t NameResolver::LoopSlotOf(const NodeArena& nodes, const HashedName& name, FrameId loopId, bool isFilter) const
{
    const auto& loop = m_frames[loopId];
    const auto place = BinderPlace(nodes, name, loopId, isFilter ? 1 : 0);
    if (place == loop.binders.size())
    {
        return NoSlot;
    }
    return loop.offset + (isFilter ? loop.binders.size() - 1 : 0) + place;
}

// From the frame the name is read in out to its unit: a store of the name on the way makes
// it a lookup, since the scope the store writes hides the slot; so does a frame where no
// slot can be bound. The first loop or macro that binds the name has its slot
std::pair<SlotIndex, UnitId> NameResolver::Find(const NodeArena& nodes, NodeRef<ValueRefExpression> ref, FrameId frameId, const StoreIndex* stores) const
{
    const auto name = nodes[ref].GetHashedName(nodes);
    const std::pair<SlotIndex, UnitId> dynamic{ SlotIndex{}, UnitId{} };
    for (auto id = frameId; id != NoFrame; id = m_frames[id].parent)
    {
        const auto& frame = m_frames[id];
        const bool isFilter = frame.kind == Kind::Filter;
        if (frame.kind == Kind::Unit && frame.isMacro)
        {
            return FindInMacro(nodes, name, id, stores);
        }
        if (frame.kind == Kind::Unit || frame.kind == Kind::Dynamic || frame.isDynamicRegion || IsStored(id, name.name, stores) || (isFilter && frame.loop == NoFrame))
        {
            return dynamic;
        }
        // The filter binds its loop's targets, at their slots past the loop's own, and sees
        // every other name by lookup only
        const auto& loop = isFilter ? m_frames[frame.loop] : frame;
        if (!isFilter && frame.kind != Kind::For)
        {
            continue;
        }
        if (const auto index = LoopSlotOf(nodes, name, isFilter ? frame.loop : id, isFilter); index != NoSlot)
        {
            if (!loop.isSlotted)
            {
                return dynamic;
            }
            return { SlotIndex{ static_cast<std::uint16_t>(index) }, m_frames[loop.unit].unitId };
        }
        if (isFilter)
        {
            return dynamic;
        }
    }
    return dynamic;
}

bool NameResolver::DeclaresAtEntry(FrameId frameId, std::string_view name, const DeclarationIndex& index, const NodeArena& nodes) const
{
    const auto& frame = m_frames[frameId];
    if (frame.kind == Kind::For)
    {
        return BindsName(frameId, name, nodes);
    }
    const bool isMacroSpecial = name == "caller" || name == "varargs" || name == "kwargs";
    if (frame.isMacro)
    {
        const auto params = nodes[nodes.Get<MacroStatement>(frame.node).GetParams()];
        // The special names only when a name expression of the body reads them, as Jinja2 declares them then
        return isMacroSpecial ? index.specialReads.count({ frameId, name }) != 0 || std::any_of(params.begin(), params.end(), [name, &nodes](const MacroParam& param) { return nodes.Text(param.name) == name; })
                              : BindsName(frameId, name, nodes);
    }
    // A loop's filter binds the loop's targets, not `loop`
    if (frame.kind == Kind::Filter)
    {
        return frame.loop != NoFrame && name != "loop" && BindsName(frame.loop, name, nodes);
    }
    // A macro's defaults are evaluated in its frame, next after theirs (ParseMacroParams),
    // where its arguments are bound, and `caller`, `varargs` and `kwargs` only when its body
    // reads them, as Jinja2 declares them for the macro then
    const auto next = std::size_t{ frameId } + 1;
    if (frame.kind != Kind::Dynamic || next == m_frames.size() || !m_frames[next].isMacro || m_frames[next].parent != frame.parent)
    {
        return false;
    }
    const auto macro = static_cast<FrameId>(next);
    if (isMacroSpecial)
    {
        return index.specialReads.count({ macro, name }) != 0;
    }
    return BindsName(macro, name, nodes);
}

bool NameResolver::IsDeclared(FrameId frameId, std::string_view name, std::size_t storeEnd, const DeclarationIndex& index, const NodeArena& nodes) const
{
    for (auto id = frameId;;)
    {
        const auto& frame = m_frames[id];
        // The frame's first store of the name: before the read in the read's own frame,
        // anywhere in a frame around it
        if (frame.hasStores)
        {
            const auto first = index.firstStores.find({ id, name });
            if (first != index.firstStores.end() && (id != frameId || first->second < storeEnd))
            {
                return true;
            }
        }
        if (DeclaresAtEntry(id, name, index, nodes))
        {
            return true;
        }
        // A block sees the names around it through the context only
        // The template's body and every block have `self`, and a block `super`, when a name expression in them reads it
        if (frame.isBlock)
        {
            return (name == "super" || name == "self") && index.specialReads.count({ id, name }) != 0;
        }
        if (frame.parent == NoFrame)
        {
            return name == "self" && index.specialReads.count({ id, name }) != 0;
        }
        id = frame.parent;
    }
}

std::size_t NameResolver::FrameNameHash::operator()(const FrameName& key) const noexcept
{
    return std::hash<std::string_view>()(key.second) ^ (std::size_t{ key.first } * 0x9E3779B97F4A7C15ULL);
}

NameResolver::DeclarationIndex NameResolver::MakeDeclarationIndex(const NodeArena& nodes) const
{
    DeclarationIndex index;
    for (std::size_t idx = 0; idx < m_stores.size(); ++idx)
    {
        const auto& store = m_stores[idx];
        if (store.kind != StoreKind::Hidden)
        {
            index.firstStores.emplace(FrameName{ store.frame, store.name }, idx);
        }
    }
    // The frames that read `caller`, `varargs`, `kwargs`, `self` or `super`, themselves or in a frame inside
    // them; Jinja2 looks into the macros, loops and call blocks inside a body, not its blocks. The namespace of a
    // `set caller.x` target is no such read (docs/tasks/0659)
    const auto addRead = [this, &index](FrameId frame, std::string_view name) {
        for (auto id = frame; id != NoFrame; id = m_frames[id].parent)
        {
            if (!index.specialReads.insert({ id, name }).second || m_frames[id].isBlock)
            {
                break;
            }
        }
    };
    for (const auto frame : m_selfReads)
    {
        addRead(frame, "self");
    }
    for (std::size_t idx = 0; idx < m_reads.size(); ++idx)
    {
        if (!m_reads[idx].first)
        {
            continue;
        }
        const auto name = ReadName(idx, nodes).name;
        if (name == "caller" || name == "varargs" || name == "kwargs" || name == "super")
        {
            addRead(m_reads[idx].second, name);
        }
    }
    return index;
}

std::vector<std::string_view> NameResolver::UndeclaredNames(const NodeArena& nodes) const
{
    std::vector<std::string_view> names;
    const auto index = MakeDeclarationIndex(nodes);
    // The stores before a read are those made before it: m_stores is in parse order
    const auto* storeEnd = m_stores.begin();
    for (std::size_t idx = 0; idx < m_reads.size(); ++idx)
    {
        storeEnd = std::find_if(storeEnd, m_stores.end(), [idx](const Store& store) { return store.readsBefore > idx; });
        const auto frame = m_reads[idx].second;
        const auto name = ReadName(idx, nodes).name;
        if (!IsDeclared(frame, name, static_cast<std::size_t>(storeEnd - m_stores.begin()), index, nodes))
        {
            names.push_back(name);
        }
    }
    // Jinja2 resolves a name stored in some branches only from the context when no frame
    // around declares it (Symbols.branch_update), and counts `if` without `else` as such
    for (std::size_t idx = 0; idx < m_stores.size(); ++idx)
    {
        const auto& store = m_stores[idx];
        if (store.kind == StoreKind::Branch && !IsDeclared(store.frame, store.name, idx, index, nodes))
        {
            names.push_back(store.name);
        }
    }
    return names;
}

void NameResolver::RecordRead(std::size_t hash)
{
    m_readHashes.push_back(hash);
}

void NameResolver::AddReadOfName(std::string_view name)
{
    RecordRead(HashedName::Hash(name));
}

void NameResolver::AddReadOf(const NodeArena& nodes, NodeRef<ValueRefExpression> ref)
{
    RecordRead(nodes[ref].GetNameHash());
}

// Here rather than in expression_parser.cpp: there it made GCC stop inlining the name hash
// into ExpressionParser::ParseValueExpression (bench/count.py, Load rows)
void ExpressionParser::NoteNamedCallables(const std::string& name, const CallArgsInfo& params)
{
    if (name == "applymacro")
    {
        m_names.AddReadOfAll();
        return;
    }
    if (name != "map" && name != "select" && name != "reject" && name != "selectattr" && name != "rejectattr")
    {
        return;
    }
    if (params.dynArgs || params.dynKwargs)
    {
        m_names.AddReadOfAll();
        return;
    }
    for (const auto& arg : params.posParams)
    {
        const auto* constant = m_nodes[arg].GetConstant(m_nodes);
        if (!constant)
        {
            // Named when the filter runs
            m_names.AddReadOfAll();
            return;
        }
        const auto text = AsStringView<char>(*constant);
        if (!text)
        {
            if (AsStringView<wchar_t>(*constant))
            {
                m_names.AddReadOfAll();
                return;
            }
            continue;
        }
        if (*text == "applymacro")
        {
            m_names.AddReadOfAll();
            return;
        }
        m_names.AddReadOfName(*text);
    }
}
} // namespace v2
} // namespace jinja2
