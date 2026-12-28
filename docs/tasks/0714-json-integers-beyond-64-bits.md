---
status: open
priority: low
area: api
depends: []
touches: [bindings/nlohmann_json/, tools/cli/cli.cpp, tools/playground/playground.cpp]
---
# A JSON integer beyond 64 bits reaches a template as a float

**Problem.** `{"x": 123456789012345678901234567890}` renders `{{ x }}` as `1.2345678901234568e+29`
in `jinja2cpp render --data` and in the browser playground, where Python's `json.loads` keeps the
integer, also in a build with `JINJA2CPP_WITH_BIGINT=boost`. nlohmann::json has no big integer and
parses such a number as a double, so `ToValue` never sees its digits. `docs/cli.md` states it for
the tool; the playground shows it as a difference from Python Jinja2.

**Proposal.** With a big-integer backend, read the number's own text: nlohmann's SAX
`number_float` receives it, so the tool and the playground can build the document with a handler
of their own, or the binding can offer such a parse function.

**Done when.** The case above prints the integer in the playground and the CLI, or the decision
not to is recorded here.
