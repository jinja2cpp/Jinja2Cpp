---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1230
priority: low
area: robustness
depends: []
touches: [CMakeLists.txt]
---
# UBSan reports a member access on a null `RenderLimits` in a GCC sanitizer build

**Problem.** With the static library built by GCC 13 with `address+undefined`, rendering
`{{ [[1]]|map('list')|list }}` from an executable linked to it reports `member access within null pointer of type
'struct RenderLimits'` at `src/recursion_guard.h:382` and `:433`. Not checked whether it is a real fault or a
toolchain TLS artefact. Found by the verifier of 0725, in code that change does not touch.

**Done when.** The report is explained, and fixed or suppressed with the reason.

**Outcome.** A toolchain artefact, reproduced with GCC 13.3 when the static library is built with
`JINJA2CPP_TLS_INITIAL_EXEC=ON` and `JINJA2CPP_PIC=ON`. GCC computes the address of `t_renderLimits` with `add x@gottpoff(%rip), %rax` and
UBSan branches on the flags of that `add`. Linking an executable rewrites the `add` to a `lea`, which sets no flags, so
the branch reads those of an earlier instruction. A build with the default TLS model of a static library renders the
same template without a report. `JINJA2CPP_BUILD_PYTHON` turned the initial-exec model on with sanitizers too; now it
does not, and asking for both with GCC warns at configure time. The checks stay on.
