---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1190
priority: low
area: docs
depends: [0239]
touches: ["site:playground/", tools/playground/, .github/workflows/wasm.yml, thirdparty/internal_deps.cmake]
---
# A browser playground built with WebAssembly

Paths prefixed `site:` are in jinja2cpp/jinja2cpp.github.io.

**Problem.** Trying Jinja2C++ needs a C++ toolchain and a build. A parity-focused engine
gains a lot from letting users paste a template and a JSON context and see the output
next to what Python Jinja2 gives.

**Proposal.** Build the library with Emscripten in CI and serve a playground page
(template, JSON context, rendered output or error), pinned to a release tag. Optionally
show Python Jinja2's output through Pyodide for comparison. Not a 2.0 condition.

**Done when.** The playground page is served from a CI-built wasm artifact of a tagged
release and renders the getting-started examples.

**State (2026-12-28).** The module is `tools/playground/` (one function: a JSON request in, a
JSON reply out), built and tested under Node by `.github/workflows/wasm.yml`. The website builds
the same directory at the commit it pins (`_data/library.yml`) with `bin/build-playground` and
serves it at `/playground/`, with Python Jinja2 3.1.6 under Pyodide (Python 3.12, as the parity
oracle) as an optional comparison. No 2.0 tag exists yet, so the pin is a master commit: the task
is done once the pin names the release candidate or the tag.
