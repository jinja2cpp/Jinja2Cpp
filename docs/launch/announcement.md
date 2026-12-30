# Draft: announcement (site and GitHub release)

Draft, not published. Numbers: the table in [README.md](README.md#numbers).

---

# Jinja2Cpp 2.0

Jinja2Cpp renders Jinja2 templates in C++, and now in Python. 2.0 is the first release since 1.3.2
in June 2024.

```bash
pip install jinja2cpp        # CPython 3.12 or later
```

```cmake
FetchContent_Declare(jinja2cpp GIT_REPOSITORY https://github.com/jinja2cpp/Jinja2Cpp.git GIT_TAG <2.0 tag>)
FetchContent_MakeAvailable(jinja2cpp)
target_link_libraries(my_app PRIVATE jinja2cpp::jinja2cpp)
```

## What changed since 1.3.2

- **It behaves like Python Jinja2.** Jinja2 3.1 is the reference, for output and for errors. On a
  corpus of 2623 templates that several engines can be compared on, Jinja2Cpp matches 2600. Every
  difference is [listed](../parity.md).
- **Templates from users.** Limits on steps, time, output and memory, a file loader that stays in
  its root, and an optional sandbox. The [trust model](../security.md) says what is promised and
  what is not.
- **LLM chat templates.** The 106 distinct chat templates of the most-downloaded Hugging Face models
  render byte for byte as `transformers` renders them with our test conversations. An opt-in prompt
  autoescape mode keeps special tokens in user text from becoming real ones; it is off by default,
  because `transformers` does not escape them.
- **Embedding.** C++17, no Boost in the core, one error contract, a C API for other languages, a
  command-line tool, and integers of any size if you opt in.

## Speed

Measured on one machine with our benchmark cases; [the full tables](../comparison.md) include the
cases where another engine wins.

- Against Python Jinja2, rendering is 8 times faster on the geometric mean and loading more than
  300 times faster.
- On the cases both engines render as Jinja2 does, rendering is 1.5 times faster than Tera, 2.7
  times than MiniJinja and 7 times than inja.

## What it costs

Jinja2Cpp is a compiled library, not a header. A small static program grows by about 6 MiB, where
header-only engines add under 0.6 MiB, and a clean build takes under three minutes on our runner.
If you need a small subset of Jinja and every kilobyte counts, one of those engines fits better.

## From Python

`import jinja2cpp as jinja2` covers a documented subset of Jinja2's API, and sends the rest to
Jinja2 itself when it is installed. It passes 651 of the 856 tests of Jinja2's own suite (76%), and
651 of the 654 that fall within the subset. Rendering is about 3 times faster than Jinja2 across
our cases, though one case (a loop over `map` with `dict.items()`) is slower. For `transformers`
chat templates:

```python
import jinja2cpp.integrations.transformers
jinja2cpp.integrations.transformers.patch()
```

Details: [python.md](../python.md).

## Upgrading from 1.x

2.0 changes source code and some output. [MIGRATION.md](../../MIGRATION.md) lists every change, and
`scripts/jinja2cpp_migrate.py` renames the old API names.

## Thanks

Jinja2Cpp was created by flexferrum, who is no longer with us. This release builds on their work.
