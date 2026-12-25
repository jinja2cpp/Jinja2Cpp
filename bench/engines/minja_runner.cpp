// minja (ochafik/minja, the engine llama.cpp used before common/jinja) behind engine_bench::Runner
#include "engine_runner.h"

#include <minja/minja.hpp>

namespace engine_bench
{
namespace
{
class MinjaRunner : public Runner
{
public:
    explicit MinjaRunner(const Case& c)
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
        if (!m_case.includes.empty())
        {
            return "no include, import or extends";
        }
        m_options.trim_blocks = m_case.settings.value("trim_blocks", false);
        m_options.lstrip_blocks = m_case.settings.value("lstrip_blocks", false);
        m_options.keep_trailing_newline = false;
        m_template = minja::Parser::parse(m_case.source, m_options);
        // Arrays and objects in a minja::Value are shared: built once, as the data is for the
        // other engines. Each render gets a fresh child scope, so `set` does not leak into
        // the next render. Keys go in sorted (through nlohmann::json): minja's tojson keeps
        // insertion order where Jinja2's sorts, and with sorted data the two agree.
        m_globals = minja::Context::make(minja::Value(Json(nlohmann::json(m_case.data))));
        return {};
    }
    void Load() override
    {
        const auto parsed = minja::Parser::parse(m_case.source, m_options);
        KeepAlive(&parsed);
    }
    std::string Render() override { return m_template->render(minja::Context::make(minja::Value::object(), m_globals)); }

private:
    const Case& m_case;
    minja::Options m_options{};
    std::shared_ptr<minja::TemplateNode> m_template;
    std::shared_ptr<minja::Context> m_globals;
};
} // namespace

std::unique_ptr<Runner> MakeMinjaRunner(const Case& c)
{
    return std::make_unique<MinjaRunner>(c);
}
} // namespace engine_bench
