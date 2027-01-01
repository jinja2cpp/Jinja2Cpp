#ifndef JINJA2CPP_SRC_EXPRESSION_EVALUATOR_H
#define JINJA2CPP_SRC_EXPRESSION_EVALUATOR_H

#include "internal_value.h"
#include "loop_attr.h"
#include "lookup_result.h"
#include "dialect.h"
#include "node_arena.h"
#include <jinja2cpp/sandbox_policy.h>
#include <jinja2cpp/utils/ordered_map.h>
#include "recursion_guard.h"
#include "render_context.h"
#include "slot_frame.h"
#include "small_vector.h"


#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace jinja2
{
inline namespace v2
{

class ExpressionEvaluatorBase : public ArenaNode
{
public:
    static constexpr KindRange Family{ NodeKind::FullExpr, NodeKind::CallExpr };
    using FamilyOwner = ExpressionEvaluatorBase;

    ExpressionEvaluatorBase() = default;
    ExpressionEvaluatorBase(const ExpressionEvaluatorBase&) = delete;
    ExpressionEvaluatorBase& operator=(const ExpressionEvaluatorBase&) = delete;
    ExpressionEvaluatorBase& operator=(ExpressionEvaluatorBase&&) = delete;

    virtual InternalValue Evaluate(RenderContext& values) = 0;
    // The value without a copy when it already lives somewhere (a variable's scope slot, a
    // constant), else null and the caller uses Evaluate. The reference is valid only until
    // the next expression is evaluated: consume it before evaluating anything else
    virtual LookupResult EvaluateRef(RenderContext& /*values*/) { return {}; }
    // A constant or a plain variable: evaluating it runs no template code that could change
    // a variable
    [[nodiscard]] virtual bool IsPure(const NodeArena& /*nodes*/) const { return false; }
    // The value of a template literal, else null. A virtual, as parse-time dynamic_casts
    // show up in Load
    [[nodiscard]] virtual const InternalValue* GetConstant(const NodeArena& /*nodes*/) const { return nullptr; }
    // The same in a sealed tree, for a render that asks (a render that writes each piece, PieceOf)
    [[nodiscard]] virtual const InternalValue* ConstantAt(const ArenaView& /*nodes*/) const { return nullptr; }
    // Jinja2's optimizer evaluates it when the template is compiled (as_const): literals and
    // operators, subscripts and the filters that do not need the context, on such
    // operands. A `~` chain of these is joined with str(), which drops Markup
    [[nodiscard]] virtual bool IsFoldable(const NodeArena& /*nodes*/) const { return false; }
    // Jinja2 also evaluates a foldable test, or the left operand of `and`/`or`, when it
    // compiles the template and folds by the side it picks (CondExpr.as_const). Such a test has
    // the same value on every render, so the render decides it. PrepareFold, at Load, is
    // IsFoldable that also says whether the value may fold by such a choice (FoldBits), and
    // records that of the operands in one walk; then IsFoldableAt evaluates the tests. An
    // error while evaluating one means not foldable, as in Jinja2. IsFoldableAt is called only
    // on a node whose PrepareFold has run and was not 0, so by default it is true
    virtual std::uint8_t PrepareFold(const NodeArena& nodes);
    [[nodiscard]] virtual bool IsFoldableAt(RenderContext& values) const;
    // Writes what Evaluate gives. A node that EvaluateRef can read in place overrides this, to write the value without a copy
    virtual void Render(OutStream& stream, RenderContext& values);
protected:
    // Only the arena moves a node, when it seals the tree into one buffer
    ExpressionEvaluatorBase(ExpressionEvaluatorBase&&) = default;
    // Nothing destroys a node through its base: the arena destroys only the nodes that own
    // something, each as its own class, and leaves the others (0118 P5b)
    ~ExpressionEvaluatorBase() = default;
};

using Expression = ExpressionEvaluatorBase;

// Whether Jinja2's compiler, which folds `{{ expr }}` (visit_Output) when its as_const and str() succeed, folds
// that of an expression whose PrepareFold is not 0 (byChoice: FoldByChoice). Evaluates it: an error, or a strict
// undefined that str() refuses, means Jinja2 evaluates it at run time (Impossible). Asked only by a render that
// writes each piece (FoldedOutputRenderer, docs/tasks/0505). When it folds, the value is kept for key, the
// renderer that writes it next (RenderContext::KeepFoldedValue), so that it is not evaluated twice. An allocation
// failure or an exceeded limit fails the render here
bool OutputFoldsAt(RenderContext& values, NodeRef<ExpressionEvaluatorBase> expr, bool byChoice, const void* key);

// What Expression::PrepareFold says of a value: Jinja2 folds it always, or by a choice
enum FoldBits : std::uint8_t
{
    FoldAlways = 1,
    FoldByChoice = 2
};

struct CallParams
{
    InternalDict kwParams;
    std::vector<InternalValue> posParams;
};

inline bool operator==(const CallParams& lhs, const CallParams& rhs)
{
    if (lhs.kwParams != rhs.kwParams)
    {
        return false;
    }
    if (lhs.posParams != rhs.posParams)
    {
        return false;
    }
    return true;
}

inline bool operator!=(const CallParams& lhs, const CallParams& rhs)
{
    return !(lhs == rhs);
}

struct CallParamsInfo
{
    OrderedMap<std::string, NodeRef<Expression>> kwParams;
    std::vector<NodeRef<Expression>> posParams;
};

// The arguments of a call, a filter or a test as parsed: f(*args, **kwargs) is unpacked when
// the call is evaluated, null when not written. A call without them is its CallParamsInfo
struct CallArgsInfo : CallParamsInfo
{
    NodeRef<Expression> dynArgs;
    NodeRef<Expression> dynKwargs;
};

inline void VisitCallParams(detail::RefChecker& refs, const CallParamsInfo& params)
{
    refs.All(params.kwParams);
    refs.All(params.posParams);
}

// A keyword argument of a call the tree keeps
struct ArenaKwParam
{
    ArenaText name;
    NodeRef<Expression> value;
};

// The arguments of a call written in the template, kept in its tree: positional ones in
// order, keyword ones in the order CallParamsInfo keeps them, then `*args` and `**kwargs`
struct ArenaCallParams
{
    ArenaSpan<NodeRef<Expression>> posParams;
    ArenaSpan<ArenaKwParam> kwParams;
    NodeRef<Expression> dynArgs;
    NodeRef<Expression> dynKwargs;

    // Whether the arguments are only known once the call is evaluated
    [[nodiscard]] bool HasUnpacking() const { return dynArgs || dynKwargs; }

    // Params: CallParamsInfo or CallArgsInfo
    template<typename Params>
    static ArenaCallParams Make(NodeArena& nodes, const Params& params);
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(posParams);
        refs(kwParams, [](detail::RefChecker& r, const ArenaKwParam& param) {
            r(param.name);
            r(param.value);
        });
        refs(dynArgs);
        refs(dynKwargs);
    }
};

struct ArgumentInfo
{
    std::string name;
    bool mandatory = false;
    InternalValue defaultVal;

    ArgumentInfo(std::string argName, bool isMandatory = false, InternalValue def = InternalValue()) // NOLINT(google-explicit-constructor)
        : name(std::move(argName))
        , mandatory(isMandatory)
        , defaultVal(std::move(def))
    {
    }
};

inline bool operator==(const ArgumentInfo& lhs, const ArgumentInfo& rhs)
{
    if (lhs.name != rhs.name)
    {
        return false;
    }
    if (lhs.mandatory != rhs.mandatory)
    {
        return false;
    }
    if (!(lhs.defaultVal == rhs.defaultVal))
    {
        return false;
    }
    return true;
}

inline bool operator!=(const ArgumentInfo& lhs, const ArgumentInfo& rhs)
{
    return !(lhs == rhs);
}

// The arguments a call binds by name: a handful at most, so a flat list that keeps the
// first few in place costs no allocation and a few compares per lookup
template<typename V>
class ArgumentsMap
{
public:
    using value_type = std::pair<std::string, V>;
    using Storage = SmallVector<value_type, 3>;
    using iterator = typename Storage::iterator;
    using const_iterator = typename Storage::const_iterator;

    [[nodiscard]] const_iterator find(std::string_view name) const
    {
        return std::find_if(m_items.begin(), m_items.end(), [name](const value_type& item) { return item.first == name; });
    }
    [[nodiscard]] iterator find(std::string_view name)
    {
        return std::find_if(m_items.begin(), m_items.end(), [name](const value_type& item) { return item.first == name; });
    }
    V& operator[](const std::string& name)
    {
        auto p = find(name);
        if (p != m_items.end())
        {
            return p->second;
        }
        return m_items.emplace_back(name, V()).second;
    }
    [[nodiscard]] const_iterator begin() const { return m_items.begin(); }
    [[nodiscard]] const_iterator end() const { return m_items.end(); }
    [[nodiscard]] iterator begin() { return m_items.begin(); }
    [[nodiscard]] iterator end() { return m_items.end(); }
    [[nodiscard]] std::size_t size() const { return m_items.size(); }
    [[nodiscard]] bool empty() const { return m_items.empty(); }

    // As for a map: the same names with the same values, in any order
    friend bool operator==(const ArgumentsMap& lhs, const ArgumentsMap& rhs)
    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }
        return std::all_of(lhs.begin(), lhs.end(), [&rhs](const value_type& item) {
            auto p = rhs.find(item.first);
            return p != rhs.end() && p->second == item.second;
        });
    }
    friend bool operator!=(const ArgumentsMap& lhs, const ArgumentsMap& rhs) { return !(lhs == rhs); }

private:
    Storage m_items;
};

// What a call binds at Load: a node per declared parameter, in the order of the declaration,
// null where the call passes none (the parameter then takes its declared default)
struct ParsedArgumentsInfo
{
    std::vector<NodeRef<Expression>> args;
    OrderedMap<std::string, NodeRef<Expression>> extraKwArgs;
    std::vector<NodeRef<Expression>> extraPosArgs;
    // The parameter the call gives both by position and by keyword (docs/tasks/0258), or null
    const ArgumentInfo* multipleValues = nullptr;
};

struct ParsedArguments
{
    ArgumentsMap<InternalValue> args;
    InternalDict extraKwArgs;
    std::vector<InternalValue> extraPosArgs;
    // The parameter the call gives both by position and by keyword (docs/tasks/0258), or null
    const ArgumentInfo* multipleValues = nullptr;

    InternalValue operator[](std::string_view name) const
    {
        const auto* p = args.find(name);
        if (p == args.end())
        {
            return InternalValue();
        }

        return p->second;
    }
};

inline bool operator==(const ParsedArguments& lhs, const ParsedArguments& rhs)
{
    if (lhs.args != rhs.args)
    {
        return false;
    }
    if (lhs.extraKwArgs != rhs.extraKwArgs)
    {
        return false;
    }
    if (lhs.extraPosArgs != rhs.extraPosArgs)
    {
        return false;
    }
    return true;
}

inline bool operator!=(const ParsedArguments& lhs, const ParsedArguments& rhs)
{
    return !(lhs == rhs);
}

class CompiledPercentFormat;
class ExpressionFilter;
class IfExpression;

class FullExpressionEvaluator final : public ExpressionEvaluatorBase
{
public:
    static constexpr NodeKind Kind = NodeKind::FullExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expression);
        refs(m_tester);
    }

    void SetExpression(NodeRef<Expression> expr)
    {
        m_expression = expr;
    }
    void SetTester(NodeRef<IfExpression> expr)
    {
        m_tester = expr;
    }
    // The expression, or a null link when a condition guards it (`a if c`): for a tag that
    // names a template, whose names Jinja2 reads only when they are literal
    [[nodiscard]] NodeRef<Expression> GetUnguarded() const { return m_tester ? NodeRef<Expression>() : m_expression; }
    // The value and the condition of `value if test else alt`, the latter null without one: the
    // Load's fold check follows the conditional step by step (FoldCheckPasses)
    [[nodiscard]] NodeRef<Expression> GetExpression() const { return m_expression; }
    [[nodiscard]] NodeRef<IfExpression> GetTester() const { return m_tester; }
    InternalValue Evaluate(RenderContext& values) override;
    LookupResult EvaluateRef(RenderContext& values) override { return m_expression && !m_tester ? values.Nodes()[m_expression].EvaluateRef(values) : LookupResult(); }
    [[nodiscard]] bool IsPure(const NodeArena& nodes) const override { return m_expression && !m_tester && nodes[m_expression].IsPure(nodes); }
    [[nodiscard]] const InternalValue* GetConstant(const NodeArena& nodes) const override { return m_expression && !m_tester ? nodes[m_expression].GetConstant(nodes) : nullptr; }
    [[nodiscard]] const InternalValue* ConstantAt(const ArenaView& nodes) const override { return m_expression && !m_tester ? nodes[m_expression].ConstantAt(nodes) : nullptr; }
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    void Render(OutStream& stream, RenderContext& values) override;
private:
    NodeRef<Expression> m_expression;
    NodeRef<IfExpression> m_tester;
};

class ValueRefExpression : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::NameRef;
    void VisitRefs(detail::RefChecker& refs) const { refs(m_valueName); }
    // `self` is a variable too
    static bool MatchesKind(NodeKind kind) { return kind == NodeKind::NameRef || kind == NodeKind::SelfRef; }

    // A reference to the variable `name`, which the tree keeps
    // Every use of a name in a tree shares its symbol, and so its lookup cache entry
    static NodeRef<ValueRefExpression> Make(NodeArena& nodes, std::string_view name)
    {
        const auto symbol = InternName(nodes, name);
        // The hash is at hand; another name of the same hash only makes a loop count as reading `loop`
        static const auto loopHash = HashedName::Hash("loop");
        if (symbol.hash == loopHash)
        {
            nodes.NoteLoopRead();
        }
        return nodes.Make<ValueRefExpression>(symbol);
    }

    explicit ValueRefExpression(const ArenaSymbol& symbol)
        : m_valueName(symbol.text)
        , m_nameHash(symbol.hash)
        , m_cacheSlot(symbol.cacheSlot)
    {
    }
    ValueRefExpression(const ValueRefExpression&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    ValueRefExpression(ValueRefExpression&&) = default;
    ValueRefExpression& operator=(const ValueRefExpression&) = delete;
    ValueRefExpression& operator=(ValueRefExpression&&) = delete;
    InternalValue Evaluate(RenderContext& values) override;
    LookupResult EvaluateRef(RenderContext& values) override;
    void Render(OutStream& stream, RenderContext& values) override;
    [[nodiscard]] bool IsPure(const NodeArena& /*nodes*/) const override { return true; }
    template<typename Nodes>
    [[nodiscard]] std::string_view GetName(const Nodes& nodes) const
    {
        return nodes.Text(m_valueName);
    }
    // The name is read from slot `slot` of the frame of `unit` (0117 P1)
    void SetSlot(SlotIndex slot, UnitId unit)
    {
        m_slot = slot;
        m_unit = unit;
    }
    [[nodiscard]] SlotIndex GetSlot() const { return m_slot; }
    [[nodiscard]] UnitId GetUnit() const { return m_unit; }
    template<typename Nodes>
    [[nodiscard]] HashedName GetHashedName(const Nodes& nodes) const
    {
        return HashedName{ GetName(nodes), m_nameHash };
    }
    [[nodiscard]] size_t GetNameHash() const { return m_nameHash; }

protected:
    // Nothing destroys a reference through this base; its name lives in the tree, so the
    // arena never destroys a reference at all (0118 P5b)
    ~ValueRefExpression() = default;

    static ArenaSymbol InternName(NodeArena& nodes, std::string_view name)
    {
        const auto hash = HashedName::Hash(name);
        return nodes.Intern(name, hash, [hash] { return LookupCache::NewSlot(hash); });
    }

private:
    // The slot's value, when the frame of the unit is installed and the slot bound
    [[nodiscard]] LookupResult ReadSlot(RenderContext& values) const;
    // The lookup by name of EvaluateRef: out of line, so that a slot read saves no registers
    // for it (docs/tasks/0513)
    [[nodiscard]] LookupResult FindByName(RenderContext& values) const;
    void MakeMissing(InternalValue& result, RenderContext& values) const;

    ArenaText m_valueName;
    size_t m_nameHash;
    uint32_t m_cacheSlot;
    SlotIndex m_slot;
    UnitId m_unit;
};

// The name `self` (docs/tasks/0139): the running template, unless a scope of it sets the name.
// The template makes it only when this asks for it
class SelfRefExpression final : public ValueRefExpression
{
public:
    static constexpr NodeKind Kind = NodeKind::SelfRef;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    static NodeRef<SelfRefExpression> Make(NodeArena& nodes)
    {
        return nodes.Make<SelfRefExpression>(InternName(nodes, "self"));
    }

    explicit SelfRefExpression(const ArenaSymbol& symbol)
        : ValueRefExpression(symbol)
    {
    }
    InternalValue Evaluate(RenderContext& values) override;
    LookupResult EvaluateRef(RenderContext& values) override;
};

class SubscriptExpression : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::SubscriptExpr;
    static bool MatchesKind(NodeKind kind) { return kind == NodeKind::SubscriptExpr || kind == NodeKind::LoopAttrExpr; }
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_value);
        refs.All(m_subscriptExprs, [](detail::RefChecker& r, const Index& idx) { r(idx.expr); });
    }

    explicit SubscriptExpression(NodeRef<Expression> value)
        : m_value(value)
    {
    }
    SubscriptExpression(const SubscriptExpression&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    SubscriptExpression(SubscriptExpression&&) = default;
    SubscriptExpression& operator=(const SubscriptExpression&) = delete;
    SubscriptExpression& operator=(SubscriptExpression&&) = delete;
    // Virtual while it owns its indices: LoopAttrExpression derives from it
    virtual ~SubscriptExpression() = default;
    InternalValue Evaluate(RenderContext& values) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    // x[expr], or x.name when attrName is set: x.name finds Python's methods before the
    // items, x[expr] the items first (Jinja2's getattr and getitem)
    void AddIndex(const NodeArena& nodes, NodeRef<Expression> value, std::string attrName = std::string());

    // For a call x.name(...): the name when the last index is an attribute, else null
    [[nodiscard]] const std::string* GetCallName() const
    {
        return !m_subscriptExprs.empty() && m_subscriptExprs.back().isAttr ? &m_subscriptExprs.back().attrName : nullptr;
    }
    // x without the last index. With forMutation, every list and dict on the way is made
    // one the template owns and stored back where it came from, so that a method that
    // changes it in place changes the variable (l.append(x), d['k'].append(x))
    InternalValue EvaluateReceiver(RenderContext& values, bool forMutation);
    // The whole expression, for a mutating method called on it
    InternalValue EvaluateMutable(RenderContext& values);
    // For the Load's fold check, which evaluates a subscript of a candidate as a step after it (FoldCheckPasses,
    // docs/tasks/0546): the value subscripted, whether every index folds in this render, and the indices applied
    // to an evaluated value
    [[nodiscard]] NodeRef<Expression> GetValue() const { return m_value; }
    [[nodiscard]] bool IndicesFoldAt(RenderContext& values) const;
    [[nodiscard]] InternalValue EvaluateWithValue(InternalValue value, RenderContext& values) const;

protected:
    struct Index
    {
        // Null for an attribute, which is looked up by attrName
        NodeRef<Expression> expr;
        std::string attrName;
        bool isAttr = false;
        // Some value kind has a method of this name (decided once, at parse time)
        bool maybeMethod = false;
        // A dict has a method of this name: x.name of a map then is no plain item lookup
        bool maybeDictMethod = false;
        // Loaded for an environment with a sandbox policy: the attribute is also asked of the policy (SandboxedSyntheticAttribute)
        bool sandboxed = false;
    };

    static InternalValue ApplyIndex(const InternalValue& cur, const Index& idx, RenderContext& values);
    // key is the evaluated item key, or null for an attribute
    static InternalValue LookupIndex(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values);
    InternalValue ApplyFirstIndex(const InternalValue& root, RenderContext& values) const;
    // x.name of a map: forced inline into Evaluate, whose frame then has the only stack canary (docs/tasks/0454)
    static InternalValue ReadMapAttribute(const MapRef& map, const InternalValue& root, const Index& idx, RenderContext& values);
    // LookupDefinedIndex with and without a sandbox policy. Apart, so that each returns one object, which is constructed
    // in the caller's storage
    static InternalValue LookupSandboxed(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values);
    static InternalValue LookupPlainIndex(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values);
    static InternalValue LookupDefinedIndex(const InternalValue& cur, const Index& idx, const InternalValue* key, RenderContext& values);
    InternalValue EvaluateIndices(InternalValue cur, size_t first, size_t count, RenderContext& values, bool forMutation) const;

    NodeRef<Expression> m_value;
    // Most subscripts are one attribute or item: a.b, x[0]
    SmallVector<Index, 1> m_subscriptExprs;
    // The first index is an attribute name or a constant, so the value it is applied to
    // can be read in place: nothing runs between reading the value and indexing it
    bool m_firstIndexIsPure = false;
};

// `loop.<attribute>`: a subscript of the name `loop` whose first index is one of the loop
// object's attributes, resolved at Load (0117 P1). When `loop` is a for loop's object the
// attribute is read directly; any other value bound to the name `loop` takes the generic
// subscript path
class LoopAttrExpression final : public SubscriptExpression
{
public:
    static constexpr NodeKind Kind = NodeKind::LoopAttrExpr;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    LoopAttrExpression(NodeRef<Expression> value, LoopAttr attr)
        : SubscriptExpression(value)
        , m_attr(attr)
    {
    }
    InternalValue Evaluate(RenderContext& values) override;

    // `loop.cycle(...)` called on a for loop's object: puts the argument for the current item
    // in `result` and returns true; false when `loop` is something else
    bool TryCallCycle(RenderContext& values, const ArenaCallParams& params, InternalValue& result) const;

private:
    // Puts in `value` what Evaluate does not read directly: more indices after the attribute (`isRead`), or another
    // value than a loop's object
    void ReadOther(InternalValue& value, bool isRead, RenderContext& values);

    LoopAttr m_attr;
};

class FilteredExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::FilteredExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expression);
        refs(m_filter);
    }

    // A constant operand is handed to the first filter at Load, which may prepare for it
    FilteredExpression(const NodeArena& nodes, NodeRef<Expression> expression, NodeRef<ExpressionFilter> filter);
    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    // The operand and the chain applied to it, for the Load's fold check, which evaluates a
    // chain's steps one filter at a time (FoldCheckPasses)
    [[nodiscard]] NodeRef<Expression> GetOperand() const { return m_expression; }
    [[nodiscard]] NodeRef<ExpressionFilter> GetFilter() const { return m_filter; }

private:
    NodeRef<Expression> m_expression;
    NodeRef<ExpressionFilter> m_filter;
};

class ConstantExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::ConstantExpr;
    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    void VisitRefs(detail::RefChecker& /*refs*/) const {}

    explicit ConstantExpression(InternalValue constant)
        : m_constant(std::move(constant))
    {}
    InternalValue Evaluate(RenderContext&) override
    {
        return m_constant;
    }
    LookupResult EvaluateRef(RenderContext&) override { return LookupResult(m_constant); }
    void Render(OutStream& stream, RenderContext& values) override;
    [[nodiscard]] bool IsPure(const NodeArena& /*nodes*/) const override { return true; }
    [[nodiscard]] const InternalValue* GetConstant(const NodeArena& /*nodes*/) const override { return &m_constant; }
    [[nodiscard]] const InternalValue* ConstantAt(const ArenaView& /*nodes*/) const override { return &m_constant; }
    [[nodiscard]] bool IsFoldable(const NodeArena& /*nodes*/) const override { return true; }
    [[nodiscard]] const InternalValue& GetValue() const { return m_constant; }
private:
    InternalValue m_constant;
};

// A None, bool, int or float literal kept in its node as an InternalValue that is never
// destroyed (0118 P5b), so that the node owns nothing. Ending an object's lifetime without
// its destructor is allowed when nothing depends on what the destructor does: such a value
// owns no memory (no string, no list, no parent data), which the constructor checks
class InlineScalar
{
public:
    // Throws std::logic_error unless Holds(value)
    explicit InlineScalar(const InternalValue& value)
    {
        if (!Holds(value))
        {
            throw std::logic_error("an inline scalar that owns something");
        }
        new (m_storage.data()) InternalValue(value);
    }
    // For the arena, which moves the nodes when it seals the tree: the original is left
    // as it is, owning nothing
    InlineScalar(const InlineScalar& other) { new (m_storage.data()) InternalValue(other.Get()); }
    // A copy: a scalar owns nothing to move, and copying one cannot throw
    InlineScalar(InlineScalar&& other) noexcept
        : InlineScalar(static_cast<const InlineScalar&>(other)) // NOLINT(performance-move-constructor-init)
    {
    }
    InlineScalar& operator=(const InlineScalar&) = delete;
    InlineScalar& operator=(InlineScalar&&) = delete;
    ~InlineScalar() = default;

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): m_storage is aligned raw storage that holds one InternalValue
    [[nodiscard]] const InternalValue& Get() const { return *std::launder(reinterpret_cast<const InternalValue*>(m_storage.data())); }

    // None, a bool or a number, not marked as Markup and kept alive by nothing
    static bool Holds(const InternalValue& value)
    {
        const auto kind = value.Kind();
        const bool isScalar = kind == ValueKind::None || kind == ValueKind::Bool || kind == ValueKind::Int || kind == ValueKind::Double;
        return isScalar && !value.IsMarkup() && !value.ShouldExtendLifetime();
    }

private:
    // Holds the value from construction on
    alignas(InternalValue) std::array<std::byte, sizeof(InternalValue)> m_storage{};
};
static_assert(std::is_trivially_destructible_v<InlineScalar>, "an inline scalar is never destroyed");

// A literal that owns nothing: None, a bool or a number
class ScalarConstantExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::ScalarConstantExpr;
    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    void VisitRefs(detail::RefChecker& /*refs*/) const {}

    explicit ScalarConstantExpression(const InternalValue& constant)
        : m_constant(constant)
    {
    }
    InternalValue Evaluate(RenderContext&) override { return m_constant.Get(); }
    LookupResult EvaluateRef(RenderContext&) override { return LookupResult(m_constant.Get()); }
    void Render(OutStream& stream, RenderContext& values) override;
    [[nodiscard]] bool IsPure(const NodeArena& /*nodes*/) const override { return true; }
    [[nodiscard]] const InternalValue* GetConstant(const NodeArena& /*nodes*/) const override { return &m_constant.Get(); }
    [[nodiscard]] const InternalValue* ConstantAt(const ArenaView& /*nodes*/) const override { return &m_constant.Get(); }
    [[nodiscard]] bool IsFoldable(const NodeArena& /*nodes*/) const override { return true; }

private:
    InlineScalar m_constant;
};

// A literal's node: one that owns nothing when the value is a scalar
NodeRef<Expression> MakeConstant(NodeArena& nodes, InternalValue constant);

class TupleCreator final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::TupleExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_exprs);
    }

    // Builds both list and tuple literals; isTuple makes the value print as (a, b)
    explicit TupleCreator(ArenaSpan<NodeRef<Expression>> exprs, bool isTuple = false)
        : m_exprs(exprs)
        , m_isTuple(isTuple)
    {
    }

    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    [[nodiscard]] ArenaSpan<NodeRef<Expression>> GetItems() const { return m_exprs; }
private:
    ArenaSpan<NodeRef<Expression>> m_exprs;
    bool m_isTuple = false;
};
class DictCreator final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::DictExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_exprs, [](detail::RefChecker& r, const Item& item) {
            r(item.key);
            r(item.value);
        });
    }

    struct Item
    {
        NodeRef<Expression> key;
        NodeRef<Expression> value;
    };
    // Key and value expressions in source order
    using Items = ArenaSpan<Item>;

    explicit DictCreator(Items exprs)
        : m_exprs(exprs)
    {
    }

    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
private:
    Items m_exprs;
};

class UnaryExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::UnaryExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_expr);
    }

    enum Operation
    {
        LogicalNot,
        UnaryPlus,
        UnaryMinus
    };

    // The node for `oper expr`: a UnaryExpression, wrapped where the sandbox intercepts the operator
    static NodeRef<Expression> Make(NodeArena& nodes, Operation oper, NodeRef<Expression> expr);

    UnaryExpression(Operation oper, NodeRef<Expression> expr)
        : m_oper(oper)
        , m_expr(expr)
    {}
    InternalValue Evaluate(RenderContext&) override;
    // The operator on the evaluated operand
    [[nodiscard]] InternalValue EvaluateWith(const InternalValue& value) const;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    [[nodiscard]] NodeRef<Expression> GetOperand() const { return m_expr; }

private:
    Operation m_oper;
    NodeRef<Expression> m_expr;
};

class IsExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::IsExpr;
    [[nodiscard]] NodeRef<Expression> GetOperand() const { return m_value; }
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_value);
        refs(m_tester);
    }

    IsExpression(const IsExpression&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    IsExpression(IsExpression&&) = default;
    IsExpression& operator=(const IsExpression&) = delete;
    IsExpression& operator=(IsExpression&&) = delete;
    ~IsExpression() = default;

    // A test. Those of the template live in its arena, those a filter names at render time
    // on the heap
    struct ITester : ArenaObjectBase
    {
        static constexpr NodeKind Kind = NodeKind::TesterObject;

        // The handles the test holds (RefChecker)
        virtual void VisitRefs(detail::RefChecker& refs) const = 0;

        virtual bool Test(const InternalValue& baseVal, RenderContext& context) = 0;
    };

    // The test is made first: an arena makes one object at a time.
    // registered: the test the environment adds under this name (TemplateEnv::AddTest), if any
    // unknown: set when the name is neither registered nor a built-in test
    // canFold: false in volatile code, where Jinja2 folds no test
    static NodeRef<IsExpression> Make(NodeArena& nodes,
                                      NodeRef<Expression> value,
                                      const std::string& tester,
                                      const CallParamsInfo& params,
                                      InternalValue registered = InternalValue(),
                                      bool* unknown = nullptr,
                                      bool canFold = true);

    IsExpression(NodeRef<Expression> value, NodeRef<ITester> tester, bool testInPlace, bool foldable = false)
        : m_value(value)
        , m_tester(tester)
        , m_testInPlace(testInPlace)
        , m_foldable(foldable)
    {
    }
    InternalValue Evaluate(RenderContext& context) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    // For the Load's fold check, which evaluates a test of a candidate as a step after it (FoldCheckPasses,
    // docs/tasks/0546): the value tested, whether the test and its arguments fold, and the test of an evaluated value
    [[nodiscard]] NodeRef<Expression> GetValue() const { return m_value; }
    [[nodiscard]] bool TestFolds() const { return m_foldable; }
    [[nodiscard]] InternalValue EvaluateWith(const InternalValue& value, RenderContext& context) const;

private:
    NodeRef<Expression> m_value;
    NodeRef<ITester> m_tester;
    // A built-in test without arguments runs nothing that could replace the variable it
    // reads, so it can test the variable in place
    bool m_testInPlace = false;
    // A built-in test on foldable arguments (Expression::IsFoldable)
    bool m_foldable = false;
};

class BinaryExpression : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::BinaryExpr;
    // A literal list or format on one side makes one of the subclasses
    static bool MatchesKind(NodeKind kind) { return kind >= NodeKind::BinaryExpr && kind <= NodeKind::ConstFormatExpr; }
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_leftExpr);
        refs(m_rightExpr);
    }

    enum Operation
    {
        LogicalAnd,
        LogicalOr,
        LogicalEq,
        LogicalNe,
        LogicalGt,
        LogicalLt,
        LogicalGe,
        LogicalLe,
        In,
        Plus,
        Minus,
        Mul,
        Div,
        DivRemainder,
        DivInteger,
        Pow,
        StringConcat
    };

    enum CompareType
    {
        Undefined = 0,
        CaseSensitive = 0,
        CaseInsensitive = 1
    };

    // The node for `left oper right`: a BinaryExpression, or for a literal list on the right
    // of `in` or a literal format on the left of `%`, one that prepares it at Load. An operator the sandbox
    // intercepts gives an InterceptedExpression over a plain one
    static NodeRef<Expression> Make(NodeArena& nodes, Operation oper, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr);

    BinaryExpression(const NodeArena& nodes, Operation oper, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr);
    BinaryExpression(const BinaryExpression&) = delete;
    // For the arena, which moves the nodes when it seals the tree
    BinaryExpression(BinaryExpression&&) = default;
    BinaryExpression& operator=(const BinaryExpression&) = delete;
    BinaryExpression& operator=(BinaryExpression&&) = delete;
    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsLogical() const { return m_oper == LogicalAnd || m_oper == LogicalOr; }
    [[nodiscard]] bool IsOr() const { return m_oper == LogicalOr; }
    [[nodiscard]] bool IsPlus() const { return m_oper == Plus; }
    InternalValue EvaluateWithLeft(const InternalValue& leftVal, RenderContext& context);
    // For the Load's fold check (FoldCheckPasses), on a node whose PrepareFold ran: the left operand, whether it
    // folds at all, and whether each operand folds in this render (IsFoldableAt)
    [[nodiscard]] NodeRef<Expression> GetLeftExpr() const { return m_leftExpr; }
    [[nodiscard]] NodeRef<Expression> GetRightExpr() const { return m_rightExpr; }
    [[nodiscard]] bool LeftFolds() const { return m_leftFold != 0; }
    [[nodiscard]] bool LeftFoldsAt(RenderContext& values) const;
    [[nodiscard]] bool RightFoldsAt(RenderContext& values) const;
    // The operator applied to evaluated operands (not `and`/`or`)
    InternalValue Apply(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;

protected:
    // Nothing destroys an operation through this base; a plain one owns nothing, so the
    // arena never destroys it (0118 P5b)
    ~BinaryExpression() = default;

    // The left operand, read in place when it is a plain variable or constant
    template<typename F>
    InternalValue WithLeft(RenderContext& context, const F& f);
    // The right operand, read in place when it is a plain variable or constant
    template<typename F>
    InternalValue WithRight(RenderContext& context, const F& f);

private:
    // The bodies of EvaluateWithLeft and Apply, forced inline into Evaluate: with GCC every frame between it and the
    // operator, as it returns a value, would have a stack canary (docs/tasks/0454)
    InternalValue EvaluateWithLeftInline(const InternalValue& leftVal, RenderContext& context) const;
    // The node for an operator that prepares nothing: an OperatorChainExpression where the left operand calls for it
    static NodeRef<BinaryExpression> MakePlain(NodeArena& nodes, Operation oper, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr);
    InternalValue ApplyInline(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const;
    [[nodiscard]] InternalValue ApplyToMixedNumbers(const InternalValue& leftVal, const InternalValue& rightVal) const;
    InternalValue ApplyToValues(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const;
    InternalValue ApplyRemainder(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const;
    InternalValue ApplyToDefined(const InternalValue& leftVal, const InternalValue& rightVal, RenderContext& context) const;

    Operation m_oper;
    NodeRef<Expression> m_leftExpr;
    NodeRef<Expression> m_rightExpr;
    // Operands that are a plain variable or constant are read in place; a left variable only
    // when the right one cannot change it. A ConstantExpression (a long string, a list) is
    // always read in place: copying it would bump its count, which every concurrent render
    // of the template contends on (docs/tasks/0149)
    bool m_leftByRef = false;
    bool m_rightByRef = false;
    // How each operand folds (FoldBits), recorded by PrepareFold
    std::uint8_t m_leftFold = 0;
    std::uint8_t m_rightFold = 0;
};

// An operation whose left operand is one that has to evaluate its own left operand, as from the third operator of
// `a + b + c + d` on. Such a run recurses once per operator, so this Evaluate's frame holds the left operand only;
// BinaryExpression's, with the operator's body in it, is half as large again (docs/tasks/0454)
class OperatorChainExpression final : public BinaryExpression
{
public:
    static constexpr NodeKind Kind = NodeKind::OperatorChainExpr;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    using BinaryExpression::BinaryExpression;
    InternalValue Evaluate(RenderContext& context) override;
};

// `x in [1, 2]` with a literal of scalar constants: the items, built once. They are never
// handed out, so the literal still makes a fresh list wherever it is a value
class InLiteralExpression final : public BinaryExpression
{
public:
    static constexpr NodeKind Kind = NodeKind::InLiteralExpr;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    InLiteralExpression(const NodeArena& nodes, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr, InternalValueList items)
        : BinaryExpression(nodes, In, leftExpr, rightExpr)
        , m_items(std::move(items))
    {
    }
    InternalValue Evaluate(RenderContext& context) override;

private:
    InternalValueList m_items;
};

// 'literal' % values: the format, parsed once
class ConstFormatExpression final : public BinaryExpression
{
public:
    static constexpr NodeKind Kind = NodeKind::ConstFormatExpr;
    static bool MatchesKind(NodeKind kind) { return kind == Kind; }

    ConstFormatExpression(const NodeArena& nodes, NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr, std::unique_ptr<const CompiledPercentFormat> format);
    ConstFormatExpression(const ConstFormatExpression&) = delete;
    ConstFormatExpression(ConstFormatExpression&&) noexcept;
    ConstFormatExpression& operator=(const ConstFormatExpression&) = delete;
    ConstFormatExpression& operator=(ConstFormatExpression&&) = delete;
    ~ConstFormatExpression();
    InternalValue Evaluate(RenderContext& context) override;

private:
    std::unique_ptr<const CompiledPercentFormat> m_format;
};

// A chain of comparisons, a < b <= c: each operand is evaluated once and the chain stops
// at the first false link, as in Python. A single comparison is a BinaryExpression.
class CompareExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::CompareExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_first);
        refs(m_operands, [](detail::RefChecker& r, const Operand& operand) { r(operand.expr); });
    }

    struct Operand
    {
        BinaryExpression::Operation operation = BinaryExpression::LogicalEq;
        bool negated = false; // not in
        NodeRef<Expression> expr;
    };
    using Operands = ArenaSpan<Operand>;

    CompareExpression(NodeRef<Expression> first, Operands operands)
        : m_first(first)
        , m_operands(operands)
    {
    }
    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;

private:
    NodeRef<Expression> m_first;
    Operands m_operands;
};

// A run of `~`, a ~ b ~ c, as Jinja2's Concat node: every operand is evaluated once and the
// result is built once, so a chain neither nests nor copies its text once per operator
class ConcatExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::ConcatExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_operands);
    }

    // `lendFrom`: the operands from this index on are read in place. They are pure and come
    // after every operand that is not, so nothing evaluated later changes what they read
    ConcatExpression(ArenaSpan<NodeRef<Expression>> operands, uint32_t lendFrom)
        : m_operands(operands)
        , m_lendFrom(lendFrom)
    {
    }
    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    // A chain Jinja2 folds when the template is compiled joins with str(), never with
    // markup_join (ExpressionParser::ParseBinary)
    void SetFolded() { m_folded = true; }
    // A chain whose operands Jinja2 folds by the side a foldable test picks: the render
    // decides whether it is folded (IsFoldableAt)
    void SetFoldedByChoice() { m_foldedByChoice = true; }
    [[nodiscard]] ArenaSpan<NodeRef<Expression>> GetOperands() const { return m_operands; }

private:
    InternalValue EvaluatePair(NodeRef<Expression> leftExpr, NodeRef<Expression> rightExpr, RenderContext& context) const;
    // Joined with str() rather than markup_join (SetFolded, SetFoldedByChoice)
    [[nodiscard]] bool IsFoldedAt(RenderContext& values) const;
    // Under autoescape with a Markup operand: whether the operands are joined with markup_join
    [[nodiscard]] bool IsMarkupJoinAt(RenderContext& values) const;

    ArenaSpan<NodeRef<Expression>> m_operands;
    uint32_t m_lendFrom;
    bool m_folded = false;
    bool m_foldedByChoice = false;
};

// value[start:stop:step]; omitted parts are null
class SliceExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::SliceExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_value);
        refs(m_start);
        refs(m_stop);
        refs(m_step);
    }

    SliceExpression(NodeRef<Expression> value, NodeRef<Expression> start, NodeRef<Expression> stop, NodeRef<Expression> step)
        : m_value(value)
        , m_start(start)
        , m_stop(stop)
        , m_step(step)
    {
    }
    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const override;
    // Folds when every operand does, by a choice when one of them does so (docs/tasks/0307)
    std::uint8_t PrepareFold(const NodeArena& nodes) override;
    [[nodiscard]] bool IsFoldableAt(RenderContext& values) const override;
    // Where the slice stands decides whether Jinja2 folds it (docs/tasks/0747). SetConsumed: a printed value, or
    // the operand of a constant filter or test chain that is printed. SetKept: a statement's whole expression
    void SetConsumed() { m_consumed = true; }
    void SetKept() { m_kept = true; }

private:
    // The slice of a value that is no string, list or pair (docs/tasks/0362)
    InternalValue SliceOther(const InternalValue& value, InternalValue start, InternalValue stop, InternalValue step, RenderContext& context) const;
    [[nodiscard]] std::string Repr(const InternalValue& start, const InternalValue& stop, const InternalValue& step) const;

    NodeRef<Expression> m_value;
    NodeRef<Expression> m_start;
    NodeRef<Expression> m_stop;
    NodeRef<Expression> m_step;
    // PrepareFold's result, which the parser asks for each slice
    std::uint8_t m_fold = 0;
    bool m_foldPrepared = false;
    bool m_consumed = false;
    bool m_kept = false;
};

// A subscript of a literal by a tuple holding a slice, `[1, 2][1:2, 3]` (docs/tasks/0445): Python's
// extended slice, which Jinja2 compiles only where it folds the subscript, through
// Environment.getitem, to an undefined. The parser keeps it only where such a fold makes it go
// (ExpressionParser::FoldRoot), and the Load checks that the fold succeeds (docs/tasks/0471).
// Evaluating it fails where Jinja2's fold of it fails: on an undefined value (whose item
// raises) or a part that raises
class TupleSliceExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::TupleSliceExpr;
    // An item of the tuple: an expression (parts[0]) or a slice start:stop:step, any part omitted
    struct Item
    {
        NodeRef<Expression> parts[3];
        bool isSlice = false;
    };
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_value);
        refs(m_items, [](detail::RefChecker& r, const Item& item) {
            r(item.parts[0]);
            r(item.parts[1]);
            r(item.parts[2]);
        });
    }

    TupleSliceExpression(NodeRef<Expression> value, ArenaSpan<Item> items)
        : m_value(value)
        , m_items(items)
    {
    }
    InternalValue Evaluate(RenderContext& context) override;
    // The parser makes one only of foldable operands
    [[nodiscard]] bool IsFoldable(const NodeArena& /*nodes*/) const override { return true; }

private:
    NodeRef<Expression> m_value;
    ArenaSpan<Item> m_items;
};

// An operation of an operator the sandbox intercepts (docs/tasks/0412): a plain node over its operands, which this one
// evaluates and gives to IEngineSandboxPolicy::CallOperator, applying the plain node's operator where the policy
// declines. Never folded, as Jinja2's as_const of one is Impossible. A template loaded with no operator intercepted
// has none, so it pays nothing
class InterceptedExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::InterceptedExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_operation);
    }

    // `operation` is a UnaryExpression for a unary operator, else a BinaryExpression
    InterceptedExpression(SandboxOperator op, NodeRef<Expression> operation)
        : m_op(op)
        , m_operation(operation)
    {
    }
    InternalValue Evaluate(RenderContext&) override;
    [[nodiscard]] NodeRef<Expression> GetOperation() const { return m_operation; }

private:
    SandboxOperator m_op;
    NodeRef<Expression> m_operation;
};

class CallExpression final : public Expression
{
public:
    static constexpr NodeKind Kind = NodeKind::CallExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_valueRef);
        m_params.VisitRefs(refs);
        // The calls of a frame share prefixes of one list (NameResolver::ResolveFrameBodySets): the one with the
        // longest checks its items, the others where their prefix lies, so that Seal stays linear in the sets
        if (m_visitsBodySets)
        {
            refs(BodySets(), [](detail::RefChecker& checker, const SlotName& name) { checker(name.name); });
        }
        else
        {
            refs(BodySets());
        }
    }

    template<typename Params>
    CallExpression(NodeArena& nodes, NodeRef<Expression> valueRef, const Params& params)
        : m_valueRef(valueRef)
        , m_params(ArenaCallParams::Make(nodes, params))
        , m_isNamedCallee(nodes.Is<ValueRefExpression>(m_valueRef))
        , m_readOnlyContainers(detail::IsReadOnlyDialect(detail::t_parseLimits.dialect))
        , m_sandboxed(detail::t_parseLimits.sandboxed)
        , m_visitsBodySets(false)
    {
    }

    InternalValue Evaluate(RenderContext& values) override;
    void Render(OutStream& stream, RenderContext& values) override;

    [[nodiscard]] NodeRef<Expression> GetValueRef() const { return m_valueRef; }
    [[nodiscard]] const ArenaCallParams& GetParams() const { return m_params; }
    // Calls fnVal with arguments already evaluated, as a call written in the template would
    static InternalValue CallValue(RenderContext& values, InternalValue fnVal, const CallParams& params);
    // The names `set` stored before the call in the loop or block body it is written in (NameResolver::NoteCall),
    // which a host's callable can see (ContextNames::BodyVars)
    // Kept as the list's offset and a count, as the call grows no larger than it was (docs/tasks/0118: arena packing)
    // `visitItems`: this call's prefix is the frame's longest, whose items VisitRefs checks
    void SetBodySets(ArenaSpan<SlotName> names, bool visitItems)
    {
        m_visitsBodySets = visitItems;
        m_bodySetsAt = NodeArena::OffsetOf(names);
        m_bodySetCount = static_cast<std::uint16_t>(std::min<std::size_t>(names.size(), std::numeric_limits<std::uint16_t>::max()));
    }
    [[nodiscard]] ArenaSpan<SlotName> BodySets() const { return NodeArena::SpanAt<SlotName>(m_bodySetsAt, m_bodySetCount); }
private:
    // Calls an expression callable with the call's body names published (host_call::CallSite)
    InternalValue InvokeAtSite(RenderContext& values, const Callable& callable, const CallParams& callParams) const;
    InternalValue CallArbitraryFn(RenderContext& values, InternalValue fnVal);
    InternalValue CallCallable(RenderContext& values, const Callable& callable);
    void RenderCallable(OutStream& stream, RenderContext& values, const Callable& callable);
    // The callable a plain variable holds, copied out of its scope slot: a Callable copy shares
    // the function, while copying the InternalValue would allocate a new wrapper
    std::optional<Callable> FindNamedCallable(RenderContext& values) const;
    InternalValue CallWithCallee(RenderContext& values, InternalValue fnVal);
    // Evaluates the callee once. For x.name(...) where name is a Python method of x (s.upper(),
    // l.append(1)) it calls the method and returns true; otherwise it stores the callee.
    bool TryCallMethod(RenderContext& values, InternalValue& result, InternalValue& callee);

    NodeRef<Expression> m_valueRef;
    ArenaCallParams m_params;
    std::uint32_t m_bodySetsAt = 0;
    std::uint16_t m_bodySetCount = 0;
    // Bits, with the three below, so that the call stays 48 bytes
    bool m_isNamedCallee : 1;
    // Whether the template was loaded in a dialect whose list and dict methods that change their receiver are unsafe
    // (methods::IsReadOnlyContainers): read once at Load, so a render without the preset asks nothing (docs/tasks/0384)
    bool m_readOnlyContainers : 1;
    // Loaded for an environment with a sandbox policy (ParseLimits::sandboxed)
    bool m_sandboxed : 1;
    // SetBodySets' visitItems
    bool m_visitsBodySets : 1;
};

class ExpressionFilter final : public ArenaNode
{
public:
    static constexpr NodeKind Kind = NodeKind::FilterChain;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_filter);
        refs(m_argsError);
        refs(m_parentFilter);
    }

    // A filter. Those of the template live in its arena, those a filter names at render time
    // on the heap
    struct IExpressionFilter : ArenaObjectBase
    {
        static constexpr NodeKind Kind = NodeKind::FilterObject;

        // The handles the filter holds (RefChecker)
        virtual void VisitRefs(detail::RefChecker& refs) const = 0;

        virtual InternalValue Filter(const InternalValue& baseVal, RenderContext& context) = 0;
        // Why the arguments do not fit the filter's parameters; empty if they fit
        [[nodiscard]] virtual std::string GetArgumentsError() const { return std::string(); }
        // The value the filter is always applied to, when it is a template literal. Called
        // at Load; a filter may prepare for that value, but must still accept it in Filter
        virtual void SetConstantBase(const InternalValue& /*base*/) {}
    };
    // The filter is made first: an arena makes one object at a time.
    // registered: the filter the environment adds under this name (TemplateEnv::AddFilter), if any
    // unknown: set when the name is neither registered nor a built-in filter
    // canFold: false in volatile code, where Jinja2 folds no filter
    static NodeRef<ExpressionFilter> Make(NodeArena& nodes,
                                          const std::string& filterName,
                                          const CallParamsInfo& params,
                                          InternalValue registered = InternalValue(),
                                          bool* unknown = nullptr,
                                          bool canFold = true);

    // argsError: why the call does not fit the filter, empty if it fits
    ExpressionFilter(NodeRef<IExpressionFilter> filter, ArenaText argsError, bool foldable)
        : m_filter(filter)
        , m_argsError(argsError)
        , m_foldable(foldable)
    {
    }

    InternalValue Evaluate(const InternalValue& baseVal, RenderContext& context);
    // This filter alone, on the value of the filters before it (the parent's Evaluate)
    InternalValue EvaluateLast(const InternalValue& parentValue, RenderContext& context);
    [[nodiscard]] NodeRef<ExpressionFilter> GetParentFilter() const { return m_parentFilter; }
    void SetParentFilter(NodeRef<ExpressionFilter> parentFilter)
    {
        m_parentFilter = parentFilter;
    }
    // Tells the first filter of the chain that its input is always this literal
    void SetConstantBase(const NodeArena& nodes, const InternalValue& base);
    // Jinja2 folds every filter of the chain on a foldable value (Expression::IsFoldable)
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes) const;

private:
    NodeRef<IExpressionFilter> m_filter;
    // Jinja2 reports a call that does not fit when the filter runs, not when it is parsed;
    // empty when it fits
    ArenaText m_argsError;
    NodeRef<ExpressionFilter> m_parentFilter;
    // A builtin filter that does not need the context, on foldable arguments
    bool m_foldable = false;
};

class IfExpression final : public ArenaNode
{
public:
    static constexpr NodeKind Kind = NodeKind::IfExpr;
    void VisitRefs(detail::RefChecker& refs) const
    {
        refs(m_testExpr);
        refs(m_altValue);
    }

    // noElse (true): there is no `else`, and altValue is what the conditional gives when its
    // test is false (Jinja2's cond_expr_undefined), a constant made once at load in a node of its
    // own, so that this one owns nothing. It is no branch: it never folds and is not rendered as
    // one
    IfExpression(NodeRef<Expression> testExpr, NodeRef<Expression> altValue, bool noElse)
        : m_testExpr(testExpr)
        , m_altValue(altValue)
        , m_noElse(noElse)
    {
    }

    bool Evaluate(RenderContext& context);
    InternalValue EvaluateAltValue(RenderContext& context);
    // `value if test else alt` folds when Jinja2 can fold the test and the branch it picks;
    // a test that is not a literal needs both branches
    [[nodiscard]] bool IsFoldable(const NodeArena& nodes, NodeRef<Expression> value) const;
    // Expression::PrepareFold and IsFoldableAt of `value if test else alt`
    std::uint8_t PrepareFold(const NodeArena& nodes, NodeRef<Expression> value);
    [[nodiscard]] bool IsFoldableAt(RenderContext& values, NodeRef<Expression> value) const;
    // The `else` branch; none without `else`
    [[nodiscard]] NodeRef<Expression> GetAltValue() const { return m_noElse ? NodeRef<Expression>() : m_altValue; }
    // For the Load's fold check, which follows Jinja2's CondExpr.as_const step by step: the
    // test; whether it folds; whether the branch a test of this truth picks folds (false
    // without one) (FoldCheckPasses, docs/tasks/0527)
    [[nodiscard]] NodeRef<Expression> GetTestExpr() const { return m_testExpr; }
    [[nodiscard]] bool TestFoldsAt(RenderContext& values) const;
    [[nodiscard]] bool BranchFoldsAt(RenderContext& values, NodeRef<Expression> value, bool truth) const;

private:
    NodeRef<Expression> m_testExpr;
    NodeRef<Expression> m_altValue;
    // How the test, the value and the alternative fold (FoldBits), by PrepareFold
    std::uint8_t m_testFold = 0;
    std::uint8_t m_valueFold = 0;
    std::uint8_t m_altFold = 0;
    bool m_noElse = false;
};

namespace helpers
{
ParsedArguments ParseCallParams(const std::initializer_list<ArgumentInfo>& argsInfo, const CallParams& params, bool& isSucceeded);
ParsedArguments ParseCallParams(const std::vector<ArgumentInfo>& args, const CallParams& params, bool& isSucceeded);
ParsedArgumentsInfo ParseCallParamsInfo(const std::vector<ArgumentInfo>& args, const CallParamsInfo& params, bool& isSucceeded);
CallParams EvaluateCallParams(const CallParamsInfo& info, RenderContext& context);
CallParams EvaluateCallParams(const ArenaCallParams& info, RenderContext& context);
// Adds the caller of a `{% call %}` block to the arguments of its call
void AddCallerParam(CallParams& params, InternalValue caller);
} // namespace helpers
} // namespace v2
} // namespace jinja2

#endif // JINJA2CPP_SRC_EXPRESSION_EVALUATOR_H
