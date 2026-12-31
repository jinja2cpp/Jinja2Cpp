# Benchmarks

A Google Benchmark suite that runs the same workloads on Jinja2Cpp and on Python Jinja2,
so every number has a reference point (docs/tasks/0011).

## Cases

Each directory in `cases/` is one workload:

- `main.j2` is the template;
- `data.json` (optional) holds the render parameters;
- any other `*.j2` file is available to `main.j2` through `include`, `import` and
  `extends` (an in-memory filesystem in C++, a `DictLoader` in Python).
- `settings.json` (optional) sets environment options: `trim_blocks`, `lstrip_blocks`
  and `autoescape`, as in Python's `Environment`, and `"wide": true`, which runs the case
  with `TemplateW` and `std::wstring` data in C++ (Python renders it as usual; the output
  is compared as UTF-8). `"cpp_only": true` marks a case that uses C++-only filters
  (docs/cpp-only-filters.md): Python and the other engines skip it. The prompt filters read
  `"prompt_specials"` and `"prompt_tags"` (lists of strings, `Settings::promptEscaper`) and
  `"tokenizer": "words"`, a tokenizer that counts whitespace-separated words; with
  `"max_token_calls": N`, `--dump-dir` (so `run.py`) fails when one render calls it more than
  N times.

The cases fall into two groups. The synthetic ones isolate one engine feature each
(`substitute`, `for_range`, `filters`, `macros`, ...). The realistic ones are what people
render (docs/tasks/0119):

| Case | What it is |
|---|---|
| `chat_llama`, `chat_qwen`, `chat_mistral` | LLM chat templates in the style of Llama 3.1, Qwen 2.5 (ChatML) and Mistral v3, with tool definitions and tool calls (`tojson`, `trim`, slicing, `namespace`, `loop.index0` lookbehind), over a 23-message conversation; `trim_blocks` and `lstrip_blocks` as Hugging Face sets them |
| `hf_qwen3`, `hf_gpt_oss`, `hf_deepseek_v31`, `hf_mistral_small` | real Hugging Face chat templates (copies from `test/chat_templates/templates/`, Apache-2.0 and MIT model licenses) with the suite's `tools` conversation, in transformers' environment: `"transformers": true` in `settings.json` (`ConfigureForChatTemplates` in C++, the same `ImmutableSandboxedEnvironment` setup in `python_bench.py`; other engines skip them) |
| `prompt_budget` | 200 retrieved chunks packed into a token budget by score (`pack`), each `neutralize`d and `fence`d; C++ only; the word-counting tokenizer must be called at most once per chunk (docs/tasks/0359) |
| `html_autoescape` | a shop page with `autoescape` on: escaped user text, `safe`, `e`, imported macros for form fields |
| `config_file` | an nginx-style config built from many small `include`s and imported macros, `dictsort`, `trim_blocks` |
| `mitsuhiko_table_wide` | `mitsuhiko_table` with `TemplateW`, so the two compare narrow and wide rendering |

Real Hugging Face templates run in an environment whose `tojson` neither sorts keys nor
escapes HTML characters; the `chat_*` cases use Jinja2's own `tojson`, which every engine shares,
and the `hf_*` cases the real templates in transformers' environment (docs/tasks/0360).

Each case gives two benchmarks: `Load/<case>` parses `main.j2`, `Render/<case>` renders
the parsed template to a string. To add a workload, add a directory; both drivers pick it
up. A case must render the same text with both engines, which `run.py` checks before it
measures anything.

## Running

```bash
cmake -S . -B build-rel -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_BENCHMARKS=ON
cmake --build build-rel --target jinja2cpp_bench
python3 bench/run.py --bench build-rel/bench/jinja2cpp_bench --out results.json
```

`run.py` prints a Markdown table: the Jinja2Cpp median over `--repetitions` runs, its
coefficient of variation, the Python Jinja2 time and the speedup (Python time / C++
time; above 1 means Jinja2Cpp is faster). With `--baseline old-results.json` it adds the
change against an earlier run and exits with status 2 when a benchmark got slower than
`--threshold` (10% by default). `--filter REGEX` limits the run, for example
`--filter 'Render/mitsuhiko'`.

`--python-module` adds the `jinja2cpp (Python)` column: each case loaded and rendered through
the Python module (docs/python.md), with its data as Python objects, and how many times faster
than Python Jinja2 that is (docs/tasks/0355). The gap to the Jinja2Cpp column is the cost of
crossing from Python. Build the module in Release and put it on the path:
`PYTHONPATH=build-py-rel/python python3 bench/run.py --bench ... --python-module`. A case the
module renders differently from Python Jinja2 is left out of the column and named on stderr.

The drivers can also run alone: `jinja2cpp_bench` takes the usual Google Benchmark flags
plus `--cases-dir` and `--dump-dir` (write every rendered output and exit), and
`python_bench.py` prints Google Benchmark style JSON.

### Where the realistic cases stand

Render only, on master cf927ef plus 0119, in a 4-core cloud container (one `run.py` run;
wall-clock numbers there move by 10-30% between runs, see Noise below):

| Case | Jinja2Cpp | Python Jinja2 | Speedup | Instructions | Allocations |
|---|---:|---:|---:|---:|---:|
| `chat_llama` | 125 µs | 238 µs | 1.9x | 980 k | 980 |
| `chat_mistral` | 136 µs | 365 µs | 2.7x | 1.21 M | 1,046 |
| `chat_qwen` | 66.5 µs | 222 µs | 3.3x | 720 k | 848 |
| `html_autoescape` | 397 µs | 1.62 ms | 4.1x | 3.26 M | 2,998 |
| `config_file` | 321 µs | 1.84 ms | 5.7x | 2.80 M | 2,713 |
| `mitsuhiko_table` | 790 µs | 1.66 ms | 2.1x | 9.63 M | 3,030 |
| `mitsuhiko_table_wide` | 989 µs | 1.83 ms | 1.9x | 10.6 M | 3,051 |

The chat templates spend 27-51% of their render in `tojson` and up to 23% in `trim`, and
`html_autoescape` 18% in escaping: string scanners that the synthetic cases barely touch
(docs/tasks/0124). The wide table costs 10% more instructions and twice the bytes of the
narrow one.

## Rival benchmark suites

Cases the rival engines publish in their own benchmark suites (docs/tasks/0247). Inventory taken on
2026-12-24 from the default branches: MiniJinja f42734b (3.1.0; the bench driver pins 2.24), Tera 6c7de2d,
inja 381a5ac, minja 143465a, Jinja 3.1.x (b09c873). Each case renders the same text as Python Jinja2 in
Jinja2Cpp (`run.py` checks it). Where a source template used an engine's own syntax or filter, the change is the
smallest that Jinja2 accepts, and the table says which.

| Case | Origin (license) | Change from the original |
|---|---|---|
| `minijinja_all_elements` | MiniJinja `benchmarks/inputs/all_elements.html` + `footer.html`, bench `render` (Apache-2.0) | `asset_url` filter and `current_year()` replaced by their values; autoescape on (`.html` in MiniJinja) |
| `minijinja_macro_heavy`, `minijinja_string_heavy` | MiniJinja `inputs/macro_heavy.html`, `string_heavy.html`, data from `fuel_calibration.rs` (Apache-2.0) | `|items` filter written as `.items()` |
| `minijinja_comparison` | MiniJinja `inputs/comparison/minijinja.html` + footer, bench `cmp_render` against Tera, Askama, Liquid, Handlebars (Apache-2.0) | none (include renamed) |
| `minijinja_map_items` | MiniJinja bench `loop_map_items`: 10,000 entries (Apache-2.0) | `|items` written as `.items()`; integer keys are strings, as JSON has no others |
| `minijinja_tuple_ops` | MiniJinja bench `tuple_ops` (Apache-2.0) | none |
| `tera_big_table` | Tera `benches/templates.rs` `big-table`: 100 x 100 (MIT) | none |
| `tera_teams` | Tera `teams` (MIT) | none |
| `tera_realistic` | Tera `benches/realistic/` (`index.html`, `components.html`, `page.html`) (MIT) | `main.tera`, `index.tera`, `components.tera` are the originals, with template names renamed; the `.j2` files write the `<component/>` calls as imported macros; autoescape on |
| `inja_medium_template` | inja `test/data/benchmark/medium_template.txt` + `small_data.json`, bench `SmallDataMediumTemplate` and `LargeDataMediumTemplate` (MIT) | `main.inja` is the original; `main.j2` writes `lower(name)` as `name|lower` |
| `hf_qwen25`, `hf_hermes2pro`, `hf_smollm3`, `hf_mistral_nemo` | `test/chat_templates/templates/` copies of the Hub templates of Qwen2.5-7B-Instruct, Hermes-2-Pro-Llama-3-8B (tool_use), SmolLM3-3B and Mistral-Nemo-Instruct-2407 (all Apache-2.0), with the same `tools` conversation as the other `hf_*` cases (verbatim, `"transformers": true`) | none |

What was not added, and why:

- Tera `big-context` (`{% break %}` in a loop over 100 structs): Jinja2 has `break` only with the `loopcontrols`
  extension, so Python Jinja2 and most engines cannot run it as published; only Tera and MiniJinja (with `break`) express it.
- inja `LargeDataLargeTemplate` (`large_template.txt`, 160 KB, and a 309 KB `large_data.json`): written in inja's own
  functions (`sort(...)`, `lower(...)`), 470 KB for the pair, and no feature that `large_static` and
  `inja_medium_template` do not exercise. `LargeDataMediumTemplate` renders the same text as the small data (the
  template reads only the first three lists, of 10 items each), so it is the same case.
- Tera `escape.rs` and `value.rs`: micro-benchmarks of Rust functions (`escape_html`, `Value` conversions), not templates;
  `html_autoescape` and `minijinja_string_heavy` cover HTML escaping.
- MiniJinja `minijinja-py/benchmarks/bench.py`, `bench_render_metrics.rs`, `fuel_calibration.rs`: they measure the
  Python-to-Rust bridge (`dict_rows`, `obj_attrs`, `py_filter`, ...) and MiniJinja's fuel limit. The bridge cases belong to
  the `--python-module` column, not the engine comparison.
- llama.cpp's engine (`common/jinja`, release b7756) has no benchmark either: `tests/test-jinja.cpp` is a unit suite of
  language features and `tests/test-chat-template.cpp` renders the model templates of `models/templates/` (the source of
  `test/chat_templates/templates/`) and compares them with expected prompts. jinja.cpp's `tests/test_main.cpp` times each
  of the 31 chat-template cases in `tests/test_chat_template.json` (Qwen, Llama, Mistral, Gemma and DeepSeek families)
  only to print the time; the `hf_*` cases cover the same templates. Nothing to add (docs/tasks/0613).
- minja has no benchmark suite; its `tests/` hold chat-template renders, and the templates in
  `test/chat_templates/templates/` come from the same source (llama.cpp's model template list).
- Jinja's `examples/bench.py` no longer exists in the repository (only `examples/basic`); `mitsuhiko_table` is the
  table benchmark it held.
- Cases that only some engines render: Tera's dialect rejects their Jinja syntax (`macro`, `with`, positional filter arguments, method calls), so `minijinja_all_elements`, `_macro_heavy`, `_string_heavy` and `_tuple_ops` are skipped by it. inja skips
  everything with filters or `autoescape`. MiniJinja escapes `/` (`&#x2f;`) under autoescape, so its autoescape rows
  differ from Python's text and `run.py` leaves them out. minja sorts the keys of `minijinja_map_items`.

Where Jinja2Cpp was not ahead on these cases (median of 3 runs of 3, 2026-12-24): `Render/minijinja_map_items` 3.07 ms,
0.45x Python Jinja2 and level with MiniJinja (task 0673); `Render/tera_realistic` 0.89x Tera and `Render/tera_teams`
0.99x (task 0674). Everywhere else it is ahead of every engine that renders the case, 1.08x to 67x. Since 0673 and 0674
(2026-12-25, one machine): `minijinja_map_items` 1.22 ms, 0.90x Python Jinja2 (0673 stays open); `tera_realistic` 3.12 µs, 1.04x Tera;
`tera_teams` 0.94x-0.99x Tera, within the spread of runs.

## Other C++ engines

`engines_bench` runs the same cases on [inja](https://github.com/pantor/inja) (v3.5.0),
[minja](https://github.com/ochafik/minja) (the Jinja subset written for LLM chat templates;
llama.cpp used it until release b7756, so it is **legacy**; the author's maintained fork),
[llama.cpp's own engine](https://github.com/ggml-org/llama.cpp/tree/master/common/jinja)
(`common/jinja`, release b7756, built from its six sources only; column `llama`) and
[jinja.cpp](https://github.com/wangzhaode/jinja.cpp) (single header, C++11, written for LLM
chat templates; MNN ships a copy; column `jinjacpp`), the engines an embedder would weigh
against Jinja2Cpp (docs/tasks/0120, 0613). It is off by default; enabling it fetches the four
(pinned commits; llama.cpp is shallow-cloned and only `common/jinja` is compiled):

```bash
cmake -S . -B build-rel -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_BENCHMARKS=ON \
  -DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON
cmake --build build-rel --target jinja2cpp_bench engines_bench
python3 bench/run.py --bench build-rel/bench/jinja2cpp_bench --engines build-rel/bench/engines_bench
```

Each engine gets the data in its own form, built once outside the timed loop, as
`jinja2cpp_bench` builds its `ValuesMap` once: inja a `nlohmann::json`, minja a
`minja::Value` (with keys sorted, so its `tojson` orders keys as Jinja2's does), llama.cpp a
`jinja::context` filled by `global_from_json(..., mark_input=true)` (every render copies that
scope, so Render pays for the input marking as llama.cpp's server does) and jinja.cpp a
`ujson::json`. The drivers are in `bench/engines/`, one translation unit per engine (llama.cpp
and jinja.cpp both use the namespace `jinja`; the jinja.cpp one is built as C++11, as its
header needs). A case that makes an engine run out of memory (jinja.cpp does on
`mitsuhiko_table`) is capped by `--memory-mb` (default 4096) and left out. `run.py`
then keeps only the cases where an engine renders exactly what Python Jinja2 renders, with
one allowance: Jinja2's `tojson` escapes `<`, `>`, `&` and `'` for HTML and minja's does not
(neither does Hugging Face's), so those four escapes are undone before comparing. A case a
driver cannot run (an error, or a setting the engine lacks) is skipped and the reason goes to
`<dump-dir>/<engine>/<case>.err` with `engines_bench --dump-dir`. inja's dialect differs
from Jinja's (functions instead of filters, double-quoted strings, no tuple unpacking), so a
case may carry `main.inja`, the same template written for inja; `mitsuhiko_table` does.

### Where the engines stand

Median of three runs on master 8ebe1ea (2026-12-22), Release, GCC 13, in a 4-core cloud container
(expect 10-30% noise; the first run after a build is an outlier on several `Load` rows, the median
drops it). In parentheses: how many times faster Jinja2Cpp is. A blank cell is an engine that does
not render that case the way Python does.

| Benchmark | Jinja2Cpp | Python Jinja2 | inja | minja |
|---|---:|---:|---:|---:|
| `Render/chat_llama` | 28.5 µs | 103 µs (3.6x) |  | 139 µs (4.9x) |
| `Render/chat_mistral` | 50.6 µs | 201 µs (4.0x) |  |  |
| `Render/chat_qwen` | 27.1 µs | 124 µs (4.6x) |  | 133 µs (4.9x) |
| `Render/dict_ops` | 23.5 µs | 60.1 µs (2.6x) |  | 294 µs (13x) |
| `Render/for_filter_if` | 26.6 µs | 175 µs (6.6x) |  | 209 µs (7.9x) |
| `Render/for_loop_vars` | 12.7 µs | 187 µs (15x) |  | 280 µs (22x) |
| `Render/for_range` | 2.52 µs | 15.6 µs (6.2x) | 19.2 µs (7.6x) | 108 µs (43x) |
| `Render/large_static` | 1.78 µs | 10 µs (5.6x) | 7.92 µs (4.4x) | 9.85 µs (5.5x) |
| `Render/macros` | 50.6 µs | 554 µs (11x) |  | 614 µs (12x) |
| `Render/many_tags` | 57.5 µs | 487 µs (8.5x) |  | 2.45 ms (43x) |
| `Render/mitsuhiko_table` | 440 µs | 1.27 ms (2.9x) | 4.47 ms (10x) | 13.5 ms (31x) |
| `Render/plain_text` | 73.4 ns | 5.34 µs (73x) | 311 ns (4.2x) | 200 ns (2.7x) |
| `Render/substitute` | 112 ns | 5.71 µs (51x) | 501 ns (4.5x) | 648 ns (5.8x) |
| `Load/chat_llama` | 28.4 µs | 7.86 ms (277x) |  | 351 µs (12x) |
| `Load/many_tags` | 821 µs | 202 ms (246x) |  | 7.64 ms (9.3x) |
| `Load/mitsuhiko_table` | 3.41 µs | 1.29 ms (377x) | 8.28 µs (2.4x) | 51.6 µs (15x) |
| `Load/large_static` | 8.28 µs | 4.99 ms (602x) | 65.8 µs (8.0x) | 891 µs (108x) |
| `Load/plain_text` | 213 ns | 134 µs (628x) | 203 ns (0.95x) | 1.08 µs (5.1x) |
| `Load/substitute` | 504 ns | 264 µs (525x) | 721 ns (1.43x) | 5.58 µs (11x) |

Jinja2Cpp renders every shared case faster than the other C++ engines, by 2.7x to 43x. On `Load`
it is ahead of minja everywhere (5.1x to 108x) and level with inja on the smallest templates:
`Load/plain_text` is 0.95x (203 ns against 213 ns, per run 0.96x, 1.23x and 0.89x with a CV of
12%, so neither is clearly ahead) and `Load/substitute` 1.4x in Jinja2Cpp's favour; it was 0.26x
and 0.39x in October (task 0131; the fixed cost per `Load` fell by about a fifth in
instructions, 0515 and 0164). inja renders only five cases, none with filters: its dialect is
too far from Jinja's for the rest, and with `nlohmann::ordered_json` as its data type v3.5.0
crashes in `range`. minja renders 13 of the 20 cases, including two of the three chat
templates here (`chat_mistral` differs from Python); it has no `include`, `import` or
`extends`, no `is even` test and no `title` or `format` filter. It falls far behind on loops that
write many small values (31-43x on `mitsuhiko_table`, `many_tags` and `for_range`), so it is
closest to Jinja2Cpp only on the chat templates it was written for (4.9x). No row is clearly
lost to another C++ engine.

### llama.cpp's engine and jinja.cpp on the chat templates (docs/tasks/0613)

Median of 3 runs of 0.05 s on master b44c3eb plus this change, Release, GCC 13, 4-core cloud
container (expect 10-30% noise). In parentheses: how many times slower than Jinja2Cpp. Both
engines render the same text as transformers on these cases (`run.py` checks it); minja and inja
cannot run them (no `transformers` environment). llama.cpp's engine renders 11 of the 42 cases
the same as Python, jinja.cpp 3: the rest use `include`/`import`/`extends` (neither has them),
autoescape, filters or tests they lack, or give different text.

| Benchmark | Jinja2Cpp | llama.cpp (b7756) | jinja.cpp |
|---|---:|---:|---:|
| `Render/hf_deepseek_v31` | 12.7 µs | 299 µs (23.6x) | 58.5 µs (4.6x) |
| `Load/hf_deepseek_v31` | 51.3 µs | 244 µs (4.8x) | 135 µs (2.6x) |
| `Render/hf_qwen25` | 14 µs | 189 µs (13.5x) | 34.1 µs (2.4x) |
| `Load/hf_qwen25` | 41.2 µs | 134 µs (3.2x) | 77.4 µs (1.9x) |
| `Render/hf_qwen3` | 19.6 µs | 311 µs (15.9x) | 71.3 µs (3.6x) |
| `Load/hf_qwen3` | 69.7 µs | 256 µs (3.7x) | 134 µs (1.9x) |
| `Render/hf_smollm3` | 11.1 µs | 184 µs (16.6x) | |
| `Load/hf_smollm3` | 39.8 µs | 129 µs (3.2x) | |

0247's exit criterion (Render at least on par with the fastest rival, Load within 1.1x, or the
exception recorded) holds against llama.cpp's engine on every chat-template case: it is slower
than Jinja2Cpp on all 22 rows it renders, 2.9x to 160x. The rows where Jinja2Cpp is not ahead of every
engine (`Load/plain_text` and the other tiny `Load` cases against inja, task 0131) do not involve it.

## Comparison report (docs/tasks/0246)

`docs/comparison.md` is generated, not written: `bench/report.py` joins the output of `run.py --out` (speed),
`parity_matrix.py --out` (the parity corpus through each C++ engine, `robustness_driver --emit`), `robustness/run.py
--out` and `injection_probe`, plus four optional inputs: `jinja2cpp_bench --threads` (throughput of one shared
template), the JUnit report of `python/tests/test_parity_corpus.py` (the Python module's pass rate), the Hub sweep's
`report.json` (0614) and `footprint/run.py --json` (0615). The page's "Reproduce" section lists the commands; the
`comparison` workflow runs the first group on tags and on demand, builds the Python module for `run.py
--python-module`, takes the last two from the latest successful `hub-sweep` and `footprint` runs (the footprint
table takes about 20 minutes of clean builds and the sweep needs the Hugging Face Hub), and uploads the page. The
site publishes the copy in `docs/comparison.md` at `/docs/comparison/` (`bin/sync-library-docs` of
jinja2cpp.github.io). The 0613 numbers below are the ones the page carries.

## Bare metal (docs/tasks/0758)

The `comparison` workflow measures the same build twice: on the GitHub runner, and on a machine without neighbours,
a bare-metal runner of [Bencher](https://bencher.dev/docs/explanation/bare-metal/) (4 cores in a Firecracker VM, one
job at a time, no network). The page quotes the bare-metal averages and shows both sets of tables. The results are
public in the Bencher project `jinja2cpp-speed-comparison`.

- `bench/bencher/stage.sh` builds the image from the programs, the Python interpreter with its packages and the shared
  libraries of the machine that built them, so that the two runs differ in the hardware alone.
- `bench/bencher/shard.py`, the image's entry point, runs `run.py` on every n-th case and prints Bencher Metric Format
  (version 0: pass `--adapter json_v0`). All engines of a case run in the same job, so a ratio never mixes machines.
- `bench/bencher/merge.py` joins the shards into one `results.json`, the `--bare-metal` input of `report.py`. Shards of
  several rounds give the median.

```bash
# after the release build and the Python module's build of .github/workflows/comparison.yml, on Ubuntu 24.04
bench/bencher/stage.sh build-rel build-py registry.bencher.dev/PROJECT:TAG   # `python` must not be the system's
docker run --rm --network none registry.bencher.dev/PROJECT:TAG --shard 1 --shards 5 --python-module   # try it here first
docker login registry.bencher.dev --username PROJECT   # password: an API key of the project
docker push registry.bencher.dev/PROJECT:TAG
for shard in 1 2 3 4 5; do
  bencher run --project PROJECT --image PROJECT:TAG --spec intel-v1 --testbed intel-v1 --branch master \
    --adapter json_v0 --job-timeout 300 --format json --shard $shard --shards 5 --python-module > $shard.json
done
python3 bench/bencher/merge.py --out bare-metal.json 1.json 2.json 3.json 4.json 5.json
```

## Robustness column (docs/tasks/0613)

Speed is only half of what an embedder weighs. minja's README says its use is "at your own
risk" and that it has "limited fuzzing tests"; Jinja2Cpp fuzzes nine targets nightly and caps
render memory, output size and recursion. `bench/robustness/run.py` puts a number on it: it
replays three input sets through every engine, built with AddressSanitizer, under one memory cap
and one time cap per input, and counts the outcomes.

| Set | Inputs | What |
|---|---:|---|
| `regressions` | 47 | `fuzz/regressions/*.j2`, the inputs that once broke Jinja2Cpp, rendered with an empty context |
| `parity` | 3874 | the cases of the parity corpus that need no loader files (`test/parity/expected/`), with their contexts |
| `chat` | 864 | the 72 chat templates of `test/chat_templates/templates/` with each of the 12 conversations |

```bash
cmake -S . -B build-asan -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_CXX_FLAGS="-fsanitize=address -fno-omit-frame-pointer" -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address \
  -DJINJA2CPP_BUILD_BENCHMARKS=ON -DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON
cmake --build build-asan --target robustness_driver
python3 bench/robustness/run.py --driver build-asan/bench/robustness/robustness_driver \
  --out counts.json --expect-clean jinja2cpp
```

`robustness_driver` renders a stream of inputs with one engine and prints one line per input, so
a crash costs one input and `run.py` restarts the driver after it (the method of 0624's
differential check). The caps are 1 GiB resident (`ASAN_OPTIONS=hard_rss_limit_mb`, with
`allocator_may_return_null=1` so a huge request is a `bad_alloc`; without a sanitizer the driver
sets `RLIMIT_AS`) and 10 s per input (a watchdog thread). The engines are Jinja2Cpp with its
default limits (the chat-template preset for `chat`), inja, minja, llama.cpp's engine and
jinja.cpp; the Rust engines are memory-safe by construction and their panics are not in this
table. Outcomes:

- **accepted**: parsed and rendered; **rejected**: the engine reported an error. Neither is a
  quality grade: a template another dialect cannot parse is rejected, and an engine that accepts
  almost everything (jinja.cpp rejects 142 of the 4785) is not more correct. Parity with
  Python is what `run.py --engines` and the parity corpus measure.
- **crash**: a signal, an ASan report or an abort (a stack overflow counts); **hang**: one input
  ran past 10 s; **memory**: `bad_alloc` or the 1 GiB resident cap.

Result on master db80756, clang 18, 4785 inputs (the parity corpus grows, so the count moves; the `robustness` workflow's job summary and `docs/comparison.md` carry the current one; 10 minutes):

| Engine | Accepted | Rejected | Crashes | Hangs | Memory blow-ups |
|---|---:|---:|---:|---:|---:|
| Jinja2Cpp | 3349 | 1436 | 0 | 0 | 0 |
| inja v3.5.0 | 196 | 4583 | 6 | 0 | 0 |
| minja (2026-05-09) | 1758 | 2981 | 41 | 1 | 4 |
| llama.cpp engine (b7756) | 1665 | 3062 | 54 | 0 | 4 |
| jinja.cpp (2026-03-04) | 4530 | 142 | 4 | 3 | 106 |

Per set, the counts and the hangs are in `counts.json` (`--out`). Only counts are published, never
an input that takes a rival down; `--reproducers-dir` writes them locally for the engine's
maintainers. `--expect-clean jinja2cpp` fails the run on any crash, hang or memory outcome of
Jinja2Cpp, so a release candidate can use it as a gate. The `robustness` workflow (`.github/workflows/robustness.yml`, docs/tasks/0679)
runs it weekly and on demand with the commands above, writes the table to the job summary and
uploads `counts.json`; release gate G13 cites a green run on the candidate. The caps are those of 0624's
differential check (1 GiB); the time cap is shorter because the C++ side is faster than Python.
Read the table with its limits in mind: the inputs are ours (the regressions are Jinja2Cpp's own
fuzz findings, the parity cases use Jinja2 syntax that inja does not speak), so a rival's count is a
floor on what a template author or attacker can do, not a ranking of engines.

## Injection safety (docs/tasks/0613)

A chat server renders text from users into a prompt. If that text contains a model's special
token (`<|im_start|>`), the model must not read it as one. Two designs:

- **llama.cpp marks input.** Every value from the request is a string whose parts carry
  `is_input`; the server tokenizes marked parts without parsing special tokens. The template's
  own text stays unmarked.
- **Jinja2Cpp neutralizes.** In prompt mode (`AutoescapeMode::Prompt`, docs/cpp-only-filters.md)
  every `{{ }}` that is not Markup gets a space after the first character of each special token
  (`< |im_start|>`), so the output holds no token a tokenizer could parse as special; the
  template's literals and the params named in `ChatTemplateOptions::promptSafeParams` (`bos_token`)
  stay as they are.

`injection_probe` compares them on the same chat cases: it renders each of the 72 templates with
each of the 12 conversations, and again with 15 special tokens appended to the text of every
message, and counts the occurrences the injection added (`<build>/bench/robustness/injection_probe
--verbose`, from the repository root). For llama.cpp an extra occurrence inside marked text counts as safe, one outside it as a leak.

| Engine | Renders | Leaky renders | Leaked tokens | Tokens left in marked text |
|---|---:|---:|---:|---:|
| Jinja2Cpp prompt mode | 704 | 0 | 0 | n/a (none are written) |
| llama.cpp (b7756) | 648 | 14 | 225 | 19620 |

The 14 leaky llama.cpp renders (tool conversations, a system prompt, reasoning content) have one
thing in common: the text passed through `tojson` and came out unmarked, so a server relying on
the marks tokenizes it with special tokens parsed. That is a property of this release on these
templates, not a statement about its design. Jinja2Cpp leaked nothing on its 704 renders; the
guarantee and its limits (a template that writes a fragment around a value) are in
docs/cpp-only-filters.md.

**Could a server built on llama.cpp's input marks move to Jinja2Cpp?** The recipe exists, the
mechanism differs, one capability is missing:

1. Read the model's special tokens (`examples/chat_template_specials.h` does it from
   `tokenizer_config.json`), call `ConfigureForChatTemplates` with `promptSafeParams` naming
   `bos_token` and `eos_token`, set `autoescape`, `autoescapeMode = Prompt` and a `PromptEscaper`.
2. Tokenize the whole output with special tokens parsed: the escaper has already broken every
   token that came from a value.
3. The difference: llama.cpp keeps the user's text byte for byte and tokenizes it as plain text;
   Jinja2Cpp changes it (a space inside the token), so the model reads `< |im_start|>` where the user
   typed `<|im_start|>`. A server that needs the verbatim text, or any other use of provenance,
   needs per-part marks in the output. Jinja2Cpp has none (`RenderOptions::generationSpans` marks
   assistant output only); task 0678 records it.

## Footprint and portability (docs/tasks/0615)

LLM runtimes write their own engines mostly for footprint, build simplicity and license, so the
first questions about Jinja2Cpp are how big it is, how long it takes to build and what it needs.
`bench/footprint/run.py` answers them with one command:

```bash
python3 bench/footprint/run.py --out table.md --json footprint.json     # about 20 minutes on 4 cores
python3 bench/footprint/run.py --build-type MinSizeRel --only static inja minja "llama.cpp common/jinja" jinja.cpp
```

For each engine it builds the hello world of `bench/footprint/` (load `Hello {{ name }}!`, render it,
check the output) and an empty program with the same output, and reports the size the engine adds
(stripped program minus stripped empty program, the shared library added for the shared row), the
seconds of a clean build of everything the program needs (ccache off), the non-system headers one
translation unit includes, the third-party code and the license (`sbom/components.json`). Every
program is compiled with `-ffunction-sections` and linked with `--gc-sections`, the flags of an
embedder who cares about size. The rivals are the pins of `bench/engines/fetch.cmake`, the same as
for the speed columns. `.github/workflows/footprint.yml` produces the table on the CI runner
weekly and keeps it as an artifact, for the comparison report (task 0246).

Measured on the 4-core container with GCC 13.3, Linux x86-64: the Jinja2Cpp rows at commit 4b9d29b
(task 0699's changes), the static row's sizes with task 0709's on top of ce18fdb, the rivals at db80756 (the 2026-12-26 master; their rows do not depend on
Jinja2Cpp):

| Engine | Added, Release -O3 (KiB) | Added, MinSizeRel -Os (KiB) | Clean build, Release (s) | Headers a program includes (count, KiB) | Needs besides the standard library | License |
|---|---:|---:|---:|---:|---|---|
| Jinja2Cpp static | 5614 | 3555 | 177 | 18, 340 | expected-lite, fmt, fast_float, plus vendored unordered_dense, lexertk, value_types | MPL-2.0 |
| Jinja2Cpp shared (program + library) | 6976 | n/a | 182 | 18, 340 | the same | MPL-2.0 |
| Jinja2Cpp trimmed (no Unicode names, no chat preset) | 5483 | n/a | 186 | 18, 340 | the same | MPL-2.0 |
| inja | 304 | 204 | 9 | 61, 1026 | nlohmann_json | MIT |
| minja | 549 | 381 | 15 | 47, 1058 | nlohmann_json | MIT |
| llama.cpp `common/jinja` | 444 | 296 | 8 | 52, 976 | nlohmann_json | MIT |
| jinja.cpp | 268 | 176 | 7 | 3, 1042 | nlohmann_json | Apache-2.0 |

Reading it honestly: Jinja2Cpp is 11-22 times larger and 12-25 times slower to build than the four
header-only rivals, and they win this table. The size is a known cost: what it buys is what the
rivals leave out (the robustness column and `docs/parity.md` count it): every filter, test and
string method, the sandbox, autoescape, narrow and wide strings, big integers, the cycle collector
and the full Unicode and HTML tables. A template is only known at run time, so `Template::Load`
reaches every filter, test and statement and the linker can drop none of them. Task 0699 cut what
the program carries without any of it (9271 to 5947 KiB at Release, 6475 to 3855 at MinSizeRel):

| Step (task 0699) | Static hello world, Release (KiB) | Instruction gate |
|---|---:|---|
| master db80756 / 2d75a71 | 9271 | |
| the library compiled with `-ffunction-sections -fdata-sections`, so `--gc-sections` drops what the program never reaches | 6226 | unchanged on every case |
| `ApplyStringConverter` reads the text in place instead of visiting the variant (about 1500 dispatch stubs) | about 5990 (by difference) | 0 to -4% |
| the generated Unicode tables `inline constexpr`, one copy instead of one per file | 5947 | unchanged |
| not taken: `-O2` instead of `-O3` | -350 | +5 to +15% |
| task 0709: the operator TypeError out of line, with a larger GCC inline budget for the eight files a render spends its time in (`CMakeLists.txt`) | 6034 to 5614 (master had grown since) | -1.5 to +0.4% |

What is left, measured with `nm --size-sort` on the unstripped program: 4.5 MB of code spread over
thousands of functions (no single family above 0.2 MB), 0.68 MB of it in symbols
naming `wchar_t` (about half of that is narrow code whose mangled names mention a wide type: a
prototype without wide text saves 324 KiB, task 0710; `TemplateW` itself is about 30 KB),
0.5 MB of unwind tables, and the 0.45 MB Unicode name table, which `-DJINJA2CPP_WITH_UNICODE_NAMES=OFF`
removes. The header count favours Jinja2Cpp only because its sources are compiled into the library:
a consumer includes 18 headers where a header-only engine puts its whole implementation in the
consumer's translation unit (the build-time column carries that cost).

### Portability

`.github/workflows/cross-build.yml` cross-builds the library and the same hello program for Android
arm64 (NDK), the iOS simulator (arm64) and Emscripten, weekly and on every change to the CMake files.
The Emscripten program is run under Node; the Android and iOS programs are built and linked but not
run (no device on the runners, task 0700). The rivals are not cross-built: they are header-only C++
and take whatever their consumer's compiler gives them; whether they do build on those targets is
not measured here.

### The license in plain terms

Jinja2Cpp is MPL-2.0 (`docs/licensing.md`). It has file-level copyleft: if you change one of its
files and ship the result, you publish your change to that file under the MPL. Your own code that
calls it, links to it or sits next to it stays yours and can be closed source, in a product you
sell; you keep the license notice and `THIRD-PARTY-NOTICES.txt` with what you ship. inja, minja and
llama.cpp's engine are MIT (keep the notice, nothing more), jinja.cpp is Apache-2.0 (keep the
notice, with an explicit patent grant).

## Rust engines

`rust_engines_bench` (`bench/rust`, a cargo crate) runs the same cases on
[MiniJinja](https://github.com/mitsuhiko/minijinja) 2.24, the Jinja2 implementation by
Jinja2's author that Hugging Face's Rust LLM servers use for chat templates, and
[Tera](https://github.com/Keats/tera) 2.4, the Jinja2/Django-like engine of the Rust web
ecosystem, rewritten as a bytecode VM in v2 (docs/tasks/0135). It is off by default;
enabling it needs cargo, which fetches both from crates.io at the versions `Cargo.lock` pins:

```bash
cmake -S . -B build-rel -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_BENCHMARKS=ON \
  -DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON -DJINJA2CPP_BENCH_WITH_RUST_ENGINES=ON
cmake --build build-rel --target jinja2cpp_bench engines_bench rust_engines_bench
python3 bench/run.py --bench build-rel/bench/jinja2cpp_bench --engines build-rel/bench/engines_bench \
  --engines build-rel/bench/rust/release/rust_engines_bench
```

The driver takes `engines_bench`'s flags (`--cases-dir`, `--dump-dir` and the
`--benchmark_*` flags `run.py` passes) and prints Google Benchmark JSON, so `run.py`
treats it as one more engines binary; it measures thread CPU time with the same
grow-the-batch loop. The data is built once outside the timed loop, as for the other
engines: a `minijinja::Value`, a `tera::Context`. Both crates are built with cargo's
default release profile (no LTO), as Jinja2Cpp is built without it.

- MiniJinja is set up as an embedder running Jinja2 templates would: with
  `minijinja-contrib` (its `truncate`, `wordcount`, ...) and Python's string and dict
  methods (`pycompat`), and a `tojson` that writes `", "` and `": "` between items as
  Jinja2 does (its own writes compact JSON, so every tool definition in the chat templates
  would differ; Rust LLM servers register one like it) and sorts keys as Jinja2's does
  (not for the `hf_*` cases, whose transformers `tojson` does not). The data keeps the
  insertion order of `data.json` (`preserve_order` in MiniJinja and serde_json), as Python's
  dicts do, so a template iterating `dict.items()` sees the keys in Jinja2's order
  (`chat_mistral`, `hf_qwen3`). It renders 20 of the 25 cases Python runs; not
  `filters` (no `center`), `html_autoescape` (contrib's `truncate` takes the length only as
  a keyword), `hf_gpt_oss`, `hf_mistral_small` and `mitsuhiko_table_wide` (no wide strings,
  as for every other engine).
- Tera's dialect is further from Jinja's: keyword-only filter and function arguments
  (`range(end=100)`), components instead of macros, no `namespace`, no `loop.cycle`, no
  `trim_blocks`/`lstrip_blocks`. A case may carry `<name>.tera` next to `<name>.j2`, the
  same template in Tera's dialect, which replaces it for Tera; seven cases do. Where a
  feature is missing the translation spells it out (`loop.cycle` becomes an `if` on
  `loop.index0 is even`, `for ... if` an `if` inside the loop, `dictsort` a sorted `keys`
  loop), so those rows measure the same output but not quite the same operations. Tera
  has no parse-only step: its `Load` adds the template, which also relinks the template
  set (inheritance chains, includes). It renders 11 cases, none of the chat templates.

### Where the Rust engines stand

Median of three `run.py` runs on master 8ebe1ea (2026-12-22), Release, GCC 13, MiniJinja 2.24 and
Tera 2.4, in a 4-core cloud container (expect 10-30% noise; docs/tasks/0136 compares an earlier
state with the first table, on faea865). In parentheses: the engine's time over Jinja2Cpp's, so
above 1 means Jinja2Cpp is faster. minja is in the table for reference; inja's rows are in the
previous section.

| Benchmark | Jinja2Cpp | Python Jinja2 | MiniJinja | Tera | minja |
|---|---:|---:|---:|---:|---:|
| `Render/chat_llama` | 28.5 µs | 103 µs (3.6x) | 52.9 µs (1.9x) |  | 139 µs (4.9x) |
| `Render/chat_mistral` | 50.6 µs | 201 µs (4.0x) | 90.6 µs (1.8x) |  |  |
| `Render/chat_qwen` | 27.1 µs | 124 µs (4.6x) | 49.4 µs (1.8x) |  | 133 µs (4.9x) |
| `Render/config_file` | 126 µs | 1.09 ms (8.7x) | 247 µs (1.9x) |  |  |
| `Render/dict_ops` | 23.5 µs | 60.1 µs (2.6x) | 92.1 µs (3.9x) | 35.3 µs (1.5x) | 294 µs (13x) |
| `Render/expressions` | 29.9 µs | 61.2 µs (2.0x) | 178 µs (5.9x) | 112 µs (3.7x) |  |
| `Render/for_filter_if` | 26.6 µs | 175 µs (6.6x) | 91.2 µs (3.4x) | 27.9 µs (1.05x) | 209 µs (7.9x) |
| `Render/for_loop_vars` | 12.7 µs | 187 µs (15x) | 46.9 µs (3.7x) | 21.6 µs (1.7x) | 280 µs (22x) |
| `Render/for_range` | 2.52 µs | 15.6 µs (6.2x) | 13 µs (5.2x) | 10.7 µs (4.2x) | 108 µs (43x) |
| `Render/inheritance` | 11.1 µs | 266 µs (24x) | 28.2 µs (2.5x) | 14.3 µs (1.29x) |  |
| `Render/large_static` | 1.78 µs | 10 µs (5.6x) | 3.63 µs (2.0x) | 2.6 µs (1.46x) | 9.85 µs (5.5x) |
| `Render/macros` | 50.6 µs | 554 µs (11x) | 266 µs (5.2x) |  | 614 µs (12x) |
| `Render/many_tags` | 57.5 µs | 487 µs (8.5x) | 174 µs (3.0x) | 158 µs (2.8x) | 2.45 ms (43x) |
| `Render/mitsuhiko_table` | 440 µs | 1.27 ms (2.9x) | 1.7 ms (3.9x) | 621 µs (1.41x) | 13.5 ms (31x) |
| `Render/plain_text` | 73.4 ns | 5.34 µs (73x) | 315 ns (4.3x) | 93.2 ns (1.27x) | 200 ns (2.7x) |
| `Render/strings` | 42.8 µs | 250 µs (5.9x) | 159 µs (3.7x) |  |  |
| `Render/substitute` | 112 ns | 5.71 µs (51x) | 404 ns (3.6x) | 132 ns (1.18x) | 648 ns (5.8x) |
| `Load/chat_llama` | 28.4 µs | 7.86 ms (277x) | 35.7 µs (1.26x) |  | 351 µs (12x) |
| `Load/config_file` | 7.46 µs | 2.78 ms (372x) | 8.08 µs (1.08x) |  |  |
| `Load/for_range` | 977 ns | 436 µs (446x) | 1.07 µs (1.10x) | 3 µs (3.1x) | 9.15 µs (9.4x) |
| `Load/inheritance` | 1.61 µs | 755 µs (469x) | 2.27 µs (1.41x) | 8.76 µs (5.5x) |  |
| `Load/large_static` | 8.28 µs | 4.99 ms (602x) | 48.9 µs (5.9x) | 74.8 µs (9.0x) | 891 µs (108x) |
| `Load/many_tags` | 821 µs | 202 ms (246x) | 841 µs (1.02x) | 2.36 ms (2.9x) | 7.64 ms (9.3x) |
| `Load/mitsuhiko_table` | 3.41 µs | 1.29 ms (377x) | 5.13 µs (1.5x) | 10 µs (2.9x) | 51.6 µs (15x) |
| `Load/plain_text` | 213 ns | 134 µs (628x) | 288 ns (1.35x) | 1.17 µs (5.5x) | 1.08 µs (5.1x) |
| `Load/substitute` | 504 ns | 264 µs (525x) | 597 ns (1.19x) | 1.88 µs (3.7x) | 5.58 µs (11x) |

Against the Rust engines no row is clearly lost any more (docs/tasks/0136 explains the October
gaps; the shrinkage since then is in `perf-track/2026-12-22-engines.md`, checked by instruction
counts, not wall clock):

- **MiniJinja's `Load` is level** on the small templates: 1.02x to 1.2x in Jinja2Cpp's favour on
  `many_tags`, `for_filter_if`, `dict_ops`, `strings`, `config_file` and `for_range` (it parsed 1.4-1.7x
  as fast in October, and the CV of those cells is 10-30%, so read them as level), and 1.3-1.6x
  ahead on the chat templates, `inheritance` and `mitsuhiko_table`. `large_static` is 5.9x. Renders
  are 1.8x to 5.9x ahead on every row.
- **Tera**: Jinja2Cpp is ahead on every render it shares, from 1.05x on `for_filter_if` (level;
  per run 1.09x, 0.92x, 1.05x) and 1.18x on `substitute` (it was 0.71x in October) to 4.2x on `for_range`;
  `Load` is 2.9x to 9x ahead. Tera has no parse-only step, so its `Load` includes relinking.
- Python Jinja2 is slower on every row: renders by 1.3x (`big_int_radix`, bound by arithmetic) to
  73x, loads by 170x to 630x.

## Instruction counts

Timings on shared machines are noisy; instruction counts are not. `count.py` runs each
benchmark under callgrind, collecting only the measured loop, and reports instructions
per iteration, repeatable to about 0.05% for the same binary when it is built with a fixed
name-hash key. The library keys its hash of names per process (src/hash_map.cpp), so which
names share a group changes from run to run, and a name-heavy case's count with it:
`Render/hf_qwen3` moved by up to 1.6% between runs of one binary (docs/tasks/0506). CI's count
builds set the key, and a local count should too:

```bash
cmake -S . -B build-rel -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_BENCHMARKS=ON \
  -DCMAKE_CXX_FLAGS=-DJINJA2CPP_NAME_HASH_KEY=0x2545F4914F6CDD1D
python3 bench/count.py --bench build-rel/bench/jinja2cpp_bench --out before.json
# ... change the code, rebuild ...
python3 bench/count.py --bench build-rel/bench/jinja2cpp_bench --baseline before.json
```

With `--baseline` it exits with status 2 when a benchmark costs more than `--threshold`
(3% by default) over the baseline. The whole suite takes about 10 seconds on 4 cores.
The `instructions` job of `.github/workflows/benchmark.yml` does this on every pull
request that touches the engine, building the base commit and the PR head on the same
runner. Instructions are not time (cache misses and branch mispredictions do not show), so
confirm a real improvement with `run.py` as well.

In `--count` mode the driver loads only the case it counts, not the whole cases directory:
the heap the counted loop starts from then does not depend on the other cases. With all of
them loaded, glibc's malloc took other paths once four cases were added, and `Load/strings`
moved by 0.45% with no change in the library (docs/tasks/0384). A count that moves while
allocations stay the same is often heap layout; `LD_PRELOAD=libjemalloc.so.2` under
callgrind tells layout from code.

The driver also replaces the global `operator new` and reports heap allocations and
bytes per iteration; `count.py` prints them next to the instructions (with the change
against a baseline that has them) but does not gate on them. One benchmark by hand:

```bash
build-rel/bench/jinja2cpp_bench --count=Render/mitsuhiko_table --count-iters=5
# allocations 4053 bytes 1196331
```

### Memory

After the counted iterations, `--count` runs one more iteration with the allocator
following how many heap bytes are held (malloc's usable size of each block, so what a block
really occupies) and prints `memory retained <n> peak <n>`; `count.py` shows them as the
`Retained` and `Peak` columns (docs/tasks/0121):

- `Load/<case>`: `Retained` is what the loaded template keeps, the figure that matters
  to a cache of many templates; `Peak` adds the parser's transient memory.
- `Render/<case>`: `Peak` is the most a render holds at once, including the output string
  as it grows; `Retained` is what a render leaves behind after its output is freed, and
  anything above 0 is a leak or a cache that grows per render.

Like the counts, both are repeatable for the same binary. They are glibc's figures on
Linux (`_msize` on Windows, `malloc_size` on macOS), so compare runs on one platform only.
The trend charts show `Retained` for `Load/*` and `Peak` for `Render/*`.

On master 698f881, a tag-heavy template keeps 11 to 30 times its source once loaded (static
text costs little: `large_static` keeps 1.4 times): 39 KB of `many_tags`
(2,400 tags) becomes 1.14 MB, about 470 bytes per tag, and the 3.5 KB `chat_llama` 38 KB
(docs/tasks/0130). Render peaks follow the output: `mitsuhiko_table` peaks at 347 KB for a
344 KB output and its wide twin at 1.38 MB (four-byte `wchar_t`, plus the old buffer while the
string grows), while `dict_ops` peaks at 35 KB for 1.8 KB of output.

The bookkeeping costs a few instructions per allocation in every `--count` run: introducing
it moved the counts by +0.0% to +1.1% (`Load/plain_text`) at once, one step in the trend.

### Cache misses

`count.py --cache-sim` also runs callgrind's cache simulation (`--cache-sim=yes`) and prints
a second table of misses per iteration (docs/tasks/0137): D1 read misses (`D1mr`), D1 write
misses (`D1mw`), last-level data read misses (`DLmr`) and instruction fetch misses
(`I1mr`). The suite takes about 20 seconds instead of 12. The PR gate and the trend run
with it; the misses are reported and never fail a job.

```bash
python3 bench/count.py --bench build-rel/bench/jinja2cpp_bench --cache-sim --out before.json
python3 bench/count.py --bench build-rel/bench/jinja2cpp_bench --cache-sim --baseline before.json
```

Where one case misses, per function:

```bash
valgrind --tool=callgrind --cache-sim=yes --collect-atstart=no --toggle-collect='*CountedRegion*' \
  --callgrind-out-file=cg.out build-rel/bench/jinja2cpp_bench --count=Render/many_tags --count-iters=5
callgrind_annotate --show=D1mr --sort=D1mr cg.out | less
```

How to read them:
- The model is fixed, not the host's: 32 KB 8-way I1 and D1 and an 8 MB 16-way last level,
  64-byte lines, no L2 and no prefetcher. Compare relative changes, not absolute numbers;
  real hardware hides many of these misses (`many_tags` renders at about 3.2 instructions
  per cycle).
- `D1mr` is the locality figure: the parse tree's layout shows on `Render/many_tags` and on
  Load, user data and output on `Render/mitsuhiko_table`. `D1mw` is mostly output writes.
  `I1mr` is code footprint: Load and macro calls. `DLmr` is 0 today, since every working
  set fits in 8 MB; it moves only when a case's data outgrows the last level.
- Misses depend on addresses. Stack addresses follow the length of the program's arguments
  and environment, so `count.py` runs every case as `./b --cases-dir=c` through links in a
  temporary directory, with an empty environment: the same binary gives the same misses from
  any build directory and with any environment (before that, a longer path to the same binary moved
  `Render/macros`' D1 read misses by 80% and its instructions by up to 0.3%). Code and
  static data addresses still move with any rebuild: in the PR gate of #417, base and head
  were the same C++ sources built in two directories, the instructions matched exactly, and
  the misses still differed by up to 14% on `Render/macros` (720 misses), 21% on small write
  counts and 3.4% on `Load/many_tags` (56k). The source and build paths end up in the
  binary (`__FILE__`), so the gate now builds both with `-ffile-prefix-map` to fixed names,
  and unchanged code gives identical misses. A real code change still moves addresses: read
  a change on a count of hundreds only when it is tens of percent, and expect a few percent
  of noise on the cases with thousands. The fixed
  layout applies without `--cache-sim` too, so it also removed the small difference the PR
  gate saw between `build/` and `build-base/`; introducing it moved the instruction counts
  by -1.1% to +1.3% once (and `Load/*` memory by a few bytes, since the template names
  hold the shorter path), one step in the trend.

`--data=reflect` (on both `jinja2cpp_bench` and `count.py`) passes each case's `data.json`
through the nlohmann JSON binding (`jinja2::Reflect`) instead of converting it to a
`ValuesMap`, so every lookup goes through a user `IMapItemAccessor`. Wide cases still
convert. Compare a reflect run only with another reflect run.

CI counts this path too (docs/tasks/0329), for the `Render/*` cases, with
`count.py --data reflect --filter '^Render/' --skip-same convert.json`: the rows that count
the same as the default run (no data, or a wide template) are left out. The PR gate compares
base and head in the step summary and does not fail on them.

## Trend

The `trend` job of `.github/workflows/benchmark.yml` runs `count.py` on every push to
master that touches the engine and appends the counts to `history.jsonl` on the
[`bench-data`](https://github.com/jinja2cpp/Jinja2Cpp/tree/bench-data) branch, one record
per commit. Rows named `Render/<case>@reflect` are the same case with the data passed through
the nlohmann binding, and drift watches them like any other row. `bench/trend.py` then rewrites that branch's README (latest counts against
the previous and the first record, and a table of cache misses against the previous record)
and one SVG chart per benchmark with instructions, allocations, memory, D1 read misses and
I1 misses per iteration, so a merged change shows up as a step. Drift ignores the misses. To draw it locally:

```bash
git fetch origin bench-data && git show origin/bench-data:history.jsonl > history.jsonl
python3 bench/trend.py render --history history.jsonl --out trend
```

The PR gate compares a PR with its base only, so several merges that each add 2% all
pass it. After each trend update, `trend.py drift` compares the latest record with the
one ten records back, with the newest record at least 7 days older, and with the one at
least 28 days older. Ten records are one or two days at about 40 merges a week, so a row
creeping 0.5% a merge needs the time anchors to show (task 0520). When a count grew by more
than 3% (28 days: 5%; allocations: also by more than two), the job comments on the open
issue "Benchmark drift on master", or opens it, and lists the merges that moved the count
by 0.2% or more. A case that appeared after the anchor is compared with its first record.
A case reported once is not reported again on the next merges while it stays above the
threshold. Close the issue once the drift is fixed or accepted. Locally:
`python3 bench/trend.py drift --history history.jsonl --since-days 28 --threshold 0.05`.

## Profiling

The benchmark binary is a convenient profiling harness, since a filter isolates one
workload:

```bash
valgrind --tool=callgrind build-rel/bench/jinja2cpp_bench \
  --benchmark_filter='^Render/mitsuhiko_table$' --benchmark_min_time=30x
callgrind_annotate --inclusive=yes callgrind.out.<pid> | less
```

### gperftools

Sampling CPU profiles and heap profiles come from
[gperftools](https://github.com/gperftools/gperftools) (`apt install libgoogle-perftools-dev`,
which brings `google-pprof`). Build the driver against it in a build directory of its
own: tcmalloc replaces `operator new`, so this build has no allocation counts.

```bash
cmake -S . -B build-gperf -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS='-g -fno-omit-frame-pointer' \
  -DJINJA2CPP_BUILD_BENCHMARKS=ON -DJINJA2CPP_BENCH_WITH_GPERFTOOLS=ON
cmake --build build-gperf --target jinja2cpp_bench
B=build-gperf/bench/jinja2cpp_bench

# CPU: samples only the measured loop (100 Hz; CPUPROFILE_FREQUENCY=1000 for short runs)
$B --count=Render/mitsuhiko_table --count-iters=2000 --cpu-profile=cpu.prof
google-pprof --text $B cpu.prof | head -30

# Heap: every allocation in the measured loop, by call site
$B --count=Load/many_tags --count-iters=20 --heap-profile=heap
google-pprof --text --alloc_objects --lines $B heap.0001.heap | head -30
google-pprof --text --alloc_objects --cum --focus=realloc_insert $B heap.0001.heap
```

`--alloc_space` ranks by bytes instead of calls, `--web`/`--svg` draw the call graph.

### Threads

`--threads` adds `MT/Render/<case>` benchmarks that render one shared, loaded template
from 1, 2, 4, ... threads (up to the core count) and report renders per second
(`items_per_second`). Linear scaling doubles it with each step; a flat line means the
threads contend on something shared. Run them on an otherwise idle machine.

```bash
build-rel/bench/jinja2cpp_bench --threads --benchmark_filter='^MT/'
```

## LTO and PGO

What link-time and profile-guided optimisation give an embedder (docs/tasks/0122), measured
on master 698f881 in a 4-core cloud container: render time as the median of three `run.py`
runs (five repetitions each) against a plain Release build with GCC 13, and instructions
from `count.py`.

| Build | Render time, geomean | `mitsuhiko_table` | `chat_qwen` | `config_file` | Render instructions |
|---|---:|---:|---:|---:|---:|
| GCC 13, LTO | +14% | +16% | +12% | +11% | +8% to +24% |
| GCC 13, PGO trained on all cases | **-17%** | -10% | -23% | -12% | -4% to -15% |
| GCC 13, PGO trained on the synthetic cases only | **-17%** | -7% | -10% | -16% | +1% to -13% |
| GCC 13, LTO + PGO | **-19%** | -21% | -23% | -19% | -6% to -16% |
| Clang 18 | +2% | -2% | -8% | 0% | |
| Clang 18, ThinLTO | 0% | -1% | -10% | -5% | |

- **LTO alone does not pay**, so the library has no LTO option. With GCC it makes rendering
  14% slower: across the whole program the inliner runs out of its growth budget and leaves
  hot helpers out of line (`OutStream::WriteBuffer`, `RenderContext::FindValueCached`,
  `InternalValue::operator=` become calls in `Render/mitsuhiko_table`). Clang's ThinLTO
  changes nothing measurable. A static `libjinja2cpp.a` built with LTO also holds compiler
  IR, which only the same compiler's LTO linker can read: with Clang, the default `ld`
  fails on it ("file format not recognized") and the embedder must link with `lld`.
- **PGO pays: 17% faster rendering, and the gain holds on templates it was not trained
  on.** Trained on the synthetic cases only, the held-out realistic ones (`chat_*`,
  `config_file`, `html_autoescape`, `mitsuhiko_table_wide`) render 5-16% faster. Most of
  the gain is code layout and branch prediction: on the held-out chat templates the
  instruction count barely moves while the time drops. `Load` gets 12-15% fewer
  instructions as well.
- **LTO on top of PGO** adds two points: the profile tells the inliner where to spend.

To build Jinja2Cpp with PGO for your own templates, train it on renders that look like
yours (or on this suite), then rebuild with the profile. In the same build directory, since
GCC names the profile files after the object paths:

```bash
cmake -S . -B build-pgo -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_BENCHMARKS=ON \
  -DCMAKE_CXX_FLAGS="-fprofile-generate=$PWD/pgo -fprofile-update=atomic"
cmake --build build-pgo --target jinja2cpp_bench
build-pgo/bench/jinja2cpp_bench --benchmark_min_time=0.05s   # or run your own renders
cmake -S . -B build-pgo \
  -DCMAKE_CXX_FLAGS="-fprofile-use=$PWD/pgo -fprofile-partial-training -Wno-missing-profile"
cmake --build build-pgo
```

`-fprofile-partial-training` keeps code the training did not reach optimised for speed
rather than size. Clang's equivalent is `-fprofile-instr-generate` / `-fprofile-instr-use`
with `llvm-profdata merge`. With a profile, GCC 13 reports a false `-Warray-bounds` in the
vendored `robin_hood.h` (replaced in 0231); the strict-warnings build keeps that one a warning.

## Noise

Timings on shared machines (cloud containers, GitHub runners) vary by 5-15% between
runs; check the CV column before reading a small difference as a change, or compare
instruction counts instead.
