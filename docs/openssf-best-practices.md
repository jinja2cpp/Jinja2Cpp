# OpenSSF Best Practices badge: answers for the passing level

Draft answers for the application at [bestpractices.dev](https://www.bestpractices.dev/)
(docs/tasks/0621). A maintainer submits them: the form is tied to their GitHub account. When the
badge is granted, add it to the README next to the Scorecard badge.

| Area | What the criteria ask | Evidence |
|---|---|---|
| Basics | what the project does, how to get it, how to contribute, a free license, documentation of the interface | [README](../README.md), [CONTRIBUTING.md](../CONTRIBUTING.md), [LICENSE](../LICENSE) (MPL-2.0), public headers in `include/jinja2cpp/`, [MIGRATION.md](../MIGRATION.md) |
| Change control | public version control, unique version numbers, release notes | GitHub repository, semantic versions and tags, [CHANGELOG.md](../CHANGELOG.md) |
| Reporting | a bug tracker, a private way to report vulnerabilities, a response time | GitHub issues with forms, [SECURITY.md](../SECURITY.md) (private reporting, acknowledged within 7 days) |
| Quality | a working build, an automated test suite run in CI, tests added with new behaviour, warnings on | CMake, GoogleTest and a parity corpus on Linux, macOS and Windows; [AGENTS.md](../AGENTS.md) (every fix has a regression case); strict warnings as errors, clang-tidy |
| Security | secure design knowledge, no broken cryptography, downloads over HTTPS | [security.md](security.md) (trust model); the library does no cryptography; dependencies are pinned by hash and fetched over HTTPS |
| Analysis | static and dynamic analysis, found issues fixed | CodeQL, clang-tidy, ASan, UBSan, TSan and nightly libFuzzer (`fuzz.yml`) |

Check these before submitting, because they depend on the state on that day: no known
vulnerability older than 60 days is unfixed, and the release notes of the latest release name
any CVE it fixes. The last release, 1.3.2, predates most of this table: apply for the badge
with the evidence on `master` and say so.
