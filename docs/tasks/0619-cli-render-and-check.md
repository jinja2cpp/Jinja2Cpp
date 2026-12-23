---
status: open
priority: medium
area: build
issues: [https://github.com/jinja2cpp/Jinja2Cpp/issues/32]
touches: [tools/cli/, test/cli/]
shares: [CMakeLists.txt]
---
# A command-line tool: `jinja2cpp render` and `jinja2cpp check`

**Problem.** Issue #32 (2018) asks for a CLI. DevOps and config generation (the j2cli and
jinja2-cli users) want Jinja without writing code. Template authors also have no linter:
undeclared variables and unknown filters show up only at render time, although 0236's
metadata can already find them.

**Proposal.**
- `jinja2cpp render TEMPLATE [--data FILE.json|.yaml|-] [--set k=v] [-o OUT] [--strict]`
  `[--untrusted]`: render with a file-system loader rooted at the template's directory
  (`ConfinedFileSystem`, 0266), with optional chat-template mode (`--chat messages.json`).
- `jinja2cpp check TEMPLATE...`: parse each template and report syntax errors with their
  locations, undeclared variables (0236), and unknown filters and tests. It prints a
  machine-readable `--format json` for editors and CI. A language server can follow later.
- Static release binaries for Linux, macOS and Windows, built by the release workflow.
- Its tests run the CLI on a few parity cases and compare the output with Python Jinja2.

**Done when.** Both subcommands work with the options above, the release workflow uploads
the binaries, and the README shows a one-line example.

The release workflow is `.github/workflows/release.yml` (0621): add the binaries to its `dist/`
so that they are attested and attached with the source archive.
