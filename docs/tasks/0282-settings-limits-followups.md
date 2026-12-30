---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1227
priority: low
area: api
depends: [0262]
touches: [src/recursion_guard.h, src/recursion_guard.cpp, src/template_parser.cpp, src/filters.cpp, docs/tasks/0118-parse-tree-arena.md, docs/tasks/0152-expression-precedence-descent.md, docs/design/0117-name-slots-plan.md]
---
# `Settings::Limits` follow-ups (0262 leftovers)

Found while `Settings::Limits` was built and verified (0262). None is in its scope. Memory bounds
(operations that grow strings or lists without checking `maxSequenceSize`, captured output) are
0263's work and not repeated here.

1. **One step may overrun `maxRenderTime`.** The clock is polled every 16 steps, after host
   callables and at render end, but nothing interrupts a step. A filter over a string near the
   2^26 cap runs for seconds in an ASan build. Long filters (`replace`, `upper`, `center`,
   `wordwrap`, ...) could count their work in steps, or poll the clock every N characters, while a
   render with limits runs.
2. **`maxBlockNesting = 0` parses deep nesting in quadratic time.** Without a block limit, the
   stack check is the only bound, and the 0262 verifier saw parse time grow with the square of the
   depth. Find the walk that causes it and make it incremental, or document 0 as "trusted input
   only".
3. **The depth counters are per thread.** A nested render started from a host callable gets its own
   `maxRenderDepth` budget but shares the thread's stack check with the outer render, so the inner
   render can fail with `RecursionLimitExceeded` before its own limit. Decide whether that is the
   contract (the stack is real) and document it in `template_env.h`.
4. **Stale names in docs.** `docs/tasks/0118`, `docs/tasks/0152` and
   `docs/design/0117-name-slots-plan.md` still name `MaxExpressionOperators`, `MaxExpressionDepth`
   and `MaxRenderDepth`, which 0262 replaced with `Settings::Limits` fields.

**Trust model.** When this lands, update its entry under Known gaps in [docs/security.md](../security.md) (0224).

**What was done.**

1. An operation counts its work where it does it, about a unit per character or item (`CountWork` and, for tight loops,
   `WorkMeter` in `src/recursion_guard.h`), and a render with a deadline reads the clock once per 4096 units. The work
   is no step: `maxRenderSteps` keeps its meaning. Substring searches run in slices under a deadline
   (`src/text_search.h`), as the standard one is quadratic at worst. What outlives the render (the template cache, the
   snapshot of the globals) is not cut short. Under a limit of 20 ms, 269 templates with one long step each stop within
   about 140 ms; of the first 115, 26 ran longer than 6 s before. What still runs to its end is one bulk copy or encoding
   conversion of a value, the freeing of the values and host code: with strings near the built-in cap, up to about a
   second, the wide templates last.
2. Each tag walked all the open ones, in several places, and `elif` the branches before it, also with the default
   limits: 20,000 `elif` tags took 0.4 s to load, and 20,000 nested `if`/`else` 4.6 s. Each open statement now keeps
   what a tag asks about those around it. What is left with `maxBlockNesting` 0 is the name lookup through every scope
   open around a name, so `template_env.h` documents 0 as for trusted templates.
3. The shared stack check is the contract, as the stack is real: documented at `maxRenderDepth`.
4. The three documents name the `Settings::Limits` fields.

Steps that take quadratic time without a deadline are [0731](0731-quadratic-steps-without-a-deadline.md).
