#ifndef JINJA2CPP_ERROR_INFO_H
#define JINJA2CPP_ERROR_INFO_H

#include "fwd.h" // IWYU pragma: export
#include "config.h"
#include "exception.h" // IWYU pragma: export
#include "value.h"

#include <atomic>
#include <exception>
#include <iosfwd>
#include <string>
#include <system_error>
#include <type_traits> // IWYU pragma: keep (public header: user code may rely on it)
#include <vector>

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN

namespace jinja2
{
inline namespace v2
{
/*!
 * \brief Type of the error
 *
 * Every enumerator has an explicit value: codes are logged and persisted by users, so a value never changes and new
 * codes are only appended (parse errors from 1001 on, the rest below 1000).
 */
enum class ErrorCode
{
    Unspecified = 0,               //!< Error is unspecified
    UnexpectedException = 1,       //!< An exception the engine did not raise and could not attribute. ExtraParams[0] contains `what()` string of the exception, GetException() the exception
    YetUnsupported = 2,            //!< Feature of the jinja2 specification which yet not supported
    FileNotFound = 3,              //!< Requested file was not found. ExtraParams[0] contains name of the file
    ExtensionDisabled = 4,         //!< Particular jinja2 extension disabled in the settings
    TemplateEnvAbsent = 5,         //!< Template uses `extend`, `import`, `from` or `include` features but it's loaded without the template environment set
    TemplateNotFound = 6,          //!< Template with the specified name was not found. ExtraParams[0] contains name of the file; an include's error has the list of the names tried, and ExtraParams[1] `"list"` when the include selected from a list (an empty one and `none` included), Python's TemplatesNotFound (docs/tasks/0458), and then ExtraParams[2], when names in the list were undefined, a list as long as the names with the message of each undefined one, an empty value for the others (docs/tasks/0498)
    TemplateNotParsed = 7,         //!< Template was not parsed
    InvalidValueType = 8,          //!< Invalid type of the value in the particular context
    InvalidTemplateName = 9,       //!< Invalid name of the template. ExtraParams[0] contains the name
    MetadataParseError = 10,       //!< Template metadata (`{% meta %}` block) could not be parsed. ExtraParams[0] contains the parser message
    UndefinedError = 11,           //!< An undefined value was used in a way its policy (Settings::undefinedPolicy) forbids. ExtraParams[0] contains the message
    RecursionLimitExceeded = 12,   //!< Expressions nest, or macros, includes or recursive loops recurse, deeper than Jinja2C++ allows (Python's RecursionError)
    UnknownFilter = 13,            //!< The template names a filter that is neither built in nor added to the environment (Jinja2's TemplateAssertionError). ExtraParams[0] contains the name
    UnknownTest = 14,              //!< The template names a test that is neither built in nor added to the environment (Jinja2's TemplateAssertionError). ExtraParams[0] contains the name
    UserCallableException = 15,    //!< A user callable (context or global value, filter, test, finalize, gettext) threw. ExtraParams[0] contains `what()`, GetException() the exception
    IntegerOutOfRange = 16,        //!< Python's OverflowError for an integer: template arithmetic whose result is outside the `int64_t` range and has no big-integer backend, or an integer too big for a size, an index or the integer parameter of a callable (docs/tasks/0544). ExtraParams[0] contains the message
    TemplateRuntimeError = 17,     //!< An operation of the template failed (Python's TypeError, ValueError, ...). ExtraParams[0] contains the message, ExtraParams[1] (when the engine knows the Python class Jinja2 raises) its name: `"TypeError"`, `"ValueError"`, `"AttributeError"` or `"KeyError"`; a `"KeyError"` has the missing key as ExtraParams[2] when it is None, a bool, a number or a string
    ResourceLimitExceeded = 18,    //!< A limit was passed: one of Settings::Limits, a built-in cap or a host's budget. ExtraParams[0] contains the message, ExtraParams[1] (for Settings::Limits) the name of the limit (`"maxRenderSteps"`)
    TemplateExpired = 19,          //!< A macro of a \ref BasicTemplateModule called a macro an earlier call stored, whose module ended with that call (docs/tasks/0301). ExtraParams[0] contains the macro's name, ExtraParams[1] is "ended". A Load no longer ends a module (docs/tasks/0321). A macro or `caller` a host's call got as an argument and called after that call ended has ExtraParams[0] "lent" (docs/tasks/0300)
    DataReadError = 20,            //!< \ref ToValue could not read a JSON document: its JsonTraits reported an error. ExtraParams[0] contains the message, ExtraParams[1] the JSON path of the value
    SecurityError = 21,            //!< A sandbox refused an operation (Jinja2's SecurityError): the use of an attribute \ref ISandboxPolicy refused (an undefined value with `security` set, \ref UndefinedDescription), a method that changes a list or dict under Settings::immutableContainers. ExtraParams[0] contains the message
    ExpectedStringLiteral = 1001,  //!< String literal expected
    ExpectedIdentifier = 1002,     //!< Identifier expected
    ExpectedSquareBracket = 1003,  //!< ']' expected
    ExpectedRoundBracket = 1004,   //!< ')' expected
    ExpectedCurlyBracket = 1005,   //!< '}' expected
    ExpectedToken = 1006,          //!< Specific token(s) expected. ExtraParams[0] contains the actual token, rest of ExtraParams contain set of expected tokens
    ExpectedExpression = 1007,     //!< Expression expected
    ExpectedEndOfStatement = 1008, //!< End of statement expected. ExtraParams[0] contains the expected end of statement tag
    ExpectedRawEnd = 1009,         //!< {% endraw %} expected
    ExpectedMetaEnd = 1010,        //!< {% endmeta %} expected
    UnexpectedToken = 1011,        //!< Unexpected token. ExtraParams[0] contains the invalid token
    UnexpectedStatement = 1012,    //!< Unexpected statement. ExtraParams[0] contains the invalid statement tag, ExtraParams[1] (for an unknown or misplaced tag) Jinja2's message ("Encountered unknown tag 'endif'. Jinja was looking for ...")
    UnexpectedCommentBegin = 1013, //!< Unexpected comment block begin (`{#`)
    UnexpectedCommentEnd = 1014,   //!< Unexpected comment block end (`#}`)
    UnexpectedExprBegin = 1015,    //!< Unexpected expression block begin (`{{`)
    UnexpectedExprEnd = 1016,      //!< Unexpected expression block end (`}}`)
    UnexpectedStmtBegin = 1017,    //!< Unexpected statement block begin (`{%`)
    UnexpectedStmtEnd = 1018,      //!< Unexpected statement block end (`%}`)
    UnexpectedRawBegin = 1019,     //!< Unexpected raw block begin {% raw %}
    UnexpectedRawEnd = 1020,       //!< Unexpected raw block end {% endraw %}
    UnexpectedMetaBegin = 1021,    //!< Unexpected meta block begin {% meta %}
    UnexpectedMetaEnd = 1022,      //!< Unexpected meta block end {% endmeta %}
    TemplateSyntaxError = 1023,    //!< A construct Jinja2 rejects with a message of its own (Jinja2's TemplateSyntaxError). ExtraParams[0] contains Jinja2's message
    TemplateAssertionError = 1024, //!< Like \ref ErrorCode::TemplateSyntaxError, for Jinja2's TemplateAssertionError, the compile-time checks, and for the check of \ref Settings::promptFragments. ExtraParams[0] contains the message
};

//! The `std::error_category` of \ref ErrorCode; `std::error_code ec = ErrorCode::TemplateNotFound;` compares equal to
//! `std::errc::no_such_file_or_directory`
JINJA2CPP_EXPORT const std::error_category& error_category() noexcept; // NOLINT(readability-identifier-naming): spelled as std::generic_category

//! Makes a `std::error_code` of the \ref error_category(); found by argument-dependent lookup
inline std::error_code make_error_code(ErrorCode code) noexcept // NOLINT(readability-identifier-naming): the name std::error_code looks up
{
    return { static_cast<int>(code), error_category() };
}

/*!
 * \brief Information about the source location of the error
 */
struct SourceLocation
{
    //! Name of the file
    std::string fileName;
    //! Line number (1-based)
    unsigned line = 0;
    //! Column number (1-based)
    unsigned col = 0;
};

/*!
 * \brief Detailed information about the parse-time or render-time error
 *
 * If template parsing or rendering fails the detailed error information is provided. Exact specialization of BasicErrorInfo is an object which contains
 * this information. Type of specialization depends on type of the template object: \ref ErrorInfo for \ref Template and \ref ErrorInfoW for \ref TemplateW.
 *
 * Detailed information about an error contains:
 * - Error code
 * - Error location
 * - Other locations related to the error
 * - Description of the location
 * - Extra parameters of the error
 *
 * @tparam CharT Character type which was used in template parser
 */
template<typename CharT>
class BasicErrorInfo
{
public:
    //! The description of an error, as the constructor takes it
    struct Data
    {
        //! The error code, \ref GetCode
        ErrorCode code = ErrorCode::Unspecified;
        //! Where the error is, \ref GetErrorLocation
        SourceLocation srcLoc;
        //! \ref GetRelatedLocations
        std::vector<SourceLocation> relatedLocs;
        //! \ref GetExtraParams
        std::vector<Value> extraParams;
        //! \ref GetLocationDescr
        std::basic_string<CharT> locationDescr;
        //! The exception the error began as, when the engine did not raise it (docs/api-2.0.md, 2.1)
        std::exception_ptr exception;
    };

    //! Default constructor
    BasicErrorInfo() noexcept = default;
    //! Initializing constructor from error description
    explicit BasicErrorInfo(Data data)
        : m_payload(new Payload(std::move(data)))
    {}

    //! Copy constructor: the copy shares the description
    BasicErrorInfo(const BasicErrorInfo<CharT>& other) noexcept
        : m_payload(other.m_payload)
    {
        if (m_payload)
        {
            m_payload->refs.fetch_add(1, std::memory_order_relaxed);
        }
    }
    //! Move constructor
    BasicErrorInfo(BasicErrorInfo<CharT>&& other) noexcept
        : m_payload(other.m_payload)
    {
        other.m_payload = nullptr;
    }

    //! Destructor
    ~BasicErrorInfo() noexcept
    {
        if (m_payload && m_payload->refs.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            delete m_payload;
        }
    }

    //! Copy-assignment operator
    BasicErrorInfo& operator=(const BasicErrorInfo<CharT>& other) noexcept // NOLINT(bugprone-unhandled-self-assignment): copy and swap, a self-assignment copies and swaps itself
    {
        BasicErrorInfo copy(other);
        copy.Swap(*this);
        return *this;
    }
    //! Move-assignment operator
    BasicErrorInfo& operator=(BasicErrorInfo<CharT>&& other) noexcept
    {
        BasicErrorInfo(std::move(other)).Swap(*this);
        return *this;
    }

    //! Return code of the error
    [[nodiscard]] ErrorCode GetCode() const noexcept
    {
        return m_payload ? m_payload->data.code : ErrorCode::Unspecified;
    }

    //! Return error location in the template file
    [[nodiscard]] const SourceLocation& GetErrorLocation() const noexcept
    {
        return GetData().srcLoc;
    }

    //! Return locations, related to the main error location
    [[nodiscard]] const std::vector<SourceLocation>& GetRelatedLocations() const noexcept
    {
        return GetData().relatedLocs;
    }

    /*!
     * \brief Return location description
     *
     * Return string of two lines. First line is contents of the line with error. Second highlight the exact position within line. For instance:
     * ```
     * {% for i in range(10) endfor%}
     *                    ---^-------
     * ```
     *
     * @return Location description
     */
    [[nodiscard]] const std::basic_string<CharT>& GetLocationDescr() const noexcept
    {
        return GetData().locationDescr;
    }

    /*!
     * \brief Return extra params of the error
     *
     * Extra params is a additional details assiciated with the error. For instance, name of the file which wasn't opened
     *
     * @return Vector with extra error params
     */
    [[nodiscard]] const std::vector<Value>& GetExtraParams() const noexcept { return GetData().extraParams; }

    /*!
     * \brief Return the exception the error began as
     *
     * Set if and only if the failure began as an exception the engine did not raise: one thrown by a user callable,
     * reflector, accessor or filesystem handler. `std::rethrow_exception(error.GetException())` raises it again, as
     * Python Jinja2 would. Copies of the error share the exception object, which lives in the module that threw it:
     * the error must not outlive that module.
     *
     * @return The exception, or a null `std::exception_ptr`
     */
    [[nodiscard]] const std::exception_ptr& GetException() const noexcept { return GetData().exception; }

    //! Convert error to the detailed string representation
    [[nodiscard]] JINJA2CPP_EXPORT std::basic_string<CharT> ToString() const;

private:
    // One immutable description, shared by the copies: an error is one pointer wide and copies without allocating
    struct Payload
    {
        explicit Payload(Data d)
            : data(std::move(d))
        {
        }
        std::atomic<long> refs{ 1 };
        const Data data;
    };

    [[nodiscard]] const Data& GetData() const noexcept
    {
        static const Data empty;
        return m_payload ? m_payload->data : empty;
    }

    void Swap(BasicErrorInfo<CharT>& other) noexcept
    {
        auto* payload = m_payload;
        m_payload = other.m_payload;
        other.m_payload = payload;
    }

    Payload* m_payload = nullptr;
};

//! Error of a narrow template
using ErrorInfo = BasicErrorInfo<char>;
//! Error of a wide template
using ErrorInfoW = BasicErrorInfo<wchar_t>;

// 1.x names, kept until 3.0 (docs/api-2.0.md, 5.1)
//! 1.x name of \ref BasicErrorInfo
template<typename CharT>
using ErrorInfoTpl JINJA2CPP_DEPRECATED("jinja2cpp-2: BasicErrorInfo") = BasicErrorInfo<CharT>;

//! \name Writes the error as \ref BasicErrorInfo::ToString gives it
///@{
//! Writes the error as \ref BasicErrorInfo::ToString gives it
JINJA2CPP_EXPORT std::ostream& operator<<(std::ostream& os JINJA2CPP_LIFETIMEBOUND, const ErrorInfo& res);
JINJA2CPP_EXPORT std::wostream& operator<<(std::wostream& os JINJA2CPP_LIFETIMEBOUND, const ErrorInfoW& res);
///@}
} // namespace v2
} // namespace jinja2

namespace std
{
template<>
struct is_error_code_enum<jinja2::ErrorCode> : true_type
{
};
} // namespace std

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

#endif // JINJA2CPP_ERROR_INFO_H
