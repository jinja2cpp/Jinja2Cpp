---
status: open
priority: low
area: api
depends: []
touches: [tools/common/]
---
# A JSON integer of more than about 309 digits is rejected by the tool and the playground

**Problem.** `{"x": <400 digits>}` stops `jinja2cpp render --data` and the browser playground with
"number overflow parsing", where Python's `json.loads` reads integers of up to 4300 digits. nlohmann's
parser checks that a number fits a double before the SAX handler of `tools/common/exact_json.h` (task
0714) sees its text.

**Proposal.** Either take the long integers out of the text before nlohmann reads it, or wait for a way to
hand the text to the handler. A scan of its own must not change what the parser accepts or the positions in
its errors.

**Done when.** A 400-digit integer prints in the tool and in the playground, or the decision not to is
recorded here.
