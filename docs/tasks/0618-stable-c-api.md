---
status: in-progress
priority: medium
area: api
touches: [include/jinja2cpp/c/, src/c_api/, test/c_api/, cmake/c_api.cmake]
shares: [CMakeLists.txt, docs/api-2.0.md]
---
# A stable C API for bindings and C++-ABI-averse hosts

**Problem.** Most template users don't write C++. A Rust, Go, C#, Swift or Node binding, or a
C++ host built with a different compiler or standard library, can't use a C++ API safely.
MiniJinja reaches those users through `minijinja-cabi`. We reach them only through the
Python module.

**Proposal.** An architect plan first: this is a new public surface, so it needs a recorded
decision on how it interacts with G1.
- Opaque handles (`j2_env`, `j2_template`), a JSON-in/text-out render (`j2_render_json`), and
  callbacks for a loader and for user functions taking and returning JSON.
- Errors are a code plus a message and location (the 0250 contract). No exceptions cross
  the boundary.
- A versioned symbol set with a `j2_abi_version()` call, header-only C89 declarations, and
  exports from the shared library.
- Tests in C, plus one sample binding (Rust `-sys` or Go cgo) as proof.

**Done when.** The plan is approved. A C program renders a template from a file with JSON
data and gets typed errors. The library's own CI builds the sample binding, and the C API
is covered by the ABI baseline (0285).

**Decision (2026-12-23, Ruslan, card in the batch 24 H thread).** The C API ships in 2.0, starting
now. The design is recorded in docs/api-2.0.md section 3.11 (a separate `libjinja2cpp_c.so.1`, C89
opaque handles, the core JSON reader, a Go cgo sample, about 8 PRs in phases 2-8). It needs no C++
public header change, so the G1 freeze of the C++ headers does not wait for it.

**Progress.**
- Phase 2 (the PR of branch claude/project-thread-clee38): the target `jinja2cpp_c` in `cmake/c_api.cmake`, the
  version script and macOS exports list, the header, `src/c_api/` (version, env, settings, template from a
  string, `j2_render_json`, errors), `test/c_api/` (a C89 program, the exported-symbol check) and the
  installed-package check. CI builds it in three Linux rows, the sanitizers and two MSVC rows.
- Phase 3: `j2_env_add_template`, `j2_env_add_directory`, `j2_env_add_loader`, `j2_env_load_template`, exact
  integers in JSON data, and the `ParityCApi` run of the whole corpus through the C API. "File not found" errors
  now name the file, in C++ too.
- Phase 4: `j2_env_add_function`, `_filter`, `_test`, `_global_json`, `j2_result_set_*` and the writer of a
  call's arguments (`src/c_api/json_writer.cpp`). The handles own the callbacks' data (`CallbackData`), as a thread
  keeps the globals of its last render, functions included, until its next one.
- Phase 5: `j2_render_json_to`.
- Next: phases 6-8, a second thread's. For phase 6: CodeQL does not build `jinja2cpp_c`; no TSan row runs the C
  test yet. For phase 7: the macOS rows do not set `JINJA2CPP_BUILD_C_API`, and `test/package/check_package.cmake` takes
  every directory of `bindings/` for a CMake component, so `bindings/go/` needs an exception there.
