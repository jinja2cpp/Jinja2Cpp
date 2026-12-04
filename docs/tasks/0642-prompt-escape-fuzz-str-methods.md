---
status: open
priority: medium
area: security
touches: [fuzz/prompt_escape_case.h]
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
