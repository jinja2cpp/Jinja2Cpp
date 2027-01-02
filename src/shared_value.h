#ifndef JINJA2CPP_SRC_SHARED_VALUE_H
#define JINJA2CPP_SRC_SHARED_VALUE_H

#include "intrusive_ptr.h"
#include "recursion_guard.h"

#include <atomic>
#include <memory>
#include <utility>

namespace jinja2
{
inline namespace v2
{

// A value its holders share and only read, which one of them may change by Edit: in place when it is the only holder,
// else in a copy, so that the others keep what they had. The type makes the change safe, not its callers
// (docs/tasks/0770):
// - a holder gets the value as const, and as non-const only inside Edit, which checks the count itself;
// - the count is the value's own and read with an acquire, so what a holder on another thread read before it let go
//   is ordered before the change (docs/tasks/0339);
// - nothing takes a reference without holding one: there is no weak pointer to lock after the check. A std::weak_ptr
//   made from ShareAsStd's pointer locks only while that pointer's own reference here is counted.
// What the type cannot rule out, as no C++ type can: a reference to the value kept from before Edit, and two threads
// using one SharedValue object, which needs a lock (TemplateEnvImpl::globalValues) as any object does
template<typename T>
class SharedValue
{
public:
    SharedValue() noexcept = default;
    explicit SharedValue(T value)
        : m_node(new Node(std::move(value)))
    {
    }

    [[nodiscard]] const T& operator*() const noexcept { return m_node->value; }
    [[nodiscard]] const T* operator->() const noexcept { return &m_node->value; }
    explicit operator bool() const noexcept { return static_cast<bool>(m_node); }

    // Whether this is the only holder, for a decision that changes nothing in the value
    [[nodiscard]] bool IsSole() const noexcept { return m_node && m_node->references.load(std::memory_order_acquire) == 1; }

    // Calls fn(T&) on the value, which must not be null. Another holder's value does not change. When the copy throws,
    // nothing has changed; what fn did before it threw stays, unless it was done to a copy
    template<typename Fn>
    void Edit(Fn&& fn)
    {
        if (IsSole())
        {
            std::forward<Fn>(fn)(m_node->value);
            return;
        }
        IntrusivePtr<Node> copy(new Node(m_node->value));
        std::forward<Fn>(fn)(copy->value);
        m_node = std::move(copy);
    }

    // The value as a std::shared_ptr, which counts as one more holder for as long as any copy of it lives
    [[nodiscard]] std::shared_ptr<const T> ShareAsStd() const
    {
        if (!m_node)
        {
            return nullptr;
        }
        return std::shared_ptr<const T>(&m_node->value, [holder = m_node](const T* /*value*/) {});
    }

private:
    struct Node
    {
        explicit Node(T&& init)
            : value(std::move(init))
        {
        }
        explicit Node(const T& init)
            : value(init)
        {
        }

        // NOLINTNEXTLINE(readability-identifier-naming): IntrusivePtr's hook
        friend void intrusive_ptr_add_ref(const Node* node) noexcept { node->references.fetch_add(1, std::memory_order_relaxed); }
        // NOLINTNEXTLINE(readability-identifier-naming): IntrusivePtr's hook
        friend void intrusive_ptr_release(const Node* node) noexcept
        {
            if (node->references.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                Destroy(node);
            }
        }
        // Never inlined: GCC 12 does not follow the atomic count, and with the delete in sight reports the value another
        // holder reads next as used after it (-Wuse-after-free)
        JINJA2CPP_NOINLINE static void Destroy(const Node* node) noexcept
        {
            delete node; // NOLINT(cppcoreguidelines-owning-memory): the count owns the node
        }

        mutable std::atomic<unsigned> references{ 0 };
        T value;
    };

    IntrusivePtr<Node> m_node;
};

} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_SHARED_VALUE_H
