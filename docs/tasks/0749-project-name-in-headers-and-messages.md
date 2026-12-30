---
status: open
priority: low
area: style
touches: [CMakeLists.txt, tools/cli/, bindings/, python/jinja2cpp/]
shares: [include/, CONTRIBUTING.md]
---
# Write Jinja2Cpp in the header comments and messages users see

**Problem.** The user docs say Jinja2Cpp since PR #1233, which left code alone to stay a documentation change. Two places
that users read still say "Jinja2C++": the comments of the public headers, which the website's API reference shows (about 20
lines in `include/`), and texts printed at build time or in packages (`#error` lines, CMake messages, the pkg-config
description of the bindings, the Go and Python package descriptions).

**Proposal.** Change them in one mechanical pull request, best together with another change that already runs the full
build matrix. Leave internal comments, tasks and old changelog entries as they are (CONTRIBUTING.md says so). Regenerate
nothing by hand: where a test or `docs/api/doxygen-warnings.txt` quotes a text, update it with the script that owns it.

**Done when.** `grep -rn 'Jinja2C++' include bindings python/jinja2cpp CMakeLists.txt` finds nothing, the note in CONTRIBUTING.md
says what is left, and CI is green.
