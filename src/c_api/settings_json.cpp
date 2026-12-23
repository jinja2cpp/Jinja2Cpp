#include "handles.h"

#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
namespace
{
// Where a value is in the document, for the errors about it
using Path = std::string;

[[noreturn]] void Fail(std::string message, const Path& path)
{
    throw SettingsError{ std::move(message), path };
}

void Read(const Value& value, const Path& path, bool& out)
{
    if (!value.IsBool())
    {
        Fail("expected true or false", path);
    }
    out = value.AsBool();
}

void Read(const Value& value, const Path& path, std::string& out)
{
    if (!value.IsString())
    {
        Fail("expected a string", path);
    }
    out = value.AsString();
}

template<typename Int>
void ReadInteger(const Value& value, const Path& path, std::int64_t lowest, Int& out)
{
    if (!value.IsInt())
    {
        Fail("expected an integer", path);
    }
    const std::int64_t number = value.AsInt();
    bool fits = number >= lowest;
    if constexpr (sizeof(Int) < sizeof(std::int64_t))
    {
        fits = fits && number <= static_cast<std::int64_t>(std::numeric_limits<Int>::max());
    }
    if (!fits)
    {
        Fail("the integer is out of range", path);
    }
    out = static_cast<Int>(number);
}

void Read(const Value& value, const Path& path, int& out)
{
    ReadInteger(value, path, std::numeric_limits<int>::min(), out);
}

void Read(const Value& value, const Path& path, std::uint32_t& out)
{
    ReadInteger(value, path, 0, out);
}

void Read(const Value& value, const Path& path, std::uint64_t& out)
{
    ReadInteger(value, path, 0, out);
}

void Read(const Value& value, const Path& path, std::chrono::milliseconds& out)
{
    std::int64_t count = 0;
    ReadInteger(value, path, 0, count);
    out = std::chrono::milliseconds(count);
}

void Read(const Value& value, const Path& path, std::vector<std::string>& out)
{
    const ValuesList* list = nullptr;
    if (!value.AsList(list))
    {
        Fail("expected an array of strings", path);
    }
    std::vector<std::string> result(list->size());
    for (std::size_t i = 0; i != result.size(); ++i)
    {
        Read((*list)[i], path + '[' + std::to_string(i) + ']', result[i]);
    }
    out = std::move(result);
}

// A setting whose C++ type is an enum: one of `names`
template<typename Enum>
struct EnumName
{
    std::string_view name;
    Enum value;
};

template<typename Enum, std::size_t N>
void ReadEnum(const Value& value, const Path& path, const EnumName<Enum> (&names)[N], Enum& out) // NOLINT(modernize-avoid-c-arrays): deduces the size of a braced table
{
    std::string text;
    Read(value, path, text);
    for (const auto& entry : names)
    {
        if (text == entry.name)
        {
            out = entry.value;
            return;
        }
    }
    std::string expected = "expected";
    for (const auto& entry : names)
    {
        expected += &entry == &names[0] ? " \"" : ", \"";
        expected += entry.name;
        expected += '"';
    }
    Fail(std::move(expected), path);
}

void Read(const Value& value, const Path& path, UndefinedPolicy& out)
{
    static constexpr EnumName<UndefinedPolicy> names[] = { { "default", UndefinedPolicy::Default },
                                                           { "strict", UndefinedPolicy::Strict },
                                                           { "chainable", UndefinedPolicy::Chainable },
                                                           { "debug", UndefinedPolicy::Debug } };
    ReadEnum(value, path, names, out);
}

void Read(const Value& value, const Path& path, TemplateLookup& out)
{
    static constexpr EnumName<TemplateLookup> names[] = { { "oncePerRender", TemplateLookup::OncePerRender },
                                                          { "everyUse", TemplateLookup::EveryUse } };
    ReadEnum(value, path, names, out);
}

// One key of an object and the member it sets
template<typename Object>
struct Field
{
    std::string_view name;
    void (*read)(const Value& value, const Path& path, Object& object);
};

// Declared before ReadMember, which must find them
void Read(const Value& value, const Path& path, Settings::Extensions& out);
void Read(const Value& value, const Path& path, Settings::Limits& out);
void Read(const Value& value, const Path& path, AutoescapeSelector& out);

template<auto member, typename Object>
void ReadMember(const Value& value, const Path& path, Object& object)
{
    Read(value, path, object.*member);
}

template<typename Object, std::size_t N>
void ReadFields(const ValuesMap& json, const Path& path, const Field<Object> (&fields)[N], Object& object) // NOLINT(modernize-avoid-c-arrays): deduces the size of a table
{
    for (const auto& [key, value] : json)
    {
        Path keyPath = path;
        if (!keyPath.empty())
        {
            keyPath += '.';
        }
        keyPath += key;
        const Field<Object>* found = nullptr;
        for (const auto& field : fields)
        {
            if (field.name == key)
            {
                found = &field;
                break;
            }
        }
        if (!found)
        {
            Fail("unknown setting", keyPath);
        }
        found->read(value, keyPath, object);
    }
}

const ValuesMap& ExpectObject(const Value& value, const Path& path)
{
    const ValuesMap* map = nullptr;
    if (!value.AsMap(map))
    {
        Fail("expected an object", path);
    }
    return *map;
}

void Read(const Value& value, const Path& path, Settings::Extensions& out)
{
    using Extensions = Settings::Extensions;
    static constexpr Field<Extensions> fields[] = {
        { "doStatement", &ReadMember<&Extensions::doStatement> },
        { "loopControls", &ReadMember<&Extensions::loopControls> },
        { "i18n", &ReadMember<&Extensions::i18n> },
        { "i18nNewstyle", &ReadMember<&Extensions::i18nNewstyle> },
        { "i18nTrimmed", &ReadMember<&Extensions::i18nTrimmed> },
    };
    ReadFields(ExpectObject(value, path), path, fields, out);
}

void Read(const Value& value, const Path& path, Settings::Limits& out)
{
    using Limits = Settings::Limits;
    static constexpr Field<Limits> fields[] = {
        { "maxRange", &ReadMember<&Limits::maxRange> },
        { "maxSequenceSize", &ReadMember<&Limits::maxSequenceSize> },
        { "maxOutputSize", &ReadMember<&Limits::maxOutputSize> },
        { "maxTemplateSize", &ReadMember<&Limits::maxTemplateSize> },
        { "maxTemplateLoads", &ReadMember<&Limits::maxTemplateLoads> },
        { "maxRenderSteps", &ReadMember<&Limits::maxRenderSteps> },
        { "maxRenderTime", &ReadMember<&Limits::maxRenderTime> },
        { "maxRenderDepth", &ReadMember<&Limits::maxRenderDepth> },
        { "maxExpressionDepth", &ReadMember<&Limits::maxExpressionDepth> },
        { "maxExpressionOperators", &ReadMember<&Limits::maxExpressionOperators> },
        { "maxBlockNesting", &ReadMember<&Limits::maxBlockNesting> },
        { "maxRenderMemory", &ReadMember<&Limits::maxRenderMemory> },
    };
    ReadFields(ExpectObject(value, path), path, fields, out);
}

// The arguments of SelectAutoescape, with its defaults
struct AutoescapeRules
{
    std::vector<std::string> enabledExtensions{ "html", "htm", "xml" };
    std::vector<std::string> disabledExtensions;
    bool defaultForString = true;
    bool defaultValue = false;
};

void Read(const Value& value, const Path& path, AutoescapeSelector& out)
{
    if (value.IsNone())
    {
        out = AutoescapeSelector();
        return;
    }
    static constexpr Field<AutoescapeRules> fields[] = {
        { "enabledExtensions", &ReadMember<&AutoescapeRules::enabledExtensions> },
        { "disabledExtensions", &ReadMember<&AutoescapeRules::disabledExtensions> },
        { "defaultForString", &ReadMember<&AutoescapeRules::defaultForString> },
        { "defaultValue", &ReadMember<&AutoescapeRules::defaultValue> },
    };
    AutoescapeRules rules;
    ReadFields(ExpectObject(value, path), path, fields, rules);
    out = SelectAutoescape(std::move(rules.enabledExtensions), std::move(rules.disabledExtensions), rules.defaultForString, rules.defaultValue);
}
} // namespace

void ReadSettings(const ValuesMap& json, Settings& settings)
{
    static constexpr Field<Settings> fields[] = {
        { "trimBlocks", &ReadMember<&Settings::trimBlocks> },
        { "lstripBlocks", &ReadMember<&Settings::lstripBlocks> },
        { "keepTrailingNewline", &ReadMember<&Settings::keepTrailingNewline> },
        { "autoReload", &ReadMember<&Settings::autoReload> },
        { "autoescape", &ReadMember<&Settings::autoescape> },
        { "immutableContainers", &ReadMember<&Settings::immutableContainers> },
        { "newlineSequence", &ReadMember<&Settings::newlineSequence> },
        { "variableStartString", &ReadMember<&Settings::variableStartString> },
        { "variableEndString", &ReadMember<&Settings::variableEndString> },
        { "blockStartString", &ReadMember<&Settings::blockStartString> },
        { "blockEndString", &ReadMember<&Settings::blockEndString> },
        { "commentStartString", &ReadMember<&Settings::commentStartString> },
        { "commentEndString", &ReadMember<&Settings::commentEndString> },
        { "lineStatementPrefix", &ReadMember<&Settings::lineStatementPrefix> },
        { "lineCommentPrefix", &ReadMember<&Settings::lineCommentPrefix> },
        { "cacheSize", &ReadMember<&Settings::cacheSize> },
        { "undefinedPolicy", &ReadMember<&Settings::undefinedPolicy> },
        { "templateLookup", &ReadMember<&Settings::templateLookup> },
        { "autoescapeSelector", &ReadMember<&Settings::autoescapeSelector> },
        { "extensions", &ReadMember<&Settings::extensions> },
        { "limits", &ReadMember<&Settings::limits> },
    };
    ReadFields(json, Path(), fields, settings);
}
} // namespace capi
} // namespace v2
} // namespace jinja2
