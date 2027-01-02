---
status: done
priority: medium
area: build
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1176
depends: [0615]
touches: [src/, include/jinja2cpp/user_callable.h, .github/workflows/cross-build.yml]
---
# Make the library -Werror clean for Android (NDK Clang) and Emscripten

**Problem.** The first run of `cross-build.yml` (0615, PR #1167) failed with the strict warnings
on. Android (NDK Clang 30): `-Wsign-compare` at `src/lexer.h:823`. Emscripten (wasm32, 32-bit
`size_t`): `-Wshorten-64-to-32` at `src/borrowed_cells.cpp:391` and `src/big_int.cpp:582`,
`-Wsign-conversion` at `src/node_arena.h:1240-1241`, and a deprecated
`lifetime_capture_by(this)` in `include/jinja2cpp/user_callable.h:476` (newer Clang spells it
`lifetime_capture_by_this`; a public header). The build stops at the first file, so more exist.
These are also real 32-bit and newer-compiler portability defects, not only noise. The jobs now
build with `JINJA2CPP_STRICT_WARNINGS=OFF` so the rest of the build is checked.

**Proposal.** Build each target with the warnings on, fix every hit in `src/` (a typed index or an
explicit, checked cast; no blanket pragma), pick the attribute spelling with `__has_cpp_attribute`
or `__has_attribute` in the header, then drop the `STRICT_WARNINGS=OFF` from `cross-build.yml`.
The header change is additive; check `abi/` and `scripts/preflight.sh --perf`.

**Done when.** `cross-build.yml` builds the three targets with strict warnings on.

**Result.** PR #1176 fixed the hits and removed the `STRICT_WARNINGS=OFF`. The first scheduled run after it (52748373605, 2026-12-30, 462c942)
built Android, iOS and Emscripten; its one job that did not finish, "iOS simulator (run)", got no runner and belongs to 0700.
