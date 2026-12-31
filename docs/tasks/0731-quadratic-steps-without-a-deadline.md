---
status: in-progress
priority: medium
area: perf
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1237
depends: [0282]
touches: [src/text_search.h, src/string_converter_filter.cpp, src/name_resolver.cpp, include/jinja2cpp/template_env.h]
---
# Single steps that take quadratic time where the host sets no `maxRenderTime`

**Problem.** Since 0282 a render with `maxRenderTime` stops inside a long step, but `UntrustedLimits()` sets no time
limit and `maxRenderSteps` counts such a step as one. With its `maxSequenceSize` of 2^20 characters these still take
quadratic time in one step (measured without a sequence limit: each ran longer than 6 s on 4 to 8 million characters):

1. A substring search: `'a' * n ~ 'b'` in `'a' * 2n`, by `in`, `find`, `rfind`, `count`, `replace`, `split`,
   `partition` and the `replace` filter. `std::basic_string_view::find` compares each start position anew. CPython
   switches to its two-way search for long needles, which is linear. `src/text_search.h` is the one place to put it.
2. `striptags` of `'<b>x' * n`: each comment or tag taken out moves the rest of the string.
3. `urlize` of a long run of brackets: each bracket trimmed from the end of a word counts the brackets of the word
   again.
4. A comparison of two lists that hold one long string many times: `[s] * n == [t] * n`. Python compares by identity
   first and is as slow for equal strings that are two objects, so this one may stay.

Load has a quadratic walk too, reachable only with `maxBlockNesting` 0 (or a value in the thousands): a name is looked
for in each scope open around it, 20,000 nested `for` tags take 1.3 s (`NameResolver::Find`; `AddAliases` and
`MakeEntryBinding` for macros and `with`). Another is on the error path and needs no setting: each wrong or unknown tag
builds its message from all the open statements (`UnknownTagMessage`) and the parse goes on, so 80,000 `elif` with as many
`{% endfor %}` after them take 53 s to fail.

**Proposal.** Items 1 to 3 as linear algorithms, checked against Python on random inputs. Decide whether
`UntrustedLimits()` should set a time limit by default: it has none because Python's sandbox has none to copy.

**Built.** Items 1 to 3 in one pass each. `FindText` and `RfindText` look for the first 32 characters of a needle and
change to the two-way search once the comparisons of the rest cost more than the characters passed; `striptags` moves
each part of the text once; `urlize` keeps places in the word. One more came up in a sweep of some 80 filters and
methods with 2^16 and 2^18 characters: `strip`, `lstrip`, `rstrip` and `trim` with a long set of characters looked
through the set for each character (hours at 2^20). A wrong tag's message goes from open statement to open statement,
past a chain of `elif` in one step. Kept as they are: item 4; `NameResolver`'s walk, which the default
`maxBlockNesting` bounds and `template_env.h` names; `sum(start=[])`, filed as
[0740](0740-sum-of-lists-is-quadratic.md).

**Time limit.** `UntrustedLimits()` sets `maxRenderTime` to 30 seconds (Ruslan, 2026-12-30). Linear steps do not bound
a render: 100,000 rounds of `upper` on 2^20 characters took 16 s and a few percent of the 10^7 steps, and slower
filters could take hours. The limit counts host callables and suspended renders, so it is a wide one. It costs 1.2% to
4.0% more instructions in three small loops.

**Acceptance.** The time of each of items 1 to 3 grows linearly from 2^18 to 2^20 characters (a
`LimitsScalingTest` row each; the rows measure 2^16 and 2^18, where the caches add less noise), the parity corpus is unchanged, and `bench/count.py` shows no loss on the short strings
the benchmarks use.

**Found by.** The measurements of 0282.
