---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1251
priority: low
area: parity
touches: [src/string_converter_filter.cpp, test/parity/requirements.in, test/parity/requirements.txt, test/parity/cases/string_filters.py, test/parity/expected/]
---
# MarkupSafe 3.0.4 strips tags by other rules than the pinned 3.0.3

**Problem.** The oracle pins MarkupSafe 3.0.3, whose `striptags` takes out all comments first and then all tags, and
looks again at what a removal joins. 3.0.4 walks the text once: a comment or a tag, whichever starts first; it stops at
the first one that is not closed; nothing that a removal joins counts; and the end of a comment is looked for after
its `<!--`. On random texts of tag and comment pieces 2.4% differ (496 of 20,000):

| Text | 3.0.3 and Jinja2C++ | 3.0.4 |
|---|---|---|
| `<!--&<b><> é` | `é` | `<!--&<b><> é` |
| `<!--&>-é><` | `-é><` | `<!--&>-é><` |

**Proposal.** Move the pin to 3.0.4 or later and port its walk with it. `RemoveBlocks` (docs/tasks/0731) becomes a loop
that copies the parts between the blocks.

**Acceptance.** The corpus regenerated with the new pin matches, with the `striptags_joined_*` cases among it.

**Found by.** The comparison with Python for 0731, run with 3.0.4 by mistake.
