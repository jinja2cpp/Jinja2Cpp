#include "recursion_guard.h"

#include "cycle_collector.h"
#include "engine_errors.h"

#include <jinja2cpp/template_env.h>

#include <algorithm>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__APPLE__) || defined(__linux__) || defined(__FreeBSD__)
#include <pthread.h>
#if defined(__linux__) && !defined(__GLIBC__)
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#ifdef __FreeBSD__
#include <pthread_np.h>
#endif
#endif

#ifdef __has_feature
#if __has_feature(address_sanitizer)
#define JINJA2CPP_ASAN 1
#endif
#endif
#ifdef __SANITIZE_ADDRESS__
#define JINJA2CPP_ASAN 1
#endif
#ifdef __has_feature
#if __has_feature(thread_sanitizer)
#define JINJA2CPP_TSAN 1
#endif
#endif
#ifdef __SANITIZE_THREAD__
#define JINJA2CPP_TSAN 1
#endif

namespace jinja2
{
inline namespace v2
{
namespace
{
// Stack left free for the work between two checks: a filter, a value conversion, the
// frames of one expression or statement. ASan pads every frame with red zones.
#ifdef JINJA2CPP_ASAN
constexpr std::uintptr_t StackReserve = std::uintptr_t{ 512 } * 1024;
#else
constexpr std::uintptr_t StackReserve = std::uintptr_t{ 128 } * 1024;
#endif

#ifdef JINJA2CPP_TSAN
// TSan keeps a shadow call stack of fixed capacity per thread, and a recursion of small frames (a container that holds
// itself, copied) fills it long before a large stack (ulimit -s above 8 MiB) runs out: the checks use at most this much
constexpr std::uintptr_t StackBudget = std::uintptr_t{ 4 } * 1024 * 1024;
#endif

struct StackBounds
{
    // [low, high) is the current thread's stack; zero when unknown
    std::uintptr_t low = 0;
    std::uintptr_t high = 0;
};

StackBounds CurrentThreadStack()
{
    StackBounds bounds;
#ifdef _WIN32
    ULONG_PTR low = 0;
    ULONG_PTR high = 0;
    GetCurrentThreadStackLimits(&low, &high);
    bounds.low = static_cast<std::uintptr_t>(low);
    bounds.high = static_cast<std::uintptr_t>(high);
#elif defined(__APPLE__)
    pthread_t self = pthread_self();
    bounds.high = reinterpret_cast<std::uintptr_t>(pthread_get_stackaddr_np(self));
    bounds.low = bounds.high - pthread_get_stacksize_np(self);
#elif defined(__linux__) || defined(__FreeBSD__)
    pthread_attr_t attr;
#ifdef __FreeBSD__
    if (pthread_attr_init(&attr) != 0)
    {
        return bounds;
    }
    if (pthread_attr_get_np(pthread_self(), &attr) == 0)
#else
    if (pthread_getattr_np(pthread_self(), &attr) == 0)
#endif
    {
        void* addr = nullptr;
        std::size_t size = 0;
        if (pthread_attr_getstack(&attr, &addr, &size) == 0)
        {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): an address as an integer, compared with stack bounds or printed as an identity, never converted back
            bounds.low = reinterpret_cast<std::uintptr_t>(addr);
            bounds.high = bounds.low + size;
#if defined(__linux__) && !defined(__GLIBC__)
            // musl reports only the mapped part of the main thread's stack, which grows on demand up to
            // RLIMIT_STACK (glibc reports the limit itself): taken as it is, a template on the main thread would
            // stop at the depth a 128 KiB stack allows (docs/tasks/0662)
            struct rlimit limit
            {
            };
            if (getpid() == static_cast<pid_t>(syscall(SYS_gettid)) && getrlimit(RLIMIT_STACK, &limit) == 0 && limit.rlim_cur != RLIM_INFINITY
                && limit.rlim_cur > size && limit.rlim_cur < bounds.high)
            {
                bounds.low = bounds.high - static_cast<std::uintptr_t>(limit.rlim_cur);
            }
#endif
        }
        pthread_attr_destroy(&attr);
    }
#endif
    return bounds;
}

// A thread's stack too small for the whole reserve keeps half of it free instead (musl gives a thread 128 KiB): a
// template there recurses less deep but still fails with a recursion error rather than overflow the stack. A stack
// whose half is below SmallStackReserve fails at the first check, as a fiber's no larger than the reserve does
// (docs/tasks/0662)
#ifdef JINJA2CPP_ASAN
constexpr std::uintptr_t SmallStackReserve = std::uintptr_t{ 128 } * 1024;
#else
constexpr std::uintptr_t SmallStackReserve = std::uintptr_t{ 32 } * 1024;
#endif

detail::ThreadStack ThreadStackOf(std::uintptr_t low, std::uintptr_t high) noexcept
{
    const auto size = high - low;
    if (size > 2 * StackReserve)
    {
        return detail::StackOf(low, high);
    }
    detail::ThreadStack stack;
    stack.low = low;
    stack.limit = size / 2 >= SmallStackReserve ? low + (size / 2) : high;
    stack.renderLimit = stack.limit;
    return stack;
}
} // namespace

namespace detail
{
namespace
{
// Finds the bounds of the thread's stack, once a thread. Out of line, as StepsSlow
JINJA2CPP_NOINLINE void FindThreadStack(ThreadStack& stack)
{
    const auto bounds = CurrentThreadStack();
    // A stack of unknown bounds is not checked
    const bool known = bounds.high > bounds.low;
    const auto renderLimit = stack.renderLimit;
    stack = known ? ThreadStackOf(bounds.low, bounds.high) : ThreadStack{ 0, 0, 0 };
    stack.renderLimit = t_renderLimits.active || t_renderLimits.eachPiece ? renderLimit : stack.limit;
}
} // namespace

bool StackNearlyExhaustedSlow(std::uintptr_t frame)
{
    auto& stack = t_threadStack;
    if (stack.limit == UINTPTR_MAX)
    {
        FindThreadStack(stack);
    }
    // A frame below the stack runs on one of its own (a fiber, a coroutine): no check
    return frame >= stack.low && frame < stack.limit;
}

ThreadStack StackOf(std::uintptr_t low, std::uintptr_t high) noexcept
{
    ThreadStack stack;
    stack.low = low;
    // A fiber's stack no larger than the reserve fails the render at its first check rather than
    // overflow: its host chose it, and nothing on it may be left unchecked (docs/tasks/0457)
    stack.limit = high - low > StackReserve ? low + StackReserve : high;
#ifdef JINJA2CPP_TSAN
    if (high - low > StackBudget)
    {
        stack.limit = std::max(stack.limit, high - StackBudget);
    }
#endif
    stack.renderLimit = stack.limit;
    return stack;
}

namespace
{
// Steps between two polls of the clock: few, as one step may be a long filter
constexpr std::uint64_t StepsPerPoll = 16;

// Starts the next countdown: to the end of the step budget, or to the next clock poll
void Refill(RenderLimits& limits)
{
    // A host's poll (t_hostPoll) runs at each refill: every HostPollSteps steps, or at each clock poll
    std::uint64_t chunk = UINT64_MAX;
    if (limits.hasDeadline)
    {
        chunk = StepsPerPoll;
    }
    else if (t_hostPoll)
    {
        chunk = HostPollSteps;
    }
    if (limits.maxSteps != 0)
    {
        // The step after the last allowed one reaches the slow path, which fails it
        chunk = std::min(chunk, limits.maxSteps + 1 - limits.stepsTaken);
    }
    limits.chunk = chunk;
    limits.stepsLeft = chunk;
}

[[noreturn]] void ThrowLimit(const char* field, const std::string& message)
{
    throw ResourceLimitError(field, message);
}
} // namespace

void PollDeadline()
{
    const auto& limits = t_renderLimits;
    if (limits.hasDeadline && std::chrono::steady_clock::now().time_since_epoch().count() > limits.deadline)
    {
        ThrowLimit("maxRenderTime", "the render took longer than its time limit");
    }
}

void CountWorkSlow(std::uint64_t units)
{
    auto& limits = t_renderLimits;
    if (units < WorkPerPoll - limits.work)
    {
        limits.work += static_cast<std::uint32_t>(units);
        return;
    }
    limits.work = 0;
    PollDeadline();
}

namespace
{
[[noreturn]] JINJA2CPP_NOINLINE void ThrowOutputLimit()
{
    ThrowLimit("maxOutputSize", "the render wrote more characters than its output limit allows");
}

// Out of line, for CheckStackSlow, which every step of a render with limits takes: its frame would need the arrays of
// the messages, and with them a stack canary (docs/tasks/0454)
JINJA2CPP_NOINLINE void StepsSlow()
{
    auto& limits = t_renderLimits;
    limits.stepsTaken += limits.chunk;
    if (limits.memoryOverdraft != 0)
    {
        // Every later step fails too
        limits.chunk = 0;
        limits.stepsLeft = 1;
        ThrowLimit("maxRenderMemory", "the render's values took " + std::to_string(limits.memoryBudget + limits.memoryOverdraft) + " bytes, more than " + std::to_string(limits.memoryBudget));
    }
    if (limits.maxSteps != 0 && limits.stepsTaken > limits.maxSteps)
    {
        // Every later step fails too
        limits.chunk = 0;
        limits.stepsLeft = 1;
        limits.stepsTaken = limits.maxSteps + 1;
        ThrowLimit("maxRenderSteps", "the render took more than " + std::to_string(limits.maxSteps) + " step(s)");
    }
    PollDeadline();
    Refill(limits);
    // Last, with the count refilled: the poll may throw, and the render stops
    if (const auto* const poll = t_hostPoll)
    {
        (*poll)();
    }
}
} // namespace

void ChargeSteps(std::uint64_t steps)
{
    auto& limits = t_renderLimits;
    if (!limits.active)
    {
        return;
    }
    while (steps >= limits.stepsLeft)
    {
        // The rest of the countdown, then the slow path as the step that ends it would take
        steps -= limits.stepsLeft;
        limits.stepsLeft = 0;
        StepsSlow();
    }
    limits.stepsLeft -= steps;
}

void CheckStackSlow(std::uintptr_t frame)
{
    if (t_renderLimits.active)
    {
        if (--t_renderLimits.stepsLeft == 0)
        {
            StepsSlow();
        }
        if (t_renderLimits.output)
        {
            CheckRenderOutput();
        }
    }
    if (StackNearlyExhaustedSlow(frame))
    {
        throw RecursionLimitError();
    }
}

void InstallRenderLimits(const RenderLimits& limits)
{
    t_renderLimits = limits;
    auto& stack = t_threadStack;
    stack.renderLimit = limits.active || limits.eachPiece ? UINTPTR_MAX : stack.limit;
}
} // namespace detail

void WorkMeter::Poll()
{
    // Out of line and rare: a loop without a deadline would need 2^64 units to come here
    m_left = detail::t_renderLimits.countsWork ? detail::WorkPerPoll : UINT64_MAX;
    detail::PollDeadline();
}

void RenderLimitsScope::Install(const Settings::Limits* limitsOrNone, const BigIntBackend* bigInts)
{
    m_saved = detail::t_renderLimits;
    detail::RenderLimits state;
    state.bigInts = bigInts;
    state.interrupted = &*m_saved;
    state.collector = CycleCollector::Current();
    // A render a polled one starts (a host callable rendering another template) is polled too, also where its
    // template's limits scope sets no limit (a big-integer backend alone installs one outside a boost build)
    if (detail::t_hostPoll && (!limitsOrNone || !HasRenderLimits(*limitsOrNone)))
    {
        limitsOrNone = &PollOnlyLimits();
    }
    if (!limitsOrNone)
    {
        detail::InstallRenderLimits(state);
        return;
    }
    const auto& limits = *limitsOrNone;
    state.scoped = true;
    state.active = HasRenderLimits(limits);
    // UINT64_MAX steps cannot be counted to their end: it is no limit
    state.maxSteps = limits.maxRenderSteps != UINT64_MAX ? limits.maxRenderSteps : 0;
    if (limits.maxSequenceSize != 0)
    {
        state.maxSequenceSize = std::min(state.maxSequenceSize, limits.maxSequenceSize);
    }
    if (limits.maxRange != 0)
    {
        state.maxRange = limits.maxRange;
    }
    if (limits.maxOutputSize != 0)
    {
        // Made an end by LimitRenderOutput
        state.maxOutputEnd = limits.maxOutputSize < SIZE_MAX ? static_cast<std::size_t>(limits.maxOutputSize) : SIZE_MAX - 1;
    }
    if (limits.maxTemplateLoads != 0)
    {
        state.loadsLeft = limits.maxTemplateLoads;
    }
    // UINT64_MAX bytes is no limit, as the state cannot tell it from none
    if (limits.maxRenderMemory != 0 && limits.maxRenderMemory != UINT64_MAX)
    {
        state.memoryLeft = limits.maxRenderMemory;
        state.memoryBudget = limits.maxRenderMemory;
    }
    state.maxRenderDepth = LimitOrNone(limits.maxRenderDepth);
    if (limits.maxRenderTime.count() > 0)
    {
        // A time past the clock's range (milliseconds::max() for "forever") is no limit
        const auto now = std::chrono::steady_clock::now();
        const auto room = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::time_point::max() - now);
        if (limits.maxRenderTime < room)
        {
            state.hasDeadline = true;
            state.countsWork = true;
            state.deadline = (now + limits.maxRenderTime).time_since_epoch().count();
        }
    }
    detail::Refill(state);
    detail::InstallRenderLimits(state);
}

void CheckRenderOutput()
{
    const auto& limits = detail::t_renderLimits;
    if (!limits.output)
    {
        return;
    }
    std::size_t size = 0;
    if (limits.sinkOutput)
    {
        size = *static_cast<const std::size_t*>(limits.output);
    }
    else
    {
        size = limits.wideOutput ? static_cast<const std::wstring*>(limits.output)->size() : static_cast<const std::string*>(limits.output)->size();
    }
    if (size > limits.maxOutputEnd)
    {
        detail::ThrowOutputLimit();
    }
}

namespace detail
{
void CountTemplateLoadSlow()
{
    auto& limits = t_renderLimits;
    if (limits.loadsLeft == 0)
    {
        ThrowLimit("maxTemplateLoads", "the render loaded more templates than its limit allows");
    }
    --limits.loadsLeft;
}

void* AllocateCountedBlock(std::size_t bytes)
{
    auto* block = static_cast<unsigned char*>(::operator new(bytes + CountedBlockHeader));
    std::uint64_t charged = 0;
    if (RenderMemoryCounted())
    {
        charged = bytes + CountedBlockHeader;
        ChargeObjectMemory(charged);
    }
    std::memcpy(block, &charged, sizeof(charged));
    return block + CountedBlockHeader;
}

void FreeCountedBlock(void* ptr) noexcept
{
    if (!ptr)
    {
        return;
    }
    auto* block = static_cast<unsigned char*>(ptr) - CountedBlockHeader;
    std::uint64_t charged = 0;
    std::memcpy(&charged, block, sizeof(charged));
    if (charged != 0)
    {
        ReleaseRenderMemory(charged);
    }
    ::operator delete(block);
}

void ThrowRangeTooLong(std::uint64_t size)
{
    ThrowLimit("maxRange", "range() of " + std::to_string(size) + " items is longer than " + std::to_string(t_renderLimits.maxRange));
}

namespace
{
void Overdraw(RenderLimits& limits, std::uint64_t bytes) noexcept
{
    // An object's or a kept tree's size: the sum of them stays far from overflowing
    limits.memoryOverdraft += bytes - limits.memoryLeft;
    limits.memoryLeft = 0;
    if (limits.active && limits.stepsLeft > 1)
    {
        // The steps of the countdown taken so far, and this one: StepsSlow then counts what was taken
        limits.chunk -= limits.stepsLeft - 1;
        limits.stepsLeft = 1;
    }
}
} // namespace

void OverdrawRenderMemory(std::uint64_t bytes) noexcept
{
    Overdraw(t_renderLimits, bytes);
}

namespace
{
// The limits of the running render, or one it interrupted, that `collector` installed; null for none
RenderLimits* LimitsOf(const void* collector) noexcept
{
    for (auto* limits = &t_renderLimits; limits; limits = limits->interrupted)
    {
        if (limits->collector == collector)
        {
            return limits;
        }
    }
    return nullptr;
}
} // namespace

bool ChargeRenderMemoryOf(const void* collector, std::uint64_t bytes, std::uint64_t* taken) noexcept
{
    if (taken)
    {
        *taken = 0;
    }
    auto* limits = LimitsOf(collector);
    if (!limits || limits->memoryLeft == UINT64_MAX)
    {
        return true;
    }
    if (taken)
    {
        *taken = bytes;
    }
    if (bytes > limits->memoryLeft)
    {
        Overdraw(*limits, bytes);
        return false;
    }
    limits->memoryLeft -= bytes;
    return true;
}

void ReleaseRenderMemoryOf(const void* collector, std::uint64_t bytes) noexcept
{
    auto* limits = LimitsOf(collector);
    if (limits && limits->memoryLeft != UINT64_MAX)
    {
        limits->memoryLeft = bytes < limits->memoryBudget - limits->memoryLeft ? limits->memoryLeft + bytes : limits->memoryBudget;
    }
}

std::uint64_t RenderMemoryLeftOf(const void* collector) noexcept
{
    const auto* limits = LimitsOf(collector);
    return limits ? limits->memoryLeft : UINT64_MAX;
}

void ThrowKeptTreeMemory(std::uint64_t bytes)
{
    ThrowLimit("maxRenderMemory", "a template of " + std::to_string(bytes) + " bytes, which the render this one runs in keeps until it ends, does not fit in that render's budget");
}

void ThrowRenderMemory(std::uint64_t bytes)
{
    const auto& limits = t_renderLimits;
    ThrowLimit("maxRenderMemory",
               "the render's values would take " + std::to_string(limits.memoryBudget - limits.memoryLeft + bytes) + " bytes, more than "
                   + std::to_string(limits.memoryBudget));
}
} // namespace detail

} // namespace v2
} // namespace jinja2
