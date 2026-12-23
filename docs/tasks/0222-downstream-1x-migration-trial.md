---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1115
priority: high
area: release
depends: [0077]
touches: [test/migration/, scripts/check_migration.py, scripts/jinja2cpp_migrate.py]
shares: [.github/workflows/linux-build.yml, .github/workflows/windows-build.yml, MIGRATION.md]
---
# Prove a downstream upgrade from 1.3.2 to 2.0

**Problem.** 0077 proposes testing the migration tool against our own old-style
tests. That does not show how an external application upgrades custom accessors,
reflection, filesystem handlers, callables and templates whose behavior changed.
Successful compilation alone can hide changed rendered output.

**Proposal.** Keep migration-tool implementation and MIGRATION.md in 0077. Add a
separate downstream trial: select a maintained consumer with its owner's agreement,
or commit a small self-contained consumer fixture modeled on these public extension
points. Record its origin and license; do not copy private application code.

Build the original fixture against 1.3.2, then migrate a disposable copy against the
candidate's installed package. Exercise renamed Settings fields and Value methods,
a custom list/map accessor, reflection, a context-aware callable, a loader, and
representative rendering. Pin expected template changes such as None/undefined,
whitespace, value printing, format syntax and macro scoping rather than requiring
the old and new outputs to be identical. Separate automatic edits from manual ones.

Run the repeatable fixture in CI. Cover the compiler diagnostic formats promised by
0077 there; do not duplicate the migration tool's parser tests in this task. Feed
findings and the tested upgrade transcript back to the migration documentation.

**Done when.** The original consumer builds/runs with 1.3.2, the migrated consumer
builds/runs against the installed RC, expected behavior changes are asserted, and
the documented remaining manual edits match the trial. Unsupported cases fail with
actionable guidance rather than being silently skipped.

**Result (2026-12-23, PR #1115).** The consumer is a fixture written for this repository
(`test/migration/downstream/`, MPL-2.0), not a third-party application. `scripts/check_migration.py`
builds it against 1.3.2 through `add_subdirectory` (1.3.2's `cmake --install` fails in its
default internal mode and installs no version file), migrates a copy and builds it against the
installed package, and pins three outputs: 1.3.2, 2.0 on the unedited templates, 2.0 after the
manual edits. CI: gcc-12 with 1.3.2, clang-20 and MSVC on the 2.0 side. The trial added four
fixes to `jinja2cpp_migrate.py` (-lite `optional`/`string_view` names, `CreateEnumerator` and
`MakeEmptyListEnumeratorPtr` reports, `EmptyValue` rewrite because GCC does not warn, one report
per line) and corrected three MIGRATION.md rows; MIGRATION.md "A worked upgrade" lists the
automatic and manual edits.
