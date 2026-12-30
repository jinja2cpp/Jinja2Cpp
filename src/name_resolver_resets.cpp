// The names a frame's closures read as undefined once it ends (docs/tasks/0526, 0655): kept apart from
// name_resolver.cpp, where this code made the compiler outline NodeArena::Locate on the load path
#include "name_resolver.h"
#include "internal_value.h"
#include "node_arena.h"
#include "slot_frame.h"
#include "small_vector.h"
#include "span.h"
#include "statements.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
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
ArenaSpan<SlotName> NameResolver::NamesResetAtEnd(FrameId frameId, NodeArena& nodes, bool withReads)
{
    const auto& frame = m_frames[frameId];
    // Frames are numbered as they start: the ones after this one are inside it
    const auto readsOwn = [this, frameId, &frame] { return std::any_of(m_reads.begin() + frame.firstRead, m_reads.end(), [frameId](const auto& read) { return read.second == frameId; }); };
    if (m_lastMacro == NoFrame || m_lastMacro <= frameId || (!frame.hasStores && !(withReads && readsOwn())))
    {
        return {};
    }
    // Sorted and unique, so that a body of many stores loads in linear time
    SmallVector<std::pair<std::size_t, std::string_view>, 8> stored;
    for (auto idx = static_cast<std::size_t>(frame.firstStore); idx < m_stores.size(); ++idx)
    {
        const auto& store = m_stores[idx];
        if (store.frame == frameId && store.kind != StoreKind::Hidden)
        {
            stored.emplace_back(HashedName::Hash(store.name), store.name);
        }
    }
    std::sort(stored.begin(), stored.end());
    stored.erase(std::unique(stored.begin(), stored.end()), stored.end());
    // The names the body itself reads, not in a frame inside it, and does not store or bind: `self` is the
    // template's, and `super()` calls the block's parent, which no frame resolves
    SmallVector<std::pair<std::size_t, std::string_view>, 8> read;
    if (withReads)
    {
        for (auto idx = static_cast<std::size_t>(frame.firstRead); idx < m_reads.size(); ++idx)
        {
            if (m_reads[idx].second != frameId)
            {
                continue;
            }
            const auto name = ReadName(idx, nodes);
            if (name.name != "self" && name.name != "super")
            {
                read.emplace_back(name.hash, name.name);
            }
        }
        std::sort(read.begin(), read.end());
        read.erase(std::unique(read.begin(), read.end()), read.end());
        // The ones the frame binds ResolveOuterNames blanks, by an index rather than a scan of its targets for each
        read.erase(std::remove_if(read.begin(), read.end(), [&stored](const std::pair<std::size_t, std::string_view>& name) { return std::binary_search(stored.begin(), stored.end(), name); }), read.end());
    }
    SmallVector<SlotName, 8> names;
    names.reserve(stored.size() + read.size() + 1);
    for (const auto& [hash, name] : stored)
    {
        names.push_back({ nodes.MakeText(name), hash });
    }
    if (!read.empty())
    {
        names.push_back({ nodes.MakeText(SlotName::ReadsMarkerName), SlotName::ReadsMarker });
    }
    for (const auto& [hash, name] : read)
    {
        names.push_back({ nodes.MakeText(name), hash });
    }
    const auto span = nodes.MakeSpan(names);
    if (!read.empty())
    {
        m_pendingResets.push_back(PendingResets{ span, static_cast<std::uint32_t>(stored.size() + 1), frameId });
    }
    return span;
}

ArenaSpan<SlotName> NameResolver::NamesRead(FrameId frameId, NodeArena& nodes) const
{
    SmallVector<SlotName, 8> names;
    for (auto idx = static_cast<std::size_t>(m_frames[frameId].firstRead); idx < m_reads.size(); ++idx)
    {
        if (m_reads[idx].second == frameId)
        {
            const auto name = ReadName(idx, nodes);
            names.push_back({ nodes.MakeText(name.name), name.hash });
        }
    }
    return nodes.MakeSpan(names);
}

std::vector<NameResolver::Home> NameResolver::HomesInMacros(FrameId root) const
{
    // A frame comes after the ones around it
    std::vector<Home> homes(m_frames.size());
    bool hasMacros = false;
    for (FrameId idx = 0; idx < m_frames.size(); ++idx)
    {
        const auto& frame = m_frames[idx];
        if (frame.isBlock || idx == root)
        {
            homes[idx].frame = idx;
        }
        else if (frame.parent != NoFrame)
        {
            homes[idx] = homes[frame.parent];
            homes[idx].inMacro = homes[idx].frame != NoFrame && (homes[idx].inMacro || frame.isMacro);
            hasMacros = hasMacros || homes[idx].inMacro;
        }
    }
    return hasMacros ? homes : std::vector<Home>();
}

std::unordered_set<NameResolver::FrameName, NameResolver::FrameNameHash> NameResolver::NamesInMacros(const std::vector<Home>& homes, const NodeArena& nodes) const
{
    std::unordered_set<FrameName, FrameNameHash> inMacros;
    for (std::size_t idx = 0; idx != m_reads.size(); ++idx)
    {
        if (const auto& home = homes[ReadFrame(idx)]; home.inMacro)
        {
            inMacros.insert({ home.frame, ReadName(idx, nodes).name });
        }
    }
    // A name a macro stores it may pass to an include or import first (AddAliases)
    if (!m_namePasses.empty())
    {
        for (const auto& store : m_stores)
        {
            // So may a macro one that the body around it stores in a branch (docs/tasks/0729)
            const auto& home = homes[store.frame];
            if (home.inMacro ? store.kind != StoreKind::Hidden : (home.frame == store.frame && store.kind == StoreKind::Branch))
            {
                inMacros.insert({ home.frame, store.name });
            }
        }
    }
    return inMacros;
}

ArenaSpan<SlotName> NameResolver::MakeAliases(FrameId root, NodeArena& nodes) const
{
    const auto homes = HomesInMacros(root);
    if (homes.empty())
    {
        return {};
    }
    auto inMacros = NamesInMacros(homes, nodes);
    if (inMacros.empty())
    {
        return {};
    }
    struct Alias
    {
        FrameId frame;
        // The body stores the name too, in a branch
        bool isStored;
        SlotName name;
    };
    std::vector<Alias> found;
    const auto add = [&inMacros, &found, &nodes](FrameId frame, std::string_view name, bool isStored) {
        // Each name once. A block's `super` is its own
        if (name != "loop" && name != "super" && inMacros.erase({ frame, name }) != 0)
        {
            found.push_back({ frame, isStored, SlotName{ nodes.MakeText(name), HashedName::Hash(name) } });
        }
    };
    for (const auto& store : m_stores)
    {
        if (homes[store.frame].frame == store.frame && store.kind == StoreKind::Branch)
        {
            add(store.frame, store.name, true);
        }
    }
    for (std::size_t idx = 0; idx != m_reads.size(); ++idx)
    {
        if (const auto frame = ReadFrame(idx); homes[frame].frame == frame)
        {
            add(frame, ReadName(idx, nodes).name, false);
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const Alias& lhs, const Alias& rhs) { return std::tie(lhs.frame, lhs.isStored) < std::tie(rhs.frame, rhs.isStored); });
    ArenaSpan<SlotName> ofRoot;
    SmallVector<SlotName, 8> names;
    for (auto first = found.begin(); first != found.end();)
    {
        const auto frame = first->frame;
        names.clear();
        for (bool isStored = false; first != found.end() && first->frame == frame; ++first)
        {
            if (first->isStored && !isStored)
            {
                isStored = true;
                names.push_back({ nodes.MakeText(SlotName::StoresMarkerName), SlotName::StoresMarker });
            }
            names.push_back(first->name);
        }
        const auto span = nodes.MakeSpan(names);
        if (frame == root)
        {
            ofRoot = span;
        }
        else
        {
            nodes.Get<BlockStatement>(m_frames[frame].node).SetAliases(span);
        }
    }
    return ofRoot;
}

void NameResolver::MoveResets(ArenaSpan<SlotName> from, ArenaSpan<SlotName> to, std::size_t shift)
{
    // NamesResetAtEnd made `from` last
    if (from.empty() || m_pendingResets.empty())
    {
        return;
    }
    auto& pending = m_pendingResets.back();
    if (NodeArena::OffsetOf(pending.names) == NodeArena::OffsetOf(from) && pending.names.size() == from.size())
    {
        pending.names = to;
        pending.firstRead += static_cast<std::uint32_t>(shift);
    }
}

namespace
{
// Whether a frame around another, up to a block, holds a name: one walk of the frames in the order they start, which
// keeps for each name the frames holding it on the way from the frame walked to the root. Linear in the frames, their
// names and the questions, where a walk outwards for each name costs the depth of its frame (docs/tasks/0668)
class OuterNames
{
public:
    using NameId = std::uint32_t;
    using FrameId = NameResolver::FrameId;
    static constexpr NameId NoName = ~NameId{ 0 };

    // Every Hold comes first, then the frames are entered in order
    void Hold(FrameId frame, std::string_view name, bool isBinder) { m_held.push_back(Held{ frame, m_ids.emplace(name, static_cast<NameId>(m_ids.size())).first->second, isBinder }); }
    void Start(std::size_t frames)
    {
        std::stable_sort(m_held.begin(), m_held.end(), [](const Held& lhs, const Held& rhs) { return lhs.frame < rhs.frame; });
        m_holders.resize(m_ids.size());
        m_binders.assign(m_ids.size(), NameResolver::NoFrame);
        m_blocks.reserve(frames);
    }
    // Frame `frame`, the next one, starts: the ones ended before it leave the way
    void Enter(FrameId frame, FrameId parent, bool isBlock)
    {
        if (m_current.frame != NameResolver::NoFrame)
        {
            Push(m_current);
        }
        while (!m_way.empty() && m_way.back().frame != parent)
        {
            Pop();
        }
        m_blocks.push_back(isBlock || parent == NameResolver::NoFrame ? frame : m_blocks[parent]);
        const auto first = m_next;
        for (; m_next != m_held.size() && m_held[m_next].frame == frame; ++m_next)
        {
            if (m_held[m_next].isBinder)
            {
                m_binders[m_held[m_next].name] = frame;
            }
        }
        m_current = Step{ frame, first, m_next };
    }
    [[nodiscard]] NameId Find(std::string_view name) const
    {
        const auto found = m_ids.find(name);
        return found != m_ids.end() ? found->second : NoName;
    }
    // Whether the frame entered last binds `name` as it starts (a loop's target, a macro's argument)
    [[nodiscard]] bool IsBinder(NameId name) const { return name != NoName && m_binders[name] == m_current.frame; }
    // Whether a frame around the one entered last, up to a block, holds `name`; a block sees no frame around it
    [[nodiscard]] bool IsHeldOutside(NameId name) const { return name != NoName && !m_holders[name].empty() && m_holders[name].back() >= m_blocks[m_current.frame]; }

private:
    struct Held
    {
        FrameId frame = NameResolver::NoFrame;
        NameId name = NoName;
        bool isBinder = false;
    };
    // A frame and its names in m_held
    struct Step
    {
        FrameId frame = NameResolver::NoFrame;
        std::size_t first = 0;
        std::size_t last = 0;
    };

    void Push(const Step& step)
    {
        for (auto idx = step.first; idx != step.last; ++idx)
        {
            auto& holders = m_holders[m_held[idx].name];
            if (holders.empty() || holders.back() != step.frame)
            {
                holders.push_back(step.frame);
            }
        }
        m_way.push_back(step);
    }
    void Pop()
    {
        const auto step = m_way.back();
        m_way.pop_back();
        for (auto idx = step.first; idx != step.last; ++idx)
        {
            auto& holders = m_holders[m_held[idx].name];
            if (!holders.empty() && holders.back() == step.frame)
            {
                holders.pop_back();
            }
        }
    }

    std::unordered_map<std::string_view, NameId> m_ids;
    std::vector<Held> m_held;
    // By name: the frames on the way that hold it, the innermost last, and the last frame that binds it as it starts
    std::vector<SmallVector<FrameId, 2>> m_holders;
    std::vector<FrameId> m_binders;
    // By frame: the innermost block it is in, itself included, else the outermost frame
    std::vector<FrameId> m_blocks;
    std::vector<Step> m_way;
    Step m_current;
    std::size_t m_next = 0;
};

// Blanks the reads of a frame's resets that the frame binds or a frame around it holds
void BlankHeldNames(Span<SlotName> reads, const OuterNames& outer, const NodeArena& nodes)
{
    for (auto& read : reads)
    {
        const auto name = outer.Find(nodes.Text(read.name));
        if (outer.IsBinder(name) || outer.IsHeldOutside(name))
        {
            read = SlotName{ ArenaText(), read.hash };
        }
    }
}
} // namespace

void NameResolver::ResolveOutward(NodeArena& nodes)
{
    // Few names are looked for in the frames around one by one, which allocates nothing; the root has none around it
    // Many reads and stores are searched for each name
    constexpr std::size_t indexedNames = 16;
    constexpr std::size_t searchedNames = 16384;
    const bool isMany = m_entryNames.size() > indexedNames || m_entryNames.size() * (m_reads.size() + m_stores.size()) > searchedNames;
    const bool indexEntries = isMany && std::any_of(m_entryNames.begin(), m_entryNames.end(), [this](const EntryName& entry) { return m_frames[entry.frame].parent != NoFrame; });
    if (indexEntries || !m_pendingResets.empty())
    {
        ResolveOuterNames(nodes, indexEntries);
    }
    if (!m_entryNames.empty())
    {
        ResolveEntryBindings(nodes, indexEntries);
    }
}

void NameResolver::VisitBinders(const Frame& frame, FrameId frameId, const NodeArena& nodes, FunctionRef<void(FrameId, std::string_view)> visit)
{
    if (frame.kind == Kind::For)
    {
        visit(frameId, "loop");
        for (const auto& node : nodes[nodes.Get<ForStatement>(frame.node).GetTarget()])
        {
            if (node.IsPlainName())
            {
                visit(frameId, nodes.Text(node.name));
            }
        }
    }
    else if (frame.isMacro)
    {
        for (const std::string_view special : { "caller", "varargs", "kwargs" })
        {
            visit(frameId, special);
        }
        for (const auto& param : nodes[nodes.Get<MacroStatement>(frame.node).GetParams()])
        {
            visit(frameId, nodes.Text(param.name));
        }
    }
}

void NameResolver::ResolveOuterNames(NodeArena& nodes, bool withEntries)
{
    OuterNames outer;
    // An imported name besides its alias Jinja2 does not store (StoreKind::Hidden)
    for (const auto& store : m_stores)
    {
        if (store.kind != StoreKind::Hidden)
        {
            outer.Hold(store.frame, store.name, false);
        }
    }
    for (std::size_t idx = 0; idx < m_reads.size(); ++idx)
    {
        outer.Hold(ReadFrame(idx), ReadName(idx, nodes).name, false);
    }
    const auto holdBinder = [&outer](FrameId frame, std::string_view name) { outer.Hold(frame, name, true); };
    for (FrameId frameId = 0; frameId < m_frames.size(); ++frameId)
    {
        VisitBinders(m_frames[frameId], frameId, nodes, holdBinder);
    }
    // Made as the frames end: in the order they start
    std::stable_sort(m_pendingResets.begin(), m_pendingResets.end(), [](const PendingResets& lhs, const PendingResets& rhs) { return lhs.frame < rhs.frame; });
    if (withEntries)
    {
        std::stable_sort(m_entryNames.begin(), m_entryNames.end(), [](const EntryName& lhs, const EntryName& rhs) { return lhs.frame < rhs.frame; });
    }
    auto pending = m_pendingResets.begin();
    auto entry = m_entryNames.begin();
    outer.Start(m_frames.size());
    for (FrameId frameId = 0; frameId < m_frames.size(); ++frameId)
    {
        outer.Enter(frameId, m_frames[frameId].parent, m_frames[frameId].isBlock);
        for (; pending != m_pendingResets.end() && pending->frame == frameId; ++pending)
        {
            BlankHeldNames(nodes.Edit(pending->names).subspan(pending->firstRead), outer, nodes);
        }
        for (; withEntries && entry != m_entryNames.end() && entry->frame == frameId; ++entry)
        {
            entry->isBoundOutside = outer.IsHeldOutside(outer.Find(entry->name));
        }
    }
}
} // namespace v2
} // namespace jinja2
