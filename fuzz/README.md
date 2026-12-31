# Fuzzing

Templates are often user input, so Jinja2C++ must reject a malformed or hostile template
with an error, never crash on it (docs/tasks/0003). This directory holds the libFuzzer
targets, the seed corpus tooling, the crash regressions and a differential check against
Python Jinja2.

| File | Purpose |
|---|---|
| `fuzz_targets.cpp`, `fuzz_common.h` | The fuzzed work: environment, context and support templates |
| `fuzz_parse.cpp` | `jinja2cpp_fuzz_parse`: `Template::Load` only, as a reload over a good template that must still render when the input is rejected |
| `fuzz_render.cpp` | `jinja2cpp_fuzz_render`: load and render, with includes, imports and extends of support templates and of the input itself |
| `fuzz_render_wide.cpp` | `jinja2cpp_fuzz_render_wide`: the same through `TemplateW` (input decoded as UTF-8) |
| `fuzz_metadata.cpp` | `jinja2cpp_fuzz_metadata`: the input as the text of a `{% meta %}` block, read by the JSON reader with default and untrusted limits |
| `fuzz_prompt_escape.cpp`, `prompt_escape_case.h` | `jinja2cpp_fuzz_prompt_escape`: prompt autoescape (docs/tasks/0358). The input chooses a template from a grammar of escaping constructs (the cutting and case str methods of Markup included) and data strings with private-use special tokens the template never contains, tag forms and letters whose case maps to ASCII; a special or tag form in the output aborts. Then the input itself renders in prompt mode, for crashes only. `PromptEscapeProperty` in `test/filters_test.cpp` runs a fixed-seed sample |
| `untrusted_targets.cpp`, `fuzz_untrusted.cpp` | `jinja2cpp_fuzz_untrusted`: load and render under `FuzzLimits()` (`UntrustedLimits()` tightened so that no template may legitimately run past the timeout or the RSS limit), so a timeout or out-of-memory is a finding (docs/tasks/0267). The first byte picks settings: autoescape, trim and lstrip blocks, `#` line statements, one of four delimiter sets, strict undefined, wide |
| `fuzz_host.cpp` | `jinja2cpp_fuzz_host`: the same with host data: reflected structs (nested by `shared_ptr`, lists of them), reflected vectors, a generated list, callables with typed, `*args`, `**kwargs` and `*context` parameters, one returning a fresh host object, one throwing, host filters and tests |
| `fuzz_loader.cpp` | `jinja2cpp_fuzz_loader`: templates on disk. The second byte picks `RealFileSystem` over a plain root or `ConfinedFileSystem` over one with links out of it (bit 0) and the gettext style (bits 1-3, `fuzz_common.h` `gettext_bits`); canary files outside the roots get new text for each input, and that text in the output aborts |
| `alloc_failure_target.cpp`, `fuzz_alloc_failure.cpp` | `jinja2cpp_fuzz_alloc_failure`: the first two bytes (little-endian) pick an allocation to fail during Load and Render, the third the settings, whose wide bit turns oldstyle gettext on with null translations installed. Each call must return or throw `std::bad_alloc`; when the failure fired and no `bad_alloc` came out the outcome must not change, and the template and environment must render as before afterwards. It replaces the global `operator new`, so its replay is `jinja2cpp_fuzz_alloc_replay` |
| `c_api_target.cpp`, `fuzz_c_api.cpp` | `jinja2cpp_fuzz_c_api`, built with `JINJA2CPP_BUILD_C_API=ON`: the C API as a binding uses it, through its shared library, under `FuzzLimits()` (docs/tasks/0618). The first byte picks settings, the second how the template is loaded, rendered and answered; then the template, the data's JSON, a callback's answer and settings JSON, with a NUL between them, each but the template optional. It aborts when the library breaks a promise of the header, such as arguments that are not JSON it reads itself or a `destroy` that does not run once |
| `embed_target.cpp`, `fuzz_embed.cpp` | `jinja2cpp_fuzz_embed`: the API a program that embeds the library uses, under `FuzzLimits()` (docs/tasks/0744): host objects and numbers, a sandbox policy, finalize, chat templates, prompt autoescape, immutable containers. The first byte picks settings, the second features (`config_bits`), the third how it renders (`call_bits`). A render to a sink, one suspended at each write on a fiber, a module's body and the other character type must all give the plain render's output; a sink or poll that throws and a suspension that is cancelled must unwind; a module's exports are called after the template and its environment are gone |
| `data_target.cpp`, `fuzz_data.cpp` | `jinja2cpp_fuzz_data`, built with `JINJA2CPP_BUILD_CLI=ON`: a JSON document as render data (docs/tasks/0744). The first byte picks one of 29 templates, then the document, then, after a NUL, a template of the input's own. A document copied into values, viewed and owned by the view must render alike, autoescaped output has no `<` of the data, and `tojson` parses back to the document |
| `tools_target.cpp`, `fuzz_tools.cpp` | `jinja2cpp_fuzz_tools`, built with `JINJA2CPP_BUILD_CLI=ON`: the command-line tool's YAML and JSON readers and its scan for filter and test names. The JSON reader must accept what nlohmann_json accepts and nothing else (docs/tasks/0744) |
| `template_mutator.h`, `template_mutator.cpp` | The structure-aware mutator and crossover of the template targets (`parse`, `render`, `render_wide`, `untrusted`, `host`, `loader`, `alloc_failure`, `c_api`, `embed`; docs/tasks/0095), below |
| `generate_templates.py` | Writes well-formed templates from a grammar over the context of `differential.py`, all parsed by Python Jinja2 first: inputs for the differential check and seeds for the mutator |
| `replay_corpus.py` | Runs a libFuzzer target once over a corpus, carrying on past timeouts and crashes (the pull-request mode) |
| `replay_main.cpp` | `jinja2cpp_fuzz_replay`: runs all targets over files without libFuzzer (any compiler); `--json` prints render outcomes; `--mutate N` runs the mutator N times over each file and its mutants through the parse, untrusted and host targets (ctest `jinja2cpp_fuzz_mutator_smoke`) |
| `regressions/` | One input per crash ever found, and inputs that pin a settings path the seeds rarely pick (`*-oldstyle-trans.j2`, docs/tasks/0534); ctest `jinja2cpp_fuzz_regressions` replays them in every CI build |
| `make_corpus.py` | Seed corpus: parity cases, unit-test template literals, `test/test_data`, `regressions/`; `--generated N` adds N templates of `generate_templates.py` (a fixed seed); `--prefix TARGET` adds the bytes the limits-on targets read first (each seed with the default bytes and with bytes from its hash, its delimiters rewritten to match); `--documents data` or `tools` writes JSON and YAML documents instead of templates |
| `jinja2.dict`, `documents.dict` | Dictionaries: Jinja2 syntax, statements, filters and tests; JSON and YAML for `data` and `tools` |
| `merge_corpus.py` | Minimizes the corpus across nightly runs: libFuzzer `-merge=1` with a control file kept in the Actions cache, so a merge past its budget resumes next night (docs/tasks/0648) |
| `python/fuzz_module.py` | Random graphs of odd Python objects from a seed, rendered by Jinja2 and by the Python module under sanitizers; checks crashes, differences and references left behind |
| `differential.py` | Renders a corpus with Jinja2C++ and Python Jinja2 and reports where they disagree |

## What is covered

Where input from outside enters the library, and what fuzzes it (docs/tasks/0744). A change that adds an entrance adds a row.

| Input | Fuzzed by |
|---|---|
| Template text: lexer, parsers, evaluator, statements, filters | `parse`, `render`, `render_wide`, `untrusted`; differential check for the output |
| Template names and files | `loader` |
| `{% meta %}` text | `metadata` |
| Special tokens and tags in data under prompt and HTML autoescape | `prompt_escape` |
| Reflected structs and callables of the host | `host` |
| Host objects, sandbox policy, finalize, chat templates, suspension, modules | `embed` |
| JSON documents bound through `json_adapter.h` | `data` |
| Arguments, data and answers through the C API | `c_api` |
| YAML, JSON and lint scan of the command-line tool | `tools` |
| Python objects through the Python module | `python/fuzz_module.py` (below) |
| Memory that runs out | `alloc_failure` |

## The Python module

The module's conversions cannot be a libFuzzer target, as the interpreter would have to run inside it.
`python/fuzz_module.py` builds, for each case of a seed, a graph of odd objects (subclasses of the builtins, host
objects whose methods raise or change what is being read, generators, recursive containers) and renders a template
with it through Jinja2 and through the module: the same output or the same class of error, no crash, and no object
or reference left once the context is dropped. Differences already looked at are listed in the script (`KNOWN`),
each with its task or the paragraph of docs/python.md that makes it deliberate. The `python` job of `fuzz.yml` runs
it nightly with the run number as seed, and on pull requests with a fixed one.

```bash
cmake -S . -B build-py -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DJINJA2CPP_BUILD_PYTHON=ON -DJINJA2CPP_BUILD_TESTS=OFF -DJINJA2CPP_WITH_BIGINT=boost -DJINJA2CPP_WITH_SANITIZERS=address+undefined
cmake --build build-py --parallel
LD_PRELOAD="$(clang++ -print-file-name=libclang_rt.asan-x86_64.so) $(g++ -print-file-name=libstdc++.so)" \
  ASAN_OPTIONS=detect_leaks=0 PYTHONPATH=build-py/python python3 fuzz/python/fuzz_module.py --seed 1 --cases 2000
python3 fuzz/python/fuzz_module.py --seed 1 --case 137 -v   # one case again (same environment)
```

## Running locally

libFuzzer needs clang (Ubuntu: `clang-18 libclang-rt-18-dev`).

```bash
cmake -S . -B build-fuzz -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DJINJA2CPP_WITH_SANITIZERS=address+undefined \
  -DJINJA2CPP_BUILD_FUZZERS=ON -DJINJA2CPP_BUILD_TESTS=OFF
cmake --build build-fuzz --parallel
python3 fuzz/make_corpus.py corpus/render
build-fuzz/fuzz/jinja2cpp_fuzz_render corpus/render -dict=fuzz/jinja2.dict -max_len=4096 \
  -timeout=25 -fork=2 -max_total_time=600 -artifact_prefix=artifacts/
```

A crash leaves `artifacts/crash-<sha1>`; reproduce it with
`build-fuzz/fuzz/jinja2cpp_fuzz_render artifacts/crash-<sha1>`. In the cloud sessions
pass `-C "$JINJA2CPP_CMAKE_INIT"` to the configure step (CLAUDE.md).

## Structure-aware mutation

Byte mutants of a template mostly break its syntax and stop in the lexer or the parser's error
paths. The template targets define `LLVMFuzzerCustomMutator` and `LLVMFuzzerCustomCrossOver`
(`template_mutator.h`), which split the template, after the target's prefix bytes and with the
delimiters its settings byte picks, into text, `{{ }}`, `{% %}` and `{# #}` pieces and mutate
whole pieces: duplicate, swap or delete a run of whole statements, replace an expression with one
of the input, of the crossover partner or of a pool over the fuzz context, wrap a run in
`if`/`for`/`with`/`macro`/`call`/`filter`/`block`/`set`/`autoescape`/`raw`/`trans`, insert
`extends`, `include`, `import`, `break` and friends, and close the statements left open. A quarter
of the mutations, and one kind of piece mutation, still go to libFuzzer's byte mutator
(`LLVMFuzzerMutate`), so byte-level coverage is kept; crossover splices runs of statements of two
inputs. `JINJA2CPP_FUZZ_MUTATOR=bytes` turns all of it off, for comparing the two in one time
budget (`mutator: bytes` on a manual run of the fuzz workflow); pass `-len_control=100` then,
which libFuzzer otherwise turns off when a custom mutator is defined.

## When a fuzzer finds a crash

1. Minimize it: `jinja2cpp_fuzz_render -minimize_crash=1 -runs=10000 artifacts/crash-<sha1>`.
2. Fix it, or file a task in `docs/tasks/` with the reproducer if the fix belongs elsewhere.
3. Add the minimized input to `regressions/` under a name that says what it does
   (`recursive-include.j2`) and, for a behaviour the fix defines, a unit test.

Timeouts and out-of-memory reports (`timeout-*`, `oom-*`) are findings too. With default
settings a template can legitimately ask for a lot of work (`range(10**9)`, `'x' * 10**9`), so
CI reports them without failing for those targets. The limits-on targets (`untrusted`, `host`,
`loader`, `alloc_failure`, `c_api`, `embed`, `data`, `tools`) run under `FuzzLimits()`, which bounds both, so there a timeout or
out-of-memory fails the job (`replay_corpus.py --strict`, and no `-ignore_timeouts` when
generating). Every run of the untrusted job also checks that this holds: with
`JINJA2CPP_FUZZ_INJECT_SLOW=1` the target hangs on an input that starts with
`\xffjinja2cpp-fuzz-slow-seed`, and that replay must fail.

The limits-on targets read bytes before the template; seed them with
`python3 fuzz/make_corpus.py --prefix untrusted corpus/untrusted` (or `host`, `loader`,
`alloc_failure`, `c_api`, `embed`). A regression input for them keeps its prefix bytes.

## Differential check

```bash
python3 fuzz/make_corpus.py --parity-only seeds-parity
python3 fuzz/differential.py build/jinja2cpp_fuzz_replay corpus/render \
  --known seeds-parity --out differential.md
```

Generated templates go through the same check; each of them parses in Python, so a difference
is a divergence rather than an input both engines reject, and the report gives the share both
engines render:

```bash
python3 fuzz/generate_templates.py generated --count 5000 --seed 1
python3 fuzz/differential.py build/jinja2cpp_fuzz_replay generated --out generated.md
```

It needs Python Jinja2 (`pip install -r test/parity/requirements.txt`, Python 3.12 like the
parity corpus). Inputs the parity corpus already covers (`--known`) and invalid UTF-8 are
skipped. A divergence worth keeping becomes a parity case (`test/parity/cases/`), listed in
`test/parity/divergences/<area>.txt` until it is fixed.

Both engines run each input under an address-space cap (`--memory-mb`, 1024 by default) and a
deadline (`--input-timeout`, 20 s): Python in a forked worker per input, the C++ replay in a
process that prints one line per input and is restarted after the last one it reported. An
input past either bound is counted as `resource` on that side (`resource_cpp`, `resource_py`)
instead of a divergence, so the heavy unit-test seeds (`f(40)`, `ns.s ~ ns.s` doubled 40 times)
cost themselves and not the runner (docs/tasks/0624). The script exits with status 1 when an
input has no C++ outcome (`cpp_missing`), when the replay crashed (`cpp_crash`), or when an input
C++ rendered in the `--baseline` run (an earlier `--save-outcomes` file; the nightly keeps the
last green one in the Actions cache) now passes a bound (`resource_regressed`), or when more than half of the inputs pass a bound
in C++. Divergences only report. A sanitizer build of the replay cannot start under the cap
(ASan reserves its shadow memory up front): run it with `--memory-mb 0`.

## Continuous fuzzing

Fuzzing runs in CI in two modes (docs/tasks/0185):

- **Replay** (`.github/workflows/fuzz-replay.yml`), on pull requests that touch the engine: each target runs once over every
  input of the corpus the nightly run kept, plus the seeds (`replay_corpus.py`), and
  generates nothing new. The same corpus gives the same verdict, so the job fails only
  when the change makes a known input crash or leak; that input is uploaded as an artifact.
- **Generate** (`.github/workflows/fuzz.yml`), every night on master and on demand (`workflow_dispatch`, any branch): the
  fuzzer mutates the corpus for an hour per target, keeps the minimized corpus in the
  Actions cache for the next runs, and runs the differential check (report only). A crash
  it finds fails that run and uploads its reproducer; fix it or file it as a task, and add
  the input to `regressions/`, which every build replays. The differential job also renders
  5000 generated templates, with the run number as the grammar's seed.
- **A long run**, by hand (docs/tasks/0752): `seconds` up to 16200 (a hosted job ends after 6 hours), `parallel` 4 so
  that pull requests keep their runners, and `keep_going`, which uses four processes and fuzzes on after a
  finding. Each target's job fails if it found anything; the reproducers are in its artifact and log. On a branch the new
  inputs are an artifact too, as only runs on master feed the kept corpus. A long run on master makes the
  nightly run wait for it, as the two share a concurrency group.
- **Another engine**, by hand (docs/tasks/0754): `engine: centipede` runs Centipede, the engine of
  [FuzzTest](https://github.com/google/fuzztest), on the same targets, mutator and corpus. `compare` runs it beside libFuzzer
  with half of the processes each and writes the code edges and findings of both to the summary. `fuzz/centipede.sh` does the
  same locally; it builds the engine with Bazel, and the targets link it with `-DJINJA2CPP_FUZZ_ENGINE=<library>`.

- A red scheduled run opens a `nightly-red` issue (`scheduled-health.yml`,
  `scripts/scheduled_health.py`, docs/tasks/0612), which the merge steward reads.

Replay the corpus locally the way a pull request does:

```bash
python3 fuzz/replay_corpus.py build-fuzz/fuzz/jinja2cpp_fuzz_render corpus/render
```
