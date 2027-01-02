# Task registry

Work items for Jinja2C++ that are bigger than a single PR or need a decision first:
audit findings, strategic directions and follow-ups. One file per task, so a task can
be read, linked and edited without merge conflicts on a shared list.

## Conventions

- File name: `NNNN-short-slug.md`, numbered in order of filing. Numbers are never reused.
- Front matter keys:
  - `status`: `open` | `in-progress` | `blocked` | `done` | `dropped`
  - `priority`: `high` | `medium` | `low`
  - `area`: `parity`, `robustness`, `ci`, `build`, `style`, `agents`, `standards`, `release`, `perf`
  - `depends`: list of task numbers, optional
  - `touches`: paths the work will edit, as a list of globs relative to the repo root
    (`src/filters.cpp`, `test/parity/`, `.github/workflows/*.yml`, `include/**`); a
    trailing `/` means the whole directory. Optional, but a task without it is assumed
    to touch everything and is never scheduled alongside another one.
    `path#region` names one part of a file (`src/value_visitors.h#ValueRenderer`,
    `src/template_parser.cpp#splitter`); it conflicts with the same region or the whole
    file, not with other regions of that file.
  - `shares`: files the task edits only in its own places (its own functions, an
    appended table row, a new `Settings` field). Overlaps through `shares` do not keep
    tasks apart: git merges them, and the PR that merges second brings master in first.
    Put a file under `touches` when the task restructures it or edits code another task
    also edits.
  - `pr`/`issues`: links, optional
- Body: **Problem** (the contradiction: what pulls against what), **Proposal** (how to
  resolve it), **Done when** (a check someone else can run), **Next** (what the
  resolution is expected to surface; optional).
- Close a task by setting `status: done` and linking the PR; keep the file. The PR that
  finishes a task sets `done` itself. When a PR leaves it `in-progress` (it lands through a
  train, or its owner waits for the merge), the merge steward sets `status: done` and the
  `pr` link in the train or index-sync commit for every task that PR's description says it
  closes, so that a merged task never stays `in-progress`.
- The index table at the end of this file is generated from the task files by
  `scripts/task_index.py` (title from the `# ` heading, the rest from front matter). PRs
  never edit its rows; the merge steward runs the script after each merge batch.
- A task that turns into a concrete bug can also get a GitHub issue; link it under `issues`.

Example front matter:

```yaml
---
status: open
priority: high
area: robustness
depends: [0002]
touches: [test/fuzz/, CMakeLists.txt, .github/workflows/fuzz.yml]
---
```

To list open tasks: `grep -l 'status: open' docs/tasks/0*.md`.

To see which active tasks can run at the same time (one project thread each, see
"Batching work" in `CLAUDE.md`): `python3 scripts/task_batches.py` (`--area parity` for
one area). It groups tasks into waves whose `touches` do not overlap and whose `depends`
are met, highest priority first, and lists the overlapping pairs with the shared paths. `touches` is a plan, not a contract: when a
PR turns out to edit more, update the task file in that PR.

Parity tasks (0012 onwards) come from the differential corpus; [docs/parity.md](../parity.md)
maps them by feature area and suggests an order.
Every parity PR deletes its own lines from `test/parity/divergences/<area>.txt` and edits
its own feature rows in `docs/parity.md`; those shared files are left out of `touches`.
The summary table and the corpus size in `docs/parity.md` are not edited by parity PRs.
Two PRs that are each green can still be red together (one fixes the parser, the other
the printer, and a case listed under one of them now matches), so a wave of parity PRs
lands through one integration branch: each PR stays on its own base, and once all are
final they are merged together, the corpus is re-run with
`test/parity/update_divergences.py`, the summary is regenerated, and one CI run
validates the lot (docs/tasks/0040).
Unit tests that encode old behaviour are updated by the task that changes it; such
files go under `touches` (0012 and 0024 each rewrite about a hundred rows).

## Index

| # | Task | Area | Priority | Status |
|---|---|---|---|---|
| [0001](0001-python-parity-corpus.md) | Differential parity corpus against Python Jinja2 | parity | high | done |
| [0002](0002-reflect-nlohmann-array-segfault.md) | Segfault iterating arrays reflected from `nlohmann::json` | robustness | high | done |
| [0003](0003-fuzzing.md) | Continuous fuzzing of lexer/parser/evaluator | robustness | high | done |
| [0004](0004-agent-roles.md) | Agent roles with per-role model and effort | agents | high | done |
| [0005](0005-ci-matrix-by-standard.md) | CI matrix organised by C++ standard, pairwise-sparse | ci | high | done |
| [0006](0006-conan-ci-and-releases.md) | Conan package in CI and resumed releases | release | high | in-progress |
| [0007](0007-cxx23-support.md) | C++23 support | standards | medium | done |
| [0008](0008-cxx-standard-floor.md) | Decide the minimum supported C++ standard | standards | medium | done |
| [0009](0009-clang-format-convergence.md) | Converge the tree on one clang-format style | style | medium | done |
| [0010](0010-coverage-gate.md) | Coverage as a gate, not a number | ci | medium | done |
| [0011](0011-performance-baseline.md) | Re-enable performance tests and track a baseline | perf | high | done |
| [0012](0012-python-value-stringification.md) | Print values the way Python `str()` does | parity | high | done |
| [0013](0013-literal-syntax.md) | Literal syntax: `none`, numeric forms, dict and tuple literals | parity | high | done |
| [0014](0014-operator-and-postfix-grammar.md) | Operator and postfix grammar | parity | high | done |
| [0015](0015-arithmetic-and-logic-semantics.md) | Python arithmetic, comparison and `and`/`or` semantics | parity | high | done |
| [0016](0016-strings-as-sequences.md) | Strings behave as sequences | parity | high | done |
| [0017](0017-builtin-tests.md) | Complete the builtin tests | parity | medium | done |
| [0018](0018-missing-builtin-filters.md) | Missing builtin filters | parity | high | done |
| [0019](0019-filter-behaviour.md) | Filter behaviour divergences | parity | medium | done |
| [0020](0020-python-methods-on-values.md) | Python methods on str, list and dict values | parity | high | done |
| [0021](0021-loop-and-assignment-statements.md) | Loop controls, loop object, namespace, tuple assignment | parity | high | done |
| [0022](0022-macro-call-semantics.md) | Macro call semantics | parity | medium | done |
| [0023](0023-inheritance-and-import.md) | Template inheritance and import semantics | parity | medium | done |
| [0024](0024-whitespace-and-newlines.md) | Trailing newline, `-` modifiers, newline normalisation | parity | high | done |
| [0025](0025-autoescape.md) | Autoescape and Markup | parity | medium | done |
| [0026](0026-undefined-semantics.md) | Undefined semantics and undefined policies | parity | medium | done |
| [0027](0027-reject-invalid-templates.md) | Reject what Jinja2 rejects | parity | medium | done |
| [0028](0028-delimiters-and-line-statements.md) | Custom delimiters, line statements | parity | low | done |
| [0029](0029-i18n-extension.md) | i18n extension | parity | low | done |
| [0030](0030-global-functions.md) | Global functions: `cycler`, `joiner`, `lipsum`, `range` | parity | medium | done |
| [0031](0031-insertion-ordered-mappings.md) | Mappings keep insertion order | parity | medium | done |
| [0032](0032-custom-filters-and-tests.md) | Register custom filters and tests | parity | medium | done |
| [0033](0033-wide-string-parity.md) | Run the corpus through the wide-string API | parity | low | done |
| [0034](0034-none-versus-undefined.md) | Tell `None` apart from undefined | parity | high | done |
| [0035](0035-locale-independent-string-conversion.md) | Convert between narrow and wide strings without the C locale | robustness | medium | done |
| [0036](0036-non-string-mapping-keys.md) | Mapping keys that are not strings | parity | low | done |
| [0037](0037-sequence-protocol-follow-ups.md) | Sequence protocol follow-ups from 0016 | parity | medium | done |
| [0038](0038-lexical-scoping-for-macros.md) | Lexical scoping for macros | parity | medium | done |
| [0039](0039-float-values-print-widened.md) | C++ `float` values print with their widened digits | parity | medium | done |
| [0040](0040-parity-shared-files-serialise-merges.md) | Parity PRs collide in shared generated files | process | high | done |
| [0041](0041-string-literal-escapes.md) | String literal escape sequences | parity | low | done |
| [0042](0042-loop-cycle-magic-number.md) | Global function follow-ups: globals are maps | parity | low | done |
| [0043](0043-ordered-valuesmap-2-0.md) | Insertion-ordered ValuesMap (2.0.0) | release | medium | done |
| [0044](0044-lstrip-blocks-leftovers.md) | lstrip_blocks and modifier leftovers | parity | low | done |
| [0045](0045-ordering-none-and-undefined.md) | `sort`, `min` and `max` over `None`, undefined values or dicts | parity | low | done |
| [0047](0047-none-leftovers.md) | None and undefined: what 0034 left behind | parity | medium | done |
| [0048](0048-filter-behaviour-leftovers.md) | Filter behaviour: what 0019 left behind | parity | low | done |
| [0049](0049-aliasing-borrowed-containers.md) | Mutation follow-ups: aliases of context data, cycles, loops over changing lists | parity | low | done |
| [0050](0050-error-location-quadratic.md) | Error reporting is quadratic for many errors on one long line | perf | low | done |
| [0051](0051-markup-leftovers.md) | Markup: what 0025 left behind | parity | low | done |
| [0052](0052-undefined-in-filters.md) | Undefined in filters, tests and global functions: what 0026 left behind | parity | low | done |
| [0054](0054-clang-tidy-adoption.md) | clang-tidy: adopt the latest checks and modernize the code in batches | style | medium | done |
| [0055](0055-clang-tidy-bug-findings.md) | Bug-class findings from the clang-tidy survey (0054, batch 1) | robustness | medium | done |
| [0056](0056-public-api-2-0-review.md) | Public API review and migration path for 2.0.0 | release | medium | done |
| [0057](0057-tidy-mechanical-fixes.md) | clang-tidy: behaviour-neutral mechanical fixes | style | medium | done |
| [0058](0058-implicit-null-conditions.md) | Implicit pointer-to-bool in conditions: rewrite and enforce | style | medium | done |
| [0059](0059-nodiscard-macro.md) | [[nodiscard]] on results that must not be dropped | style | medium | done |
| [0060](0060-insert-braces.md) | Braces around every single-statement body | style | medium | done |
| [0061](0061-cognitive-complexity.md) | Bring functions under cognitive complexity 25 | style | low | done |
| [0062](0062-tidy-signature-fixes.md) | clang-tidy: fixes that change signatures, copies or linkage | perf | medium | done |
| [0063](0063-tidy-tests.md) | clang-tidy on test/ | style | low | done |
| [0064](0064-include-cleaner.md) | Include what you use (misc-include-cleaner) | build | low | done |
| [0065](0065-identifier-naming-src.md) | readability-identifier-naming for src/ | style | low | done |
| [0066](0066-tidy-cxx17-checks.md) | clang-tidy bug-class findings that only C++17 shows | robustness | medium | done |
| [0067](0067-value-integral-construction.md) | `Value` from unsigned and wide integers stores `bool` | robustness | high | done |
| [0068](0068-package-abi-facts.md) | The installed package does not carry the library's ABI choices | build | high | done |
| [0069](0069-public-header-defects.md) | Defects in the public headers | robustness | medium | done |
| [0070](0070-cxx23-floor.md) | Drop C++14: C++17 floor, C++23 supported | standards | high | done |
| [0071](0071-drop-nonstd.md) | Replace optional-lite, variant-lite and string-view-lite with `std::`; pin expected-lite | standards | high | done |
| [0072](0072-value-api-2-0.md) | 2.0 API: `Value` accessors and `ToString` | release | high | done |
| [0073](0073-template-api-2-0.md) | 2.0 API: `BasicTemplate<CharT>` | release | medium | done |
| [0074](0074-template-env-api-2-0.md) | 2.0 API: `TemplateEnv` pimpl and `Settings` | release | medium | done |
| [0075](0075-containers-reflection-api-2-0.md) | 2.0 API: containers, reflection, errors | release | medium | done |
| [0076](0076-abi-namespace-and-headers.md) | 2.0: inline ABI namespace, header layout, version | release | high | done |
| [0077](0077-migration-script.md) | 2.0 migration script and notes | release | high | done |
| [0078](0078-nix-toolchains.md) | Pinned toolchains from Nix for the tool and bleeding-edge rows | ci | low | open |
| [0079](0079-msvc-runtime-shared-override.md) | Warn when `JINJA2CPP_MSVC_RUNTIME_TYPE` is overridden by a shared build | build | low | done |
| [0080](0080-nodiscard-result-void.md) | `[[nodiscard]]` on `Load` and `Render`, whose only output is an error | api | low | done |
| [0081](0081-tidy-leftovers.md) | clang-tidy hits left after the batches | style | low | done |
| [0082](0082-msvc-warning-flags.md) | MSVC never gets the strict warning flags | build | low | done |
| [0083](0083-cxx17-idioms.md) | C++17 idioms clang-tidy does not automate | style | low | done |
| [0084](0084-dead-value-sources.md) | Delete the dead `src/value.cpp` and `src/value_helpers.h` bodies | style | low | done |
| [0085](0085-header-include-cleaner.md) | include-cleaner on headers analysed on their own | build | low | done |
| [0086](0086-keyword-regex-in-parser.md) | Statement keywords are matched with a regex compiled on every `Load` | perf | high | done |
| [0087](0087-for-loop-state-per-iteration.md) | `for` loops rebuild the `loop` map and a scope map on every iteration | perf | high | done |
| [0088](0088-expression-evaluation-overhead.md) | Expression evaluation is several times slower than Python Jinja2 | perf | medium | done |
| [0089](0089-gcc-release-maybe-uninitialized.md) | GCC Release builds warn `-Wmaybe-uninitialized` in `polymorphic_cxx14.h` | build | low | done |
| [0090](0090-drop-boost-regex.md) | Boost.Regex and `JINJA2CPP_USE_REGEX` are dead weight after 0086 | build | medium | done |
| [0091](0091-for-loop-edge-parity.md) | `for` loop corners that still differ from Jinja2 | parity | low | done |
| [0092](0092-extended-warning-set.md) | Enforce a warning set beyond `-Wall` | build | medium | done |
| [0093](0093-deeply-nested-values.md) | Deeply nested values overflow the stack when they are destroyed or printed | robustness | medium | done |
| [0094](0094-differential-fuzzing-findings.md) | Divergences found by differential fuzzing | parity | medium | done |
| [0095](0095-structure-aware-fuzzing.md) | Structure-aware fuzzing: mutate templates, not bytes | robustness | high | done |
| [0096](0096-continuous-fuzzing-service.md) | Continuous fuzzing on ClusterFuzzLite or OSS-Fuzz | ci | low | open |
| [0097](0097-resource-limits.md) | Templates can ask for unbounded time and memory | robustness | medium | done |
| [0098](0098-configurable-recursion-limits.md) | Configurable recursion limits, closer to Python's | api | low | done |
| [0099](0099-differential-triage-routine.md) | Triage the nightly differential report into parity cases | process | low | open |
| [0100](0100-render-hot-path-round-2.md) | Render hot path, round 2 | perf | medium | done |
| [0101](0101-single-pass-generator-lists.md) | Lazy filter results are reusable, Python generators are single-pass | parity | low | done |
| [0102](0102-splitter-byte-scan.md) | The template splitter tries every delimiter at every byte of text | perf | medium | done |
| [0103](0103-load-allocations.md) | Loading a tag-heavy template allocates about 115 times per tag | perf | medium | done |
| [0104](0104-fixed-costs-per-render.md) | Fixed allocations per render and per macro call | perf | medium | done |
| [0105](0105-include-per-render.md) | `include` and `extends` go through the environment's locked cache on every render | perf | medium | done |
| [0106](0106-percent-format-divergences.md) | `%`-format divergences from Python | parity | low | done |
| [0107](0107-string-filter-divergences.md) | String filter divergences found by the 0061 differential | parity | low | done |
| [0108](0108-include-context-copy.md) | `include` copies every scope of the caller | perf | medium | done |
| [0109](0109-load-costs-round-2.md) | Load costs after 0103: filter construction, wrappers, the lexer | perf | low | done |
| [0110](0110-namespace-self-reference-leak.md) | A namespace that holds itself leaks | evaluator | high | done |
| [0111](0111-sum-attribute-generated-list-hang.md) | `sum(attribute=...)` never returns on a generated list | robustness | medium | done |
| [0112](0112-generated-item-string-view-lifetime.md) | Strings from generator items outlive the item under autoescape `join` | robustness | medium | done |
| [0113](0113-output-writer.md) | Output: one virtual call and one append per fragment | perf | medium | done |
| [0114](0114-reuse-fmt-for-formatting.md) | Lean on fmt for string building: `format`, `%`, numbers, concatenation | perf | medium | done |
| [0115](0115-user-data-without-conversion.md) | Reading user data builds keys and copies lists | perf | medium | done |
| [0116](0116-ascii-string-filters.md) | Case-mapping filters go through the Unicode path for ASCII text | perf | low | done |
| [0117](0117-name-slots.md) | Resolve variable names to slots at Load | perf | high | done |
| [0118](0118-parse-tree-arena.md) | Allocate a template's parse tree from one arena | perf | high | done |
| [0119](0119-realistic-bench-workloads.md) | Benchmark workloads people actually render | perf | medium | done |
| [0120](0120-compare-cpp-engines.md) | Compare with other C++ template engines | perf | low | done |
| [0121](0121-memory-footprint.md) | Track memory per loaded template and per render | perf | low | done |
| [0122](0122-lto-pgo.md) | Measure LTO and PGO builds | build | low | done |
| [0123](0123-perf-scout-routine.md) | A recurring perf scout and a drift alert on the trend | perf | medium | in-progress |
| [0124](0124-escapers-scan-spans.md) | `tojson`, HTML escaping and `trim` walk strings one character at a time | perf | medium | done |
| [0125](0125-reflected-nested-items-outlive-owner.md) | Nested items of a reflected value a callable returns outlive their owner | robustness | high | done |
| [0126](0126-escape-from-value-view.md) | Autoescape renders each value to a string before escaping it | perf | low | done |
| [0127](0127-filter-argument-types.md) | tojson accepts a non-int indent and calls accept a repeated keyword | parity | low | done |
| [0128](0128-compile-constant-percent-format.md) | Parse a constant `%` format once, at Load | perf | low | done |
| [0129](0129-nested-context-scope-storage.md) | Every nested render context allocates a scope deque | perf | low | done |
| [0130](0130-template-footprint.md) | A loaded template keeps 30 times its source | perf | low | done |
| [0131](0131-load-fixed-cost.md) | Load has a fixed cost that inja does not | perf | low | done |
| [0132](0132-wide-output-path.md) | Rendering to a wide string pays more per fragment than to a narrow one | perf | low | done |
| [0133](0133-loop-entry-allocations.md) | Each entry into a `for` loop allocates its state anew | perf | medium | done |
| [0134](0134-failed-reload-reads-freed-source.md) | Reloading a template, when the new Load fails, leaves it reading freed memory | robustness | high | done |
| [0135](0135-rust-engines-bench.md) | Compare with the Rust template engines | perf | low | done |
| [0136](0136-rust-engines-gaps.md) | Where MiniJinja and Tera are faster | perf | medium | done |
| [0137](0137-cachegrind-gate.md) | Cache misses are not measured | perf | high | done |
| [0138](0138-output-hint-false-sharing.md) | Every render writes a cache line that all threads read | perf | medium | done |
| [0139](0139-per-render-fixed-cost.md) | A tiny render is 98% setup and teardown | perf | high | done |
| [0140](0140-internal-value-size.md) | `InternalValue` is 72 bytes | perf | medium | done |
| [0141](0141-switch-dispatch.md) | Every node visit is a virtual call | perf | low | done |
| [0142](0142-single-pass-scanner.md) | Load scans the source twice | perf | low | done |
| [0143](0143-self-reference-leftovers.md) | `self` leftovers after 0139 | parity | low | done |
| [0144](0144-loop-cycle-sentinel.md) | `loop.cycle` is the integer 2 | parity | medium | done |
| [0145](0145-callable-identity-equality.md) | A macro or a callable is not equal to itself | parity | low | done |
| [0146](0146-load-settings-fast-path.md) | Load compares the whole Settings on every template | perf | medium | done |
| [0147](0147-macro-call-residual-cost.md) | What a macro call still costs after its arguments moved to slots | perf | low | done |
| [0148](0148-single-use-names-skip-cache.md) | Skip the lookup cache for names that are read once per render | perf | low | done |
| [0149](0149-static-template-constants.md) | Template constants pay an atomic refcount on every copy | perf | low | done |
| [0150](0150-internal-value-24-bytes.md) | Is a 24-byte `InternalValue` worth a hand-written union? | perf | low | dropped |
| [0151](0151-direct-string-building.md) | Strings built then moved into a value allocate twice | perf | low | done |
| [0152](0152-expression-precedence-descent.md) | Every operand descends all eleven precedence levels at Load | perf | medium | done |
| [0153](0153-string-slice-by-code-point.md) | Slicing a string builds a vector of every code point | perf | medium | done |
| [0154](0154-per-item-loop-costs.md) | What each item of a loop over user data costs that Tera does not pay | perf | medium | done |
| [0155](0155-from-import-same-name-twice.md) | `from ... import` of one name under two names | parity | low | done |
| [0156](0156-call-block-on-non-macro.md) | A call block on an undefined name or a non-callable value | parity | low | done |
| [0157](0157-agent-cost-and-models.md) | Agent spend goes to re-reading long threads, not to the model that runs them | agents | medium | done |
| [0158](0158-lookup-epoch-per-name.md) | A new name in a scope invalidates every cached lookup | perf | low | done |
| [0159](0159-dictsort-pair-subscript.md) | The pairs of dictsort read as 2-tuples | parity | low | done |
| [0160](0160-robin-hood-per-render-tables.md) | Per-render robin_hood tables the bench used to hide | perf | medium | done |
| [0161](0161-lexer-leniencies.md) | The tag lexer accepts two inputs Jinja2 rejects | parity | low | done |
| [0162](0162-ci-compile-cache-and-queue.md) | CI got slow: no compile cache, serial MSVC builds, macOS queue | ci | high | in-progress |
| [0163](0163-external-deps-package.md) | The external deps modes do not configure, and no CI job builds them | build | low | done |
| [0164](0164-tiny-template-fixed-costs.md) | Tiny templates: the last places another engine is ahead | perf | low | done |
| [0165](0165-macro-bodies-run-where-defined.md) | Macro and call bodies run where they were defined | parity | high | done |
| [0166](0166-macro-defaults-per-call.md) | Macro defaults evaluated per call | parity | medium | done |
| [0167](0167-imported-modules-own-their-context.md) | Imported modules own their context; imported macros run in their module | parity | medium | done |
| [0168](0168-idtracking-frame-entry-binding.md) | Bind a name the frame assigns at frame entry (Jinja2 idtracking) | parity | low | done |
| [0169](0169-caller-without-call-block.md) | `caller()` without a call block raises | parity | low | done |
| [0170](0170-dictsort-pair-tuple-semantics.md) | A dictsort pair still differs from a tuple in `in`, `==`, tests and truthiness | parity | low | done |
| [0171](0171-gcc-sanitizer-stringop-overflow.md) | The GCC address+undefined build fails in `OutStream::WriteInt` | build | medium | done |
| [0172](0172-value-unsigned-overflow.md) | Unsigned values above `INT64_MAX` wrap to negative | robustness | high | done |
| [0173](0173-pprint-python-repr.md) | `pprint` prints JSON-style scalars | parity | low | done |
| [0174](0174-msvc-c4702-suppression.md) | `/wd4702` hides unreachable code in project code on MSVC | build | low | done |
| [0175](0175-recursive-loop-filter-leftovers.md) | Recursive loop filter: the outer `loop` at depth > 0, and the legacy `recursive if` order | parity | low | done |
| [0176](0176-tuple-identity-and-sort-case.md) | A dictsort pair has no identity, and sort folds case inside tuples | parity | low | done |
| [0177](0177-filters-on-none.md) | Filters that accept None where Python raises | parity | low | done |
| [0178](0178-arbitrary-precision-integers.md) | Integers of arbitrary size, as Python's `int` | parity | medium | done |
| [0179](0179-caller-markup-eval-context.md) | Autoescape has a lexical and a runtime side | parity | low | done |
| [0180](0180-markup-from-cpp.md) | Markup from C++ | api | low | done |
| [0181](0181-select-autoescape.md) | Autoescape chosen by template name (`select_autoescape`) | api | low | done |
| [0182](0182-markup-percent-repr.md) | `%r` and containers in Markup's `%` | parity | low | done |
| [0183](0183-context-callable-positional-arg.md) | A user callable taking `*context` gets None for a positional argument | api | high | done |
| [0184](0184-gcc13-sanitizer-stringop-overflow.md) | The GCC 13 sanitizer build fails with -Wstringop-overflow | build | low | done |
| [0185](0185-fuzz-oom-below-sequence-cap.md) | The fuzz job fails on lists below the sequence cap | robustness | medium | done |
| [0186](0186-python-oracle-target.md) | Which Python and Jinja2 the parity oracle targets, and how users choose | parity | medium | done |
| [0187](0187-generated-data-acquisition.md) | How generated tables and third-party data are acquired (SBOM) | build | low | in-progress |
| [0188](0188-stored-loop-cycle-follows-loop.md) | A stored `loop.cycle` keeps the position it was read at | parity | low | done |
| [0189](0189-casefold-non-ascii.md) | Case-insensitive comparison folds only ASCII | parity | low | done |
| [0190](0190-sameas-arity-unique-unhashable.md) | `sameas` takes any number of arguments, `unique` takes unhashable items | parity | low | done |
| [0191](0191-objects-still-act-as-mappings.md) | namespace, cycler and joiner still act as mappings in a few places | parity | low | done |
| [0192](0192-namespace-self-reference-leak.md) | A namespace that holds itself leaks | robustness | low | dropped |
| [0193](0193-unknown-filter-at-load.md) | An unknown filter is a load error | parity | low | done |
| [0194](0194-self-block-runs-in-its-template.md) | A block called through `self` runs in its own template | parity | low | done |
| [0195](0195-imported-module-that-extends.md) | An imported module that extends a parent | parity | low | done |
| [0196](0196-loop-len-and-iter.md) | `loop` as a sized iterable | parity | low | done |
| [0197](0197-objects-left-as-mappings.md) | Objects and dicts still read as maps of names in a few places | parity | low | done |
| [0198](0198-self-block-call-leftovers.md) | Calls through `self` that still differ from Jinja2 | parity | low | done |
| [0199](0199-call-block-leftovers.md) | Call block leftovers | parity | low | done |
| [0200](0200-tester-arity.md) | Every built-in test checks its arguments | parity | low | done |
| [0201](0201-block-reads-root-binding.md) | A block reads the context, not the root's entry binding | parity | low | done |
| [0202](0202-loop-else-body-frame.md) | A loop's `else` body is a frame of its own | parity | low | done |
| [0203](0203-output-after-extends-not-evaluated.md) | Output after a top-level extends is not evaluated | parity | low | done |
| [0204](0204-deep-value-check-render-cost.md) | Render cost of the deep-value stack checks and trashcan release (0093) | perf | low | open |
| [0205](0205-load-drift-0168-0193.md) | Load drift after trains 11 and 12 | perf | medium | done |
| [0206](0206-call-argument-leftovers.md) | Argument checks that 0200 left over | parity | low | done |
| [0207](0207-self-frame-leftovers.md) | `self` cases left after 0143 and 0198 | parity | low | done |
| [0208](0208-macro-value-gaps.md) | Macros as values | parity | low | done |
| [0209](0209-include-sees-loop.md) | A template included in a loop sees `loop` | parity | low | done |
| [0210](0210-markup-percent-int-of-string.md) | `%d` and `%f` of a string in Markup's `%` | parity | low | done |
| [0211](0211-self-nested-store-and-globals.md) | `self` stored in a nested scope of a block; globals changed in place | parity | low | done |
| [0212](0212-objects-as-keys-and-through-callables.md) | Objects as dict keys and through user callables | parity | low | done |
| [0213](0213-if-condexpr-and-unclosed-raw.md) | An `if` test with a conditional expression, and an unclosed raw block at the end | parity | low | done |
| [0214](0214-macro-value-leftovers.md) | Macros and methods as values: what 0208 and 0145 left over | parity | low | done |
| [0215](0215-pprint-width.md) | `pprint` does not wrap at Python's width, and other repr gaps | parity | low | done |
| [0216](0216-volatile-autoescape.md) | `{% autoescape %}` with a runtime value (volatile EvalContext) | parity | low | done |
| [0219](0219-loop-iteration.md) | Iterating `loop` takes the rest of the loop | parity | low | done |
| [0220](0220-call-argument-unpacking.md) | `f(*args, **kwargs)` in calls | parity | medium | done |
| [0221](0221-release-acceptance-and-rc-signoff.md) | Define 2.0 release gates and release-candidate signoff | release | high | in-progress |
| [0222](0222-downstream-1x-migration-trial.md) | Prove a downstream upgrade from 1.3.2 to 2.0 | release | high | done |
| [0223](0223-embedding-lifecycle-integration-tests.md) | Test embedding behavior across lifetime, cache and callback boundaries | robustness | high | done |
| [0224](0224-template-trust-and-loader-boundary.md) | Define the template trust model and filesystem-loader boundary | robustness | high | done |
| [0225](0225-release-artifact-consumer-gate.md) | Validate the release source artifact from a clean downstream consumer | release | high | done |
| [0226](0226-license-metadata-and-distribution.md) | Reconcile package license metadata and ship required notices | release | high | done |
| [0227](0227-supported-docs-and-example-surface.md) | Choose and verify the documentation and examples supported for 2.0 | release | high | done |
| [0228](0228-task-number-uniqueness.md) | Two task files can share a number | agents | medium | done |
| [0229](0229-unused-boost-components.md) | Drop the Boost libraries and includes nothing uses | build | low | done |
| [0230](0230-boost-free-core.md) | A Boost-free core | build | medium | done |
| [0231](0231-robin-hood-successor.md) | robin_hood's upstream is archived | perf | high | done |
| [0232](0232-dependency-pin-drift.md) | Dependency pins disagree across modes and some are mutable | build | low | done |
| [0233](0233-cpp-only-filter-stubs.md) | C++-only filters `camelize`, `underscorize`, `escapecpp`, `toxml`, `toyaml` do nothing | api | medium | done |
| [0234](0234-github-tracker-cleanup.md) | Close GitHub issues that master already fixes, before 2.0 | release | medium | in-progress |
| [0235](0235-parity-feature-rows-drift.md) | `docs/parity.md` feature rows contradict master | parity | medium | done |
| [0236](0236-meta-find-undeclared-variables.md) | Template introspection: `meta.find_undeclared_variables`, `Template.module` | api | low | done |
| [0237](0237-python-bindings.md) | Python bindings, so Jinja2's own test suite can run against Jinja2C++ | parity | low | dropped |
| [0238](0238-msvc-static-debug-info.md) | Installed MSVC static Debug library has no usable debug information | build | low | done |
| [0239](0239-site-build-and-deploy.md) | Website: pinned build, CI deploy and link check | docs | high | done |
| [0240](0240-site-versioned-docs.md) | Website: 1.x and 2.x documentation side by side | docs | high | done |
| [0241](0241-api-reference-in-ci.md) | API reference generated in CI from the library headers | docs | high | done |
| [0242](0242-site-content-refresh.md) | Website: 2.0 content refresh and compiled snippets | docs | high | in-progress |
| [0243](0243-site-reference-pages.md) | Website: reference pages for 2.0 features | docs | medium | open |
| [0244](0244-wasm-playground.md) | A browser playground built with WebAssembly | docs | low | in-progress |
| [0245](0245-bazel-build.md) | Bazel build and Bazel Central Registry module | release | medium | in-progress |
| [0246](0246-public-comparison-report.md) | A user-facing benchmark and feature-parity comparison with rival engines | docs | high | in-progress |
| [0247](0247-rival-benchmark-coverage.md) | Cover the rival engines' own benchmark cases, then close the gaps | perf | high | in-progress |
| [0248](0248-python-drop-in-replacement.md) | Jinja2C++ as a drop-in replacement for Python Jinja2 in common cases | api | medium | done |
| [0249](0249-implicit-conversion-sanitizer.md) | Run the sanitizer CI with `-fsanitize=implicit-conversion` | robustness | medium | done |
| [0250](0250-public-api-error-contract.md) | One error contract for the 2.0 public API | api | high | done |
| [0251](0251-cycles-through-opaque-objects.md) | Reference cycles through objects the cycle collector cannot follow leak | evaluator | low | done |
| [0252](0252-public-api-allocator-contract.md) | Allocator and memory contract for the 2.0 public API | api | high | done |
| [0253](0253-error-contract-types.md) | Error contract P1: public error types and the Load/Render boundary | api | high | done |
| [0254](0254-render-error-locations.md) | Error contract P2: render errors carry their template location | robustness | high | done |
| [0255](0255-engine-runtime-error-codes.md) | Error contract P3: the engine's own runtime errors get their own codes | robustness | medium | done |
| [0256](0256-survive-allocation-failure.md) | Survive allocation failure in Load and Render: remaining coverage | robustness | high | done |
| [0257](0257-render-to-string-and-sink.md) | `RenderTo` a caller's string or an output sink | api | high | done |
| [0258](0258-positional-and-keyword-same-arg.md) | A call that gives one argument both positionally and by keyword is accepted | api | low | done |
| [0259](0259-vendored-internal-namespaces.md) | Vendored robin_hood and lexertk still live in global namespaces | release | medium | done |
| [0260](0260-public-headers-iosfwd.md) | Public headers include `<iostream>` where `<iosfwd>` would do | release | low | done |
| [0261](0261-windows-package-link-check.md) | Run the installed-package test and the ABI link probe on Windows | ci | low | done |
| [0262](0262-settings-limits.md) | `Settings::Limits`: one place for every limit a template can hit | api | high | done |
| [0263](0263-per-operation-size-checks.md) | Every growth operation checks its size before allocating | robustness | high | done |
| [0264](0264-template-cache-bound.md) | The template cache ignores its size, and `MemoryFileSystem` writes in a const path | robustness | medium | done |
| [0265](0265-hardening-by-default.md) | Build hardening on by default; invariant checks that fail the render, not the process | build | medium | done |
| [0266](0266-confined-filesystem.md) | `ConfinedFileSystem`: a loader that never leaves its root | api | medium | done |
| [0267](0267-untrusted-mode-fuzzing.md) | Fuzz targets for templates written by untrusted users | robustness | high | done |
| [0268](0268-untrusted-mode-followups.md) | Untrusted mode: additive follow-ups after the freeze | api | low | open |
| [0269](0269-public-big-int-value.md) | Public `BigInt` value (0178 phase 1, G1) | api | high | done |
| [0270](0270-big-int-core-text-form.md) | Big integers in the core, text form (0178 phase 2) | parity | medium | done |
| [0271](0271-big-int-backend-interface.md) | Big-integer backend interface and overflow promotion (0178 phase 3) | api | medium | done |
| [0272](0272-big-int-boost-backend.md) | Boost.Multiprecision backend and `JINJA2CPP_WITH_BIGINT` (0178 phase 4) | build | medium | done |
| [0273](0273-build-conditional-parity-divergences.md) | Build-conditional parity divergences (0178 phase 0) | parity | medium | done |
| [0274](0274-self-block-before-parent-pushed.md) | Blocks called through `self` at a child's top level lack the parent's blocks | parity | low | done |
| [0275](0275-release-thread-caches.md) | `ReleaseThreadCaches()` | api | medium | done |
| [0276](0276-memory-contract-docs.md) | User documentation for the memory contract | docs | medium | done |
| [0277](0277-markup-escape-helper.md) | A public escape helper for Markup | api | low | done |
| [0278](0278-remove-dead-valueref.md) | Remove the dead ValueRef alternative of InternalValue | internals | low | open |
| [0279](0279-nlohmann-destructor-allocates.md) | nlohmann::json destruction allocates, so OOM there terminates | robustness | low | done |
| [0280](0280-urlize-markup-input.md) | urlize escapes Markup input | filters | low | done |
| [0281](0281-attr-bound-method.md) | attr() of a method renders empty | filters | low | done |
| [0282](0282-settings-limits-followups.md) | `Settings::Limits` follow-ups (0262 leftovers) | api | low | done |
| [0283](0283-cycle-collector-oom-leaks.md) | Reference cycles leak when an allocation fails during a render | robustness | low | done |
| [0284](0284-template-module.md) | `Template.module` / `make_module`: a template's exports as a map | api | low | done |
| [0285](0285-abi-baselines-at-rc.md) | Commit the ABI baselines at the 2.0 RC and turn the abidiff gate on | release | high | open |
| [0286](0286-fixed-cost-drift-oct-12-19.md) | Fixed-cost drift from feature merges, 2026-10-12 to 2026-10-19 | perf | medium | done |
| [0287](0287-big-int-radix-conversion-cost.md) | Quadratic radix conversion of big integers near the bit cap | robustness | low | done |
| [0288](0288-finalize-autoescape.md) | `finalize` output is not escaped under autoescape | parity | high | done |
| [0289](0289-flat-concat-chains.md) | `~` chains as one node, as Jinja2's `Concat` | parity | low | done |
| [0290](0290-codeql-test-suite-cost.md) | Find what in the test suite makes CodeQL's data-flow stage explode | ci | low | open |
| [0291](0291-fold-chosen-by-foldable-test.md) | Fold a value chosen by a foldable test that is not a literal | parity | low | done |
| [0292](0292-finalize-fold-error-fallback.md) | Evaluate at run time when folding a finalized `{{ }}` raises | parity | low | done |
| [0293](0293-finalize-gets-undefined.md) | `finalize` gets None for an undefined value | parity | medium | done |
| [0294](0294-positional-after-keyword-syntax-error.md) | A positional argument after a keyword one is a syntax error | parity | low | done |
| [0295](0295-selectattr-extra-keyword.md) | `selectattr('a', attribute='a')` fails where Python ignores the keyword | parity | low | done |
| [0296](0296-typed-string-view-dangling.md) | A typed `std::string_view` parameter given the other character width dangles | api | high | done |
| [0297](0297-in-none-and-modulo-undefined.md) | `x in None` and `'text' % undefined` differ from Python | parity | low | done |
| [0298](0298-include-of-extending-template-loop.md) | An included template that extends a parent reading `loop` | parity | low | done |
| [0299](0299-module-exports-skip-imports.md) | A module exports the names its top level imports, and keeps a re-set import hidden | parity | low | done |
| [0300](0300-module-export-callable-gaps.md) | Callables that do not cross a `Template::MakeModule` export | parity | low | done |
| [0301](0301-module-call-loads-accumulate.md) | A `Template::MakeModule` module keeps what each of its calls loads | robustness | medium | done |
| [0302](0302-simdjson-binding.md) | An optional simdjson binding | api | low | open |
| [0303](0303-retire-rapidjson-backend.md) | Retire the built-in RapidJSON backend | build | medium | done |
| [0304](0304-loop-over-loop-peeks-early.md) | A for loop over `loop` advances the outer loop early | parity | low | done |
| [0305](0305-builtin-class-repr.md) | The builtin classes print as `<class 'range'>` | parity | low | done |
| [0306](0306-filter-test-argument-unpacking.md) | `*args` and `**kwargs` in filter and test calls | parity | low | done |
| [0307](0307-fold-by-choice-nested.md) | Fold a choice that sits inside another foldable expression | parity | low | done |
| [0308](0308-divisibleby-non-number.md) | `divisibleby` on a value that is not a number | parity | low | done |
| [0309](0309-repr-of-template-modules.md) | `pprint` of builtin globals and imported templates | parity | low | done |
| [0310](0310-undefined-filter-argument-is-omitted.md) | A filter argument given as an undefined value reads as omitted | parity | low | done |
| [0311](0311-json-bindings-as-components.md) | JSON bindings as components on a public adapter contract | build | high | done |
| [0312](0312-module-kept-while-stored-macro-reaches-it.md) | A macro a module call stores keeps its module, as in Jinja2 | parity | low | done |
| [0313](0313-module-keeps-every-use-reloads.md) | A module keeps every tree `TemplateLookup::EveryUse` reloads | robustness | low | done |
| [0314](0314-method-sort-format-unicode-case.md) | Methods 0020 left out: list.sort, nested format fields, Unicode case | parity | low | done |
| [0317](0317-str-numeric-classes-and-missing-methods.md) | str methods: Unicode digit and numeric classes, casefold, isascii, isidentifier, isprintable, format leftovers | parity | low | done |
| [0318](0318-kept-globals-keep-their-snapshot.md) | A list or map from the globals keeps the globals it was read from | robustness | high | done |
| [0319](0319-makecallable-value-parameter.md) | MakeCallable with a Value parameter does not compile | api | medium | done |
| [0320](0320-typed-callable-omitted-argument.md) | A typed callable with an omitted optional argument is not called | api | low | done |
| [0321](0321-load-copies-on-write.md) | Load replaces the template for its own object only | robustness | high | done |
| [0322](0322-parity-corpus-through-reflect.md) | Run the parity corpus with the context as a JSON view | parity | low | done |
| [0323](0323-stored-self-sees-includer-names.md) | A `self` an include stored does not see the names the includer set | parity | low | done |
| [0324](0324-nested-render-sees-global-changed-in-place.md) | A nested render does not see a global the outer render changed in place | robustness | medium | done |
| [0325](0325-autoreload-date-before-read.md) | A reload can cache the new date with the old text | robustness | low | done |
| [0326](0326-nested-macro-closure-after-outer-call.md) | A macro defined in a macro loses the outer call's names after that call returned | parity | medium | done |
| [0327](0327-change-globals-use-count-race.md) | Changing a global can race with a render that just dropped the globals map | robustness | medium | done |
| [0328](0328-bench-meta-block.md) | A benchmark for `{% meta %}` and the internal JSON reader | perf | low | open |
| [0329](0329-reflect-counts-in-ci.md) | Count `--data reflect` in the PR gate and the trend | perf | medium | done |
| [0330](0330-gate-reports-newly-outlined-frames.md) | The PR gate names hot functions that GCC stopped inlining | perf | low | open |
| [0331](0331-kept-container-contract.md) | What a host callable keeps of a container the render hands it | parity | medium | done |
| [0332](0332-module-cell-in-kept-container.md) | A module's live cell read through a container the host keeps | robustness | low | done |
| [0333](0333-locale-free-float-parsing.md) | Float parsing follows the C locale | robustness | high | done |
| [0334](0334-makecallable-per-argument-dispatch.md) | MakeCallable visits every combination of argument types | api | high | done |
| [0335](0335-late-export-in-a-later-module-call.md) | A module call that hands out a container before it writes it keeps the earlier call's state | parity | low | done |
| [0336](0336-module-cells-of-per-call-data.md) | A template module keeps the cells of generic containers made for one call | robustness | medium | done |
| [0337](0337-nested-module-export-written-by-outer-call.md) | A nested module call's kept value is written by the outer call | robustness | medium | done |
| [0338](0338-borrowed-cell-protocol-safety-proof.md) | From a bounded model of the borrowed-cell protocol to a safety argument | robustness | medium | done |
| [0339](0339-shared-ptr-uniqueness-needs-acquire.md) | A uniqueness test on a `shared_ptr` count has no acquire | robustness | low | done |
| [0340](0340-foreign-unlink-of-a-live-cell.md) | A host thread dropping a kept container unlinks an adapter from a live cell | robustness | medium | done |
| [0341](0341-call-id-wraparound.md) | A module call id wraps and a stale export mark equals it | robustness | low | done |
| [0342](0342-epoch-wraparound.md) | The 32-bit cell epoch wraps and an old adapter compares equal | robustness | low | done |
| [0343](0343-clang-lifetime-and-lock-annotations.md) | Check lifetimes and lock discipline at compile time with Clang annotations | robustness | medium | done |
| [0344](0344-debug-containers-test-job.md) | A test job with a checking standard library (iterator and reference invalidation) | ci | medium | done |
| [0345](0345-latest-llvm-analysis-job.md) | A report-only job with the latest LLVM for trunk lifetime and cross-TU analyses | ci | low | done |
| [0346](0346-global-item-link-dropped-on-another-thread.md) | A global's item adapter in a block the global let go of, dropped on another thread | robustness | high | done |
| [0347](0347-module-cells-in-lazy-and-namespace-exports.md) | Module cells reached through a lazy list or a namespace are not pinned | robustness | medium | done |
| [0348](0348-generic-list-shared-accessor.md) | GenericList and GenericMap hold their accessor by a shared pointer | api | medium | done |
| [0349](0349-ctu-analyzer-on-newest-llvm.md) | Run the cross-TU static analyzer on the newest LLVM and on libstdc++ | ci | low | open |
| [0350](0350-tla-runs-in-ci.md) | Run the long TLC checks of the cell model in GitHub Actions, and halve the two-thread runs | ci | medium | done |
| [0351](0351-cell-model-past-the-depth-bound.md) | Check the cell model past its depth bound | robustness | medium | done |
| [0352](0352-python-host-object-seam.md) | Python module P1a: a private host-object seam in the engine | api | medium | done |
| [0353](0353-python-module-core.md) | Python module P1b: build, Environment/Template/render, value crossing | api | medium | done |
| [0354](0354-python-module-subset.md) | Python module P2: the supported subset, sandbox and fallback | api | medium | done |
| [0355](0355-python-module-proof.md) | Python module P3: upstream test suite, parity corpus, chat templates, bench row | parity | medium | done |
| [0356](0356-python-module-wheels.md) | Python module P4: wheels for Linux, macOS and Windows; free-threaded audit | build | medium | done |
| [0357](0357-python-module-public-api.md) | Python module: move from the private seam to the public API before the G1 freeze | api | medium | done |
| [0358](0358-prompt-autoescape.md) | Prompt autoescape: `fence`, `neutralize` and an escaping mode for LLM prompts | api | medium | done |
| [0359](0359-token-budget-filters.md) | Token budget filters: `count_tokens`, `truncate_tokens` and `pack` | api | medium | done |
| [0360](0360-hf-chat-template-compat.md) | Render Hugging Face chat templates as transformers does | parity | high | done |
| [0361](0361-failed-call-top-view-reads-empty.md) | A failed module call's view of a module cell reads no items | lifetime | low | done |
| [0362](0362-host-object-python-errors.md) | Host objects: Python's errors where generic filters guess | parity | low | done |
| [0363](0363-cell-protocol-inductive-proof.md) | Prove the cell protocol's invariants inductively | robustness | low | done |
| [0364](0364-frozen-version-deep-validation.md) | Validate a frozen version deeply, from time to time | robustness | medium | open |
| [0365](0365-fresh-generic-items-of-a-call-argument.md) | A fresh generic container nested in a call's argument keeps its module cell | robustness | low | done |
| [0366](0366-bound-loop-method-repr-after-break.md) | A kept `loop.cycle` prints `?` for the length of a lazily filtered loop it broke out of | parity | low | done |
| [0367](0367-module-object-is-escaped.md) | `m is escaped` of an imported module | parity | low | done |
| [0368](0368-callable-python-type-names.md) | Python type names of callables in error messages | parity | low | done |
| [0369](0369-finalize-template-data-in-volatile-code.md) | Template text in volatile autoescape code goes through finalize | parity | low | done |
| [0370](0370-json-view-is-a-dict.md) | A JSON object seen through Reflect behaves as a reflected struct, not as a dict | parity | medium | done |
| [0371](0371-attr-filter-debug-undefined.md) | `|attr` of a missing attribute under DebugUndefined prints empty | parity | low | done |
| [0372](0372-unicode-version-corpus-cases.md) | Corpus cases on code points whose Unicode properties changed after 15.0 | parity | low | done |
| [0373](0373-closure-capture-module-call-and-scoped-frames.md) | Closures kept past a module call or a scoped frame lose their names | parity | low | done |
| [0374](0374-number-data-attributes.md) | int and float data attributes: real, imag, numerator, denominator | parity | low | done |
| [0375](0375-closure-capture-free-variables.md) | A kept closure copies only the names its body reads | perf | low | done |
| [0376](0376-same-string-getter-round-trip.md) | GetAsSameString moves its string through the PLT | perf | low | done |
| [0377](0377-chat-template-assistant-mask-and-security-error.md) | Chat templates: the assistant token mask and the sandbox's SecurityError | api | medium | done |
| [0380](0380-markup-escape-copy-assignment.md) | MarkupEscape calls InternalValue's copy assignment out of line | perf | low | open |
| [0381](0381-host-object-operators.md) | Host objects: arithmetic and ordering operators | parity | low | done |
| [0382](0382-urlencode-of-loop.md) | `loop|urlencode` iterates the rest of the loop | parity | low | done |
| [0383](0383-lazy-filter-results-not-sequences.md) | A lazy filter result is no sequence: `last` and slicing it | parity | low | done |
| [0384](0384-dormant-chat-preset-load-cost.md) | Keep the dormant chat-template preset free on every Load | perf | low | done |
| [0385](0385-asan-gcc13-sign-conversion-expressions-test.md) | Sanitizer build with GCC 13 fails on a "\x80" literal in expressions_test | build | low | done |
| [0386](0386-collect-cycles-through-kept-closures-during-render.md) | Free cycles through a kept closure's copy while the render runs | perf | low | open |
| [0387](0387-iterator-repr-equality-json.md) | A generator still prints, compares and serializes as a list | parity | low | done |
| [0388](0388-migration-iterator-results.md) | MIGRATION.md: lazy filter results are no longer sequences | release | low | done |
| [0389](0389-block-in-scoped-statement-of-child-template.md) | A block in a scoped statement of a child template also renders in place | parity | low | done |
| [0390](0390-loop-length-and-kept-loop-leftovers.md) | Loop length and kept loops: leftovers of 0304 | parity | low | done |
| [0391](0391-loop-last-peek-cost.md) | `loop.last` peeks out of line since 0304 | perf | low | done |
| [0392](0392-prompt-nfkc-specials.md) | NFKC-folded special token matching in `neutralize` | api | low | open |
| [0393](0393-prompt-fragment-lint.md) | Warn about a special token fragment written next to `{{ }}` in prompt mode | api | low | done |
| [0394](0394-chat-template-prompt-safe-params.md) | Name the prompt-safe chat template params and read specials from a tokenizer config | api | low | done |
| [0395](0395-running-token-budget.md) | Running token budget across a render | api | low | open |
| [0396](0396-batch-token-count.md) | Batch count callback for `pack` | api | low | done |
| [0397](0397-conancenter-recipe-license-at-2-0.md) | Correct the ConanCenter recipe license with the 2.0 version bump | release | medium | open |
| [0398](0398-lean-proof-pilot-neutralize.md) | Lean 4 proof pilot: the `neutralize` edge rule | robustness | low | open |
| [0399](0399-select-map-fetch-per-step.md) | select and map fetch one item per step | parity | low | done |
| [0400](0400-loop-iteration-cycle-leak.md) | A kept loop over `loop` leaks through a cycle the collector cannot see | robustness | low | done |
| [0401](0401-callable-and-generator-leftovers.md) | Callables, generators and ranges: leftovers of 0387 and 0368 | parity | low | done |
| [0402](0402-json-identity-across-module-calls.md) | JSON values across the calls of a template module | parity | low | done |
| [0403](0403-python-methods-on-native-values.md) | Python methods of int, float and str the engine does not implement | parity | low | done |
| [0404](0404-urlencode-non-dict-mapping.md) | urlencode of a Python Mapping that is not a dict | parity | low | done |
| [0405](0405-python-globals-replaced-under-cache.md) | Templates cached before env.globals is replaced see the new dict | parity | low | done |
| [0406](0406-python-environment-keep-bounded.md) | Bound the callables an Environment keeps alive | robustness | low | done |
| [0407](0407-module-call-leaks-through-exports-and-closures.md) | Leaks in template module calls through call exports and closure frames | robustness | medium | done |
| [0408](0408-bench-gate-driver-capabilities.md) | Detect the base bench driver's features by a capability marker | ci | low | open |
| [0409](0409-truncate-tokens-shrink-bound.md) | Bound the host calls of truncate_tokens' shrink loop | robustness | low | done |
| [0410](0410-python-include-join-path.md) | `include`, `import` and `extends` do not call `env.join_path` | parity | low | done |
| [0411](0411-python-module-export-types.md) | `make_module` exports lose the type of a namespace, a cycler, a range and an undefined | parity | low | done |
| [0412](0412-python-sandbox-operator-interception.md) | Sandbox: `intercepted_binops`, `intercepted_unops`, `call_binop` and `call_unop` | api | low | done |
| [0413](0413-strict-undefined-sort-unique-key.md) | `sort` and `unique` with `attribute=` do not fail on a StrictUndefined key | parity | low | done |
| [0414](0414-python-sandbox-policy-on-engine-values.md) | Sandbox policy on the engine's own values | api | low | open |
| [0415](0415-oldstyle-gettext-in-the-engine.md) | Oldstyle gettext (Jinja2's default) in the engine | parity | low | done |
| [0416](0416-python-context-sees-only-top-level-names.md) | `pass_context`'s Context sees loop and `with` variables, Jinja2's does not | parity | low | done |
| [0417](0417-python-i18n-before-install-is-lenient.md) | `_()` and `{% trans %}` work before translations are installed | parity | low | done |
| [0418](0418-module-value-copy-recursion.md) | A deeply nested argument to a module macro overflows the stack in the engine | robustness | medium | done |
| [0419](0419-print-statement.md) | `{% print expr %}` is a parse error in the engine | parity | low | done |
| [0420](0420-range-and-engine-object-leftovers.md) | Range and engine-object leftovers of 0401 | parity | low | done |
| [0421](0421-host-tuple-inbound.md) | A tuple a host returns stays a tuple | api | low | done |
| [0422](0422-module-call-exports-views.md) | Exports of a running module call keep tuples, keys and lent members | api | low | open |
| [0423](0423-lent-members-nested.md) | Template callables nested two levels deep in a host call's argument | api | low | open |
| [0424](0424-host-kept-cycle-leak.md) | A template container that holds itself leaks when a host keeps its export | robustness | low | done |
| [0425](0425-sandbox-parity-leftovers.md) | Sandbox parity leftovers of 0354 | parity | low | done |
| [0426](0426-sandbox-refused-attribute-cost.md) | Cost of a refused attribute in the sandbox | perf | low | done |
| [0427](0427-sandbox-policy-and-template-cache.md) | Sandbox policy and the template cache (for 0357) | api | low | done |
| [0428](0428-python-fallback-leftovers.md) | Python fallback leftovers (from the review of 0354 PR3) | api | low | done |
| [0429](0429-preflight-python-sources.md) | `scripts/preflight.sh` skips clang-tidy for `python/src/*.cpp` and needs `build/` | tooling | low | done |
| [0430](0430-python-fallback-static-include-routing.md) | Route static include, import and extends names at load time (Python fallback) | api | low | dropped |
| [0431](0431-upstream-suite-syntax-gaps.md) | Syntax gaps the upstream Jinja2 suite found | parity | medium | done |
| [0432](0432-upstream-suite-error-types-and-messages.md) | Error classes, messages and tracebacks the upstream Jinja2 suite checks | parity | medium | done |
| [0433](0433-python-template-cache-identity.md) | `get_template` returns a new Template object each time, and template globals of includes | parity | medium | done |
| [0434](0434-python-values-leftovers-upstream-suite.md) | Values, filters and macros: leftovers the upstream Jinja2 suite found | parity | low | done |
| [0435](0435-python-environment-policies.md) | `Environment.policies` | parity | low | done |
| [0436](0436-python-lazy-generate.md) | `Template.generate` renders on demand, in Jinja2's chunks | parity | medium | done |
| [0437](0437-python-gil-released-render.md) | Render with the GIL released when the data is JSON-like (0248 plan D5, phase 3) | perf | low | open |
| [0438](0438-sandbox-arms-cold-without-policy.md) | Sandbox checks cost nothing when no policy is installed | perf | low | open |
| [0439](0439-python-lent-engine-callable-name.md) | Python module: an engine callable lent to Python prints without its name | parity | low | done |
| [0440](0440-python-module-call-poll.md) | Python module: Ctrl-C does not stop `Template.module` or a call of a module's macro | parity | low | done |
| [0441](0441-host-sequence-own-iteration.md) | A host sequence with its own iteration is iterated by index | api | medium | done |
| [0442](0442-python-sandbox-stub-and-cycler-repr.md) | Python module: one sandbox stub type per class, and the repr of a cycler or joiner | perf | low | done |
| [0443](0443-str-format-map.md) | str.format_map is missing from the engine's string methods | parity | low | done |
| [0444](0444-fuzz-loop-frame-pool-leak.md) | A loop frame the frame pool hands out leaks under the prompt_escape fuzzer | robustness | medium | done |
| [0445](0445-subscript-tuple-of-slices.md) | A subscript of a literal by a tuple of slices is a parse error in the engine | parity | low | done |
| [0446](0446-nfkc-template-names.md) | Names a template sets are not NFKC-normalised | parity | low | done |
| [0447](0447-chained-if-unicode-space.md) | Chained else-less conditionals and Unicode spaces inside tags | parity | low | done |
| [0448](0448-generation-block-hides-caller.md) | `caller()` inside a `{% generation %}` block of a macro must be undefined | parity | low | done |
| [0449](0449-host-value-copy-destroy-recursion.md) | A host Value nested deeper than the stack allows cannot be copied or destroyed | robustness | low | done |
| [0450](0450-module-call-collector-quadratic.md) | A module whose calls grow a module-level container walks all of it on every call | robustness | medium | done |
| [0451](0451-python-module-trans-percent-and-range.md) | Python module: `{% trans %}100%{% endtrans %}` prints `100%%`; `range()` prints nothing | api | low | done |
| [0452](0452-str-expandtabs.md) | str.expandtabs is missing from the string methods | parity | low | done |
| [0453](0453-host-sequence-subclass-pprint.md) | pprint of a host list subclass that overrides `__iter__` | api | low | done |
| [0454](0454-stack-canary-hot-frames.md) | Hot frames that gain a stack canary under -fstack-protector-strong | perf | medium | done |
| [0455](0455-debug-checks-by-contract-level.md) | RenderContext's debug-only invariants follow the contract level, not NDEBUG | robustness | low | done |
| [0456](0456-generate-items-folding.md) | generate() items where Jinja2 folds output into one | parity | low | done |
| [0457](0457-python-generate-on-demand.md) | `Template.generate` renders on demand, on the caller's thread | parity | medium | done |
| [0458](0458-include-errors-classes.md) | Include and constructor errors with Jinja2's classes | parity | low | done |
| [0459](0459-render-memory-budget.md) | A memory budget for one render | robustness | medium | done |
| [0460](0460-module-namespace-replaced-self-holding-list-leak.md) | A self-holding list a module call stores in a namespace leaks once a later call replaces it | robustness | medium | done |
| [0461](0461-lazy-async-generate.md) | Lazy async iteration of a render, for Starlette and FastAPI streaming | parity | medium | done |
| [0462](0462-suspended-generate-cycle-leak.md) | A reference cycle through a suspended generator is not collected | robustness | low | done |
| [0463](0463-outer-render-sees-nested-global-write.md) | The outer render does not see a global a nested render changed first | robustness | low | done |
| [0464](0464-lower-upper-tests-cased-letters.md) | `lower` and `upper` tests: a string with no cased letter is neither | parity | medium | done |
| [0465](0465-dotted-filter-test-names.md) | Dotted filter and test names (`x|ns.f`, `x is ns.t`) | parity | low | done |
| [0466](0466-python-format-map-native-attribute.md) | The Python module answers format_map from NativeAttribute, which the engine now has | python | low | done |
| [0471](0471-tuple-of-slices-fold-by-choice.md) | Tuple-of-slices subscripts: folds the engine decides differently from Jinja2 | parity | low | done |
| [0474](0474-loop-call-bound-method-repr.md) | `loop.__call__` prints nothing | parity | low | done |
| [0475](0475-undefined-identity-and-range-extremes.md) | Leftovers of 0413 and 0420: undefined identity, range extremes, repeat messages | parity | low | done |
| [0476](0476-class-attribute-of-values.md) | `x.__class__` of the engine's values | parity | low | done |
| [0477](0477-stopiteration-out-of-render.md) | A StopIteration out of a render is Jinja2's RuntimeError | parity | low | done |
| [0478](0478-render-memory-uncounted-objects.md) | Count the objects the render memory budget leaves out | robustness | low | done |
| [0479](0479-stopiteration-out-of-a-macro-call.md) | A StopIteration out of a macro the template calls is undefined in Jinja2 | parity | low | done |
| [0480](0480-module-call-export-self-holding-leak.md) | A self-holding container a module's call hands a host leaks when the host keeps it | robustness | low | done |
| [0481](0481-nested-render-macro-in-shared-global-use-after-free.md) | A macro a nested render writes into a shared global is called after its template is gone | lifetime | high | done |
| [0482](0482-module-tree-keep-alives.md) | End the trees a module replaced on a source change | robustness | low | done |
| [0483](0483-render-memory-uncharged-release.md) | Give the render memory budget back only what it was charged | robustness | low | done |
| [0484](0484-tuple-of-slices-fold-leftovers.md) | Tuple-of-slices folds the Load check still decides differently from Jinja2 | parity | low | done |
| [0485](0485-list-sort-restore-needs-memory.md) | A failed list.sort() loses the list's items when memory stays spent | robustness | low | done |
| [0486](0486-cycle-walk-needs-memory.md) | Reference cycles leak when memory stays spent at the end of a render | robustness | low | done |
| [0487](0487-nlohmann-allocation-free-release.md) | Release owned nlohmann::json documents without allocating | robustness | low | done |
| [0488](0488-upstream-reports-and-recipes.md) | Report our fixes upstream and update the package recipes | release | low | open |
| [0489](0489-dict-views-type.md) | `d.items()`, `d.keys()` and `d.values()` are lists, not dict views | parity | low | done |
| [0490](0490-class-object-leftovers.md) | Leftovers of 0476: what the engine's class objects still lack | parity | low | done |
| [0491](0491-nested-render-closure-and-self-after-its-end.md) | A nested render's closures and `self` stored in a shared global lose their frames | parity | low | done |
| [0492](0492-nested-render-kept-trees-outside-the-memory-budget.md) | The trees an outer render keeps for its nested renders are outside the memory budget | robustness | high | done |
| [0493](0493-generate-items-markup.md) | generate() items are str where Jinja2 yields Markup | parity | low | done |
| [0494](0494-include-odd-names.md) | Include names Jinja2 rejects with other classes | parity | low | done |
| [0495](0495-strict-undefined-compare-leftovers.md) | StrictUndefined in the tests and methods that compare | parity | low | done |
| [0496](0496-dict-view-leftovers.md) | What dict views still lack after 0489 | parity | low | done |
| [0497](0497-tuple-of-slices-chain-step-folds.md) | A tuple-of-slices fold of one step of a filter chain, and the costs of those folds | parity | low | done |
| [0498](0498-undefined-name-in-include-list.md) | An undefined name in an include's list loses its message in TemplatesNotFound | parity | low | done |
| [0499](0499-stopped-macro-rollback-into-a-sink.md) | A macro that stops after its output reached the sink keeps the RuntimeError | parity | low | done |
| [0500](0500-stopiteration-in-gettext-and-format.md) | A StopIteration out of gettext or str.format is undefined in Jinja2 | parity | low | done |
| [0501](0501-stored-super-deep-chain.md) | A stored `super` called past its block renders without the block's frame | parity | low | done |
| [0502](0502-stored-loop-namespace-assign.md) | A stored recursive loop that sets a namespace attribute fails after its include ended | parity | low | done |
| [0503](0503-replaced-trees-slots-and-failed-calls.md) | Replaced trees that hold a slot, or that a failed call loaded, still stay | robustness | low | done |
| [0504](0504-closure-of-a-stopped-macro-in-with-or-filter-body.md) | A closure made in a `with` or filter body of a stopped macro is kept with the macro's frame | parity | low | done |
| [0505](0505-generate-items-fold-non-literals.md) | generate() items: Jinja2 folds a constant operator, subscript or filter into the text | parity | low | done |
| [0506](0506-stable-map-fresh-allocations.md) | A fresh scope map allocates once more than robin_hood did, and a new name costs more to add | perf | medium | done |
| [0507](0507-name-hash-zero-lane-collisions.md) | Host keys of raw bytes can collide in the name hash whatever its per-process key | robustness | low | done |
| [0508](0508-render-memory-scopes-modules.md) | The render memory budget does not count scope maps, imported modules or closure copies | robustness | medium | done |
| [0509](0509-gettext-call-style-follows-install.md) | The style of a gettext call follows the last install, not the template's load | parity | low | done |
| [0510](0510-percent-format-errors-python-classes.md) | `%` formatting errors carry no Python class | parity | low | done |
| [0511](0511-keyerror-class-of-format-keys.md) | A missing format key raises no KeyError | parity | low | done |
| [0512](0512-per-render-fixed-costs.md) | Per-render fixed costs: the memory budget's per-object charge and the render's setup | perf | medium | done |
| [0513](0513-params-table-render-setup.md) | The params of a render as a flat table, and a slimmer per-render setup | perf | medium | done |
| [0514](0514-shared-library-tls-model.md) | The thread-locals of a shared library: initial-exec TLS model | perf | medium | done |
| [0515](0515-load-plain-text-fixed-cost.md) | The fixed cost of a Load: `Load/plain_text` against inja | perf | medium | done |
| [0516](0516-load-fixed-cost-rest.md) | The rest of a Load's fixed cost: settings compare, sealing, template object | perf | medium | done |
| [0517](0517-nested-load-frees-loading-template.md) | Two Loads from host code inside a template's first Load free the template being loaded | robustness | medium | done |
| [0518](0518-loop-scope-swap-without-storage.md) | A loop that sets no names swaps empty scope maps | perf | medium | done |
| [0519](0519-module-call-fixed-cost-creep.md) | A module call's fixed cost grew 4.3% in three weeks, one named exception at a time | perf | low | done |
| [0520](0520-drift-report-slow-creep.md) | The drift report cannot see creep slower than 3% per 10 merges | perf | low | done |
| [0521](0521-give-kept-nested-trees-back-early.md) | Give the trees kept for nested renders back before the keeper ends, and copy their params lazily | robustness | medium | done |
| [0522](0522-nested-load-other-thread-or-assign.md) | Host code inside a first Load that reloads on another thread, or assigns the template, still frees it | robustness | low | done |
| [0523](0523-dict-view-live-and-set-ops.md) | What dict views still lack after 0496 | parity | low | done |
| [0524](0524-nested-render-generic-params-outlive-host.md) | A nested render's GenericList param stored in a shared global is read after the host freed it | robustness | high | done |
| [0525](0525-nested-render-error-after-storing-closure.md) | A closure stored by a nested render that then fails reads its names as ended | parity | low | done |
| [0526](0526-soft-frame-closure-reads-outer-name.md) | A closure kept past a `filter`, `with` or loop body reads the wrong value of a name the body rebound | parity | low | done |
| [0527](0527-tuple-of-slices-fold-leftovers.md) | Tuple-of-slices folds: StrictUndefined leftovers and the cost of the Load's checks | parity | low | done |
| [0528](0528-plain-import-shared-module-per-change.md) | A module that plain-imports a changing template keeps a shared module per source change | robustness | low | done |
| [0529](0529-stored-self-let-go-stays-counted.md) | A `self` or `super()` stored in a module and let go of keeps the module's slot trees | robustness | low | done |
| [0530](0530-render-memory-callable-and-context-storage.md) | The render memory budget leaves out a macro's function storage and a module context's vectors | robustness | low | done |
| [0531](0531-failed-nested-render-inner-frame-closures.md) | A closure defined in a frame that a failing nested render went out of reads its names as ended | parity | low | done |
| [0532](0532-copy-nested-render-params-lazily.md) | Copy the params of a nested render when a value of them is stored, not on every render | perf | low | open |
| [0533](0533-nested-with-context-module-closure-importer-names.md) | A macro of a module imported with context by a nested render loses the importer's names once that render ends | parity | low | done |
| [0534](0534-fuzz-oldstyle-i18n.md) | Fuzz the oldstyle gettext parser path | robustness | low | done |
| [0535](0535-generate-folded-constant-output.md) | generate() items of constant output that is not a literal | parity | low | done |
| [0536](0536-tuple-of-slices-fold-leftovers-after-0527.md) | Tuple-of-slices folds: generator filters, operator chains and the per-render value | parity | low | done |
| [0537](0537-recursive-loop-closure-keeps-body-stores.md) | A closure kept past a recursive loop loses the names the body stored | parity | low | done |
| [0538](0538-dict-view-walk-leftovers.md) | What dict views and dict walks still lack after 0523 | parity | low | done |
| [0539](0539-nested-trees-held-by-kept-closures-and-loops.md) | Kept closures and a dropped recursive loop still hold nested trees after 0521 | robustness | low | done |
| [0540](0540-str-format-host-dunder-format.md) | str.format ignores a host object's __format__ outside the sandbox | parity | low | done |
| [0541](0541-shared-module-importing-modules-per-change.md) | A replaced shared module that imported modules at its top level stays for the module's life | robustness | low | done |
| [0542](0542-self-in-a-container-keeps-its-capture.md) | A `self` inside a list or dict at an include's top level keeps every replaced tree | robustness | low | done |
| [0543](0543-big-int-binary-form-for-huge-values.md) | Keep a binary form for big integers past the decimal string limit | robustness | low | done |
| [0544](0544-callable-int-params-truncate.md) | A user callable's narrow integer parameter silently truncates its argument | robustness | medium | done |
| [0545](0545-dict-view-set-and-module-leftovers.md) | Sets, module host views and the indent message after 0538 | parity | low | done |
| [0546](0546-tuple-of-slices-fold-check-leftovers.md) | Tuple-of-slices fold check: argument steps, subscript levels, kept values and the per-render constant | parity | low | done |
| [0550](0550-recursive-level-failure-loses-top-names.md) | A failure through a nested level of a recursive loop loses the template's top-level names for its closures | parity | low | done |
| [0551](0551-recursive-closure-earlier-pass-names.md) | A closure of a recursive loop reads a name its last pass did not store from the live frame below | parity | low | done |
| [0552](0552-block-in-stored-macro-of-nested-render.md) | A block inside a macro a nested render stored renders empty once that render has ended | parity | low | done |
| [0553](0553-dict-walk-readd-by-erase-epoch.md) | A dict walk misses a key erased and added again when the entry's address is reused | parity | high | done |
| [0554](0554-fold-check-argument-steps.md) | Tuple-of-slices fold check: candidates inside arguments and literal items | parity | low | open |
| [0555](0555-strict-fold-errors-outside-tuple-slices.md) | Strict undefined fold errors outside tuple-of-slices templates | parity | low | done |
| [0556](0556-strict-output-fold-error.md) | Strict output whose fold fails with an error that is no UndefinedError | parity | low | done |
| [0557](0557-make-module-filter-policies.md) | Macros of a module keep the filter policies of the load | parity | low | done |
| [0558](0558-python-derived-context-in-loop-bodies.md) | `pass_context` lookups: loop targets, `with` names and macro locals, and Jinja2's derived Context | parity | low | done |
| [0559](0559-python-lent-class-globals-as-python-objects.md) | Python module: a lent `range` is not Python's `range` | parity | low | done |
| [0560](0560-ended-block-in-stored-macro-sees-inner-frames.md) | A block in a macro stored by a nested render that failed renders nothing | parity | low | done |
| [0561](0561-engine-set-hash-index-and-live-loop.md) | The engine's set has no hash index, and a loop over a set changed in its body goes on | robustness | low | done |
| [0562](0562-pprint-self-containing-container.md) | pprint of a list or dict that contains itself fails with a recursion error | parity | low | done |
| [0563](0563-key-value-pair-tuple-methods.md) | A dictsort or items pair has no tuple methods | parity | low | done |
| [0564](0564-reject-constants-past-str-digit-limit.md) | Reject integer constants past 4300 digits that survive folding | parity | low | done |
| [0565](0565-set-methods-slow-on-msvc-debug.md) | Set methods over a big range are thousands of times slower in MSVC Debug than in a GCC Debug build | performance | medium | done |
| [0566](0566-huge-host-big-int-converts-per-access.md) | Stop converting a huge host BigInt on every access | robustness | low | done |
| [0567](0567-stored-closure-reaching-module-through-capture.md) | A stored closure that reaches a call's module only through its capture keeps the module | parity | low | done |
| [0568](0568-huge-int-index-and-range-bound.md) | Render a huge integer used as a list index or a range() bound as Python does | robustness | low | done |
| [0569](0569-load-fold-cpu-budget.md) | Bound the CPU the Load's fold check spends on dead constant code | robustness | low | done |
| [0570](0570-volatile-statement-folds.md) | Statement expressions in volatile code, and what TryFoldTruth catches | parser | low | done |
| [0571](0571-tuple-index-bounds-method-name.md) | Tuple and list index bounds, and a bound method's __name__ | parity | low | done |
| [0572](0572-nested-item-cells-never-dropped.md) | A template module keeps the cell of every nested item it wrote, one per call | robustness | medium | done |
| [0573](0573-cycle-through-owned-argument-cell.md) | A cycle through the cell of a module call's owned argument keeps it for the module's life | robustness | medium | done |
| [0574](0574-make-module-shared-without-engine-globals.md) | `make_module(shared=True)` keeps the engine's own globals | parity | low | done |
| [0575](0575-module-object-parity-leftovers.md) | What a live module object still lacks of Jinja2's, short of shared mutable data | parity | low | done |
| [0576](0576-fuzz-render-pr-timeout.md) | The pull-request `fuzz render` job runs close to its 45-minute timeout | ci | medium | done |
| [0577](0577-big-int-radix-ops-slower-than-python.md) | Huge-integer bit_count and power-of-two formatting are slower than Python | perf | medium | done |
| [0578](0578-loop-dict-view-fixed-cost.md) | Win back the for-loop start cost that the live dict views added | perf | medium | done |
| [0579](0579-render-fixed-cost-creep-2026-11.md) | Render rows crept +1-2% in the week to 2026-11-23, in steps under the bar | perf | low | done |
| [0580](0580-stored-block-of-an-extending-include-lost.md) | A block stored from inside an extending include renders nothing two calls later | parity | low | done |
| [0581](0581-failed-include-kept-self-loses-frame-names.md) | A `self` an include stored before it failed reads the include's names as undefined | parity | low | done |
| [0582](0582-host-operator-followups.md) | Host operators: the leftovers of task 0381 | parity | low | done |
| [0583](0583-python-own-globals-outside-a-lent-call.md) | Python module: Python's `range` given to a template outside a lent call is not the template's `range` | parity | low | done |
| [0584](0584-block-in-scoped-block-loses-loop-names.md) | An unscoped block nested in a scoped block does not see the loop around them | parity | low | done |
| [0585](0585-int-format-zero-pad-prefix-grouping.md) | Integer format specs: `#` with zero padding, grouped zero padding, `,` with a binary base | parity | low | done |
| [0586](0586-closure-in-module-top-level-with-loses-outer-names.md) | A closure defined in a `with` at a module's top level reads the module's names as undefined on later calls | parity | low | done |
| [0587](0587-set-erase-and-update-stay-linear.md) | The engine's set still spends O(n) per remove, pop and update | robustness | low | done |
| [0588](0588-fold-budget-charges-big-int-work.md) | Charge the Load's fold budget for the size of big-integer work | robustness | low | done |
| [0589](0589-ext-debug-extension.md) | `jinja2.ext.debug`: implement `{% debug %}` or record it as deliberate | parity | low | done |
| [0590](0590-choiceloader-fallback-test.md) | Pin `ChoiceLoader` behaviour: several handlers on one prefix | parity | low | done |
| [0591](0591-cell-protocol-inductive-invariant.md) | Find the cell protocol's inductive invariant | robustness | low | open |
| [0592](0592-load-reads-after-many-sets-quadratic.md) | Load: name reads after many `set`s in one body cost reads x sets | robustness | low | done |
| [0593](0593-set-index-per-set-and-cloned-walk-size.md) | Set leftovers after 0587: an index object per set, a cloned walk's size, intersection_update | robustness | low | done |
| [0594](0594-module-object-read-as-dict-in-another-render.md) | A module's namespace, cycler or joiner passed to another render is read there as a dict | parity | low | done |
| [0595](0595-missing-method-call-is-undefined-error.md) | Calling a missing method of a str, number or list raises TemplateRuntimeError, not UndefinedError | parity | low | done |
| [0596](0596-stored-self-block-of-scoped-block-loses-derived-context.md) | A `self` block or `super` stored in a scoped block and called after the loop loses the derived context | parity | low | done |
| [0597](0597-import-with-context-in-loop-loses-loop.md) | A module imported with context in a loop does not see the loop's `loop` | parity | low | done |
| [0598](0598-failure-in-module-top-level-with-drops-stored-closure.md) | A failure inside a module's top-level `with` drops the names its stored closure reads | parity | low | done |
| [0599](0599-public-big-int-words-form.md) | A words form in the public BigInt | robustness | low | open |
| [0600](0600-whole-tree-tidy-backlog.md) | clang-tidy: 304 hits on master; the weekly whole-tree job has never been green | style | high | done |
| [0601](0601-tidy-ratchet-leaks.md) | clang-tidy ratchet: hits on unchanged lines pass the pull-request job, and a red weekly run is silent | ci | high | done |
| [0602](0602-tidy-python-fuzz-bench.md) | clang-tidy never sees `python/src/`, `fuzz/` or `bench/` | ci | medium | done |
| [0603](0603-tidy-memory-safety-checks.md) | clang-tidy does not check the memory-safety style the project asks for | style | medium | done |
| [0604](0604-reflected-shared-ptr-cell-never-dropped.md) | A module keeps the cell of a reflected `shared_ptr` it wrote, one per call | robustness | low | done |
| [0605](0605-pprint-safe-key-host-errors.md) | pprint's `_safe_key` with host objects: catch only the TypeError, also inside a tuple key | parity | low | done |
| [0606](0606-bindings-tidy-whole-file-mode.md) | clang-tidy ratchet for the bindings job: it still reports changed lines only | ci | medium | done |
| [0607](0607-stored-self-derived-context-residuals.md) | A stored `self` or super() misses the scoped block's derived context in the shapes 0596 left | parity | low | done |
| [0608](0608-failure-in-macro-body-frame-keeps-closure-names.md) | A failure out of a loop or `with` in a macro body drops the names its stored closure reads | parity | low | done |
| [0609](0609-import-loop-retention-and-small-gaps.md) | An import in a loop keeps ~5 KB per pass, and two small `super`/include gaps | robustness | low | done |
| [0610](0610-module-object-method-in-another-render.md) | A module object's method read in another render prints empty, and a cycler's items is a list | parity | low | done |
| [0611](0611-render-globals-snapshot-without-copy.md) | A render reads the thread's globals snapshot without a shared_ptr copy | perf | low | done |
| [0612](0612-scheduled-fuzz-health-and-alerts.md) | Triage the nightly fuzz findings and alert on red scheduled runs | robustness | high | done |
| [0613](0613-rival-refresh-and-robustness-column.md) | Compare with today's rivals, including llama.cpp's own engine, and add a robustness column | perf | high | done |
| [0614](0614-hub-chat-template-sweep.md) | Sweep the chat templates of the most-used Hugging Face models | parity | high | done |
| [0615](0615-footprint-and-portability-report.md) | Measure footprint and portability against the rivals | build | medium | in-progress |
| [0616](0616-count-based-linearity-tests.md) | Check linearity by counting work instead of timing it | ci | medium | done |
| [0617](0617-public-roadmap.md) | Publish a public roadmap | docs | medium | done |
| [0618](0618-stable-c-api.md) | A stable C API for bindings and C++-ABI-averse hosts | api | medium | done |
| [0619](0619-cli-render-and-check.md) | A command-line tool: `jinja2cpp render` and `jinja2cpp check` | build | medium | done |
| [0620](0620-llm-runtime-integration-kit.md) | An integration kit for LLM runtimes | docs | medium | in-progress |
| [0621](0621-supply-chain-trust-signals.md) | Supply-chain trust signals: Scorecard, signed provenance, SBOM on the release | release | medium | in-progress |
| [0622](0622-more-package-managers.md) | Recipes for more package managers | release | low | in-progress |
| [0623](0623-release-launch-plan.md) | A launch plan for 2.0 | release | medium | in-progress |
| [0624](0624-nightly-differential-resource-caps.md) | Make the nightly differential check survive memory-hungry seeds | robustness | high | done |
| [0625](0625-bound-method-sameas.md) | A bound method read twice is one object (`is sameas`) | parity | low | done |
| [0626](0626-top-level-scoped-block-stored-self-snapshot.md) | A `self` stored in a scoped block at the template's top level reads the top level live | parity | low | done |
| [0627](0627-nested-render-closure-bookkeeping-instructions.md) | Win back the nested-render instructions batch 16 A's closure bookkeeping costs | perf | low | open |
| [0628](0628-namespace-attr-store-cached-base.md) | Find a namespace attribute store's base through the lookup cache | perf | medium | done |
| [0629](0629-namespace-attr-store-without-string.md) | Store a namespace attribute without building a std::string and hashing it again | perf | low | done |
| [0630](0630-tuple-target-small-vector.md) | Unpack tuple loop and set targets without a heap vector | perf | medium | done |
| [0631](0631-prime-lookup-cache-on-new-set.md) | Prime the lookup cache when a set adds a new name | perf | low | dropped |
| [0632](0632-bench-row-page-style-root-sets.md) | Add a page-style bench row with root sets, extends, blocks and include | perf | low | open |
| [0633](0633-host-held-loop-cycle-leak.md) | A cycle through a loop frame that the host also holds leaks | robustness | medium | done |
| [0634](0634-load-creep-name-resolver-2026-11.md) | Load rows crept +0.3-1.5% in the week to 2026-11-29, in steps under the bar | perf | low | done |
| [0635](0635-list-walk-and-format-creep-2026-11.md) | Win back the list-walk, `%d` and list-copy costs the week's parity work added | perf | low | done |
| [0636](0636-prompt-escape-leak-release-build.md) | Prompt-mode escaping lets a special token through in a clang RelWithDebInfo build | security | high | done |
| [0637](0637-loader-fuzz-memory-growth.md) | The loader fuzz target's memory grows until libFuzzer reports out-of-memory | robustness | medium | done |
| [0638](0638-macro-in-unscoped-block-of-top-level-scoped-block-reads-live.md) | A macro in an unscoped block inside a top-level scoped block reads the top level live | parity | low | done |
| [0639](0639-stored-self-call-rebuilds-self-per-call.md) | A call of a stored `self` block rebuilds the whole `self` on every call | robustness | medium | done |
| [0640](0640-module-exports-bound-method-variable.md) | A module's variable that holds a bound method is exported | parity | low | done |
| [0641](0641-alloc-failure-harness-address-dependent-output.md) | The allocation-failure fuzz target compares renders whose output hides an address | robustness | medium | done |
| [0642](0642-prompt-escape-fuzz-str-methods.md) | Teach the prompt_escape fuzz grammar the Markup str methods | security | medium | done |
| [0643](0643-bound-method-self-and-class-method-sameas.md) | A bound method's `__self__` and a class's method read twice are not `sameas` | parity | low | done |
| [0644](0644-self-block-call-in-scoped-body-reads-top-level-live.md) | A block that `self.b()` calls in a scoped block's body reads the top level live | parity | low | done |
| [0645](0645-stored-super-reads-parent-top-level-undefined.md) | A stored `super` called later reads the parent's top-level names as undefined | parity | low | done |
| [0646](0646-nested-render-frees-credit-outer-budget.md) | What a nested render's collector frees at its end credits the outer render's memory budget | robustness | medium | done |
| [0647](0647-nightly-fuzz-oom-inner-strings.md) | Nightly fuzzing red since 2026-12-06: inner render strings pass the limits, ASan keeps freed memory, the differential check outgrows its cap | robustness | high | done |
| [0648](0648-nightly-corpus-merge-never-finishes.md) | The nightly corpus merge never finishes in its 20 minutes, so the fuzz corpora only grow | robustness | medium | done |
| [0649](0649-module-collector-ends-after-its-limits.md) | A template module's call collector ends after its limits, crediting the budget in place then | robustness | low | done |
| [0650](0650-scoped-block-closure-of-include-reads-later-top-level-set.md) | A macro a scoped block of an include defines reads a name the include's top level sets after the block | parity | low | done |
| [0651](0651-recursive-loop-inner-level-closure-loses-outer-names.md) | A macro an inner level of a recursive loop defines loses the names outside the loop once stored | parity | low | done |
| [0652](0652-inner-string-write-path-cost.md) | Win back the write-path cost of 0647's inner-string checks (#1072) | perf | low | done |
| [0653](0653-cycler-joiner-class-function-leftovers.md) | Leftovers of a class's method functions: `__func__`, Joiner.__call__, loop.cycle.__self__, read allocations | parity | low | done |
| [0654](0654-recursive-loop-call-of-undefined-skips-else.md) | loop(undefined) skips the level's `else` | parity | low | done |
| [0655](0655-loop-closure-reads-global-the-body-read.md) | A closure kept past a loop reads a global the body read; Jinja2 reads it as missing | parity | low | done |
| [0656](0656-recursive-loop-else-holding-only-dropped-output.md) | A recursive loop's `else` holding only output the parser drops counts as empty | parity | low | done |
| [0657](0657-bench-readme-engine-tables-stale.md) | Refresh the engine tables in bench/README.md | perf | low | done |
| [0658](0658-namespace-attr-store-ignores-later-local-set.md) | A namespace attribute store ignores that a later `set` makes the name local | parity | low | done |
| [0659](0659-extends-parent-entry-bindings-see-child-sets.md) | A parent template's entry bindings keep names the child set at its top level | parity | low | done |
| [0660](0660-filter-argument-evaluated-per-item.md) | A filter's argument expression runs once per item, or never, instead of once | parity | low | done |
| [0661](0661-host-callable-string-view-into-own-params.md) | A host callable that returns a string_view into its own arguments is a use after free | robustness | medium | done |
| [0662](0662-recursion-guard-on-small-stacks.md) | Template recursion overflows a thread stack of 128 KiB or less | robustness | medium | done |
| [0663](0663-closure-past-loop-include-with-context-reset-names.md) | A closure past its loop that includes with context: the names the loop reset | parity | low | done |
| [0664](0664-template-cache-same-second-and-deleted-files.md) | The template cache misses a file rewritten in the same second, and a deleted file | api | low | done |
| [0665](0665-host-results-views-into-call-temporaries.md) | Other host results can still be string views into the call's temporaries | robustness | medium | done |
| [0666](0666-if-condition-too-deep-error-code.md) | A too-deep `if` or `elif` condition is ExpectedExpression, not RecursionLimitExceeded | parity | low | done |
| [0667](0667-msvc-runtime-option-ignored.md) | `JINJA2CPP_MSVC_RUNTIME_TYPE=/MT` does not give a static-CRT library | build | medium | done |
| [0668](0668-closure-past-loop-alias-of-reset-names.md) | A closure past its loop: copies of a reset name, a sibling macro's store, ResolveResets load time | parity | low | done |
| [0669](0669-entry-binding-stored-back-from-namespace.md) | A top-level entry binding stored back from a namespace stays an entry binding | parity | low | done |
| [0670](0670-view-into-a-map-a-callable-made.md) | A string view read from a map a callable made can outlive the map | robustness | medium | done |
| [0671](0671-ci-toolchain-install-slow-ubuntu-mirror.md) | CI jobs die in the toolchain install when the Azure Ubuntu mirror is slow | ci | low | done |
| [0672](0672-chain-scope-of-modules-and-aliases.md) | Inheritance chains in a module, in closures kept past an include, and names a child's top level only reads | parity | low | done |
| [0673](0673-dict-items-loop-cost.md) | `for k, v in dict.items()` over a large dict costs 3,300 instructions and 4 allocations an item | perf | medium | done |
| [0674](0674-extends-macro-render-vs-tera.md) | Small `extends` + macro pages render 1-13% behind Tera | perf | low | done |
| [0675](0675-kept-closure-blocks-and-rerun-frames.md) | Kept closures: a block in a macro of a scoped block, and a frame that runs again | parity | low | done |
| [0676](0676-entry-binding-load-time-quadratic.md) | Load time of entry bindings grows with reads times nesting, and with parameters times stores | perf | low | done |
| [0677](0677-kept-super-loses-its-capture.md) | A `super()` read by a kept macro loses its context once another holder of `super` lets go | parity | medium | done |
| [0678](0678-output-provenance-spans.md) | Tell the host which parts of a rendered prompt came from untrusted values | perf | low | open |
| [0679](0679-robustness-column-in-ci.md) | Run the robustness column on a schedule and on the release candidate | ci | low | done |
| [0680](0680-pkgconfig-external-deps-miss-expected-lite.md) | jinja2cpp.pc of an external-deps build does not find expected-lite | release | medium | done |
| [0681](0681-gcc-15-release-strict-warnings.md) | Release build fails with GCC 15 under the default strict warnings | build | high | done |
| [0682](0682-cli-reads-yaml-data.md) | `jinja2cpp render --data` reads YAML | build | low | done |
| [0683](0683-cli-check-lints-unknown-filter-in-condition.md) | `jinja2cpp check` lints an unknown filter or test in a condition | build | low | done |
| [0684](0684-cli-windows-non-ascii-paths.md) | `jinja2cpp` on Windows reads non-ASCII paths | build | low | done |
| [0685](0685-dict-subclass-own-items.md) | A host `dict` subclass that overrides `items()` | parity | low | done |
| [0686](0686-pprint-userdict-and-friends.md) | `pprint` of `UserDict`, `OrderedDict`, `defaultdict` and `ChainMap` wider than a line | parity | low | done |
| [0687](0687-kept-super-sees-child-block-names.md) | A `super()` kept past its block sees the names the child block set | parity | medium | done |
| [0688](0688-host-dict-walk-reads-live.md) | A walk over a host's dict does not see the template's changes to it | parity | low | done |
| [0689](0689-dictsort-pair-as-tuple-argument.md) | A dictsort pair is no tuple to the consumers that take one by `AsList` | parity | low | done |
| [0690](0690-conan-online-pin-check-red-on-master.md) | The `--online` Conan pin check is red on master | ci | medium | done |
| [0691](0691-conan-pins-follow-conancenter.md) | Move the pins ConanCenter is ahead on: fmt 12.2.1, fast_float 9.0.1, Boost 1.93.0 | ci | medium | done |
| [0692](0692-cli-yaml-reader-leftovers.md) | `jinja2cpp` YAML reader: leftovers of 0682 | build | low | done |
| [0693](0693-kept-super-in-block-reached-by-super.md) | Kept super(): a block rendered through super(), a block that also stores `self`, a nested block after an include | parity | low | done |
| [0694](0694-generic-list-incomplete-iterator-gcc15.md) | `GenericList::begin()` with an incomplete iterator breaks nlohmann's range probing under GCC 15 | api | medium | done |
| [0695](0695-conan-cmake-consumers-miss-expected-lite.md) | Conan rows: the CMake consumers of the installed package do not see expected-lite either | release | medium | done |
| [0696](0696-two-item-tuple-one-allocation.md) | A tuple of two the template makes costs three allocations | perf | low | open |
| [0697](0697-bazel-test-gaps.md) | Bazel: the test cases and targets the first module leaves out | build | low | done |
| [0698](0698-bazel-central-registry-submission.md) | Publish the Jinja2C++ module to the Bazel Central Registry | release | medium | open |
| [0699](0699-library-size-code-not-data.md) | A static Jinja2C++ program adds 9.3 MB; the rivals add 0.3-0.5 MB | perf | medium | done |
| [0700](0700-run-cross-built-smoke-programs.md) | Run the Android and iOS smoke programs, not only build them | ci | low | in-progress |
| [0701](0701-werror-clean-on-ndk-and-wasm.md) | Make the library -Werror clean for Android (NDK Clang) and Emscripten | build | medium | done |
| [0702](0702-comparison-report-remaining-sections.md) | Comparison report: publish it on the site and add the sections 0246 left out | docs | medium | done |
| [0703](0703-block-body-name-aliases.md) | Kept closures: a name a block only reads, and a block called from one | parity | low | done |
| [0704](0704-extends-leftovers.md) | `self` of a child template, `super.super`, a tuple block set with an attribute, and the cost of 0659 | parity | low | done |
| [0705](0705-python-free-threaded-wheel.md) | Python module: free-threaded (cp314t) wheel after a TSan run | build | low | open |
| [0707](0707-host-items-leftovers.md) | Leftovers of the host `items()` reading (0685) | parity | low | done |
| [0708](0708-pprint-layout-of-collections-subclasses.md) | `pprint` layout of a subclass of OrderedDict, Counter, deque and the rest | parity | low | done |
| [0709](0709-gcc-inline-budget-hot-helpers.md) | Render speed rests on GCC's per-file inline budget | perf | medium | done |
| [0710](0710-narrow-only-build-option.md) | A narrow-only build: JINJA2CPP_WITH_WIDE_STRINGS=OFF | api | low | open |
| [0711](0711-load-and-module-call-creep-2026-12.md) | Load of `{{ }}` and a kept module call crept +0.7-2% in the week to 2026-12-27 | perf | low | done |
| [0712](0712-pypi-publish-job.md) | Publish the Python wheels to PyPI on a tag | release | high | in-progress |
| [0713](0713-module-map-items-slower-than-jinja2.md) | The Python module is slower than Jinja2 on `minijinja_map_items` | perf | medium | done |
| [0714](0714-json-integers-beyond-64-bits.md) | A JSON integer beyond 64 bits reaches a template as a float | api | low | done |
| [0715](0715-mingw-shared-library-exports.md) | The MinGW shared library does not export `Template` | build | medium | done |
| [0716](0716-kept-closure-self-leftovers.md) | Kept closures and `self`: what the random comparison of 0703 and 0704 still finds | parity | low | done |
| [0717](0717-kept-block-reference-markup.md) | A kept block reference is Markup under the caller's autoescape, not its own template's | parity | high | done |
| [0718](0718-macos-jobs-lose-their-runner.md) | Half of the macOS runs lose a job because no runner comes | ci | high | in-progress |
| [0719](0719-dependabot-requirements-constraint-cycle.md) | Dependabot's uv update fails: two requirements.in files constrain each other | ci | medium | open |
| [0720](0720-type-names-in-operator-errors.md) | Operator errors name Markup 'str' and a groupby group 'tuple' | parity | low | done |
| [0721](0721-host-tuple-in-module-macro-prints-as-list.md) | A Python tuple given to a macro of a module object prints as a list | parity | low | done |
| [0722](0722-python-module-other-pair-walks.md) | The Python module's other walks over pairs are slower than Jinja2's | perf | low | done |
| [0723](0723-values-borrowed-from-a-temporary-host-object.md) | A value borrowed from a temporary host object outlives it | robustness | high | done |
| [0724](0724-autoescape-tag-leftovers.md) | `{% autoescape %}`: a name of an ended body, and a body left by `break` | parity | medium | done |
| [0725](0725-filtered-loop-unpacks-item-twice.md) | A filtered loop unpacks a one-shot item twice | parity | low | done |
| [0726](0726-ordered-map-erase-swap-msvc-debug.md) | OrderedMap erase and swap may still walk MSVC's iterator chain in Debug builds | performance | low | done |
| [0727](0727-reflect-ordered-json-items-quadratic.md) | `d.items()` over an `ordered_json` object is quadratic | perf | medium | done |
| [0728](0728-ordered-map-erase-libstdcxx-debug.md) | OrderedMap erase is quadratic under libstdc++'s debug containers | performance | low | open |
| [0729](0729-kept-block-closures-entry-names.md) | Kept closures of a block: a name the parent reads before it stores it, and the memory of unset names | parity | low | done |
| [0730](0730-json-integers-past-the-double-range.md) | A JSON integer of more than about 309 digits is rejected by the tool and the playground | api | low | open |
| [0731](0731-quadratic-steps-without-a-deadline.md) | Single steps that take quadratic time where the host sets no `maxRenderTime` | perf | medium | done |
| [0732](0732-bound-json-lookups-scan.md) | Lookups by key in a bound `ordered_json` object scan its members | perf | low | done |
| [0733](0733-sort-keys-scratch-bound.md) | The keys of a sort by many attributes are held to no limit | api | medium | done |
| [0734](0734-ubsan-null-renderlimits-gcc.md) | UBSan reports a member access on a null `RenderLimits` in a GCC sanitizer build | robustness | low | done |
| [0735](0735-module-argument-dict-keys-become-strings.md) | A dict given to a module macro gets its keys turned into strings | parity | low | done |
| [0736](0736-include-without-context-buffers.md) | Decide two accidents of Jinja2's generated code: an include without context in a buffered body, and a name a call block reads | parity | low | done |
| [0737](0737-one-nan-object-is-two-groups.md) | `groupby` puts two items with the same NaN object in two groups | parity | low | done |
| [0738](0738-dict-filters-render-a-snapshot-when-a-value-changes-the-dict.md) | `xmlattr` and `urlencode` do not raise when a value changes the dict | python | low | open |
| [0739](0739-markup-dict-keys.md) | A Markup used as a dict key comes back as a plain string | parity | low | open |
| [0740](0740-sum-of-lists-is-quadratic.md) | `sum(start=[])` copies the list it builds for each item | perf | low | open |
| [0741](0741-markupsafe-3-0-4-striptags.md) | MarkupSafe 3.0.4 strips tags by other rules than the pinned 3.0.3 | parity | low | done |
| [0742](0742-package-managers-ready-for-the-tag.md) | Have every package manager ready before the 2.0 tag | release | high | in-progress |
| [0743](0743-site-install-pages-after-the-tag.md) | Website: how to install 2.0 from each package manager | docs | high | open |
| [0744](0744-fuzz-uncovered-input-surface.md) | Fuzz the input surface that no target reached | robustness | medium | done |
| [0745](0745-power-of-a-negative-base.md) | `**` with a negative base differs from Jinja2 in two ways | parity | low | done |
| [0746](0746-fuzz-python-module-conversions.md) | Fuzz the Python module's conversion of Python objects | robustness | medium | done |
| [0747](0747-literal-slice-bound-no-index-in-output.md) | A printed literal slice with a bound that is no index raises | parity | low | done |
| [0748](0748-copied-cycler-races-with-module.md) | A cycler a module exports as a copy races with the module's calls | robustness | medium | done |
| [0749](0749-project-name-in-headers-and-messages.md) | Write Jinja2Cpp in the header comments and messages users see | style | low | open |
| [0750](0750-steps-by-length.md) | A step on a long string costs `maxRenderSteps` as much as one on a letter | robustness | low | open |
| [0751](0751-kept-loops-in-the-list-they-walk-leak.md) | Loops kept in the list they walk leak after a `break` | robustness | high | done |
| [0752](0752-long-fuzz-campaign.md) | Fuzz for hours before the release, not after it | robustness | high | in-progress |
| [0753](0753-lazy-lists-hide-what-they-hold.md) | A repeated list and a `dictsort` pair hide what they hold from the cycle collector | robustness | medium | open |
| [0754](0754-centipede-as-second-fuzz-engine.md) | Try Centipede, FuzzTest's engine, on the targets we have | robustness | medium | in-progress |
| [0755](0755-engine-differences-from-module-fuzzing.md) | Engine differences from Jinja2 that the module fuzzer found | parity | low | open |
| [0756](0756-module-duck-typed-host-objects.md) | The Python module asks an object for less than Jinja2 does | parity | low | open |
| [0759](0759-captured-names-outside-memory-budget.md) | The names a closure captures are not counted against maxRenderMemory | robustness | low | open |
| [0764](0764-slice-fold-inside-operators-and-statements.md) | A literal slice with a bound that is no index raises inside an operator or a statement | parity | low | open |
| [0765](0765-fromkeys-and-wide-percent-c-surrogate.md) | `dict.fromkeys` is no method, and `%c` of a surrogate breaks in wide templates | parity | low | open |
| [0766](0766-release-2-deliberate-list-out-of-date.md) | The deliberate list in docs/release-2.0.md section 5 is out of date | docs | low | open |
| [0767](0767-host-keeps-every-copy.md) | A host that keeps every value a render gave it pays for each release with a walk of all items | robustness | medium | open |
| [0768](0768-module-export-cycle-leaks.md) | Two small leaks of a cycle that a template module handed the host | robustness | low | open |
| [0769](0769-shared-json-document-emptied-under-a-weak-ptr.md) | A shared JSON document is emptied while a `weak_ptr` can still reach it | robustness | high | done |
| [0770](0770-shared-values-safe-by-type.md) | Values that several owners share are safe to change by their type, not by a check at each caller | robustness | high | done |
| [0771](0771-python-pair-reuse-by-count.md) | The Python module reuses a pair after reading a `shared_ptr` count | robustness | low | open |
