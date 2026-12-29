---
status: open
priority: low
area: perf
depends: [0727]
touches: [include/jinja2cpp/json_adapter.h, src/value_visitors.h, src/internal_value.cpp#CallMapView]
---
# Lookups by key in a bound `ordered_json` object scan its members

**Problem.** `nlohmann::ordered_json` keeps an object's members in a vector, so finding a key reads them one by one. Since
0727 everything that reads all pairs (`items()`, `values()`, `dictsort`, `tojson`, printing, a copy) walks the members
once. What asks for each key in turn is still quadratic over data bound with `jinja2::Reflect`
(`bench/count.py --data reflect`, an object of N integers, GCC 13, Release):

| Template | N = 2,000 | N = 4,000 |
|---|---:|---:|
| `{% for a in m %}{{ m[a] }}{% endfor %}` | 79M instructions | 307M |
| `{{ m == m2 }}` | 151M | 594M |

The first counts render steps, so `maxRenderSteps` bounds it; the second is one step. A third case is a host callable that
reads bound data it was given while a template module's macro runs: the view it gets (`CallMapView`) has no `GetItems` of
its own, so `GenericMap::GetItems` asks it for each key.

**Proposal.** Compare two mappings that list their keys in one order pair by pair, and look up only from the first
difference. For the lookups, let the adapter build an index of a large object on its first lookups: a view is shared by
concurrent renders, so the index needs its own synchronisation, and a borrowed document may change between renders. Give
`CallMapView` a `GetItems` that hands on the host's (with 0422, which edits the same views). Converting the document
with `jinja2::ToValue` avoids all of it today; say so in the binding's documentation if the index is not worth its cost.

**Done when.** Doubling N about doubles each case, or the documentation says which stay quadratic and why.
