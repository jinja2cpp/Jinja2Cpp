# Contributing to Jinja2Cpp

Thank you for helping. Jinja2Cpp implements Python Jinja2 in C++: the goal is to render what
Jinja2 renders, fast, behind an API that is easy to embed. This page is the short version;
[AGENTS.md](AGENTS.md) has the full build, test, style and pull-request rules, which people and
coding agents share.

The project's name is written Jinja2Cpp, as in the repository and the CMake package. Older code
comments, tasks and changelog entries still say Jinja2C++.

## Reporting a bug

- **A template renders differently from Python Jinja2.** Use the *Parity difference* issue form:
  give the template, the data, what Jinja2Cpp prints and what Python prints, with the Jinja2
  version. A one-liner reproduces it:
  `python3 -c "import jinja2; print(jinja2.Template('{{ x }}').render(x=1))"`.
  Differences we keep on purpose are listed in [docs/parity.md](docs/parity.md).
- **A crash, hang or memory error**, or anything else: the *Bug report* form. A crash reachable
  from template text is a security issue: report it as [SECURITY.md](SECURITY.md) says rather
  than in a public issue.
- **Upgrading from 1.x**: read [MIGRATION.md](MIGRATION.md) first; a step it does not cover is a
  bug report too.

## Building and testing

CMake 3.23 or newer, Ninja and a C++17 compiler:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The first configure downloads the pinned dependencies. AGENTS.md lists the other configurations
CI builds (sanitizers, shared library, C++20/23/26, the external dependency modes).

## Making a change

1. Find or file the task in [docs/tasks/](docs/tasks/) (the backlog; [README](docs/tasks/README.md)
   explains the format). A behaviour change needs a regression case, preferably a parity case in
   `test/parity/` that Python Jinja2 confirms.
2. Format with `git clang-format origin/master` (clang-format 18; `.clang-format`).
3. Run `scripts/preflight.sh` (add `--perf` when `src/` changed): it runs the formatting,
   clang-tidy, header and task checks CI runs.
4. Open the pull request as a draft. The draft runs a smoke tier of CI; mark it ready once that
   is green, and the full matrix runs. The description says what was wrong, what changed, how it
   was validated and what is left.

Jinja2Cpp is licensed under the [Mozilla Public License 2.0](LICENSE); contributions are
accepted under the same license.
