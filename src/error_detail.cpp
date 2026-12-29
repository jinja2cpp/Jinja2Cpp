#include "error_detail.h"

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/generic_list_iterator.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/value.h>

#include "fmt_include.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace jinja2
{
inline namespace v2
{
namespace
{
constexpr std::size_t MaxNamesSize = 4096;
constexpr std::string_view Omitted = "...";

// Cuts UTF-8 text longer than MaxNamesSize between two characters; returns whether it did
bool Truncate(std::string& text)
{
    if (text.size() <= MaxNamesSize)
    {
        return false;
    }
    std::size_t size = MaxNamesSize;
    while (size > 0 && (static_cast<unsigned char>(text[size]) & 0xC0U) == 0x80U)
    {
        --size;
    }
    text.resize(size);
    text += Omitted;
    return true;
}

std::string ScalarText(const Value& value)
{
    if (value.IsString())
    {
        return value.AsString();
    }
    if (value.IsWString())
    {
        return ConvertString<std::string>(value.AsWString());
    }
    if (const auto* text = value.GetIf<std::string_view>())
    {
        return std::string(*text);
    }
    if (const auto* text = value.GetIf<std::wstring_view>())
    {
        return ConvertString<std::string>(*text);
    }
    if (value.IsBool())
    {
        return value.AsBool() ? "True" : "False";
    }
    if (value.IsInt())
    {
        return std::to_string(value.AsInt());
    }
    if (value.IsBigInt())
    {
        return value.AsBigInt().ToString();
    }
    if (value.IsDouble())
    {
        // As Python spells it: a whole number keeps its ".0"
        std::string text = fmt::format("{}", value.AsDouble());
        if (text.find_first_not_of("-0123456789") == std::string::npos)
        {
            text += ".0";
        }
        return text;
    }
    return {};
}

template<typename List>
std::string Join(const List& list)
{
    std::string result;
    bool isFirst = true;
    for (const Value& item : list)
    {
        if (!isFirst)
        {
            result += ", ";
        }
        isFirst = false;
        result += item.IsList() ? std::string(Omitted) : ScalarText(item);
        if (Truncate(result))
        {
            break;
        }
    }
    return result;
}
} // namespace

std::string DetailText(const Value& value)
{
    if (value.IsList())
    {
        const ValuesList* list = nullptr;
        return value.AsList(list) ? Join(*list) : Join(value.As<GenericList>());
    }
    return ScalarText(value);
}

std::string JoinNames(const GenericList& names)
{
    return Join(names);
}

std::string NameText(const Value& name)
{
    std::string text = ScalarText(name);
    Truncate(text);
    return text;
}
} // namespace v2
} // namespace jinja2
