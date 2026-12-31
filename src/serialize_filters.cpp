#include "engine_errors.h"
#include "big_int.h"
#include "expression_evaluator.h"
#include "filters.h"
#include "function_base.h"
#include "hash_map.h"
#include "host_object.h"
#include "internal_value.h"
#include "printed_address.h"
#include "markup.h"
#include "out_stream.h" // IWYU pragma: keep (GetStreamOnString returns an OutStream by value)
#include "python_format.h"
#include "recursion_guard.h"
#include "render_context.h"
#include "stable_sort_values.h"
#include "string_builder.h"
#include "template_dict.h"
#include "undefined.h"
#include "unicode_printable.h"
#include "unicode_tables.h"
#include "value_visitors.h"

#include <jinja2cpp/error_info.h>
#include <jinja2cpp/exception.h>
#include <jinja2cpp/string_helpers.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/value.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std::string_literals;

namespace jinja2
{
inline namespace v2
{
namespace filters
{
// A host's mappingproxy (a Python module's `dict.keys().mapping`): a mapping to the engine, but a proxy to pprint and
// tojson, as for the engine's own (docs/tasks/0545)
namespace
{
bool IsHostMappingProxy(const MapRef& map)
{
    const auto* host = map.GetHostObject();
    return host != nullptr && std::strcmp(host->TypeName(), "mappingproxy") == 0;
}

// Whether pprint prints a map of a host as the host's repr, whole: any but a dict that kept dict.__repr__ and a
// mappingproxy (docs/tasks/0453)
bool PrintsAsHostRepr(const MapRef& map)
{
    const auto* host = map.GetHostObject();
    return host != nullptr && !host::HasDictRepr(*host) && !IsHostMappingProxy(map);
}

// The entries pprint and tojson write. Python's both ask whether a dict is empty before they call its items(), so a
// dict subclass with no entries prints `{}` whatever its items() gives (docs/tasks/0707). json.dumps asks the dict's own
// storage, which the host does not show, so it counts as empty when both its keys and its len() say so: either may lie
std::vector<KeyValuePair> DumpedEntries(const MapRef& map)
{
    const auto* host = map.GetHostObject();
    bool empty = false;
    if (host && host->IsDict())
    {
        const auto keys = host->Iterate();
        empty = keys && keys->begin() == keys->end() && host->Len() == std::optional<std::size_t>(0);
    }
    return empty ? std::vector<KeyValuePair>() : map.GetItemEntries();
}
} // namespace


struct PrettyPrinter : visitors::BaseVisitor<std::string>
{
    using BaseVisitor::operator();

    // `stack`: the context of the printer this one prints an item for, whose containers print as a recursion in it
    // `fresh`: the value is a copy Python makes (the dict a mappingproxy prints), which no context holds
    explicit PrettyPrinter(const RenderContext* context, std::vector<const void*>* stack = nullptr, bool fresh = false)
        : m_context(context)
        , m_sharedStack(stack)
        , m_fresh(fresh)
    {
    }

    // pprint's _safe_key: `a < b` when Python can order the two keys, else by the name of
    // their types (str(type)), so that {1: 'a', 'b': 2} prints with the int first. Two keys
    // of one type that cannot be ordered (None and None) stay where they are, as Python
    // compares their ids
    static bool SafeKeyLess(const InternalValue& left, const InternalValue& right)
    {
        const auto isNumber = [](const InternalValue& val) {
            return val.Kind() == ValueKind::Int || val.Kind() == ValueKind::BigInt || val.Kind() == ValueKind::Double || val.Kind() == ValueKind::Bool;
        };
        const auto isSequence = [](const InternalValue& val) { return val.Kind() == ValueKind::List || val.Kind() == ValueKind::KeyValuePair; };
        // A host object is ordered by its own `<` (and the other operand's reflected one), as Python's `self.obj < other.obj`
        // does; one that declines falls back to the type names (task 0582)
        const bool host = GetHostObject(left) != nullptr || GetHostObject(right) != nullptr;
        // An undefined value refuses to be ordered: an UndefinedError, for which Python has no fallback
        const bool undefined = left.IsUndefined() || right.IsUndefined();
        if ((isNumber(left) && isNumber(right)) || (IsStringValue(left) && IsStringValue(right)) || (isSequence(left) && isSequence(right)) || host || undefined)
        {
            // Only Python's TypeError falls back, at any depth of a tuple key: the engine's own (items it cannot order)
            // and a host's marked one (a Fraction and a str); any other error of a host's `<` fails the render (0605)
            try
            {
                return ConvertToBool(Apply2<visitors::BinaryMathOperation>(left, right, BinaryExpression::LogicalLt, BinaryExpression::CaseSensitive));
            }
            catch (const TemplateRuntimeError&) // NOLINT(bugprone-empty-catch): the fallback below is the handling
            {
            }
            catch (const HostTypeError&) // NOLINT(bugprone-empty-catch): the fallback below is the handling
            {
            }
        }
        return std::strcmp(Apply<visitors::PythonTypeNameGetter>(left), Apply<visitors::PythonTypeNameGetter>(right)) < 0;
    }

    // The entries in the order pprint prints them: by key. String keys sort by code point,
    // which is UTF-8 byte order
    static void SortEntriesByKey(std::vector<KeyValuePair>& entries)
    {
        if (!std::all_of(entries.begin(), entries.end(), [](const KeyValuePair& entry) { return IsStringValue(entry.key); }))
        {
            StableSortValues(entries.begin(), entries.end(), [](const KeyValuePair& left, const KeyValuePair& right) { return SafeKeyLess(left.key, right.key); });
            return;
        }
        std::vector<std::pair<std::string, size_t>> order;
        order.reserve(entries.size());
        for (size_t idx = 0; idx != entries.size(); ++idx)
        {
            order.emplace_back(AsString(entries[idx].key), idx);
        }
        std::sort(order.begin(), order.end());
        std::vector<KeyValuePair> sorted;
        sorted.reserve(entries.size());
        for (const auto& item : order)
        {
            sorted.push_back(std::move(entries[item.second]));
        }
        entries = std::move(sorted);
    }

    // A value as pprint prints it (_safe_repr): Markup as Markup('...'), a dict, list or tuple met again inside itself
    // as <Recursion on list with id=N> (docs/tasks/0562)
    [[nodiscard]] std::string Print(const InternalValue& val, bool fresh = false) const
    {
        // A host's container prints from a list or map made for the read: the host object is what the context holds
        const auto* host = fresh ? nullptr : host::PlainContainer(val);
        const void* identity = host ? host->Identity() : nullptr;
        if (OnStack(identity))
        {
            return RecursionText(host->TypeName(), identity);
        }
        const StackEntry stackEntry(Stack(), identity);
        // One Apply call: a second one here moved the inlining of this file's tojson writer (+1% on chat renders)
        const auto hostList = host::PlainListOrTupleValue(val);
        auto text = Apply<PrettyPrinter>(hostList ? *hostList : val, m_context, &Stack(), fresh || host != nullptr);
        return val.IsMarkup() && IsStringValue(val) ? "Markup(" + text + ")" : text;
    }

    // pprint's context: the containers being printed or broken over lines, whose reference in itself prints as a recursion
    [[nodiscard]] std::vector<const void*>& Stack() const { return m_sharedStack ? *m_sharedStack : m_ownStack; }

    [[nodiscard]] bool OnStack(const void* identity) const
    {
        const auto& stack = Stack();
        return identity != nullptr && std::find(stack.begin(), stack.end(), identity) != stack.end();
    }

    // _recursion: what a container met again inside itself prints
    static std::string RecursionText(const char* typeName, const void* identity)
    {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): an address as an integer, compared with stack bounds or printed as an identity, never converted back
        return fmt::format("<Recursion on {} with id={}>", typeName, reinterpret_cast<std::uintptr_t>(PrintedAddress(identity)));
    }

    // A container on the context while it is printed, measured or broken over lines
    struct StackEntry
    {
        std::vector<const void*>& stack;
        bool pushed;
        StackEntry(std::vector<const void*>& stackRef, const void* id)
            : stack(stackRef)
            , pushed(id != nullptr)
        {
            if (pushed)
            {
                stack.push_back(id);
            }
        }
        StackEntry(const StackEntry&) = delete;
        StackEntry& operator=(const StackEntry&) = delete;
        StackEntry(StackEntry&&) = delete;
        StackEntry& operator=(StackEntry&&) = delete;
        ~StackEntry()
        {
            if (pushed)
            {
                stack.pop_back();
            }
        }
    };

    // Python's pprint.pformat: the repr of a value when it fits in 80 columns, else a list,
    // tuple, dict or string broken over lines as pprint.PrettyPrinter._format breaks it
    static std::string Format(const InternalValue& val, const RenderContext* context)
    {
        std::string out;
        // pprint reads each container more than once: a list that can be read only once is
        // read into a copy first, so that the value it prints is the one it measured
        detail::FlatSet<const void*> seen;
        if (HasSinglePassList(val, seen))
        {
            PrettyPrinter(context).FormatTo(out, ReadOnce(val), 0, 0, 0);
        }
        else
        {
            PrettyPrinter(context).FormatTo(out, val, 0, 0, 0);
        }
        return out;
    }

    // Whether a container of this identity is met for the first time; one with none always is
    static bool FirstVisit(const void* identity, detail::FlatSet<const void*>& seen)
    {
        if (!identity)
        {
            return true;
        }
        return seen.insert(identity).second;
    }

    // Whether val holds a list that has no size (a host generator), which reading consumes. `seen`: the lists and dicts
    // already asked, so that a container that holds itself, or is held twice, is walked once (docs/tasks/0562)
    static bool HasSinglePassList(const InternalValue& val, detail::FlatSet<const void*>& seen)
    {
        CheckStack();
        if (auto list = AsList(val))
        {
            // A dict view has a size, and may hold the dict that holds it
            if (list->GetRangeInfo() || IsViewKind(list->GetIteratorKind()))
            {
                return false;
            }
            if (!list->GetSize())
            {
                return true;
            }
            const auto* identity = list->GetIdentity();
            if (!FirstVisit(identity, seen))
            {
                return false;
            }
            return std::any_of(list->begin(), list->end(), [&seen](const InternalValue& item) { return HasSinglePassList(item, seen); });
        }
        if (auto map = AsMap(val); map && !map->GetObjectClass() && !map->GetProxiedMapping() && !PrintsAsHostRepr(*map))
        {
            const auto* identity = map->GetIdentity();
            if (!FirstVisit(identity, seen))
            {
                return false;
            }
            const auto entries = DumpedEntries(*map);
            return std::any_of(entries.begin(), entries.end(), [&seen](const KeyValuePair& entry) { return HasSinglePassList(entry.key, seen) || HasSinglePassList(entry.value, seen); });
        }
        if (const auto* pair = GetIf<KeyValuePair>(&val))
        {
            return HasSinglePassList(pair->key, seen) || HasSinglePassList(pair->value, seen);
        }
        return false;
    }

    // A copy of val whose lists and dicts are read once into containers of their own
    static InternalValue ReadOnce(const InternalValue& val)
    {
        CheckStack();
        if (auto list = AsList(val); list && !list->GetRangeInfo())
        {
            InternalValueList items;
            for (const auto& item : *list)
            {
                CheckSequenceSize(items.size() + 1, "a list");
                items.push_back(ReadOnce(item));
            }
            auto copy = ListAdapter::CreateAdapter(std::move(items));
            if (list->IsTuple())
            {
                copy.MarkAsTuple();
            }
            return InternalValue(std::move(copy));
        }
        if (auto map = AsMap(val); map && !map->GetObjectClass() && !map->GetProxiedMapping() && !PrintsAsHostRepr(*map))
        {
            TemplateDict copy;
            for (const auto& entry : DumpedEntries(*map))
            {
                copy.Set(ReadOnce(entry.key), ReadOnce(entry.value));
            }
            return CreateMapAdapter(std::move(copy));
        }
        if (const auto* pair = GetIf<KeyValuePair>(&val))
        {
            return InternalValue(KeyValuePair{ ReadOnce(pair->key), ReadOnce(pair->value) });
        }
        return val;
    }

    // Appends text, within the cap on a string's length
    static void Write(std::string& out, std::string_view text)
    {
        CheckSequenceSize(static_cast<uint64_t>(out.size()) + text.size(), "a pprint result");
        out += text;
    }

    // Starts a new line at column indent, after `delimiter`
    static void NewLine(std::string& out, std::string_view delimiter, int64_t indent)
    {
        CheckSequenceSize(static_cast<uint64_t>(out.size()) + delimiter.size() + static_cast<uint64_t>(indent), "a pprint result");
        out += delimiter;
        out.append(static_cast<size_t>(indent), ' ');
    }

    // _format: indent is the column the value starts at, allowance the columns the text
    // after it on its last line takes, level its nesting (1 for the value pformat prints)
    // A host's list or tuple with the built-in repr, which pprint prints and breaks as a list of the engine, as pformat does
    static std::optional<ListAdapter> HostSequence(const InternalValue& val) { return host::PlainListOrTuple(val); }

    // The list val is, or the one HostSequence gives, which `hostItems` holds
    static std::optional<ListRef> ListOf(const InternalValue& val, std::optional<ListAdapter>& hostItems)
    {
        hostItems = HostSequence(val);
        return hostItems ? std::optional<ListRef>(hostItems->Ref()) : AsList(val);
    }

    static bool IsViewKind(IteratorKind kind) { return IsSetKind(kind) || kind == IteratorKind::DictValues; }

    // The identity and Python class name of a container pprint breaks over lines and tracks in its context: a dict, a
    // mappingproxy, a list or a tuple. Null for any other value
    static const void* ContainerIdentity(const InternalValue& val, const char*& typeName)
    {
        if (const auto* host = host::PlainContainer(val))
        {
            typeName = host->TypeName();
            return host->Identity();
        }
        if (const auto map = AsMap(val); map && !map->GetObjectClass() && !map->IsHost())
        {
            typeName = map->GetProxiedMapping() ? "mappingproxy" : "dict";
            return map->GetIdentity();
        }
        if (const auto list = AsList(val); list && !list->GetRangeInfo() && list->GetIteratorKind() == IteratorKind::None && !GetHostObject(val))
        {
            typeName = list->IsTuple() ? "tuple" : "list";
            return list->GetIdentity();
        }
        return nullptr;
    }

    // `fresh`: val is a copy Python makes (the dict a mappingproxy prints), which no context holds
    void FormatTo(std::string& out, const InternalValue& val, int64_t indent, int64_t allowance, int level, bool fresh = false) const
    {
        CheckStack();
        const char* typeName = nullptr;
        const void* identity = fresh ? nullptr : ContainerIdentity(val, typeName);
        if (OnStack(identity))
        {
            Write(out, RecursionText(typeName, identity));
            return;
        }
        // Markup has a repr of its own, which pprint does not break
        if (val.IsMarkup() || ReprWidthAtMost(val, Width - indent - allowance, fresh) <= Width - indent - allowance)
        {
            Write(out, Print(val, fresh));
            return;
        }
        const StackEntry stackEntry(Stack(), identity);
        // A host object whose type has a layout of its own (UserDict, OrderedDict, deque, ...) lays itself out (docs/tasks/0686)
        if (const auto* host = GetHostObject(val))
        {
            if (auto text = host->PrettyPrint(static_cast<size_t>(indent), static_cast<size_t>(allowance), static_cast<size_t>(Width), static_cast<size_t>(level)))
            {
                Write(out, *text);
                return;
            }
        }
        std::optional<ListAdapter> hostItems;
        if (auto list = ListOf(val, hostItems))
        {
            FormatListTo(out, val, *list, hostItems.has_value(), indent, allowance, level);
        }
        else if (auto map = AsMap(val))
        {
            FormatMapTo(out, val, *map, indent, allowance, level);
        }
        else if (const auto* pair = GetIf<KeyValuePair>(&val))
        {
            out += '(';
            const std::vector<InternalValue> items{ pair->key, pair->value };
            FormatItems(out, items, indent, allowance + 1, level + 1);
            out += ')';
        }
        else if (auto narrow = AsStringView<char>(val))
        {
            FormatString(out, *narrow, indent, allowance, level + 1);
        }
        else if (auto wide = AsStringView<wchar_t>(val))
        {
            FormatString(out, ConvertString<std::string>(*wide), indent, allowance, level + 1);
        }
        else
        {
            Write(out, Print(val));
        }
    }

    // A list, tuple, dict view or set of `val` too wide for a line; `isHost`: the list is a host's, whose len() is asked
    void FormatListTo(std::string& out, const InternalValue& val, const ListRef& list, bool isHost, int64_t indent, int64_t allowance, int level) const
    {
        if (list.GetRangeInfo())
        {
            Write(out, Print(val));
            return;
        }
        if (const auto kind = list.GetIteratorKind(); IsViewKind(kind))
        {
            // pprint has no layout for a dict view: its repr stays on one line. A set breaks as a list does, in braces and
            // sorted (_pprint_set, docs/tasks/0545)
            if (kind != IteratorKind::Set)
            {
                Write(out, Print(val));
                return;
            }
            // Item by item: a deadline can stop the iterator between two items, where libstdc++'s range constructor
            // would lose the last one it made
            std::vector<InternalValue> sorted;
            for (const auto& item : list)
            {
                sorted.push_back(item);
            }
            StableSortValues(sorted.begin(), sorted.end(), [](const InternalValue& left, const InternalValue& right) { return SafeKeyLess(left, right); });
            out += '{';
            FormatItems(out, sorted, indent, allowance + 1, level + 1);
            out += '}';
            return;
        }
        const bool isTuple = list.IsTuple();
        // A host's iteration may not know its size: its len() does
        const auto size = isHost ? GetHostObject(val)->Len() : list.GetSize();
        std::string_view end = isTuple ? (size == 1 ? ",)" : ")") : "]";
        out += isTuple ? '(' : '[';
        FormatItems(out, list, indent, allowance + static_cast<int64_t>(end.size()), level + 1);
        out += end;
    }

    // A dict, a mappingproxy or an object of `val` too wide for a line
    void FormatMapTo(std::string& out, const InternalValue& val, const MapRef& map, int64_t indent, int64_t allowance, int level) const
    {
        if (map.GetObjectClass() || PrintsAsHostRepr(map))
        {
            Write(out, Print(val));
            return;
        }
        // A host's mappingproxy breaks as the engine's own does, over its entries
        if (IsHostMappingProxy(map))
        {
            auto entries = map.GetEntries();
            SortEntriesByKey(entries);
            out += "mappingproxy({";
            FormatDictItems(out, entries, indent + 13, allowance + 2, level + 1);
            out += "})";
            return;
        }
        // pprint's _pprint_mappingproxy (docs/tasks/0523)
        if (const auto* proxied = map.GetProxiedMapping())
        {
            out += "mappingproxy(";
            FormatTo(out, *proxied, indent + 13, allowance + 1, level, true);
            out += ')';
            return;
        }
        auto entries = DumpedEntries(map);
        SortEntriesByKey(entries);
        out += '{';
        FormatDictItems(out, entries, indent, allowance + 1, level + 1);
        out += '}';
    }

    // The width of the one-line repr of val, or more than limit once it is known to exceed it:
    // every level of a nested value asks, so it must not print the whole value each time
    [[nodiscard]] int64_t ReprWidthAtMost(const InternalValue& val, int64_t limit, bool fresh = false) const
    {
        CheckStack();
        if (limit < 0)
        {
            return limit + 1;
        }
        // A dict, list or tuple met again inside itself measures as the recursion text it prints (docs/tasks/0562)
        const char* typeName = nullptr;
        const void* identity = fresh ? nullptr : ContainerIdentity(val, typeName);
        // A mappingproxy is measured by its repr even then, as _safe_repr takes it
        if (OnStack(identity) && std::strcmp(typeName, "mappingproxy") != 0)
        {
            return static_cast<int64_t>(RecursionText(typeName, identity).size());
        }
        std::optional<ListAdapter> hostItems;
        // A dict view or set is measured by its repr, as pprint's _safe_repr takes it: it may hold the dict that holds it,
        // which the repr prints as `...` where a walk of its items would not end
        if (auto list = ListOf(val, hostItems); list && !list->GetRangeInfo() && !IsViewKind(list->GetIteratorKind()))
        {
            const StackEntry stackEntry(Stack(), identity);
            return ItemsWidthAtMost(*list, limit);
        }
        // A mappingproxy is measured by its repr, as pprint's _safe_repr takes it (docs/tasks/0538)
        if (auto map = AsMap(val); map && !map->GetObjectClass() && !map->GetProxiedMapping() && !IsHostMappingProxy(*map) && !PrintsAsHostRepr(*map))
        {
            const StackEntry stackEntry(Stack(), identity);
            return EntriesWidthAtMost(DumpedEntries(*map), limit);
        }
        if (const auto* pair = GetIf<KeyValuePair>(&val))
        {
            return AddWidth(AddWidth(4, pair->key, limit), pair->value, limit);
        }
        // A string's repr is at least its characters and the quotes
        const auto narrow = AsStringView<char>(val);
        const auto wide = AsStringView<wchar_t>(val);
        const auto chars = narrow ? CodePointCount(*narrow) : wide ? CodePointCount(*wide)
                                                                   : 0;
        if (static_cast<int64_t>(chars) + 2 > limit)
        {
            return limit + 1;
        }
        return static_cast<int64_t>(CodePointCount(std::string_view(Print(val))));
    }

    // width plus the repr width of item, while width is within limit
    [[nodiscard]] int64_t AddWidth(int64_t width, const InternalValue& item, int64_t limit) const { return width > limit ? width : width + ReprWidthAtMost(item, limit - width); }

    // [a, b], (a, b) or (a,)
    [[nodiscard]] int64_t ItemsWidthAtMost(const ListRef& list, int64_t limit) const
    {
        int64_t width = 2;
        size_t count = 0;
        for (const auto& item : list)
        {
            width = AddWidth(width + (count++ != 0 ? 2 : 0), item, limit);
            if (width > limit)
            {
                return width;
            }
        }
        return width + (list.IsTuple() && count == 1 ? 1 : 0);
    }

    // {k: v, k: v}
    [[nodiscard]] int64_t EntriesWidthAtMost(const std::vector<KeyValuePair>& entries, int64_t limit) const
    {
        int64_t width = 2;
        for (size_t idx = 0; idx != entries.size() && width <= limit; ++idx)
        {
            width = AddWidth(AddWidth(width + (idx != 0 ? 2 : 0), entries[idx].key, limit) + 2, entries[idx].value, limit);
        }
        return width;
    }

    // _format_items: one item per line, each indented one column past the opening bracket
    template<typename Items>
    void FormatItems(std::string& out, const Items& items, int64_t indent, int64_t allowance, int level) const
    {
        ++indent;
        const InternalValue* pending = nullptr;
        // An item of a lazily evaluated list lives only for its step, so it is copied
        std::optional<InternalValue> held;
        bool first = true;
        auto flush = [&](int64_t itemAllowance) {
            if (!first)
            {
                NewLine(out, ",\n", indent);
            }
            first = false;
            FormatTo(out, *pending, indent, itemAllowance, level);
        };
        for (const auto& item : items)
        {
            if (pending)
            {
                flush(1);
            }
            held = item;
            pending = &*held;
        }
        if (pending)
        {
            flush(allowance);
        }
    }

    // _format_dict_items: `key: value` per line; a value goes on past its key's repr
    void FormatDictItems(std::string& out, const std::vector<KeyValuePair>& entries, int64_t indent, int64_t allowance, int level) const
    {
        ++indent;
        for (size_t idx = 0; idx != entries.size(); ++idx)
        {
            const bool last = idx + 1 == entries.size();
            const auto key = Print(entries[idx].key);
            Write(out, key);
            out += ": ";
            FormatTo(out, entries[idx].value, indent + static_cast<int64_t>(CodePointCount(std::string_view(key))) + 2, last ? allowance : 1, level);
            if (!last)
            {
                NewLine(out, ",\n", indent);
            }
        }
    }

    // A string as _pprint_str splits it, read forward by byte offsets, so that it needs no
    // memory beyond the pieces it writes
    struct PprintText
    {
        // The code point at pos (pos < str.size())
        [[nodiscard]] uint32_t At(size_t pos) const { return DecodeUtf8(str.substr(pos, NextCodePoint(str, pos) - pos)); }

        [[nodiscard]] std::string Repr(size_t from, size_t to) const { return PrettyPrinter::Repr(str.substr(from, to - from)); }

        // The end of the line that starts at pos, its line break included (str.splitlines(True))
        [[nodiscard]] size_t LineEnd(size_t pos) const
        {
            while (pos < str.size())
            {
                const auto cp = At(pos);
                pos = NextCodePoint(str, pos);
                if (IsLineBreak(cp))
                {
                    if (cp == '\r' && pos < str.size() && str[pos] == '\n')
                    {
                        ++pos;
                    }
                    break;
                }
            }
            return pos;
        }

        // The end of the part re.findall(r'\S*\s*', line) finds at pos: a word and the
        // whitespace after it
        [[nodiscard]] size_t PartEnd(size_t pos, size_t to) const
        {
            while (pos < to && !unicode::IsSpace(At(pos)))
            {
                pos = NextCodePoint(str, pos);
            }
            while (pos < to && unicode::IsSpace(At(pos)))
            {
                pos = NextCodePoint(str, pos);
            }
            return pos;
        }

        static int64_t Width(const std::string& repr) { return static_cast<int64_t>(CodePointCount(std::string_view(repr))); }

        std::string_view str;
    };

    // The pieces _pprint_str writes, each on a line of its own at column indent, within the cap
    // on the result (out holds what comes before them)
    struct PprintChunks
    {
        void Add(const std::string& chunk)
        {
            if (count != 0)
            {
                NewLine(joined, "\n", indent);
            }
            CheckSequenceSize(static_cast<uint64_t>(prefix) + joined.size() + chunk.size(), "a pprint result");
            joined += chunk;
            ++count;
        }

        size_t prefix = 0;
        int64_t indent = 0;
        std::string joined;
        size_t count = 0;
    };

    // The pieces of a line too wide for maxWidth: as many whole parts as fit in each, the
    // last part of the string with `lastAllowance` columns less
    static void SplitLine(const PprintText& text, PprintChunks& chunks, size_t from, size_t to, int64_t maxWidth, int64_t lastAllowance)
    {
        size_t current = from;
        size_t currentEnd = from;
        for (size_t partStart = from; partStart < to;)
        {
            const size_t partEnd = text.PartEnd(partStart, to);
            CountWork(partEnd - partStart);
            if (partEnd == to)
            {
                maxWidth -= lastAllowance;
            }
            if (PprintText::Width(text.Repr(current, partEnd)) > maxWidth)
            {
                if (currentEnd != current)
                {
                    chunks.Add(text.Repr(current, currentEnd));
                }
                current = partStart;
            }
            currentEnd = partEnd;
            partStart = partEnd;
        }
        if (currentEnd != current)
        {
            chunks.Add(text.Repr(current, currentEnd));
        }
    }

    // _pprint_str: the lines of the string (str.splitlines(True)), a line wider than the width
    // split after the whitespace of its words, each piece printed as its own repr on a line of
    // its own; the value pformat prints is parenthesized
    static void FormatString(std::string& out, std::string_view str, int64_t indent, int64_t allowance, int level)
    {
        if (str.empty())
        {
            Write(out, Repr(str));
            return;
        }
        const PprintText text{ str };
        if (level == 1)
        {
            ++indent;
            ++allowance;
        }
        const int64_t maxWidth = Width - indent;
        PprintChunks chunks{ out.size() + 2, indent, {}, 0 };
        std::string rep;
        for (size_t from = 0; from < str.size();)
        {
            const size_t to = text.LineEnd(from);
            CountWork(to - from);
            const bool lastLine = to == str.size();
            rep = text.Repr(from, to);
            if (PprintText::Width(rep) <= maxWidth - (lastLine ? allowance : 0))
            {
                chunks.Add(rep);
            }
            else
            {
                SplitLine(text, chunks, from, to, maxWidth, lastLine ? allowance : 0);
            }
            from = to;
        }
        if (chunks.count == 1)
        {
            // Python writes the repr of the last line here, which is that one chunk
            Write(out, rep);
            return;
        }
        Write(out, level == 1 ? "(" : "");
        Write(out, chunks.joined);
        Write(out, level == 1 ? ")" : "");
    }

    // The value of one UTF-8 character as NextCodePoint delimits it
    static uint32_t DecodeUtf8(std::string_view ch)
    {
        const auto lead = static_cast<unsigned char>(ch[0]);
        if (lead < 0x80 || ch.size() == 1)
        {
            return lead;
        }
        uint32_t value = lead & (lead >= 0xF0 ? 0x07U : lead >= 0xE0 ? 0x0FU
                                                                     : 0x1FU);
        for (size_t idx = 1; idx < ch.size(); ++idx)
        {
            value = (value << 6U) | (static_cast<unsigned char>(ch[idx]) & 0x3FU);
        }
        return value;
    }

    // The line boundaries of str.splitlines()
    static bool IsLineBreak(uint32_t cp) { return (cp >= 0x0A && cp <= 0x0D) || (cp >= 0x1C && cp <= 0x1E) || cp == 0x85 || cp == 0x2028 || cp == 0x2029; }

    static constexpr int64_t Width = 80;

    std::string operator()(const ListRef& list) const
    {
        CheckStack();
        std::string str;
        if (list.GetRangeInfo() || list.GetIteratorKind() != IteratorKind::None)
        {
            // A range prints as its repr: range(0, 3), a generator as <generator object ...>
            visitors::ValueRenderer<char>(str, true)(list);
            return str;
        }
        // A tuple prints as Python's: (a, b), and (a,) with one item
        const bool isTuple = list.IsTuple();
        const void* identity = m_fresh ? nullptr : list.GetIdentity();
        if (OnStack(identity))
        {
            return RecursionText(isTuple ? "tuple" : "list", identity);
        }
        const StackEntry stackEntry(Stack(), identity);
        auto os = std::back_inserter(str);

        str += isTuple ? "(" : "[";
        size_t count = 0;

        for (const auto& v : list)
        {
            if (count++ != 0)
            {
                fmt::format_to(os, ", ");
            }
            fmt::format_to(os, "{}", Print(v));
        }
        str += isTuple ? (count == 1 ? ",)" : ")") : "]";

        return str;
    }

    std::string operator()(const MapRef& map) const
    {
        CheckStack();
        std::string str;
        if (map.GetObjectClass())
        {
            // An object (namespace(), cycler(), joiner()) prints as its repr
            visitors::ValueRenderer<char>(str, true)(map);
            return str;
        }
        // mappingproxy({...}) (docs/tasks/0523): pprint's _safe_repr takes its repr, in the dict's order, and a
        // reference cycle through it prints {...} (docs/tasks/0538)
        if (map.GetProxiedMapping() || IsHostMappingProxy(map) || PrintsAsHostRepr(map))
        {
            visitors::ValueRenderer<char>(str, true)(map);
            return str;
        }
        const void* identity = m_fresh || map.IsHost() ? nullptr : map.GetIdentity();
        if (OnStack(identity))
        {
            return RecursionText("dict", identity);
        }
        const StackEntry stackEntry(Stack(), identity);
        auto os = std::back_inserter(str);

        fmt::format_to(os, "{{");

        // Python's pprint sorts dict keys; UTF-8 byte order is code point order
        auto entries = DumpedEntries(map);
        SortEntriesByKey(entries);

        bool isFirst = true;
        for (auto& entry : entries)
        {
            if (isFirst)
            {
                isFirst = false;
            }
            else
            {
                fmt::format_to(os, ", ");
            }

            fmt::format_to(os, "{}: ", Print(entry.key));
            fmt::format_to(os, "{}", Print(entry.value));
        }

        fmt::format_to(os, "}}");

        return str;
    }

    // A dictsort or items pair is a (key, value) tuple
    std::string operator()(const KeyValuePair& kwPair) const
    {
        std::string str;
        auto os = std::back_inserter(str);

        fmt::format_to(os, "({}, ", Print(kwPair.key));
        fmt::format_to(os, "{})", Print(kwPair.value));

        return str;
    }

    // Strings print as their repr: quoted the way Python picks, with escapes
    template<typename S>
    static std::string Repr(const S& str)
    {
        std::string result;
        visitors::ValueRenderer<char>(result, true)(str);
        return result;
    }

    std::string operator()(const std::string& str) const { return Repr(str); }

    std::string operator()(const std::string_view& str) const { return Repr(str); }

    std::string operator()(const std::wstring& str) const { return Repr(str); }

    std::string operator()(const std::wstring_view& str) const { return Repr(str); }

    std::string operator()(bool val) const { return val ? "True"s : "False"s; }

    std::string operator()(NoneValue) const { return "None"s; }
    std::string operator()(const UndefinedValue&) const { return "Undefined"s; }

    // A macro prints as its repr; Python's repr of a function names its address
    std::string operator()(const Callable& callable) const
    {
        std::string str;
        visitors::ValueRenderer<char>(str, true)(callable);
        return str.empty() ? "<callable>"s : str;
    }

    // Python's float repr: the shortest round-trip form, 1.0 rather than 1
    std::string operator()(double val) const { return Repr(val); }

    std::string operator()(int64_t val) const { return fmt::format("{}", val); }

    // NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): replaces BaseVisitor's deleted overload
    std::string operator()(const BigIntView& val) const { return std::string(CheckedDecimal(val)); }

    const RenderContext* m_context;
    // The containers this printer is printing, measuring or breaking over lines, unless it shares another's
    mutable std::vector<const void*> m_ownStack;
    std::vector<const void*>* m_sharedStack;
    // The value this printer prints is a copy Python makes, which its context does not hold
    bool m_fresh;
};

PrettyPrint::PrettyPrint(const FilterParams& params)
{
    ParseParams(NoArguments(), params);
}

InternalValue PrettyPrint::Filter(const InternalValue& baseVal, RenderContext& context)
{
    return PrettyPrinter::Format(baseVal, &context);
}

Serialize::Serialize(const FilterParams& params, const Serialize::Mode mode)
    : m_mode(mode)
{
    switch (mode)
    {
    case JsonMode:
    {
        static const auto args = MakeArgumentsTable({ { "indent", false } });
        ParseParams(args, params);
        break;
    }
    case TransformersJsonMode:
    {
        static const auto args = MakeArgumentsTable({ { "ensure_ascii", false }, { "indent", false }, { "separators", false }, { "sort_keys", false } });
        ParseParams(args, params);
        break;
    }
    default:
        ParseParams(NoArguments(), params);
        break;
    }
}

namespace
{

// The code point of one character as SplitCodePoints splits UTF-8: the lead byte keeps 5, 4 or
// 3 bits by its own value, so malformed text (an ASCII lead or a long run of continuation
// bytes) gives some value rather than an out-of-range shift
uint32_t Utf8CharValue(std::string_view ch)
{
    const auto lead = static_cast<unsigned char>(ch[0]);
    if (lead < 0x80 || ch.size() == 1)
    {
        return lead;
    }
    uint32_t cp = lead & (lead >= 0xF0 ? 0x07U : lead >= 0xE0 ? 0x0FU
                                                              : 0x1FU);
    for (size_t n = 1; n < ch.size(); ++n)
    {
        cp = (cp << 6) | (static_cast<unsigned char>(ch[n]) & 0x3FU);
    }
    return cp;
}

// The arguments of Python's json.dumps that the two tojson filters pass
struct JsonOptions
{
    std::optional<std::string> indent;
    // Jinja2's htmlsafe_json_dumps: <, >, & and ' become \u escapes, also in the indent
    bool htmlSafe = true;
    bool ensureAscii = true;
    bool sortKeys = true;
    // separators: by default ", " and ": ", or "," and ": " with an indent
    std::optional<std::pair<std::string, std::string>> separators;
};

// Python's json.dumps(value, ...) with the options above. Jinja2's tojson is sort_keys=True,
// the default ensure_ascii and htmlsafe_json_dumps' escaping; transformers' is
// ensure_ascii=False and insertion order, unescaped, with its arguments passed through.
// Outside strings the escaped characters can only come from the indent, which is escaped once
// up front.
class PythonJsonWriter
{
public:
    PythonJsonWriter(RenderContext& context, JsonOptions options)
        : m_context(context)
        , m_htmlSafe(options.htmlSafe)
        , m_ensureAscii(options.ensureAscii)
        , m_sortKeys(options.sortKeys)
        , m_plainBytes(PlainBytesOf(options.htmlSafe, options.ensureAscii))
        , m_indent(options.htmlSafe ? HtmlSafeIndent(std::move(options.indent)) : std::move(options.indent))
        , m_itemSeparator(options.separators ? options.separators->first : DefaultItemSeparator(m_indent.has_value()))
        , m_keySeparator(options.separators ? options.separators->second : ": ")
    {
    }

    InternalValue Write(const InternalValue& value)
    {
        WriteValue(value, 0);
        // The loop checks before each item; the last item and the closing brackets are checked here
        CheckSequenceSize(m_out.View().size(), "a JSON document");
        return m_out.Build();
    }

private:
    static std::optional<std::string> HtmlSafeIndent(std::optional<std::string> indent)
    {
        if (!indent)
        {
            return indent;
        }
        std::string result;
        for (auto ch : *indent)
        {
            switch (ch)
            {
            case '<':
                result += "\\u003c";
                break;
            case '>':
                result += "\\u003e";
                break;
            case '&':
                result += "\\u0026";
                break;
            case '\'':
                result += "\\u0027";
                break;
            default:
                result.push_back(ch);
                break;
            }
        }
        return result;
    }

    [[noreturn]] void Fail() const
    {
        m_context.GetRendererCallback()->ThrowRuntimeError(ErrorCode::InvalidValueType, ValuesList{});
        throw TemplateRuntimeError("tojson(): value is not JSON serializable");
    }

    void NewLine(size_t level)
    {
        if (!m_indent)
        {
            return;
        }
        m_out.push_back('\n');
        const std::string_view indent = *m_indent;
        for (size_t n = 0; n != level; ++n)
        {
            Append(indent);
        }
    }

    // Separators and the indent are the caller's strings of any length: each append is
    // checked against the cap, so they cannot grow the document past it between items
    void Append(std::string_view text)
    {
        CheckSequenceSize(static_cast<uint64_t>(m_out.View().size()) + text.size(), "a JSON document");
        m_out += text;
    }

    // Bytes json.dumps keeps as they are (and htmlsafe_json_dumps does not escape): printable
    // ASCII but " and \ (and <, >, & and '); without ensure_ascii, also 0x7F and every byte of
    // a character beyond ASCII
    static constexpr bool IsPlainJsonByte(unsigned char ch, bool htmlSafe, bool ensureAscii)
    {
        if (ch < 0x20 || ch == '"' || ch == '\\')
        {
            return false;
        }
        if (ch >= 0x7F)
        {
            return !ensureAscii;
        }
        return !htmlSafe || (ch != '<' && ch != '>' && ch != '&' && ch != '\'');
    }

    // json.dumps: ", " between items, "," with an indent, whose newline follows it
    static std::string DefaultItemSeparator(bool indented) { return indented ? "," : ", "; }

    using PlainBytes = std::array<bool, 256>;
    template<bool htmlSafe, bool ensureAscii>
    static const PlainBytes& PlainBytesOf()
    {
        static constexpr PlainBytes table = [] {
            PlainBytes result{};
            for (unsigned ch = 0; ch != 256; ++ch)
            {
                result[ch] = IsPlainJsonByte(static_cast<unsigned char>(ch), htmlSafe, ensureAscii);
            }
            return result;
        }();
        return table;
    }
    static const PlainBytes& PlainBytesOf(bool htmlSafe, bool ensureAscii)
    {
        if (htmlSafe)
        {
            return ensureAscii ? PlainBytesOf<true, true>() : PlainBytesOf<true, false>();
        }
        return ensureAscii ? PlainBytesOf<false, true>() : PlainBytesOf<false, false>();
    }

    void AppendUnit(uint32_t unit)
    {
        static const char hexDigits[] = "0123456789abcdef";
        m_out += "\\u";
        for (int shift = 12; shift >= 0; shift -= 4)
        {
            m_out.push_back(hexDigits[(unit >> shift) & 0xF]);
        }
    }

    // Writes runs of plain bytes with one append and decodes a code point only where a byte
    // needs escaping. Characters split as SplitCodePoints does, so malformed UTF-8 renders
    // as before: continuation bytes belong to the character before them.
    void WriteString(std::string_view str)
    {
        m_out.push_back('"');
        size_t pos = 0;
        while (pos != str.size())
        {
            auto start = pos;
            while (pos != str.size() && m_plainBytes[static_cast<unsigned char>(str[pos])])
            {
                ++pos;
            }
            if (pos != str.size() && pos != start && IsCodePointTail(str[pos]))
            {
                --pos;
            }
            m_out.append(str.data() + start, pos - start);
            CountWork(pos - start + 1);
            if (pos == str.size())
            {
                break;
            }
            auto end = pos + 1;
            while (end != str.size() && IsCodePointTail(str[end]))
            {
                ++end;
            }
            WriteChar(str.substr(pos, end - pos));
            pos = end;
        }
        m_out.push_back('"');
    }

    void WriteChar(std::string_view ch)
    {
        const auto cp = Utf8CharValue(ch);
        switch (cp)
        {
        case '"':
            m_out += "\\\"";
            break;
        case '\\':
            m_out += "\\\\";
            break;
        case '\n':
            m_out += "\\n";
            break;
        case '\r':
            m_out += "\\r";
            break;
        case '\t':
            m_out += "\\t";
            break;
        case '\b':
            m_out += "\\b";
            break;
        case '\f':
            m_out += "\\f";
            break;
        default:
            if (cp < 0x20 || (m_ensureAscii && cp >= 0x7F) || (m_htmlSafe && (cp == '<' || cp == '>' || cp == '&' || cp == '\'')))
            {
                if (cp >= 0x10000)
                {
                    AppendUnit(0xD800 + ((cp - 0x10000) >> 10));
                    AppendUnit(0xDC00 + ((cp - 0x10000) & 0x3FF));
                }
                else
                {
                    AppendUnit(cp);
                }
            }
            else
            {
                m_out.push_back(static_cast<char>(cp));
            }
            break;
        }
    }

    template<typename Items, typename WriteItem>
    void WriteContainer(char open, char close, const Items& items, size_t level, const WriteItem& writeItem)
    {
        m_out.push_back(open);
        bool isFirst = true;
        for (auto& item : items)
        {
            // A generator with no end must not grow the text past the cap
            CheckSequenceSize(m_out.View().size(), "a JSON document");
            if (!isFirst)
            {
                Append(m_itemSeparator);
            }
            isFirst = false;
            if (m_indent)
            {
                NewLine(level + 1);
            }
            writeItem(item);
        }
        if (m_indent && !isFirst)
        {
            NewLine(level);
        }
        m_out.push_back(close);
    }

    void WriteValue(const InternalValue& value, size_t level) // NOLINT(readability-function-cognitive-complexity): score 43, kept whole (task 0600)
    {
        // Python's json.dumps raises RecursionError on values nested deeper than its stack
        CheckStack();
        if (const auto* info = GetUndefinedInfo(value))
        {
            // json.dumps knows no Undefined; a plain undefined (a host's null) stays null
            throw TemplateRuntimeError(std::string("Object of type ") + UndefinedClassName(*info) + " is not JSON serializable");
        }
        if (value.IsNone() || value.IsUndefined())
        {
            m_out += "null";
        }
        else if (const auto* b = GetIf<bool>(&value))
        {
            m_out += *b ? "true" : "false";
        }
        else if (const auto* i = GetIf<int64_t>(&value))
        {
            m_out += std::to_string(*i);
        }
        else if (const auto big = AsBigInt(value))
        {
            m_out += CheckedDecimal(*big);
        }
        else if (const auto* d = GetIf<double>(&value))
        {
            m_out += JsonFloatText(*d);
        }
        else if (const auto view = AsStringView<char>(value))
        {
            WriteString(*view);
        }
        else if (auto str = GetAsSameString(std::string(), value))
        {
            WriteString(*str);
        }
        else if (const auto* pair = GetIf<KeyValuePair>(&value))
        {
            InternalValueList items{ pair->key, pair->value };
            WriteContainer('[', ']', items, level, [this, level](const InternalValue& item) { WriteValue(item, level + 1); });
        }
        else if (auto list = AsList(value))
        {
            if (const char* iterator = IteratorTypeName(list->GetIteratorKind()))
            {
                // A generator or reversed() iterator is no list to json.dumps (docs/tasks/0387)
                throw TemplateRuntimeError("Object of type "s + iterator + " is not JSON serializable");
            }
            if (const char* viewType = DictViewTypeName(list->GetIteratorKind()))
            {
                // Nor is a dict view (docs/tasks/0489)
                throw TemplateRuntimeError("Object of type "s + viewType + " is not JSON serializable");
            }
            if (list->IsRange())
            {
                // Nor is a range (docs/tasks/0401)
                throw TemplateRuntimeError("Object of type range is not JSON serializable");
            }
            WriteContainer('[', ']', *list, level, [this, level](const InternalValue& item) { WriteValue(item, level + 1); });
        }
        else if (auto map = AsMap(value))
        {
            // A host's list or tuple is an array
            if (const auto* host = map->GetHostObject(); host && host->IsSequence())
            {
                if (auto items = host->Iterate())
                {
                    WriteContainer('[', ']', *items, level, [this, level](const InternalValue& item) { WriteValue(item, level + 1); });
                    return;
                }
            }
            if (const char* objectClass = map->GetObjectClass())
            {
                // namespace(), cycler() and joiner() are objects, which json.dumps rejects
                throw TemplateRuntimeError("Object of type "s + objectClass + " is not JSON serializable");
            }
            // Nor is a mappingproxy a dict to it (docs/tasks/0523)
            if (map->GetProxiedMapping() || IsHostMappingProxy(*map))
            {
                throw TemplateRuntimeError("Object of type mappingproxy is not JSON serializable");
            }
            auto entries = DumpedEntries(*map);
            std::vector<std::pair<std::string, size_t>> order;
            order.reserve(entries.size());
            if (!m_sortKeys)
            {
                // Insertion order; json.dumps writes each key as it comes to it
                for (size_t idx = 0; idx != entries.size(); ++idx)
                {
                    order.emplace_back(KeyText(entries[idx].key), idx);
                }
            }
            // sort_keys: Python orders str keys by code point, which is UTF-8 byte order
            else if (std::all_of(entries.begin(), entries.end(), [](const KeyValuePair& entry) { return IsStringValue(entry.key); }))
            {
                for (size_t idx = 0; idx != entries.size(); ++idx)
                {
                    order.emplace_back(AsString(entries[idx].key), idx);
                }
                std::sort(order.begin(), order.end());
            }
            else
            {
                OrderNonStringKeys(entries, order);
            }
            WriteContainer('{', '}', order, level, [this, &entries, level](const std::pair<std::string, size_t>& item) {
                WriteString(item.first);
                Append(m_keySeparator);
                WriteValue(entries[item.second].value, level + 1);
            });
        }
        else if (const auto* callable = GetIf<Callable>(&value))
        {
            // json.dumps names the callable's type (docs/tasks/0368)
            throw TemplateRuntimeError("Object of type "s + visitors::PythonTypeName(*callable) + " is not JSON serializable");
        }
        else
        {
            Fail();
        }
    }

    // How json.dumps writes a float, also as a key
    static std::string JsonFloatText(double val)
    {
        if (std::isnan(val))
        {
            return "NaN";
        }
        if (std::isinf(val))
        {
            return val < 0 ? "-Infinity" : "Infinity";
        }
        return std::string(visitors::PythonFloatText(val).View());
    }

    // Python's `a < b` for two keys that json.dumps accepts: numbers (bool included) order
    // among themselves, strings among themselves, and anything else is a TypeError
    static bool KeyLess(const InternalValue& left, const InternalValue& right)
    {
        const bool leftString = IsStringValue(left);
        const bool rightString = IsStringValue(right);
        if (leftString && rightString)
        {
            return AsString(left) < AsString(right);
        }
        if (leftString || rightString || left.IsNone() || right.IsNone())
        {
            throw TemplateRuntimeError("'<' not supported between instances of '"s + visitors::PythonTypeName(left) + "' and '" + visitors::PythonTypeName(right) + "'");
        }
        return ConvertToBool(Apply2<visitors::BinaryMathOperation>(left, right, BinaryExpression::LogicalLt, BinaryExpression::CaseSensitive));
    }

    // The keys of a mapping with a key that is not a string, in sort_keys order, with the JSON
    // spelling of each: 1 is "1", 2.5 is "2.5", True is "true" and None is "null". A tuple or
    // an object is no JSON key; keys of types Python cannot compare (a str and an int) are a TypeError
    static std::string KeyText(const InternalValue& key)
    {
        if (IsStringValue(key))
        {
            return AsString(key);
        }
        if (const auto* i = GetIf<int64_t>(&key))
        {
            return std::to_string(*i);
        }
        if (const auto big = AsBigInt(key))
        {
            return std::string(CheckedDecimal(*big));
        }
        if (const auto* b = GetIf<bool>(&key))
        {
            return *b ? "true" : "false";
        }
        if (const auto* d = GetIf<double>(&key))
        {
            return JsonFloatText(*d);
        }
        if (key.IsNone())
        {
            return "null";
        }
        throw TemplateRuntimeError("keys must be str, int, float, bool or None, not "s + Apply<visitors::PythonTypeNameGetter>(key));
    }

    static void OrderNonStringKeys(const std::vector<KeyValuePair>& entries, std::vector<std::pair<std::string, size_t>>& order)
    {
        for (size_t idx = 0; idx != entries.size(); ++idx)
        {
            order.emplace_back(KeyText(entries[idx].key), idx);
        }
        StableSortValues(order.begin(), order.end(), [&entries](const auto& left, const auto& right) { return KeyLess(entries[left.second].key, entries[right.second].key); });
    }

    RenderContext& m_context;
    bool m_htmlSafe;
    bool m_ensureAscii;
    bool m_sortKeys;
    const PlainBytes& m_plainBytes;
    std::optional<std::string> m_indent;
    std::string m_itemSeparator;
    std::string m_keySeparator;
    StringBuilder<char> m_out;
};

// toyaml: a YAML document in block style that YAML 1.1 and 1.2 loaders read back as the same
// data. Mappings keep their order, nested collections indent by two spaces, empty ones are
// [] and {}, and the document has no trailing newline. A string is a plain scalar only when
// it cannot be read as anything else: it starts with a letter, _, / or a printable non-ASCII
// character, holds only those, digits, spaces and -.()+, ends with no space and is no
// null/bool word (y, n, yes, no, on, off, true, false, null in any case). Any other string is
// double-quoted with YAML escapes.
class YamlWriter
{
public:
    // Key bytes past which a key is written explicit: quoting expands a byte to at most four
    // (\xHH), so 255 bytes and the quotes stay within the 1024 characters of an implicit key
    static constexpr size_t MaxImplicitKey = 255;

    explicit YamlWriter(RenderContext& context)
        : m_context(context)
    {
    }

    InternalValue Write(const InternalValue& value)
    {
        WriteNode(value, 0, Position::Document);
        return m_out.Build();
    }

private:
    [[noreturn]] void Fail() const
    {
        m_context.GetRendererCallback()->ThrowRuntimeError(ErrorCode::InvalidValueType, ValuesList{});
        throw TemplateRuntimeError("toyaml(): value is not YAML serializable");
    }

    // The characters of a UTF-8 string as code points, each with its bytes; continuation bytes
    // belong to the character before them, as SplitCodePoints splits them
    template<typename Fn>
    static void ForEachChar(std::string_view str, const Fn& fn)
    {
        size_t pos = 0;
        WorkMeter meter;
        while (pos != str.size())
        {
            meter.Count();
            auto end = pos + 1;
            while (end != str.size() && IsCodePointTail(str[end]))
            {
                ++end;
            }
            const auto ch = str.substr(pos, end - pos);
            fn(Utf8CharValue(ch), ch);
            pos = end;
        }
    }

    static bool IsAsciiLetter(uint32_t cp) { return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z'); }

    static bool IsPlain(std::string_view str)
    {
        if (str.empty() || str.back() == ' ')
        {
            return false;
        }
        static const std::string_view words[] = { "y", "n", "yes", "no", "on", "off", "true", "false", "null" };
        for (const auto word : words)
        {
            if (std::equal(str.begin(), str.end(), word.begin(), word.end(), [](char l, char r) { return (l | 0x20) == r; }))
            {
                return false;
            }
        }
        bool plain = true;
        bool first = true;
        ForEachChar(str, [&plain, &first](uint32_t cp, std::string_view) {
            const bool startChar = IsAsciiLetter(cp) || cp == '_' || cp == '/' || (cp >= 0x80 && detail::IsPythonPrintable(cp));
            const bool innerChar = (cp >= '0' && cp <= '9') || cp == ' ' || cp == '-' || cp == '.' || cp == '(' || cp == ')' || cp == '+';
            plain = plain && (startChar || (!first && innerChar));
            first = false;
        });
        return plain;
    }

    void WriteHex(char kind, uint32_t cp, int digits)
    {
        static const char hexDigits[] = "0123456789ABCDEF";
        m_out.push_back('\\');
        m_out.push_back(kind);
        for (int shift = (digits - 1) * 4; shift >= 0; shift -= 4)
        {
            m_out.push_back(hexDigits[(cp >> shift) & 0xF]);
        }
    }

    void WriteString(std::string_view str)
    {
        if (IsPlain(str))
        {
            m_out.append(str.data(), str.size());
            return;
        }
        m_out.push_back('"');
        ForEachChar(str, [this](uint32_t cp, std::string_view ch) {
            switch (cp)
            {
            case '"':
                m_out += "\\\"";
                return;
            case '\\':
                m_out += "\\\\";
                return;
            case '\0':
                m_out += "\\0";
                return;
            case '\a':
                m_out += "\\a";
                return;
            case '\b':
                m_out += "\\b";
                return;
            case '\t':
                m_out += "\\t";
                return;
            case '\n':
                m_out += "\\n";
                return;
            case '\v':
                m_out += "\\v";
                return;
            case '\f':
                m_out += "\\f";
                return;
            case '\r':
                m_out += "\\r";
                return;
            case 0x1B:
                m_out += "\\e";
                return;
            default:
                break;
            }
            if (cp < 0x20 || cp == 0x7F)
            {
                WriteHex('x', cp, 2);
            }
            else if (cp < 0x80 || detail::IsPythonPrintable(cp))
            {
                m_out.append(ch.data(), ch.size());
            }
            else if (cp < 0x10000)
            {
                WriteHex('u', cp, 4);
            }
            else
            {
                WriteHex('U', cp, 8);
            }
        });
        m_out.push_back('"');
    }

    // YAML 1.1 reads a float only with a dot in it: 1e+20 is written 1.0e+20
    void WriteFloat(double val)
    {
        if (std::isnan(val))
        {
            m_out += ".nan";
            return;
        }
        if (std::isinf(val))
        {
            m_out += val < 0 ? "-.inf" : ".inf";
            return;
        }
        const auto text = visitors::PythonFloatText(val);
        const auto view = text.View();
        const auto exp = view.find('e');
        if (exp != std::string_view::npos && view.find('.') == std::string_view::npos)
        {
            m_out += view.substr(0, exp);
            m_out += ".0";
            m_out += view.substr(exp);
            return;
        }
        m_out += view;
    }

    // Every item but a collection's first starts a line: the document stays within the cap
    // a generator with no end, or quadratic indentation, would pass
    void NewLine(size_t indent)
    {
        CheckSequenceSize(m_out.View().size(), "a YAML document");
        m_out.push_back('\n');
        for (size_t n = 0; n != indent; ++n)
        {
            m_out.push_back(' ');
        }
    }

    // Where a node starts: the document start, after a sequence item's "-" or after a
    // mapping key's ":"
    enum class Position
    {
        Document,
        SequenceItem,
        MappingValue
    };

    // Before a scalar, an empty collection or the first line of a collection: nothing at the
    // document start, a space after "-" (a nested collection starts on that line) and, after
    // ":", a space or a new line at indent
    void StartNode(Position pos, size_t indent, bool blockCollection)
    {
        if (pos == Position::MappingValue && blockCollection)
        {
            NewLine(indent);
        }
        else if (pos != Position::Document)
        {
            m_out.push_back(' ');
        }
    }

    // Writes value with its lines at column indent
    void WriteNode(const InternalValue& value, size_t indent, Position pos)
    {
        CheckStack();
        if (const auto* info = GetUndefinedInfo(value))
        {
            throw TemplateRuntimeError(std::string("Object of type ") + UndefinedClassName(*info) + " is not YAML serializable");
        }
        auto scalar = [this, indent, pos] { StartNode(pos, indent, false); };
        if (value.IsNone() || value.IsUndefined())
        {
            scalar();
            m_out += "null";
        }
        else if (const auto* b = GetIf<bool>(&value))
        {
            scalar();
            m_out += *b ? "true" : "false";
        }
        else if (const auto* i = GetIf<int64_t>(&value))
        {
            scalar();
            m_out += std::to_string(*i);
        }
        else if (const auto big = AsBigInt(value))
        {
            scalar();
            m_out += CheckedDecimal(*big);
        }
        else if (const auto* d = GetIf<double>(&value))
        {
            scalar();
            WriteFloat(*d);
        }
        else if (const auto view = AsStringView<char>(value))
        {
            scalar();
            WriteString(*view);
        }
        else if (auto str = GetAsSameString(std::string(), value))
        {
            scalar();
            WriteString(*str);
        }
        else if (const auto* pair = GetIf<KeyValuePair>(&value))
        {
            const InternalValueList items{ InternalValue(pair->key), pair->value };
            WriteSequence(items, indent, pos);
        }
        else if (auto list = AsList(value))
        {
            WriteSequence(*list, indent, pos);
        }
        else if (auto map = AsMap(value))
        {
            WriteMapping(*map, indent, pos);
        }
        else
        {
            Fail();
        }
    }

    template<typename Items>
    void WriteSequence(const Items& items, size_t indent, Position pos)
    {
        bool isFirst = true;
        for (const auto& item : items)
        {
            if (isFirst)
            {
                StartNode(pos, indent, true);
            }
            else
            {
                NewLine(indent);
            }
            isFirst = false;
            m_out.push_back('-');
            WriteNode(item, indent + 2, Position::SequenceItem);
        }
        if (isFirst)
        {
            StartNode(pos, indent, false);
            m_out += "[]";
        }
    }

    void WriteMapping(const MapRef& map, size_t indent, Position pos)
    {
        if (const char* objectClass = map.GetObjectClass())
        {
            // namespace(), cycler() and joiner() are objects, not data
            throw TemplateRuntimeError("Object of type "s + objectClass + " is not YAML serializable");
        }
        // A key that is not a string is written as its str() spelling (DictKeyText), as at the
        // public boundary (docs/tasks/0036)
        const auto entries = map.GetEntries();
        std::vector<std::string> keys;
        keys.reserve(entries.size());
        for (const auto& entry : entries)
        {
            keys.push_back(IsStringValue(entry.key) ? AsString(entry.key) : DictKeyText(entry.key));
        }
        if (keys.empty())
        {
            StartNode(pos, indent, false);
            m_out += "{}";
            return;
        }
        bool isFirst = true;
        for (size_t idx = 0; idx != keys.size(); ++idx)
        {
            const auto& key = keys[idx];
            if (isFirst)
            {
                StartNode(pos, indent, true);
            }
            else
            {
                NewLine(indent);
            }
            isFirst = false;
            if (key.size() > MaxImplicitKey)
            {
                // YAML limits an implicit key to 1024 characters; a longer one is "? key" with
                // the value on a ": " line of its own
                m_out += "? ";
                WriteString(key);
                NewLine(indent);
            }
            else
            {
                WriteString(key);
            }
            m_out.push_back(':');
            WriteNode(entries[idx].value, indent + 2, Position::MappingValue);
        }
    }

    RenderContext& m_context;
    StringBuilder<char> m_out;
};

// json.dumps' indent: a string as it is, an int (a bool among them) as that many spaces, none
// for None or no argument
std::optional<std::string> JsonIndent(const InternalValue& indentVal)
{
    if (auto str = GetAsSameString(std::string(), indentVal))
    {
        return str;
    }
    if (const auto* count = GetIf<int64_t>(&indentVal))
    {
        const auto spaces = std::max<int64_t>(0, *count);
        CheckSequenceSize(static_cast<uint64_t>(spaces), "an indentation");
        return std::string(static_cast<size_t>(spaces), ' ');
    }
    if (const auto* flag = GetIf<bool>(&indentVal))
    {
        return std::string(*flag ? 1 : 0, ' ');
    }
    if (const auto* undefinedInfo = GetUndefinedInfo(indentVal))
    {
        ThrowUndefined(*undefinedInfo);
    }
    if (!IsEmpty(indentVal))
    {
        throw TemplateRuntimeError("can't multiply sequence by non-int of type '"s + Apply<visitors::PythonTypeNameGetter>(indentVal) + "'");
    }
    return std::nullopt;
}

// json.dumps' separators: a pair of strings (item separator, key separator), or None
std::optional<std::pair<std::string, std::string>> JsonSeparators(const InternalValue& separatorsVal)
{
    if (const auto* undefinedInfo = GetUndefinedInfo(separatorsVal))
    {
        ThrowUndefined(*undefinedInfo);
    }
    if (IsEmpty(separatorsVal))
    {
        return std::nullopt;
    }
    // Any iterable of two strings unpacks, a string of two characters among them
    InternalValueList items;
    if (auto str = GetAsSameString(std::string(), separatorsVal))
    {
        // Two characters unpack; a third is already an error, so a long string stops there
        for (size_t pos = 0; pos != str->size() && items.size() != 3;)
        {
            auto end = pos + 1;
            while (end != str->size() && IsCodePointTail((*str)[end]))
            {
                ++end;
            }
            items.emplace_back(str->substr(pos, end - pos));
            pos = end;
        }
    }
    else if (auto list = AsList(separatorsVal))
    {
        items = list->ToValueList();
    }
    else if (auto map = AsMap(separatorsVal); map && !map->GetObjectClass())
    {
        // A dict unpacks its keys; a long one fails before they are copied
        if (map->GetSize() > 2)
        {
            throw TemplateRuntimeError("too many values to unpack (expected 2)");
        }
        items = map->GetKeyValues();
    }
    else
    {
        throw TemplateRuntimeError("cannot unpack non-iterable "s + Apply<visitors::PythonTypeNameGetter>(separatorsVal) + " object");
    }
    if (items.size() != 2)
    {
        throw TemplateRuntimeError(items.size() > 2 ? "too many values to unpack (expected 2)" : "not enough values to unpack (expected 2, got " + std::to_string(items.size()) + ")");
    }
    auto item = GetAsSameString(std::string(), items[0]);
    auto key = GetAsSameString(std::string(), items[1]);
    if (!item || !key)
    {
        throw TemplateRuntimeError("tojson(): separators must be a pair of strings");
    }
    return std::make_pair(std::move(*item), std::move(*key));
}

// htmlsafe_json_dumps(value, dumps=policy): dumps(value[, indent=indent]) must be a str, whose <, >, & and ' become
// \u escapes. `indent` is null when the filter was not given one
InternalValue CallJsonDumps(const UserCallable& dumps, const InternalValue& value, const InternalValue* indent, RenderContext& context)
{
    const InternalValue callable = visitors::InputValueConvertor::ConvertUserCallable(dumps);
    CallParams params;
    params.posParams.push_back(value);
    if (indent)
    {
        params.kwParams["indent"] = *indent;
    }
    const InternalValue result = GetIf<Callable>(&callable)->GetExpressionCallable()(params, context);
    std::optional<std::string> text = GetAsSameString(std::string(), result);
    if (!text)
    {
        if (auto wide = GetAsSameString(std::wstring(), result))
        {
            text = ConvertString<std::string>(*wide);
        }
    }
    if (!text)
    {
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::AttributeError, "'"s + Apply<visitors::PythonTypeNameGetter>(result) + "' object has no attribute 'replace'");
    }
    // Each of the four characters becomes a six-character escape: the result is checked against the cap first
    const auto escapes = static_cast<uint64_t>(std::count_if(text->begin(), text->end(), [](char ch) { return ch == '<' || ch == '>' || ch == '&' || ch == '\''; }));
    CheckSequenceSize(static_cast<uint64_t>(text->size()) + (5 * escapes), "a JSON document");
    std::string escaped;
    escaped.reserve(static_cast<size_t>(text->size() + (5 * escapes)));
    for (const char ch : *text)
    {
        switch (ch)
        {
        case '<':
            escaped += "\\u003c";
            break;
        case '>':
            escaped += "\\u003e";
            break;
        case '&':
            escaped += "\\u0026";
            break;
        case '\'':
            escaped += "\\u0027";
            break;
        default:
            escaped.push_back(ch);
            break;
        }
    }
    return InternalValue(escaped);
}

} // namespace

InternalValue Serialize::Filter(const InternalValue& value, RenderContext& context)
{
    if (m_mode == YamlMode)
    {
        // YAML is no HTML: under autoescape the result is escaped like any string
        return YamlWriter(context).Write(value);
    }

    // json.dumps encodes a str before it looks at indent, so only other values check it
    const bool isString = IsStringValue(value) || GetAsSameString(std::string(), value);
    JsonOptions options;
    // The argument is still evaluated: a failing or host-callable indent runs as in Python
    // Whether it was passed matters to a policy's dumps function only, so the lookup that tells is made for that
    auto* callback = context.GetRendererCallback();
    const FilterPolicies& policies = callback->GetFilterPolicies();
    const bool dumpsCalled = m_mode != TransformersJsonMode && policies.jsonDumps.callable;
    bool indentGiven = false;
    auto indentVal = dumpsCalled ? this->GetArgumentValue("indent", context, indentGiven) : this->GetArgumentValue("indent", context);
    if (m_mode == TransformersJsonMode)
    {
        options.indent = JsonIndent(isString ? InternalValue() : indentVal);
        // transformers' tojson: json.dumps(x, ensure_ascii=False, indent=None, separators=None, sort_keys=False),
        // a plain string
        options.htmlSafe = false;
        options.ensureAscii = ConvertToBool(this->GetArgumentValue("ensure_ascii", context));
        options.sortKeys = ConvertToBool(this->GetArgumentValue("sort_keys", context));
        // JSONEncoder reads separators when it is made, before it sees the value
        options.separators = JsonSeparators(this->GetArgumentValue("separators", context));
        return PythonJsonWriter(context, std::move(options)).Write(value);
    }

    // Jinja2's do_tojson: json.dumps with sort_keys=True, then htmlsafe_json_dumps escapes
    // <, >, & and ' so the result is safe in HTML and <script> (PythonJsonWriter does both). The json.dumps
    // policies are the defaults (docs/tasks/0435)
    InternalValue resultVal;
    if (dumpsCalled)
    {
        resultVal = CallJsonDumps(policies.jsonDumps, value, IsArgumentSet(indentVal, indentGiven) ? &indentVal : nullptr, context);
    }
    else
    {
        // A policy's dumps function takes indent as it is; the built-in writer converts it
        options.indent = JsonIndent(isString ? InternalValue() : indentVal);
        options.sortKeys = policies.jsonSortKeys;
        options.ensureAscii = policies.jsonEnsureAscii;
        options.separators = policies.jsonSeparators;
        if (!options.indent && IsEmpty(indentVal))
        {
            options.indent = policies.jsonIndent;
        }
        resultVal = PythonJsonWriter(context, std::move(options)).Write(value);
    }
    // tojson output is always Markup: safe for HTML, so in prompt mode it is neutralized first (docs/tasks/0358)
    if (const auto* prompt = callback->GetPromptEscaper())
    {
        return detail::PromptEscape(resultVal, *prompt, callback);
    }
    resultVal.SetMarkup();
    return resultVal;
}

void StringFormat::SetConstantBase(const InternalValue& base)
{
    auto format = AsStringView<char>(base);
    if (format && !base.IsMarkup())
    {
        m_constFormat = std::make_shared<const CompiledPercentFormat>(std::string(*format));
    }
}

InternalValue StringFormat::Filter(const InternalValue& baseVal, RenderContext& context)
{
    // Jinja2's do_format is printf-style: str(value) % (kwargs or args)
    auto* callback = context.GetRendererCallback();
    // A narrow string is used in place; anything else is converted to its text first
    std::string ownedFormat;
    std::string_view format;
    // A literal format was parsed at Load
    if (!m_constFormat)
    {
        auto formatView = AsStringView<char>(baseVal);
        if (!formatView)
        {
            ownedFormat = AsString(InternalValue(callback->GetAsTargetString(baseVal)));
            formatView = ownedFormat;
        }
        format = *formatView;
    }
    // str() of an undefined is empty, and Python's '' % args has an argument left over
    if (GetUndefinedInfo(baseVal) && m_params.HasPositional())
    {
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::TypeError, "not all arguments converted during string formatting");
    }
    if (m_params.HasPositional() && m_params.HasKeywords())
    {
        throw TemplateRuntimeError("format(): can't handle positional and keyword arguments at the same time");
    }
    auto params = m_params.Evaluate(context);
    bool markup = baseVal.IsMarkup();
    // Neutralizes the arguments of a Markup format in prompt mode
    const auto* prompt = markup ? callback->GetPromptEscaper() : nullptr;
    std::string formatted;
    if (!params.kwParams.empty())
    {
        InternalDict mapping;
        for (auto& [name, value] : params.kwParams)
        {
            mapping[name] = value;
        }
        InternalValue values = CreateMapAdapter(std::move(mapping));
        // Markup % args escapes what the arguments convert to and stays Markup
        formatted = m_constFormat ? m_constFormat->Format(values) : PythonPercentFormat(format, values, markup, prompt);
    }
    else
    {
        formatted = m_constFormat ? m_constFormat->Format(params.posParams.data(), params.posParams.size())
                                  : PythonPercentFormat(format, params.posParams.data(), params.posParams.size(), markup, prompt);
    }
    InternalValue result(formatted);
    result.SetMarkup(baseVal.IsMarkup());
    return result;
}

XmlAttrFilter::XmlAttrFilter(const FilterParams& params)
{
    static const auto args = MakeArgumentsTable({ { "autospace", false, true } });
    ParseParams(args, params);
}

InternalValue XmlAttrFilter::Filter(const InternalValue& baseVal, RenderContext& context) // NOLINT(readability-function-cognitive-complexity): score 26, kept whole (task 0600)
{
    // Evaluated before the call, as Python does, even where no attribute is written (docs/tasks/0660)
    const InternalValue autospace = GetArgumentValue("autospace", context);
    // Python's do_xmlattr calls d.items(): an undefined value fails whatever its policy, and
    // anything that is not a mapping has no items
    CheckUndefinedUse(baseVal, UndefinedUse::Call);
    auto map = AsMap(baseVal);
    if (!map)
    {
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::AttributeError, "'"s + Apply<visitors::PythonTypeNameGetter>(baseVal) + "' object has no attribute 'items'");
    }
    // An object such as namespace() (whose attribute error names only the attribute) or a host object
    if (const auto* objectClass = map->GetObjectClass())
    {
        if (!map->IsHost() && std::string_view(objectClass) == "Namespace")
        {
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::AttributeError, "items");
        }
        throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::AttributeError, "'"s + Apply<visitors::PythonTypeNameGetter>(baseVal) + "' object has no attribute 'items'");
    }

    auto escape = [](const std::string& str) { return EscapeHtml(std::string_view(str)); };

    // Port of Jinja2's do_xmlattr: key="escaped str(value)" in the mapping's order, None and
    // undefined values left out. A macro, a class among the globals and a bound method print
    // their repr, and so do lipsum and a value's method (docs/tasks/0368); a host callable has no
    // str() here, Python's names an address (docs/tasks/0305)
    std::string result;
    for (auto& [keyValue, value] : map->GetItemEntries())
    {
        if (IsEmpty(value))
        {
            continue;
        }
        if (const auto* callable = GetIf<Callable>(&value))
        {
            std::string text;
            visitors::ValueRenderer<char>(text, false)(*callable);
            if (text.empty())
            {
                continue;
            }
        }
        // Jinja2 searches the key for whitespace with a regular expression, which only takes text
        if (!IsStringValue(keyValue))
        {
            throw TemplateRuntimeError("expected string or bytes-like object, got '"s + Apply<visitors::PythonTypeNameGetter>(keyValue) + "'");
        }
        const auto key = AsString(keyValue);
        // Jinja2 rejects keys with whitespace, "/", ">" or "="
        if (std::any_of(key.begin(), key.end(), [](char ch) { return std::strchr(" \t\n\r\f\v/>=", ch) != nullptr && ch != 0; }))
        {
            // Jinja2: ValueError(f"Invalid character in attribute name: {key!r}")
            std::string message = "Invalid character in attribute name: ";
            Apply<visitors::ValueRenderer<char>>(keyValue, message, true);
            throw TemplateRuntimeError(TemplateRuntimeError::PythonClass::ValueError, message);
        }
        // escape() takes __html__ of a value that has it: Markup, a host object, a template module
        auto* renderer = context.GetRendererCallback();
        auto text = HasHtml(value) ? AsString(MarkupEscape(value, renderer)) : escape(AsString(InternalValue(renderer->GetAsTargetString(value))));
        result += (result.empty() ? "" : " ") + escape(key) + "=\"" + text + "\"";
    }

    if (!result.empty() && ConvertToBool(autospace))
    {
        result.insert(0, 1, ' ');
    }
    // Markup under autoescape, a plain str otherwise. The Markup is safe for HTML: in prompt mode it is neutralized
    // first (docs/tasks/0358)
    InternalValue resultVal(TargetString(std::move(result)));
    auto* callback = context.GetRendererCallback();
    if (const auto* prompt = callback->GetPromptEscaper(); prompt && context.IsAutoescape())
    {
        return detail::PromptEscape(resultVal, *prompt, callback);
    }
    resultVal.SetMarkup(context.IsAutoescape());
    return resultVal;
}

} // namespace filters
} // namespace v2
} // namespace jinja2
