#ifndef JINJA2CPP_TOOLS_EXACT_JSON_H
#define JINJA2CPP_TOOLS_EXACT_JSON_H

// JSON for the tools (the command line and the playground) that keeps an integer beyond 64 bits an integer, as
// Python's json.loads does (docs/tasks/0714). nlohmann::json has no big integer and hands such a number out as a
// double, with its text beside it: the reader here keeps the text, and the JsonTraits below hand it to ToValue.

#include <jinja2cpp/binding/nlohmann_json.h>

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace jinja2::tools
{

// An ordered_json whose binary values hold the digits of a big integer: neither JSON nor the YAML reader can
// write a binary value, so nothing else makes one. The vector of char also makes it a type of its own, which
// the JsonTraits below are for
using ExactJson = nlohmann::basic_json<nlohmann::ordered_map, std::vector, std::string, bool, std::int64_t, std::uint64_t, double, std::allocator, nlohmann::adl_serializer, std::vector<char>>;

//! The integer with the decimal text `digits` ([-]digits), for one that fits neither int64_t nor uint64_t
inline ExactJson BigInteger(std::string_view digits)
{
    return ExactJson::binary(std::vector<char>(digits.begin(), digits.end()));
}

namespace detail
{

// Builds the document from nlohmann's SAX events; the member names are the ones nlohmann calls
// NOLINTBEGIN(readability-identifier-naming)
class ExactJsonBuilder
{
public:
    explicit ExactJsonBuilder(ExactJson& root)
        : m_root(root)
    {
    }

    bool null() { return Add(ExactJson(nullptr)); }
    bool boolean(bool value) { return Add(ExactJson(value)); }
    bool number_integer(std::int64_t value) { return Add(ExactJson(value)); }
    bool number_unsigned(std::uint64_t value) { return Add(ExactJson(value)); }
    bool number_float(double value, const std::string& text)
    {
        // A number without a fraction or an exponent is an integer that fits no 64-bit type
        const bool integer = text.find_first_not_of("-0123456789") == std::string::npos;
        return Add(integer ? BigInteger(text) : ExactJson(value));
    }
    bool string(std::string& value) { return Add(ExactJson(std::move(value))); }
    bool binary(ExactJson::binary_t& value) { return Add(ExactJson(std::move(value))); }
    bool start_object(std::size_t /*size*/) { return Open(ExactJson::value_t::object); }
    bool start_array(std::size_t /*size*/) { return Open(ExactJson::value_t::array); }
    bool end_object() { return Close(); }
    bool end_array() { return Close(); }
    bool key(std::string& name)
    {
        // A repeated key keeps its first place and takes the last value, as in Python
        m_member = &(*m_open.back())[std::move(name)];
        return true;
    }
    bool parse_error(std::size_t /*position*/, const std::string& /*token*/, const nlohmann::json::exception& error)
    {
        m_error = error.what();
        return false;
    }

    [[nodiscard]] const std::string& Error() const { return m_error; }

private:
    // Puts `value` where the text has it and gives its place
    ExactJson* Place(ExactJson value)
    {
        if (m_open.empty())
        {
            m_root = std::move(value);
            return &m_root;
        }
        if (m_open.back()->is_array())
        {
            m_open.back()->push_back(std::move(value));
            return &m_open.back()->back();
        }
        *m_member = std::move(value);
        return m_member;
    }
    bool Add(ExactJson value)
    {
        Place(std::move(value));
        return true;
    }
    bool Open(ExactJson::value_t type)
    {
        // Only the innermost open container grows, so the pointers to the outer ones stay good
        m_open.push_back(Place(ExactJson(type)));
        return true;
    }
    bool Close()
    {
        m_open.pop_back();
        return true;
    }

    ExactJson& m_root;
    std::vector<ExactJson*> m_open;
    ExactJson* m_member = nullptr;
    std::string m_error;
};
// NOLINTEND(readability-identifier-naming)

} // namespace detail

//! Parses `text` into `doc`; on failure returns false and puts nlohmann's message into `error`
inline bool ParseExactJson(std::string_view text, ExactJson& doc, std::string& error)
{
    detail::ExactJsonBuilder builder(doc);
    if (!ExactJson::sax_parse(text.begin(), text.end(), &builder))
    {
        error = builder.Error();
        return false;
    }
    return true;
}

} // namespace jinja2::tools

namespace jinja2
{

template<>
struct JsonTraits<tools::ExactJson> : NlohmannJsonTraits<tools::ExactJson>
{
    static JsonKind Kind(Node node)
    {
        return node.get().is_binary() ? JsonKind::BigInt : NlohmannJsonTraits::Kind(node);
    }
    static std::string_view AsBigIntText(Node node)
    {
        const auto& digits = node.get().get_binary();
        return { digits.data(), digits.size() };
    }
};

} // namespace jinja2

#endif // JINJA2CPP_TOOLS_EXACT_JSON_H
