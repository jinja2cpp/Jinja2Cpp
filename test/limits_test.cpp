// Settings::Limits (docs/tasks/0262): every limit fails the render with
// ErrorCode::ResourceLimitExceeded and names its field, the depth limits keep
// ErrorCode::RecursionLimitExceeded, and every template here renders with the default limits.
#include "test_tools.h"
// The internals are in the static library only (FreeingUncountedObjectsGivesNoBudget)
#ifndef JINJA2CPP_LINK_AS_SHARED
#include "../src/cycle_collector.h"
#include "../src/engine_errors.h"
#include "../src/internal_value.h"
#include "../src/recursion_guard.h"
#include "../src/template_dict.h"
#endif

#include <jinja2cpp/big_int.h>
#include <jinja2cpp/error_info.h>
#include <jinja2cpp/filesystem_handler.h>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <jinja2cpp/value.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <memory>
#include <ratio>
#include <optional>
#include <istream>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
#define JINJA2CPP_TEST_SANITIZED 1
#endif
#ifdef __has_feature
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer) || __has_feature(undefined_behavior_sanitizer)
#define JINJA2CPP_TEST_SANITIZED 1
#endif
#endif

using namespace jinja2;

namespace
{
struct LimitCase
{
    std::string name;
    std::string source;
    std::function<void(Settings::Limits&)> set;
    // The field the render fails on; empty when it renders
    std::string field;
    // Load fails instead of Render
    bool atLoad = false;
};

std::string Repeat(const std::string& part, std::size_t count)
{
    std::string result;
    for (std::size_t i = 0; i < count; ++i)
    {
        result += part;
    }
    return result;
}

constexpr const char* DoublingMacro = "{% macro f(n) %}{% if n %}{{ f(n - 1) }}{{ f(n - 1) }}{% endif %}{% endmacro %}{{ f(40) }}";
constexpr const char* MacroDepth = "{% macro f(n) %}{% if n %}{{ f(n - 1) }}{% endif %}{% endmacro %}";

std::vector<LimitCase> Cases()
{
    return {
        { "RangeOver", "{{ range(100001)|list|length }}", [](auto& l) { l.maxRange = 100000; }, "maxRange" },
        { "RangeAt", "{{ range(100000)|list|length }}", [](auto& l) { l.maxRange = 100000; }, "" },
        { "RangeNegativeStep", "{{ range(0, -100001, -1)|length }}", [](auto& l) { l.maxRange = 100000; }, "maxRange" },
        { "RangeStep", "{{ range(0, 200000, 2)|length }}", [](auto& l) { l.maxRange = 100000; }, "" },
        { "RangeEmpty", "{{ range(10, 0)|length }}", [](auto& l) { l.maxRange = 1; }, "" },
        { "RepeatOver", "{{ 'x' * 2000 }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "RepeatAt", "{{ ('x' * 1000)|length }}", [](auto& l) { l.maxSequenceSize = 1000; }, "" },
        { "ListOver", "{{ range(2000)|list|length }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "DictBlockSetOver", "{% set d = {'a': 1} %}{% set d.b %}x{% endset %}", [](auto& l) { l.maxSequenceSize = 1; }, "maxSequenceSize" },
        { "DictBlockSetReplaces", "{% set d = {'a': 1} %}{% set d.a %}x{% endset %}", [](auto& l) { l.maxSequenceSize = 1; }, "" },
        { "DictSetdefaultOver", "{% set d = {'a': 1} %}{{ d.setdefault('b', 1) }}", [](auto& l) { l.maxSequenceSize = 1; }, "maxSequenceSize" },
        { "DictSetdefaultFinds", "{% set d = {'a': 1} %}{{ d.setdefault('a', 1) }}", [](auto& l) { l.maxSequenceSize = 1; }, "" },
        { "DictUpdateOver", "{% set d = {'a': 1} %}{% if d.update(b=1) %}{% endif %}", [](auto& l) { l.maxSequenceSize = 1; }, "maxSequenceSize" },
        { "DictUpdateReplaces", "{% set d = {'a': 1} %}{% if d.update(a=2) %}{% endif %}", [](auto& l) { l.maxSequenceSize = 1; }, "" },
        // `loop` iterated or collected: a generator with no size, held to the limit as it grows
        { "LoopListOver", "{% for x in range(2000) %}{% set rest = loop|list %}{% endfor %}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "LoopListAt", "{% for x in range(1001) %}{{ loop|list|length }}{% endfor %}", [](auto& l) { l.maxSequenceSize = 1000; }, "" },
        { "SetDifferenceOver", "{{ (range(1001) - {}.keys())|length }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "SetDifferenceAt", "{{ (range(1000) - {}.keys())|length }}", [](auto& l) { l.maxSequenceSize = 1000; }, "" },
        { "SetDifferenceDuplicatesAt", "{{ ((range(1000)|list + range(1000)|list) - {}.keys())|length }}", [](auto& l) { l.maxSequenceSize = 2000; }, "" },
        // !a escapes grow the repr: 'é' plus 11 ASCII characters is 15 UTF-8 units, 17 escaped (0317)
        { "AsciiConversionOver", "{{ '{!a}'.format('\xc3\xa9' ~ 'x' * 11) }}", [](auto& l) { l.maxSequenceSize = 16; }, "maxSequenceSize" },
        { "AsciiConversionAt", "{{ '{!a}'.format('\xc3\xa9' ~ 'x' * 11) }}", [](auto& l) { l.maxSequenceSize = 17; }, "" },
        { "LoopLengthOver", "{% for x in range(2000) if x %}{{ loop.length }}{% endfor %}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "SequenceAboveCap", "{{ ('x' * 1000)|length }}", [](auto& l) { l.maxSequenceSize = UINT64_MAX; }, "" },
        // Past the built-in cap as well: the render's own limit is reported
        { "RepeatAboveCap", "{{ 'x' * 100000000 }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        // A case mapping can lengthen a string: U+0390 (two UTF-8 bytes) uppercases to six
        { "CaseMethodOver", "{{ ('\xce\x90' * 400).upper() }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "CaseMethodAt", "{{ ('\xce\x90' * 100).upper()|length }}", [](auto& l) { l.maxSequenceSize = 1000; }, "" },
        { "CaseFilterOver", "{{ ('\xce\x90' * 400)|upper }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "CaseTitleOver", "{{ ('\xce\x90 ' * 300).title() }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        // Characters a mapping leaves unchanged still count after one that grew: 4 bytes in, 8 out
        { "CaseUnchangedTailOver", "{{ '\xce\x90' ~ ('1' * 2) }}{{ ('\xce\x90' ~ ('1' * 2)).upper() }}", [](auto& l) { l.maxSequenceSize = 6; }, "maxSequenceSize" },
        { "CaseSwapcaseTailOver", "{{ ('\xce\x90' * 2 ~ '1' * 5).swapcase() }}", [](auto& l) { l.maxSequenceSize = 12; }, "maxSequenceSize" },
        { "CaseFilterTitleTailOver", "{{ ('\xce\x90' ~ '-' * 5)|title }}", [](auto& l) { l.maxSequenceSize = 10; }, "maxSequenceSize" },
        { "CenterAboveCap", "{{ 'x'|center(100000000) }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        // f(*args) builds the argument list from the iterable (docs/tasks/0220)
        { "UnpackedArgsOver", "{% macro m() %}{{ varargs|length }}{% endmacro %}{{ m(*range(2000)) }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "UnpackedArgsAt", "{% macro m() %}{{ varargs|length }}{% endmacro %}{{ m(1, *range(999)) }}", [](auto& l) { l.maxSequenceSize = 1000; }, "" },
        { "UnpackedGeneratorOver", "{% macro m() %}{{ varargs|length }}{% endmacro %}{{ m(*range(2000)|select) }}", [](auto& l) { l.maxSequenceSize = 1000; }, "maxSequenceSize" },
        { "OutputOver", "{% for i in range(2000) %}x{% endfor %}", [](auto& l) { l.maxOutputSize = 1000; }, "maxOutputSize" },
        { "OutputAt", "{% for i in range(1000) %}x{% endfor %}", [](auto& l) { l.maxOutputSize = 1000; }, "" },
        { "OutputLongText", "{{ 'x' * 2000 }}", [](auto& l) { l.maxOutputSize = 1000; }, "maxOutputSize" },
        { "TemplateSizeOver", Repeat("x", 2000), [](auto& l) { l.maxTemplateSize = 1000; }, "maxTemplateSize", true },
        { "TemplateSizeAt", Repeat("x", 1000), [](auto& l) { l.maxTemplateSize = 1000; }, "" },
        { "IncludedSizeOver", "{% include 'big' %}", [](auto& l) { l.maxTemplateSize = 1000; }, "maxTemplateSize" },
        { "LoadsOver", "{% include 'a' %}{% include 'b' %}{% include 'c' %}", [](auto& l) { l.maxTemplateLoads = 2; }, "maxTemplateLoads" },
        { "LoadsAt", "{% include 'a' %}{% include 'b' %}", [](auto& l) { l.maxTemplateLoads = 2; }, "" },
        { "LoadsSameName", "{% include 'a' %}{% include 'a' %}{% include 'a' %}", [](auto& l) { l.maxTemplateLoads = 1; }, "" },
        { "LoadsImport", "{% import 'a' as x %}{% from 'b' import y %}{% extends 'c' %}", [](auto& l) { l.maxTemplateLoads = 2; }, "maxTemplateLoads" },
        { "StepsMacro", DoublingMacro, [](auto& l) { l.maxRenderSteps = 100000; }, "maxRenderSteps" },
        { "StepsLoop", "{% for i in range(1000000) %}{% endfor %}", [](auto& l) { l.maxRenderSteps = 100000; }, "maxRenderSteps" },
        { "StepsMaxIsNone", "{% for i in range(1000) %}{% endfor %}", [](auto& l) { l.maxRenderSteps = UINT64_MAX; }, "" },
        { "StepsMaxWithTime", "{% for i in range(10**9) %}{% endfor %}",
          [](auto& l) {
              l.maxRenderSteps = UINT64_MAX;
              l.maxRenderTime = std::chrono::milliseconds(50);
          },
          "maxRenderTime" },
        { "StepsMaxLessOne", "{% for i in range(1000) %}{% endfor %}", [](auto& l) { l.maxRenderSteps = UINT64_MAX - 1; }, "" },
        { "TimeNegative", "{% for i in range(5000) %}{% endfor %}", [](auto& l) { l.maxRenderTime = std::chrono::milliseconds(-5); }, "" },
        { "TimeForever", "{% for i in range(5000) %}{% endfor %}", [](auto& l) { l.maxRenderTime = std::chrono::milliseconds(INT64_MAX); }, "" },
        { "StepsLoopFilter", "{% for i in range(1000000) if false %}{% endfor %}", [](auto& l) { l.maxRenderSteps = 100000; }, "maxRenderSteps" },
        // The template, its body, the call of range() and ten iterations
        { "StepsAt", "{% for i in range(10) %}{% endfor %}", [](auto& l) { l.maxRenderSteps = 13; }, "" },
        { "StepsOneOver", "{% for i in range(10) %}{% endfor %}", [](auto& l) { l.maxRenderSteps = 12; }, "maxRenderSteps" },
        // The template and nine calls
        { "RenderDepthOver", std::string(MacroDepth) + "{{ f(9) }}", [](auto& l) { l.maxRenderDepth = 10; }, "RecursionLimitExceeded" },
        { "RenderDepthAt", std::string(MacroDepth) + "{{ f(8) }}", [](auto& l) { l.maxRenderDepth = 10; }, "" },
        { "RenderDepthStackOnly", std::string(MacroDepth) + "{{ f(400) }}", [](auto& l) { l.maxRenderDepth = 0; }, "" },
        { "ExpressionDepthOver", "{{ ((((1)))) }}", [](auto& l) { l.maxExpressionDepth = 4; }, "RecursionLimitExceeded", true },
        { "ExpressionDepthAt", "{{ (((1))) }}", [](auto& l) { l.maxExpressionDepth = 4; }, "" },
        { "TargetDepthOver", "{% for (((a))) in [1] %}{% endfor %}", [](auto& l) { l.maxExpressionDepth = 3; }, "RecursionLimitExceeded", true },
        { "OperatorsOver", "{{ 1 + 1 + 1 + 1 + 1 }}", [](auto& l) { l.maxExpressionOperators = 3; }, "RecursionLimitExceeded", true },
        { "OperatorsAt", "{{ 1 + 1 + 1 + 1 }}", [](auto& l) { l.maxExpressionOperators = 3; }, "" },
        // The padding of a batch's last row is a sequence the filter builds (docs/tasks/0282)
        { "BatchFillOver", "{{ [1]|batch(20000, 0)|first|length }}", [](auto& l) { l.maxSequenceSize = 10000; }, "maxSequenceSize" },
        { "BatchFillAt", "{{ [1]|batch(10000, 0)|first|length }}", [](auto& l) { l.maxSequenceSize = 10000; }, "" },
        { "BatchFillNone", "{{ [1]|batch(20000)|first|length }}", [](auto& l) { l.maxSequenceSize = 10000; }, "" },
        // `a if b if c` chains like an operator (docs/tasks/0447)
        { "ChainedIfOver", "{{ 1 if 1 if 1 if 1 if 1 if 1 }}", [](auto& l) { l.maxExpressionOperators = 3; }, "RecursionLimitExceeded", true },
        { "ChainedIfAt", "{{ 1 if 1 if 1 if 1 if 1 }}", [](auto& l) { l.maxExpressionOperators = 3; }, "" },
        { "ChainedIfLong", "{{ 1" + Repeat(" if 1", 400) + " }}", [](auto& l) { l.maxExpressionOperators = 300; }, "RecursionLimitExceeded", true },
        // The template's top level is a block too
        { "BlocksOver", "{% if 1 %}{% if 1 %}{% if 1 %}{% endif %}{% endif %}{% endif %}", [](auto& l) { l.maxBlockNesting = 3; }, "RecursionLimitExceeded", true },
        { "BlocksAt", "{% if 1 %}{% if 1 %}{% endif %}{% endif %}", [](auto& l) { l.maxBlockNesting = 3; }, "" },
        // The memory budget counts what the render holds at once (docs/tasks/0459): what it keeps fails, what it
        // drops again does not, though the two allocate as much
        { "MemoryKeptLists", "{% set ns = namespace(l=[]) %}{% for i in range(100) %}{% set _ = ns.l.append(range(1000)|list) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryDroppedLists", "{% for i in range(100) %}{% set l = range(1000)|list %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        { "MemoryDictUpdate", "{% set d = {} %}{% for i in range(10000) %}{% set _ = d.update({i: i}) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // docs/tasks/0553: the note of an entry added after an erase is counted and given back with the entry
        { "MemoryDictReAdd", "{% set d = {'x': 0} %}{% for i in range(20000) %}{% set _ = d.pop('x') %}{% set _ = d.setdefault('x', i) %}{% endfor %}{{ d.x }}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "" },
        { "MemoryKeptString", "{% set ns = namespace(s='') %}{% for i in range(300) %}{% set ns.s = ns.s ~ ('x' * 1000) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "maxRenderMemory" },
        { "MemoryKeptStrings", "{% set l = [] %}{% for i in range(300) %}{% set _ = l.append('x' * 1000 ~ i) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "maxRenderMemory" },
        { "MemoryDroppedStrings", "{% for i in range(1000) %}{% set s = 'x' * 1000 ~ i %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "" },
        { "MemoryCopiedDict", "{% set d = {} %}{% for i in range(1000) %}{% set _ = d.update({'k' ~ i: i}) %}{% endfor %}{% set l = [] %}{% for i in range(20) %}{% set _ = l.append(d.copy()) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // Generated lists count the items they hold, and loop.changed() its state (verifier on 0459)
        { "MemoryDictKeysList", "{% set d = {} %}{% for j in range(100) %}{% set _ = d.update({j: j}) %}{% endfor %}{% set l = [] %}{% for i in range(1000) %}{% set _ = l.append(d|list) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryRepeatedList", "{% set r = range(1000)|list %}{% set l = [] %}{% for i in range(100) %}{% set _ = l.append(r * 1) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryLoopChanged", "{% set r = range(1000)|list %}{% set ns = namespace(l=[]) %}{% for i in range(100) %}{% for q in range(1) %}{% set _ = loop.changed(*r) %}{% endfor %}{% set _ = ns.l.append(range(1000)|list) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // A list past the budget fails before its buffer is allocated, and sort() gives back the buffer it replaces
        // (Codex on #849)
        { "MemoryHugeListUpFront", "{{ range(2**26)|list|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemorySetSubsetOfRange", "{% set s = {1: 0, 2: 0}.keys() - [] %}{{ s.issubset(range(20000)) }}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "maxRenderMemory" },
        { "MemorySetUnionOfRange", "{% set s = {1: 0}.keys() - [] %}{% set s = s.union(range(20000)) %}{{ s|length }}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "maxRenderMemory" },
        // The set's hash index counts against the budget as it grows and gives its entries back when the set is
        // emptied (docs/tasks/0561)
        { "MemorySetAddOver", "{% set s = {}.keys() - [] %}{% for i in range(20000) %}{% set _ = s.add(i) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 18; }, "maxRenderMemory" },
        { "MemorySetIndexGivenBackByClear", "{% set s = {}.keys() - [] %}{% for r in range(100) %}{% for i in range(300) %}{% set _ = s.add(i) %}{% endfor %}{% set _ = s.clear() %}{% endfor %}{{ s|length }}", [](auto& l) { l.maxRenderMemory = 1 << 19; }, "" },
        { "MemorySetIndexGivenBackByDiscard", "{% set s = {}.keys() - [] %}{% for r in range(100) %}{% for i in range(300) %}{% set _ = s.add(i) %}{% endfor %}{% for i in range(300) %}{% set _ = s.discard(i) %}{% endfor %}{% endfor %}{{ s|length }}", [](auto& l) { l.maxRenderMemory = 1 << 19; }, "" },
        // intersection_update's table of the kept items is charged: a full overlap keeps one as large as the set (Codex on #1031)
        { "MemorySetIntersectionUpdateKeptTable", "{% set s = {}.keys() - [] %}{% for i in range(3000) %}{% set _ = s.add(i) %}{% endfor %}{% set _ = s.intersection_update(s) %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 690000; }, "maxRenderMemory" },
        { "MemorySetOpsGiveTheirTableBack", "{% set s = {1: 0, 2: 0, 3: 0}.keys() - [] %}{% for i in range(500) %}{% set _ = s.issubset(range(100)) %}{% set _ = s.intersection(range(100)) %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        { "MemorySortAfterClear", "{% for i in range(100) %}{% set x = range(1000)|list %}{% set _ = x.clear() %}{% set _ = x.sort() %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        // Each map('map', ...) it nests keeps a copy of the arguments left: quadratic in them (docs/tasks/0637)
        { "MemoryNestedMapArguments", "{{ 'a'|map(*(['map'] * 2000 + ['upper']))|list|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // A keyword's name is copied at each level too
        { "MemoryNestedMapKeywordNames", "{% set d = {} %}{% for i in range(20) %}{% set _ = d.update({('k' * 2000) ~ i: i}) %}{% endfor %}{{ 'a'|map(*(['map'] * 50 + ['upper']), **d)|list|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryNestedMapArgumentsGivenBack", "{% for i in range(200) %}{% set n = 'a'|map(*(['map'] * 100 + ['upper']))|list|length %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        // The keys of a sort by several attributes are one table, counted while it sorts (docs/tasks/0733)
        { "MemorySortKeys", "{{ ([{'a': 1}] * 1000)|sort(attribute='a,' * 50)|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryPackKeys", "{{ (['x'] * 1000)|pack(10, by='a,' * 50)|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // The objects its missing attributes make stop it inside the step, and its attribute paths before they are made
        { "MemorySortMissingKeys", "{{ ([{}] * 1000)|sort(attribute='zz,' * 20)|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // Each value of a missing attribute holds its own copy of the name (found by fuzzing, docs/tasks/0752)
        { "MemorySortLongMissingName", "{{ ([{'a': 1}] * 1000)|sort(attribute='z' * 5000)|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryMapLongMissingName", "{{ ([{'a': 1}] * 1000)|map(attribute='z' * 5000)|list|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryLongMissingNameGivenBack", "{% set k = 'z' * 5000 %}{% for i in range(1000) %}{% set x = {}[k] %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        { "MemorySortPaths", "{{ []|sort(attribute='a,' * 50000)|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemorySortPathParts", "{{ []|sort(attribute='a.' * 50000)|length }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemorySortKeysGivenBack", "{% set l = [{'a': 1, 'b': 2}] * 1000 %}{% for i in range(50) %}{% set n = l|sort(attribute='a,b')|length %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        { "SortKeysPastSequenceSize", "{{ ([{'a': 1, 'b': 2}] * 1000)|sort(attribute='a,b')|length }}", [](auto& l) { l.maxSequenceSize = 1000; }, "" },
        { "MemorySortKeepsCount", "{% set ns = namespace(l=[]) %}{% for i in range(100) %}{% set x = range(1000)|list %}{% set _ = x.sort() %}{% set _ = ns.l.append(x) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // Every object counts, not only the slot that holds it (docs/tasks/0478): the lists below alone take at most
        // 16384 slots of 32 bytes, half the budget
        { "MemoryKeptLoops", "{% set l = [] %}{% for i in range(10000) %}{% for j in [i] %}{% set _ = l.append(loop) %}{% endfor %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryDroppedLoops", "{% for i in range(10000) %}{% for j in [i] %}{% set x = loop %}{% endfor %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        { "MemoryKeptMacros", "{% set l = [] %}{% for i in range(10000) %}{% macro m() %}{% endmacro %}{% set _ = l.append(m) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        // docs/tasks/0729: the unset names a block's kept macro reads are made once, not in each call's copy
        { "MemoryKeptBlockMacroUnsetNames", "{% set l = [] %}{% block b %}{{ n1 }}{{ n2 }}{{ n3 }}{{ n4 }}{{ n5 }}{{ n6 }}{{ n7 }}{{ n8 }}{% macro m() %}{{ n1 }}{{ n2 }}{{ n3 }}{{ n4 }}{{ n5 }}{{ n6 }}{{ n7 }}{{ n8 }}{% endmacro %}{% set _ = l.append(m) %}{% endblock %}{% for i in range(300) %}{{ self.b() }}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 700000; }, "" },
        { "MemoryKeptUndefined", "{% set l = [] %}{% for i in range(10000) %}{% set _ = l.append(missing) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryKeptBigInts", "{% set l = [] %}{% for i in range(5000) %}{% set _ = l.append(('1' * 300)|int) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "maxRenderMemory" },
        { "MemoryKeptInts", "{% set l = [] %}{% for i in range(10000) %}{% set _ = l.append(i) %}{% endfor %}{{ 1 }}", [](auto& l) { l.maxRenderMemory = 1 << 20; }, "" },
        // UINT64_MAX bytes is no limit
        { "MemoryMax", "{% set ns = namespace(l=[]) %}{% for i in range(100) %}{% set _ = ns.l.append(range(1000)|list) %}{% endfor %}", [](auto& l) { l.maxRenderMemory = UINT64_MAX; }, "" },
    };
}

class LimitsTest
    : public TemplateEnvFixture
    , public ::testing::WithParamInterface<LimitCase>
{
protected:
    void SetUp() override
    {
        TemplateEnvFixture::SetUp();
        AddFile("big", Repeat("y", 2000));
        AddFile("a", "{% macro y() %}{% endmacro %}a");
        AddFile("b", "{% macro y() %}{% endmacro %}b");
        AddFile("c", "c");
    }
};

// Load and Render of `source`; the error of the step that fails
std::optional<ErrorInfo> LoadAndRender(TemplateEnv& env, const std::string& source, bool& failedAtLoad)
{
    Template tpl(&env);
    auto loaded = tpl.Load(source);
    failedAtLoad = !loaded;
    if (!loaded)
    {
        return loaded.error();
    }
    auto rendered = tpl.RenderAsString({});
    if (!rendered)
    {
        return rendered.error();
    }
    return std::nullopt;
}
} // namespace

TEST_P(LimitsTest, Enforced)
{
    const auto& param = GetParam();
    Settings settings;
    param.set(settings.limits);
    m_env.SetSettings(settings);

    bool failedAtLoad = false;
    const auto error = LoadAndRender(m_env, param.source, failedAtLoad);
    if (param.field.empty())
    {
        if (error)
        {
            ADD_FAILURE() << ErrorToString(*error);
        }
        return;
    }
    if (!error)
    {
        FAIL() << "no error";
    }
    EXPECT_EQ(param.atLoad, failedAtLoad);
    if (param.field == "RecursionLimitExceeded")
    {
        EXPECT_EQ(ErrorCode::RecursionLimitExceeded, error->GetCode()) << ErrorToString(*error);
        return;
    }
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, error->GetCode()) << ErrorToString(*error);
    ASSERT_EQ(2U, error->GetExtraParams().size());
    EXPECT_EQ(param.field, ToString(error->GetExtraParams()[1]));
}

TEST_P(LimitsTest, DefaultsRender)
{
    const auto& param = GetParam();
    if (param.name == "StepsMacro" || param.name == "RenderDepthStackOnly" || param.name == "RepeatAboveCap" || param.name == "StepsMaxWithTime" || param.name == "CenterAboveCap"
        || param.name == "MemoryHugeListUpFront" || param.name == "MemoryNestedMapKeywordNames")
    {
        // 2^40 calls and 10^9 iterations would render, in time; 400 levels pass the default depth; the
        // above-cap rows fail on the internal cap without a limit; a list of 2^26 items takes 2 GiB; `upper` takes
        // none of the keywords the nested maps pass on
        return;
    }
    bool failedAtLoad = false;
    if (const auto error = LoadAndRender(m_env, param.source, failedAtLoad))
    {
        ADD_FAILURE() << ErrorToString(*error);
    }
}

INSTANTIATE_TEST_SUITE_P(Limits, LimitsTest, ::testing::ValuesIn(Cases()), [](const auto& p) { return p.param.name; });

using LimitsEnvTest = TemplateEnvFixture;

// Unlimited operators (maxExpressionOperators = 0): checking whether a long chain folds, or
// giving a constant to its first filter, must not overflow the stack while the template loads
// (docs/tasks/0216). The parser builds these chains without recursing; whether the evaluator
// then runs out of stack depends on the platform's stack and frames, so either outcome passes
TEST_F(LimitsEnvTest, LongChainsWithUnlimitedOperators)
{
    Settings settings;
    settings.limits.maxExpressionOperators = 0;
    m_env.SetSettings(settings);
#ifdef JINJA2CPP_TEST_SANITIZED
    // LLVM 18's ThreadSanitizer corrupts its trace on a history this long (docs/tasks/0093)
    constexpr unsigned chain = 20000;
#else
    constexpr unsigned chain = 200000;
#endif
    const std::string sources[] = {
        "{% autoescape 1" + Repeat(" + 1", chain) + " %}x{% endautoescape %}",
        "{% autoescape x %}{{ 1" + Repeat(" + 1", chain) + " }}{% endautoescape %}",
        "{% autoescape 'a'" + Repeat("[:]", chain) + " %}x{% endautoescape %}",
        "{% autoescape x %}{{ ['a']" + Repeat("[0][:]", chain / 2) + " }}{% endautoescape %}",
        "{{ 'a'" + Repeat("|upper", chain) + " }}",
        "{% autoescape x %}{{ 'a'" + Repeat("|upper", chain) + " }}{% endautoescape %}",
    };
    for (const auto& source : sources)
    {
        bool failedAtLoad = false;
        if (const auto error = LoadAndRender(m_env, source, failedAtLoad))
        {
            EXPECT_EQ(ErrorCode::RecursionLimitExceeded, error->GetCode()) << source.substr(0, 40) << ": " << ErrorToString(*error);
        }
    }
}

// The Load evaluates the folds Jinja2 makes when it compiles a subscript by a tuple of slices
// (docs/tasks/0471) under the template's limits: a limit fails the Load as itself, and a failed
// Load keeps the template loaded before
TEST_F(LimitsEnvTest, FoldsAtLoad)
{
    Settings settings;
    settings.limits = UntrustedLimits();
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{{ ()[:, :] ~ 'a' }}").has_value());
    EXPECT_EQ("a", tpl.RenderAsString({}).value());

    auto loaded = tpl.Load("{{ ()[:, :] ~ ('a' * 99999999) }}");
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, loaded.error().GetCode()) << ErrorToString(loaded.error());
    EXPECT_EQ("a", tpl.RenderAsString({}).value());

    // And one the truth of an `and`, `or` or conditional's test reaches, which decides whether it folds
    // (TryFoldTruth, docs/tasks/0570)
    for (const char* source : { "{{ ()[:, :] ~ (('a' * 99999999) and x) }}", "{{ ()[:, :] ~ (('a' * 99999999) or x) }}", "{{ ()[:, :] ~ (x if ('a' * 99999999) else 1) }}" })
    {
        loaded = tpl.Load(source);
        ASSERT_FALSE(loaded.has_value()) << source;
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, loaded.error().GetCode()) << source << ": " << ErrorToString(loaded.error());
    }

    // A fold that fails leaves the subscript unfolded: invalid Python, a Load error
    loaded = tpl.Load("{{ ()[0][:, :] }}");
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(ErrorCode::ExpectedSquareBracket, loaded.error().GetCode());
    EXPECT_EQ("a", tpl.RenderAsString({}).value());

    TemplateW wide(&m_env);
    ASSERT_TRUE(wide.Load(L"{{ [1][:, :] is undefined }}").has_value());
    EXPECT_FALSE(wide.Load(L"{{ ()[:, :] ~ ('a' * 99999999) }}").has_value());
    EXPECT_EQ(L"True", wide.RenderAsString({}).value());
}

// Under StrictUndefined every step of a filter chain around a tuple of slices is a fold
// candidate; a step's value is the filter on the step before it, so the Load runs each filter
// once, not N^2/2 times (docs/tasks/0527)
TEST_F(LimitsEnvTest, StrictFilterChainFoldsInLinearSteps)
{
    Settings settings;
    settings.undefinedPolicy = UndefinedPolicy::Strict;
    settings.limits.maxRenderSteps = 20000;
    m_env.SetSettings(settings);
    std::string source = "{% set q = [1][:, :]|default(-1)";
    for (int filter = 0; filter != 400; ++filter)
    {
        source += "|abs";
    }
    source += " %}[{{ q }}]";
    Template tpl(&m_env);
    auto loaded = tpl.Load(source);
    ASSERT_TRUE(loaded.has_value()) << ErrorToString(loaded.error());
    EXPECT_EQ("[1]", tpl.RenderAsString({}).value());

    TemplateW wide(&m_env);
    ASSERT_TRUE(wide.Load(std::wstring(source.begin(), source.end())).has_value());
    EXPECT_EQ(L"[1]", wide.RenderAsString({}).value());
}

TEST_F(LimitsEnvTest, StrictOperatorChainFoldsInLinearSteps)
{
    // docs/tasks/0536: each operator around a tuple-of-slices subscript is a fold candidate, its value and fold
    // taken from the operand's candidate, so a chain of N operators evaluates N of them at Load
    Settings settings;
    settings.undefinedPolicy = UndefinedPolicy::Strict;
    settings.limits.maxRenderSteps = 20000;
    m_env.SetSettings(settings);
    std::string orChain = "{% if [1][:, :] is undefined";
    std::string sumChain = "{% set q = ([1][:, :] is undefined)";
    std::string notChain = "{% if ";
    for (int op = 0; op != 400; ++op)
    {
        orChain += " or a" + std::to_string(op);
        sumChain += " + 1";
        notChain += "not ";
    }
    orChain += " %}y{% endif %}";
    sumChain += " %}{{ q }}";
    notChain += "([1][:, :] is defined) %}n{% endif %}";
    for (const auto& [source, expected] : std::vector<std::pair<std::string, std::string>>{ { orChain, "y" }, { sumChain, "401" }, { notChain, "" } })
    {
        Template tpl(&m_env);
        auto loaded = tpl.Load(source);
        ASSERT_TRUE(loaded.has_value()) << source.substr(0, 40) << ": " << ErrorToString(loaded.error());
        EXPECT_EQ(expected, tpl.RenderAsString({}).value());

        TemplateW wide(&m_env);
        ASSERT_TRUE(wide.Load(std::wstring(source.begin(), source.end())).has_value());
        EXPECT_EQ(std::wstring(expected.begin(), expected.end()), wide.RenderAsString({}).value());
    }
}

TEST_F(LimitsEnvTest, StrictSubscriptAndTestStepsFoldInLinearSteps)
{
    // docs/tasks/0546: a subscript, a test or a chain's first filter whose operand is a candidate is a step after
    // it, so N levels of `((x)|string)[0]` or `(x is true)` around a tuple-of-slices subscript evaluate O(N) nodes
    Settings settings;
    settings.undefinedPolicy = UndefinedPolicy::Strict;
    settings.limits.maxExpressionDepth = 1000;
    settings.limits.maxRenderSteps = 5000;
    m_env.SetSettings(settings);
    std::string subscripts = "([1][:, :] is undefined)";
    std::string tests = subscripts;
    for (int level = 0; level != 150; ++level)
    {
        subscripts.insert(0, "((").append(")|string)[0]");
        tests.insert(0, "(").append(" is true)");
    }
    for (const auto& [source, expected] : std::vector<std::pair<std::string, std::string>>{ { "{% set q = " + subscripts + " %}{{ q }}", "T" }, { "{% set q = " + tests + " %}{{ q }}", "True" } })
    {
        Template tpl(&m_env);
        auto loaded = tpl.Load(source);
        ASSERT_TRUE(loaded.has_value()) << source.substr(0, 40) << ": " << ErrorToString(loaded.error());
        EXPECT_EQ(expected, tpl.RenderAsString({}).value());

        TemplateW wide(&m_env);
        ASSERT_TRUE(wide.Load(std::wstring(source.begin(), source.end())).has_value());
        EXPECT_EQ(std::wstring(expected.begin(), expected.end()), wide.RenderAsString({}).value());
    }
}

TEST_F(LimitsEnvTest, StrictFoldStepsDropTheValuesTheyPassed)
{
    // docs/tasks/0546: a step's value is dropped once the step after it has read it, so a chain of large values
    // holds about two of them at Load, not one per step
    Settings settings;
    settings.undefinedPolicy = UndefinedPolicy::Strict;
    settings.limits.maxRenderMemory = std::uint64_t{ 4 } << 20;
    m_env.SetSettings(settings);
    std::string source = "{% set q = [1][:, :]|default('x')";
    for (int step = 0; step != 100; ++step)
    {
        source += "|center(" + std::to_string(200000 + step) + ")";
    }
    source += " %}{{ q|length }}";
    Template tpl(&m_env);
    auto loaded = tpl.Load(source);
    ASSERT_TRUE(loaded.has_value()) << ErrorToString(loaded.error());
    EXPECT_EQ("200099", tpl.RenderAsString({}).value());

    TemplateW wide(&m_env);
    ASSERT_TRUE(wide.Load(std::wstring(source.begin(), source.end())).has_value());
    EXPECT_EQ(L"200099", wide.RenderAsString({}).value());
}

TEST_F(LimitsEnvTest, ReprOfSharedItems)
{
    Settings settings;
    settings.limits.maxSequenceSize = 1000;
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    // Each list fits the cap; the repr repeats the shared items 100 * 100 times
    auto loaded = tpl.Load("{{ ()[:, [['x' * 100] * 100] * 100] is undefined }}");
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, loaded.error().GetCode()) << ErrorToString(loaded.error());

    ASSERT_TRUE(tpl.Load("{{ [['x' * 100] * 100] * 100 }}").has_value());
    auto rendered = tpl.RenderAsString({});
    ASSERT_FALSE(rendered.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, rendered.error().GetCode()) << ErrorToString(rendered.error());

    // Output written before the container does not count toward its repr
    ASSERT_TRUE(tpl.Load("{{ 'y' * 999 }}{{ ['ab', 'cd'] }}").has_value());
    EXPECT_EQ(std::string(999, 'y') + "['ab', 'cd']", tpl.RenderAsString({}).value());

    // The name of the undefined item is held to the cap too, not only each part of it
    loaded = tpl.Load("{{ ()[('a' * 600), ('b' * 600), :] ~ 'x' }}");
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, loaded.error().GetCode()) << ErrorToString(loaded.error());

    TemplateW wide(&m_env);
    EXPECT_FALSE(wide.Load(L"{{ ()[:, [['x' * 100] * 100] * 100] is undefined }}").has_value());
}

// Checking a folded value's repr visits each item of repeated lists: under limits, each visit
// is a render step
TEST_F(LimitsEnvTest, FoldOfSharedItemsCountsSteps)
{
    Settings settings;
    settings.limits.maxSequenceSize = 1000;
    settings.limits.maxRenderSteps = 100000;
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    auto loaded = tpl.Load("{% set q = [[[[()[:, :] is undefined] * 1000] * 1000] * 1000] * 1000 %}");
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, loaded.error().GetCode()) << ErrorToString(loaded.error());
}

// A tag that fails to parse leaves its fold candidates behind; the next tag's check must not
// count them (their subscript indices are another parser's)
TEST_F(LimitsEnvTest, FoldCandidatesOfAFailedTag)
{
    std::string source = "{{ (";
    for (int item = 0; item != 2000; ++item)
    {
        source += "()[:, :]|string, ";
    }
    source += "+ }}{{ ()[:, :] ~ 'a' }}";
    Template tpl(&m_env);
    EXPECT_FALSE(tpl.Load(source).has_value());
    ASSERT_TRUE(tpl.Load("{{ ()[:, :] ~ 'a' }}").has_value());
    EXPECT_EQ("a", tpl.RenderAsString({}).value());
}

TEST_F(LimitsEnvTest, ErrorMessage)
{
    Settings settings;
    settings.limits.maxRange = 10;
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{{ range(11)|list }}").has_value());
    auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ("noname.j2tpl:1:1: error: Resource limit exceeded: range() of 11 items is longer than 10\n{{ range(11)|list }}\n^-------", ErrorToString(result.error()));

    TemplateW wide(&m_env);
    ASSERT_TRUE(wide.Load(L"{{ range(11)|list }}").has_value());
    auto wideResult = wide.RenderAsString({});
    ASSERT_FALSE(wideResult.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wideResult.error().GetCode());
}

TEST_F(LimitsEnvTest, LoaderSourcedTemplateSize)
{
    Settings settings;
    settings.limits.maxTemplateSize = 1000;
    m_env.SetSettings(settings);
    AddFile("big", std::string(2000, 'y'));
    auto result = m_env.LoadTemplate("big");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    EXPECT_EQ("maxTemplateSize", ToString(result.error().GetExtraParams()[1]));
}

// A stream that never ends: Load must stop reading it at the limit
class EndlessSource : public std::streambuf
{
public:
    EndlessSource() { setg(m_chunk.data(), m_chunk.data(), m_chunk.data() + m_chunk.size()); }

protected:
    int_type underflow() override
    {
        setg(m_chunk.data(), m_chunk.data(), m_chunk.data() + m_chunk.size());
        return traits_type::to_int_type(m_chunk[0]);
    }

private:
    std::string m_chunk = std::string(4096, 'x');
};

TEST_F(LimitsEnvTest, EndlessStreamStopsAtTemplateSize)
{
    Settings settings;
    settings.limits.maxTemplateSize = 1000;
    m_env.SetSettings(settings);
    EndlessSource source;
    std::istream stream(&source);
    Template tpl(&m_env);
    auto result = tpl.Load(stream, "endless");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    EXPECT_EQ("maxTemplateSize", ToString(result.error().GetExtraParams()[1]));
}

TEST_F(LimitsEnvTest, FromStringTemplateSize)
{
    Settings settings;
    settings.limits.maxTemplateSize = 1000;
    m_env.SetSettings(settings);
    auto narrow = m_env.FromString(std::string(2000, 'x'));
    ASSERT_FALSE(narrow.has_value());
    EXPECT_EQ("maxTemplateSize", ToString(narrow.error().GetExtraParams()[1]));
    auto wide = m_env.FromString(std::wstring(2000, L'x'));
    ASSERT_FALSE(wide.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wide.error().GetCode());
}

TEST_F(LimitsEnvTest, UndeclaredVariablesUseTheTemplatesLimits)
{
    // Deeper than the default maxExpressionDepth (70), allowed by the template's settings
    Settings settings;
    settings.limits.maxExpressionDepth = 200;
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{{ " + std::string(100, '(') + "x" + std::string(100, ')') + " }}").has_value());
    auto names = tpl.FindUndeclaredVariables();
    ASSERT_TRUE(names.has_value()) << ErrorToString(names.error());
    EXPECT_EQ(std::vector<std::string>{ "x" }, *names);
}

TEST_F(LimitsEnvTest, OutputCountsThisRenderOnly)
{
    Settings settings;
    settings.limits.maxOutputSize = 1000;
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{% for i in range(1000) %}x{% endfor %}").has_value());
    // Each render writes 1000 characters; the stream holds the earlier ones too
    std::ostringstream os;
    for (int i = 0; i < 3; ++i)
    {
        ASSERT_TRUE(tpl.Render(os, {}).has_value());
    }
    EXPECT_EQ(3000U, os.str().size());
}

TEST_F(LimitsEnvTest, RenderTime)
{
    Settings settings;
    settings.limits.maxRenderTime = std::chrono::milliseconds(200);
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{% for i in range(10**9) %}{% endfor %}").has_value());
    const auto start = std::chrono::steady_clock::now();
    auto result = tpl.RenderAsString({});
    const auto elapsed = std::chrono::steady_clock::now() - start;
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    EXPECT_EQ("maxRenderTime", ToString(result.error().GetExtraParams()[1]));
    EXPECT_GE(elapsed, std::chrono::milliseconds(200));
#if defined(NDEBUG) && !defined(JINJA2CPP_TEST_SANITIZED)
    // Loose: a loaded CI runner may stall the render between two polls
    EXPECT_LT(elapsed, std::chrono::milliseconds(1000));
#endif
}

TEST_F(LimitsEnvTest, RenderTimeHeavySteps)
{
    // Few steps, each a long filter: the clock is polled in the filter and when the render ends
    Settings settings;
    settings.limits.maxRenderTime = std::chrono::milliseconds(1);
    m_env.SetSettings(settings);
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{{ ('x' * 300000)|replace('x', 'yy')|length }}").has_value());
    auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ("maxRenderTime", ToString(result.error().GetExtraParams()[1]));
}

// One long step stops at the deadline inside the step (docs/tasks/0282): each of these is a handful of steps. Those over
// many items would run for minutes, or hours; the ones over one string, linear since docs/tasks/0731, for at
// least ten times the deadline in an optimized build, as a CI machine can be five times faster than another
struct LongStepCase
{
    std::string name;
    std::string source;
};

std::vector<LongStepCase> LongStepCases()
{
    // `needle` matches at most positions of `hay` up to its last character, as the items of `same` do with those of
    // `other`
    const std::string search = "{% set hay = 'a' * 30000000 %}{% set needle = 'a' * 15000000 ~ 'b' %}";
    const std::string items = "{% set a = 'a' * 4000000 ~ 'b' %}{% set same = [a] * 100000 %}"
                              "{% set other = ['a' * 4000000 ~ 'c'] * 100000 %}";
    return {
        { "ReplaceFilter", search + "{% for _ in range(10) %}{{ hay|replace(needle, 'c')|length }}{% endfor %}" },
        { "ReplaceMethod", search + "{% for _ in range(10) %}{{ hay.replace(needle, 'c')|length }}{% endfor %}" },
        { "FindMethod", search + "{{ hay.find(needle) }}" },
        { "RfindMethod", search + "{{ hay.rfind(needle) }}" },
        { "CountMethod", search + "{{ hay.count(needle) }}" },
        { "SplitMethod", search + "{% for _ in range(10) %}{{ hay.split(needle)|length }}{% endfor %}" },
        { "PartitionMethod", search + "{% for _ in range(10) %}{{ hay.partition(needle)|length }}{% endfor %}" },
        { "InString", search + "{% for _ in range(10) %}{{ needle in hay }}{% endfor %}" },
        { "StripSet", "{{ ('ab' * 20000000).strip('c' * 1000000 ~ 'ab') }}" },
        { "UrlizeBrackets", "{{ ('(' * 16000000)|urlize }}" },
        { "UrlizeTail", "{{ ('www.a.com' ~ ')' * 16000000)|urlize }}" },
        { "Striptags", "{{ ('<b>x' * 10000000)|striptags }}" },
        { "ListEquality", items + "{{ same == [a ~ ''] * 100000 }}" },
        { "InList", items + "{{ a in other }}" },
        { "ListIndex", items + "{{ same.index(other[0]) }}" },
        { "ListCount", items + "{{ same.count(other[0]) }}" },
        { "Unique", items + "{{ (same + other)|unique|list }}" },
        { "Sort", items + "{{ (same + other)|sort }}" },
        { "Max", items + "{{ (same + other)|max }}" },
        { "Groupby", items + "{{ (same + other)|map('batch', 1)|groupby('0')|list }}" },
        { "MapUpper", items + "{{ same|map('upper')|list }}" },
        { "MapEscape", items + "{{ same|map('e')|list }}" },
        { "MapReplace", items + "{{ same|map('replace', 'x', 'y')|list }}" },
        { "MapWordcount", items + "{{ same|map('wordcount')|list }}" },
        { "MapInt", items + "{{ same|map('int')|list }}" },
        { "MapFirst", items + "{{ same|map('last')|list }}" },
        { "SelectTest", items + "{{ same|select('startsWith', a)|list }}" },
        { "BatchFill", "{{ [1]|batch(60000000, 0)|first|length }}" },
        { "SortByManyKeys", "{% set keys = 'a,' * 30000000 ~ 'a' %}{{ [{ 'a': 1 }]|sort(attribute=keys)|length }}" },
        { "AttributePath", "{% set path = 'a.' * 30000000 ~ 'a' %}{{ [{ 'a': 1 }]|map(attribute=path)|list }}" },
        { "FormatFields", "{{ ('{0!r}' * 10000000).format(0.1) }}" },
        { "SumOfLists", "{{ ([[1]] * 100000)|sum(start=[0] * 1000000)|length }}" },
        { "DictOfLongKeys", items + "{{ dict([(a, 1)] * 100000) }}" },
        { "DictLookups", items + "{{ [{ a: 1 }]|map(attribute=a)|list }}{{ ([{ a: 1 }] * 100000)|map(attribute=a)|list }}" },
    };
}

class LongStepTest : public testing::TestWithParam<LongStepCase>
{
};

template<typename Tpl, typename CharT>
void ExpectStoppedInTheStep(const std::basic_string<CharT>& source)
{
    Settings settings;
    settings.limits.maxRenderTime = std::chrono::milliseconds(20);
    TemplateEnv env;
    env.SetSettings(settings);
    Tpl tpl(&env);
    ASSERT_TRUE(tpl.Load(source).has_value());
    const auto start = std::chrono::steady_clock::now();
    auto result = tpl.RenderAsString({});
    const auto elapsed = std::chrono::steady_clock::now() - start;
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    EXPECT_EQ("maxRenderTime", ToString(result.error().GetExtraParams()[1]));
    // Loose, for a loaded machine and a build without optimization
    EXPECT_LT(elapsed, std::chrono::seconds(20));
}

TEST_P(LongStepTest, StopsInsideTheStep)
{
    ExpectStoppedInTheStep<Template>(GetParam().source);
}

TEST_P(LongStepTest, StopsInsideTheStepWide)
{
    // The sources are ASCII
    const auto& source = GetParam().source;
    ExpectStoppedInTheStep<TemplateW>(std::wstring(source.begin(), source.end()));
}

INSTANTIATE_TEST_SUITE_P(Limits, LongStepTest, ::testing::ValuesIn(LongStepCases()), [](const auto& p) { return p.param.name; });

TEST_F(LimitsEnvTest, ADeadlineChangesNoResult)
{
    // Searches (src/text_search.h) and the other steps that count their work: matches early and late, overlapping ones,
    // near misses and none
    const std::string source = "{% for n in [0, 1, 7, 1022, 1023, 1024, 1025, 2047, 2048, 3000] %}"
                               "{% set needle = 'ab' * 511 ~ 'cd' %}"
                               "{% set hay = 'ab' * n ~ needle ~ 'ab' * 700 ~ 'c' ~ needle ~ needle ~ 'x' %}"
                               "{{ [hay.find(needle), hay.rfind(needle), hay.find(needle, 5), hay.count(needle), hay.count('ba'),"
                               " hay.count('zz'), hay.find('zz'), hay.rfind('zz'), hay.rfind('b'), hay.count(''), hay.find(''),"
                               " needle in hay, needle ~ 'y' in hay, hay.replace(needle, '-')|length,"
                               " (hay|replace(needle, '-'))|length, hay|replace(needle, '-', 2)|length, hay.replace('', '.')|length,"
                               " hay.split(needle)|map('length')|list, hay.rsplit(needle, 1)|map('length')|list,"
                               " hay.partition(needle)|map('length')|list, hay.rpartition(needle)|map('length')|list,"
                               " hay.strip('abx')|length, hay is startsWith 'ab', [hay, needle]|sort|map('length')|list] }}\n"
                               "{% endfor %}"
                               "{{ ('a' * 3000000).rfind('a' * 1100000) }} {{ ('b' ~ 'a' * 1500000).find('a' * 1100000) }} "
                               "{{ ('a' * 1100000).find('a' * 1100001) }} {{ ('ab' * 600000 ~ 'c').count('ab' * 300000) }}";
    const auto render = [&source](std::chrono::milliseconds limit) {
        Settings settings;
        settings.limits.maxRenderTime = limit;
        TemplateEnv env;
        env.SetSettings(settings);
        Template tpl(&env);
        EXPECT_TRUE(tpl.Load(source).has_value());
        const auto result = tpl.RenderAsString({});
        EXPECT_TRUE(result.has_value());
        return result.value_or(std::string());
    };
    const auto expected = render(std::chrono::milliseconds(0));
    EXPECT_NE(std::string::npos, expected.find("1900000 1 -1 2"));
    EXPECT_EQ(expected, render(std::chrono::hours(1)));
}

TEST_F(LimitsEnvTest, HostCallableIsNotInterrupted)
{
    Settings settings;
    settings.limits.maxRenderTime = std::chrono::milliseconds(50);
    m_env.SetSettings(settings);
    int returned = 0;
    ValuesMap params{ { "sleep", MakeCallable([&returned] {
                            std::this_thread::sleep_for(std::chrono::milliseconds(150));
                            ++returned;
                            return Value(std::string("slept"));
                        }) } };
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{{ sleep() }}{{ sleep() }}").has_value());
    auto result = tpl.RenderAsString(params);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ("maxRenderTime", ToString(result.error().GetExtraParams()[1]));
    // The first call ran to its end and the second never started
    EXPECT_EQ(1, returned);
}

TEST_F(LimitsEnvTest, NestedRenderKeepsItsOwnLimits)
{
    // A render with a small step budget calls a host callable that renders a template of an
    // environment without limits, and the other way round
    TemplateEnv freeEnv;
    Template inner(&freeEnv);
    ASSERT_TRUE(inner.Load("{% for i in range(1000) %}{% endfor %}inner").has_value());
    Settings limited;
    limited.limits.maxRenderSteps = 20;
    TemplateEnv limitedEnv;
    limitedEnv.SetSettings(limited);
    Template limitedInner(&limitedEnv);
    ASSERT_TRUE(limitedInner.Load("{% for i in range(1000) %}{% endfor %}").has_value());

    ValuesMap params{ { "inner", MakeCallable([&inner] { return Value(inner.RenderAsString({}).value()); }) },
                      { "limitedInner", MakeCallable([&limitedInner] {
                            auto result = limitedInner.RenderAsString({});
                            return Value(std::string(!result && result.error().GetCode() == ErrorCode::ResourceLimitExceeded ? "stopped" : "ran"));
                        }) } };

    Template outer(&limitedEnv);
    ASSERT_TRUE(outer.Load("{{ inner() }}{% for i in range(5) %}{% endfor %}").has_value());
    EXPECT_EQ("inner", outer.RenderAsString(params).value());

    Template free(&freeEnv);
    ASSERT_TRUE(free.Load("{{ limitedInner() }}{% for i in range(1000) %}{% endfor %}").has_value());
    EXPECT_EQ("stopped", free.RenderAsString(params).value());
}

TEST_F(LimitsEnvTest, UnpackedKeywordsAreHeldToTheSequenceCap)
{
    // f(**d) builds a dict of keyword arguments from a host mapping (docs/tasks/0220)
    ValuesMap big;
    for (int idx = 0; idx < 2000; ++idx)
    {
        big["k" + std::to_string(idx)] = idx;
    }
    Settings limited;
    limited.limits.maxSequenceSize = 1000;
    TemplateEnv env;
    env.SetSettings(limited);
    Template tpl(&env);
    ASSERT_TRUE(tpl.Load("{% macro m() %}{{ kwargs|length }}{% endmacro %}{{ m(**big) }}").has_value());
    auto result = tpl.RenderAsString({ { "big", big } });
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    big.erase("k0");
    for (int idx = 1000; idx < 2000; ++idx)
    {
        big.erase("k" + std::to_string(idx));
    }
    EXPECT_EQ("999", tpl.RenderAsString({ { "big", big } }).value());
}

TEST_F(LimitsEnvTest, UnpackedMappingKeysAreHeldToTheSequenceCap)
{
    // f(*d) passes a host mapping's keys, checked against the cap before they are copied
    ValuesMap big;
    for (int idx = 0; idx < 2000; ++idx)
    {
        big["k" + std::to_string(idx)] = idx;
    }
    Settings limited;
    limited.limits.maxSequenceSize = 1000;
    TemplateEnv env;
    env.SetSettings(limited);
    Template tpl(&env);
    ASSERT_TRUE(tpl.Load("{% macro m() %}{{ varargs|length }}{% endmacro %}{{ m(1, *big) }}").has_value());
    auto result = tpl.RenderAsString({ { "big", big } });
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    for (int idx = 999; idx < 2000; ++idx)
    {
        big.erase("k" + std::to_string(idx));
    }
    EXPECT_EQ("1000", tpl.RenderAsString({ { "big", big } }).value());
}

// A sort takes a key per item and attribute, and the template chooses how many of both (docs/tasks/0733): past the
// built-in cap it fails before the keys are allocated, which ended in std::bad_alloc out of the render
TEST_F(LimitsEnvTest, SortKeysAreHeldToTheBuiltInCap)
{
    for (const bool untrusted : { false, true })
    {
        TemplateEnv env;
        if (untrusted)
        {
            env.SetSettings(UntrustedSettings());
        }
        Template narrow(&env);
        ASSERT_TRUE(narrow.Load("{{ ([{'a': 1}] * 100000)|sort(attribute='a,' * 100000)|length }}").has_value());
        const auto result = narrow.RenderAsString({});
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
        TemplateW wide(&env);
        ASSERT_TRUE(wide.Load(L"{{ ([{'a': 1}] * 100000)|sort(attribute='a,' * 100000)|length }}").has_value());
        const auto wideResult = wide.RenderAsString({});
        ASSERT_FALSE(wideResult.has_value());
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wideResult.error().GetCode());
        Template pack(&env);
        ASSERT_TRUE(pack.Load("{{ (['x'] * 100000)|pack(10, by='a,' * 100000)|length }}").has_value());
        const auto packResult = pack.RenderAsString({});
        ASSERT_FALSE(packResult.has_value());
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, packResult.error().GetCode());
    }
}

TEST_F(LimitsEnvTest, FailedRenderLeavesNoLimits)
{
    // A render that fails on its limits leaves none behind for the next one on the thread
    TemplateEnv limitedEnv;
    Settings limited;
    limited.limits.maxRenderSteps = 50;
    limited.limits.maxSequenceSize = 10;
    limited.limits.maxRenderDepth = 3;
    limited.limits.maxRenderMemory = 1000;
    limitedEnv.SetSettings(limited);
    Template failing(&limitedEnv);
    ASSERT_TRUE(failing.Load("{% for i in range(1000) %}{% endfor %}").has_value());
    EXPECT_FALSE(failing.RenderAsString({}).has_value());

    EXPECT_EQ("2000", Render("{% for i in range(2000) %}{% endfor %}{{ ('x' * 2000)|length }}"));
    EXPECT_EQ("", Render("{% macro f(n) %}{% if n %}{{ f(n - 1) }}{% endif %}{% endmacro %}{{ f(20) }}"));
    EXPECT_EQ("100", Render("{% set l = [] %}{% for i in range(100) %}{% set _ = l.append(range(100)|list) %}{% endfor %}{{ l|length }}"));
}

// The memory budget (docs/tasks/0459) counts what the template builds, in either character type, not the host's data
// it reads; each render starts with the whole budget
TEST_F(LimitsEnvTest, MemoryBudget)
{
    Settings settings;
    settings.limits.maxRenderMemory = 1 << 20;
    m_env.SetSettings(settings);
    const std::string big(std::size_t{ 4 } << 20, 'x');
    const ValuesList items(100000, Value(std::string(100, 'y')));
    Template host(&m_env);
    ASSERT_TRUE(host.Load("{{ big|length }} {{ items|length }} {% for item in items %}{% endfor %}{{ big[:10] }}").has_value());
    EXPECT_EQ("4194304 100000 xxxxxxxxxx", host.RenderAsString({ { "big", big }, { "items", items } }).value());

    const char* kept = "{% set ns = namespace(s='') %}{% for i in range(2000) %}{% set ns.s = ns.s ~ ('x' * 1000) %}{% endfor %}";
    TemplateW wide(&m_env);
    ASSERT_TRUE(wide.Load(L"{% set ns = namespace(s='') %}{% for i in range(2000) %}{% set ns.s = ns.s ~ ('x' * 1000) %}{% endfor %}").has_value());
    auto wideResult = wide.RenderAsString({});
    ASSERT_FALSE(wideResult.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wideResult.error().GetCode());
    Template narrow(&m_env);
    ASSERT_TRUE(narrow.Load(kept).has_value());
    for (int run = 0; run != 3; ++run)
    {
        auto result = narrow.RenderAsString({});
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ("maxRenderMemory", ToString(result.error().GetExtraParams()[1]));
    }
    // Under the budget the same template renders, again and again
    ASSERT_TRUE(narrow.Load("{% set ns = namespace(s='') %}{% for i in range(500) %}{% set ns.s = ns.s ~ ('x' * 1000) %}{% endfor %}{{ ns.s|length }}").has_value());
    for (int run = 0; run != 3; ++run)
    {
        EXPECT_EQ("500000", narrow.RenderAsString({}).value());
    }
}

// A string the render makes inside itself (a macro or call result, a capture, a filter block) counts as it grows,
// not only once it becomes a value (docs/tasks/0647): each body below ends in an error after its loop, which it
// reaches only if the whole string was built first
TEST_F(LimitsEnvTest, InnerStringsCountAsTheyGrow)
{
    // A long string (WriteLong), short ones through the buffer, and a list's repr (RenderValue)
    const std::string loops[] = {
        "{% for i in range(3000) %}{{ 'x' * 1000 }}{% endfor %}{{ fail() }}",
        "{% for i in range(300000) %}xxxxxxxxxx{% endfor %}{{ fail() }}",
        "{% for i in range(3000) %}{{ ['x' * 1000] }}{% endfor %}{{ fail() }}",
    };
    std::vector<std::string> bodies;
    for (const auto& loop : loops)
    {
        bodies.push_back("{% macro m() %}" + loop + "{% endmacro %}{{ m()|length }}");
        bodies.push_back("{% set c %}" + loop + "{% endset %}{{ c|length }}");
        bodies.push_back("{% filter upper %}" + loop + "{% endfilter %}");
        bodies.push_back("{% macro w() %}{{ caller()|length }}{% endmacro %}{% call w() %}" + loop + "{% endcall %}");
    }
    const auto expectLimit = [this](const std::string& source, const char* limit) {
        Template narrow(&m_env);
        ASSERT_TRUE(narrow.Load(source).has_value()) << source;
        auto result = narrow.RenderAsString({});
        ASSERT_FALSE(result.has_value()) << source;
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode()) << source;
        EXPECT_EQ(limit, ToString(result.error().GetExtraParams()[1])) << source;
        TemplateW wide(&m_env);
        ASSERT_TRUE(wide.Load(std::wstring(source.begin(), source.end())).has_value()) << source;
        auto wideResult = wide.RenderAsString({});
        ASSERT_FALSE(wideResult.has_value()) << source;
        EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wideResult.error().GetCode()) << source;
    };
    Settings settings;
    settings.limits.maxSequenceSize = 1 << 16;
    m_env.SetSettings(settings);
    for (const auto& source : bodies)
    {
        expectLimit(source, "maxSequenceSize");
    }
    settings.limits.maxSequenceSize = 0;
    settings.limits.maxRenderMemory = 1 << 20;
    m_env.SetSettings(settings);
    for (const auto& source : bodies)
    {
        expectLimit(source, "maxRenderMemory");
    }
    // Under the limits the strings are made, again and again: what a stream charged is given back
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{% macro m() %}{% for i in range(500) %}{{ 'x' * 1000 }}{% endfor %}{% endmacro %}{% for n in range(20) %}{{ m()|length }},{% endfor %}").has_value());
    const auto rendered = tpl.RenderAsString({});
    ASSERT_TRUE(rendered.has_value()) << rendered.error().ToString();
    EXPECT_EQ(140U, rendered.value().size());
}

// What outlives a render is not counted against the render that makes it (docs/tasks/0478): the thread's snapshot of
// the globals and a loaded template are made by the first render and kept for those after it. On a fresh thread, so
// that this thread's snapshot of another environment does not decide it
TEST(LimitsCachesTest, FirstRenderPaysForNoCache)
{
    std::thread([] {
        TemplateEnv env;
        Settings settings;
        settings.limits.maxRenderMemory = 64 << 10;
        env.SetSettings(settings);
        for (int n = 0; n != 5000; ++n)
        {
            env.AddGlobal("g" + std::to_string(n), ValuesList{ 1, 2 });
        }
        auto fs = std::make_shared<MemoryFileSystem>();
        std::string included;
        for (int n = 0; n != 3000; ++n)
        {
            included += "{% if false %}{{ 'x' ~ " + std::to_string(n) + " }}{% endif %}";
        }
        fs->AddFile("inc", included + "x1");
        env.AddFilesystemHandler("", fs);
        Template tpl(&env);
        ASSERT_TRUE(tpl.Load("{% include 'inc' %}|{{ g4999|length }}").has_value());
        for (int run = 0; run != 2; ++run)
        {
            auto result = tpl.RenderAsString({});
            EXPECT_EQ("x1|2", result ? *result : ErrorToString(result.error())) << run;
        }
    }).join();
}

// A template loaded again on every use and dropped as unchanged (TemplateLookup::EveryUse without a cache, 0313) was
// made uncounted, so freeing it gives the budget nothing: the loop below once kept about 100 MB under 1 MiB
TEST(LimitsCachesTest, DroppedReloadGivesNoBudget)
{
    TemplateEnv env;
    Settings settings;
    settings.limits.maxRenderMemory = 1 << 20;
    settings.cacheSize = 0;
    settings.templateLookup = TemplateLookup::EveryUse;
    env.SetSettings(settings);
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("inc", "{% set s = '" + std::string(60000, 'x') + "' %}");
    env.AddFilesystemHandler("", fs);
    Template tpl(&env);
    ASSERT_TRUE(tpl.Load("{% set ns = namespace(l=[]) %}{% for i in range(2000) %}{% include 'inc' %}{% set _ = ns.l.append(i ~ ('y' * 50000)) %}{% endfor %}{{ ns.l|length }}").has_value());
    auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ("maxRenderMemory", ToString(result.error().GetExtraParams()[1]));
}

#ifndef JINJA2CPP_LINK_AS_SHARED
// Freeing an object the render was not charged for gives the budget nothing (docs/tasks/0483): a string, list or dict
// made before the render (the host's data, a cache's), by a render without a budget or under UncountedMemoryScope.
// The loop frees such objects again and again while the budget keeps its own; each free once raised memoryLeft
TEST(LimitsCachesTest, FreeingUncountedObjectsGivesNoBudget)
{
    using detail::t_renderLimits;
    const auto makeObjects = [] {
        std::vector<InternalValue> objects;
        for (int n = 0; n != 50; ++n)
        {
            objects.emplace_back(std::string(1000, 'u'));
            objects.emplace_back(ListAdapter::CreateAdapter(InternalValueList(100, InternalValue(int64_t{ n }))));
            TemplateDict dict;
            dict.SetString("key" + std::to_string(n), InternalValue(int64_t{ n }));
            objects.emplace_back(CreateMapAdapter(std::move(dict)));
        }
        return objects;
    };
    // Without a budget, and under a scope that stops counting
    auto bare = makeObjects();
    Settings::Limits limits;
    limits.maxRenderMemory = 1 << 20;
    RenderLimitsScope scope(&limits, nullptr);
    auto scoped = [&] {
        const UncountedMemoryScope uncounted;
        return makeObjects();
    }();
    // The budget's own objects are counted, and giving them back is the one thing that raises memoryLeft
    auto counted = makeObjects();
    const std::uint64_t held = t_renderLimits.memoryLeft;
    ASSERT_LT(held, t_renderLimits.memoryBudget);
    bare.clear();
    scoped.clear();
    // The list and dict adapters are generic objects, credited by their own size (about 150 bytes each, 100 here);
    // the contents (3 KB a list) never are
    EXPECT_LE(t_renderLimits.memoryLeft, held + std::uint64_t{ 25600 });
    counted.clear();
    EXPECT_EQ(t_renderLimits.memoryBudget, t_renderLimits.memoryLeft);

    // A list that was made without a budget and that the render grows keeps the growth counted
    InternalValue grown = [&] {
        const UncountedMemoryScope uncounted;
        return InternalValue(ListAdapter::CreateAdapter(InternalValueList{}));
    }();
    ReserveCounted(*AsList(grown).value().GetMutableItems(), 1000);
    const std::uint64_t afterGrowth = t_renderLimits.memoryLeft;
    EXPECT_LT(afterGrowth, t_renderLimits.memoryBudget);
    grown = InternalValue();
    // The adapter's own size comes back, the 32 KB the render added does not
    EXPECT_LE(t_renderLimits.memoryLeft, afterGrowth + 256);
}

// What outlives the render that makes it (a loaded template, the snapshot of the globals) is made whole: the render's
// deadline does not stop the work of an UncountedMemoryScope (docs/tasks/0282)
TEST(LimitsCachesTest, DeadlineLeavesSharedCachesWhole)
{
    Settings::Limits limits;
    limits.maxRenderTime = std::chrono::milliseconds(1);
    RenderLimitsScope scope(&limits, nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    const std::uint64_t much = 1000000;
    {
        const UncountedMemoryScope uncounted;
        EXPECT_NO_THROW(CountWork(much));
        EXPECT_NO_THROW(WorkMeter().Count(much));
    }
    EXPECT_THROW(CountWork(much), ResourceLimitError);
    EXPECT_THROW(WorkMeter().Count(much), ResourceLimitError);
}

// A nested render's cache of huge host BigInts ends under its own limits (docs/tasks/0646) and credits only its own
// budget: the render that called the host callable keeps the memory it had left (docs/tasks/0566). Bytes the cache's objects took from the
// nested budget must not come back to the outer one
TEST(LimitsCachesTest, NestedRenderHugeHostIntsCreditNoOuterBudget)
{
    using detail::t_renderLimits;
    Settings innerSettings;
    innerSettings.limits.maxRenderMemory = std::uint64_t{ 256 } << 10;
    TemplateEnv innerEnv;
    innerEnv.SetSettings(innerSettings);
    Template inner(&innerEnv);
    ASSERT_TRUE(inner.Load("{% set acc = [] %}{% for i in range(20) %}{{ acc.append(l[0]) }}{% endfor %}{{ acc|length }}"));
    // 2^65535 + 12345: 19729 digits, 28 KB converted
    const ValuesList list{ BigInt::FromDigits("8" + std::string(16379, '0') + "3039", 16, false) };
    std::uint64_t before = 0;
    std::uint64_t after = 0;
    std::uint64_t budget = 0;
    std::string innerText;
    Settings outerSettings;
    outerSettings.limits.maxRenderMemory = std::uint64_t{ 1 } << 20;
    TemplateEnv outerEnv;
    outerEnv.SetSettings(outerSettings);
    Template outer(&outerEnv);
    ASSERT_TRUE(outer.Load("{% set s = 'x' * 1000 %}{{ run() }}{{ s|length }}"));
    const ValuesMap params{ { "run", MakeCallable([&] {
                                  before = t_renderLimits.memoryLeft;
                                  budget = t_renderLimits.memoryBudget;
                                  auto result = inner.RenderAsString({ { "l", list } });
                                  after = t_renderLimits.memoryLeft;
                                  innerText = result ? result.value() : result.error().ToString();
                                  return Value(std::string());
                              }) } };
    const auto result = outer.RenderAsString(params);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("1000", result.value());
    EXPECT_EQ("20", innerText.substr(innerText.size() - 2));
    EXPECT_LT(before, budget);
    EXPECT_EQ(before, after);
}

// What a nested render's collector still holds when the render ends (the copies KeepUntilEnd keeps for the closures of
// an included template, the cells, the memo of `self`) is freed while the nested render's own limits are in place: it
// gives the outer render's budget nothing back, as the outer render never paid for it (docs/tasks/0646). Each call
// once credited the outer render with what the nested render's include held, so a template calling it in a loop ran
// past its budget
TEST(LimitsCachesTest, NestedRenderEndCreditsNoOuterBudget)
{
    using detail::t_renderLimits;
    std::string blocks;
    for (int n = 0; n != 300; ++n)
    {
        blocks += "{% macro m" + std::to_string(n) + "() %}{{ s }}{% endmacro %}{% block b" + std::to_string(n) + " %}{{ s|length }}{% endblock %}";
    }
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("blocks", "{% set s = 'z' * 2000 %}" + blocks);
    // The nested render with a budget of its own, and without one inside a render that has one
    for (const bool innerBudget : { true, false })
    {
        SCOPED_TRACE(innerBudget ? "inner budget" : "no inner budget");
        Settings innerSettings;
        innerSettings.limits.maxRenderMemory = innerBudget ? std::uint64_t{ 64 } << 20 : 0;
        TemplateEnv innerEnv;
        innerEnv.SetSettings(innerSettings);
        innerEnv.AddFilesystemHandler("", fs);
        Template inner(&innerEnv);
        ASSERT_TRUE(inner.Load("{% include 'blocks' %}{% set t = 'y' * 3000 %}{{ t|length }}").has_value());
        std::uint64_t before = 0;
        std::uint64_t after = 0;
        std::uint64_t budget = 0;
        std::string innerText;
        Settings outerSettings;
        outerSettings.limits.maxRenderMemory = std::uint64_t{ 2 } << 20;
        TemplateEnv outerEnv;
        outerEnv.SetSettings(outerSettings);
        Template outer(&outerEnv);
        ASSERT_TRUE(outer.Load("{% set s = 'x' * 1000 %}{{ run() }}{{ s|length }}").has_value());
        const ValuesMap params{ { "run", MakeCallable([&] {
                                      before = t_renderLimits.memoryLeft;
                                      budget = t_renderLimits.memoryBudget;
                                      auto result = inner.RenderAsString({});
                                      after = t_renderLimits.memoryLeft;
                                      innerText = result ? result.value() : result.error().ToString();
                                      return Value(std::string());
                                  }) } };
        const auto result = outer.RenderAsString(params);
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_EQ("1000", result.value());
        EXPECT_EQ("3000", innerText.substr(innerText.size() - 4));
        EXPECT_LT(before, budget);
        EXPECT_EQ(before, after);
    }
}

// A render without limits nested in one with them installs default limits that name its own collector: a charge to the
// outer render's collector (a tree the outer render keeps, docs/tasks/0492) still reaches the outer budget through
// them. Named after the outer collector, they answered for it with no budget, and an include loop of distinct
// templates kept 20 MB under a 2 MiB outer budget (verifier of docs/tasks/0646)
TEST(LimitsCachesTest, ChargeToOuterCollectorFromUnlimitedNestedRender)
{
    Settings outerSettings;
    outerSettings.limits.maxRenderMemory = std::uint64_t{ 1 } << 20;
    TemplateEnv outerEnv;
    outerEnv.SetSettings(outerSettings);
    TemplateEnv innerEnv;
    Template inner(&innerEnv);
    ASSERT_TRUE(inner.Load("{{ probe() }}").has_value());
    Template outer(&outerEnv);
    ASSERT_TRUE(outer.Load("{{ run() }}").has_value());
    const void* outerCollector = nullptr;
    std::uint64_t leftBefore = 0;
    std::uint64_t leftCharged = 0;
    std::uint64_t taken = 0;
    bool fits = false;
    const ValuesMap innerParams{ { "probe", MakeCallable([&] {
                                       fits = detail::ChargeRenderMemoryOf(outerCollector, 1000, &taken);
                                       leftCharged = detail::RenderMemoryLeftOf(outerCollector);
                                       detail::ReleaseRenderMemoryOf(outerCollector, taken);
                                       return Value(std::string()); }) } };
    std::string innerText;
    const ValuesMap params{ { "run", MakeCallable([&] {
                                  outerCollector = CycleCollector::Current();
                                  leftBefore = detail::RenderMemoryLeftOf(outerCollector);
                                  auto result = inner.RenderAsString(innerParams);
                                  innerText = result ? result.value() : result.error().ToString();
                                  return Value(std::string());
                              }) } };
    const auto result = outer.RenderAsString(params);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("", innerText);
    ASSERT_NE(nullptr, outerCollector);
    EXPECT_LT(leftBefore, outerSettings.limits.maxRenderMemory + 1);
    EXPECT_TRUE(fits);
    EXPECT_EQ(1000U, taken);
    EXPECT_EQ(leftBefore - 1000, leftCharged);
}

// A module's call ends under the limits it ran with (docs/tasks/0649): what its collector frees then (the cells the call
// dropped, a walk's garbage, the copies it kept) credits the call's budget, never that of the render the host callable
// calling it runs in, which did not pay for it. So do a MakeModule run in such a callable and the end of a module the
// callable lets go of. Each call once gave the outer render up to about 1 KiB back
TEST(LimitsCachesTest, ModuleCallEndCreditsNoOuterBudget)
{
    using detail::t_renderLimits;
    const char* const moduleSource =
        "{% set keep = ['k' * 500] %}{% set _ = keep.append(keep) %}"
        "{% macro m(n, big) %}{% set l = [big] %}{% set _ = l.append(l) %}{% for i in range(n) %}{% set _ = l.append('w' * 100) %}{% endfor %}"
        "{% set d = {'l': l} %}{% set _ = l.append(d) %}{{ l|length }}{% endmacro %}";
    // The module with a budget of its own, and without one inside a render that has one
    for (const bool moduleBudget : { true, false })
    {
        SCOPED_TRACE(moduleBudget ? "module budget" : "no module budget");
        Settings moduleSettings;
        moduleSettings.limits.maxRenderMemory = moduleBudget ? std::uint64_t{ 64 } << 20 : 0;
        TemplateEnv moduleEnv;
        moduleEnv.SetSettings(moduleSettings);
        Template moduleTpl(&moduleEnv);
        ASSERT_TRUE(moduleTpl.Load(moduleSource).has_value());
        auto module = moduleTpl.MakeModule();
        ASSERT_TRUE(module.has_value()) << module.error().ToString();
        const auto& macro = module->exports["m"].As<UserCallable>();
        const std::string big(4000, 'b');
        std::uint64_t budget = 0;
        std::vector<std::pair<std::uint64_t, std::uint64_t>> calls;
        std::uint64_t beforeMake = 0;
        std::uint64_t afterMake = 0;
        std::uint64_t beforeDrop = 0;
        std::uint64_t afterDrop = 0;
        std::string callText;
        std::optional<TemplateModule> made;
        Settings outerSettings;
        outerSettings.limits.maxRenderMemory = std::uint64_t{ 2 } << 20;
        TemplateEnv outerEnv;
        outerEnv.SetSettings(outerSettings);
        Template outer(&outerEnv);
        ASSERT_TRUE(outer.Load("{% set s = 'x' * 1000 %}{{ run() }}{{ s|length }}").has_value());
        const ValuesMap params{ { "run", MakeCallable([&] {
                                      budget = t_renderLimits.memoryBudget;
                                      for (int call = 0; call != 300; ++call)
                                      {
                                          UserCallableParams callParams;
                                          callParams.args["n"] = Value(call % 7);
                                          callParams.args["big"] = Value(big);
                                          const auto before = t_renderLimits.memoryLeft;
                                          callText = macro.callable(callParams).AsString();
                                          calls.emplace_back(before, t_renderLimits.memoryLeft);
                                      }
                                      beforeMake = t_renderLimits.memoryLeft;
                                      auto again = moduleTpl.MakeModule();
                                      afterMake = t_renderLimits.memoryLeft;
                                      if (again)
                                      {
                                          made.emplace(std::move(again.value()));
                                          // The calls of a module made in this render
                                          const auto& madeMacro = made->exports["m"].As<UserCallable>();
                                          for (int call = 0; call != 100; ++call)
                                          {
                                              UserCallableParams callParams;
                                              callParams.args["n"] = Value(call % 7);
                                              callParams.args["big"] = Value(big);
                                              const auto before = t_renderLimits.memoryLeft;
                                              callText = madeMacro.callable(callParams).AsString();
                                              calls.emplace_back(before, t_renderLimits.memoryLeft);
                                          }
                                      }
                                      beforeDrop = t_renderLimits.memoryLeft;
                                      made.reset();
                                      afterDrop = t_renderLimits.memoryLeft;
                                      return Value(std::string());
                                  }) } };
        const auto result = outer.RenderAsString(params);
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_EQ("1000", result.value());
        EXPECT_EQ("4", callText);
        ASSERT_EQ(400U, calls.size());
        EXPECT_LT(calls.front().first, budget);
        for (std::size_t call = 0; call != calls.size(); ++call)
        {
            EXPECT_EQ(calls[call].first, calls[call].second) << "call " << call;
        }
        EXPECT_EQ(beforeMake, afterMake);
        EXPECT_EQ(beforeDrop, afterDrop);
    }
}
#endif

// UntrustedLimits() bounds what a render keeps: the template of docs/tasks/0459 kept about 1 GB before the step
// limit stopped it, and now stops on the memory budget
TEST_F(LimitsEnvTest, UntrustedLimitsBoundMemory)
{
    auto settings = UntrustedSettings();
    // Memory tests: a sanitizer build may take longer than the 30 s these settings give a render
    settings.limits.maxRenderTime = std::chrono::milliseconds(0);
    m_env.SetSettings(settings);
    auto result = Load("{% set ns = namespace(l=[]) %}{% for i in range(100000) %}{% set _ = ns.l.append(range(65536)|list) %}{% endfor %}").RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    EXPECT_EQ("maxRenderMemory", ToString(result.error().GetExtraParams()[1]));
}

namespace
{
// A render of `outer` whose `inner()` loads a new template of about 2 KB on each call and renders it with the
// environment's globals, which it shares with the outer render: the outer render counts each such template against
// its memory budget (docs/tasks/0492) for as long as something owns it (docs/tasks/0521). The template stores nothing,
// or with `store` a macro of it in the global `g`, which owns the template. With `byName`, `inner()` renders the
// environment's cached template instead, one tree however often it is called. `after` runs once the template has
// gone, `extra` adds params; `body`, when not empty, is the template instead
template<typename CharT>
nonstd::expected<std::basic_string<CharT>, BasicErrorInfo<CharT>> RenderNestedLoads(TemplateEnv& env,
                                                                                    const std::string& outer,
                                                                                    std::uint64_t budget,
                                                                                    bool byName = false,
                                                                                    bool store = false,
                                                                                    const std::function<void()>& after = {},
                                                                                    ValuesMap extra = {},
                                                                                    const std::string& customBody = {})
{
    auto settings = UntrustedSettings();
    settings.limits.maxRenderMemory = budget;
    // Memory tests: a sanitizer build may take longer than the 30 s these settings give a render
    settings.limits.maxRenderTime = std::chrono::milliseconds(0);
    env.SetSettings(settings);
    env.AddGlobal("g", ValuesList{});
    const std::string body = !customBody.empty() ? customBody : std::string(store ? "{% macro m() %}x{% endmacro %}{% set _ = g.append(m) %}" : "{% set x = 1 %}") + std::string(2000, 'x');
    std::basic_string<CharT> source(body.begin(), body.end());
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("inner.j2", body);
    env.AddFilesystemHandler(std::string(), fs);
    ValuesMap params = std::move(extra);
    params["inner"] = UserCallable(
        [&env, source, byName, after, budget](const UserCallableParams&) {
            std::int64_t size = 0;
            {
                BasicTemplate<CharT> tpl(&env);
                if (byName)
                {
                    if constexpr (std::is_same_v<CharT, char>)
                    {
                        tpl = env.LoadTemplate("inner.j2").value();
                    }
                    else
                    {
                        tpl = env.LoadTemplateW("inner.j2").value();
                    }
                }
                else if (!tpl.Load(source).has_value())
                {
                    // A Load inside the render charges its values to the outer budget: once the kept trees fill it,
                    // the Load may fail before the outer render's next step does, depending on the platform's
                    // allocation sizes (macOS)
                    EXPECT_NE(0U, budget);
                    return Value(std::int64_t{ 0 });
                }
                const auto result = tpl.RenderAsString({});
                size = static_cast<std::int64_t>(result ? result->size() : 0);
            }
            if (after)
            {
                after();
            }
            return Value(size);
        },
        {});
    BasicTemplate<CharT> tpl(&env);
    std::basic_string<CharT> outerSource(outer.begin(), outer.end());
    EXPECT_TRUE(tpl.Load(outerSource).has_value());
    return tpl.RenderAsString(params);
}
} // namespace

#ifndef JINJA2CPP_LINK_AS_SHARED
// 0521: the outer render owns no nested tree: 20000 renders of a new template that stores nothing, with no budget,
// leave no more than the template running and the one before it (0492 took the process from 45 to 122 MB), and the
// notes of the trees that went are given up as the loop runs
TEST_F(LimitsEnvTest, NestedTemplatesGivenBackStayConstant)
{
    std::size_t maxLive = 0;
    std::size_t maxLedger = 0;
    auto probe = [&] {
        auto* collector = CycleCollector::Current();
        ASSERT_NE(nullptr, collector);
        maxLive = std::max(maxLive, collector->KeptTreeCount());
        maxLedger = std::max(maxLedger, collector->KeptLedgerSize());
    };
    auto result = RenderNestedLoads<char>(m_env, "{% for i in range(20000) %}{{ inner() }}{% endfor %}", 0, false, false, probe);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ(20000 * 4U, result->size());
    EXPECT_LE(maxLive, 2U);
    EXPECT_LT(maxLedger, 200U);
}

TEST_F(LimitsEnvTest, WideNestedTemplatesGivenBackStayConstant)
{
    std::size_t maxLive = 0;
    auto probe = [&] {
        auto* collector = CycleCollector::Current();
        ASSERT_NE(nullptr, collector);
        maxLive = std::max(maxLive, collector->KeptTreeCount());
    };
    auto result = RenderNestedLoads<wchar_t>(m_env, "{% for i in range(2000) %}{{ inner() }}{% endfor %}", 0, false, false, probe);
    ASSERT_TRUE(result.has_value());
    EXPECT_LE(maxLive, 2U);
}

// A nested template a stored macro names stays while the macro does, counted, and goes when the host drops it
TEST_F(LimitsEnvTest, StoringNestedTemplatesKeepTheirTreesUntilTheValuesGo)
{
    ValuesMap extra;
    extra["count"] = UserCallable([](const UserCallableParams&) { return Value(static_cast<std::int64_t>(CycleCollector::Current()->KeptTreeCount())); }, {});
    auto result = RenderNestedLoads<char>(m_env,
                                          "{% for i in range(300) %}{{ inner() }}{% endfor %}{{ count() }}|{% set _ = g.clear() %}{{ count() }}",
                                          0,
                                          false,
                                          true,
                                          {},
                                          std::move(extra));
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("300|0", result->substr(result->size() - 5));
}

// The trees that go are credited what they were charged and no more: the budget never has more left than the render
// started with, and a loop of them fits a budget that holds a few hundred
TEST_F(LimitsEnvTest, GivenBackTreesCreditOnlyTheirCharge)
{
    std::uint64_t start = 0;
    std::uint64_t maxLeft = 0;
    ValuesMap extra;
    extra["mem"] = UserCallable(
        [&](const UserCallableParams&) {
            start = detail::t_renderLimits.memoryLeft;
            return Value(std::string());
        },
        {});
    auto probe = [&] { maxLeft = std::max(maxLeft, detail::t_renderLimits.memoryLeft); };
    auto result = RenderNestedLoads<char>(m_env,
                                          "{{ mem() }}{% for i in range(5000) %}{{ inner() }}{% endfor %}",
                                          std::uint64_t{ 1 } << 20,
                                          false,
                                          false,
                                          probe,
                                          std::move(extra));
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_GT(start, 0U);
    EXPECT_LE(maxLeft, start);
}

// 0539: a closure that reads a name, or a recursive `loop`, stored by each nested render and dropped by the next, keeps
// its tree no longer than something holds it: with no budget at most a few trees are live, and a budget of a few
// trees holds the loop
TEST_F(LimitsEnvTest, DroppedNestedClosuresGiveTheirTreesBack)
{
    const std::string pop = "{% if g %}{% set _ = g.pop() %}{% endif %}";
    const std::string bodies[] = {
        pop + "{% set y = 1 %}{% macro m() %}{{ y }}{% endmacro %}{% set _ = g.append(m) %}" + std::string(32000, 'x'),
        pop + "{% for x in [1] recursive %}{% set _ = g.append(loop) %}{% endfor %}" + std::string(2000, 'x'),
        // A recursive loop over lists and dicts holds template objects, and is in no cycle: its note does not hold its frame (0612, 0751)
        pop + "{% for x in [[1]] recursive %}{% set _ = g.append(loop) %}{% endfor %}" + std::string(2000, 'x'),
        pop + "{% for x in [{'a': 1}] recursive %}{% set _ = g.append(loop) %}{% endfor %}" + std::string(2000, 'x'),
        // The same over deep data (0751)
        pop + "{% for x in [[[[[[[[[[[1]]]]]]]]]]] recursive %}{% set _ = g.append(loop) %}{% endfor %}" + std::string(2000, 'x'),
        "{% if g %}{{ g.pop() is none }}{% endif %}{% for x in [1] recursive %}{% set _ = g.append(loop) %}{% endfor %}" + std::string(2000, 'x'),
    };
    for (const auto& body : bodies)
    {
        std::size_t maxLive = 0;
        auto probe = [&] {
            auto* collector = CycleCollector::Current();
            ASSERT_NE(nullptr, collector);
            maxLive = std::max(maxLive, collector->KeptTreeCount());
        };
        auto result = RenderNestedLoads<char>(m_env, "{% for i in range(2000) %}{{ inner() }}{% endfor %}", 0, false, false, probe, {}, body);
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_LE(maxLive, 4U) << body.substr(0, 80);
        // A few live trees of the 32 KB template take about 1 MiB in an MSVC Debug build: 4 MiB holds them there too,
        // where the 64 kept before 0539 do not
        const std::uint64_t budget = body.size() > 10000 ? std::uint64_t{ 4 } << 20 : std::uint64_t{ 1 } << 20;
        auto budgeted = RenderNestedLoads<char>(m_env, "{% for i in range(2000) %}{{ inner() }}{% endfor %}", budget, false, false, {}, {}, body);
        EXPECT_TRUE(budgeted.has_value()) << body.substr(0, 80) << ": " << (budgeted ? std::string() : budgeted.error().ToString());
    }
}

// 0751: the render's end looks at a long chain of kept loops, or of lists, each holding the one before, in steps that
// grow as the chain: one link a pass over all of them took 90 s for 200000 loops
TEST_F(LimitsEnvTest, ChainsOfKeptObjectsEndInLinearSteps)
{
    m_env.GetSettings().extensions.doStatement = true;
    constexpr std::uint64_t links = 5000;
    for (const std::string body : { "{% for x in [ns.p] %}{% set ns.p = loop %}{% endfor %}", "{% set m = [] %}{% do m.append(ns.p) %}{% set ns.p = m %}" })
    {
        Template tpl(&m_env);
        ASSERT_TRUE(tpl.Load("{% set ns = namespace() %}{% for i in range(" + std::to_string(links) + ") %}" + body + "{% endfor %}ok").has_value());
        const auto before = CycleWalkSteps();
        const auto result = tpl.RenderAsString({});
        ASSERT_TRUE(result.has_value()) << result.error().ToString();
        EXPECT_EQ("ok", *result);
        const auto steps = CycleWalkSteps() - before;
        EXPECT_GE(steps, links) << body;
        EXPECT_LE(steps, 20 * links) << body;
    }
}
#endif

// 0751: a kept loop copies what is left of its list, and the copy goes with the loop: 500 of them, one kept at a time, fit
// a budget that holds a few. The rows are the template's own objects
TEST_F(LimitsEnvTest, KeptLoopsGiveTheirListsBack)
{
    m_env.GetSettings().extensions.doStatement = true;
    m_env.GetSettings().extensions.loopControls = true;
    m_env.GetSettings().limits.maxRenderMemory = std::uint64_t{ 4 } << 20;
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{% set t = [] %}{% for i in range(5000) %}{% do t.append([i]) %}{% endfor %}{% set ns = namespace() %}"
                         "{% for j in range(500) %}{% for x in t %}{% set ns.row = loop %}{% break %}{% endfor %}{% endfor %}{{ ns.row.length }}")
                    .has_value());
    const auto result = tpl.RenderAsString({});
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ("5000", *result);
}

// 0521: 20000 nested renders of a new 2 KB template that stores nothing fit 1 MiB: each tree is given back once
// nothing owns it (0492 failed this loop)
TEST_F(LimitsEnvTest, NestedTemplatesGivenBackFitTheOuterBudget)
{
    auto result = RenderNestedLoads<char>(m_env, "{% for i in range(20000) %}{{ inner() }}{% endfor %}", std::uint64_t{ 1 } << 20);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ(20000 * 4U, result->size());
    auto wide = RenderNestedLoads<wchar_t>(m_env, "{% for i in range(20000) %}{{ inner() }}{% endfor %}", std::uint64_t{ 1 } << 20);
    ASSERT_TRUE(wide.has_value());
}

// 0492: 20000 nested renders of a new 2 KB template each took the process from 45 to 122 MB under UntrustedLimits:
// the trees that values of the outer render own count against its budget, and fail it rather than the nested render.
// Each template stores a macro of itself in a global (0521: one that stores nothing is given back)
TEST_F(LimitsEnvTest, KeptNestedTemplatesCountAgainstTheOuterBudget)
{
    const std::string loop = "{% for i in range(20000) %}{{ inner() }}{% endfor %}";
    auto result = RenderNestedLoads<char>(m_env, loop, std::uint64_t{ 1 } << 20, false, true);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
    EXPECT_EQ("maxRenderMemory", ToString(result.error().GetExtraParams()[1]));
}

TEST_F(LimitsEnvTest, KeptTemplatesOfADeeperRenderCountAgainstTheOuterBudget)
{
    // The loop runs in a render nested in the outer one, `middle()`: once the templates it keeps for the outer
    // render no longer fit the outer budget, each further `inner()` fails before its template is kept, so the loop
    // keeps a bounded number of trees, rather than only the outer render's next step failing, which a template that
    // ends after the call never takes (0492 verifier)
    auto settings = UntrustedSettings();
    settings.limits.maxRenderMemory = std::uint64_t{ 1 } << 20;
    // The 20000 renders below take longer than the default 30 s of UntrustedSettings() on a sanitizer build; the
    // test is about the memory budget, not the time
    settings.limits.maxRenderTime = std::chrono::milliseconds(0);
    m_env.SetSettings(settings);
    m_env.AddGlobal("g", ValuesList{});
    // A macro of each template in a global owns it, so that the trees add up (0521)
    const std::string body = "{% macro m() %}x{% endmacro %}{% set _ = g.append(m) %}" + std::string(2000, 'x');
    int rendered = 0;
    int failed = 0;
    std::string innerError;
    ValuesMap params;
    params["inner"] = UserCallable(
        [&](const UserCallableParams&) {
            Template tpl(&m_env);
            EXPECT_TRUE(tpl.Load(body).has_value());
            const auto result = tpl.RenderAsString({});
            if (result)
            {
                ++rendered;
            }
            else
            {
                ++failed;
                innerError = ToString(result.error().GetExtraParams()[1]);
            }
            return Value(std::string());
        },
        {});
    params["middle"] = UserCallable(
        [&](const UserCallableParams&) {
            Template tpl(&m_env);
            EXPECT_TRUE(tpl.Load("{% for i in range(20000) %}{{ inner() }}{% endfor %}").has_value());
            const auto result = tpl.RenderAsString(params);
            EXPECT_TRUE(result.has_value());
            return Value(std::string());
        },
        {});
    Template outer(&m_env);
    ASSERT_TRUE(outer.Load("{{ middle() }}").has_value());
    static_cast<void>(outer.RenderAsString(params));
    EXPECT_EQ("maxRenderMemory", innerError);
    // About 2 KB a tree in 1 MiB
    EXPECT_LT(rendered, 1000);
    EXPECT_EQ(20000, rendered + failed);
}

TEST_F(LimitsEnvTest, KeptIncludesOfANestedRenderCountAgainstTheOuterBudget)
{
    // The templates a nested render includes are kept for the outer render too: one that no longer fits fails the
    // include before it is kept (RendererCallback::KeepLoaded, 0492 verifier round 2)
    auto settings = UntrustedSettings();
    settings.limits.maxRenderMemory = std::uint64_t{ 1 } << 20;
    // Memory tests: a sanitizer build may take longer than the 30 s these settings give a render
    settings.limits.maxRenderTime = std::chrono::milliseconds(0);
    m_env.SetSettings(settings);
    m_env.AddGlobal("g", ValuesList{});
    for (int i = 0; i != 2000; ++i)
    {
        AddFile("f" + std::to_string(i), std::string(2000, 'x'));
    }
    std::string innerError;
    ValuesMap params;
    params["inner"] = UserCallable(
        [&](const UserCallableParams&) {
            Template tpl(&m_env);
            EXPECT_TRUE(tpl.Load("{% for i in range(2000) %}{% include 'f' ~ i %}{% endfor %}").has_value());
            const auto result = tpl.RenderAsString({});
            innerError = result ? std::string() : ToString(result.error().GetExtraParams()[1]);
            return Value(std::string());
        },
        {});
    Template outer(&m_env);
    ASSERT_TRUE(outer.Load("{{ inner() }}").has_value());
    static_cast<void>(outer.RenderAsString(params));
    EXPECT_EQ("maxRenderMemory", innerError);
}

TEST_F(LimitsEnvTest, KeptNestedTemplatesFitABudget)
{
    // Twenty trees of about 2 KB each fit in 1 MiB
    auto result = RenderNestedLoads<char>(m_env, "{% for i in range(20) %}{{ inner() }}{% endfor %}", std::uint64_t{ 1 } << 20);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ(20 * 4U, result->size());
}

TEST_F(LimitsEnvTest, KeptCachedTemplateCountsOnce)
{
    // The environment's cached template is one tree, kept and counted once however often it renders
    auto result = RenderNestedLoads<char>(m_env, "{% for i in range(5000) %}{{ inner() }}{% endfor %}", std::uint64_t{ 1 } << 20, true);
    ASSERT_TRUE(result.has_value()) << result.error().ToString();
    EXPECT_EQ(5000 * 4U, result->size());
}

TEST_F(LimitsEnvTest, WideKeptNestedTemplatesCountAgainstTheOuterBudget)
{
    auto result = RenderNestedLoads<wchar_t>(m_env, "{% for i in range(20000) %}{{ inner() }}{% endfor %}", std::uint64_t{ 1 } << 20, false, true);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
}

TEST_F(LimitsEnvTest, LoadsEveryUse)
{
    // With EveryUse each use loads the template again, and each load counts
    Settings settings;
    settings.templateLookup = TemplateLookup::EveryUse;
    settings.limits.maxTemplateLoads = 2;
    m_env.SetSettings(settings);
    AddFile("a", "a");
    Template tpl(&m_env);
    ASSERT_TRUE(tpl.Load("{% include 'a' %}{% include 'a' %}").has_value());
    EXPECT_EQ("aa", tpl.RenderAsString({}).value());
    ASSERT_TRUE(tpl.Load("{% include 'a' %}{% include 'a' %}{% include 'a' %}").has_value());
    auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ("maxTemplateLoads", ToString(result.error().GetExtraParams()[1]));
}

TEST_F(LimitsEnvTest, WideOutput)
{
    Settings settings;
    settings.limits.maxOutputSize = 1000;
    m_env.SetSettings(settings);
    TemplateW tpl(&m_env);
    ASSERT_TRUE(tpl.Load(L"{% for i in range(2000) %}x{% endfor %}").has_value());
    auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, result.error().GetCode());
}

TEST_F(LimitsEnvTest, Presets)
{
    const auto limits = UntrustedLimits();
    EXPECT_EQ(100000U, limits.maxRange);
    EXPECT_EQ(std::uint64_t{ 1 } << 20, limits.maxSequenceSize);
    EXPECT_EQ(std::uint64_t{ 16 } << 20, limits.maxOutputSize);
    EXPECT_EQ(10000000U, limits.maxRenderSteps);
    EXPECT_EQ(std::chrono::seconds(30), limits.maxRenderTime);
    EXPECT_EQ(std::uint64_t{ 256 } << 20, limits.maxRenderMemory);

    const auto settings = UntrustedSettings();
    EXPECT_TRUE(settings.autoescape);
    Settings expected;
    expected.limits = limits;
    expected.autoescape = true;
    EXPECT_EQ(expected, settings);
    expected.limits.maxRenderSteps = 1;
    EXPECT_NE(expected, settings);
    expected.limits = limits;
    expected.limits.maxRenderMemory = 1;
    EXPECT_NE(expected, settings);

    m_env.SetSettings(settings);
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, Load("{{ range(100001)|list }}").RenderAsString({}).error().GetCode());
    EXPECT_EQ("&lt;b&gt;", Load("{{ x }}").RenderAsString({ { "x", "<b>" } }).value());
}

namespace
{
template<typename CharT>
nonstd::expected<std::basic_string<CharT>, BasicErrorInfo<CharT>> RenderWithModuleX(const std::string& source, std::uint64_t budget)
{
    TemplateEnv env;
    auto settings = UntrustedSettings();
    settings.limits.maxRenderMemory = budget;
    // Memory tests: a sanitizer build may take longer than the 30 s these settings give a render
    settings.limits.maxRenderTime = std::chrono::milliseconds(0);
    env.SetSettings(settings);
    auto fs = std::make_shared<MemoryFileSystem>();
    fs->AddFile("x", "{% macro f() %}{% endmacro %}{% set a = 1 %}");
    // A chain, whose templates each keep their names for their macros (docs/tasks/0672)
    fs->AddFile("y", "{% extends 'x' %}{% set a = 2 %}{% macro g() %}{{ a }}{% endmacro %}");
    env.AddFilesystemHandler("", fs);
    BasicTemplate<CharT> tpl(&env);
    EXPECT_TRUE(tpl.Load(std::basic_string<CharT>(source.begin(), source.end())).has_value());
    return tpl.RenderAsString({});
}
} // namespace

// 0508: the render kept every module a with-context import makes, with its context and the names it sees; 100,000
// of them took 524 MB under UntrustedSettings, and they count against the budget. 0609: a module the statement made in
// an earlier pass that nothing reaches goes with the next pass, so a loop that stores nothing keeps one, also when its
// passes call the module's macros (20,000 passes took 114 MB before); one that stores the modules still fails. Two
// imports in one body still keep one module a pass: each one's snapshot of the importer's names holds the other's
// names from the pass before, which run in it, as in Jinja2
TEST_F(LimitsEnvTest, KeptModulesCountAgainstTheBudget)
{
    const std::string loop = "{% for i in range(20000) %}{% import 'x' as m with context %}{% endfor %}done";
    auto plain = RenderWithModuleX<char>(loop, std::uint64_t{ 1 } << 20);
    ASSERT_TRUE(plain.has_value()) << plain.error().ToString();
    EXPECT_EQ("done", *plain);
    EXPECT_TRUE(RenderWithModuleX<wchar_t>(loop, std::uint64_t{ 1 } << 20).has_value());
    for (const char* body : { "{% import 'x' as m with context %}{{ m.f() }}", "{% from 'x' import f with context %}{{ f() }}",
                              "{% import 'y' as m with context %}{% if m.g() != '2' %}x{% endif %}{{ m.f() }}" })
    {
        auto called = RenderWithModuleX<char>(std::string("{% for i in range(20000) %}") + body + "{% endfor %}done", std::uint64_t{ 1 } << 20);
        ASSERT_TRUE(called.has_value()) << body << ": " << called.error().ToString();
        EXPECT_EQ("done", *called);
    }
    const std::string stored = "{% set ns = namespace(l=[]) %}{% for i in range(10000) %}{% import 'x' as m with context %}{% set _ = ns.l.append(m.f) %}{% endfor %}done";
    auto narrow = RenderWithModuleX<char>(stored, std::uint64_t{ 16 } << 20);
    ASSERT_FALSE(narrow.has_value());
    EXPECT_EQ("maxRenderMemory", ToString(narrow.error().GetExtraParams()[1]));
    auto wide = RenderWithModuleX<wchar_t>(stored, std::uint64_t{ 16 } << 20);
    ASSERT_FALSE(wide.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wide.error().GetCode());
    // A module imported without context is shared, and so are its names: the loop keeps one
    EXPECT_EQ("done", RenderWithModuleX<char>("{% for i in range(10000) %}{% import 'x' as m %}{% endfor %}done", std::uint64_t{ 1 } << 20).value());
}

// 0530: a macro's callable counts its holder, control block and the heap block std::function keeps its body in, not
// only the ValueBox. Measured on 2026-11-18 (Debug, glibc, counting operator new, usable sizes): 50,000 kept macros
// grew the heap by 19.3 MB at their peak; the least budget that renders them is 18.1 MB (94%; before, 7.7 MB of
// 17.7 MB). Since 0770 a holder has no control block of its own: 17.7 MB at the peak (2027-01-01), and the least budget
// is 16.5 MB (93%). The loop fails at 16 MB, 10% under the peak, and passes at 24 MB
TEST_F(LimitsEnvTest, KeptMacrosCountAgainstTheBudgetClosely)
{
    const std::string loop = "{% set l = [] %}{% for i in range(50000) %}{% macro m() %}{% endmacro %}{% set _ = l.append(m) %}{% endfor %}done";
    auto narrow = RenderWithModuleX<char>(loop, std::uint64_t{ 16000000 });
    ASSERT_FALSE(narrow.has_value());
    EXPECT_EQ("maxRenderMemory", ToString(narrow.error().GetExtraParams()[1]));
    auto wide = RenderWithModuleX<wchar_t>(loop, std::uint64_t{ 16000000 });
    ASSERT_FALSE(wide.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wide.error().GetCode());
    EXPECT_EQ("done", RenderWithModuleX<char>(loop, std::uint64_t{ 24000000 }).value());
    EXPECT_EQ(L"done", RenderWithModuleX<wchar_t>(loop, std::uint64_t{ 24000000 }).value());
    // Macros that are dropped give back what they took
    const std::string dropped = "{% for i in range(50000) %}{% macro m() %}{% endmacro %}{% set x = m %}{% endfor %}done";
    EXPECT_EQ("done", RenderWithModuleX<char>(dropped, std::uint64_t{ 1 } << 20).value());
}

// 0530: 10,000 with-context imports kept in a list peak at 51.4 MB of heap, and the least budget that renders them is
// 50.3 MB (98%); the vectors a module's context keeps are under 1% of that, so they stay uncounted. The loop fails at
// 46 MB and passes at 60 MB
TEST_F(LimitsEnvTest, KeptModuleListCountsAgainstTheBudgetClosely)
{
    const std::string loop = "{% set l = [] %}{% for i in range(10000) %}{% import 'x' as m with context %}{% set _ = l.append(m) %}{% endfor %}done";
    auto narrow = RenderWithModuleX<char>(loop, std::uint64_t{ 46000000 });
    ASSERT_FALSE(narrow.has_value());
    EXPECT_EQ("maxRenderMemory", ToString(narrow.error().GetExtraParams()[1]));
    EXPECT_EQ("done", RenderWithModuleX<char>(loop, std::uint64_t{ 60000000 }).value());
}

// 0508: a closure kept past the call that defined it keeps a copy of the names it sees; 50,000 took 136 MB under
// UntrustedSettings, of which the budget counted about 150 bytes each. The copy now counts, about 1.3 KB each: 20,000
// of them pass 8 MiB with a 3x margin
TEST_F(LimitsEnvTest, KeptClosureCopiesCountAgainstTheBudget)
{
    const std::string loop = "{% macro mk(x) %}{% macro inner() %}{{ x }}{% endmacro %}{% set _ = l.append(inner) %}{% endmacro %}"
                             "{% set l = [] %}{% for i in range(20000) %}{{ mk(i) }}{% endfor %}done";
    auto narrow = RenderWithModuleX<char>(loop, std::uint64_t{ 8 } << 20);
    ASSERT_FALSE(narrow.has_value());
    EXPECT_EQ("maxRenderMemory", ToString(narrow.error().GetExtraParams()[1]));
    auto wide = RenderWithModuleX<wchar_t>(loop, std::uint64_t{ 8 } << 20);
    ASSERT_FALSE(wide.has_value());
    EXPECT_EQ(ErrorCode::ResourceLimitExceeded, wide.error().GetCode());
    // Scopes that end give their storage back: the calls' scopes and the closures they drop take nothing for long
    const std::string dropped = "{% macro mk(x) %}{% set y = x %}{% macro inner() %}{{ y }}{% endmacro %}{% set z = inner %}{% endmacro %}"
                                "{% for i in range(20000) %}{{ mk(i) }}{% endfor %}done";
    EXPECT_EQ("done", RenderWithModuleX<char>(dropped, std::uint64_t{ 1 } << 20).value());
}

// Set methods and dict teardown are linear in the size of the iterable even where the standard library checks its
// iterators (MSVC Debug): an index of list iterators released one by one took O(n^2) there (docs/tasks/0565). Time of 4n
// items over that of n: about 4 when linear, about 16 when not; the ceiling leaves room for a loaded runner.
// A render of n items takes under a millisecond, so one pause of the runner can cover all runs of the larger size and
// none of the smaller (x14.5 on a macOS runner, #1216): a ratio past the ceiling is measured again, which a quadratic
// method fails each time
namespace
{
template<typename Work>
double BestMs(const Work& work)
{
    double best = 1e18;
    for (int i = 0; i < 3; ++i)
    {
        const auto begin = std::chrono::steady_clock::now();
        work();
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count());
    }
    return best;
}

constexpr double ScalingCeiling = 10.0;

// The least ratio of up to five measurements, stopping at the first under the ceiling
template<typename Measure>
double ScalingRatio(const Measure& measure, double ceiling = ScalingCeiling)
{
    double best = 1e18;
    for (int i = 0; i < 5 && best >= ceiling; ++i)
    {
        best = std::min(best, measure());
    }
    return best;
}

double RenderMs(const std::string& source, int n)
{
    jinja2::Template tpl;
    EXPECT_TRUE(tpl.Load(source).has_value());
    const jinja2::ValuesMap params{ { "n", n } };
    return BestMs([&] { EXPECT_TRUE(tpl.RenderAsString(params).has_value()); });
}
} // namespace

TEST(LimitsScalingTest, SetMethodsOverARangeAreLinear)
{
    // static: MSVC wants an automatic constant captured in the lambda below, which Clang warns about
    static constexpr int small = 5000;
    static constexpr int large = 20000;
    for (const char* source : { "{% set s = {1: 0, 2: 0}.keys() - [] %}{{ s.issubset(range(n)) }}",
                                "{% set s = {1: 0}.keys() - [] %}{{ s.union(range(n))|length }}",
                                "{% set s = {1: 0}.keys() - [] %}{{ s.intersection(range(n))|length }}" })
    {
        const double ratio = ScalingRatio([source] { return RenderMs(source, large) / std::max(RenderMs(source, small), 0.05); });
        std::printf("0565 scaling %s: x%.1f\n", source, ratio);
        EXPECT_LT(ratio, ScalingCeiling) << source;
    }
}

// Each tag asks what is open around it: the parser walked all the open tags, and the branches of a chain of `elif` too,
// which maxBlockNesting does not count (docs/tasks/0282)
TEST(LimitsScalingTest, ParsingOpenTagsIsLinear)
{
    const auto repeat = [](const std::string& text, int n) {
        std::string result;
        for (int i = 0; i < n; ++i)
        {
            result += text;
        }
        return result;
    };
    const auto loadMs = [](const std::string& source) {
        jinja2::Settings settings;
        settings.limits.maxBlockNesting = 0;
        jinja2::TemplateEnv env;
        env.SetSettings(settings);
        return BestMs([&] {
            jinja2::Template tpl(&env);
            EXPECT_TRUE(tpl.Load(source).has_value());
        });
    };
    const std::vector<std::function<std::string(int)>> sources{
        [&](int n) { return "{% if x %}" + repeat("{% elif y %}", n) + "{% endif %}"; },
        [&](int n) { return repeat("{% if x %}{% else %}", n) + repeat("{% endif %}", n); },
        [&](int n) { return "{% macro m() %}" + repeat("{% if caller %}", n) + repeat("{% endif %}", n) + "{% endmacro %}"; },
        [&](int n) { return "{% autoescape x %}" + repeat("{% if x %}{{ x }}", n) + repeat("{% endif %}", n) + "{% endautoescape %}"; },
        [&](int n) { return "{% if x %}" + repeat("{% elif y|nope %}{{ y|nope }}", n) + "{% endif %}"; },
        [&](int n) { return "{% block b %}" + repeat("{% if x %}{{ y|nope }}", n) + repeat("{% endif %}", n) + "{% endblock %}"; },
    };
    // Eight times the tags: x8 where linear and x64 where quadratic, and room between for what a large tree costs in
    // cache misses
    constexpr int small = 2500;
    constexpr int large = 20000;
    for (const auto& source : sources)
    {
        const double ratio = loadMs(source(large)) / std::max(loadMs(source(small)), 0.05);
        std::printf("0282 scaling %s: x%.1f\n", source(1).c_str(), ratio);
        EXPECT_LT(ratio, 30.0) << source(1);
    }
}

// Each wrong or unknown tag names the statements open around it, and the parse goes on to the next: with a long chain
// of `elif` before them, 80,000 took 53 s to report (docs/tasks/0731)
TEST(LimitsScalingTest, ReportingWrongTagsIsLinear)
{
    const auto loadMs = [](int n) {
        std::string source = "{% if x %}";
        for (int i = 0; i < n; ++i)
        {
            source += "{% elif y %}";
        }
        for (int i = 0; i < n; ++i)
        {
            source += "{% endfor %}";
        }
        return BestMs([&source] {
            jinja2::Template tpl;
            EXPECT_FALSE(tpl.Load(source).has_value());
        });
    };
    const double ratio = ScalingRatio([&loadMs] { return loadMs(8000) / std::max(loadMs(2000), 0.05); });
    std::printf("0731 wrong end tags: x%.1f\n", ratio);
    EXPECT_LT(ratio, ScalingCeiling);
}

// One step each, on the text that is worst for it: these took quadratic time, seconds to hours at the maxSequenceSize
// of UntrustedLimits(), 2^20 (docs/tasks/0731)
TEST(LimitsScalingTest, StringStepsAreLinear)
{
    // Eight times the text: x8 where linear and x64 where quadratic, and room between for what the larger arrays cost in
    // cache misses and fresh pages (at x4 one took x10.1 on an MSVC runner)
    static constexpr int small = 1 << 16;
    static constexpr int large = 1 << 19;
    static constexpr double ceiling = 30.0;
    for (const char* source : { "{{ ('a' * (n // 2) ~ 'b') in 'a' * n }}",
                                "{{ ('a' * n).find('a' * (n // 2) ~ 'b') }}",
                                "{{ ('a' * n).rfind('b' ~ 'a' * (n // 2)) }}",
                                "{{ ('a' * n).count('a' * (n // 2) ~ 'b') }}",
                                "{{ ('a' * n).split('a' * (n // 2) ~ 'b')|length }}",
                                "{{ ('a' * n).partition('a' * (n // 2) ~ 'b')|length }}",
                                "{{ ('a' * n).replace('a' * (n // 2) ~ 'b', '')|length }}",
                                "{{ ('a' * n)|replace('a' * (n // 2) ~ 'b', '')|length }}",
                                // Many matches, each found after a near miss
                                "{{ (('a' * 99 ~ 'b') * (n // 100)).count('a' * 40 ~ 'b') }}",
                                "{{ ('<b>x' * (n // 4))|striptags|length }}",
                                "{{ ('<!-->x' * (n // 6))|striptags|length }}",
                                "{{ ('(' * (n // 4) ~ 'x' ~ ')' * (n // 4))|urlize|length }}",
                                "{{ ('x' ~ '(' * (n // 4) ~ ')' * (n // 4))|urlize|length }}",
                                "{{ ('a' * n).strip('b' * (n - 1) ~ 'a')|length }}",
                                "{{ ('a' * n)|trim('b' * (n - 1) ~ 'a')|length }}",
                                // Characters of two bytes, many of them alike
                                "{{ ('a' * n)|trim('\xC3\xA9' * (n // 2) ~ 'a')|length }}" })
    {
        const double ratio = ScalingRatio([source] { return RenderMs(source, large) / std::max(RenderMs(source, small), 0.05); }, ceiling);
        std::printf("0731 scaling %s: x%.1f\n", source, ratio);
        EXPECT_LT(ratio, ceiling) << source;
    }
}

// What a tag asks of the statements around it: `break` needs a loop of the same function, not from its `else`
TEST_F(LimitsEnvTest, TagsKnowWhatIsOpenAroundThem)
{
    const auto loads = [this](const std::string& source) {
        Settings settings;
        settings.extensions.loopControls = true;
        m_env.SetSettings(settings);
        Template tpl(&m_env);
        return tpl.Load(source).has_value();
    };
    EXPECT_TRUE(loads("{% for i in x %}{% if i %}{% elif x %}{% with %}{% break %}{% endwith %}{% endif %}{% endfor %}"));
    EXPECT_TRUE(loads("{% for i in x %}{% for j in x %}{% else %}{% if x %}{% break %}{% endif %}{% endfor %}{% endfor %}"));
    EXPECT_FALSE(loads("{% for i in x %}{% else %}{% break %}{% endfor %}"));
    EXPECT_FALSE(loads("{% for i in x %}{% else %}{% if x %}{% else %}{% break %}{% endif %}{% endfor %}"));
    EXPECT_FALSE(loads("{% for i in x %}{% endfor %}{% break %}"));
    EXPECT_FALSE(loads("{% for i in x %}{% macro m() %}{% break %}{% endmacro %}{% endfor %}"));
    EXPECT_FALSE(loads("{% for i in x %}{% call m() %}{% if x %}{% break %}{% endif %}{% endcall %}{% endfor %}"));
    EXPECT_FALSE(loads("{% for i in x %}{% block b %}{% continue %}{% endblock %}{% endfor %}"));
    // `caller` is used, or assigned first, in the macros around the tag
    EXPECT_EQ("[c]", [this] {
        Template tpl(&m_env);
        EXPECT_TRUE(tpl.Load("{% macro m() %}{% if x %}{% elif true %}{% macro n() %}{{ caller() }}{% endmacro %}{% endif %}[{{ caller() }}]{% endmacro %}"
                             "{% call m() %}c{% endcall %}")
                        .has_value());
        return tpl.RenderAsString({}).value();
    }());
}

TEST(LimitsScalingTest, DictTeardownIsLinear)
{
    const auto build = [](int n) {
        return BestMs([n] {
            jinja2::ValuesMap map;
            for (int i = 0; i < n; ++i)
            {
                map.emplace(std::to_string(i), i);
            }
        });
    };
    const double ratio = ScalingRatio([&build] { return build(40000) / std::max(build(10000), 0.05); });
    std::printf("0565 dict teardown: x%.1f\n", ratio);
    EXPECT_LT(ratio, ScalingCeiling);
}

// erase() and moves of a big map (docs/tasks/0726). libstdc++'s debug mode has the same quadratic erase (0728)
#ifndef _GLIBCXX_DEBUG
TEST(LimitsScalingTest, DictEraseAndMoveAreLinear)
{
    const auto run = [](int n) {
        jinja2::ValuesMap map;
        std::vector<std::string> keys;
        keys.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i)
        {
            keys.push_back(std::to_string(i));
            map.emplace(keys.back(), i);
        }
        jinja2::ValuesMap copy = map;
        const auto begin = std::chrono::steady_clock::now();
        for (const auto& key : keys)
        {
            map.erase(key);
        }
        while (!copy.empty())
        {
            jinja2::ValuesMap moved = std::move(copy);
            moved.erase(moved.begin());
            copy = std::move(moved);
        }
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
    };
    const double ratio = ScalingRatio([&run] { return run(40000) / std::max(run(10000), 0.05); });
    std::printf("0726 dict erase and move: x%.1f\n", ratio);
    EXPECT_LT(ratio, ScalingCeiling);
}
#endif

// super.super() past the root of the chain names the block, as Jinja2's undefined does. The parity case
// statements.super_super_past_the_root compares the error class only, so this pins the text (docs/tasks/0565: a probe
// cleanup dropped the check of #1193 and no test noticed)
using SuperPastTheRootTest = TemplateEnvFixture;

TEST_F(SuperPastTheRootTest, NamesTheMissingParentBlock)
{
    AddFile("a", "{% block x %}A{% endblock %}");
    auto tpl = Load("{% extends 'a' %}{% block x %}{{ super.super() }}{% endblock %}");
    const auto result = tpl.RenderAsString({});
    ASSERT_FALSE(result.has_value());
    EXPECT_NE(std::string::npos, result.error().ToString().find("there is no parent block called 'x'.")) << result.error().ToString();
}
