#include "loaders.h"

#include "../file_stream.h"
#include "user_data.h"

#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/exception.h>
#include <jinja2cpp/filesystem_handler.h>

#include <chrono>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
namespace
{
using TimePoint = std::chrono::system_clock::time_point;

CharFileStreamPtr NoStream()
{
    return NoFileStream<char>();
}

CharFileStreamPtr TextStream(const std::string& text)
{
    return MakeFileStream<std::istringstream>(text);
}

// The C API has no wide templates
WCharFileStreamPtr NoWideStream()
{
    return NoFileStream<wchar_t>();
}

// Hands the names that start with a prefix to another loader, without the prefix
class PrefixLoader final : public IFilesystemHandler
{
public:
    PrefixLoader(std::string prefix, FilesystemHandlerPtr inner)
        : m_prefix(std::move(prefix))
        , m_inner(std::move(inner))
    {
    }

    [[nodiscard]] CharFileStreamPtr OpenStream(const std::string& name) const override
    {
        return Matches(name) ? m_inner->OpenStream(name.substr(m_prefix.size())) : NoStream();
    }
    [[nodiscard]] WCharFileStreamPtr OpenWStream(const std::string& /*name*/) const override { return NoWideStream(); }
    [[nodiscard]] std::optional<TimePoint> GetLastModificationDate(const std::string& name) const override
    {
        return Matches(name) ? m_inner->GetLastModificationDate(name.substr(m_prefix.size())) : std::nullopt;
    }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    [[nodiscard]] bool Matches(const std::string& name) const { return name.compare(0, m_prefix.size(), m_prefix) == 0; }

    std::string m_prefix;
    FilesystemHandlerPtr m_inner;
};

FilesystemHandlerPtr WithPrefix(std::string prefix, FilesystemHandlerPtr loader)
{
    if (prefix.empty())
    {
        return loader;
    }
    return std::make_shared<PrefixLoader>(std::move(prefix), std::move(loader));
}

class CallbackLoader final : public IFilesystemHandler
{
public:
    CallbackLoader(j2_load_fn load, UserData data) noexcept
        : m_load(load)
        , m_data(std::move(data))
    {
    }

    [[nodiscard]] CharFileStreamPtr OpenStream(const std::string& name) const override
    {
        j2_source source;
        const int result = m_load(m_data.Get(), name.c_str(), name.size(), &source);
        if (source.outOfMemory)
        {
            throw std::bad_alloc();
        }
        if (result == J2_NOT_FOUND)
        {
            return NoStream();
        }
        if (result != J2_FOUND)
        {
            Fail(source.error.empty() ? "the loader failed" : source.error);
        }
        if (!source.hasText)
        {
            Fail("the loader returned J2_FOUND without a source");
        }
        return TextStream(source.text);
    }
    [[nodiscard]] WCharFileStreamPtr OpenWStream(const std::string& /*name*/) const override { return NoWideStream(); }
    // Never out of date, as a Jinja2 FunctionLoader whose function returns the source alone
    [[nodiscard]] std::optional<TimePoint> GetLastModificationDate(const std::string& /*name*/) const override { return std::nullopt; }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    [[noreturn]] static void Fail(const std::string& message) { throw Exception(ErrorCode::UserCallableException, message); }

    j2_load_fn m_load;
    UserData m_data;
};
} // namespace

void TemplateStore::Add(std::string name, std::string text)
{
    const std::scoped_lock lock(m_guard);
    Entry& entry = m_entries[std::move(name)];
    entry.text = std::move(text);
    entry.version = ++m_lastVersion;
}

CharFileStreamPtr TemplateStore::OpenStream(const std::string& name) const
{
    std::string text;
    {
        const std::scoped_lock lock(m_guard);
        const auto entry = m_entries.find(name);
        if (entry == m_entries.end())
        {
            return NoStream();
        }
        text = entry->second.text;
    }
    return TextStream(text);
}

WCharFileStreamPtr TemplateStore::OpenWStream(const std::string& /*name*/) const
{
    return NoWideStream();
}

std::optional<TimePoint> TemplateStore::GetLastModificationDate(const std::string& name) const
{
    const std::scoped_lock lock(m_guard);
    const auto entry = m_entries.find(name);
    if (entry == m_entries.end())
    {
        // Older than any text: the engine asks before it opens the template, which may be added in between
        return TimePoint();
    }
    return TimePoint(TimePoint::duration(entry->second.version));
}

FilesystemHandlerPtr MakeDirectoryLoader(std::string prefix, std::string root)
{
    return WithPrefix(std::move(prefix), std::make_shared<ConfinedFileSystem>(std::move(root)));
}

FilesystemHandlerPtr MakeCallbackLoader(std::string prefix, j2_load_fn load, UserData data)
{
    return WithPrefix(std::move(prefix), std::make_shared<CallbackLoader>(load, std::move(data)));
}
} // namespace capi
} // namespace v2
} // namespace jinja2
