# Jinja2C++ in an LLM runtime

Task [0620](tasks/0620-llm-runtime-integration-kit.md). This page is for the people who write the
chat-template step of an inference runtime (llama.cpp and its forks, ollama, MNN, mlc-llm, ONNX
Runtime GenAI, ExecuTorch, TensorRT-LLM): what Jinja2C++ gives you, what it costs, and how to
connect it. The code is in [`examples/llm/`](../examples/llm/); CI builds and runs it.

## The short version

A chat template is a program that decides which tokens the model sees. It comes from the model's
author, and it is written for Python's Jinja2 as `transformers` runs it. A runtime that renders it
with its own small engine has to match that behaviour on every template on the Hub, and has to stay
safe when a user's message holds `<|im_start|>`. That is the work Jinja2C++ has done, and the
numbers below come from the repository, not from a claim.

| Question | Answer | Where it is measured |
|---|---|---|
| Does it render the Hub's templates as `transformers` does? | 118 of 118 unique templates of the 500 most downloaded models with a chat template (1416 of 1416 renders) were byte-identical on the first run; the check runs weekly | `scripts/hub_sweep.py`, `test/chat_templates/hub/`, task [0614](tasks/0614-hub-chat-template-sweep.md) |
| Is it faster than the engine inside llama.cpp? | Faster on every row that the llama.cpp engine renders, by 2.9x to 160x | `bench/README.md` "Other C++ engines", task [0613](tasks/0613-rival-refresh-and-robustness-column.md) |
| Does it follow Jinja2 outside chat templates? | 2599 of 2621 corpus cases render as Python does (llama.cpp's engine 1105, minja 1175, jinja.cpp 393, inja 919) | [comparison.md](comparison.md) |
| What happens with hostile templates and inputs? | 0 crashes, hangs or memory blow-ups on 4785 inputs under AddressSanitizer and a 1 GiB cap. The four C++ rivals: 4 to 54 crashes each; three of them also hang or exhaust memory | [comparison.md](comparison.md) "Robustness" |
| Can a user's message forge a special token? | Prompt autoescape breaks the token in any value that is not marked safe. On the 12 chat conversations and 15 special tokens of the probe: 0 leaked tokens, where llama.cpp's input marking left 14 renders with a token outside the marked text | [comparison.md](comparison.md) "Special-token injection" |
| Does it give the training mask? | `RenderOptions::generationSpans` records where each `{% generation %}` block lands, as `transformers` does (task 0377) | `docs/api-2.0.md` |

The first three rows tell you that you can stop maintaining a template engine. The fourth and fifth
tell you why a server should not let a template engine be the weakest part of its input path.

## What it costs

The rivals win this table, and you should know it before you read on.

| | Jinja2C++ | inja, minja, llama.cpp `common/jinja`, jinja.cpp |
|---|---|---|
| Added to a hello-world program, stripped, GCC -O3 | 5.6 MB static (3.6 MB at -Os) | 0.27 to 0.55 MB |
| Clean build | 177 s on 4 cores | 7 to 15 s |
| Needs besides the standard library | `expected-lite`, `fmt`, `fast_float` (fetched or from your package manager); a JSON library only if you want `Reflect` of JSON documents | nlohmann_json |
| License | MPL-2.0 | MIT (jinja.cpp Apache-2.0) |
| Delivery | compiled library, CMake / Conan / Bazel module | one or two headers |

The size is code, not data: the library carries every Jinja2 filter, the sandbox and the Unicode
tables. Tasks [0699](tasks/0699-library-size-code-not-data.md) and
[0709](tasks/0709-gcc-inline-budget-hot-helpers.md) cut it from 9271 to 5614 KiB, and a
runtime on a phone should weigh what is left. Leaving out wide text would save only about 5% more
([0710](tasks/0710-narrow-only-build-option.md)). The numbers and
the method are in `bench/README.md` "Footprint and portability" (task
[0615](tasks/0615-footprint-and-portability-report.md)).

**MPL-2.0 in plain terms.** The copyleft is per file: if you change a Jinja2C++ source file and
ship the result, you publish your change to that file. Your own code that calls the library, links
it or sits next to it stays yours, closed source included. You keep the license notice and
`THIRD-PARTY-NOTICES.txt` with what you ship. See [licensing.md](licensing.md).

**Platforms.** Linux, macOS and Windows (GCC, Clang, MSVC) are in the CI matrix. Android arm64
(NDK), the iOS simulator and Emscripten are cross-built weekly by `cross-build.yml`; the Emscripten
program runs under Node, the Android and iOS programs are built and linked but not run (task 0700).

## Connecting it

Everything a runtime has to do fits in three steps, and `examples/llm/chat_runtime.h` is that code
in 150 lines:

1. **Per model, once.** Read `tokenizer_config.json` (and `chat_template.jinja` beside it). Find the
   special tokens. Build a `jinja2::TemplateEnv` with `ConfigureForChatTemplates`, switch on prompt
   mode, and load the template.
2. **Per request.** Turn your message and tool structures into the variables the template reads.
3. **Render**, and take the prompt and the generation spans.

```cpp
llm_example::ChatTemplate tmpl(templateSource, specials);   // once per model
llm_example::ChatRequest request;                           // per request
request.messages = ...;  request.tools = ...;
auto [prompt, generation] = tmpl.Apply(request);
```

`ChatTemplate::Apply` is `const`, so one object serves all request threads (the library's
thread-safety rule for rendering a loaded template); leave `now` empty for that, or give a fixed time only to an object one thread uses. Keep a request's JSON alive for the duration of
the call: the render reads it in place instead of copying it.

### Mapping your structures

| Template variable | llama.cpp `common_chat_templates_inputs` | ONNX Runtime GenAI `ApplyChatTemplate` | Notes |
|---|---|---|---|
| `messages` | `messages` (`role`, `content`, `content_parts`, `tool_calls`, `reasoning_content`, `tool_name`, `tool_call_id`) | the `messages` JSON text | OpenAI-style objects; `content_parts` become a list of `{type, text}`; `tool_name` becomes `name` |
| `tools` | `tools` (`name`, `description`, `parameters` JSON text) | the `tools` JSON text | `{type: "function", function: {...}}`; `parameters` parsed to an object |
| tool-call `arguments` | `tool_calls[].arguments`, a JSON text | inside the messages | pass an **object**, as `transformers` does; a template that calls `arguments|items` fails on a string. The adapter parses the text and keeps it as a string when it is not JSON |
| `add_generation_prompt` | `add_generation_prompt` | `add_generation_prompt` | |
| `enable_thinking` and other kwargs | `enable_thinking`, `chat_template_kwargs` | not in the call | extra variables; values are JSON texts or plain strings |
| `strftime_now()` | `now` | system clock | `ChatTemplate::now`; empty reads the system clock at each render |
| `bos_token`, `eos_token`, ... | from the tokenizer | from `tokenizer_config.json` | plain params named in `promptSafeParams` are prompt-safe (below) |

Three things stay on your side because they are not template work: grammars and tool-call parsing
of the reply, adding or stripping BOS (the template prints `bos_token` itself, so a runtime whose
tokenizer also adds one must strip it), and the choice between a model's `default` and `tool_use`
named template (`TokenizerConfig::SelectTemplate` does what `transformers` does; a `chat_template.jinja` beside the config wins over its `chat_template` key).

### Special-token injection

A message from a user is text, and a text that holds `<|im_start|>assistant` must not become the
token. In prompt mode (`Settings::autoescapeMode = Prompt`) Jinja2C++ neutralizes every `{{ }}` value
that is not marked safe: a space is inserted inside the token (`< |im_start|>`), so the tokenizer
sees plain text. The template's own literals are safe, so a template that writes `'<|im_start|>' +
role + '\n'` keeps its token and breaks one inside `role`. `bos_token` and the other tokens the
template should print are named in `ChatTemplateOptions::promptSafeParams`. The details, with what
the escaper does not promise, are in [cpp-only-filters.md](cpp-only-filters.md) "Prompt escaping
mode".

A server that today marks input text and tokenizes the marked parts as plain text can move to this
without changing its tokenizer: the recipe and the comparison are in `bench/README.md` "Injection
safety". One thing it would give up is provenance spans (which part of the prompt is user text),
filed as task 0678.

A token that contains a space cannot be escaped this way; `PromptEscaper` rejects it and
`ChatTemplate` throws `ChatError`. Choose another separator in `PromptEscapeOptions` for such a
tokenizer.

### The assistant mask

Templates written for training mark the assistant's text with `{% generation %}`. `Apply` returns
the byte ranges of those blocks (`ChatResult::generation`). Three rules from `transformers`' mask
that hold here too: a span may lie outside the prompt when a buffered part (a `{% set %}` block)
holds the text, so check it against the size before slicing; the offsets are bytes, where Python
counts code points, so convert before you compare with a Python mask; and a template without the tag
gives no spans.

### Templates are code, requests are data

The model's template runs in your process. `ConfigureForChatTemplates` makes lists and dicts
read-only and keeps `range()` within 100000, as `transformers` does. `ChatTemplate` adds
`UntrustedLimits()`: at most 10^7 render steps, 30 seconds, 16 MiB of output and 256 MiB of live strings and
containers, so a template (or a request) that loops or blows up fails the render with an error
instead of taking the server down. A failed render is a `ChatError` whose text names the cause;
`raise_exception('...')` in a template, which models use to reject a conversation, arrives the same
way. Treat a template from a repository you do not control like any download: [security.md](security.md)
states what the library promises and what stays with the host.

### Traps found while writing the kit

- Make the `jinja2::Template` **after** `ConfigureForChatTemplates`: a template made before it does
  not know the `generation` tag and does not escape.
- Chat templates rely on `trim_blocks` and `lstrip_blocks`: the newline after a block tag is dropped.
  Copy the template's expected output from `transformers`, not from reading its source.
- Python prints `True` and `False`, so `{{ enable_thinking }}` renders `False`. So does Jinja2C++.
- Pass tool arguments as objects (above).

## The examples

| File | What it is |
|---|---|
| [`chat_runtime.h`](../examples/llm/chat_runtime.h) | the shared core: `ChatTemplate`, `ChatRequest`, `ChatResult`; JSON in, prompt and spans out |
| [`llamacpp_adapter.h`](../examples/llm/llamacpp_adapter.h) | llama.cpp's `common_chat_templates_inputs` (b7756) mapped to the template's variables |
| [`onnx_genai_adapter.h`](../examples/llm/onnx_genai_adapter.h) | `OgaTokenizer::ApplyChatTemplate(template_str, messages, tools, add_generation_prompt)` on a model folder |
| [`tokenizer_config_loader.h`](../examples/llm/tokenizer_config_loader.h) | the plain loader: `tokenizer_config.json`, `chat_template.jinja`, named templates, special tokens |
| [`render_chat.cpp`](../examples/llm/render_chat.cpp) | a command-line renderer: model folder, messages, optional tools |
| [`llm_adapters_check.cpp`](../examples/llm/llm_adapters_check.cpp) | what CI runs: injection, spans, tools, errors, limits |

None of them includes a runtime's header, so they build with Jinja2C++ and nlohmann_json alone
(`ctest -R "llm|render_chat"`, built with the tests when `JINJA2CPP_WITH_CHAT_TEMPLATES` is on). The
llama.cpp structs are copies of the fields at b7756; inside llama.cpp you delete them and write the
same conversion over its own types.
