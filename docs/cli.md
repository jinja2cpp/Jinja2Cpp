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
jinja2cpp render TEMPLATE [--data FILE.json|-] [--set KEY=VALUE]... [-o FILE]
                 [--strict] [--autoescape] [--untrusted] [--extension NAME]...
                 [--chat FILE.json [--add-generation-prompt]]
```

- `TEMPLATE` is a file, or `-` for standard input. `{% include %}`, `{% import %}` and
  `{% extends %}` load names from under the template's directory only (`ConfinedFileSystem`,
  docs/tasks/0266): `../` and links that leave it fail, as in a sandboxed host.
- `--data` gives the top-level params as a JSON object, in document order, as `json.loads`
  does for Python. YAML is not read: no YAML parser is bundled (docs/tasks/0678), so convert
  it (`yq -o=json`). `--set` gives string params and wins over `--data`.
- The output goes to standard output, or to `-o FILE` once the render has succeeded: a
  failed render leaves no file.
- `--strict` is Jinja2's `StrictUndefined`; `--autoescape` escapes HTML; `--extension` turns on
  `do`, `loopcontrols` or `i18n`.
- `--untrusted` renders as for a template someone else writes: `UntrustedSettings()` (limits on
  `range()`, sequences, output size, steps and memory, autoescape on) and read-only lists and
  dicts.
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
| `missing_template` | warning | an `include`, `import`, `extends` or `from` with a literal name that is not a file next to the template |

The text format is `FILE:LINE:COL: error: message`. `--format json` prints one document,
`{"ok": bool, "files": [{"file", "ok", "findings": [{"severity", "kind", "message", "name"?,
"line"?, "column"?, "code"?}]}]}`; `code` is the `jinja2::ErrorCode` number.

Known gap: Jinja2 rejects an unknown filter or test everywhere when it compiles. Jinja2C++ does
so at load time except in the condition of an `if` or `elif` and of a `a if cond else b`
expression, where the error comes only when the condition is evaluated (docs/tasks/0679), so
`check` does not see it there.

## Exit status

`0` success; `1` a template failed to load or render, or `check` found an error; `2` a bad command
line, or a file that cannot be read or written.
