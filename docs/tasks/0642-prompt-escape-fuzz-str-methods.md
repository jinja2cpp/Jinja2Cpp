---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1064
priority: medium
area: security
touches: [fuzz/prompt_escape_case.h, fuzz/README.md, src/prompt_escape.h, src/prompt_escape.cpp, test/filters_test.cpp, docs/cpp-only-filters.md]
---
# Teach the prompt_escape fuzz grammar the Markup str methods

**Problem.** Task 0636 (PR #1062) made the Markup str methods repair escaped text in prompt mode:
`strip`, `lstrip`, `rstrip`, `removeprefix`, `removesuffix`, the pieces of `split`, `rsplit`,
`splitlines`, `partition` and `rpartition`, and the case methods `upper`, `lower`, `casefold`,
`swapcase`, `title`, `capitalize`. The grammar in `fuzz/prompt_escape_case.h` has none of these
methods, so `jinja2cpp_fuzz_prompt_escape` gives no coverage of those repairs (the 0636 verifier
checked about 45k generated templates with its own generator, which is not in the repo). The
grammar also never builds tag forms in the data (`<document` with a boundary after it), although
the target registers the tag `document`, and its specials have no letters, so case mapping is not
exercised.

Two exotic shapes were left as they are and need a decision if the grammar finds them: `zfill`
moves a sign in front of inserted zeros, and `indent` with an integer width inserts `\n` plus spaces
inside Markup; either can complete only a pattern that contains such text.

**Done when.** The grammar picks those methods, with separators and arguments drawn from the data
alphabet, data includes tag forms and a letter set with non-ASCII letters whose case maps to ASCII
(`ſ`, the Kelvin sign), and the specials can contain ASCII letters. Adding cases changes the
`Pick` counts, so existing corpus inputs map to other templates: regenerate the seed corpus as
`fuzz/README.md` says. The nightly target runs green for its budget.

**As built.** The grammar calls `strip`, `lstrip`, `rstrip` (with no argument or one),
`removeprefix`, `removesuffix`, `split`/`rsplit` (no argument, a separator, a separator and
`maxsplit`; joined or `last`), `splitlines` (with and without `keepends`), `partition`/`rpartition`
(each of the three pieces) and the six case methods, on an escaped or a plain receiver. Their
arguments are render params `a0`-`a2` of one data code point, so they can hold the specials' code
points and letters while the template source still has no private-use code point. Specials are two
to four code points, the first and last private-use and an inner one possibly `s`, `k`, `S` or `K`.
Data adds those letters, `t`, `/`, `ſ`, the Kelvin sign and the tag forms `<task`, `</TAsk`,
`<document`, `<taſk`, `<tasK` (Kelvin); the case registers the tags `document` and `task`. The leak
check matches as the escaper does: specials ASCII case-insensitively, and a tag form followed by a
boundary, the end of the output or the separator. The template text no longer writes `<` (nor the
macro `mc`), since `<{{ x }}` with `x = "task>"` is the fragment-around-a-value case the guarantee
leaves to the author.

**Finding fixed here.** 3 of the first 80,000 sampled cases leaked: a tag name followed by a
separator that the text already held was not broken when the text was neutralized again. Escaped
`<taſk` before data that starts with a special's suffix is `<taſk` + separator + data; `upper()`,
`swapcase()` or `capitalize()` maps `ſ` (or the Kelvin sign) to ASCII, and the re-neutralization of
0636 saw `<TASK` followed by the separator, which was no boundary for it. With a space separator
that is a boundary already; with any other (U+2060, which pipelines delete) the tag got through. The
matcher now counts a separator in the text as a tag boundary, as the rule in
docs/cpp-only-filters.md already said. After the fix 160,000 sampled cases render clean (about 99%
render), every method in about 1,600-8,600 of them.

The seed corpus is not checked in: make_corpus.py seeds every nightly run, and the cached corpus
remaps to the new grammar by itself (old inputs are still valid bytes, choosing other templates).
