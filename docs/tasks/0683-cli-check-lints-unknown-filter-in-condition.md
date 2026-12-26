---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1158
priority: low
area: build
depends: [0619]
touches: [tools/cli/, test/cli/, docs/cli.md]
---
# `jinja2cpp check` lints an unknown filter or test in a condition

**Problem.** Found by `jinja2cpp check` (0619). Jinja2 3.1.6 and Jinja2C++ agree that a template
loads when it names an unknown filter or test in the condition of an `if` or `elif` or of an
`a if cond else b` expression, and fails only when the condition is evaluated (checked against the
pinned oracle: `{% if q|nosuch %}`, `{% if q is nosuch %}` and `{{ 1 if q is nosuch else 2 }}` load;
`{% set y = q is nosuch %}` and `{% for i in x if i is nosuch %}` fail at load). A branch that does
not run hides the error, so a linter that only loads the template does not see it.

**Proposal.** Not an engine change, which would diverge from Python. Give `check` its own finding
(`unknown_filter_or_test`, a warning) by a scan that needs no AST: either a public way to list the
filter and test names a template uses (for example next to `FindUndeclaredVariables`, a public API
decision for Ruslan), or a render of the template with every condition forced, which has no
sound form. Pick the API route if a lint is wanted at all.

**Done when.** `check` warns for the three shapes above, with a case in `test/cli/cli_test.cpp`,
and the known gap in `docs/cli.md` is gone; or the task is dropped for lack of an API.
