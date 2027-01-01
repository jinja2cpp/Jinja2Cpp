#include "host_call_context.h"

#include "error_boundary.h"
#include "internal_value.h"
#include "render_context.h"
#include "render_failure.h"
#include "slot_frame.h"
#include "span.h"
#include "value_visitors.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/template.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace host_call
{
namespace
{
class ContextMapper : public IMapItemAccessor
{
public:
    ContextMapper(RenderContext* context, void* scope, LendFn lend, const CallSite* site)
        : m_context(context)
        , m_scope(scope)
        , m_lend(lend)
    {
        SetSite(site);
    }

    // The number of names GetKeys lists
    [[nodiscard]] size_t GetSize() const override { return Live().CollectLookupNames().size(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override
    {
        return static_cast<bool>(Live().FindValue(name));
    }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        const auto value = Live().FindValue(name);
        return value ? ToHost(*value) : Value();
    }
    // A value the template sees, as the call's arguments are given: a macro, `range` or `loop` is lent for the call
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override
    {
        const auto value = Live().FindValue(std::string(name));
        if (!value)
        {
            return std::nullopt;
        }
        return ToHost(*value);
    }
    // The names a lookup finds, each once, sorted: the scopes, the external and global values and the built-ins
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return Live().CollectLookupNames(); }

    // A view of the names as Python Jinja2's Context splits them (ContextView, docs/tasks/0416)
    [[nodiscard]] std::optional<Value> FindPart(ContextNames part, std::string_view name) const
    {
        const auto& context = Live();
        const std::string key(name);
        const auto* value = part == ContextNames::BodyVars ? FindBodyVar(context, key) : part == ContextNames::TopLevel ? context.FindTopLevelName(key)
                                                                                                                        : context.FindParentName(key);
        if (!value)
        {
            return std::nullopt;
        }
        return ToHost(*value);
    }
    [[nodiscard]] std::vector<std::string> KeysOfPart(ContextNames part) const
    {
        const auto& context = Live();
        if (part == ContextNames::BodyVars)
        {
            return BodyVarNames(context);
        }
        return part == ContextNames::TopLevel ? context.CollectTopLevelNames() : context.CollectParentNames();
    }

    // The host's call this context was given to ended (UserCallableBody): its render context and scope are gone, so a
    // copy the host kept fails with TemplateExpired, as a lent macro does
    void Expire() const noexcept
    {
        m_context = nullptr;
        m_scope = nullptr;
        m_bodyScope = nullptr;
        m_bodySets = {};
    }

    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const ContextMapper*>(&other);
        if (!val)
        {
            return false;
        }
        if (m_context && val->m_context && !m_context->IsEqual(*val->m_context))
        {
            return false;
        }
        if ((m_context && !val->m_context) || (!m_context && val->m_context))
        {
            return false;
        }
        return true;
    }

private:
    [[nodiscard]] RenderContext& Live() const
    {
        if (!m_context)
        {
            ErrorInfo::Data errorData;
            errorData.code = ErrorCode::TemplateExpired;
            errorData.srcLoc.line = 1;
            errorData.srcLoc.col = 1;
            errorData.extraParams.emplace_back(std::string("lent"));
            throw ErrorInfo(std::move(errorData));
        }
        return *m_context;
    }
    [[nodiscard]] Value ToHost(const InternalValue& value) const { return m_lend && m_scope ? m_lend(value, *m_context, m_scope) : IntValue2Value(value); }

    // The scope the call is made in and the names `set` stored before it there, when the call has any (CallSite). Taken
    // at the call: a macro the host calls back into pushes scopes on the context while the call runs
    void SetSite(const CallSite* site)
    {
        if (site && m_context)
        {
            m_bodyScope = &std::as_const(*m_context).GetCurrentScope();
            m_bodySets = m_context->Nodes()[site->bodySets];
        }
    }
    // The value of a name `set` stored in the body, as a name with no value there is not in the view
    [[nodiscard]] const InternalValue* FindBodyVar(const RenderContext& context, const std::string& name) const
    {
        if (!m_bodyScope)
        {
            return nullptr;
        }
        const auto hash = HashedName::Hash(name);
        const auto* const named = std::find_if(m_bodySets.begin(), m_bodySets.end(), [&](const SlotName& set) { return set.hash == hash && context.Nodes().Text(set.name) == name; });
        return named == m_bodySets.end() ? nullptr : RenderContext::FindStoredName(*m_bodyScope, name);
    }
    [[nodiscard]] std::vector<std::string> BodyVarNames(const RenderContext& context) const
    {
        std::vector<std::string> names;
        if (!m_bodyScope)
        {
            return names;
        }
        // The list holds each name once (NameResolver): no scan of it per name
        for (const auto& set : m_bodySets)
        {
            std::string name(context.Nodes().Text(set.name));
            if (RenderContext::FindStoredName(*m_bodyScope, name))
            {
                names.push_back(std::move(name));
            }
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    mutable RenderContext* m_context;
    mutable void* m_scope;
    LendFn m_lend;
    mutable const InternalValueMap* m_bodyScope = nullptr;
    mutable Span<const SlotName> m_bodySets;
};

// A view of a call's context that shows some of its names (ContextView): it expires with the context it views, which it
// keeps
class ContextPartMapper final : public IMapItemAccessor
{
public:
    ContextPartMapper(std::shared_ptr<const ContextMapper> source, ContextNames part)
        : m_source(std::move(source))
        , m_part(part)
    {
    }

    [[nodiscard]] size_t GetSize() const override { return m_source->KeysOfPart(m_part).size(); }
    [[nodiscard]] bool HasValue(const std::string& name) const override { return static_cast<bool>(m_source->FindPart(m_part, name)); }
    [[nodiscard]] Value GetValueByName(const std::string& name) const override
    {
        auto value = m_source->FindPart(m_part, name);
        return value ? std::move(*value) : Value();
    }
    [[nodiscard]] std::optional<Value> Find(std::string_view name) const override { return m_source->FindPart(m_part, name); }
    [[nodiscard]] std::vector<std::string> GetKeys() const override { return m_source->KeysOfPart(m_part); }
    [[nodiscard]] bool IsEqual(const IComparable& other) const override
    {
        const auto* val = dynamic_cast<const ContextPartMapper*>(&other);
        if (!val)
        {
            return false;
        }
        return val->m_part == m_part && m_source->IsEqual(*val->m_source);
    }

private:
    std::shared_ptr<const ContextMapper> m_source;
    ContextNames m_part;
};

// The memory of the last context map freed on this thread, for the next one: each call of the host makes a map, and a
// block that waits here saves it an allocation. A block comes here only when std::shared_ptr gives it up, after the
// map was destroyed and no shared or weak pointer to it is left, so no call ever gets a map another call's copy can
// reach, and nothing asks who holds one (docs/tasks/0770)
struct SpareBlock
{
    SpareBlock() = default;
    SpareBlock(const SpareBlock&) = delete;
    SpareBlock(SpareBlock&&) = delete;
    SpareBlock& operator=(const SpareBlock&) = delete;
    SpareBlock& operator=(SpareBlock&&) = delete;
    ~SpareBlock();

    void* block = nullptr;
    std::size_t size = 0;
};
thread_local SpareBlock t_spare;
// The thread is ending and t_spare is gone: a map freed later than it goes to the heap
thread_local bool t_spareGone = false;

SpareBlock::~SpareBlock()
{
    ::operator delete(block);
    t_spareGone = true;
}

// Allocates the block of a context map and its counts (std::allocate_shared) from t_spare when it waits there
template<typename T>
struct SpareAllocator
{
    using value_type = T; // NOLINT(readability-identifier-naming): the allocator requirements' name

    SpareAllocator() noexcept = default;
    template<typename U>
    SpareAllocator(const SpareAllocator<U>& /*other*/) noexcept // NOLINT(google-explicit-constructor): the allocator requirements' conversion
    {
    }

    // NOLINTNEXTLINE(readability-identifier-naming): the allocator requirements' name
    [[nodiscard]] T* allocate(std::size_t count)
    {
        static_assert(alignof(T) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__);
        const auto size = count * sizeof(T);
        if (!t_spareGone && t_spare.block && t_spare.size == size)
        {
            return static_cast<T*>(std::exchange(t_spare.block, nullptr));
        }
        return static_cast<T*>(::operator new(size));
    }
    // NOLINTNEXTLINE(readability-identifier-naming): the allocator requirements' name
    void deallocate(T* block, std::size_t count) noexcept
    {
        if (t_spareGone || t_spare.block)
        {
            ::operator delete(block);
            return;
        }
        t_spare.block = block;
        t_spare.size = count * sizeof(T);
    }

    template<typename U>
    bool operator==(const SpareAllocator<U>& /*other*/) const noexcept
    {
        return true;
    }
    template<typename U>
    bool operator!=(const SpareAllocator<U>& /*other*/) const noexcept
    {
        return false;
    }
};
} // namespace

namespace
{
// The call sites of the host calls running on this thread, innermost first (CallSiteScope)
thread_local const CallSite* t_callSite = nullptr;
} // namespace

CallSiteScope::CallSiteScope(CallSite& site) noexcept
    : m_site(site)
{
    site.outer = t_callSite;
    t_callSite = &site;
}

CallSiteScope::~CallSiteScope()
{
    t_callSite = m_site.outer;
}

const CallSite* SiteOf(const CallParams& params) noexcept
{
    return t_callSite && t_callSite->params == &params ? t_callSite : nullptr;
}

const void* CurrentSite() noexcept
{
    return t_callSite;
}

ContextMap MakeContextMap(RenderContext& context, void* scope, LendFn lend, const CallSite* site)
{
    auto mapper = std::allocate_shared<const ContextMapper>(SpareAllocator<ContextMapper>(), &context, scope, lend, site);
    const IMapItemAccessor* handle = mapper.get();
    return ContextMap{ GenericMap(std::move(mapper)), handle };
}

void EndContextMap(const IMapItemAccessor* handle) noexcept
{
    if (handle)
    {
        // Made by MakeContextMap only
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-static-cast-downcast): only MakeContextMap makes the maps a call is given
        static_cast<const ContextMapper*>(handle)->Expire();
    }
}

void ReleaseSpareContextMap() noexcept
{
    if (!t_spareGone)
    {
        ::operator delete(std::exchange(t_spare.block, nullptr));
    }
}

void RethrowAsPublicError()
{
    try
    {
        throw;
    }
    catch (const std::bad_alloc&)
    {
        throw;
    }
    catch (const ErrorInfo&)
    {
        throw;
    }
    catch (const ErrorInfoW&)
    {
        throw;
    }
    catch (const detail::RenderFailure& failure)
    {
        // A located error of the render (a limit, a failed include)
        throw failure.ErrorAs<char>();
    }
    catch (...)
    {
        // The host sees the engine's errors as the public ErrorInfo (a SecurityError, an UndefinedError, ...), never
        // as the engine's own exception types; a host's own exception stays in GetException
        throw detail::CurrentExceptionToError<char>(std::string());
    }
}
} // namespace host_call

Value ContextView(const Value& context, ContextNames names)
{
    const auto* map = context.GetIf<GenericMap>();
    if (!map)
    {
        return {};
    }
    auto source = std::dynamic_pointer_cast<const host_call::ContextMapper>(detail::GenericAccessorAccess::Get(*map));
    if (!source)
    {
        return {};
    }
    return Value(GenericMap(std::make_shared<const host_call::ContextPartMapper>(std::move(source), names)));
}

std::optional<LentCallableInfo> DescribeLentCallable(const UserCallable& callable)
{
    const auto* lent = host_call::LentCallableOf(callable);
    const auto* fn = lent ? GetIf<Callable>(lent) : nullptr;
    if (!fn)
    {
        return std::nullopt;
    }
    LentCallableInfo info;
    // The repr a template's {{ x|pprint }} prints (ValueRendererBase), and Python's type of it
    visitors::RenderValue(*lent, info.repr, true);
    info.typeName = visitors::PythonTypeName(*fn);
    // A global that is Python's own object holds its names (SetupGlobals); a macro or a bound method has neither
    if (const auto& attributes = fn->GetAttributes(); attributes && fn->GetKind() != Callable::Macro && !fn->GetBoundReceiver())
    {
        const auto module = attributes->find("__module__");
        const auto qualname = attributes->find("__qualname__");
        if (module != attributes->end() && qualname != attributes->end() && IsStringValue(module->second) && IsStringValue(qualname->second))
        {
            info.pythonModule = AsString(module->second);
            info.pythonQualname = AsString(qualname->second);
        }
    }
    return info;
}
} // namespace v2
} // namespace jinja2
