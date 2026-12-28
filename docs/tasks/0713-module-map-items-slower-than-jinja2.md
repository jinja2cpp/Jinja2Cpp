---
status: open
priority: medium
area: perf
depends: []
touches: [python/src/]
---
# The Python module is slower than Jinja2 on `minijinja_map_items`

**Problem.** 0248's performance gate says the module beats Python Jinja2 on Load and Render for
every bench case. `docs/comparison.md` shows it does not on `minijinja_map_items`: 0.46x at
`d1ec9d946` and 0.39x in the refresh on `ae9f88b86` (#1185). The C++ engine is at about Python's speed
or better on the same case (0673), so the cost is likely in the crossing of the host dicts. The 2.0
launch quotes the module's speed (0623). Found by 0623.

**Proposal.** Profile the case in the module, cut the crossing cost, or record with Ruslan why the gate
does not hold here.

**Done when.** The module's ratio for the case is above 1.00 in the comparison run, or the exception is
recorded in `docs/python.md`.
