#ifndef JINJA2CPP_SRC_C_API_USER_DATA_H
#define JINJA2CPP_SRC_C_API_USER_DATA_H

#include <list>
#include <mutex>
#include <utility>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
// The `ud` pointer of a host's callback with its `destroy`, which runs once, when the last owner goes
class UserData
{
public:
    using Destroy = void (*)(void*);

    UserData(void* data, Destroy destroy) noexcept
        : m_data(data)
        , m_destroy(destroy)
    {
    }
    UserData(UserData&& other) noexcept
        : m_data(std::exchange(other.m_data, nullptr))
        , m_destroy(std::exchange(other.m_destroy, nullptr))
    {
    }
    UserData(const UserData&) = delete;
    UserData& operator=(const UserData&) = delete;
    UserData& operator=(UserData&&) = delete;
    ~UserData()
    {
        if (m_destroy)
        {
            m_destroy(m_data);
        }
    }

    [[nodiscard]] void* Get() const noexcept { return m_data; }

private:
    void* m_data;
    Destroy m_destroy;
};

// The callbacks' data of one environment, owned by its handle and by those of its templates. The engine only
// points to it: a thread keeps the globals of its last render, functions included, until its next one, which would
// put off `destroy` past the host's teardown
class CallbackData
{
public:
    // Calls `add` with the data's address, then keeps the data. When `add` throws, destroys it
    template<typename Add>
    void Keep(UserData data, Add&& add)
    {
        std::list<UserData> node;
        node.push_back(std::move(data));
        std::forward<Add>(add)(node.front().Get());
        const std::scoped_lock lock(m_guard);
        m_data.splice(m_data.end(), node);
    }

private:
    std::mutex m_guard;
    std::list<UserData> m_data;
};
} // namespace capi
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_C_API_USER_DATA_H
