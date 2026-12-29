---
status: open
priority: low
area: robustness
depends: []
touches: [src/recursion_guard.h]
---
# UBSan reports a member access on a null `RenderLimits` in a GCC sanitizer build

**Problem.** With the static library built by GCC 13 with `address+undefined`, rendering
`{{ [[1]]|map('list')|list }}` from an executable linked to it reports `member access within null pointer of type
'struct RenderLimits'` at `src/recursion_guard.h:382` and `:433`. Not checked whether it is a real fault or a
toolchain TLS artefact. Found by the verifier of 0725, in code that change does not touch.

**Done when.** The report is explained, and fixed or suppressed with the reason.
