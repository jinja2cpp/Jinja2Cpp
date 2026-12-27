---
status: in-progress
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

**Status (2026-12-26, batch 31 L).** `docs/llm-runtimes.md` and `examples/llm/` are written: a shared core
(`chat_runtime.h`), the llama.cpp, ONNX Runtime GenAI and `tokenizer_config.json` adapters, a command-line
renderer, and `llm_adapters_check.cpp`, which `ctest -R llm` runs with the tests (injection, spans, tools,
limits, errors). The task stays in-progress until the outreach below happens after the 2.0 tag.

**Outreach list (after 2.0; Ruslan approves each external post first; owner: the coordinator thread that
runs the post-2.0 launch, task 0623).** One issue or discussion per runtime, linking
`docs/llm-runtimes.md` and the comparison report; lead with the Hub sweep (0614) and the injection and
robustness columns (0613), state the footprint cost (0615, 0699) in the first message.

| Runtime | Where | Angle |
|---|---|---|
| llama.cpp | ggml-org/llama.cpp, Discussions | `common/jinja` renders 1105 of 2621 corpus cases as Python does and crashes on 54 of the 4785 robustness inputs; prompt autoescape instead of input marks |
| ollama | ollama/ollama, issues | Go: via the C API (0618) and the Go sample |
| MNN | alibaba/MNN, issues | jinja.cpp: 393 of 2621 cases, 106 memory blow-ups |
| mlc-llm | mlc-ai/mlc-llm, issues | WASM and Android builds (0244, 0700) |
| ONNX Runtime GenAI | microsoft/onnxruntime-genai, issues | `ApplyChatTemplate` adapter in the kit |
| ExecuTorch | pytorch/executorch, issues | footprint is the question (0699) |
| TensorRT-LLM | NVIDIA/TensorRT-LLM, discussions | server-side prompt injection safety |
