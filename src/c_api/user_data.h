#ifndef JINJA2CPP_SRC_C_API_USER_DATA_H
#define JINJA2CPP_SRC_C_API_USER_DATA_H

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
} // namespace capi
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_C_API_USER_DATA_H
