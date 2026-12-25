# Jinja2C++ roadmap

Jinja2C++ is being prepared for **2.0**, its first release since 1.3.2 (June 2024). This page
says what 2.0 brings, what still has to happen before it is tagged, and what comes after. It
gives no dates: 2.0 ships when its gates pass, and there will be no beta.

The details live in [release-2.0.md](release-2.0.md) (gates and release procedure) and in
[tasks/](tasks/) (one file per piece of work).

## What 2.0 brings compared with 1.3.2

- **Parity with Python Jinja2.** Python Jinja2 3.1 is the reference. A corpus of over 4,000
  templates is rendered by both engines on every pull request, and about 99% of them match.
  [parity.md](parity.md) lists every remaining difference.
- **Untrusted input.** Limits on time-consuming and memory-consuming operations, settings for
  templates written by users, a file loader confined to its root, and an optional sandbox
  policy. [security.md](security.md) states what is and is not promised.
- **Speed.** Faster than Python Jinja2 on the benchmark cases of [bench/](../bench/README.md),
  with a performance check on pull requests. A published comparison with other engines is one of
  the open items below.
- **LLM chat templates.** Hugging Face chat templates render as `transformers` renders them, with
  helpers against special-token injection.
- **Python module.** A drop-in replacement for Jinja2 for a documented subset, with fallback to
  Jinja2 for the rest ([python.md](python.md)). Wheels are not published yet.
- **Embedding.** C++17 as the floor (C++20 and C++23 tested), no Boost in the core library,
  optional big integers, and one error contract for the whole API.

Upgrading from 1.x changes both source code and some output: see
[MIGRATION.md](../MIGRATION.md).

## What is left before 2.0

The gates are those of [release-2.0.md](release-2.0.md) section 3. A gate is checked on the
release candidate, so a gate that looks met today is checked again then.

| Gate | What it asks | Still open |
|---|---|---|
| Scope | every task is finished or explicitly postponed | the open tasks in [tasks/](tasks/) |
| API freeze | the public C++ headers stop changing | the decision to freeze |
| Migration | 1.x users can upgrade with a guide and a script | a note on lazy filter results ([0388](tasks/0388-migration-iterator-results.md)) |
| Packaging | a source archive and Conan recipe that a separate project can use | [0006](tasks/0006-conan-ci-and-releases.md), [0397](tasks/0397-conancenter-recipe-license-at-2-0.md) |
| Documentation | README, migration guide and website agree | the website ([0239](tasks/0239-site-build-and-deploy.md) to [0242](tasks/0242-site-content-refresh.md)) |
| Parity | no crash or unsupported case; each difference is explained | checked on the candidate |
| Robustness | sanitizer and fuzz runs are clean, including a longer fuzz campaign | checked on the candidate |
| Performance | no regression against the previous build | checked on the candidate |
| Inventory | the SBOM matches what is installed | [0187](tasks/0187-generated-data-acquisition.md) |
| Issue tracker | every open GitHub issue has a task or a closing note | [0234](tasks/0234-github-tracker-cleanup.md), closed at the release candidate |
| Comparison report | a generated speed and feature comparison with other engines | [0246](tasks/0246-public-comparison-report.md), [0247](tasks/0247-rival-benchmark-coverage.md), [0248](tasks/0248-python-drop-in-replacement.md) |

The gates for known correctness defects, the embedding and trust contract, and the hash map
replacement are met.

2.0 also takes the rest of the open backlog, including a
[C API](tasks/0618-stable-c-api.md) for other languages (in progress), a
[command-line tool](tasks/0619-cli-render-and-check.md), an
[integration kit for LLM runtimes](tasks/0620-llm-runtime-integration-kit.md) and
[signed release artifacts](tasks/0621-supply-chain-trust-signals.md).

## After 2.0

- **Package registries:** ConanCenter, vcpkg, the Bazel Central Registry and PyPI publish a
  tagged release, so they follow the tag. So does submitting to OSS-Fuzz.
- **More package managers** ([0622](tasks/0622-more-package-managers.md)): the recipes are
  written before 2.0 and submitted after it.
- **Ongoing work:** performance beyond the 2.0 target, and newly found parity cases that are not
  crashes, leaks or wrong values.

The full postponed list, with reasons, is [release-2.0.md](release-2.0.md) section 5.
