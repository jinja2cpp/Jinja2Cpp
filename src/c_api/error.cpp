#include "handles.h"

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/c/jinja2cpp_c.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/generic_list.h>
#include <jinja2cpp/generic_list_iterator.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/value.h>

#include <fmt/format.h>

#include <string>
#include <utility>

namespace jinja2
{
inline namespace v2
{
namespace capi
{
namespace
{
std::string DetailText(const Value& value);

template<typename List>
std::string JoinDetails(const List& list)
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
        result += DetailText(item);
    }
    return result;
}

// A detail as text. The engine gives strings; the names of a TemplateNotFound are a list, and a
// KeyError's key may also be a bool, a number or None
std::string DetailText(const Value& value) // NOLINT(misc-no-recursion): the lists hold strings
{
    if (value.IsString())
    {
        return value.AsString();
    }
    if (value.IsWString())
    {
        return ConvertString<std::string>(value.AsWString());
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
    if (value.IsList())
    {
        const ValuesList* list = nullptr;
        return value.AsList(list) ? JoinDetails(*list) : JoinDetails(value.As<GenericList>());
    }
    return {};
}
} // namespace

// The C values are part of the ABI, so each is checked against the enumerator; one the C header
// lacks fails the build (-Wswitch)
#define J2_CODE_CASE(cName, cppName) \
    case ErrorCode::cppName: \
        static_assert(J2_CODE_##cName == static_cast<int>(ErrorCode::cppName), "J2_CODE_" #cName " is another code"); \
        return J2_CODE_##cName
int ToCode(ErrorCode code) // NOLINT(readability-function-size): one case for each code
{
    switch (code)
    {
        J2_CODE_CASE(UNSPECIFIED, Unspecified);
        J2_CODE_CASE(UNEXPECTED_EXCEPTION, UnexpectedException);
        J2_CODE_CASE(YET_UNSUPPORTED, YetUnsupported);
        J2_CODE_CASE(FILE_NOT_FOUND, FileNotFound);
        J2_CODE_CASE(EXTENSION_DISABLED, ExtensionDisabled);
        J2_CODE_CASE(TEMPLATE_ENV_ABSENT, TemplateEnvAbsent);
        J2_CODE_CASE(TEMPLATE_NOT_FOUND, TemplateNotFound);
        J2_CODE_CASE(TEMPLATE_NOT_PARSED, TemplateNotParsed);
        J2_CODE_CASE(INVALID_VALUE_TYPE, InvalidValueType);
        J2_CODE_CASE(INVALID_TEMPLATE_NAME, InvalidTemplateName);
        J2_CODE_CASE(METADATA_PARSE_ERROR, MetadataParseError);
        J2_CODE_CASE(UNDEFINED_ERROR, UndefinedError);
        J2_CODE_CASE(RECURSION_LIMIT_EXCEEDED, RecursionLimitExceeded);
        J2_CODE_CASE(UNKNOWN_FILTER, UnknownFilter);
        J2_CODE_CASE(UNKNOWN_TEST, UnknownTest);
        J2_CODE_CASE(USER_CALLABLE_EXCEPTION, UserCallableException);
        J2_CODE_CASE(INTEGER_OUT_OF_RANGE, IntegerOutOfRange);
        J2_CODE_CASE(TEMPLATE_RUNTIME_ERROR, TemplateRuntimeError);
        J2_CODE_CASE(RESOURCE_LIMIT_EXCEEDED, ResourceLimitExceeded);
        J2_CODE_CASE(TEMPLATE_EXPIRED, TemplateExpired);
        J2_CODE_CASE(DATA_READ_ERROR, DataReadError);
        J2_CODE_CASE(SECURITY_ERROR, SecurityError);
        J2_CODE_CASE(EXPECTED_STRING_LITERAL, ExpectedStringLiteral);
        J2_CODE_CASE(EXPECTED_IDENTIFIER, ExpectedIdentifier);
        J2_CODE_CASE(EXPECTED_SQUARE_BRACKET, ExpectedSquareBracket);
        J2_CODE_CASE(EXPECTED_ROUND_BRACKET, ExpectedRoundBracket);
        J2_CODE_CASE(EXPECTED_CURLY_BRACKET, ExpectedCurlyBracket);
        J2_CODE_CASE(EXPECTED_TOKEN, ExpectedToken);
        J2_CODE_CASE(EXPECTED_EXPRESSION, ExpectedExpression);
        J2_CODE_CASE(EXPECTED_END_OF_STATEMENT, ExpectedEndOfStatement);
        J2_CODE_CASE(EXPECTED_RAW_END, ExpectedRawEnd);
        J2_CODE_CASE(EXPECTED_META_END, ExpectedMetaEnd);
        J2_CODE_CASE(UNEXPECTED_TOKEN, UnexpectedToken);
        J2_CODE_CASE(UNEXPECTED_STATEMENT, UnexpectedStatement);
        J2_CODE_CASE(UNEXPECTED_COMMENT_BEGIN, UnexpectedCommentBegin);
        J2_CODE_CASE(UNEXPECTED_COMMENT_END, UnexpectedCommentEnd);
        J2_CODE_CASE(UNEXPECTED_EXPR_BEGIN, UnexpectedExprBegin);
        J2_CODE_CASE(UNEXPECTED_EXPR_END, UnexpectedExprEnd);
        J2_CODE_CASE(UNEXPECTED_STMT_BEGIN, UnexpectedStmtBegin);
        J2_CODE_CASE(UNEXPECTED_STMT_END, UnexpectedStmtEnd);
        J2_CODE_CASE(UNEXPECTED_RAW_BEGIN, UnexpectedRawBegin);
        J2_CODE_CASE(UNEXPECTED_RAW_END, UnexpectedRawEnd);
        J2_CODE_CASE(UNEXPECTED_META_BEGIN, UnexpectedMetaBegin);
        J2_CODE_CASE(UNEXPECTED_META_END, UnexpectedMetaEnd);
        J2_CODE_CASE(TEMPLATE_SYNTAX_ERROR, TemplateSyntaxError);
        J2_CODE_CASE(TEMPLATE_ASSERTION_ERROR, TemplateAssertionError);
    }
    return static_cast<int>(code);
}
#undef J2_CODE_CASE

j2_error MakeError(const ErrorInfo& error)
{
    j2_error result;
    result.code = ToCode(error.GetCode());
    result.message = error.ToString();
    const SourceLocation& location = error.GetErrorLocation();
    result.file = location.fileName;
    result.line = location.line;
    result.column = location.col;
    result.details.reserve(error.GetExtraParams().size());
    for (const Value& param : error.GetExtraParams())
    {
        result.details.push_back(DetailText(param));
    }
    // A KeyError's key is there only when it is known, so an empty one is None
    if (error.GetCode() == ErrorCode::TemplateRuntimeError && error.GetExtraParams().size() > 2 && error.GetExtraParams()[2].IsNone())
    {
        result.details[2] = "None";
    }
    return result;
}

j2_error MakeDataError(const std::string& what, std::string message, std::string path)
{
    j2_error result;
    result.code = J2_CODE_DATA_READ_ERROR;
    result.message = what;
    result.message += ": ";
    if (!path.empty())
    {
        result.message += path;
        result.message += ": ";
    }
    result.message += message;
    result.details.push_back(std::move(message));
    result.details.push_back(std::move(path));
    return result;
}
} // namespace capi
} // namespace v2
} // namespace jinja2
