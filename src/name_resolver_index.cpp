// The indexes that keep the load of big templates linear (docs/tasks/0676): kept apart from name_resolver.cpp, where
// this code made the compiler outline NodeArena::Locate and the binder search on the load path (bench/count.py)
#include "name_resolver.h"
#include "expression_evaluator.h"
#include "node_arena.h"
#include "slot_frame.h"
#include "span.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace jinja2
{
inline namespace v2
{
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
    if (!m_largeIndexes)
    {
        m_largeIndexes = std::make_unique<LargeIndexes>();
    }
    m_largeIndexes->hasReads = true;
    auto& index = m_largeIndexes->reads;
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

// The place of `name` among the binders of `frameId` from `first` on, binders.size() when none, for a loop or macro of
// more than FewBinders (LoopSlotOf, FindInMacro): a search for each read of an argument of a macro of 10000, or of a
// target of a loop, made its load quadratic (docs/tasks/0676)
void NameResolver::IndexBinders(const NodeArena& nodes, FrameId frameId)
{
    const auto binders = m_frames[frameId].binders;
    if (!m_largeIndexes)
    {
        m_largeIndexes = std::make_unique<LargeIndexes>();
    }
    m_hasBinderIndex = true;
    m_storesScanned += binders.size();
    for (std::size_t idx = 0; idx != binders.size(); ++idx)
    {
        m_largeIndexes->binders.try_emplace(FrameName{ frameId, nodes.Text(binders[idx].name) }, idx);
    }
}

JINJA2CPP_NOINLINE std::size_t NameResolver::IndexedBinderPlace(const NodeArena& nodes, const HashedName& name, FrameId frameId, std::size_t first) const
{
    const auto binders = m_frames[frameId].binders;
    const auto& index = m_largeIndexes->binders;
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
    // `loop`, which a loop's filter does not bind: only a target of the name, if there is one
    const auto* const pos = std::find_if(binders.begin() + first, binders.end(), [&name, &nodes](const SlotName& binder) { return binder.hash == name.hash && nodes.Text(binder.name) == name.name; });
    return static_cast<std::size_t>(pos - binders.begin());
}

} // namespace v2
} // namespace jinja2
