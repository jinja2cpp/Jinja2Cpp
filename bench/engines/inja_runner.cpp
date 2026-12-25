// inja (pantor/inja) behind engine_bench::Runner
#include "engine_runner.h"

#include <inja/inja.hpp>

namespace engine_bench
{
namespace
{
class InjaRunner : public Runner
{
public:
    explicit InjaRunner(const Case& c)
        : m_case(c)
    {
    }

    std::string Prepare() override
    {
        if (m_case.settings.value("autoescape", false))
        {
            return "no autoescape";
        }
        if (m_case.settings.value("wide", false))
        {
            return "no wide strings";
        }
        if (m_case.settings.value("transformers", false))
        {
            return "no transformers chat-template environment";
        }
        m_env.set_trim_blocks(m_case.settings.value("trim_blocks", false));
        m_env.set_lstrip_blocks(m_case.settings.value("lstrip_blocks", false));
        m_env.set_search_included_templates_in_files(false);
        for (const auto& [name, source] : m_case.includes)
        {
            m_env.include_template(name, m_env.parse(DropTrailingNewline(source)));
        }
        m_data = inja::json::parse(m_case.data.dump());
        m_source = DropTrailingNewline(m_case.injaSource.empty() ? m_case.source : m_case.injaSource);
        m_template = m_env.parse(m_source);
        return {};
    }
    void Load() override
    {
        const auto parsed = m_env.parse(m_source);
        KeepAlive(&parsed);
    }
    std::string Render() override { return m_env.render(m_template, m_data); }

private:
    const Case& m_case;
    inja::Environment m_env;
    inja::json m_data;
    std::string m_source;
    inja::Template m_template;
};
} // namespace

std::unique_ptr<Runner> MakeInjaRunner(const Case& c)
{
    return std::make_unique<InjaRunner>(c);
}
} // namespace engine_bench
