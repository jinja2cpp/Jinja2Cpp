---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1239
priority: medium
area: robustness
depends: [0095, 0267]
touches: [fuzz/, .github/workflows/fuzz.yml]
shares: [.github/workflows/linux-build.yml, src/template_module.cpp, test/template_module_test.cpp, src/value_methods.cpp, src/internal_value.cpp, test/filters_test.cpp, test/parity/cases/, test/parity/divergences/operators.txt, test/parity/divergences/subscripts.txt]
---
# Fuzz the input surface that no target reached

**Problem.** The fuzz targets ran every night, but nobody had checked which inputs they reach. A replay of a sample of
their seeds under coverage gave 67.7% of the lines of `src/` and `include/`: the parsers, the evaluator, the string filters,
escaping and the C API at 83% to 90%, and next to nothing of what an embedding program uses. `json_adapter.h`, the sandbox
policy, render suspension, prompt fragments and chat templates were at 0%, template modules at 1.5%, host objects at 9%.
The command-line tool's YAML and JSON readers and the Python module's conversions were in no target. Also, most targets see
a crash only, not a wrong result, and the grammar of `generate_templates.py` kept to well-behaved arguments.

**Proposal.** Before any longer fuzzing run, targets for the missing entrances, each with something to compare: `embed`, `data`
and `tools` (fuzz/README.md has the map). The generator gains the methods of Python's types with edge arguments, format
specs, changes in place, kept closures and scoped blocks. The prompt escape target checks HTML autoescape too.

**Done when.** The three targets run in `fuzz.yml`, on pull requests and nightly, and what they and the generator found is fixed
or filed.

**Found so far.** Fixed here: a bool as an index gave undefined (`[3, 1, 2][true]`); `str.format` dropped what `#` keeps of a float
(`'{:#.2g}'`), wrote `{:.2}` of 12.0 as `12.0` where Python has `1.2e+01`, and an infinite `{:%}` without its `%`; a cycler, a joiner or a kept `loop` in a reference cycle
leaked when `MakeModule` copied it to a host that outlived the module. A host that reads an item out of such a copy and keeps the
item longer than the copy still leaks the cycle. Filed: 0745, 0747, 0748, and 0746 for the Python module.
