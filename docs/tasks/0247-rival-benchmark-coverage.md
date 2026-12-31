---
status: in-progress
priority: high
area: perf
touches: [bench/cases/, bench/rust/, bench/engines_bench.cpp]
shares: [bench/README.md]
---
# Cover the rival engines' own benchmark cases, then close the gaps

**Problem.** `bench/cases/` (20 cases) was written by this project. Rivals ship their own
suites: MiniJinja's `benches/` and `benchmarks/`, Tera's `benches/`, inja's and minja's
benchmarks and their chat-template tests, and Jinja2's historical `examples/bench.py`
(our `mitsuhiko_table`). A reader of the comparison report (0246) will look for the cases
those projects publish. We do not know if we cover them, and perf work after 0154/0158 has
no defined end (0164, 0117 P4).

**Proposal.**
1. Inventory each rival's benchmark suite at its current release. Add every case that
   Jinja2 can render to `bench/cases/` with its data (licenses permitting; record origin),
   plus Python and engine drivers. Note cases that only one engine can express.
2. Add verbatim, licensed LLM chat templates from model repositories next to the style-based
   chat cases, with the host globals they expect (0227 asks for this distinction).
3. **Perf round before 2.0, with an exit criterion:** for every case, Jinja2C++ Render is at
   least on par with the fastest rival within noise, and Load within 1.1x; or the task
   records why not (a design limit, or a rival trading correctness). Gaps become phases
   here or in 0164/0117. Perf beyond this criterion is not a 2.0 condition
   (docs/release-2.0.md section 5).

**Done when.** The inventory is in `bench/README.md` with origins, the cases run in
`bench/run.py`, and the exit criterion holds or each exception is recorded.

**Progress (batch 27 E, steps 1 and 2).** The inventory is in `bench/README.md` ("Rival benchmark suites"), with each
case's origin and what was not added and why. Ten rival cases (`minijinja_*`, `tera_*`, `inja_medium_template`) and four
more verbatim Hugging Face templates (`hf_qwen25`, `hf_hermes2pro`, `hf_smollm3`, `hf_mistral_nemo`) were added; every one
renders the same text as Python Jinja2 in Jinja2C++. Step 3 is open: the new rows put two gaps on record, filed as 0673
(`dict.items()` loop, 0.45x Python) and 0674 (`extends` + macros 0.89x Tera). Perf work is not part of this task's PR.
Batch 28 P: `tera_realistic` 1.04x Tera (0674 done); `minijinja_map_items` 0.45x to 0.90x Python (0673, done since); `tera_teams` 0.94x-0.99x Tera
is recorded in 0674 as within the spread of runs.

**Inventory of the engines 0613 added.** llama.cpp's `common/jinja` (b7756) and jinja.cpp have no benchmark suite: llama.cpp's
`tests/test-jinja.cpp` and `tests/test-chat-template.cpp` are correctness tests (the templates of the latter are the
source of `test/chat_templates/templates/`), and jinja.cpp's `tests/test_main.cpp` times its 31 chat-template cases
without comparing. The `hf_*` cases cover them (bench/README.md, "Rival benchmark suites"). The exit criterion holds
against llama.cpp's engine on every chat-template case (0613).
