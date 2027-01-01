# Jinja2Cpp feature parity map

How far Jinja2Cpp is from Python [Jinja2](https://jinja.palletsprojects.com/) 3.1, area by
area, and which task in `docs/tasks/` closes each gap.

Every statement marked with a case id is backed by the differential corpus in
`test/parity/` (4085 templates rendered by both engines, see
[test/parity/README.md](../test/parity/README.md)); `ctest -R parity` re-checks all of
them. Statements in the last section (API level) are read from the headers and are not
corpus-checked yet.

Legend: ✅ matches Jinja2 · 🟡 works with differences · ❌ missing or broken ·
➖ not applicable to C++.

## Summary

Snapshot of `python3 test/parity/generate.py --report` (Jinja2 3.1.6, Nov 2026):

| area | cases | match | output | rejects | accepts | unsupported | platform | crash | tasks |
|---|---|---|---|---|---|---|---|---|---|
| autoescape | 220 | 214 | 6 | 0 | 0 | 0 | 0 | 0 | 0724, 0739 |
| calls | 83 | 82 | 1 | 0 | 0 | 0 | 0 | 0 | 0214 |
| custom | 28 | 28 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| errors | 132 | 132 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| filters | 546 | 544 | 2 | 0 | 0 | 0 | 0 | 0 | 0101, 0737 |
| fuzz | 34 | 34 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| globals | 108 | 106 | 0 | 2 | 0 | 0 | 0 | 0 | 0178, 0568 |
| i18n | 73 | 73 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| literals | 176 | 175 | 0 | 0 | 1 | 0 | 0 | 0 | 0569 |
| loader | 258 | 256 | 1 | 0 | 1 | 0 | 0 | 0 | 0165, 0494 |
| methods | 339 | 329 | 4 | 5 | 1 | 0 | 0 | 0 | 0178, 0403, 0587, 0765 |
| operators | 309 | 301 | 1 | 4 | 3 | 0 | 0 | 0 | 0178, 0545, 0745, 0755 |
| options | 35 | 35 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| output | 38 | 38 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| policies | 43 | 43 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| sequences | 47 | 47 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| statements | 1068 | 1046 | 21 | 1 | 0 | 0 | 0 | 0 | 0165, 0214, 0366, 0390, 0399, 0446, 0545, 0675, 0716, 0736 |
| string_filters | 551 | 551 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| subscripts | 185 | 183 | 0 | 2 | 0 | 0 | 0 | 0 | 0536, 0764 |
| tests | 96 | 92 | 3 | 1 | 0 | 0 | 0 | 0 | 0101, 0653, 0755 |
| undefined | 170 | 170 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| whitespace | 59 | 59 | 0 | 0 | 0 | 0 | 0 | 0 |  |
| **total** | **4598** | **4538** | **39** | **15** | **6** | **0** | **0** | **0** | |

*output*: both render, text differs. *rejects*: C++ errors on a valid template.
*accepts*: C++ renders a template Jinja2 rejects. *unsupported*: needs an Environment
option C++ lacks. *platform*: depends on the platform (for example the C locale's ASCII
representation on Windows), so it matches on some systems and not others. *crash*: skipped because it hits undefined behaviour.

Two gaps account for most of the visible damage, because nearly every template prints
values or calls methods:

1. **Printing values** (0012, done): `True`/`False`, `2.0`, lists, tuples and dicts now
   print as Python does, and `None` prints as `None` now that it is told apart from
   undefined (0034).
2. **Expression grammar** (0013, 0014, done): literals, slices, `a < b < c`, `not in`,
   `is not`, `is divisibleby 3` and Jinja2's operator precedence all parse as in Jinja2.

Next come Python methods on values (0020, `s.strip()`, `d.items()`, used heavily by LLM
chat templates), arithmetic semantics (0015) and the missing filters and tests (0017,
0018).

The earlier audit probe (56/159 matching) understated parity: many of its empty outputs
came from printing lists and from `join` over numbers, which this corpus isolates.

## Tasks

| # | Gap | Priority | Cases |
|---|---|---|---|
| [0012](tasks/0012-python-value-stringification.md) | Print values the way Python `str()` does | high | done |
| [0013](tasks/0013-literal-syntax.md) | Literal syntax: `none`, numeric forms, dict and tuple literals | high | done |
| [0014](tasks/0014-operator-and-postfix-grammar.md) | Operator and postfix grammar: chained compare, `not in`, `is not`, slices | high | done |
| [0015](tasks/0015-arithmetic-and-logic-semantics.md) | Python arithmetic, comparison and `and`/`or` semantics | high | done |
| [0016](tasks/0016-strings-as-sequences.md) | Strings behave as sequences | high | done |
| [0017](tasks/0017-builtin-tests.md) | Complete the builtin tests | medium | done |
| [0018](tasks/0018-missing-builtin-filters.md) | Missing builtin filters (`string`, `safe`, `indent`, ...) | high | done |
| [0019](tasks/0019-filter-behaviour.md) | Filter behaviour divergences | medium | done |
| [0020](tasks/0020-python-methods-on-values.md) | Python methods on str, list and dict values | high | done |
| [0021](tasks/0021-loop-and-assignment-statements.md) | Loop controls, loop object, namespace, tuple assignment | high | done |
| [0022](tasks/0022-macro-call-semantics.md) | Macro call semantics | medium | done |
| [0023](tasks/0023-inheritance-and-import.md) | Template inheritance and import semantics | medium | done |
| [0024](tasks/0024-whitespace-and-newlines.md) | Trailing newline, `-` modifiers, newline normalisation | high | done |
| [0025](tasks/0025-autoescape.md) | Autoescape and Markup | medium | done |
| [0026](tasks/0026-undefined-semantics.md) | Undefined semantics and undefined policies | medium | done |
| [0027](tasks/0027-reject-invalid-templates.md) | Reject what Jinja2 rejects | medium | done |
| [0028](tasks/0028-delimiters-and-line-statements.md) | Custom delimiters, line statements | low | done |
| [0029](tasks/0029-i18n-extension.md) | i18n extension | low | done |
| [0030](tasks/0030-global-functions.md) | Global functions: `cycler`, `joiner`, `lipsum`, `range` | medium | done |
| [0031](tasks/0031-insertion-ordered-mappings.md) | Mappings keep insertion order | medium | done |
| [0032](tasks/0032-custom-filters-and-tests.md) | Register custom filters and tests | medium | done |
| [0033](tasks/0033-wide-string-parity.md) | Run the corpus through the wide-string API | low | done |
| [0034](tasks/0034-none-versus-undefined.md) | Tell `None` apart from undefined | high | done |
| [0036](tasks/0036-non-string-mapping-keys.md) | Mapping keys that are not strings | low | done |
| [0037](tasks/0037-sequence-protocol-follow-ups.md) | Sequence protocol follow-ups (non-ASCII sort, string self-subscript, `sum`, mapping `is sequence`, zero-width errors) | medium | done |
| [0038](tasks/0038-lexical-scoping-for-macros.md) | Lexical scoping for macros | medium | done |
| [0041](tasks/0041-string-literal-escapes.md) | String literal escape sequences (`\x`, `\u`, octal, `\N{}`, `\v`) | low | done |
| [0042](tasks/0042-loop-cycle-magic-number.md) | Global function follow-ups: `loop.cycle` is the integer 2, globals are maps | low | done |
| [0043](tasks/0043-ordered-valuesmap-2-0.md) | Insertion-ordered `ValuesMap` (2.0.0) | medium | done |
| [0044](tasks/0044-lstrip-blocks-leftovers.md) | `lstrip_blocks` and modifier leftovers | low | done |
| [0045](tasks/0045-ordering-none-and-undefined.md) | `sort`, `min` and `max` over `None`, undefined values or dicts | low | done |
| [0047](tasks/0047-none-leftovers.md) | None and undefined: JSON null, `Undefined` repr, string filters on None | medium | done |
| [0048](tasks/0048-filter-behaviour-leftovers.md) | Filter leftovers: Unicode case, HTML entities, big ints, unused JSON serializers | low | done |
| [0049](tasks/0049-aliasing-borrowed-containers.md) | Mutation follow-ups: aliases of context data, cycles, loops over changing lists | low | done |
| [0051](tasks/0051-markup-leftovers.md) | Markup leftovers: `~` under autoescape, Markup methods and repr, Markup from C++ | low | done |
| [0052](tasks/0052-undefined-in-filters.md) | Undefined in filters, tests and `range()`: what 0026 left behind | low | done |

Order: `python3 scripts/task_batches.py --area parity` groups the tasks into waves that
can run side by side (Oct 2026: 0012 0013 0016 0022 0033 → 0014 0018 0023 0024 0030 0031
→ 0015 0027 0034 → 0017 0019 0020 0028 → 0021 0025 0032 → 0026 0029). 0012 comes first
because it makes the remaining divergences readable: today a wrong filter and a wrong
repr look the same.

## Literals and keywords (`literals`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| Integers, floats, strings, `\n` `\r` `\t` escapes, unicode | ✅ | `int`, `float`, `string_*` | |
| `\xHH`, `\uHHHH`, octal, `\N{...}` and `\a` `\b` `\f` `\v` `\0` escapes | ✅ | `string_escape_hex_octal`, `string_escape_control`, `string_escape_named` | |
| `true`/`false`/`True`/`False` | ✅ parse; print as `True`/`False` | `bool_lower`, `bool_title` | |
| `none`/`None` | ✅ | `none_lower`, `none_title` | |
| `1_000`, `0x1F`, `0o17`, `0b101` | ✅ | `int_underscore`, `int_hex`, ... | |
| Exponent floats `1e3` | ✅ prints `1000.0` | `float_exponent` | |
| Integers beyond 64 bits | ✅ printed, compared and converted exactly; arithmetic past int64 is exact with a big-integer backend and raises without one (build option, see Big integers) | `int_big` | 0178 |
| Adjacent strings `'a' 'b'` | ✅ | `string_adjacent_concat` | |
| List literals, trailing comma | ✅ | `list_trailing_comma` | |
| Tuple literals `(1, 2)`, `(1,)`, `()` | ✅ | `tuple`, `tuple_single`, `tuple_empty` | |
| Dict literals `{'a': 1}`, `{key_expr: v}` | ✅ (`{'a'=1}` is rejected like Jinja2) | `dict`, `dict_expression_key`, `dict_nested` | |
| Non-string dict keys | ✅ | `dict_int_key` | |

## Printing values (`output`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| Strings, integers | ✅ | `string_var`, `int_var` | |
| `None` | ✅ prints `None`; undefined prints empty | `none_var`, `none_in_concat` | |
| Booleans | ✅ `True`/`False` | `true_var`, `bool_expr` | |
| Whole floats `3.0` | ✅ | `float_whole_var`, `float_division_whole` | |
| Float precision (`0.1 + 0.2`, `1/3`) | ✅ shortest round-trip repr, as Python | `float_repr_third`, `float_exponent_large`, `float_exponent_small` | |
| Lists, tuples, dicts (`[1, 2]`, `{'a': 1}`) | ✅ | `list_var`, `dict_var`, `nested_var` | |
| `range(3)` | ✅ `range(0, 3)` | `range_object` | |
| `~` with non-strings | ✅ | `bool_in_concat`, `list_in_concat` | |

## Operators (`operators`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| `+ - * / // % **` on integers | ✅ | `add`, `mul`, `floordiv`, `pow` | |
| `/` always returns float | ✅ | `div_exact` | |
| `//`, `%` with negatives floor (ints and floats) | ✅ | `floordiv_negative`, `mod_negative` | |
| `**` right-associative | ✅ | `pow_right_assoc` | |
| `**` with a negative base | 🟡 deliberate: `(-2) ** x` is the power of -2 (Jinja2's compiled code drops the parentheses of a folded constant and gives `-(2 ** x)`); a fractional power raises (Python gives a complex number) | `pow_folded_negative_base`, `pow_negative_base_fraction` | 0745 |
| Division by zero raises | ✅ | `div_by_zero`, `floordiv_by_zero`, `mod_by_zero` | |
| Big integers | 🟡 build option: exact with a backend (`-DJINJA2CPP_WITH_BIGINT=boost`, or `TemplateEnv::SetBigIntBackend`); the default build raises IntegerOutOfRange when arithmetic leaves int64 | `int_overflow_mul`, `int_big_pow` | 0178 |
| `str * int`, `int * str`, `bool` as an int (`1 + true`) | ✅ | `string_times`, `int_times_string`, `int_plus_bool` | |
| `list + list`, `list * int` | ✅ | `list_plus`, `list_times` | |
| Type errors raise (`str + int`, `1 < 'a'`, `x()` on a number) | ✅ | `string_plus_int`, `compare_mixed_types`, `errors.call_non_callable` | |
| `==`, `<` on numbers and strings | ✅ | `eq`, `lt_gt`, `compare_strings` | |
| `==`, `<` on lists, `==` on dicts | ✅ | `eq_list`, `compare_lists`, `eq_dict*` | |
| Chained comparison `a < b < c` | ✅ | `chained_compare*`, `chained_in` | |
| `in` on list/string | ✅ | `in_list`, `in_string` | |
| `in` on dict keys | ✅ | `in_dict` | |
| `not in` | ✅ | `not_in*` | |
| `and`/`or` return an operand | ✅ | `and_value`, `or_value`, `and_or_idiom` | |
| Short-circuit evaluation | ✅ | `and_short_circuit` | |
| Precedence: `not a == b`, `**` over unary minus and left-associative, `~` between `+` and `*` | ✅ | `not_precedence`, `pow_*`, `concat_precedence` | |
| Conditional expression, nested, no else | ✅ | `ternary*` | |
| Truthiness of `''`, `{}`, `None` | ✅ | `truthiness_*` | |
| Truthiness of floats (`0.0` falsy, `1.5` truthy) | ✅ | `truthiness_zero_float` | |

## Attributes and subscripts (`subscripts`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| `a.b`, `a['b']`, nested, variable keys | ✅ | `dot_attr`, `item_attr`, `nested_*` | |
| Negative index on lists and strings | ✅ | `index_negative`, `index_string_negative` | |
| String index counts code points, not bytes | ✅ | `sequences.utf8_index` | |
| Slices `[a:b:c]` on lists, tuples and strings; step 0 and non-integer bounds raise (a literal one that is printed, itself or through filters and tests, gives undefined as in Jinja2; one inside an operator or a statement raises, 0764) | ✅ | `slice_*` | 0747 |
| `l.0` | ✅ | `dot_index*` | |
| Subscript after a literal or call (`'abc'[0]`, `range(5)[2]`) | ✅ | `string_literal_index`, `subscript_on_call` | |
| Missing attribute of undefined raises | ✅ | `missing_nested_attr` | |

## Strings as sequences (`sequences`)

A string is a sequence of characters wherever Python iterates one: `for`, indexing
(negative too), `length`, `first`, `last`, `reverse`, `min`, `max`, `unique`, `join`,
`list`, `sort`, `map`, `select`/`reject`, `batch`, `slice`, and the `iterable` and
`sequence` tests. A character is a Unicode code point, as in Python: narrow strings are
read as UTF-8 and wide ones as UTF-16 or UTF-32 by the size of `wchar_t`, so `'héllo'|length`
is 5. Malformed UTF-8 does not fail; a stray continuation byte stays with the character
before it. `sort`, `min` and `max` order non-ASCII characters by code point, `s|sum` raises
and `mapping is sequence` is true, as in Python (`sequences.sort_utf8`, `sum_string`,
`mapping_is_sequence`).

## Methods on values (`methods`)

Python's builtin methods work on template values (task 0020, `src/value_methods.cpp`):
`str` (case, strip family, split/rsplit/splitlines, join, replace, startswith/endswith,
find/rfind/index/rindex, count, `format` with format specs, is* checks, zfill,
center/ljust/rjust, partition/rpartition, removeprefix/removesuffix) and `%` formatting,
`list` (index, count, append, extend, insert, pop, remove, reverse, clear, copy), `tuple` (index, count),
`dict` (keys, values, items, get, setdefault, update, pop, popitem, copy, clear),
`int.bit_length` and `float.is_integer`. `x.name` finds a method before a key and
`x['name']` a key before a method, as in Jinja2. Lists and dicts the template builds are
shared, so a mutation is seen through every name; a context list is copied on its first
mutation and stored back in its variable (the caller's data never changes).

Dict views are live views that print as `dict_keys([...])` and so on, mappings iterate in
insertion order, an alias of a context list sees later mutations, and a container stored in
itself prints `[...]`, all as in Python (`operators.dict_views_repr`, `methods.context_alias`,
`methods.alias_self_append`). The remaining differences are the deliberate lines in
`test/parity/divergences/` (dict walks that grow under a lazy filter, 0545).

## Tests (`tests`)

| Test | Status | Task |
|---|---|---|
| `defined`, `undefined`, `even`, `odd`, `lower`, `upper`, `mapping`, `number`, `string` | ✅ | |
| `divisibleby(n)`, `eq`, `ne`, `lt`, `le`, `gt`, `ge`, `in`, `sameas` with parentheses | ✅ | |
| ... the same with a space-separated argument (`is eq 3`) | ✅ | |
| `is not test` | ✅ | |
| `none`, `true`, `false` | ✅ | |
| `boolean`, `callable`, `escaped`, `filter`, `test`, `float`, `integer`, `sameas`, `divisibleby` (in `select`) | ✅ | |
| `iterable`, `sequence` on strings | ✅ | |
| Unknown test is a compile error (also in an uncalled macro; not in a branch never taken) | ✅ | |
| `x is odd and y` precedence | ✅ | |

## Filters (`filters`)

| Filter | Status | Notes | Task |
|---|---|---|---|
| `abs`, `capitalize`, `first`, `last`, `lower`, `upper`, `max`, `min`, `sum`, `wordcount`, `replace`, `map`, `select`, `reject`, `selectattr`, `rejectattr`, `unique`, `sort` (single attribute) | ✅ | | |
| Reusing a `select`/`reject`/`map`/`selectattr`/`rejectattr` result | 🟡 deliberate: the result can be iterated again; a Python generator is empty after the first pass | `select_single_pass` | 0101 |
| `attr` | ✅ attributes only; a reflected object's fields are attributes | `attr*` | |
| `batch`, `slice` | ✅ | `batch*`, `slice*` | |
| `center` | ✅ | `center*` | |
| `count` | ✅ alias of `length` | `count*` | |
| `default`/`d` | ✅ | `default*` | |
| `dictsort` | ✅ | `dictsort*` | |
| `escape` | ✅ | `escape` | |
| `e` | ✅ alias of `escape`; both convert non-strings with `str()` | `escape_alias`, `escape_non_string` | |
| `filesizeformat`, `indent`, `items`, `string`, `urlize` | ✅ | `filesizeformat*`, `indent*`, `items*`, `string*`, `urlize*` | |
| `safe`, `forceescape` | ✅ mark the result as Markup | `safe*`, `forceescape`, `autoescape.*` | |
| `float`, `int` | ✅ within the int64 range, Unicode digits and spaces as in Python; beyond int64 `int` gives the default (deliberate) | `float*`, `int*` | 0015 |
| `format` | ✅ printf-style only, as in Python (2.0 dropped the C++ `{}` syntax; use `'{}'.format(x)`) | `format_*` | |
| `groupby` | ✅; 🟡 deliberate: one NaN object used twice makes two groups (floats here have no identity) | `groupby*` | 0737 |
| `join` | ✅ numbers and other non-strings are converted with `str()` | `join_numbers` | |
| `length` | ✅ on strings (code points) and dicts | `length`, `sequences.utf8_length` | |
| `list` | ✅ on strings | `list_string` | |
| `pprint` | ✅ | `pprint`, `pprint_dict_literal` | |
| `random` | ➖ not compared (non-deterministic) | | |
| `reverse` | ✅ a string reverses into a string | `reverse_string`, `sequences.utf8_reverse` | |
| `round` | ✅ | `round*` | |
| `sort(attribute='a,b')`, dotted attributes | ✅ | `sort_multi_attribute`, `sort_dotted_attribute` | |
| `striptags` | ✅ | `striptags*` | |
| `title`, `upper`, `lower`, `capitalize` | ✅ Unicode case mapping | `title*`, `case_non_ascii` | |
| `tojson` | ✅ | `tojson*` | |
| `trim(chars)` | ✅ | `trim*` | |
| `truncate` | ✅ | `truncate*` | |
| `urlencode` | ✅ | `urlencode*` | |
| `wordwrap` | ✅ port of `textwrap.wrap` (hyphens, em-dashes, `splitlines` boundaries, Unicode `\w`/`\d`/`strip()` classes); `width <= 0` returns the input instead of raising | `wordwrap*`, `sequences.wordwrap_*` | 0037 |
| `xmlattr` | ✅ | `xmlattr*` | |
| Unknown filter is an error; in a branch never taken it is not | ✅ | `unknown_filter*` | |

C++-only filters (`camelize`, `underscorize`, `escapecpp`, `toyaml`, `applymacro`; see
[cpp-only-filters.md](cpp-only-filters.md)) and the `startsWith` test are deliberate
extensions; Jinja2 rejects them. `toxml` was removed in 2.0 and is an unknown filter, as in
Jinja2 (0233).

## Statements (`statements`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| `for` with `else`, filter, unpacking, nesting, `range`, strings | ✅ | `for*` | |
| Iterating a dict | ✅ insertion order | `for_dict_literal_order`, `macro_kwargs_order`, `for_dict_keys` | |
| `for (a, b) in`, `for x in 1, 2`, nested targets `for (a, b), c in` | ✅ | `for_unpack_parens`, `for_implicit_tuple`, `for_nested_target*` | |
| `loop.index/index0/first/last/length/cycle/previtem/nextitem` | ✅ | `loop_*` | |
| `loop.revindex/revindex0`, `loop.changed`, `loop.depth` | ✅ | `loop_revindex*`, `loop_changed*`, `loop_depth*` | |
| Recursive loops | ✅ | `loop_recursive*` | |
| `break`/`continue` (`Settings::Extensions::loopControls`) | ✅ | `break*`, `continue*` | |
| Loop scoping of `set` | ✅ | `loop_set_scope` | |
| `if`/`elif`/`else` | ✅ | `if_*` | |
| `set`, block `set`, `set` with filter | ✅ | `set*` | |
| `set a, b = ...`, `set (a, b), c = ...` | ✅ | `set_multiple`, `set_unpack_list`, `set_nested_target` | |
| `namespace()` and `set ns.attr` | ✅ | `namespace*` | |
| `namespace()` as an opaque object (not a mapping, not iterable, printed `<Namespace ...>`) | ✅ | `namespace_is_mapping`, `namespace_iterate`, `namespace_print` | |
| `with` | ✅ | `with*` | |
| Macros: defaults, keywords, `varargs`, `kwargs`, `caller`, recursion | ✅ | `macro*`, `caller*` | |
| Argument validation (too many, unknown keyword, unused `caller`) | ✅ | `macro_too_many_args`, `caller_not_used` | |
| Defaults that name an argument see it; others use the definition scope | ✅ | `macro_default_refers_arg`, `macro_default_lexical`, `import_macro_default` | |
| `macro.name`, `macro.arguments`, `catch_kwargs`, `catch_varargs`, `caller` | ✅ | `macro_name`, `macro_catch_flags`, `caller_attributes` | |
| Names in a macro resolve where it is defined; defaults see later reassignments | ✅ | `macro_body_lexical_scope`, `macro_default_reassigned_global` | |
| `filter` blocks, `raw`, comments | ✅ | `filter_block*`, `raw` | |
| `include ... without context` in a block `set`, a `filter` block or a macro | 🟡 deliberate: the text goes where the tag is, as with context; Jinja2 writes it straight to the template's output, past the body around it | `include_without_context_in_*` | 0736 |
| `do` | ✅ | `do` | |
| `autoescape` block | ✅ | `autoescape_block*`, `autoescape.block_*` | |

## Template composition (`loader`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| `include`: context, `without context`, `ignore missing`, lists, variables | ✅ | `include*` | |
| `import ... as`, `from ... import [as]` | ✅ | `import_as`, `from_import*` | |
| Import context rules | ✅ | `import_no_context`, `import_with_context` | |
| Importing `_private` names is an error | ✅ | `from_import_private` | |
| `extends`, `super()`, two levels | ✅ | `extends*` | |
| `super()` across three levels | ✅ | `extends_super_chain` | |
| `extends` with a variable or inside `if`; output after `extends` dropped | ✅ | `extends_variable`, `extends_conditional*`, `extends_output_before_kept` | |
| `block ... scoped` | ✅ | `block_scoped*` | |
| Unscoped blocks do not see loop variables | ✅ | `block_unscoped_loop_var`, `block_sees_top_level_set` | |
| `required` blocks | ✅ | `block_required*`, `block_scoped_required` | |
| `self.blockname()` | ✅ | `block_self*` | |
| Invalid structure (`endblock b`, duplicate block, double `extends`, `extends` in a loop) | ✅ rejected | `block_end_name_mismatch`, `block_*duplicate`, `extends_twice*`, `extends_in_for` | |

## Global functions (`globals`)

| Function | Status | Task |
|---|---|---|
| `range(stop)`, `range(start, stop[, step])` | ✅ | |
| `dict(...)` | ✅ | |
| `range(stop)`, `range(start, stop[, step])`, negative steps | ✅ | |
| `cycler`, `joiner` | ✅ | |
| `cycler`/`joiner` objects test as neither mapping nor iterable | ✅ | |
| `lipsum` | ✅ same shape (the text is random in Jinja2 too) | |
| Calling an integer inside a loop is a `TypeError` (`2` is not `loop.cycle`) | ✅ | |
| `range` argument types (`1.5`, strings and `none` raise; `true` is 1) | ✅ | |
| `namespace` | ✅ an opaque object | |

## Whitespace control (`whitespace`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| `-` and `+` modifiers on tags, expressions, comments | ✅ | `*_minus`, `plus_*` | |
| `-` stripping across several newlines | ✅ | `minus_strips_newlines`, `expr_minus_strips_newlines` | |
| `trim_blocks`, `lstrip_blocks`, both (`trim_blocks` removes only a newline right after the tag) | ✅ | `trim_blocks*`, `lstrip_blocks*`, `both` | |
| Single trailing newline removed (`keep_trailing_newline=False`) | ✅ | `trailing_newline_*`, `only_newline` | |
| `keep_trailing_newline` option (`Settings::keepTrailingNewline`) | ✅ | `keep_trailing_newline*` | |
| `trim_blocks` inside `raw`, modifiers on `raw` | ✅ | `raw_trim_blocks`, `raw_minus_and_trim_blocks`, `raw_plus_lstrip`, `raw_body_starts_with_modifier` | |
| `lstrip_blocks` keeps trailing and mid-line whitespace, `{% raw +%}` rejected | ✅ | `lstrip_*`, `raw_plus_close_rejected` | |
| Unicode whitespace after `-` | ✅ | `minus_strips_unicode_space` | |
| `\r\n` and `\r` normalised to `newline_sequence` (`Settings::newlineSequence`), in text, string literals and the default `wordwrap` separator | ✅ | `crlf_*`, `cr_text`, `newline_sequence*` | |

## Autoescape (`autoescape`)

Off by default in both engines. Since 0025 Jinja2Cpp has `Settings::autoescape`, the
`{% autoescape %}` block and Markup: a string value carries a markup flag that `safe`,
`escape`, `forceescape`, `tojson`, macros and block `set` set, that the `escaped` test reads,
and that `+`, `%`, `format`, `join`, `replace` and the case and padding filters follow as
Markup does. Blocks, includes and macro bodies escape as where they are defined. String methods on
Markup, `truncate` and the `Markup('...')` repr follow Python too (`autoescape.markup_*`).

## Undefined values (`undefined`)

| Feature | Status | Evidence | Task |
|---|---|---|---|
| Printing, iterating, concatenating, testing undefined | ✅ | `print`, `iterate_undefined`, `undefined_in_concat` | |
| Attribute/item/call/arithmetic on undefined raises | ✅ | `attr_of_undefined`, `call_undefined`, `undefined_plus` | |
| `undefined|length` is `0`, `undefined|list` is `[]` | ✅ | `length_undefined`, `undefined_list_filter`, `undefined_sum_first` | |
| `StrictUndefined`, `ChainableUndefined`, `DebugUndefined` | ✅ `Settings::undefinedPolicy` | `strict_*`, `chainable_*`, `debug_*` | |

## Errors (`errors`)

Jinja2Cpp rejects what Jinja2 rejects across the 129 cases of the `errors` area (unclosed
blocks, expressions and comments, `else` after `else`, `set` without a value, double
`extends`, unpacking count mismatches, invalid filter arguments, unknown tests and filters).
Only the fact of an error is compared, not the message or the line.

## Environment options and extensions (`options`)

| Option / extension | Status | Task |
|---|---|---|
| `trim_blocks`, `lstrip_blocks` | ✅ | |
| `keep_trailing_newline`, `newline_sequence` | ✅ | |
| `autoescape` | ✅ bool (`Settings::autoescape`) or by template name (`Settings::autoescapeSelector`, `SelectAutoescape`) | 0051, 0181 |
| `undefined` | ✅ `Settings::undefinedPolicy` (see Undefined values) | |
| `block_/variable_/comment_start_string` and `_end_string` | ✅ | |
| `line_statement_prefix`, `line_comment_prefix` | ✅ | |
| `jinja2.ext.do` | ✅ | |
| `jinja2.ext.loopcontrols` | ✅ (`Settings::Extensions::loopControls`) | |
| `jinja2.ext.i18n` (`trans`, `gettext`, `_`) | ✅ newstyle (`Settings::Extensions::i18n`, `TemplateEnv::InstallGettextCallables`); no `ext.i18n.trimmed` policy | |
| `jinja2.ext.debug` | ➖ `{% debug %}` is not implemented, deliberately: its `pprint` output lists Python's builtin filter and test tables and its own context order, so no corpus case can pin it and a port could not match it byte for byte (0589, [release notes](release-2.0.md)) | |

## API level (not corpus-checked)

| Jinja2 feature | Jinja2Cpp | Status | Task |
|---|---|---|---|
| `DictLoader`, `FileSystemLoader`, `PrefixLoader` | `MemoryFileSystem`, `RealFileSystem`, `AddFilesystemHandler(prefix, ...)` | ✅ | |
| `ChoiceLoader` | several handlers on one prefix: tried in registration order, the first that opens the name wins; a cached template stays with the handler that loaded it, as in Jinja2 (`FilesystemHandlerTest.SeveralHandlers*`) | ✅ | |
| `FunctionLoader`, `PackageLoader` | custom `IFilesystemHandler` | ➖ | |
| `env.globals` | `AddGlobal`/`RemoveGlobal` | ✅ | |
| `env.from_string` | `TemplateEnv::FromString` | ✅ | |
| `env.filters[...]`, `env.tests[...]` | `AddFilter`/`AddTest` (bound when a template loads, replace builtins); corpus area `custom` | ✅ | |
| `finalize` | `Settings::finalize`; corpus area `custom` | ✅ | |
| Template cache, `auto_reload` | `cacheSize`, `autoReload`, `templateLookup` | ✅ | Jinja2 looks a template up on every `include`/`extends`/`import`; the default `TemplateLookup::OncePerRender` does it once per name per render, `EveryUse` matches Jinja2 |
| `Template.generate`/`stream` | `Render(std::ostream&)` | ✅ | |
| `Template.module`, `make_module` | `Template::MakeModule(params)`: `exports` (macros as `UserCallable`s that run in the module) and `body`; a module per call, values copied | ✅ | 0284; gaps 0299, 0300 |
| `jinja2.meta.find_undeclared_variables` | `Template::FindUndeclaredVariables` (sorted names; `GetMetadata` reads the C++-specific `meta` block) | ✅ | 0236 |
| Sandbox | ➖ templates reach only what the host passes; `Settings::Limits`/`UntrustedSettings()` and `ConfinedFileSystem` for templates users write, per the [trust model](security.md) | ➖ | 0224 |
| Async rendering | ➖ | ➖ | |
| Wide strings | `TemplateW`; the corpus runs every case through it too (`ParityWide`), with narrow/wide conversion by a built-in UTF-8 codec, independent of the C locale | ✅ | 0035 |
| Error position (file, line, column) | `ErrorInfo` | ✅ messages differ from Jinja2 | |

## Oracle pin

Python Jinja2 at one pinned pair is the oracle; Jinja2Cpp 2.0 follows exactly that pair
(decision D7 in [release-2.0.md](release-2.0.md), task 0186). The pair is stated once per
file and every consumer reads it from there:

| What | Pinned in | Read by |
|---|---|---|
| Python minor version (3.12, Unicode 15.0) | `.python-version` | the five workflows through `python-version-file`; `scripts/gen_unicode_printable.py` and `gen_unicode_names.py` (`ORACLE_PYTHON`); `JINJA2CPP_ORACLE_PYTHON` in `jinja2cpp/version.h`; `sbom/components.json` evidence |
| Jinja2 (3.1.6) and MarkupSafe (3.0.4) | `test/parity/requirements.txt` | `test/parity/generate.py`; `JINJA2CPP_ORACLE_JINJA2` in `jinja2cpp/version.h`; the workflows' `pip install -r` |

`jinja2cpp/version.h` exposes `JINJA2CPP_ORACLE_PYTHON` (`"3.12"`) and `JINJA2CPP_ORACLE_JINJA2`
(`"3.1.6"`) as string macros, so a consumer can see which Python and Jinja2 the build
matches. They carry no ABI.

Policy: one pair per release, moved deliberately and never by a dependency bot. The
generated Unicode headers in `src/` and the checked-in `expected/` files are tied to the
pair and checked in CI (`gen_*.py --check`, `generate.py --check`), so a half-done bump
fails. A pair may be newer than the one a user has installed; a user who wants to know how
Jinja2Cpp compares with another Jinja2 uses the oracle selection of task 0186 (phase 1),
not a different build of the library.

Bump checklist (one PR):

1. Edit `.python-version` and/or `test/parity/requirements.in`, then run `scripts/lock_requirements.sh`.
2. Regenerate the tables with that Python: `python3 scripts/gen_unicode_printable.py > src/unicode_printable.h`
   and the other `scripts/gen_*.py` (each refuses a Python that is not the pinned one).
3. Regenerate the expectations: `python3 test/parity/generate.py`, review the diff case by case.
4. Rebuild and run `ctest -R parity`; a case that now differs is either fixed or listed in
   `test/parity/divergences/<area>.txt` with its task.
5. `python3 scripts/sbom.py` (versions in `sbom/components.json`), then `python3 scripts/sbom.py --check`.
6. Update the pair named in `docs/release-2.0.md` (D7) and this section.

## Keeping this map current

When a PR fixes a divergence, the parity suite fails until the case's line is removed
from `test/parity/divergences/<area>.txt`. Update the affected feature rows here in the
same PR; `python3 scripts/check_parity_rows.py` (run in the format-check workflow) fails a
❌/🟡 row that cites no open task and no divergence line. The summary table and the corpus size above are a snapshot that parity PRs leave
alone: the integration branch that lands a wave regenerates them with
`python3 test/parity/generate.py --report`, so parallel PRs do not conflict on them. New gaps found
later get a corpus case first, then a row here.
