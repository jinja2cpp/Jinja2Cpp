#include "cli.h"
#include "exact_json.h"
#include "lint.h"
#include "yaml.h"

#include <jinja2cpp/config.h>
#if JINJA2CPP_HAS_CHAT_TEMPLATES
#include <jinja2cpp/chat_template.h>
#endif
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/binding/nlohmann_json.h>
#include <jinja2cpp/json_adapter.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <system_error>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace jinja2::cli
{

std::filesystem::path PathFromUtf8(const std::string& text)
{
#ifdef _WIN32
    if (text.empty() || text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
    {
        return {};
    }
    const int length = static_cast<int>(text.size());
    // Not valid UTF-8: keep the bytes in the ANSI code page, as before
    const int count = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), length, nullptr, 0);
    if (count <= 0)
    {
        return std::filesystem::path(text);
    }
    std::wstring wide(static_cast<std::size_t>(count), L'\0');
    if (::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), length, wide.data(), count) != count)
    {
        return std::filesystem::path(text);
    }
    return std::filesystem::path(std::move(wide));
#else
    return std::filesystem::path(text);
#endif
}

std::string PathToUtf8(const std::filesystem::path& path)
{
#ifdef _WIN32
    const std::wstring wide = path.wstring();
    if (wide.empty() || wide.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
    {
        return {};
    }
    const int length = static_cast<int>(wide.size());
    const int count = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, nullptr, 0, nullptr, nullptr);
    if (count <= 0)
    {
        return path.string();
    }
    std::string text(static_cast<std::size_t>(count), '\0');
    if (::WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, text.data(), count, nullptr, nullptr) != count)
    {
        return path.string();
    }
    return text;
#else
    return path.string();
#endif
}

namespace
{

constexpr std::string_view kUsage =
    R"(Usage:
  jinja2cpp render TEMPLATE [options]
  jinja2cpp check TEMPLATE... [options]
  jinja2cpp --help | --version

render: renders TEMPLATE ('-' reads it from standard input) and writes the output.
  --data FILE        Top-level params from a JSON file ('-' is standard input), or from a YAML
                     file named *.yaml or *.yml (PyYAML's rules, see docs/cli.md)
  --data-format F    json or yaml: how --data is read (the default goes by the file name; standard
                     input and other names are JSON)
  --set KEY=VALUE    A string param; given after --data it wins; may be repeated
  -o, --output FILE  Write the output to FILE instead of standard output
  --chat FILE        Chat template mode (Hugging Face chat templates, see docs/chat-templates.md):
                     FILE is a JSON array of messages, or a JSON object of params
  --add-generation-prompt
                     With --chat: pass add_generation_prompt=true
  --strict           Using an undefined variable is an error (Jinja2 StrictUndefined)
  --autoescape       Escape HTML in the output
  --untrusted        Limits for templates that others write (UntrustedSettings, read-only
                     containers, escaping on). Includes always load from under the
                     template's own directory
  --extension NAME   Enable do, loopcontrols or i18n; may be repeated

check: parses each template and reports syntax errors with their location, unknown filters and
  tests, undeclared variables and includes that are not found next to the template.
  --format text|json Report format (default text); json is meant for editors and CI
  --data FILE        Names of its top-level keys count as declared variables
  --data-format F    json or yaml, as for render
  --var NAME         Declare a variable; may be repeated
  --chat             Check as a chat template (declares messages, tools, documents,
                     add_generation_prompt, bos_token and eos_token)
  --strict           Undeclared variables are errors, not warnings
  --extension NAME   As in render

Exit status: 0 success, 1 a template failed or check found an error, 2 usage or file error.
)";

struct Options
{
    std::string command;
    std::vector<std::string> templates;
    std::string dataFile;
    std::string dataFormat; // "yaml", "json" or empty: by the file name
    std::vector<std::pair<std::string, std::string>> sets;
    std::vector<std::string> vars;
    std::string outputFile;
    std::string chatFile;
    std::string format = "text";
    bool chat = false;
    bool addGenerationPrompt = false;
    bool strict = false;
    bool autoescape = false;
    bool untrusted = false;
    std::set<std::string> extensions;
};

struct UsageError
{
    std::string message;
};

std::string DescribeError(const ErrorInfo& error)
{
    return error.ToString();
}

// An option and the commands it belongs to
struct OptionSpec
{
    std::string_view name;
    bool takesValue;
    bool inRender;
    bool inCheck;
};

constexpr OptionSpec kOptions[] = {
    { "--data", true, true, true },
    { "--data-format", true, true, true },
    { "--strict", false, true, true },
    { "--extension", true, true, true },
    { "--set", true, true, false },
    { "-o", true, true, false },
    { "--output", true, true, false },
    { "--chat", true, true, false }, // render: the file of messages
    { "--add-generation-prompt", false, true, false },
    { "--autoescape", false, true, false },
    { "--untrusted", false, true, false },
    { "--chat", false, false, true }, // check: the preset alone
    { "--var", true, false, true },
    { "--format", true, false, true },
};

const OptionSpec* FindOption(std::string_view name, bool render)
{
    for (const OptionSpec& spec : kOptions)
    {
        if (spec.name == name && (render ? spec.inRender : spec.inCheck))
        {
            return &spec;
        }
    }
    return nullptr;
}

// The chat preset, when the library has it (JINJA2CPP_WITH_CHAT_TEMPLATES)
bool ConfigureChat([[maybe_unused]] TemplateEnv& env, [[maybe_unused]] std::ostream& err)
{
#if JINJA2CPP_HAS_CHAT_TEMPLATES
    ConfigureForChatTemplates(env);
    return true;
#else
    (void)env;
    err << "jinja2cpp: this build has no chat templates (JINJA2CPP_WITH_CHAT_TEMPLATES=OFF)\n";
    return false;
#endif
}

void ApplyOption(Options& opts, const std::string& name, const std::string& value)
{
    if (name == "--data")
    {
        opts.dataFile = value;
    }
    else if (name == "--data-format")
    {
        if (value != "json" && value != "yaml")
        {
            throw UsageError{ "unknown data format '" + value + "' (json, yaml)" };
        }
        opts.dataFormat = value;
    }
    else if (name == "--strict")
    {
        opts.strict = true;
    }
    else if (name == "--extension")
    {
        if (value != "do" && value != "loopcontrols" && value != "i18n")
        {
            throw UsageError{ "unknown extension '" + value + "' (do, loopcontrols, i18n)" };
        }
        opts.extensions.insert(value);
    }
    else if (name == "--set")
    {
        const auto eq = value.find('=');
        if (eq == std::string::npos || eq == 0)
        {
            throw UsageError{ "--set takes KEY=VALUE, got '" + value + "'" };
        }
        opts.sets.emplace_back(value.substr(0, eq), value.substr(eq + 1));
    }
    else if (name == "-o" || name == "--output")
    {
        opts.outputFile = value;
    }
    else if (name == "--chat")
    {
        opts.chat = true;
        opts.chatFile = value;
    }
    else if (name == "--add-generation-prompt")
    {
        opts.addGenerationPrompt = true;
    }
    else if (name == "--autoescape")
    {
        opts.autoescape = true;
    }
    else if (name == "--untrusted")
    {
        opts.untrusted = true;
    }
    else if (name == "--var")
    {
        opts.vars.push_back(value);
    }
    else if (name == "--format")
    {
        if (value != "text" && value != "json")
        {
            throw UsageError{ "--format is text or json, not '" + value + "'" };
        }
        opts.format = value;
    }
}

Options ParseArgs(const std::vector<std::string>& args)
{
    Options opts;
    opts.command = args[0];
    const bool render = opts.command == "render";
    bool onlyPositional = false;
    for (std::size_t i = 1; i < args.size(); ++i)
    {
        const std::string& arg = args[i];
        if (onlyPositional || arg == "-" || arg.rfind('-', 0) != 0)
        {
            opts.templates.push_back(arg);
        }
        else if (arg == "--")
        {
            onlyPositional = true;
        }
        else
        {
            // `--name=value` or `--name value`
            const auto eq = arg.rfind("--", 0) == 0 ? arg.find('=') : std::string::npos;
            const std::string name = arg.substr(0, eq);
            const OptionSpec* spec = FindOption(name, render);
            if (!spec)
            {
                throw UsageError{ "unknown option '" + arg + "' for " + opts.command };
            }
            std::string value;
            if (spec->takesValue && eq != std::string::npos)
            {
                value = arg.substr(eq + 1);
            }
            else if (spec->takesValue && i + 1 < args.size())
            {
                value = args[++i];
            }
            else if (spec->takesValue)
            {
                throw UsageError{ "option " + name + " needs a value" };
            }
            else if (eq != std::string::npos)
            {
                throw UsageError{ "option " + name + " takes no value" };
            }
            if (spec->takesValue && value.empty())
            {
                throw UsageError{ "option " + name + " needs a non-empty value" };
            }
            ApplyOption(opts, name, value);
        }
    }
    if (render && opts.templates.size() != 1)
    {
        throw UsageError{ "render takes exactly one TEMPLATE" };
    }
    if (!render && opts.templates.empty())
    {
        throw UsageError{ "check takes at least one TEMPLATE" };
    }
    return opts;
}

// Reads a file, or standard input for `-`
std::optional<std::string> ReadAll(const std::string& path, std::istream& in, std::ostream& err)
{
    if (path == "-")
    {
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    const std::filesystem::path file_path = PathFromUtf8(path);
    std::error_code ec;
    std::ifstream file(file_path, std::ios::binary);
    if (!file || std::filesystem::is_directory(file_path, ec))
    {
        err << "jinja2cpp: cannot read '" << path << "'\n";
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

bool HasSuffixNoCase(std::string text, std::string_view suffix)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// A JSON file as a document (a YAML file, by its name, is read as the JSON it converts to); prints the
// reason and gives nullopt when it cannot be had
// `format` is the --data-format value: "yaml" or "json" decide, "" goes by the file name
std::optional<tools::ExactJson> ReadJson(const std::string& path, std::istream& in, std::ostream& err, const std::string& format = std::string())
{
    auto text = ReadAll(path, in, err);
    if (!text)
    {
        return std::nullopt;
    }
    if (format == "yaml" || (format.empty() && (HasSuffixNoCase(path, ".yaml") || HasSuffixNoCase(path, ".yml"))))
    {
        std::string reason;
        auto doc = ParseYaml(*text, reason);
        if (!doc)
        {
            err << "jinja2cpp: " << path << ": " << reason << '\n';
        }
        return doc;
    }
    std::optional<tools::ExactJson> doc{ std::in_place };
    std::string reason;
    if (!tools::ParseExactJson(*text, *doc, reason))
    {
        err << "jinja2cpp: " << path << ": " << reason << '\n';
        return std::nullopt;
    }
    return doc;
}

// The top-level keys of a JSON object as params
std::optional<ValuesMap> ToParams(tools::ExactJson& doc, const std::string& path, std::ostream& err)
{
    if (!doc.is_object())
    {
        err << "jinja2cpp: " << path << ": the top level must be a JSON object of params\n";
        return std::nullopt;
    }
    ValuesMap params;
    for (auto it = doc.begin(); it != doc.end(); ++it)
    {
        auto value = jinja2::ToValue(it.value());
        if (!value)
        {
            err << "jinja2cpp: " << path << ": " << DescribeError(value.error()) << '\n';
            return std::nullopt;
        }
        params[it.key()] = std::move(*value);
    }
    return params;
}

void ApplyExtensions(Settings& settings, const std::set<std::string>& extensions)
{
    settings.extensions.doStatement = extensions.count("do") != 0;
    settings.extensions.loopControls = extensions.count("loopcontrols") != 0;
    settings.extensions.i18n = extensions.count("i18n") != 0;
}

// The directory a template's includes are looked up in, and its name there
std::pair<std::string, std::string> SplitPath(const std::string& path)
{
    const std::filesystem::path p = PathFromUtf8(path);
    std::string dir = p.has_parent_path() ? PathToUtf8(p.parent_path()) : std::string(".");
    return { std::move(dir), PathToUtf8(p.filename()) };
}

// The params of a render: the --data file, the --chat file, then the --set strings. Prints the reason and gives nullopt
// when one cannot be had
std::optional<ValuesMap> BuildParams(const Options& opts, std::istream& in, std::ostream& err)
{
    ValuesMap params;
    if (!opts.dataFile.empty())
    {
        auto doc = ReadJson(opts.dataFile, in, err, opts.dataFormat);
        auto data = doc ? ToParams(*doc, opts.dataFile, err) : std::nullopt;
        if (!data)
        {
            return std::nullopt;
        }
        params = std::move(*data);
    }
    if (!opts.chatFile.empty())
    {
        auto doc = ReadJson(opts.chatFile, in, err);
        if (doc && doc->is_array())
        {
            tools::ExactJson wrapped = tools::ExactJson::object();
            wrapped["messages"] = std::move(*doc);
            *doc = std::move(wrapped);
        }
        auto chat = doc ? ToParams(*doc, opts.chatFile, err) : std::nullopt;
        if (!chat)
        {
            return std::nullopt;
        }
        for (auto& [key, value] : *chat)
        {
            params[key] = std::move(value);
        }
        if (opts.addGenerationPrompt)
        {
            params["add_generation_prompt"] = Value(true);
        }
    }
    for (const auto& [key, value] : opts.sets)
    {
        params[key] = Value(value);
    }
    return params;
}

Settings RenderSettings(const Options& opts)
{
    Settings settings = opts.untrusted ? UntrustedSettings() : Settings();
    if (opts.untrusted)
    {
        settings.immutableContainers = true;
    }
    if (opts.strict)
    {
        settings.undefinedPolicy = UndefinedPolicy::Strict;
    }
    if (opts.autoescape)
    {
        settings.autoescape = true;
    }
    ApplyExtensions(settings, opts.extensions);
    return settings;
}

// Writes the output to standard output or to the file, which a failed render never touches
int WriteOutput(const Options& opts, const std::string& text, std::ostream& out, std::ostream& err)
{
    if (opts.outputFile.empty() || opts.outputFile == "-")
    {
        out << text;
        out.flush();
        return out ? ExitOk : ExitUsage;
    }
    std::ofstream file(PathFromUtf8(opts.outputFile), std::ios::binary | std::ios::trunc);
    file << text;
    file.close();
    if (!file)
    {
        err << "jinja2cpp: cannot write '" << opts.outputFile << "'\n";
        return ExitUsage;
    }
    return ExitOk;
}

int RunRender(const Options& opts, std::istream& in, std::ostream& out, std::ostream& err)
{
    const std::string& templatePath = opts.templates[0];
    const bool stdinTemplate = templatePath == "-";
    if ((stdinTemplate && (opts.dataFile == "-" || opts.chatFile == "-")) || (opts.dataFile == "-" && opts.chatFile == "-"))
    {
        err << "jinja2cpp: standard input can be read once: by the template, --data or --chat\n";
        return ExitUsage;
    }

    auto params = BuildParams(opts, in, err);
    if (!params)
    {
        return ExitUsage;
    }
    std::optional<std::string> source;
    if (stdinTemplate)
    {
        source = ReadAll(templatePath, in, err);
        if (!source)
        {
            return ExitUsage;
        }
    }

    TemplateEnv env;
    env.SetSettings(RenderSettings(opts));
    if (opts.chat)
    {
        if (!ConfigureChat(env, err))
        {
            return ExitUsage;
        }
        if (opts.autoescape || opts.untrusted)
        {
            // The preset turns escaping off; what the command line asked for wins
            Settings configured = std::as_const(env).GetSettings();
            configured.autoescape = true;
            env.SetSettings(configured);
        }
    }
    const auto [dir, name] = stdinTemplate ? std::pair<std::string, std::string>{ ".", "" } : SplitPath(templatePath);
    env.AddFilesystemHandler(std::string(), std::make_shared<ConfinedFileSystem>(dir));

    auto tpl = source ? env.FromString(*source, "<stdin>") : env.LoadTemplate(name);
    if (!tpl)
    {
        if (tpl.error().GetCode() == ErrorCode::FileNotFound)
        {
            // The engine's text names the file as the loader got it, and no location
            err << "jinja2cpp: cannot read template '" << templatePath << "'\n";
            return ExitUsage;
        }
        err << DescribeError(tpl.error()) << '\n';
        return ExitFailure;
    }
    auto rendered = tpl->RenderAsString(*params);
    if (!rendered)
    {
        err << DescribeError(rendered.error()) << '\n';
        return ExitFailure;
    }
    return WriteOutput(opts, *rendered, out, err);
}

struct Finding
{
    std::string severity; // "error" or "warning"
    std::string kind;     // syntax, undeclared_variable, missing_template, ...
    std::string message;
    std::string name; // the variable or template the finding is about
    unsigned line = 0;
    unsigned column = 0;
    int code = 0;
};

struct FileReport
{
    std::string file;
    std::vector<Finding> findings;

    [[nodiscard]] bool HasErrors() const
    {
        return std::any_of(findings.begin(), findings.end(), [](const Finding& f) { return f.severity == "error"; });
    }
};

// The first line of an error's text without the `file:line:col: error: ` the engine puts in front of it
// (once or, for a template that failed in a nested load, repeated): the location is a field of its own
std::string ShortMessage(const ErrorInfo& error)
{
    std::string message = DescribeError(error);
    message = message.substr(0, message.find('\n'));
    const SourceLocation& loc = error.GetErrorLocation();
    const std::string prefix = loc.fileName + ':' + std::to_string(loc.line) + ':' + std::to_string(loc.col) + ": error: ";
    while (message.rfind(prefix, 0) == 0)
    {
        message.erase(0, prefix.size());
    }
    return message;
}

Finding FromError(const ErrorInfo& error)
{
    Finding f;
    f.severity = "error";
    // A problem in the template's text has a location; a failure to get at it (a file, memory) has none
    f.kind = error.GetErrorLocation().line != 0 ? "syntax" : "load";
    f.message = ShortMessage(error);
    f.line = error.GetErrorLocation().line;
    f.column = error.GetErrorLocation().col;
    f.code = static_cast<int>(error.GetCode());
    return f;
}

// An unknown filter or test is an error at load, except in a condition: Jinja2 and Jinja2C++ load
// `{% if x|nosuch %}` and fail only if the condition is evaluated. The names of the source are
// probed one by one in a template of their own, where each is outside any condition.
void LintFilterAndTestNames(const std::string& source, const Options& opts, TemplateEnv& env, FileReport& report)
{
    std::set<std::pair<bool, std::string>> unknown;
    std::set<std::pair<bool, std::string>> known;
    for (const NameUse& use : ScanFilterAndTestNames(source))
    {
        const auto key = std::make_pair(use.isTest, use.name);
        const ErrorCode missing = use.isTest ? ErrorCode::UnknownTest : ErrorCode::UnknownFilter;
        if (known.count(key) == 0 && unknown.count(key) == 0)
        {
            Template probe(&env);
            const std::string text = use.isTest ? "{% set probe = 1 is " + use.name + " %}" : "{% set probe = 1|" + use.name + " %}";
            const auto loaded = probe.Load(text, "<probe>");
            (!loaded && loaded.error().GetCode() == missing ? unknown : known).insert(key);
        }
        if (unknown.count(key) != 0)
        {
            Finding f;
            f.severity = opts.strict ? "error" : "warning";
            f.kind = "unknown_filter_or_test";
            f.name = use.name;
            f.message = std::string("no ") + (use.isTest ? "test" : "filter") + " named '" + use.name + "' (it fails when its condition is evaluated)";
            f.line = use.line;
            f.column = use.column;
            f.code = static_cast<int>(missing);
            report.findings.push_back(std::move(f));
        }
    }
}

FileReport CheckFile(const std::string& path, const Options& opts, const std::set<std::string>& declared, std::istream& in, std::ostream& err, bool& readFailed)
{
    FileReport report;
    report.file = path == "-" ? std::string("<stdin>") : path;
    auto source = ReadAll(path, in, err);
    if (!source)
    {
        readFailed = true;
        return report;
    }
    Settings settings;
    ApplyExtensions(settings, opts.extensions);
    TemplateEnv env;
    env.SetSettings(settings);
    if (opts.chat && !ConfigureChat(env, err))
    {
        readFailed = true;
        return report;
    }
    Template tpl(&env);
    if (auto loaded = tpl.Load(*source, path == "-" ? std::string("<stdin>") : path); !loaded)
    {
        report.findings.push_back(FromError(loaded.error()));
        return report;
    }
    LintFilterAndTestNames(*source, opts, env, report);
    if (auto undeclared = tpl.FindUndeclaredVariables())
    {
        for (const std::string& var : *undeclared)
        {
            if (declared.count(var) != 0)
            {
                continue;
            }
            Finding f;
            f.severity = opts.strict ? "error" : "warning";
            f.kind = "undeclared_variable";
            f.name = var;
            f.message = "undeclared variable '" + var + "'";
            report.findings.push_back(std::move(f));
        }
    }
    if (path != "-")
    {
        if (auto referenced = tpl.FindReferencedTemplates())
        {
            const ConfinedFileSystem fs(SplitPath(path).first);
            for (const auto& ref : *referenced)
            {
                if (ref && !fs.OpenStream(*ref))
                {
                    Finding f;
                    f.severity = "warning";
                    f.kind = "missing_template";
                    f.name = *ref;
                    f.message = "template '" + *ref + "' is not found next to " + path;
                    report.findings.push_back(std::move(f));
                }
            }
        }
    }
    return report;
}

void PrintText(const std::vector<FileReport>& reports, std::ostream& out)
{
    for (const FileReport& report : reports)
    {
        for (const Finding& f : report.findings)
        {
            out << report.file;
            if (f.line != 0)
            {
                out << ':' << f.line << ':' << f.column;
            }
            out << ": " << f.severity << ": " << f.message << '\n';
        }
    }
}

void PrintJson(const std::vector<FileReport>& reports, bool ok, std::ostream& out)
{
    nlohmann::ordered_json doc;
    doc["ok"] = ok;
    auto& files = doc["files"] = nlohmann::ordered_json::array();
    for (const FileReport& report : reports)
    {
        nlohmann::ordered_json file;
        file["file"] = report.file;
        file["ok"] = !report.HasErrors();
        auto& findings = file["findings"] = nlohmann::ordered_json::array();
        for (const Finding& f : report.findings)
        {
            nlohmann::ordered_json item;
            item["severity"] = f.severity;
            item["kind"] = f.kind;
            item["message"] = f.message;
            if (!f.name.empty())
            {
                item["name"] = f.name;
            }
            if (f.line != 0)
            {
                item["line"] = f.line;
                item["column"] = f.column;
            }
            if (f.code != 0)
            {
                item["code"] = f.code;
            }
            findings.push_back(std::move(item));
        }
        files.push_back(std::move(file));
    }
    // Invalid UTF-8 in a message (a template's own text) must not stop the report
    out << doc.dump(2, ' ', false, nlohmann::ordered_json::error_handler_t::replace) << '\n';
}

int RunCheck(const Options& opts, std::istream& in, std::ostream& out, std::ostream& err)
{
    std::set<std::string> declared(opts.vars.begin(), opts.vars.end());
    if (opts.chat)
    {
        declared.insert({ "messages", "tools", "documents", "add_generation_prompt", "bos_token", "eos_token" });
    }
    if (!opts.dataFile.empty())
    {
        auto doc = ReadJson(opts.dataFile, in, err, opts.dataFormat);
        if (!doc)
        {
            return ExitUsage;
        }
        if (!doc->is_object())
        {
            err << "jinja2cpp: " << opts.dataFile << ": the top level must be a JSON object of params\n";
            return ExitUsage;
        }
        for (auto it = doc->begin(); it != doc->end(); ++it)
        {
            declared.insert(it.key());
        }
    }

    const auto stdinReaders = static_cast<std::size_t>(std::count(opts.templates.begin(), opts.templates.end(), "-")) + (opts.dataFile == "-" ? 1U : 0U);
    if (stdinReaders > 1)
    {
        err << "jinja2cpp: standard input can be read once: by one template or --data\n";
        return ExitUsage;
    }

    std::vector<FileReport> reports;
    bool readFailed = false;
    bool anyError = false;
    for (const std::string& path : opts.templates)
    {
        reports.push_back(CheckFile(path, opts, declared, in, err, readFailed));
        anyError = anyError || reports.back().HasErrors();
    }
    if (readFailed)
    {
        return ExitUsage;
    }
    if (opts.format == "json")
    {
        PrintJson(reports, !anyError, out);
    }
    else
    {
        PrintText(reports, out);
    }
    return anyError ? ExitFailure : ExitOk;
}

} // namespace

int Run(const std::vector<std::string>& args, std::istream& in, std::ostream& out, std::ostream& err)
{
    if (args.empty())
    {
        err << kUsage;
        return ExitUsage;
    }
    if (args[0] == "--help" || args[0] == "-h" || args[0] == "help")
    {
        out << kUsage;
        return ExitOk;
    }
    if (args[0] == "--version" || args[0] == "version")
    {
        out << "jinja2cpp " << JINJA2CPP_VERSION_STRING << '\n';
        return ExitOk;
    }
    if (args[0] != "render" && args[0] != "check")
    {
        err << "jinja2cpp: unknown command '" << args[0] << "'\n\n"
            << kUsage;
        return ExitUsage;
    }
    try
    {
        const Options opts = ParseArgs(args);
        return opts.command == "render" ? RunRender(opts, in, out, err) : RunCheck(opts, in, out, err);
    }
    catch (const UsageError& e)
    {
        err << "jinja2cpp: " << e.message << '\n';
        return ExitUsage;
    }
    catch (const std::exception& e)
    {
        err << "jinja2cpp: " << e.what() << '\n';
        return ExitFailure;
    }
}

} // namespace jinja2::cli
