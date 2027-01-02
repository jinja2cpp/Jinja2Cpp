#include "undefined.h"

#include "big_int.h"
#include "engine_errors.h"
#include "host_object.h"
#include "internal_value.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "value_visitors.h"

#include <jinja2cpp/template_env.h>

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace jinja2
{
inline namespace v2
{

namespace
{
UndefinedPolicy PolicyOf(const RenderContext* context)
{
    if (!context)
    {
        return UndefinedPolicy::Default;
    }
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): GetRendererCallback is a non-const accessor of the callback the context only exposes through const
    auto* callback = const_cast<RenderContext*>(context)->GetRendererCallback();
    return callback ? callback->GetSettings().undefinedPolicy : UndefinedPolicy::Default;
}

// Longer texts of an undefined value are counted; shorter ones are bounded by the size of the value itself
constexpr std::size_t UncountedUndefinedText = 64;

// What Jinja2 gives for the `super` of the reference to the last block of its chain (BlockReference.super)
std::optional<InternalValue> MissingParentBlock(const RenderContext* context, const Callable& callable, std::string_view name)
{
    if (!context || name != "super")
    {
        return std::nullopt;
    }
    const auto block = BlockReferenceAttribute(callable, "name");
    if (block.IsUndefined())
    {
        return std::nullopt;
    }
    return MakeUndefinedWithHint(*context, NoParentBlock(AsString(block)));
}

std::string Repr(const InternalValue& val)
{
    std::string result;
    Apply<visitors::ValueRenderer<char>>(val, result, true);
    return result;
}
} // namespace

// Jinja2's object_type_repr: a builtin type by its name, an engine class with its module
// (jinja2.utils.Namespace, jinja2.runtime.LoopContext, jinja2.runtime.Macro), followed by
// "object". A host object is named by its own class
std::string ObjectTypeRepr(const InternalValue& obj)
{
    if (obj.IsNone())
    {
        return "None";
    }
    if (!GetHostObject(obj))
    {
        const auto map = AsMap(obj);
        if (const char* objectClass = map ? map->GetObjectClass() : nullptr)
        {
            const std::string_view name(objectClass);
            const char* module = name == "TemplateModule"                               ? "jinja2.environment."
                                 : name == "LoopContext" || name == "TemplateReference" ? "jinja2.runtime."
                                                                                        : "jinja2.utils.";
            return module + std::string(name) + " object";
        }
        const auto* callable = GetIf<Callable>(&obj);
        if (callable && callable->GetKind() == Callable::Macro)
        {
            return "jinja2.runtime.Macro object";
        }
        if (obj.IsMarkup() && IsStringValue(obj))
        {
            return "markupsafe.Markup object";
        }
        if (const auto list = AsList(obj); list && list->GetFieldNames())
        {
            return "jinja2.filters._GroupTuple object";
        }
    }
    return std::string(Apply<visitors::PythonTypeNameGetter>(obj)) + " object";
}

InternalValue MakeUndefinedValue(UndefinedInfo info)
{
    // Each value has its own copy of the name, which the template can make long and look up for every item of a list
    if (const auto textSize = info.name.size() + info.hint.size(); textSize > UncountedUndefinedText)
    {
        CountWork(textSize);
        info.textCharge.Take(textSize);
    }
    const auto shared = MakeRef<const UndefinedInfo>(std::move(info));
    return InternalValue(UndefinedValue{ shared.get() });
}

std::optional<InternalValue> SandboxedNativeAttribute(const RenderContext* context, const InternalValue& obj, const std::string& name)
{
    const auto* policy = context ? context->GetSandboxPolicy() : nullptr;
    if (!policy || GetHostObject(obj))
    {
        return std::nullopt;
    }
    return policy->NativeAttribute(obj, name);
}

InternalValue MakeUndefined(const RenderContext& context, std::string name)
{
    UndefinedInfo info;
    info.policy = PolicyOf(&context);
    info.name = std::move(name);
    return MakeUndefinedValue(std::move(info));
}

InternalValue MakeResetUndefined(const RenderContext& context, std::string name, bool isContextName)
{
    UndefinedInfo info;
    info.policy = PolicyOf(&context);
    info.name = std::move(name);
    info.isReset = true;
    info.isContextName = isContextName;
    return MakeUndefinedValue(std::move(info));
}

InternalValue MakeUndefinedWithHint(const RenderContext& context, std::string hint)
{
    UndefinedInfo info;
    info.policy = PolicyOf(&context);
    info.hint = std::move(hint);
    return MakeUndefinedValue(std::move(info));
}

std::optional<InternalValue> MakeUndefinedOfClass(std::string_view className, std::string hint, const InternalValue* obj, const InternalValue* name)
{
    UndefinedInfo info;
    info.hint = std::move(hint);
    // Python's name of an undefined that was made by hand is None
    info.name = "None";
    const bool stringName = name ? IsStringValue(*name) : false;
    if (name && !name->IsNone())
    {
        info.name = stringName ? AsString(*name) : Repr(*name);
    }
    if (obj)
    {
        // Python's _undefined_message: an attribute for a string name, an element otherwise
        info.objType = ObjectTypeRepr(*obj);
        info.isAttr = stringName;
    }
    if (className == "StrictUndefined")
    {
        info.policy = UndefinedPolicy::Strict;
        if (info.hint.empty())
        {
            info.hint = "None is undefined";
        }
    }
    else if (className == "ChainableUndefined")
    {
        info.policy = UndefinedPolicy::Chainable;
    }
    else if (className == "DebugUndefined")
    {
        info.policy = UndefinedPolicy::Debug;
    }
    else if (className != "Undefined")
    {
        return std::nullopt;
    }
    return MakeUndefinedValue(std::move(info));
}

InternalValue MakeCondExprUndefined(unsigned line)
{
    UndefinedInfo info;
    info.condExprLine = line;
    return MakeUndefinedValue(std::move(info));
}

namespace
{
// The name of a missing key. An integer past MaxIntStrDigits digits has no decimal text to print
// (Python's IndexError message never prints it), so it is named by its size (docs/tasks/0568)
std::string KeyName(const InternalValue& key)
{
    if (const auto big = AsBigInt(key);
        big && (big->IsHuge() || big->InlineDecimal().size() - (big->Sign() < 0 ? 1 : 0) > MaxIntStrDigits))
    {
        return "<integer of " + std::to_string(BitLength(*big)) + " bits>";
    }
    // A key that holds such an integer (a tuple, a list) cannot print either; Python formats its message only when
    // it is read, so a render that never reads it does not fail
    try
    {
        return Repr(key);
    }
    catch (const TemplateRuntimeError&)
    {
        return "<key that cannot be printed>";
    }
}

std::string HintOf(const UndefinedInfo& info)
{
    if (info.condExprLine)
    {
        return "the inline if-expression on line " + std::to_string(info.condExprLine) + " evaluated to false and no else section was defined.";
    }
    return info.hint;
}
} // namespace

InternalValue MakeUndefined(const RenderContext* context, const InternalValue& obj, const InternalValue& key)
{
    if (GetUndefinedInfo(obj))
    {
        return obj;
    }
    if (context && context->GetSandboxPolicy() && IsStringValue(key))
    {
        if (auto replacement = SandboxedNativeAttribute(context, obj, AsString(key)))
        {
            return std::move(*replacement);
        }
    }
    // A key a host map has but reads as undefined (a JSON null or an empty reflected field,
    // task 0047) is not missing: it stays a plain undefined, which fails no use
    auto map = AsMap(obj);
    if (map && (IsStringValue(key) ? map->HasValue(AsString(key)) && !IsHiddenCallSlot(*map, AsString(key)) : map->FindItem(key).has_value()))
    {
        return InternalValue();
    }
    if (const auto* callable = GetIf<Callable>(&obj); callable && IsStringValue(key))
    {
        if (auto missing = MissingParentBlock(context, *callable, AsString(key)))
        {
            return std::move(*missing);
        }
    }
    UndefinedInfo info;
    info.policy = PolicyOf(context);
    // Python looks up a string item as an attribute too, and names it so
    info.isAttr = IsStringValue(key);
    info.name = info.isAttr ? AsString(key) : KeyName(key);
    info.objType = ObjectTypeRepr(obj);
    return MakeUndefinedValue(std::move(info));
}

InternalValue MakeUndefinedAttr(const RenderContext* context, const InternalValue& obj, std::string name)
{
    if (auto replacement = SandboxedNativeAttribute(context, obj, name))
    {
        return std::move(*replacement);
    }
    if (const auto* callable = GetIf<Callable>(&obj))
    {
        if (auto missing = MissingParentBlock(context, *callable, name))
        {
            return std::move(*missing);
        }
    }
    UndefinedInfo info;
    info.policy = PolicyOf(context);
    info.isAttr = true;
    info.name = std::move(name);
    info.objType = ObjectTypeRepr(obj);
    return MakeUndefinedValue(std::move(info));
}

InternalValue MakeUndefinedItem(const RenderContext* context, const InternalValue& obj, std::string keyRepr)
{
    UndefinedInfo info;
    info.policy = PolicyOf(context);
    info.isAttr = false;
    info.name = std::move(keyRepr);
    info.objType = ObjectTypeRepr(obj);
    return MakeUndefinedValue(std::move(info));
}

std::string UndefinedMessage(const UndefinedInfo& info)
{
    if (auto hint = HintOf(info); !hint.empty())
    {
        return hint;
    }
    if (info.objType.empty())
    {
        return "'" + info.name + "' is undefined";
    }
    if (info.isAttr)
    {
        return "'" + info.objType + "' has no attribute '" + info.name + "'";
    }
    return info.objType + " has no element " + info.name;
}

std::string DebugUndefinedText(const UndefinedInfo& info)
{
    if (auto hint = HintOf(info); !hint.empty())
    {
        return "{{ undefined value printed: " + hint + " }}";
    }
    if (info.objType.empty())
    {
        return "{{ " + info.name + " }}";
    }
    // Python shows the repr of the name for attributes too
    auto name = info.isAttr ? Repr(InternalValue(info.name)) : info.name;
    return "{{ no such element: " + info.objType + "[" + name + "] }}";
}

InternalValue MakeUnsafeUndefined(const RenderContext& context, std::string hint)
{
    UndefinedInfo info;
    info.policy = PolicyOf(&context);
    info.hint = std::move(hint);
    info.security = true;
    return MakeUndefinedValue(std::move(info));
}

void ThrowUndefined(const UndefinedInfo& info)
{
    throw UndefinedError(UndefinedMessage(info), info.security);
}

std::optional<InternalValue> UndefinedField(const UndefinedInfo& info, std::string_view name)
{
    if (name == "_undefined_name")
    {
        if (info.name.empty())
        {
            return InternalValue(NoneValue{});
        }
        // A non-string key is kept as its repr: an int key is the int again
        int64_t number = 0;
        const auto* end = info.name.data() + info.name.size();
        if (!info.isAttr)
        {
            if (const auto parsed = std::from_chars(info.name.data(), end, number); parsed.ec == std::errc() && parsed.ptr == end)
            {
                return InternalValue(number);
            }
        }
        return InternalValue(info.name);
    }
    // Its class, which getattr finds on the object before __getattr__ (docs/tasks/0476)
    if (name == "__class__")
    {
        return MakeNamedClassObject(UndefinedClassName(info));
    }
    if (name == "_undefined_hint")
    {
        auto hint = HintOf(info);
        if (hint.empty())
        {
            return InternalValue(NoneValue{});
        }
        return InternalValue(hint);
    }
    return std::nullopt;
}

InternalValue UndefinedAttribute(const InternalValue& undefined, const UndefinedInfo& info, const std::string* attrName, const RenderContext& context)
{
    // The sandbox refuses a name that starts with an underscore; the first-character test keeps the common miss
    // (message.tool_calls) to one compare
    if (attrName && !attrName->empty() && attrName->front() == '_' && !context.GetSandboxPolicy())
    {
        if (auto field = UndefinedField(info, *attrName))
        {
            return std::move(*field);
        }
    }
    CheckUndefinedUse(undefined, UndefinedUse::Attribute);
    return undefined;
}

const char* UndefinedClassName(const UndefinedInfo& info)
{
    switch (info.policy)
    {
    case UndefinedPolicy::Strict:
        return "StrictUndefined";
    case UndefinedPolicy::Chainable:
        return "ChainableUndefined";
    case UndefinedPolicy::Debug:
        return "DebugUndefined";
    case UndefinedPolicy::Default:
        break;
    }
    return "Undefined";
}

} // namespace v2
} // namespace jinja2
