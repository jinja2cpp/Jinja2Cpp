#ifndef JINJA2CPP_SANDBOX_POLICY_H
#define JINJA2CPP_SANDBOX_POLICY_H

#include "config.h"
#include "user_callable.h"
#include "value.h"

#include <cstdint>
#include <optional>
#include <string_view>

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_BEGIN

namespace jinja2
{
inline namespace v2
{
//! An operator a sandbox may intercept (Jinja2's `intercepted_binops` and `intercepted_unops`)
enum class SandboxOperator : std::uint8_t
{
    Add,         //!< `left + right`
    Subtract,    //!< `left - right`
    Multiply,    //!< `left * right`
    Divide,      //!< `left / right`
    FloorDivide, //!< `left // right`
    Power,       //!< `left ** right`
    Modulo,      //!< `left % right`
    UnaryPlus,   //!< `+arg`
    UnaryMinus   //!< `-arg`
};

//! A set of operators: the bit `1u << op` of each (\ref SandboxOperatorBit)
using SandboxOperatorSet = std::uint32_t;

//! The bit of `op` in a \ref SandboxOperatorSet
constexpr SandboxOperatorSet SandboxOperatorBit(SandboxOperator op) noexcept
{
    return SandboxOperatorSet{ 1 } << static_cast<unsigned>(op);
}

/*!
 * \brief A host's sandbox for the values of the engine (Jinja2's `SandboxedEnvironment`)
 *
 * Set as \ref Settings::sandboxPolicy, it decides what a template may do with the engine's own values: strings,
 * numbers, lists, dicts, and template objects such as `loop`, a macro or a namespace. A host object (\ref IHostObject)
 * is never asked about: it applies its own policy in \ref IHostObject::GetAttr and \ref IHostObject::Call. Unset,
 * the default, a render pays one null check where a policy would be asked.
 *
 * The policy is asked:
 * - for every attribute or method a template reads from a value of the engine by name (`s.upper`, `l.append`,
 *   `x|attr('n')`, `loop.index`), found or not, before the engine's own answer is used. A key that a dict holds, read
 *   by name (`d.key`), is data and not asked about;
 * - for `str.format` and `str.format_map`, which it may perform itself (\ref Format);
 * - for the operators it intercepts (\ref InterceptedOperators), which it may perform itself (\ref CallOperator).
 *
 * Together with \ref Settings::immutableContainers, \ref ErrorCode::SecurityError and the `security` flag of
 * \ref UndefinedDescription it is what the Python module's `SandboxedEnvironment` and
 * `ImmutableSandboxedEnvironment` are built on (docs/python.md). A template keeps the policy it was loaded with,
 * as it keeps its other settings. Called from any thread that renders, so it must be thread-safe.
 *
 * Growth: this interface is frozen at the 2.0 API freeze. Operations added in 2.x go to a derived `ISandboxPolicy2`,
 * and \ref SandboxOperator is append-only. A 2.x release may ask \ref NativeAttribute about names it does not ask about
 * today, so return `std::nullopt` for a name the policy does not judge.
 */
class JINJA2CPP_EXPORT ISandboxPolicy
{
public:
    ISandboxPolicy() = default;
    ISandboxPolicy(const ISandboxPolicy&) = delete;
    ISandboxPolicy& operator=(const ISandboxPolicy&) = delete;
    ISandboxPolicy(ISandboxPolicy&&) = delete;
    ISandboxPolicy& operator=(ISandboxPolicy&&) = delete;
    virtual ~ISandboxPolicy();

    /*!
     * \brief The attribute `name` of `obj`, as the sandbox lets the template read it
     *
     * Jinja2's `is_safe_attribute`: return `std::nullopt` to leave the engine's answer (the attribute, the bound
     * method, or an undefined value when there is none), or the value the template reads instead. A refused name
     * is usually `MakeUndefined` with `security` set, whose use fails with \ref ErrorCode::SecurityError; a value
     * the engine lacks (a method of Python's `str`) may be any value, a \ref UserCallable among them.
     * The engine answers `__class__` of its own values with their Python class (`<class 'str'>`): a policy that
     * leaves the name alone lets the template read it, where Jinja2 refuses every name with an underscore.
     * The result is taken as a host callable's is (\ref UserCallable): a string view, which may point into `obj` or
     * `name`, is copied when the call returns; a \ref GenericList or \ref GenericMap must not refer to them.
     *
     * @param obj   The value, as a host callable gets it: `loop` and a namespace as a snapshot of their
     *              attributes (\ref GenericMap::GetObjectClass names their class), a macro, `caller` or a
     *              global function such as `range` as an empty map of class "Macro" or "function" (a class that
     *              is a global, `dict` or `cycler` but not `range`, is of class "type")
     * @param name  The attribute's name
     */
    [[nodiscard]] virtual std::optional<Value> NativeAttribute(const Value& obj, std::string_view name) const = 0;

    /*!
     * \brief `self.format(*args, **kwargs)`, or `self.format_map(mapping)` when `formatMap`, in the sandbox
     *
     * Return the result, or `std::nullopt`, the default, for the engine's own `str.format`, which then reads the
     * attribute a format field names (`{0.name}`) through \ref NativeAttribute, as Jinja2's `SandboxedFormatter`
     * does: a refused one formats as its undefined value. `format_map` asks with `formatMap` set, its one
     * positional argument the mapping.
     *
     * @param self       The string
     * @param formatMap  Whether the call is `format_map`, whose one argument is the mapping
     * @param params     The call's arguments, as a callable declared with ArgInfo::VarArgs and ArgInfo::VarKwArgs
     *                   (and UserCallable::keepUndefined) gets them
     */
    [[nodiscard]] virtual std::optional<Value> Format(const Value& self, bool formatMap, const UserCallableParams& params) const;

    /*!
     * \brief Which operators the templates loaded from now on call \ref CallOperator for
     *
     * Read once for each template load, as Jinja2's compiler reads `intercepted_binops` and `intercepted_unops`: a
     * template keeps the set it was loaded with. An operation of an intercepted operator is never folded at load.
     * `~`, `and`, `or`, `not`, comparisons and `in` cannot be intercepted. Default: none
     */
    [[nodiscard]] virtual SandboxOperatorSet InterceptedOperators() const;

    /*!
     * \brief `left op right`, or `op arg`, of an intercepted operator
     *
     * Return the result, or `std::nullopt`, the default, for the engine's own operator. An exception thrown here
     * fails the render as one a host's callable throws does. The result is taken as a host callable's is
     * (\ref UserCallable): a string view into an operand is copied when the call returns.
     *
     * @param op      The operator
     * @param params  `extraPosArgs` holds the one or two operands (a \ref ValuesList) and `context` the render's
     *                context, valid during the call; an undefined operand is one (\ref UndefinedOf)
     */
    [[nodiscard]] virtual std::optional<Value> CallOperator(SandboxOperator op, const UserCallableParams& params) const;
};
} // namespace v2
} // namespace jinja2

JINJA2CPP_SUPPRESS_DLL_INTERFACE_WARNINGS_END

#endif // JINJA2CPP_SANDBOX_POLICY_H
