---
status: open
priority: medium
area: perf
depends: [0758]
touches: [src/template_impl.h, src/statements.cpp, src/value_visitors.h, src/render_context.h]
---
# Five small templates render only as fast as Tera does

**Problem.** We render 1.57x faster than Tera on average, but five of sixteen cases are ties on bare metal (task 0758,
median of three rounds, master c772e7e):

| Render | Lead over Tera | What it is |
|---|---:|---|
| `tera_realistic` | 0.98x | `extends` and two blocks |
| `plain_text` | 0.99x | no tag: the cost of a render as such |
| `substitute` | 1.04x | two variables |
| `tera_teams` | 1.04x | a loop of four host maps |
| `inheritance` | 1.09x | `extends` and an `include` in a loop |

The nightly runs put the same cases on either side of 1.00x. Task 0674 took `tera_realistic` from 0.84x to level, and
found no single piece left in `tera_teams`.

**Proposal.** Investigate the two shared parts: the per-render setup (`plain_text`, `substitute`) and the per-block setup
of a parent render (`tera_realistic`, `inheritance`). Compare instructions, not only times: `plain_text` is about 100 ns,
where alignment moves the ratio.

**Done when** each row is at 1.10x or better on bare metal, or this file records why not; no other row more than 0.5% up
in `bench/count.py`.
