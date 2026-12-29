#include <jinja2cpp/template.h>

#include "internal_value.h"
#include "make_unexpected.h"
#include "markup.h"
#include "render_suspension.h"
#include "render_workspace.h"
#include "shared_owner.h"
#include "template_impl.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/value.h>

#include "fmt_include.h"

#include <array>
#include <cstddef>
#include <fstream>
#include <ios>
#include <istream>
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace
{
template<typename CharT>
auto GetImpl(const std::shared_ptr<ITemplateImpl>& impl)
{
    return static_cast<TemplateImpl<CharT>*>(impl.get());
}

template<typename CharT>
Result<void, CharT> ToResult(std::optional<BasicErrorInfo<CharT>> error)
{
    if (!error)
    {
        return {};
    }
    return MakeUnexpected(std::move(*error));
}

// Truncates a RenderTo string back to its size at entry, unless the render succeeded: on an error
// and when std::bad_alloc goes through. Shrinking never allocates
template<typename StringT>
class TruncateOnError
{
public:
    explicit TruncateOnError(StringT& out) noexcept
        : m_out(out)
        , m_size(out.size())
    {
    }
    TruncateOnError(const TruncateOnError&) = delete;
    TruncateOnError& operator=(const TruncateOnError&) = delete;
    ~TruncateOnError()
    {
        if (!m_succeeded)
        {
            m_out.resize(m_size);
        }
    }

    template<typename ErrorT>
    auto Done(std::optional<ErrorT> error)
    {
        m_succeeded = !error;
        return error;
    }

private:
    StringT& m_out;
    typename StringT::size_type m_size;
    bool m_succeeded = false;
};

// The first Load of a template no other object holds yet (as LoadTemplate's) parses in place:
// no copy, the cache, render or module can see it change. A copy let go of on another thread
// has its reads ordered before the parse (docs/tasks/0339)
template<typename CharT>
bool LoadsInPlace(const std::shared_ptr<ITemplateImpl>& impl)
{
    return !GetImpl<CharT>(impl)->GetRenderer() && IsSoleOwner(impl);
}

// The Load that replaces the template, out of the first Load's path; returns the result itself,
// so that Load only jumps to it
template<typename CharT, typename Source>
JINJA2CPP_COLD_INLINE Result<void, CharT> LoadReplacing(std::shared_ptr<ITemplateImpl>& impl, Source&& source, std::string&& name)
{
    return ToResult(TemplateImpl<CharT>::LoadReplacing(impl, std::forward<Source>(source), std::move(name)));
}

// Lets go of the reference the process-wide list holds to a template replaced during its own
// first Load (TemplateImpl::KeepWhileLoading), once that Load returned: the template may go with it
template<typename CharT>
JINJA2CPP_COLD_INLINE void ReleaseKeptWhileLoading(TemplateImpl<CharT>* impl) noexcept
{
    const auto kept = impl->TakeKeptWhileLoading();
}

// Releases the template KeepWhileLoading kept when the first Load returns or throws (bad_alloc).
// A Load nested in it, from host code it calls, leaves it to that first Load, which still parses.
// Host code the first Load calls may replace the template it parses into (a Load of it, maybe on
// another thread, or an assignment): that template is kept until here (docs/tasks/0517, 0522)
template<typename CharT>
class ReleaseAfterFirstLoad
{
public:
    explicit ReleaseAfterFirstLoad(TemplateImpl<CharT>* impl) noexcept
        : m_impl(impl)
        , m_first(!impl->Loading())
    {
    }
    ReleaseAfterFirstLoad(const ReleaseAfterFirstLoad&) = delete;
    ReleaseAfterFirstLoad& operator=(const ReleaseAfterFirstLoad&) = delete;
    ReleaseAfterFirstLoad(ReleaseAfterFirstLoad&&) = delete;
    ReleaseAfterFirstLoad& operator=(ReleaseAfterFirstLoad&&) = delete;
    ~ReleaseAfterFirstLoad()
    {
        if (m_first && m_impl->KeptWhileLoading())
        {
            ReleaseKeptWhileLoading(m_impl);
        }
    }

private:
    TemplateImpl<CharT>* m_impl;
    bool m_first;
};

template<typename CharT>
struct FileStream;

template<>
struct FileStream<char>
{
    using Type = std::ifstream;
};

template<>
struct FileStream<wchar_t>
{
    using Type = std::wifstream;
};
} // namespace

template<typename CharT>
BasicTemplate<CharT>::BasicTemplate(TemplateEnv* env)
    : m_impl(std::make_shared<TemplateImpl<CharT>>(env))
{
}

// Out of line, not inline in the header: a MinGW DLL does not export an inline member of an
// explicitly instantiated class (docs/tasks/0715)
template<typename CharT>
BasicTemplate<CharT>::BasicTemplate()
    : BasicTemplate(nullptr)
{
}

template<typename CharT>
BasicTemplate<CharT>::~BasicTemplate() = default;

template<typename CharT>
BasicTemplate<CharT>& BasicTemplate<CharT>::operator=(const BasicTemplate& other)
{
    // Host code the first Load of this template calls may assign it: that Load still parses into
    // the template this lets go of (docs/tasks/0522)
    if (this != &other)
    {
        TemplateImpl<CharT>::KeepWhileLoading(m_impl);
        m_impl = other.m_impl;
    }
    return *this;
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::Load(StringViewType source, std::string name)
{
    auto* impl = GetImpl<CharT>(m_impl);
    if (impl->SourceTooLong(source.size()))
    {
        return ToResult(std::optional(impl->SourceTooLongError(name)));
    }
    if (LoadsInPlace<CharT>(m_impl))
    {
        const ReleaseAfterFirstLoad<CharT> release(impl);
        return ToResult(impl->Load(StringType(source), std::move(name)));
    }
    return LoadReplacing<CharT>(m_impl, source, std::move(name));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::Load(std::basic_istream<CharT>& stream, std::string name)
{
    StringType t;

    // 4 KiB a read: a buffer of 64 Ki characters (256 KiB wide) took most of a small thread stack (docs/tasks/0662)
    std::array<CharT, 0x1000 / sizeof(CharT)> buff{};
    while (stream.good() && !stream.eof())
    {
        stream.read(buff.data(), static_cast<std::streamsize>(buff.size()));
        const auto read = stream.gcount();
        if (read > 0)
        {
            t.append(buff.data(), static_cast<std::size_t>(read));
        }
        // Stops reading a source past maxTemplateSize. Looked up after each read: the stream's
        // buffer is host code, which may load this template again and replace what it held
        const auto* impl = GetImpl<CharT>(m_impl);
        if (impl->SourceTooLong(t.size()))
        {
            return ToResult(std::optional(impl->SourceTooLongError(name)));
        }
    }

    if (LoadsInPlace<CharT>(m_impl))
    {
        auto* impl = GetImpl<CharT>(m_impl);
        const ReleaseAfterFirstLoad<CharT> release(impl);
        return ToResult(impl->Load(std::move(t), std::move(name)));
    }
    return LoadReplacing<CharT>(m_impl, std::move(t), std::move(name));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::LoadFromFile(const std::string& fileName)
{
    typename FileStream<CharT>::Type file(fileName);

    if (!file.good())
    {
        typename BasicErrorInfo<CharT>::Data errorData;
        errorData.code = ErrorCode::FileNotFound;
        errorData.srcLoc.col = 1;
        errorData.srcLoc.line = 1;
        errorData.srcLoc.fileName = fileName;
        errorData.extraParams.emplace_back(fileName);
        return MakeUnexpected(BasicErrorInfo<CharT>(std::move(errorData)));
    }

    return Load(file, fileName);
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::Render(std::basic_ostream<CharT>& os, const ValuesMap& params) const
{
    StringType buffer;
    auto result = GetImpl<CharT>(m_impl)->Render(buffer, params);

    if (!result)
    {
        os.write(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    }

    return ToResult(std::move(result));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderGeneric(std::basic_ostream<CharT>& os, const GenericMap& params) const
{
    StringType buffer;
    auto result = GetImpl<CharT>(m_impl)->Render(buffer, params);

    if (!result)
    {
        os.write(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    }

    return ToResult(std::move(result));
}

template<typename CharT>
auto BasicTemplate<CharT>::RenderAsString(const ValuesMap& params) const -> Result<StringType, CharT>
{
    // Rendered into the returned object itself, one object on every path so that it is elided:
    // returning a separate buffer moves the string, and GCC may then call libstdc++'s out-of-line
    // move constructor (+15 Ir per render when an unrelated header change shifted its inlining, #642)
    Result<StringType, CharT> rendered;
    if (auto error = GetImpl<CharT>(m_impl)->Render(*rendered, params))
    {
        rendered = MakeUnexpected(std::move(*error));
    }
    return rendered;
}

template<typename CharT>
auto BasicTemplate<CharT>::RenderAsStringGeneric(const GenericMap& params) const -> Result<StringType, CharT>
{
    // Rendered into the returned object itself, one object on every path so that it is elided:
    // returning a separate buffer moves the string, and GCC may then call libstdc++'s out-of-line
    // move constructor (+15 Ir per render when an unrelated header change shifted its inlining, #642)
    Result<StringType, CharT> rendered;
    if (auto error = GetImpl<CharT>(m_impl)->Render(*rendered, params))
    {
        rendered = MakeUnexpected(std::move(*error));
    }
    return rendered;
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderTo(StringType& out, const ValuesMap& params) const
{
    TruncateOnError guard(out);
    return ToResult(guard.Done(GetImpl<CharT>(m_impl)->Render(out, params)));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderToGeneric(StringType& out, const GenericMap& params) const
{
    TruncateOnError guard(out);
    return ToResult(guard.Done(GetImpl<CharT>(m_impl)->Render(out, params)));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderTo(BasicOutputSink<CharT>& sink, const ValuesMap& params) const
{
    return ToResult(GetImpl<CharT>(m_impl)->Render(sink, params));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderToGeneric(BasicOutputSink<CharT>& sink, const GenericMap& params) const
{
    return ToResult(GetImpl<CharT>(m_impl)->Render(sink, params));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderTo(StringType& out, const ValuesMap& params, const RenderOptions& options) const
{
    TruncateOnError guard(out);
    return ToResult(guard.Done(GetImpl<CharT>(m_impl)->RenderWithOptions(out, params, options)));
}

template<typename CharT>
Result<void, CharT> BasicTemplate<CharT>::RenderTo(BasicOutputSink<CharT>& sink, const ValuesMap& params, const RenderOptions& options) const
{
    if (options.suspension)
    {
        // A Load of this object while the render is suspended must not free what it runs: nothing
        // keeps the replaced template for it then (RenderWorkspace::Retire, docs/tasks/0457)
        const auto impl = m_impl;
        return ToResult(GetImpl<CharT>(impl)->RenderWithOptions(sink, params, options));
    }
    return ToResult(GetImpl<CharT>(m_impl)->RenderWithOptions(sink, params, options));
}

template<typename CharT>
Result<GenericMap, CharT> BasicTemplate<CharT>::GetMetadata() const
{
    return GetImpl<CharT>(m_impl)->GetMetadata();
}

template<typename CharT>
Result<MetadataInfo<CharT>, CharT> BasicTemplate<CharT>::GetMetadataRaw() const
{
    return GetImpl<CharT>(m_impl)->GetMetadataRaw();
}

template<typename CharT>
Result<std::vector<std::string>, CharT> BasicTemplate<CharT>::FindUndeclaredVariables() const
{
    return GetImpl<CharT>(m_impl)->FindUndeclaredVariables();
}

template<typename CharT>
Result<std::vector<std::optional<std::string>>, CharT> BasicTemplate<CharT>::FindReferencedTemplates() const
{
    return GetImpl<CharT>(m_impl)->FindReferencedTemplates();
}

template<typename CharT>
Result<BasicTemplateModule<CharT>, CharT> BasicTemplate<CharT>::MakeModule(const ValuesMap& params) const
{
    return TemplateImpl<CharT>::MakeModule(std::static_pointer_cast<const TemplateImpl<CharT>>(m_impl), params);
}

template<typename CharT>
Result<BasicTemplateModule<CharT>, CharT> BasicTemplate<CharT>::MakeModule(const ValuesMap& params, const RenderOptions& options) const
{
    return TemplateImpl<CharT>::MakeModule(std::static_pointer_cast<const TemplateImpl<CharT>>(m_impl), params, &options);
}

template<typename CharT>
Result<BasicTemplateModule<CharT>, CharT> BasicTemplate<CharT>::MakeModule(const ValuesMap& params, const RenderOptions& options, const ModuleOptions& module) const
{
    return TemplateImpl<CharT>::MakeModule(std::static_pointer_cast<const TemplateImpl<CharT>>(m_impl), params, &options, &module);
}

template<typename CharT>
bool BasicTemplate<CharT>::IsEqual(const BasicTemplate& other) const
{
    return m_impl == other.m_impl;
}

bool ReleaseThreadCaches() noexcept
{
    if (!RenderWorkspace::ReleaseThisThread())
    {
        return false;
    }
    detail::ReleaseSuspensionPool();
    std::string().swap(detail::HtmlEscapeBuffer());
    return true;
}

#ifdef _MSC_VER
JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN
template class JINJA2CPP_EXPORT BasicTemplate<char>;
template class JINJA2CPP_EXPORT BasicTemplate<wchar_t>;
JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END
#else
// Exported by the explicit instantiation declarations in template.h (MinGW too)
template class BasicTemplate<char>;
template class BasicTemplate<wchar_t>;
#endif

} // namespace v2
} // namespace jinja2
