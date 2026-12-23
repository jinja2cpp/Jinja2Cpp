---
status: done
priority: low
area: parity
depends: []
touches: [src/template_parser.cpp#ParseIf, python/src/errors.cpp, python/src/environment.cpp, python/jinja2cpp/environment.py, python/jinja2cpp/integrations/transformers.py, python/jinja2cpp/fallback.py, python/tests/test_fallback.py, python/tests/test_chat_templates.py]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1125
---
# A too-deep `if` or `elif` condition is ExpectedExpression, not RecursionLimitExceeded

**Problem.** Found by the 0662 thread (PR #1114). `StatementsParser::ParseIf` and `ParseElIf` replace every error
of the condition with `ExpectedExpression`, `RecursionLimitExceeded` included: `{% if ` + 5000 `(` + `1` + 5000
`)` + ` %}` fails to load as a syntax error, where `{{ ... }}`, `{% set %}`, `{% for %}` and the other tags report
`RecursionLimitExceeded`, and Python Jinja2 3.1.6 raises RecursionError for all of them. The same happens when the
thread's stack runs short in the condition (a small ASan stack, `RecursionLimitsTest.TinyThreadStacks`).

Passing the error through was tried in #1114 and reverted: the Python module's fallback to Jinja2 relies on it.
Its tests (`test_fallback.py` NOPARSE, `test_chat_templates.py::test_patch_hands_unloadable_templates_to_transformers`)
lower `_test_max_expression_depth` to 4 and use `{% if ((((((1)))))) %}` as a template the engine cannot parse; with
the error passed through, the module raised RecursionError and did not fall back (46 tests failed).

**Proposal.** Keep `RecursionLimitExceeded` in `ParseIf`/`ParseElIf`, and have the fallback treat a load-time
`RecursionLimitExceeded` caused by the engine's own parse limits (not by Python's) as unparsable, as it treats a
syntax error; or make its NOPARSE templates use a tag that already reports a syntax error. Decide with the module's
fallback rules (docs/python.md).

**Done when** both rows (`if`, `elif`) of `RecursionLimitsTest.DeepExpressionIsParseError` report
`RecursionLimitExceeded` and the Python module's fallback tests pass.

**Decision (2026-12-23, as built).** The first option. `ParseIf` and `ParseElIf` pass `RecursionLimitExceeded` through and
keep `ExpectedExpression` for every other error. The module marks the `RecursionError` of a template's own load, and the
fallback (and `patch()` for transformers) treats a marked one as a refusal to parse
(`jinja2cpp.fallback.is_unparsable`). So a template nested past the engine's limit in *any* tag now goes to Jinja2, where
only `if` and `elif` did by accident; if Jinja2 fails too, its RecursionError is raised. With `fallback="never"` or without
Jinja2 the engine's RecursionError stands. A RecursionError of the user's loader, or of a render, never falls back.
