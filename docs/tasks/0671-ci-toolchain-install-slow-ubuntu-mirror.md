---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1133
priority: low
area: ci
depends: []
touches: [.github/actions/install-toolchain/action.yml]
---
# CI jobs die in the toolchain install when the Azure Ubuntu mirror is slow

**Problem.** On 2026-12-23 jobs of PRs #1108 and #1124 (Clang 20 and GCC 14 rows, for example job
158960445685) failed before any build. The runner image's apt source is azure.archive.ubuntu.com,
its downloads stalled, and `apt_get` in `.github/actions/install-toolchain/action.yml` hit its
300-second limit three times. Every attempt goes to the same mirror, so the retries do not help, and
the job costs 15 minutes and a manual re-run.

**Proposal.** After the first failed attempt, switch the apt sources from azure.archive.ubuntu.com to
archive.ubuntu.com, run `apt-get update` and retry there. Keep the signature checks as they are.

**Acceptance.** With the Azure host made unreachable in a trial run, the action still installs the
toolchain, and a run with a healthy mirror does not change its source.
