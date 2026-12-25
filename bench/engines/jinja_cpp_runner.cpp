// wangzhaode/jinja.cpp (single header, C++11; MNN ships a copy as tokenizer/jinja.hpp),
// docs/tasks/0613, behind engine_bench::Runner.
// Its namespace is renamed for this translation unit so it cannot collide with llama.cpp's
// `jinja::` at link time. The header is C++11 and its own make_unique is ambiguous with
// std::make_unique from C++14 on, so this file is built as C++11 (bench/CMakeLists.txt) and
// uses no later feature.
#include "engine_runner.h"

#define jinja jinja_cpp_wangzhaode
#include <jinja.hpp>
#undef jinja

namespace engine_bench
{
namespace
{
namespace upstream = jinja_cpp_wangzhaode;

class JinjaCppRunner : public Runner
{
public:
    explicit JinjaCppRunner(const Case& c)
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
        m_template.reset(new upstream::Template(m_case.source));
        m_data = upstream::json::parse(m_case.data.dump());
        return {};
    }
    void Load() override
    {
        upstream::Template parsed(m_case.source);
        KeepAlive(&parsed);
    }
    std::string Render() override { return m_template->render(m_data); }

private:
    const Case& m_case;
    std::unique_ptr<upstream::Template> m_template;
    upstream::json m_data;
};
} // namespace

std::unique_ptr<Runner> MakeJinjaCppRunner(const Case& c)
{
    return std::unique_ptr<Runner>(new JinjaCppRunner(c));
}
} // namespace engine_bench
