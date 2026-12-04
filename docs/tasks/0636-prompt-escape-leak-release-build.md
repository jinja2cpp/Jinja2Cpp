---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1062
priority: high
area: security
touches: [src/prompt_escape.cpp, src/prompt_escape.h, src/prompt_filters.cpp, src/markup.h, src/value_methods.cpp, src/string_converter_filter.cpp, src/python_format.cpp, fuzz/prompt_escape_case.h, docs/cpp-only-filters.md]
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

**Cause (2026-12-04).** No undefined behaviour: two separate things.

1. The generator in `fuzz/prompt_escape_case.h` built different templates under GCC and Clang. Its
   `"(" + inner() + " ~ " + inner() + ")"` reads input bytes in the operands of an overloaded `+`, which
   C++17 leaves unsequenced; GCC reads them right to left, Clang left to right. So the GCC replay
   rendered another template. Each byte is now read in a statement of its own, in Clang's order: Clang
   gives the same templates as before (checked on 300 random inputs and the crash), and GCC now agrees.
2. The leak is real in every build. `trim` of Markup keeps the Markup but can strip the edge
   separator, or expose an edge that had none: `d0|center(9)|neutralize|trim` with `d0` a whole special
   `XXX` gives `X<sep>XX`, whose `XX` end then meets the next value's `X`. `truncate` of Markup and the
   precision of `%s` cut an edge the same way.

**Fix.** `PromptEscaperImpl::GuardCut` puts the separator back at an edge a filter cut: `trim` at each
end it strips, `truncate` at its cut before `end`, `%.Ns` at its cut (docs/cpp-only-filters.md). The
same review found three more ways Markup edits make a special that the escaped text did not show,
fixed here too: `upper`, `lower` and `capitalize` of a letter outside ASCII that maps to an ASCII one
(`[inſt]|e|upper` was `[INST]`; the Kelvin sign lower is `k`), and `indent` of Markup with a string
width that is not Markup, or with `\r\n` and the other `splitlines()` boundaries it turns into `\n`.
Those neutralize the result again, trusted text included. Verifier round 1 added: a cut that ends on a
whole tag name (`<documents` cut to `<document`, then ` x`) is broken after the `<`, and the Markup str
methods get the same repairs (`strip`, `lstrip`, `rstrip`, `removeprefix`, `removesuffix`, the pieces of
`split`, `rsplit`, `splitlines`, `partition`, `rpartition`; `upper`, `lower`, `casefold`, `swapcase`,
`title`, `capitalize`). The input is
`fuzz/regressions/prompt-escape-trim-of-centered-markup.j2`; the rows are in `PromptMode` of
`test/filters_test.cpp`, narrow and wide.
