#ifndef JINJA2CPP_SRC_C_API_LOADERS_H
#define JINJA2CPP_SRC_C_API_LOADERS_H


#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/utils/i_comparable.h>

#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

// What a j2_load_fn answers with. It outlives nothing: the call that made it reads it when the callback returns
struct j2_source // NOLINT(readability-identifier-naming): the name the C header declares
{
    std::string text;
    std::string error;
    bool hasText = false;
    bool outOfMemory = false;
};

namespace jinja2
{
inline namespace v2
{
namespace capi
{
// The templates of j2_env_add_template. Unlike MemoryFileSystem it dates each text, so that a cached template
// whose text was replaced is loaded again (Jinja2's DictLoader), and it may change while others read it
class TemplateStore final : public IFilesystemHandler
{
public:
    void Add(std::string name, std::string text);

    [[nodiscard]] CharFileStreamPtr OpenStream(const std::string& name) const override;
    [[nodiscard]] WCharFileStreamPtr OpenWStream(const std::string& name) const override;
    [[nodiscard]] std::optional<std::chrono::system_clock::time_point> GetLastModificationDate(const std::string& name) const override;
    [[nodiscard]] bool IsEqual(const IComparable& other) const override { return this == &other; }

private:
    struct Entry
    {
        std::string text;
        std::int64_t version = 0;
    };

    mutable std::mutex m_guard;
    std::unordered_map<std::string, Entry> m_entries;
    std::int64_t m_lastVersion = 0;
};

// The directory of j2_env_add_directory and the callback of j2_env_add_loader. Each gets the names that start
// with `prefix`, without it (Jinja2's PrefixLoader). `data` outlives the loader
FilesystemHandlerPtr MakeDirectoryLoader(std::string prefix, std::string root);
FilesystemHandlerPtr MakeCallbackLoader(std::string prefix, j2_load_fn load, void* data);
} // namespace capi
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_C_API_LOADERS_H
