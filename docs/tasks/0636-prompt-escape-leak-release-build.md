---
status: open
priority: high
area: security
touches: [src/prompt_escape.cpp, src/prompt_filters.cpp, src/string_converter_filter.cpp]
---
# Prompt-mode escaping lets a special token through in a clang RelWithDebInfo build

**Problem.** The nightly `fuzz prompt_escape` job of 2026-12-01 (run 46724150229, master
1095a70) aborted on its property check (`fuzz/fuzz_targets.cpp`, `PromptEscapeResult::Leaked`):
data the template does not trust put a special token into the output of an
`AutoescapeMode::Prompt` render, narrow and wide. If it is real, it is an autoescape bypass
reachable from template text and data, so P0 under REVIEW.md.

The input reproduces with the fuzz build (clang-18, RelWithDebInfo, libFuzzer, no sanitizer,
configured as in `.github/workflows/fuzz.yml`):
`build-fuzz/fuzz/jinja2cpp_fuzz_prompt_escape crash-1188316f`. It does **not** reproduce in
`jinja2cpp_fuzz_replay` built with GCC Debug, so the cause depends on the compiler, the
optimisation level or the checks Debug turns on (contracts and node-reference checks are FULL
there). Run that difference down first: it may be undefined behaviour that a sanitizer build
of the target shows.

The case the input chooses (`MakePromptEscapeCase`) has the specials U+E000 U+E005 U+E003 and
U+E003 U+E003 U+E003 (listed three times), separator U+E00F. The output contains U+E003 three
times in a row about 40 characters in, in the part rendered by:

```jinja
{% set s %}{{ (((d0)|center(9))|neutralize)|trim }}{% endset %}{{ s }}{{ s ~ ('%s|%s' % (d1, d1)) }}
```

so `center`, `neutralize` and `trim` of an escaped value, or the `~` of two escaped values,
are the first suspects (a separator dropped by `trim`, or two escaped pieces that join into a
special).

Reproducer (base64 of the fuzz input, 499 bytes):

```
eyUgZVsjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjI18oIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMiIyMjq/Hx8fHx8STx8fHx8fHx8fHxJzogMSBwZGljdHNvKDEpICV9e3sgVHJ1ZSBwID09ICgnJikpKSkpKSkpKSkpKSkpKSkpKSkfKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSlpZ25vcmUgbWlzc2luZykpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSkpKSl8KSkpKSkpKSkpKSkpKQApKSkpKSkpKSkpKSkpKSkpKSkpMilhYicsIDEpIH19fHt7IHAgIT1hbmQgYicsIDEpIC19fQ==
```

**Done when.** The cause is found and fixed. The input is added to `fuzz/regressions/`, and a
focused unit test in `test/filters_test.cpp` covers the construct, narrow and wide. The fix
gets the security review CLAUDE.md asks for (escaping). `fuzz prompt_escape` runs green for its
nightly budget.
