---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1174
priority: low
area: build
depends: [0682]
touches: [tools/cli/yaml.cpp, tools/cli/cli.cpp, tools/cli/lint.cpp, test/cli/cli_test.cpp, docs/cli.md]
---
# `jinja2cpp` YAML reader: leftovers of 0682

Found by the verifier of 0682 (batch 29 T). None changes a realistic document.

- **Time and memory.** The caps (16 MiB, 1 000 000 nodes) apply after yaml-cpp has built the whole tree, and building a
  JSON object with `object[key]` is linear per key, so one mapping of 50 000 keys takes about 20 s in a Debug build (the
  JSON path of `--data` does the same). Build objects without the linear search, or cap the width of a mapping.
- **Scalars where PyYAML errors or differs.** `1.0e+400` gives the largest double, not infinity; a base-60 part above
  1e12 is truncated; `0b_` and `0x_` give 0; `! 42` is a string; `k: =`, `[,]`, a redefined anchor, a tab after the
  colon and a trailing empty `---` document are accepted; `!!map [1]` is read as a list.
- **Depth message.** Past about 250 levels yaml-cpp's own error is a bare "bad file"; map it to a depth message.
- **YAML on standard input** is read as JSON; `--data -` has no file name to choose by. Option: `--data-format`.
- **External mode** builds the tool against the system yaml-cpp (Ubuntu 24.04 has 0.8.0, the pin is 0.9.0): check that
  the depth guard and the error texts the tests rely on agree.
- **Lint line numbers** of `is\n name` are those of the name; Jinja2 reports the line of `is`.

**Done when.** Each item is fixed, or recorded in `docs/cli.md` as a deliberate limit, with a case in `test/cli/cli_test.cpp`.

**Result.** Done in batch 31 T. Fixed: object building is linear (50 000 keys in about a second in Debug), a float past the range is
infinity, a base-60 integer with a huge part is a double, `0b_` and `0x_` are errors, yaml-cpp's own depth limit reads as "nested
deeper", `--data-format yaml|json` reads YAML from standard input or any file name, and a test's lint line is that of its `is`.
Recorded in `docs/cli.md` as deliberate limits, each pinned by a case: `! 42`, `[,]`, `!!map [1]`, a tab after the colon, a trailing
empty document and a redefined anchor (yaml-cpp reads them where PyYAML stops; `k: =` is read as an undefined value). The
external-mode row runs the same cases against the system yaml-cpp 0.8.0.
