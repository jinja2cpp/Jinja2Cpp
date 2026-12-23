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
#include <unordered_map>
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
        // The ones the frame binds ResolveResets blanks, by an index rather than a scan of its targets for each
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
        m_pendingResets.push_back(PendingResets{ span, static_cast<std::uint32_t>(stored.size() + 1), frameId, static_cast<FrameId>(m_frames.size()) });
    }
    return span;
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

void NameResolver::MakeFrameNameIndex(const NodeArena& nodes, FrameNameIndex& index, FrameNameIndex& binders) const
{
    // An imported name besides its alias Jinja2 does not store (StoreKind::Hidden)
    for (const auto& store : m_stores)
    {
        if (store.kind != StoreKind::Hidden)
        {
            index.emplace(store.frame, store.name);
        }
    }
    for (std::size_t idx = 0; idx < m_reads.size(); ++idx)
    {
        // A macro's defaults are read in its frame, next after theirs (ParseMacroParams)
        auto frame = m_reads[idx].second;
        const auto next = std::size_t{ frame } + 1;
        if (m_frames[frame].kind == Kind::Dynamic && next < m_frames.size() && m_frames[next].isMacro && m_frames[next].parent == m_frames[frame].parent)
        {
            frame = static_cast<FrameId>(next);
        }
        index.emplace(frame, ReadName(idx, nodes).name);
    }
    for (FrameId frameId = 0; frameId < m_frames.size(); ++frameId)
    {
        const auto& frame = m_frames[frameId];
        if (frame.kind == Kind::For)
        {
            binders.emplace(frameId, "loop");
            for (const auto& node : nodes[nodes.Get<ForStatement>(frame.node).GetTarget()])
            {
                if (node.IsPlainName())
                {
                    binders.emplace(frameId, nodes.Text(node.name));
                }
            }
        }
        else if (frame.isMacro)
        {
            for (const std::string_view special : { "caller", "varargs", "kwargs" })
            {
                binders.emplace(frameId, special);
            }
            for (const auto& param : nodes[nodes.Get<MacroStatement>(frame.node).GetParams()])
            {
                binders.emplace(frameId, nodes.Text(param.name));
            }
        }
    }
    index.insert(binders.begin(), binders.end());
}

bool NameResolver::IsBoundOutsideIndexed(FrameId frameId, std::string_view name, const FrameNameIndex& index) const
{
    // A block sees no frame around it
    if (m_frames[frameId].isBlock)
    {
        return false;
    }
    for (auto outer = m_frames[frameId].parent; outer != NoFrame; outer = m_frames[outer].parent)
    {
        if (index.count(FrameName{ outer, name }) != 0)
        {
            return true;
        }
        if (m_frames[outer].isBlock)
        {
            return false;
        }
    }
    return false;
}

void NameResolver::ResolveResets(NodeArena& nodes)
{
    FrameNameIndex index;
    FrameNameIndex binders;
    MakeFrameNameIndex(nodes, index, binders);
    // The macro and call block frames storing each name, in order: a closure in one inside the frame reads its copy
    // in Jinja2, which the reset does not reach. Kept for any closure of the frame then (docs/tasks/0663)
    std::unordered_map<std::string_view, std::vector<FrameId>> storeFrames;
    for (const auto& store : m_stores)
    {
        if (store.kind != StoreKind::Hidden && m_frames[store.frame].isMacro)
        {
            storeFrames[store.name].push_back(store.frame);
        }
    }
    for (auto& [name, frames] : storeFrames)
    {
        std::sort(frames.begin(), frames.end());
    }
    const auto storedInside = [&storeFrames](const PendingResets& pending, std::string_view name) {
        const auto found = storeFrames.find(name);
        if (found == storeFrames.end())
        {
            return false;
        }
        const auto inner = std::upper_bound(found->second.begin(), found->second.end(), pending.frame);
        return inner != found->second.end() && *inner < pending.end;
    };
    for (const auto& pending : m_pendingResets)
    {
        auto names = nodes.Edit(pending.names);
        for (auto idx = static_cast<std::size_t>(pending.firstRead); idx < names.size(); ++idx)
        {
            const auto name = nodes.Text(names[idx].name);
            // The frame binds the name, or a frame around it holds it
            if (binders.count(FrameName{ pending.frame, name }) != 0 || storedInside(pending, name) || IsBoundOutsideIndexed(pending.frame, name, index))
            {
                names[idx] = SlotName{ ArenaText(), names[idx].hash };
            }
        }
    }
}
} // namespace v2
} // namespace jinja2
