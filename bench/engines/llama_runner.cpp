// llama.cpp's own engine, common/jinja (docs/tasks/0613), behind engine_bench::Runner.
// Built from the six sources under common/jinja at a pinned release; it needs nothing else of
// llama.cpp. The data goes in through global_from_json with mark_input=true, as llama.cpp's
// server marks request text, so Render pays for its injection defence.
#include "engine_runner.h"

#include "jinja/lexer.h"
#include "jinja/parser.h"
#include "jinja/runtime.h"
#include "jinja/value.h"

#include <memory>
#include <stdexcept>

namespace engine_bench
{
namespace
{
class LlamaRunner : public Runner
{
public:
    explicit LlamaRunner(const Case& c)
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
        if (!m_case.includes.empty())
        {
            return "no include, import or extends";
        }
        m_program = std::make_unique<jinja::program>(Parse());
        // The data is converted once, like the other engines' data; Render copies the scope
        m_globals = std::make_unique<jinja::context>(m_case.source);
        jinja::global_from_json(*m_globals, m_case.data, true);
        return {};
    }
    void Load() override
    {
        const auto parsed = Parse();
        KeepAlive(&parsed);
    }
    std::string Render() override
    {
        jinja::context ctx(*m_globals);
        jinja::runtime runtime(ctx);
        const jinja::value result = runtime.execute(*m_program);
        auto parts = runtime.gather_string_parts(result);
        return parts->as_string().str();
    }

private:
    jinja::program Parse() const
    {
        jinja::lexer lexer;
        auto tokens = lexer.tokenize(m_case.source);
        return jinja::parse_from_tokens(tokens);
    }

    const Case& m_case;
    std::unique_ptr<jinja::program> m_program;
    std::unique_ptr<jinja::context> m_globals;
};
} // namespace

std::unique_ptr<Runner> MakeLlamaRunner(const Case& c)
{
    return std::make_unique<LlamaRunner>(c);
}
} // namespace engine_bench
