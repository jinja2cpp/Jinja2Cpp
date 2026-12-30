# Channel drafts

Nothing here is posted. Each needs Ruslan's approval. Replace `<announcement>` and `<repo>` with
links on the day. Numbers: the table in [README.md](README.md#numbers).

## r/cpp

**Title:** Jinja2Cpp 2.0: Jinja2 templates in C++17, checked against Python Jinja2

> Jinja2Cpp 2.0 is out, the first release in two and a half years.
>
> The goal is that a template renders in C++ what it renders in Python, including errors. On our
> comparison corpus it matches 2600 of 2623 cases, and every difference is documented.
>
> Rendering is about 1.5x faster than Tera and 7x faster than inja on the cases all of them render
> the same way. The cost: it is a compiled library, about 6 MiB in a small static binary, against
> under 0.6 MiB for header-only engines. MPL-2.0.
>
> The part I would like feedback on is the embedding API and the limits for untrusted templates.
>
> `<announcement>` `<repo>`

## Hacker News

**Write this yourself.** Hacker News does not allow generated or AI-edited text. Submit the
repository, with a title that starts with `Show HN:`, then add a first comment. Facts you may want
to cover, in your own words:

- What it is, and why you maintain it after its author.
- What "same as Python" means and how it is checked (differential corpus on every PR).
- One number for speed and one for the cost (footprint).
- How much of the work coding agents did, and what you reviewed and decided.
- What it does not do (the Python module's subset, registries not yet updated).

Do not ask anyone to vote or comment.

## r/LocalLLaMA (flair: Resources)

**Title:** C++ Jinja engine that renders Hugging Face chat templates byte-identically to transformers

> I maintain Jinja2Cpp. 2.0 renders all 106 distinct chat templates of the most-downloaded Hub
> models byte for byte as transformers does with our test conversations (245 models; the sweep of
> the C++ preset runs weekly).
>
> The C++ library also has an opt-in mode that escapes special tokens arriving in user text, so
> `<|im_start|>` in a message does not open a turn. In our probe of 72 templates with 15 special
> tokens appended to every message, none leaked. It is off by default.
>
> C++, or a C API for other languages. There is also a Python package (`pip install jinja2cpp`, a
> one-line `patch()` for transformers), without the escaping mode in `patch()`. It is a compiled
> library (about 6 MiB static), so not the choice if size is first.
>
> `<repo>`

## Hugging Face forum (Show and Tell)

**Title:** Jinja2Cpp 2.0: chat templates rendered as transformers renders them, in C++ and Python

The r/LocalLLaMA text, plus:

> The reference is the pinned transformers, compared byte for byte, including which inputs both
> reject. If a template of your model renders differently, please open an issue with the template and
> the conversation.

## r/Python

**Title:** jinja2cpp: a C++ engine behind Jinja2's API, with fallback to Jinja2

> **What it does:** `import jinja2cpp as jinja2`. Templates in the supported subset are rendered by
> a C++ engine; the rest go to Jinja2.
>
> **Who it is for:** programs that load or render many templates. It is new as a Python package, so
> compare the output on your templates before using it in production.
>
> **Compared with Jinja2:** about 3x faster to render and over 100x faster to load on our cases,
> one case slower. It passes 651 of 856 tests of Jinja2's suite (651 of 654 within the subset).
> CPython 3.12 or later.
>
> `<repo>`

## isocpp.org (Suggest an article)

> **Jinja2Cpp 2.0 released.** A C++17 implementation of the Jinja2 template language, checked
> against Python Jinja2, with limits for untrusted templates and a C API. `<announcement>`

## awesome-cpp

Replace the existing line, keeping its place in the list:

> `* [Jinja2Cpp](https://github.com/jinja2cpp/Jinja2Cpp) - Jinja2 templates, checked against Python Jinja2. [MPL2] [website](https://jinja2cpp.github.io/)`

## Runtime maintainers

One issue per project, from the table in [0620](../tasks/0620-llm-runtime-integration-kit.md).

> **Title:** Jinja2Cpp as an option for chat templates
>
> I maintain Jinja2Cpp. Version 2.0 renders the chat templates of the most-downloaded Hub models as
> transformers does (with our test conversations), and there is a small adapter for your API: `<link to docs/llm-runtimes.md>`.
> The cost is size, about 6 MiB static. If `<current engine>` already covers your templates, no
> action is needed. If you have templates that render wrongly today, I would like to see them.

Add one sentence about their case before sending. Do not paste the same text into all of them on
one day.
