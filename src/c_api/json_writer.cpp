#include "json_writer.h"

#include "../decimal_number.h"
#include "../engine_errors.h"
#include "../error_detail.h"
#include "../internal_value.h"
#include "../json_reader.h"
#include "../recursion_guard.h"

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/generic_list_iterator.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/markup.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/value.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
namespace
{
class JsonWriter
{
public:
    // Outermost: the document's own object is the first level
    void WriteDocument(const Value& args, const Value& kwargs)
    {
        m_depth = 1;
        Append(R"({"args":)");
        args.IsList() ? Write(args) : Append("[]");
        Append(R"(,"kwargs":)");
        kwargs.IsMap() ? Write(kwargs) : Append("{}");
        Append("}");
    }

    std::string Take() { return std::move(m_out); }

    void operator()(const NoneValue& /*value*/) { Append("null"); }
    void operator()(bool value) { Append(value ? "true" : "false"); }
    void operator()(std::int64_t value) { Append(std::to_string(value)); }
    void operator()(const BigInt& value) { Append(value.ToString()); }
    void operator()(float value) { (*this)(FloatAsDecimalDouble(value)); }
    void operator()(double value)
    {
        if (!std::isfinite(value))
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::ValueError, "Out of range float values are not JSON compliant: " + DetailText(Value(value)));
        }
        Append(DetailText(Value(value)));
    }

    void operator()(const std::string& value) { WriteString(value); }
    void operator()(std::string_view value) { WriteString(value); }
    void operator()(const std::wstring& value) { WriteString(ConvertString<std::string>(value)); }
    void operator()(std::wstring_view value) { WriteString(ConvertString<std::string>(value)); }
    void operator()(const Markup& value) { WriteString(value.str()); }
    void operator()(const WMarkup& value) { WriteString(ConvertString<std::string>(value.str())); }

    void operator()(const RecWrapper<ValuesList>& value) { WriteList(*value); }
    void operator()(const GenericList& value) { WriteList(value); }
    void operator()(const RecWrapper<ValuesMap>& value) { WriteMap(*value); }
    void operator()(const GenericMap& value)
    {
        if (const char* name = value.GetObjectClass())
        {
            FailType(name);
        }
        WriteMap(value.GetItems());
    }
    void operator()(const RecWrapper<UserCallable>& /*value*/) { FailType("function"); }

private:
    [[noreturn]] static void FailType(const char* name)
    {
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, std::string("Object of type ") + name + " is not JSON serializable");
    }

    void Append(std::string_view text)
    {
        CheckSequenceSize(std::uint64_t{ m_out.size() } + text.size(), "the JSON of a call's arguments");
        m_out += text;
    }

    void Write(const Value& value)
    {
        if (UndefinedOf(value))
        {
            Append("null");
            return;
        }
        std::visit(*this, value.GetData());
    }

    void Enter()
    {
        CheckStack();
        if (++m_depth > JsonReadLimits().maxDepth)
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::ValueError, "The arguments nest too deeply for JSON, or contain themselves");
        }
    }

    template<typename List>
    void WriteList(const List& list)
    {
        Enter();
        Append("[");
        bool isFirst = true;
        for (const Value& item : list)
        {
            Append(isFirst ? "" : ",");
            isFirst = false;
            Write(item);
        }
        Append("]");
        --m_depth;
    }

    template<typename Map>
    void WriteMap(const Map& map)
    {
        Enter();
        Append("{");
        bool isFirst = true;
        for (const auto& [key, value] : map)
        {
            Append(isFirst ? "" : ",");
            isFirst = false;
            WriteKey(key);
            Append(":");
            Write(value);
        }
        Append("}");
        --m_depth;
    }

    void WriteKey(const std::string& key) { WriteString(key); }

    // As json.dumps: a number, a bool or None is the string of its JSON form
    void WriteKey(const Value& key)
    {
        if (key.IsList() || key.IsMap() || key.IsCallable())
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "keys must be str, int, float, bool or None");
        }
        const bool isText = key.IsString() || key.IsWString() || key.GetIf<std::string_view>() != nullptr || key.GetIf<std::wstring_view>() != nullptr;
        Append(isText ? "" : "\"");
        Write(key);
        Append(isText ? "" : "\"");
    }

    void WriteString(std::string_view text)
    {
        Append("\"");
        std::size_t plain = 0; // Where the text not written yet starts
        std::size_t pos = 0;
        while (pos != text.size())
        {
            const auto ch = static_cast<unsigned char>(text[pos]);
            if (ch >= 0x80)
            {
                const std::size_t length = Utf8SequenceLength(text, pos);
                if (length == 0)
                {
                    throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::ValueError, "A string that is not valid UTF-8 has no JSON form");
                }
                pos += length;
                continue;
            }
            if (ch >= 0x20 && ch != '"' && ch != '\\')
            {
                ++pos;
                continue;
            }
            Append(text.substr(plain, pos - plain));
            WriteEscape(ch);
            plain = ++pos;
        }
        Append(text.substr(plain));
        Append("\"");
    }

    void WriteEscape(unsigned char ch)
    {
        switch (ch)
        {
        case '"':
            Append("\\\"");
            break;
        case '\\':
            Append("\\\\");
            break;
        case '\n':
            Append("\\n");
            break;
        case '\r':
            Append("\\r");
            break;
        case '\t':
            Append("\\t");
            break;
        default:
        {
            static constexpr std::string_view digits = "0123456789abcdef";
            Append("\\u00");
            Append(digits.substr(ch >> 4U, 1));
            Append(digits.substr(ch & 0xFU, 1));
        }
        }
    }

    std::string m_out;
    std::size_t m_depth = 0;
};
} // namespace

std::string WriteArguments(const Value& args, const Value& kwargs)
{
    JsonWriter writer;
    writer.WriteDocument(args, kwargs);
    return writer.Take();
}
} // namespace capi
} // namespace v2
} // namespace jinja2
