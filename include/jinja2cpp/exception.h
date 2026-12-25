#ifndef JINJA2CPP_EXCEPTION_H
#define JINJA2CPP_EXCEPTION_H

#include "config.h"

#include <stdexcept>
#include <string>

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN

namespace jinja2
{
inline namespace v2
{
enum class ErrorCode;

/*!
 * \brief The exception type of Jinja2C++ (docs/api-2.0.md, 2.1)
 *
 * Host code (user callables, reflectors, accessors, filesystem handlers, allocators) throws it to report a specific
 * \ref ErrorCode; Load and Render then return that code in their `Result`, with the exception kept in
 * `ErrorInfo::GetException()`.
 *
 * It also records the C++ origin of the throw: the file and line of the expression that constructed it.
 */
class JINJA2CPP_EXPORT Exception : public std::runtime_error
{
public:
    /*!
     * \brief Creates the exception
     *
     * @param code Error code reported for this exception
     * @param message Text returned by `what()`
     * @param file C++ source file of the throw; filled in at the call site
     * @param line Line of the throw in `file`; filled in at the call site
     */
    Exception(ErrorCode code, const std::string& message, const char* file = __builtin_FILE(), unsigned line = __builtin_LINE())
        : std::runtime_error(message)
        , m_code(code)
        , m_file(file)
        , m_line(line)
    {
    }
    //! \copydoc Exception(ErrorCode, const std::string&, const char*, unsigned)
    Exception(ErrorCode code, const char* message, const char* file = __builtin_FILE(), unsigned line = __builtin_LINE())
        : std::runtime_error(message)
        , m_code(code)
        , m_file(file)
        , m_line(line)
    {
    }
    //! \name Copy and move
    ///@{
    //! Copy and move
    Exception(const Exception&) noexcept = default;
    Exception& operator=(const Exception&) noexcept = default;
    Exception(Exception&&) noexcept = default;
    Exception& operator=(Exception&&) noexcept = default;
    ///@}
    // Out of line: the key function, so that the type has one typeinfo across shared libraries
    ~Exception() override;

    //! Error code reported for this exception
    [[nodiscard]] ErrorCode Code() const noexcept { return m_code; }
    //! C++ source file of the throw
    [[nodiscard]] const char* File() const noexcept { return m_file; }
    //! Line of the throw in \ref File()
    [[nodiscard]] unsigned Line() const noexcept { return m_line; }

private:
    ErrorCode m_code;
    const char* m_file;
    unsigned m_line;
};

/*!
 * \brief A mix-in for a host exception that stops a call as Python's `StopIteration` does
 *
 * A call the template makes (a macro, `caller()`, `loop(...)`, a callable) that such an exception escapes gives
 * the render's undefined value, as Jinja2's `Context.call` does. Elsewhere (an argument, a top-level filter, an
 * included template) it fails the render as any host exception does (`ErrorCode::UserCallableException`, the
 * exception kept). Not a `std::exception`: a host type derives from it next to its own base.
 */
class JINJA2CPP_EXPORT StopIteration
{
public:
    // Out of line: the key function, so that the type has one typeinfo across shared libraries
    virtual ~StopIteration();

protected:
    StopIteration() = default;
    //! \name Copy and move
    ///@{
    //! Copy and move
    StopIteration(const StopIteration&) = default;
    StopIteration(StopIteration&&) noexcept = default;
    StopIteration& operator=(const StopIteration&) = default;
    StopIteration& operator=(StopIteration&&) noexcept = default;
    ///@}
};

/*!
 * \brief A mix-in for a host exception that is Python's `TypeError`
 *
 * `|pprint` orders the keys of a dict or set as Python's `pprint._safe_key` does: by `<`, and by the names of the
 * types where `<` raises a `TypeError`. A host object's `<` (\ref IHostObject) that throws such an exception falls
 * back to that order; any other exception it throws fails the render. Elsewhere it fails the render as any host
 * exception does (`ErrorCode::UserCallableException`, the exception kept). Not a `std::exception`: a host type
 * derives from it next to its own base.
 */
class JINJA2CPP_EXPORT HostTypeError
{
public:
    // Out of line: the key function, so that the type has one typeinfo across shared libraries
    virtual ~HostTypeError();

protected:
    HostTypeError() = default;
    //! \name Copy and move
    ///@{
    //! Copy and move
    HostTypeError(const HostTypeError&) = default;
    HostTypeError(HostTypeError&&) noexcept = default;
    HostTypeError& operator=(const HostTypeError&) = default;
    HostTypeError& operator=(HostTypeError&&) noexcept = default;
    ///@}
};
} // namespace v2
} // namespace jinja2

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

#endif // JINJA2CPP_EXCEPTION_H
