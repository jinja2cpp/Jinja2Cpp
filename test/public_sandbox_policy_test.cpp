// The public sandbox (jinja2cpp/sandbox_policy.h, docs/tasks/0357 B7) through public headers only: a policy in
// Settings::sandboxPolicy, Settings::immutableContainers and ErrorCode::SecurityError. The expected outputs are
// Python Jinja2 3.1.6's SandboxedEnvironment and ImmutableSandboxedEnvironment where they have one

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/host_object.h>
#include <jinja2cpp/sandbox_policy.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace jinja2;

namespace
{
// Refuses private names as Jinja2's is_safe_attribute does, replaces `upper`, answers `extra` and records what it
// was asked
class ToyPolicy final : public ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<Value> NativeAttribute(const Value& obj, std::string_view name) const override
    {
        {
            const std::scoped_lock lock(m_guard);
            const auto* map = obj.GetIf<GenericMap>();
            const char* objectClass = map ? map->GetObjectClass() : nullptr;
            m_asked.push_back(std::string(name) + (obj.IsString() ? " of '" + obj.AsString() + "'" : objectClass ? " of " + std::string(objectClass)
                                                                                                                 : std::string()));
        }
        if (!name.empty() && name[0] == '_')
        {
            UndefinedDescription refused;
            refused.name = std::string(name);
            refused.hint = "access to attribute '" + std::string(name) + "' is unsafe.";
            refused.security = true;
            return MakeUndefined(std::move(refused));
        }
        if (name == "upper")
        {
            return Value(UserCallable{ [](const UserCallableParams&) { return Value("replaced"); }, {} });
        }
        if (name == "extra")
        {
            return Value("an attribute the engine lacks");
        }
        return std::nullopt;
    }

    [[nodiscard]] std::vector<std::string> Asked() const
    {
        const std::scoped_lock lock(m_guard);
        return m_asked;
    }

private:
    mutable std::mutex m_guard;
    mutable std::vector<std::string> m_asked;
};

size_t CountOf(const Value& list)
{
    if (const auto* values = list.GetIf<ValuesList>())
    {
        return values->size();
    }
    const auto* generic = list.GetIf<GenericList>();
    return generic ? generic->GetSize().value_or(0) : 0;
}

// Formats every string as the count of its arguments
class FormattingPolicy final : public ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<Value> NativeAttribute(const Value&, std::string_view) const override { return std::nullopt; }
    [[nodiscard]] std::optional<Value> Format(const Value& self, bool formatMap, const UserCallableParams& params) const override
    {
        return Value((formatMap ? "map " : "format ") + self.AsString() + " " + std::to_string(CountOf(params.extraPosArgs)));
    }
};

// Intercepts `intercepted` and records each question. Multiply and Power refuse a result over 100 (items or value), and
// Subtract answers itself; the others decline, so the engine applies the operator
class OperatorPolicy final : public ISandboxPolicy
{
public:
    explicit OperatorPolicy(SandboxOperatorSet intercepted)
        : m_intercepted(intercepted)
    {
    }

    [[nodiscard]] std::optional<Value> NativeAttribute(const Value&, std::string_view) const override { return std::nullopt; }
    [[nodiscard]] SandboxOperatorSet InterceptedOperators() const override
    {
        const std::scoped_lock lock(m_guard);
        return m_intercepted;
    }
    [[nodiscard]] std::optional<Value> CallOperator(SandboxOperator op, const UserCallableParams& params) const override
    {
        const auto* operands = params.extraPosArgs.GetIf<ValuesList>();
        if (!operands || params.context.IsNone())
        {
            throw std::logic_error("no operands or context");
        }
        std::string question = std::to_string(static_cast<int>(op));
        for (const auto& operand : *operands)
        {
            const auto* number = operand.GetIf<int64_t>();
            question += " " + (number ? std::to_string(*number) : operand.IsString() ? "str"
                                                              : UndefinedOf(operand) ? "undefined"
                                                                                     : "other");
        }
        {
            const std::scoped_lock lock(m_guard);
            m_asked.push_back(question);
        }
        if (op == SandboxOperator::Subtract)
        {
            return Value("minus");
        }
        if (op == SandboxOperator::Multiply || op == SandboxOperator::Power)
        {
            const auto* right = (*operands)[1].GetIf<int64_t>();
            if (right && *right > 100)
            {
                throw std::runtime_error("result too large");
            }
        }
        return std::nullopt;
    }

    void Intercept(SandboxOperatorSet intercepted)
    {
        const std::scoped_lock lock(m_guard);
        m_intercepted = intercepted;
    }
    [[nodiscard]] std::vector<std::string> TakeAsked() const
    {
        const std::scoped_lock lock(m_guard);
        return std::exchange(m_asked, {});
    }

private:
    mutable std::mutex m_guard;
    SandboxOperatorSet m_intercepted;
    mutable std::vector<std::string> m_asked;
};

constexpr SandboxOperatorSet AllOperators = (SandboxOperatorBit(SandboxOperator::UnaryMinus) << 1U) - 1U;

// Answers `left + right` with a view into the left operand, a temporary of the call (docs/tasks/0661)
class ViewAnsweringPolicy final : public ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<Value> NativeAttribute(const Value&, std::string_view) const override { return std::nullopt; }
    [[nodiscard]] SandboxOperatorSet InterceptedOperators() const override { return SandboxOperatorBit(SandboxOperator::Add); }
    [[nodiscard]] std::optional<Value> CallOperator(SandboxOperator /*op*/, const UserCallableParams& params) const override
    {
        std::string_view left;
        const auto* operands = params.extraPosArgs.GetIf<ValuesList>();
        if (!operands || !(*operands)[0].AsString(left))
        {
            return std::nullopt;
        }
        return Value(left.substr(1));
    }
};

// Answers the attribute `tail` with a view into the object, a temporary of the call, and any other with a list that holds
// a view into the name (docs/tasks/0665)
class ViewAttributePolicy final : public ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<Value> NativeAttribute(const Value& obj, std::string_view name) const override
    {
        if (name != "tail")
        {
            return Value(ValuesList{ Value(name.substr(1)) });
        }
        if (std::string_view text; obj.AsString(text))
        {
            return Value(text.substr(1));
        }
        if (std::wstring_view text; obj.AsWString(text))
        {
            return Value(text.substr(1));
        }
        return std::nullopt;
    }
};

class ThrowingSetPolicy final : public ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<Value> NativeAttribute(const Value&, std::string_view) const override { return std::nullopt; }
    [[nodiscard]] SandboxOperatorSet InterceptedOperators() const override { throw std::runtime_error("no set"); }
};

std::string RenderOrError(TemplateEnv& env, const std::string& source, ErrorInfo* errorOut = nullptr, const ValuesMap& params = {})
{
    auto tpl = env.FromString(source);
    if (!tpl)
    {
        return "load error: " + tpl.error().ToString();
    }
    auto result = tpl->RenderAsString(params);
    if (!result)
    {
        if (errorOut)
        {
            *errorOut = result.error();
        }
        return "error: " + result.error().ToString();
    }
    return *result;
}
} // namespace

TEST(PublicSandboxPolicyTest, ARefusedAttributeIsASecurityErrorOnUse)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    // Printed or tested, a refused attribute is an undefined value
    EXPECT_EQ("[]", RenderOrError(env, "[{{ ''.__class__ }}]"));
    EXPECT_EQ("False", RenderOrError(env, "{{ x.__class__ is defined }}", nullptr, { { "x", 1 } }));
    // Called, it fails as Jinja2's SecurityError
    ErrorInfo error;
    const auto text = RenderOrError(env, "{{ ''.__class__() }}", &error);
    EXPECT_EQ(ErrorCode::SecurityError, error.GetCode()) << text;
    EXPECT_NE(text.find("access to attribute '__class__' is unsafe."), std::string::npos) << text;
    // An undefined value the host made is described with the flag
    const auto refused = policy->NativeAttribute(Value(), "_x");
    ASSERT_TRUE(refused.has_value());
    const auto description = UndefinedOf(refused.value());
    ASSERT_TRUE(description.has_value());
    EXPECT_TRUE(description.value().security);
}

TEST(PublicSandboxPolicyTest, ThePolicyIsAskedAboutAttributesAndMethodsFoundOrNot)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    EXPECT_EQ("replaced|True|an attribute the engine lacks|b", RenderOrError(env, "{{ 'abc'.upper() }}|{{ 'abc'|attr('upper') is defined }}|{{ 'abc'.extra }}|{{ 'a b'.split()[1] }}"));
    const auto asked = policy->Asked();
    // The object reaches the policy as a public value: here the string
    EXPECT_NE(std::find(asked.begin(), asked.end(), "upper of 'abc'"), asked.end());
    EXPECT_NE(std::find(asked.begin(), asked.end(), "extra of 'abc'"), asked.end());
    EXPECT_NE(std::find(asked.begin(), asked.end(), "split of 'a b'"), asked.end());

    // A key a dict holds is data, not an attribute: only the name it does not hold is asked about
    EXPECT_EQ("1", RenderOrError(env, "{{ d.k }}{{ d.missing }}", nullptr, { { "d", ValuesMap{ { "k", 1 } } } }));
    const auto keys = policy->Asked();
    ASSERT_EQ(asked.size() + 1, keys.size());
    EXPECT_EQ("missing", keys.back());
}

// Every path to a method of an engine value asks: the call, a method kept and called later, a read through [] and
// |attr (they moved here from the engine's own policy tests with TemplateEnvImpl::SetSandboxPolicy, 0357 S4)
TEST(PublicSandboxPolicyTest, EveryPathToAMethodAsksThePolicy)
{
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const ToyPolicy>();
    for (const char* source : { "{{ 'x'.upper() }}", "{% set f = 'x'.upper %}{{ f() }}", "{{ 'x'['upper']() }}", "{{ ('x'|attr('upper'))() }}" })
    {
        EXPECT_EQ("replaced", RenderOrError(env, source)) << source;
    }
    // A method the policy leaves alone is the engine's
    EXPECT_EQ("x|False", RenderOrError(env, "{{ 'X'.lower() }}|{{ 'x'.absent is defined }}"));
}

namespace
{
// Refuses every attribute, as a SandboxedEnvironment whose is_safe_attribute returns False
class RefusingPolicy final : public ISandboxPolicy
{
public:
    [[nodiscard]] std::optional<Value> NativeAttribute(const Value&, std::string_view name) const override
    {
        UndefinedDescription refused;
        refused.name = std::string(name);
        refused.hint = "access to attribute '" + std::string(name) + "' is unsafe.";
        refused.security = true;
        return MakeUndefined(std::move(refused));
    }
};
} // namespace

// The data attributes of a number (real, imag, numerator, denominator, 0374) are attributes like any other: every
// path to them asks the policy, as Jinja2's getattr asks is_safe_attribute
TEST(PublicSandboxPolicyTest, NumberDataAttributesAskThePolicy)
{
    const ValuesMap params{ { "n", 5 }, { "f", 1.5 }, { "b", true } };
    const char* const sources[] = {
        "{{ n.real is defined }}",
        "{{ n|attr('real') is defined }}",
        "{{ f.imag is defined }}",
        "{{ b.numerator is defined }}",
        "{{ n.denominator is defined }}",
        "{{ n['real'] is defined }}",
        "{{ ([n]|map(attribute='real')|first) is defined }}",
        "{{ ([{'a': n}]|map(attribute='a.real')|first) is defined }}",
    };
    TemplateEnv plain;
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const RefusingPolicy>();
    for (const char* source : sources)
    {
        EXPECT_EQ("True", RenderOrError(plain, source, nullptr, params)) << source;
        EXPECT_EQ("False", RenderOrError(env, source, nullptr, params)) << source;
    }
    // Used, a refused one fails as Jinja2's SecurityError
    ErrorInfo error;
    const auto text = RenderOrError(env, "{{ [n]|sum(attribute='real') }}", &error, params);
    EXPECT_EQ(ErrorCode::SecurityError, error.GetCode()) << text;
    EXPECT_EQ("5", RenderOrError(plain, "{{ [n]|sum(attribute='real') }}", nullptr, params));
}

// A dictsort or items pair's tuple methods (0563) ask the policy as a tuple's do
TEST(PublicSandboxPolicyTest, PairMethodsAskThePolicy)
{
    TemplateEnv plain;
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const RefusingPolicy>();
    for (const char* source : { "{{ ({'a': 1}|dictsort|first).count is defined }}", "{{ ({'a': 1}|items|first)|attr('index') is defined }}" })
    {
        EXPECT_EQ("True", RenderOrError(plain, source)) << source;
        EXPECT_EQ("False", RenderOrError(env, source)) << source;
    }
    ErrorInfo error;
    const auto text = RenderOrError(env, "{{ ({'a': 1}|dictsort|first).index('a') }}", &error);
    EXPECT_EQ(ErrorCode::SecurityError, error.GetCode()) << text;
    EXPECT_EQ("0|1", RenderOrError(plain, "{{ ({'a': 1}|dictsort|first).index('a') }}|{{ ({'a': 1}|items|first).count(1) }}"));
}

// A template object reaches the policy with its class: `loop` and a namespace as snapshots, a macro and a global
// function as empty maps of class "Macro" and "function" (0357 S3)
TEST(PublicSandboxPolicyTest, TemplateObjectsReachThePolicyWithTheirClass)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    EXPECT_EQ("||1|", RenderOrError(env, "{% macro m() %}{% endmacro %}{{ m.a }}|{{ range.b }}|{% for x in 'a' %}{{ loop.index }}{% endfor %}|{{ namespace(n=1).c }}"));
    const auto asked = policy->Asked();
    for (const char* expected : { "a of Macro", "b of function", "index of LoopContext", "c of Namespace" })
    {
        EXPECT_NE(std::find(asked.begin(), asked.end(), expected), asked.end()) << expected;
    }
}

// loop['index'] is an attribute of `loop` to the sandbox, as loop.index is
TEST(PublicSandboxPolicyTest, ALoopSubscriptAsksThePolicy)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    EXPECT_EQ("12[]22[]", RenderOrError(env, "{% for i in [1, 2] %}{{ loop['index'] }}{{ loop['length'] }}[{{ loop['nope'] }}]{% endfor %}"));
    const auto asked = policy->Asked();
    for (const char* expected : { "index of LoopContext", "length of LoopContext", "nope of LoopContext" })
    {
        EXPECT_NE(std::find(asked.begin(), asked.end(), expected), asked.end()) << expected;
    }
}

TEST(PublicSandboxPolicyTest, AClassGlobalReachesThePolicyAsAType)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    RenderOrError(env, "{{ dict.a }}|{{ cycler.b }}|{{ range.c }}");
    const auto asked = policy->Asked();
    for (const char* expected : { "a of type", "b of type", "c of function" })
    {
        EXPECT_NE(std::find(asked.begin(), asked.end(), expected), asked.end()) << expected;
    }
}

TEST(PublicSandboxPolicyTest, TheEnginesFormatAsksAboutFieldAttributes)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    // Jinja2: '{0.__class__}|'.format(x) is '|' in a sandbox; a field reads what the sandbox lets it read
    EXPECT_EQ("|", RenderOrError(env, "{{ '{0.__class__}|'.format('s') }}"));
    EXPECT_EQ("an attribute the engine lacks", RenderOrError(env, "{{ '{0.extra}'.format('s') }}"));
    EXPECT_EQ("a-1", RenderOrError(env, "{{ '{}-{n}'.format('a', n=1) }}"));
    // format_map's fields too (docs/tasks/0443)
    EXPECT_EQ("|", RenderOrError(env, "{{ '{x.__class__}|'.format_map({'x': 's'}) }}"));
    EXPECT_EQ("an attribute the engine lacks", RenderOrError(env, "{{ '{x.extra}'.format_map({'x': 's'}) }}"));
}

TEST(PublicSandboxPolicyTest, APolicyMayFormatItself)
{
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const FormattingPolicy>();
    EXPECT_EQ("format {}-{} 2", RenderOrError(env, "{{ '{}-{}'.format(1, 2) }}"));
    // A Markup's format too; its result is the policy's, not made Markup
    EXPECT_EQ("format &lt;{}&gt; 1", RenderOrError(env, "{{ ('<{}>'|e).format('x') }}"));
    // format_map is asked with formatMap set, its one argument the mapping (docs/tasks/0443)
    EXPECT_EQ("map {a} 1", RenderOrError(env, "{{ '{a}'.format_map({'a': 1}) }}"));
    EXPECT_EQ("map &lt;{a}&gt; 1", RenderOrError(env, "{{ ('<{a}>'|e).format_map({'a': 1}) }}"));
}

TEST(PublicSandboxPolicyTest, ImmutableContainersRefuseTheMethodsThatChangeThem)
{
    TemplateEnv plain;
    EXPECT_EQ("None[1, 2]", RenderOrError(plain, "{% set l = [1] %}{{ l.append(2) }}{{ l }}"));
    TemplateEnv env;
    env.GetSettings().immutableContainers = true;
    for (const char* source : { "{{ [].append(1) }}", "{% set d = {} %}{{ d.update({'a': 1}) }}", "{{ [3, 1].sort() }}" })
    {
        ErrorInfo error;
        const auto text = RenderOrError(env, source, &error);
        EXPECT_EQ(ErrorCode::SecurityError, error.GetCode()) << source << ": " << text;
        EXPECT_NE(text.find("is unsafe."), std::string::npos) << source << ": " << text;
    }
    ErrorInfo error;
    RenderOrError(env, "{{ [].append(1) }}", &error);
    EXPECT_NE(error.ToString().find("access to attribute 'append' of 'list' object is unsafe."), std::string::npos) << error.ToString();
    EXPECT_EQ("11[3, 1]", RenderOrError(env, "{% set l = [3, 1] %}{{ l.index(1) }}{{ l.count(3) }}{{ l.copy() }}"));
}

TEST(PublicSandboxPolicyTest, WideTemplatesAreAskedToo)
{
    auto policy = std::make_shared<const ToyPolicy>();
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    auto tpl = env.FromString(L"[{{ x.__class__ }}]{{ 'abc'.upper() }}");
    ASSERT_TRUE(tpl) << tpl.error().ToString();
    EXPECT_EQ(L"[]replaced", tpl->RenderAsString({ { "x", 1 } }).value());
}

TEST(PublicSandboxPolicyTest, ATemplateKeepsThePolicyItWasLoadedWith)
{
    TemplateEnv env;
    auto loose = env.FromString("{{ 'abc'.upper() }}");
    ASSERT_TRUE(loose) << loose.error().ToString();
    env.GetSettings().sandboxPolicy = std::make_shared<const ToyPolicy>();
    auto sandboxed = env.FromString("{{ 'abc'.upper() }}");
    ASSERT_TRUE(sandboxed) << sandboxed.error().ToString();
    EXPECT_EQ("ABC", loose->RenderAsString({}).value());
    EXPECT_EQ("replaced", sandboxed->RenderAsString({}).value());
    // Unset again: templates loaded from now on have none
    env.GetSettings().sandboxPolicy.reset();
    EXPECT_EQ("ABC", RenderOrError(env, "{{ 'abc'.upper() }}"));
    EXPECT_EQ("replaced", sandboxed->RenderAsString({}).value());
}

TEST(PublicSandboxPolicyTest, SettingsCompareThePolicyByIdentity)
{
    Settings a;
    Settings b;
    EXPECT_EQ(a, b);
    auto policy = std::make_shared<const ToyPolicy>();
    a.sandboxPolicy = policy;
    EXPECT_NE(a, b);
    b.sandboxPolicy = policy;
    EXPECT_EQ(a, b);
    b.sandboxPolicy = std::make_shared<const ToyPolicy>();
    EXPECT_NE(a, b);
    b.sandboxPolicy = policy;
    b.immutableContainers = true;
    EXPECT_NE(a, b);
}

// x.__class__ (docs/tasks/0476) is the policy's to refuse on every path to it, and without a policy the class
TEST(PublicSandboxPolicyTest, TheClassOfAValueAsksThePolicy)
{
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const ToyPolicy>();
    EXPECT_EQ("False|False|False|False", RenderOrError(env, "{{ 'a'.__class__ is defined }}|{{ 'a'['__class__'] is defined }}|{{ ('a'|attr('__class__')) is defined }}|{{ {}.__class__ is defined }}"));
    TemplateEnv plain;
    EXPECT_EQ("<class 'str'>|<class 'str'>|<class 'str'>|<class 'dict'>", RenderOrError(plain, "{{ 'a'.__class__ }}|{{ 'a'['__class__'] }}|{{ 'a'|attr('__class__') }}|{{ {}.__class__ }}"));
}

// docs/tasks/0412: Jinja2's intercepted_binops and intercepted_unops
TEST(PublicSandboxPolicyTest, AnInterceptedOperatorCallsThePolicyAndFallsBackWhereItDeclines)
{
    auto policy = std::make_shared<OperatorPolicy>(AllOperators);
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    EXPECT_EQ("3|minus|12|3.5|3|49|1|5|-5", RenderOrError(env, "{{ 1 + 2 }}|{{ 7 - 2 }}|{{ 3 * 4 }}|{{ 7 / 2 }}|{{ 7 // 2 }}|{{ 7 ** 2 }}|{{ 7 % 2 }}|{{ +x }}|{{ -x }}", nullptr, { { "x", 5 } }));
    const std::vector<std::string> expected{ "0 1 2", "1 7 2", "2 3 4", "3 7 2", "4 7 2", "5 7 2", "6 7 2", "7 5", "8 5" };
    EXPECT_EQ(expected, policy->TakeAsked());
    // The engine's own operator, strings, Markup and % formatting among them
    EXPECT_EQ("ab|xxx|[1, 2]|x 3", RenderOrError(env, "{{ 'a' + 'b' }}|{{ 'x' * 3 }}|{{ [1] + [2] }}|{{ 'x %s' % 3 }}"));
    EXPECT_EQ(4U, policy->TakeAsked().size());
    // Not interceptable
    EXPECT_EQ("12|True|True|2|False", RenderOrError(env, "{{ 1 ~ 2 }}|{{ 1 < 2 }}|{{ 1 in [1] }}|{{ 1 and 2 }}|{{ not 1 }}"));
    EXPECT_TRUE(policy->TakeAsked().empty());
    // An undefined operand is one for the policy, and the engine's operator fails on it
    ErrorInfo error;
    const auto text = RenderOrError(env, "{{ missing + 1 }}", &error);
    EXPECT_EQ(ErrorCode::UndefinedError, error.GetCode()) << text;
    EXPECT_EQ(std::vector<std::string>{ "0 undefined 1" }, policy->TakeAsked());
}

TEST(PublicSandboxPolicyTest, AnInterceptingPolicyCanRefuseALargeResult)
{
    auto policy = std::make_shared<OperatorPolicy>(SandboxOperatorBit(SandboxOperator::Multiply) | SandboxOperatorBit(SandboxOperator::Power));
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    for (const auto* source : { "{{ 'x' * 10 ** 9 }}", "{{ 'x' * 1000000000 }}", "{{ 2 ** 1000 }}", "{% set n = 10 ** 9 %}{{ n }}", "{{ ('x' * n)|length }}" })
    {
        const auto text = RenderOrError(env, source, nullptr, { { "n", 1000000 } });
        EXPECT_NE(text.find(std::string(source) == "{% set n = 10 ** 9 %}{{ n }}" ? "1000000000" : "result too large"), std::string::npos) << source << ": " << text;
    }
    EXPECT_EQ("1024|xx|3", RenderOrError(env, "{{ 2 ** 10 }}|{{ 'x' * 2 }}|{{ 1 + 2 }}"));
}

TEST(PublicSandboxPolicyTest, AnInterceptedOperationIsNeverFolded)
{
    auto policy = std::make_shared<OperatorPolicy>(AllOperators);
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    auto tpl = env.FromString("{{ 1 + 2 }}{{ -1 }}{{ (2 * 3)|string }}{% if false %}{{ 4 + 4 }}{% endif %}");
    ASSERT_TRUE(tpl) << tpl.error().ToString();
    EXPECT_TRUE(policy->TakeAsked().empty());
    for (int i = 0; i != 2; ++i)
    {
        EXPECT_EQ("3-16", tpl->RenderAsString({}).value());
        EXPECT_EQ((std::vector<std::string>{ "0 1 2", "8 1", "2 2 3" }), policy->TakeAsked());
    }
}

// docs/tasks/0660: an argument a filter passes on to its test or filter is evaluated once, before the call, as
// Jinja2 evaluates it: not once per item, and not never for no item
TEST(PublicSandboxPolicyTest, AFilterArgumentIsEvaluatedOncePerCall)
{
    auto policy = std::make_shared<OperatorPolicy>(AllOperators);
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    const std::vector<std::string> plusOnce{ "0 0 1" };
    EXPECT_EQ("[2, 3]", RenderOrError(env, "{{ [1, 2, 3]|select('gt', 0 + 1)|list }}"));
    EXPECT_EQ(plusOnce, policy->TakeAsked());
    EXPECT_EQ("[]", RenderOrError(env, "{{ []|select('gt', 0 + 1)|list }}"));
    EXPECT_EQ(plusOnce, policy->TakeAsked());
    EXPECT_EQ("[1]", RenderOrError(env, "{{ [1]|map('int', default=-1)|list }}"));
    EXPECT_EQ(std::vector<std::string>{ "8 1" }, policy->TakeAsked());
    EXPECT_EQ("3|[]", RenderOrError(env, "{{ '3'|int(default=-1) }}|{{ none|map(attribute='a', default=0 + 1)|list }}"));
    EXPECT_EQ((std::vector<std::string>{ "8 1", "0 0 1" }), policy->TakeAsked());
    // A policy that refuses the operator fails the render, as Jinja2's does, whether or not an item uses the value
    EXPECT_NE(std::string::npos, RenderOrError(env, "{{ []|select('gt', 2 * 1000)|list }}").find("result too large"));
    EXPECT_NE(std::string::npos, RenderOrError(env, "{{ [1]|reject('lt', 2 ** 1000)|list }}").find("result too large"));
    EXPECT_EQ((std::vector<std::string>{ "2 2 1000", "5 2 1000" }), policy->TakeAsked());
    // applymacro evaluates its arguments when no macro is found too
    EXPECT_EQ("|", RenderOrError(env, "{{ [1]|applymacro(macro='nosuch', a=0 + 1) }}|{{ [1]|applymacro(macro=none, a=2 + 3) }}"));
    EXPECT_EQ((std::vector<std::string>{ "0 0 1", "0 2 3" }), policy->TakeAsked());
    // Literals stay as they are: the call asks nothing
    EXPECT_EQ("[2, 3]|[1]", RenderOrError(env, "{{ [1, 2, 3]|select('gt', 1)|list }}|{{ ['x']|map('default', 1)|map('int', default=1)|list }}"));
    EXPECT_TRUE(policy->TakeAsked().empty());
    // A wide template takes the same path
    auto wide = env.FromString(L"{{ [1, 2, 3]|select('gt', 0 + 1)|list }}");
    ASSERT_TRUE(wide) << wide.error().ToString();
    EXPECT_EQ(L"[2, 3]", wide->RenderAsString({}).value());
    EXPECT_EQ(plusOnce, policy->TakeAsked());
}

TEST(PublicSandboxPolicyTest, NothingIsInterceptedWithoutAPolicyOrWithAnEmptySet)
{
    TemplateEnv plain;
    EXPECT_EQ("3|-1", RenderOrError(plain, "{{ 1 + 2 }}|{{ -1 }}"));
    auto policy = std::make_shared<OperatorPolicy>(0);
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    EXPECT_EQ("5|-1", RenderOrError(env, "{{ 7 - 2 }}|{{ -1 }}"));
    EXPECT_TRUE(policy->TakeAsked().empty());
}

TEST(PublicSandboxPolicyTest, AnInterceptedWideTemplateAsksThePolicy)
{
    auto policy = std::make_shared<OperatorPolicy>(AllOperators);
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = policy;
    auto tpl = env.FromString(L"{{ 1 + x }}|{{ 7 - 2 }}|{{ 'a' + 'b' }}|{{ '%s' % x }}");
    ASSERT_TRUE(tpl) << tpl.error().ToString();
    EXPECT_EQ(L"3|minus|ab|2", tpl->RenderAsString({ { "x", 2 } }).value());
    EXPECT_EQ(4U, policy->TakeAsked().size());
}

TEST(PublicSandboxPolicyTest, TheSetIsReadAtEachTemplateLoad)
{
    auto policy = std::make_shared<OperatorPolicy>(0);
    TemplateEnv env;
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("inc", "{{ 7 - 2 }}");
    fs->AddFile("mod", "{% macro f() %}{{ 7 - 2 }}{% endmacro %}");
    fs->AddFile("later", "{{ 7 - 2 }}");
    env.AddFilesystemHandler("", fs);
    env.GetSettings().sandboxPolicy = policy;
    env.GetSettings().cacheSize = 100;
    auto before = env.FromString("{{ 7 - 2 }}|{% include 'inc' %}|{% import 'mod' as m %}{{ m.f() }}");
    ASSERT_TRUE(before) << before.error().ToString();
    auto loaded = env.LoadTemplate("later");
    ASSERT_TRUE(loaded) << loaded.error().ToString();
    policy->Intercept(SandboxOperatorBit(SandboxOperator::Subtract));
    // Its own operator keeps what it was loaded with; what it loads now is loaded with the set as it is now
    EXPECT_EQ("5|minus|minus", before->RenderAsString({}).value());
    EXPECT_EQ("5", loaded->RenderAsString({}).value());
    auto after = env.FromString("{{ 7 - 2 }}");
    ASSERT_TRUE(after) << after.error().ToString();
    policy->Intercept(0);
    EXPECT_EQ("minus", after->RenderAsString({}).value());
}

TEST(PublicSandboxPolicyTest, AThrowingOperatorSetFailsTheLoad)
{
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const ThrowingSetPolicy>();
    const auto text = RenderOrError(env, "{{ 1 }}");
    EXPECT_NE(text.find("load error: "), std::string::npos) << text;
    EXPECT_NE(text.find("no set"), std::string::npos) << text;
}

// A tree loaded with an intercepting policy and run by a render without one fails closed (a host that dropped
// Settings::sandboxPolicy between loads, while the cache kept the included template)
TEST(PublicSandboxPolicyTest, AnInterceptedOperatorWithoutThePolicyFailsClosed)
{
    auto policy = std::make_shared<OperatorPolicy>(SandboxOperatorBit(SandboxOperator::Subtract));
    TemplateEnv env;
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("inc", "{{ 7 - 2 }}");
    env.AddFilesystemHandler("", fs);
    env.GetSettings().cacheSize = 100;
    env.GetSettings().sandboxPolicy = policy;
    EXPECT_EQ("minus", RenderOrError(env, "{% include 'inc' %}"));
    env.GetSettings().sandboxPolicy = nullptr;
    ErrorInfo error;
    const auto text = RenderOrError(env, "{% include 'inc' %}", &error);
    EXPECT_EQ(ErrorCode::SecurityError, error.GetCode()) << text;
}

TEST(PublicSandboxPolicyTest, AViewIntoAnOperandOutlivesTheCall)
{
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const ViewAnsweringPolicy>();
    // The operand `s ~ s`, 40 characters, is freed when the call returns
    EXPECT_EQ(std::string(39, 'a'), RenderOrError(env, "{{ (s ~ s) + 1 }}", nullptr, { { "s", std::string(20, 'a') } }));
}

TEST(PublicSandboxPolicyTest, AViewIntoTheObjectOrTheNameOutlivesTheAttributeRead)
{
    TemplateEnv env;
    env.GetSettings().sandboxPolicy = std::make_shared<const ViewAttributePolicy>();
    const ValuesMap params{ { "s", std::string(20, 'a') } };
    const char* const source = "{{ (s ~ s).tail }}|{% set r = (s ~ s).tail %}{{ r }}|{% set r = s|attr('n' ~ s ~ s) %}{{ r[0] }}";
    const std::string tail(39, 'a');
    EXPECT_EQ(tail + "|" + tail + "|" + tail + "a", RenderOrError(env, source, nullptr, params));
    TemplateW wide(&env);
    ASSERT_TRUE(wide.Load(L"{{ (s ~ s).tail }}|{% set r = (s ~ s).tail %}{{ r }}").has_value());
    EXPECT_EQ(std::wstring(39, L'a') + L"|" + std::wstring(39, L'a'), wide.RenderAsString(params).value());
}
