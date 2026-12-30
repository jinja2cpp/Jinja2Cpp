---
status: done
priority: low
area: perf
depends: [0727]
touches: [include/jinja2cpp/json_adapter.h, bindings/nlohmann_json/include/jinja2cpp/binding/nlohmann_json.h, src/internal_value.cpp, src/internal_value.h]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1234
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

**Outcome.** The document's view indexes its large objects. `JsonTraits` has a new optional member, `MemberAt(node, i)`,
which a library gives when its `Find` scans; `ordered_json` has it. Once lookups in an object of 64 members or more have
read its members 8 times over, their positions are sorted by key (4 bytes each). The indexes belong to the value
`Reflect` returned, and every view read from it shares them: what they hold is bounded by the document, not by what a
template reads or keeps (an index in each view was not, and `maxRenderMemory` does not count them). An index holds no
value and no key: each answer is read from the document, and a key it misses is looked up with `Find` again, because a
borrowed document may have changed. No pairwise comparison of two mappings was needed: `==` looks up through the index.

Threads share the indexes without a lock. What is published is only added to and is freed with the last view, so there is
no eviction; the bounds are 1024 indexed objects for each value, and 8 new indexes for an object that keeps changing. A
mutex with four slots was tried first: four threads reading one document then took 15 times as long, and a template could
have an index dropped and sorted again over and over.

Three more costs went: `CallMapView` has a `GetItems` of one walk; reading a nested object no longer asks it for a member
called `value()` (`ResolveMapCallOperator`), which made `o.m[a]` quadratic by itself; and reading a scalar no longer
copies the document's owner, whose count all threads write.

Instructions per render over bound data (GCC 13, Release, keys in random order):

| Template | N = 2,000 | N = 4,000 |
|---|---:|---:|
| `{% for a in m %}{{ m[a] }}{% endfor %}` | 4.1M | 8.5M |
| `{% for a in m\|sort %}{{ m[a] }}{% endfor %}` | 18.2M | 40.0M |
| `{{ m == m2 }}`, the keys in the same or in reverse order | 4.9M | 10.4M |
| `{% for a in o.m %}{{ o.m[a] }}{% endfor %}` | 6.9M | 14.1M |

What still scans, and is documented at `JsonTraits`: a lookup of an absent key, and large objects past the 1024th. As
before, `maxRenderSteps` bounds a loop of them. The `Render/*` cases over bound data take 0.3-1.9% fewer instructions than
before (`tuple_ops` +0.05%, `dict_ops` -27%) with the same allocations.

One workload pays: a list of 1,000 records of 64-100 members, each read three times through a value reflected anew for
every render, takes 3-5% more instructions when the members are near the front and 10-15% more when they are in the
middle, as each record's scans are counted. Records under 64 members are not counted.

A host callable that reflects one document anew for each call gives each value indexes of its own, and a template can
keep them all; the documentation of `JsonTraits` asks for one shared value.
