---
status: done
priority: high
area: perf
depends: [0624]
touches: [bench/engines_bench.cpp, bench/engine_runner.h, bench/engines/, bench/CMakeLists.txt, bench/README.md, bench/robustness/]
shares: [docs/tasks/0246-public-comparison-report.md, docs/tasks/0247-rival-benchmark-coverage.md]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1140
---
# Compare with today's rivals, including llama.cpp's own engine, and add a robustness column

**Problem.** 0120, 0246 and 0247 describe minja as "the Jinja subset llama.cpp used". llama.cpp
has since removed minja and ships its own engine, `common/jinja` (PR ggml-org/llama.cpp#18462,
release b7756: "implement new jinja template engine", "rm minja"). Inspired by
huggingface.js's jinja, that engine marks text that came from user input (`is_input`) as a
defence against special-token injection. MNN's `jinja.cpp` (single-header C++11, for LLM chat
templates) is another rival we don't measure. The G13 report would therefore compare us with
an engine that its best-known user has dropped.

The report also has speed and feature columns but no robustness column. Robustness is where
we differ most: minja's README says "use of Minja is at your own risk" and "we only have
limited fuzzing tests in place", while we fuzz nine targets nightly and cap memory and
recursion.

**Proposal.**
1. Add drivers to `bench/engines_bench.cpp` for llama.cpp's `common/jinja`, pinned to a
   release tag and built from its sources only, and for `jinja.cpp`. Keep minja, labelled
   legacy. Add both new engines to 0247's inventory along with their own test suites
   (`tests/test-jinja.cpp`, `tests/test-chat-template.cpp`).
2. Robustness column: `bench/robustness/` replays `fuzz/regressions/`, the parity corpus
   and `test/chat_templates/` through every engine built with ASan, under the same memory
   and time caps as 0624. For each engine it counts crashes, hangs, memory blow-ups,
   rejections and accepted templates, and it publishes those counts per engine with no
   reproducer inputs.
3. Injection safety: compare our prompt autoescape (0358, 0392-0394) with llama.cpp's input
   marking on the same chat cases. Record whether a server built on llama.cpp's model of
   input could switch to ours, and what it would need (an API or a recipe).
4. Ruslan's word (2026-11-28) adds these engines to G13's list. Apply 0247's exit
   criterion to llama.cpp's engine on the chat-template cases.

**Done when.** `bench/run.py --engines` runs both new engines. The robustness counts for
every engine come from one command, 0246's report has the column, and the comparison of
injection protection is written up in `bench/README.md`.

**Result (batch 28 R).** `engines_bench` drives four engines from `bench/engines/` (one translation unit each, so llama.cpp's and
jinja.cpp's `jinja::` namespaces never meet): inja, minja (legacy), llama.cpp's `common/jinja` at release b7756 (its six
sources only) and wangzhaode/jinja.cpp; `bench/run.py --engines` picks them up as the columns `llama` and `jinjacpp`.
llama.cpp's engine is slower than Jinja2C++ on every row it renders (2.9x to 160x), so 0247's exit criterion holds
against it on the chat templates. `bench/robustness/run.py` replays the fuzz regressions, the parity corpus and the chat
templates (4746 inputs) through every engine under ASan, a 1 GiB cap and 10 s per input: Jinja2C++ 0 crashes, hangs or
memory blow-ups; the rivals 4 to 53 crashes each (`--expect-clean jinja2cpp` is the gate). `injection_probe` compares
prompt autoescape with llama.cpp's input marking on the chat cases: 0 leaks against 14 leaky renders in which the mark was
lost through `tojson`. All of it, with the recipe for a server that moves from marks to neutralizing, is in
`bench/README.md` ("Other C++ engines", "Robustness column", "Injection safety"). 0246 owns the report generator, so the
column goes into its report (its task file now says so); 0678 records the one thing a llama.cpp server would miss
(provenance spans). Rust engines are not in the robustness table (memory-safe; a panic is not comparable).
