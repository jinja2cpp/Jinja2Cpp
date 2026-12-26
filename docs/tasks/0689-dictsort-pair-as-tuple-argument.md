---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1159
priority: low
area: parity
depends: []
touches: [src/python_format.cpp, src/string_converter_filter.cpp, src/value_methods.cpp, src/filters.cpp#Reverse]
shares: [test/parity/cases/filters.py, test/parity/divergences/filters.txt]
---
# A dictsort pair is no tuple to the consumers that take one by `AsList`

**Problem.** Found by the batch 28 P verifier (0673). A dictsort pair is a `KeyValuePair`, not a list, and several
consumers that accept a tuple look for one with `AsList` or `IsTuple` and miss it, where Python sees a tuple:

| Template (`p` from `{...}\|dictsort`) | Python | Jinja2C++ | Site |
|---|---|---|---|
| `'%s=%s' % p` | `a=1` | not enough arguments | `python_format.cpp` about 560 |
| `p\|truncate(3)` | `('a', 1)` | no len() | `string_converter_filter.cpp` about 1914 |
| `'hello'.startswith(p)`, `endswith` | True | not tuple | `value_methods.cpp` about 700 |
| `p\|urlencode` | error | renders | `string_converter_filter.cpp` about 1669 |
| `p\|reverse` | a reversed object | `dict_reversekeyiterator` | `filters.cpp` about 1177 |
| `urlize(extra_schemes=p)`, `'abc'.translate(p)` | Python's | error | `string_converter_filter.cpp` about 2070, `value_methods.cpp` about 1051 |

Pinned by `filters.dictsort_pair_percent_format`, `filters.dictsort_pair_truncate` and
`filters.dictsort_pair_startswith` (filters divergences).

**Approach.** One helper that gives the items of a list or a pair (the `KeyValuePair` branch `AssignTo` already has),
used at each site; or make a dictsort pair the two-item tuple 0673 asks for, if that lands first.

**Done when.** The three divergence lines are gone and the other rows above match Python, in narrow and wide paths.
