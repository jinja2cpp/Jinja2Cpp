---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1044
priority: high
area: parity
depends: [0360]
touches: [test/chat_templates/hub/, .github/workflows/hub-sweep.yml, scripts/hub_sweep.py]
---
# Sweep the chat templates of the most-used Hugging Face models

**Problem.** 0360's collection holds 72 templates taken from llama.cpp's `models/templates/`,
because the cloud runners can't reach the Hub. All 722 renders per mode match transformers.
Most engine users now render chat templates, and what they ask is "does it render my model's
template as transformers does?" 72 hand-picked templates can't answer that for the thousands
of models on the Hub. Divergences found after the G1 freeze wait for 2.x
(`docs/release-2.0.md` section 5), so the sweep has to run before the freeze.

**Proposal.**
- `scripts/hub_sweep.py`: list the top N (start at 500) most-downloaded ungated text-generation
  models through the Hub API, fetch each one's `tokenizer_config.json` and
  `chat_template.jinja`, and deduplicate templates by hash. Render each unique template with
  0360's conversations through transformers (pinned) and through the Python module or a C++
  driver with the chat preset. The cached templates carry license and origin.
- `hub-sweep.yml`: weekly and on dispatch, on GitHub-hosted runners, which can reach the Hub.
  It uploads the report with byte-identical, divergent, rejected and crashed counts and a
  minimal diff for each divergence. Each new divergence becomes a corpus case under
  `test/chat_templates/` or a task.
- 0246 and 0613 use the headline number ("N of M unique Hub templates byte-identical") and
  run the same set through the rival engines.

**Done when.** The workflow runs green on dispatch and publishes the counts for the top 500.
Every divergence it finds is either a `test/chat_templates/divergences.txt` line naming a
task, or a deliberate entry.

**Progress (2026-11-29).** `scripts/hub_sweep.py`, `.github/workflows/hub-sweep.yml` and
`test/chat_templates/hub/` (README, pinned `huggingface_hub`). The C++ side is the Python module's
`chat_template_environment()` (`ConfigureForChatTemplates`, no fallback), each template in a child
process; the oracle is `test/chat_templates/generate.py`. Offline on the corpus: 70 of 70 unique
templates, 840 of 840 renders identical. The assistant mask is not compared (the module computes it
in transformers' template; the corpus suite checks it).

**First Hub run (2026-11-29, PR #1044, top 500).** 500 models read, 294 with a chat template (the
rest are base models), 118 unique templates: **118 of 118 byte-identical**, 1416 of 1416 renders;
0 divergent, 0 rejected, 0 crashed. A probe template with a known deliberate divergence (0101,
re-iterated `map`) is reported as divergent and fails `--fail-on-new`, so the zero is real. The
workflow can be dispatched only once it is on master; the PR run is the first evidence.
