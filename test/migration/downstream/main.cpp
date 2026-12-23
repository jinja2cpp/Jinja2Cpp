// invoice_report: a small downstream application written against the Jinja2C++ 1.3.2 API
// (docs/tasks/0222). It was written for this repository and is MPL-2.0 like the rest of it; it
// copies no third-party application code, and models the extension points a 1.x application
// uses, as the 1.3.2 headers document them: Settings, Value methods, reflection, custom map and
// list accessors, user callables (one of them context-aware, one used as a filter), a custom
// filesystem handler next to MemoryFileSystem, error reporting and rendering.
//
// scripts/check_migration.py builds this file against an installed 1.3.2, migrates a copy with
// scripts/jinja2cpp_migrate.py plus the manual edits in manual.patch, and builds that against
// the installed 2.0 candidate. Do not modernise this file: the 1.x spellings are the point.
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/reflected_value.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

struct Customer
{
    std::string name;
    std::string email;
    int64_t id = 0;
    bool vip = false;
};

struct LineItem
{
    std::string sku;
    int64_t qty = 0;
    double price = 0;
};

namespace jinja2
{
template<>
struct TypeReflection<Customer> : TypeReflected<Customer>
{
    static auto& GetAccessors()
    {
        static std::unordered_map<std::string, FieldAccessor> accessors = {
            { "name", [](const Customer& c) { return jinja2::Reflect(c.name); } },
            { "email", [](const Customer& c) { return jinja2::Reflect(c.email); } },
            { "id", [](const Customer& c) { return jinja2::Reflect(c.id); } },
            { "vip", [](const Customer& c) { return jinja2::Reflect(c.vip); } },
        };
        return accessors;
    }
};

template<>
struct TypeReflection<LineItem> : TypeReflected<LineItem>
{
    static auto& GetAccessors()
    {
        static std::unordered_map<std::string, FieldAccessor> accessors = {
            { "sku", [](const LineItem& i) { return jinja2::Reflect(i.sku); } },
            { "qty", [](const LineItem& i) { return jinja2::Reflect(i.qty); } },
            { "price", [](const LineItem& i) { return jinja2::Reflect(i.price); } },
        };
        return accessors;
    }
};
} // namespace jinja2

namespace
{
// Application configuration exposed to templates as a read-only dictionary
class ConfigAccessor : public jinja2::IMapItemAccessor
{
public:
    explicit ConfigAccessor(std::map<std::string, std::string> values)
        : m_values(std::move(values))
    {
    }

    size_t GetSize() const override { return m_values.size(); }
    bool HasValue(const std::string& name) const override { return m_values.count(name) != 0; }
    jinja2::Value GetValueByName(const std::string& name) const override
    {
        auto p = m_values.find(name);
        if (p == m_values.end())
        {
            return jinja2::EmptyValue();
        }
        return p->second;
    }
    std::vector<std::string> GetKeys() const override
    {
        std::vector<std::string> keys;
        for (auto& kv : m_values)
        {
            keys.push_back(kv.first);
        }
        return keys;
    }
    bool IsEqual(const jinja2::IComparable& other) const override
    {
        auto* rhs = dynamic_cast<const ConfigAccessor*>(&other);
        return rhs && rhs->m_values == m_values;
    }

private:
    std::map<std::string, std::string> m_values;
};

// Payment due dates generated on demand: a list without storage, with an index and an enumerator
class DueDateList : public jinja2::IListItemAccessor
    , public jinja2::IIndexBasedAccessor
{
public:
    explicit DueDateList(int64_t count)
        : m_count(count)
    {
    }

    nonstd::optional<size_t> GetSize() const override { return static_cast<size_t>(m_count); }
    const jinja2::IIndexBasedAccessor* GetIndexer() const override { return this; }
    jinja2::Value GetItemByIndex(int64_t idx) const override { return Label(idx); }
    jinja2::ListEnumeratorPtr CreateEnumerator() const override { return MakeEnumerator<Enumerator>(m_count); }
    bool IsEqual(const jinja2::IComparable& other) const override
    {
        auto* rhs = dynamic_cast<const DueDateList*>(&other);
        return rhs && rhs->m_count == m_count;
    }

private:
    static jinja2::Value Label(int64_t idx) { return "day " + std::to_string(30 * (idx + 1)); }

    struct Enumerator : jinja2::IListEnumerator
    {
        explicit Enumerator(int64_t count, int64_t pos = -1)
            : count(count)
            , pos(pos)
        {
        }
        void Reset() override { pos = -1; }
        bool MoveNext() override { return ++pos < count; }
        jinja2::Value GetCurrent() const override { return Label(pos); }
        jinja2::ListEnumeratorPtr Clone() const override { return MakeEnumerator<Enumerator>(count, pos); }
        jinja2::ListEnumeratorPtr Move() override { return Clone(); }
        bool IsEqual(const jinja2::IComparable& other) const override
        {
            auto* rhs = dynamic_cast<const Enumerator*>(&other);
            return rhs && rhs->count == count && rhs->pos == pos;
        }

        int64_t count;
        int64_t pos;
    };

    int64_t m_count;
};

// Layouts come from the application's own resource table rather than from disk. The handler is
// registered for the "layouts/" prefix and receives the whole name, prefix included
class ResourceLoader : public jinja2::IFilesystemHandler
{
public:
    void Add(std::string name, std::string text) { m_files[std::move(name)] = std::move(text); }

    jinja2::CharFileStreamPtr OpenStream(const std::string& name) const override
    {
        auto p = m_files.find(name);
        if (p == m_files.end())
        {
            return jinja2::CharFileStreamPtr(nullptr, [](std::istream*) {});
        }
        return jinja2::CharFileStreamPtr(new std::istringstream(p->second), [](std::istream* s) { delete s; });
    }
    jinja2::WCharFileStreamPtr OpenWStream(const std::string&) const override
    {
        return jinja2::WCharFileStreamPtr(nullptr, [](std::wistream*) {});
    }
    nonstd::optional<std::chrono::system_clock::time_point> GetLastModificationDate(const std::string&) const override
    {
        return nonstd::optional<std::chrono::system_clock::time_point>();
    }
    bool IsEqual(const jinja2::IComparable& other) const override
    {
        auto* rhs = dynamic_cast<const ResourceLoader*>(&other);
        return rhs && rhs->m_files == m_files;
    }

private:
    std::map<std::string, std::string> m_files;
};

std::string ReadFile(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

jinja2::Settings MakeSettings()
{
    jinja2::Settings settings;
    settings.trimBlocks = true;
    settings.lstripBlocks = true;
    settings.extensions.Do = true;
    settings.jinja2CompatMode = jinja2::Jinja2CompatMode::None;
    settings.m_defaultMetadataType = "json";
    return settings;
}

// Formats an amount: registered as a global and used as `{{ x | money }}`, as 1.x allowed
jinja2::UserCallable MakeMoney()
{
    jinja2::UserCallable money;
    money.callable = [](const jinja2::UserCallableParams& params) -> jinja2::Value {
        const jinja2::Value& amount = params["value"];
        double v = amount.isEmpty() ? 0 : (amount.getPtr<double>() ? amount.get<double>() : static_cast<double>(amount.get<int64_t>()));
        std::ostringstream out;
        out.setf(std::ios::fixed);
        out.precision(2);
        const jinja2::Value& currency = params["currency"];
        out << v << " " << (currency.isString() ? currency.asString() : std::string("EUR"));
        return out.str();
    };
    money.argsInfo = { jinja2::ArgInfo{ "value", true }, jinja2::ArgInfo{ "currency", false, std::string("EUR") } };
    return money;
}

void Report(const std::string& title, const jinja2::Result<std::string>& result)
{
    std::cout << "== " << title << " ==\n";
    if (result)
    {
        std::cout << result.value() << "\n";
    }
    else
    {
        std::cout << "error: " << result.error().ToString() << "\n";
    }
}

void Render(jinja2::TemplateEnv& env, const std::string& title, const std::string& name, const jinja2::ValuesMap& params)
{
    auto tpl = env.LoadTemplate(name);
    if (!tpl)
    {
        Report(title, nonstd::expected<std::string, jinja2::ErrorInfo>(tpl.get_unexpected()));
        return;
    }
    Report(title, tpl.value().RenderAsString(params));
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "usage: invoice_report <templates directory>\n";
        return 2;
    }
    const std::string dir = argv[1];

    jinja2::TemplateEnv env;
    env.GetSettings() = MakeSettings();

    auto pages = std::make_shared<jinja2::MemoryFileSystem>();
    for (const char* name : { "invoice.j2", "macros.j2", "values.j2", "whitespace.j2", "format.j2", "scoping.j2", "syntax.j2", "blocks.j2" })
    {
        pages->AddFile(name, ReadFile(dir + "/" + name));
    }
    env.AddFilesystemHandler(std::string(), pages);

    auto layouts = std::make_shared<ResourceLoader>();
    for (const char* name : { "base.j2", "header.j2" })
    {
        layouts->Add(std::string("layouts/") + name, ReadFile(dir + "/" + name));
    }
    env.AddFilesystemHandler("layouts/", layouts);

    env.AddGlobal("money", MakeMoney());
    env.AddGlobal("config", jinja2::GenericMap([accessor = std::make_shared<ConfigAccessor>(std::map<std::string, std::string>{
                                                    { "company", "Acme Ltd" }, { "currency", "EUR" } })]() { return accessor.get(); }));

    // The context-aware callable reads the invoice number from the calling template's variables
    env.AddGlobal("reference", jinja2::MakeCallable(
                                   [](const jinja2::GenericMap& context, const std::string& prefix) {
                                       // Inside a render a string comes back as a string view: AsString takes either
                                       return prefix + "-" + jinja2::AsString(context.GetValueByName("number"));
                                   },
                                   jinja2::ArgInfo{ "*context" }, jinja2::ArgInfo{ "prefix", false, std::string("INV") }));

    Customer customer{ "Jane Doe", "jane@example.com", 42, true };
    std::vector<LineItem> items{ { "A-1", 2, 9.5 }, { "B-7", 1, 120 }, { "C-3", 3, 0.1 } };

    jinja2::ValuesMap params{
        { "number", "2024-0017" },
        { "customer", jinja2::Reflect(customer) },
        { "items", jinja2::Reflect(items) },
        { "due", jinja2::GenericList([list = std::make_shared<DueDateList>(3)]() { return list.get(); }) },
        { "note", jinja2::EmptyValue() },
        { "flag", true },
    };

    // Values the application reads back from the context it built
    const jinja2::Value& number = params["number"];
    std::cout << "== host values ==\n";
    std::cout << "number is string: " << number.isString() << ", " << number.asString() << "\n";
    std::cout << "note is empty: " << params["note"].isEmpty() << "\n";
    std::cout << "items is list: " << params["items"].isList() << ", customer is map: " << params["customer"].isMap() << "\n";
    std::cout << "metadata type: " << env.GetSettings().m_defaultMetadataType << "\n";

    Render(env, "invoice", "invoice.j2", params);
    Render(env, "values", "values.j2", params);
    Render(env, "whitespace", "whitespace.j2", params);
    Render(env, "format", "format.j2", params);
    Render(env, "scoping", "scoping.j2", params);
    Render(env, "syntax", "syntax.j2", params);
    Render(env, "blocks", "blocks.j2", params);
    return 0;
}
