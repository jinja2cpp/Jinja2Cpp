---
status: open
priority: medium
area: api
touches: [include/jinja2cpp/c/, src/c_api/, test/c_api_test.c]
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
