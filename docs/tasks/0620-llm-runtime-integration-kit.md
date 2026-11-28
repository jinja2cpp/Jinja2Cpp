---
status: open
priority: medium
area: docs
depends: [0613, 0614, 0615]
touches: [examples/llm/, docs/llm-runtimes.md]
---
# An integration kit for LLM runtimes

**Problem.** LLM runtimes (llama.cpp and its forks, ollama, MNN, mlc-llm, onnxruntime-genai,
ExecuTorch, TensorRT-LLM) are the largest new group of Jinja users in C++. Each of them
wrote or vendored a small engine (minja, llama.cpp's `common/jinja`, `jinja.cpp`). We have
what they lack: transformers-identical output (0360), prompt escaping (0358), limits, a
sandbox and fuzzing. They have no reason to look at us, because nothing shows how to drop
us in.

**Proposal.**
- `docs/llm-runtimes.md`: the pitch, backed by numbers from 0613 (speed and robustness),
  0614 (the Hub sweep) and 0615 (footprint and license). It covers how to map the runtime's
  message and tool structures to `ChatTemplateOptions`, the generation spans (0377), and
  protection against special-token injection.
- `examples/llm/`: a minimal adapter per runtime family: one that takes llama.cpp's
  `common_chat_templates` inputs, one for an ONNX Runtime GenAI-style config, and a plain
  `tokenizer_config.json` loader. Each one builds in CI.
- Outreach after 2.0: an issue or discussion in each runtime's repository that links the
  report. Ruslan approves each external post first.

**Done when.** The doc and the examples are on master, the examples build in CI, and the
outreach list with its owner is recorded here.
