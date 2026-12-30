# The `jinja2cpp` command-line tool

`jinja2cpp render` renders a template from the shell, as j2cli and jinja2-cli do, and
`jinja2cpp check` lints templates for editors and CI (docs/tasks/0619, issue #32). It is built
from `tools/cli/` with the public API and the nlohmann_json binding, and is not part of the
installed library package.

```sh
jinja2cpp render nginx.conf.j2 --data site.json --set port=8080 -o nginx.conf
jinja2cpp check templates/*.j2 --format json
```

## Building

`-DJINJA2CPP_BUILD_CLI=ON` (the default whenever the tests are built) adds the target
`jinja2cpp_cli`, which writes the program `jinja2cpp` next to the other build outputs
(`build/tools/cli/jinja2cpp`). `-DJINJA2CPP_CLI_STATIC=ON` links it fully static on Linux; with MSVC
pass `-DJINJA2CPP_MSVC_RUNTIME_TYPE=/MT`. The release workflow (`.github/workflows/release.yml`)
builds this way for Linux, macOS and Windows and attaches the binaries to the release, with the
checksums and build provenance of the source archive.

## `render`

```
jinja2cpp render TEMPLATE [--data FILE.json|-] [--data-format json|yaml] [--set KEY=VALUE]... [-o FILE]
                 [--strict] [--autoescape] [--untrusted] [--extension NAME]...
                 [--chat FILE.json [--add-generation-prompt]]
```

- `TEMPLATE` is a file, or `-` for standard input. `{% include %}`, `{% import %}` and
  `{% extends %}` load names from under the template's directory only (`ConfinedFileSystem`,
  docs/tasks/0266): `../` and links that leave it fail, as in a sandboxed host.
- `--data` gives the top-level params as a JSON object, in document order, as `json.loads`
  does for Python (an integer beyond 64 bits stays an integer; arithmetic on it needs a build
  with a big-integer backend, and one of more than about 309 digits is a "number overflow" error), or as a YAML mapping when the file is named `*.yaml` or `*.yml`. Standard input and other file
  names are JSON unless `--data-format yaml` (or `json`) says how to read them. `--set` gives string params and wins over `--data`.
- YAML is parsed by yaml-cpp and converted with the rules of PyYAML's `safe_load`, which is what
  j2cli and Ansible users have: plain scalars are YAML 1.1 (`yes`, `on` and `Off` are booleans,
  `0755` is octal, `0xFF`, `0b11`, `1_000` and `1:30` are numbers, `1e3` without a sign in the
  exponent is a string, `.inf` and `.nan` are floats), quoted scalars and `!!str` are strings,
  and anchors, aliases and `<<` merge keys work. A file is one document. Deliberate differences:
  a timestamp (`2001-12-14`) is a string, an integer wider than 4300 decimal digits is an error in every base, a base 60 integer (`1:30`) beyond 64 bits is a float, a mapping key that is not a string is its text (`1: a` is the key `"1"`, as
  `yq -o=json` writes it), and a tag other than `!!str` is an error. An alias is expanded where
  it is used, so a document is capped at 16 MiB, 1 000 000 nodes (aliases and merges counted at each
  use) and 100 levels of nesting, and must be valid UTF-8: a "billion laughs" document, or an anchor that contains
  itself, is rejected with the line and column.
- Limits of the YAML reader, which are deliberate (docs/tasks/0692): yaml-cpp's parser is more lenient than PyYAML's
  for `! 42` (a string), `k: =`, `[,]`, a redefined anchor, a tab after the colon, a trailing empty `---` document (yaml-cpp 0.9.0; 0.8.0 reports an error) and
  `!!map [1]` (read as a list); these documents are read where PyYAML would stop with an error, and none of them changes
  the value of a document that PyYAML accepts. Nesting past what yaml-cpp reads (about 250 levels) is reported as
  "nested deeper than 100 levels". A float past the range of a double is infinity, as in Python; `0b_` and `0x_` are
  errors, as in PyYAML. The tool built against a system yaml-cpp (the `external` dependency mode, Ubuntu 24.04 has 0.8.0
  and the pin is 0.9.0) runs the same tests in CI; its depth limit and texts are the ones the tests accept.
- `TEMPLATE` itself is opened through that loader too, so a symlink that leaves its directory is
  not followed (`check` does follow it). Paths are UTF-8: on Windows the
  tool takes the command line as UTF-16 and opens paths through UTF-16, so non-ASCII file names work.
- The output goes to standard output, or to `-o FILE` once the render has succeeded: a
  failed render leaves no file.
- `--strict` is Jinja2's `StrictUndefined`; `--autoescape` escapes HTML; `--extension` turns on
  `do`, `loopcontrols` or `i18n`.
- `--untrusted` renders as for a template someone else writes: `UntrustedSettings()` (limits on
  `range()`, sequences, output size, steps, memory and time, autoescape on) and read-only lists
  and dicts.
- `--chat FILE` renders a Hugging Face chat template (docs/tasks/0360): `ConfigureForChatTemplates`
  is applied, and FILE is a JSON array (the `messages`) or a JSON object (all the params, such
  as `messages`, `tools`, `bos_token`). `--add-generation-prompt` passes
  `add_generation_prompt=true`.

## `check`

```
jinja2cpp check TEMPLATE... [--format text|json] [--data FILE.json] [--var NAME]...
                [--chat] [--strict] [--extension NAME]...
```

Each template is parsed, and the report has, per file:

| kind | severity | meaning |
|---|---|---|
| `syntax` | error | the template does not parse, or names a filter or test that does not exist (except in a condition, below); `line` and `column` say where |
| `load` | error | a failure with no place in the text |
| `undeclared_variable` | warning (error with `--strict`) | a name the template reads from its params (`FindUndeclaredVariables`, as `jinja2.meta.find_undeclared_variables`); the keys of `--data`, each `--var` and, with `--chat`, `messages`, `tools`, `documents`, `add_generation_prompt`, `bos_token` and `eos_token` are declared |
| `unknown_filter_or_test` | warning (error with `--strict`) | a filter or test that does not exist, named where the template loads anyway (a condition, below) |
| `missing_template` | warning | an `include`, `import`, `extends` or `from` with a literal name that is not a file next to the template |

The text format is `FILE:LINE:COL: error: message`. `--format json` prints one document,
`{"ok": bool, "files": [{"file", "ok", "findings": [{"severity", "kind", "message", "name"?,
"line"?, "column"?, "code"?}]}]}`; `code` is the `jinja2::ErrorCode` number.

An unknown filter or test is an error at load, except in the condition of an `if`, an `elif` or an
`a if cond else b` expression: Jinja2 3.1.6 and Jinja2C++ both load such a template and fail only
when the condition is evaluated, so a branch that does not run hides the error. `check` therefore
scans the template's text for the names after `|` and `is [not]` (it skips comments, `raw` blocks
and string literals, and assumes the default delimiters), tries each name in a template of its own
and reports one `unknown_filter_or_test` warning (an error with `--strict`) at each use of an
unknown name, with its line and column (docs/tasks/0683).

## Exit status

`0` success; `1` a template failed to load or render, or `check` found an error; `2` a bad command
line, or a file that cannot be read or written.
