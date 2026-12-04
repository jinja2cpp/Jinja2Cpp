#ifndef JINJA2CPP_SRC_RENDER_WORKSPACE_H
#define JINJA2CPP_SRC_RENDER_WORKSPACE_H

#include "hash_map.h"
#include "internal_value.h"
#include "intrusive_ptr.h"
#include "params_table.h"
#include "slot_frame.h"
#include "span.h"

#include <jinja2cpp/value.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
class CycleCollector;

// The globals of an environment converted for the renders of one thread (docs/tasks/0139)
struct GlobalsSnapshot
{
    uint64_t generation = 0;
    // The converted values refer to it, and their lists and maps share it (LendGlobal)
    std::shared_ptr<const ValuesMap> source;
    InternalValueMap values;
};

namespace detail
{
struct LoopFrame;
struct RenderThreadState;
// A frame is a refcounted ValueObject, as the `loop` value it backs shares it (statements.cpp)
void intrusive_ptr_add_ref(const LoopFrame* frame) noexcept; // NOLINT(readability-identifier-naming): IntrusivePtr's hook
void intrusive_ptr_release(const LoopFrame* frame) noexcept; // NOLINT(readability-identifier-naming): IntrusivePtr's hook
} // namespace detail

// What the renders on one thread reuse from one render to the next (docs/design/
// perf-design-overview.md): the slot frames of unit calls, the frames of finished loops
// (docs/tasks/0133), the environment's converted globals (docs/tasks/0139) and the emptied
// tables of the params and top scope of a render (docs/tasks/0160).
// Frames are taken and given back in stack order, so a render started inside another one
// on the same thread (a user callable rendering a template) stacks its frames on top.
class RenderWorkspace
{
public:
    // The workspace of this thread. Only the library's own code uses it: a program linked to
    // the shared library would see a workspace of its own
    static RenderWorkspace& ForThisThread()
    {
        thread_local RenderWorkspace workspace;
        return workspace;
    }

    RenderWorkspace();
    RenderWorkspace(const RenderWorkspace&) = delete;
    RenderWorkspace(RenderWorkspace&&) = delete;
    RenderWorkspace& operator=(const RenderWorkspace&) = delete;
    RenderWorkspace& operator=(RenderWorkspace&&) = delete;
    ~RenderWorkspace();

    // A frame of `layout.size` unbound slots. Its slots stay where they are until it is given
    // back, whatever is taken after it. Inline while the current chunk has room: a macro
    // call takes and gives back a frame each time (docs/tasks/0147)
    SlotFrame Take(UnitLayout layout)
    {
        if (m_current < m_chunks.size() && m_chunks[m_current].size - m_chunks[m_current].used >= layout.size)
        {
            return TakeFromCurrent(layout);
        }
        return TakeFromNextChunk(layout);
    }
    // Gives back the frame taken last, its slots all unbound
    void Release(const SlotFrame& frame)
    {
        assert(!m_frames.empty() && m_frames.back().frame.handle == frame.handle);
        assert(std::none_of(frame.slots.begin(), frame.slots.end(), [](const Slot& slot) { return slot.IsBound(); }));
        // The statements that bind slots unbind them on every exit; this keeps a release build
        // from handing a value to the next frame if one did not
        for (auto& slot : frame.slots)
        {
            if (slot.IsBound())
            {
                slot.Unbind();
            }
        }
        m_current = m_frames.back().chunk;
        m_chunks[m_current].used -= frame.slots.size();
        m_frames.pop_back();
    }
    // The frame `handle` names; throws when it was given back
    [[nodiscard]] SlotFrame Resolve(FrameHandle handle) const;
    [[nodiscard]] std::size_t FrameCount() const { return m_frames.size(); }

    // The frames of finished loops, newest last (statements.cpp); never more than
    // MaxLoopFrames, and reserved, so that putting one back, done on unwinding too, never
    // allocates
    static constexpr std::size_t MaxLoopFrames = 16;
    std::vector<IntrusivePtr<detail::LoopFrame>>& LoopFrames() { return m_loopFrames; }
    // The globals converted last on this thread (template_impl.h)
    // The cache owns the snapshot alone: a render reads it through a plain pointer, and a snapshot the cache
    // drops while a render reads it goes to that render (DropGlobals, docs/tasks/0611)
    std::unique_ptr<const GlobalsSnapshot>& Globals() { return m_globals; }
    // A global's adapter was attached to a cell of the running render (CellLink::Link): a
    // render it starts converts the globals again rather than read that cell (docs/tasks/0331)
    void GlobalAttached() noexcept { m_globalAttached = true; }
    [[nodiscard]] bool IsGlobalAttached() const noexcept { return m_globalAttached; }
    // Once the globals were converted again: a conversion that fails leaves the mark
    void GlobalsConverted() noexcept { m_globalAttached = false; }
    // The snapshot of the globals a running render reads, linked to the one of the render it
    // runs inside: a render started inside another of the same environment reads that one's
    // (template_impl.h, docs/tasks/0324). A suspendable render keeps its own chain (SwapContents):
    // a render the host runs while it is suspended is not inside it
    struct RunningGlobals
    {
        // The snapshot the render reads (null without an environment). A render registers before it takes it:
        // it holds the pointer from then on, and a drop of the snapshot in that window must find it
        const GlobalsSnapshot* globals = nullptr;
        const RunningGlobals* outer = nullptr;
        // The render's collector, whose registry holds the cells of the globals it writes: also
        // those that a render sharing its snapshot writes first (CycleCollector::GlobalCells, 0463).
        // Null until the render starts, after its params: an entry without one is not yet a render
        // the chain's readers see (SharedSnapshotKeeper, SnapshotOwner, sharing)
        CycleCollector* collector = nullptr;
        // The snapshot the cache dropped while this render was its outermost reader: it ends with the
        // render, as the render's own reference did (DropGlobals)
        mutable std::unique_ptr<const GlobalsSnapshot> kept;
    };
    // The cache gives up `dropped`: the outermost running render that reads it keeps it until it ends, so that
    // the values the renders made in it go before that render's collector does. Any other snapshot is freed
    // at once, after the cache is consistent
    void DropGlobals(std::unique_ptr<const GlobalsSnapshot> dropped) noexcept;
    [[nodiscard]] const RunningGlobals* Running() const noexcept { return m_running; }
    void SetRunning(const RunningGlobals* running) noexcept { m_running = running; }

    // The tables of the params and the top scope of a render (docs/tasks/0160)
    struct RenderMaps
    {
        ParamsTable params;
        InternalValueMap topScope;
        // The values a GenericMap gave, each with its name, which the params refer to: reserved
        // before the first one, so that a view of an element never sees it move (docs/tasks/0513)
        std::vector<std::pair<std::string, Value>> genericValues;
    };
    // Empty maps for a render, lent until ReturnMaps: with the storage an earlier
    // render left in them, so that a steady render allocates nothing for them. A render
    // started inside this one is lent the next pair
    RenderMaps& LendMaps()
    {
        if (m_lentMaps < m_maps.size())
        {
            return *m_maps[m_lentMaps++];
        }
        return LendNewMaps();
    }
    // Takes back the maps lent last and empties them
    JINJA2CPP_HOT_INLINE void ReturnMaps(RenderMaps& maps) noexcept
    {
        assert(m_lentMaps != 0 && m_maps[m_lentMaps - 1].get() == &maps);
        // A render that set no name and got no params has nothing to empty. The maps stay lent
        // while they are emptied: a destructor of a value in them may call ReleaseCaches
        const std::size_t outer = m_lentMaps - 1;
        if (maps.params.HasStorage() || detail::HasStorage(maps.topScope))
        {
            EmptyMaps(maps, outer < MaxKeptMaps);
        }
        m_lentMaps = outer;
    }
    // A render on this thread starts and ends: from its first statement to its last, error
    // conversion included, which may run host code (a host exception's what()). The count is a
    // thread_local of its own, constant-initialized, so that a render pays one add and one
    // subtraction for it, with no initialization check and no compare
    static void BeginRender() noexcept { ++s_renders; }
    static void EndRender() noexcept { --s_renders; }
    // Keeps a template that a Load replaced while a render runs on this thread, which may be
    // the template it renders (docs/tasks/0321). They are freed by the first Load on the thread
    // outside a render, ReleaseThreadCaches or the thread's end, not when the render ends, so
    // that a render pays no compare for them: a Load from host code a render calls is rare
    void Retire(std::shared_ptr<const void> replaced)
    {
        if (s_renders != 0)
        {
            m_retired.push_back(std::move(replaced));
        }
        else if (!m_retired.empty())
        {
            ReleaseRetired();
        }
    }
    // The tables kept for the next render have at most 1024 buckets: about 800 names. A
    // bigger one is let go, so that one huge render does not hold memory on the thread
    static constexpr std::size_t MaxMapBuckets = 1024;
    // The tables of the renders nested deeper than this are let go too, so that a deep
    // recursion through user callables leaves no tables on the thread
    static constexpr std::size_t MaxKeptMaps = 4;

    // Frees what the workspace keeps for the next render: slot chunks, the frames of finished
    // loops, the globals of the last environment, the tables of the params and the templates a
    // Load replaced during a render (ReleaseThreadCaches, docs/tasks/0275 and 0321). Refuses, and
    // frees nothing, while a render runs on the thread: it holds frames or maps lent from here
    bool ReleaseCaches() noexcept;
    // ReleaseCaches on this thread's workspace. Out of line here, so that ForThisThread stays
    // inline where renders use it
    static bool ReleaseThisThread() noexcept;

private:
    // A suspendable render swaps what it took from here with a workspace of its own whenever it
    // lets the thread go (detail::RenderThreadState, docs/tasks/0457)
    friend struct detail::RenderThreadState;
    // Exchanges everything but the generation of the frames, which counts on for the thread, so
    // that a handle of one render's frame never resolves in another's
    void SwapContents(RenderWorkspace& other) noexcept
    {
        using std::swap;
        swap(m_chunks, other.m_chunks);
        swap(m_current, other.m_current);
        swap(m_frames, other.m_frames);
        swap(m_loopFrames, other.m_loopFrames);
        swap(m_globals, other.m_globals);
        swap(m_globalAttached, other.m_globalAttached);
        swap(m_maps, other.m_maps);
        swap(m_lentMaps, other.m_lentMaps);
        swap(m_retired, other.m_retired);
        swap(m_running, other.m_running);
    }
    static std::size_t& RunningRenders() noexcept { return s_renders; }

    struct Chunk
    {
        std::unique_ptr<Slot[]> slots;
        std::size_t size = 0;
        std::size_t used = 0;
    };
    struct Record
    {
        SlotFrame frame;
        std::size_t chunk = 0;
    };

    SlotFrame TakeFromCurrent(UnitLayout layout)
    {
        auto& chunk = m_chunks[m_current];
        SlotFrame frame;
        frame.slots = Span<Slot>(chunk.slots.get() + chunk.used, layout.size);
        frame.handle = { static_cast<std::uint32_t>(m_frames.size()), ++m_lastGeneration };
        frame.unit = layout.id;
        m_frames.push_back({ frame, m_current });
        chunk.used += layout.size;
        return frame;
    }
    // Moves to the first chunk after the current one with room, allocating one at the end
    // when none has
    SlotFrame TakeFromNextChunk(UnitLayout layout);
    RenderMaps& LendNewMaps();
    void ReleaseRetired() noexcept;
    static void EmptyMaps(RenderMaps& maps, bool keepTables) noexcept;

    // The smallest chunk: a template with a few nested loops and macros fits in it
    static constexpr std::size_t FirstChunkSize = 256;

    std::vector<Chunk> m_chunks;
    // The chunk frames are taken from
    std::size_t m_current = 0;
    std::vector<Record> m_frames;
    std::uint32_t m_lastGeneration = 0;
    std::vector<IntrusivePtr<detail::LoopFrame>> m_loopFrames;
    std::unique_ptr<const GlobalsSnapshot> m_globals;
    bool m_globalAttached = false;
    const RunningGlobals* m_running = nullptr;
    // Where the maps live never changes, so that the maps lent to a render stay in place
    // while a render inside it is lent others
    std::vector<std::unique_ptr<RenderMaps>> m_maps;
    std::size_t m_lentMaps = 0;
    // The renders running on this thread
    static inline thread_local std::size_t s_renders = 0;
    // The templates a Load replaced during a render on this thread
    std::vector<std::shared_ptr<const void>> m_retired;
};
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_RENDER_WORKSPACE_H
