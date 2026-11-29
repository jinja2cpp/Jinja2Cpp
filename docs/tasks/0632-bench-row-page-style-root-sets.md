---
status: open
priority: low
area: perf
depends: [0117]
touches: [bench/cases/page_layout/, bench/jinja2cpp_bench.cpp, bench/python_bench.py]
---
# Add a page-style bench row with root sets, extends, blocks and include

**Problem.** No bench row combines root-level `set`s with `extends`, blocks and `include`.
That shape is where root slots (0117 P4a) would pay a full view walk on every lookup miss in
nested contexts, and where their gain would show; without it the trigger kept for P4a
("a real template where by-name reads of root-stored names plus root stores exceed 5% of
Render", docs/design/0117-p4-plan.md section 6) cannot fire from our own data.

**Proposal.** A page-layout case: a child template that sets `title`, `nav` and a few
config values at the root, extends a base with blocks reading them, and includes a header
and an item partial in a loop. Add it to the C++ and Python drivers so engines and count
gates see it.

**Done when.** The row runs in `bench/count.py` and the Python driver with matching output,
and the weekly perf scout reports the by-name-lookup share of it against the 5% trigger.
