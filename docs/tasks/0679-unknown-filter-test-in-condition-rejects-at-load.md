---
status: open
priority: medium
area: parity
depends: []
touches: [src/expression_parser.cpp, src/expression_evaluator.cpp, test/parity/cases/tests.py, test/parity/cases/filters.py, test/parity/divergences/]
---
# An unknown filter or test in a condition is rejected at load, as Jinja2 does

**Problem.** Found by `jinja2cpp check` (0619). Jinja2 raises TemplateAssertionError when it
compiles a template that names a filter or test that does not exist, wherever it stands. Jinja2C++
does so at load (0193) except in a condition: `{% if x|nosuch %}`, `{% if x is nosuch %}`,
`{% elif x is nosuch %}` and `{{ 1 if x is nosuch else 2 }}` load, and fail only when the condition
is evaluated, so a branch that does not run hides the error. A linter cannot report it, and
`{% set y = x is nosuch %}` and `{% for i in x if i is nosuch %}` are reported at load, which shows
that only the condition paths lack the check. `tests.unknown_test_in_unused_branch` pins the `{% if false %}` case; the live-condition shapes are not in the
corpus.

**Proposal.** Resolve filter and test names in the condition expressions where the rest of the
expression parser does (the same lookup as 0193), keeping whatever the dead-branch cases of the corpus expect.
Add the four shapes above to `test/parity/cases/tests.py` and `filters.py`, regenerate the
expectations with the pinned Python, and list them in `divergences/` first if the fix lands
separately.

**Done when.** The four shapes fail at load with the location of the name, `jinja2cpp check`
reports them (add a case to `test/cli/cli_test.cpp`, and drop the known gap from `docs/cli.md`), and
Load/* in `bench/count.py` is unchanged.
