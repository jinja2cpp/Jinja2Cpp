#ifndef JINJA2CPP_SRC_TEMPLATE_ENV_IMPL_H
#define JINJA2CPP_SRC_TEMPLATE_ENV_IMPL_H

#include <jinja2cpp/big_int_backend.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include "dialect.h"
#include "load_settings.h"
#include "shared_value.h"
#include "thread_annotations.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace detail
{

// The state of a TemplateEnv. The TemplateEnv the user creates owns it; every template made in the environment holds
// a handle to it (TemplateEnvAccess::MakeHandle) and keeps it alive. Cached templates hold handles too, so the owner's
// destructor drops the caches and turns caching off, or the state would keep itself alive.
class TemplateEnvImpl
{
public:
    using TimePoint = std::chrono::system_clock::time_point;
    using TimeStamp = std::chrono::steady_clock::time_point;
    using CallablesMap = std::unordered_map<std::string, UserCallable>;

    struct FsHandler
    {
        std::string prefix;
        FilesystemHandlerPtr handler;
        bool operator==(const FsHandler& rhs) const;
        bool operator!=(const FsHandler& rhs) const { return !(*this == rhs); }
    };

    struct BaseTemplateInfo
    {
        std::optional<TimePoint> lastModification;
        // The tick (NewCacheTick) of the load or lookup that last returned it: when the cache is over
        // Settings::cacheSize, the entry with the least is evicted (docs/tasks/0264). Not part of equality
        std::atomic<uint64_t> lastUse{ 0 };
        FilesystemHandlerPtr handler;
        bool operator==(const BaseTemplateInfo& other) const;
        bool operator!=(const BaseTemplateInfo& other) const { return !(*this == other); }
    };

    template<typename TemplateT>
    struct TemplateCacheEntry : public BaseTemplateInfo
    {
        TemplateT tpl;
        bool operator==(const TemplateCacheEntry& other) const { return BaseTemplateInfo::operator==(other) && tpl == other.tpl; }
        bool operator!=(const TemplateCacheEntry& other) const { return !(*this == other); }
    };

    template<typename TemplateT>
    using TemplateCache = std::unordered_map<std::string, TemplateCacheEntry<TemplateT>>;

    bool IsEqual(const TemplateEnvImpl& other) const;

    // Loads a template through the filesystem handlers; `env` is the handle the new template is created with
    template<typename CharT>
    auto LoadTemplate(TemplateEnv* env, std::string fileName);

    // The settings templates are made with: shared with the templates made before until the settings change. Compares
    // `settings` with them only once the mutable TemplateEnv::GetSettings reference was handed out (docs/tasks/0516)
    LoadSettingsPtr GetLoadSettings() const;
    // The empty template a BasicTemplate of the environment starts from, with GetLoadSettings' settings: made once for
    // those settings and shared, as nothing changes it (TemplateImpl::Empty, in template.cpp). `env` is a handle to this
    template<typename CharT>
    std::shared_ptr<ITemplateImpl> EmptyTemplate(const TemplateEnv* env) const;
    // Lets go of the empty templates, which hold handles to this state, and keeps none from now on: `owner` is null
    void DropEmptyTemplates() noexcept;
    // Replaces `settings` and the settings of the templates made from now on (SetSettings, ModifySettings)
    void ReplaceSettings(Settings newSettings);
    // Hands out `settings` for edits the environment cannot see: GetLoadSettings compares from now on
    Settings& MutableSettings();
    // A number that no other state of the globals of any environment has had
    static uint64_t NewGlobalsGeneration();
    // A number greater than every one it returned before: orders the uses of cached templates
    static uint64_t NewCacheTick() noexcept;

    std::vector<FsHandler> filesystemHandlers;
    Settings settings;
    // A render keeps the map it converted alive, so a change while the map is held replaces it instead of
    // changing it (docs/tasks/0139), which SharedValue::Edit sees to
    SharedValue<ValuesMap> globalValues JINJA2CPP_GUARDED_BY(guard){ ValuesMap() };
    // Changes with every change of the globals: a render converts them only when it differs
    // from the one of the copy it converted last
    std::atomic<uint64_t> globalsGeneration{ NewGlobalsGeneration() };
    CallablesMap filters JINJA2CPP_GUARDED_BY(guard);
    CallablesMap tests JINJA2CPP_GUARDED_BY(guard);
    CallablesMap translations JINJA2CPP_GUARDED_BY(guard);
    mutable SharedMutex guard;
    TemplateCache<Template> templateCache JINJA2CPP_GUARDED_BY(guard);
    TemplateCache<TemplateW> templateWCache JINJA2CPP_GUARDED_BY(guard);
    // The TemplateEnv that owns this state; null once it is destroyed, and nothing is cached then. Changed under `guard`
    std::atomic<const TemplateEnv*> owner{ nullptr };

    // The big-integer arithmetic of templates loaded from now on (TemplateEnv::SetBigIntBackend). It is kept in
    // m_loadSettings rather than in a field of its own, so GetLoadSettings compares nothing more than the settings
    bool SetBigIntBackend(const BigIntBackend* backend) noexcept;
    const BigIntBackend* GetBigIntBackend() const noexcept;
    // The dialect of templates loaded from now on (ConfigureForChatTemplates), kept in m_loadSettings like the
    // backend: a field of its own pushed the environment's allocation into the next malloc size class, which every
    // Load of a fresh environment paid for without the preset (docs/tasks/0384)
    void SetDialect(Dialect dialect);
    Dialect GetDialect() const;
    // The params of templates loaded from now on whose strings are prompt-safe (ConfigureForChatTemplates,
    // docs/tasks/0394), kept in m_loadSettings as the dialect is. Empty: none
    void SetPromptSafeParams(std::vector<std::string> names);
    std::shared_ptr<const std::vector<std::string>> GetPromptSafeParams() const;
    // TemplateEnv::SetJoinPath's function for templates loaded from now on, kept in m_loadSettings. Empty: none
    void SetJoinPath(JoinPathFunction joinPath);

private:
    const BigIntBackend* BigIntBackendLocked() const noexcept JINJA2CPP_REQUIRES(m_loadSettingsGuard) { return m_loadSettings ? m_loadSettings->bigIntBackend : GetBuiltinBigIntBackend(); }

    Dialect DialectLocked() const noexcept JINJA2CPP_REQUIRES(m_loadSettingsGuard) { return m_loadSettings ? m_loadSettings->environmentDialect : Dialect::Jinja2; }

    std::shared_ptr<const std::vector<std::string>> PromptSafeParamsLocked() const JINJA2CPP_REQUIRES(m_loadSettingsGuard) { return m_loadSettings ? m_loadSettings->promptSafeParams : nullptr; }

    std::shared_ptr<const JoinPathFunction> JoinPathLocked() const JINJA2CPP_REQUIRES(m_loadSettingsGuard) { return m_loadSettings ? m_loadSettings->joinPath : nullptr; }

    // New settings from `settings`, keeping what the environment set besides them
    LoadSettingsPtr MakeLoadSettingsLocked(const BigIntBackend* backend) const JINJA2CPP_REQUIRES(m_loadSettingsGuard)
    {
        return std::make_shared<const LoadSettings>(settings, backend, DialectLocked(), PromptSafeParamsLocked(), JoinPathLocked());
    }

    LoadSettingsPtr LoadSettingsLocked() const JINJA2CPP_REQUIRES(m_loadSettingsGuard);
    template<typename CharT>
    std::shared_ptr<ITemplateImpl>& EmptyTemplateSlot() const JINJA2CPP_REQUIRES(m_loadSettingsGuard)
    {
        if constexpr (std::is_same_v<CharT, char>)
        {
            return m_emptyTemplate;
        }
        else
        {
            return m_emptyTemplateW;
        }
    }

    mutable Mutex m_loadSettingsGuard;
    // Made on the first Load, or by SetBigIntBackend, SetDialect or ReplaceSettings when they change what it holds
    mutable LoadSettingsPtr m_loadSettings JINJA2CPP_GUARDED_BY(m_loadSettingsGuard);
    // The last empty templates made, narrow and wide; none once the environment is destroyed (EmptyTemplate)
    mutable std::shared_ptr<ITemplateImpl> m_emptyTemplate JINJA2CPP_GUARDED_BY(m_loadSettingsGuard);
    mutable std::shared_ptr<ITemplateImpl> m_emptyTemplateW JINJA2CPP_GUARDED_BY(m_loadSettingsGuard);
    // MutableSettings was called: `settings` may have changed since m_loadSettings was made. Never reset
    bool m_settingsLent JINJA2CPP_GUARDED_BY(m_loadSettingsGuard) = false;

public:
    // The style of the gettext globals the last TemplateEnv::InstallGettextCallables fixed (docs/tasks/0509). Next to
    // m_settingsLent, in the padding that ends the object
    GettextStyle gettextStyle JINJA2CPP_GUARDED_BY(guard) = GettextStyle::FollowLoad;
    // The translation installed under `name`, if any, and in `newstyle` the style the last install fixed, when it fixed
    // one (left as it is otherwise)
    std::optional<UserCallable> FindTranslation(const std::string& name, bool& newstyle) const;
};

struct TemplateEnvAccess
{
    static const std::shared_ptr<TemplateEnvImpl>& GetImpl(const TemplateEnv& env) { return env.m_impl; }
    // Another handle to the state of `env` (none for null), for a template to keep it alive
    static TemplateEnv MakeHandle(const TemplateEnv* env) { return TemplateEnv(env ? env->m_impl : nullptr); }
};

} // namespace detail
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_TEMPLATE_ENV_IMPL_H
