---
status: in-progress
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1191
priority: medium
area: release
touches: [.github/workflows/scorecard.yml, .github/workflows/release.yml]
shares: [README.md, SECURITY.md]
---
# Supply-chain trust signals: Scorecard, signed provenance, SBOM on the release

**Problem.** Enterprise adopters screen libraries with automated checks, such as the OpenSSF
Scorecard, signed provenance and an SBOM. We pin actions by SHA, keep an SBOM
(`sbom/components.json`) and fuzz nightly, but none of that is visible: there is no
Scorecard, no Best Practices badge, and release archives carry no attestation. Ruslan
(2026-11-28): a reputation for being insecure or badly tested is what we must avoid.

**Proposal.**
- `scorecard.yml` (ossf/scorecard-action, weekly), with results uploaded to code scanning and
  a README badge. Fix the cheap findings it reports, such as token permissions and branch
  protection notes, and file the rest.
- Apply for the OpenSSF Best Practices badge (passing level), with answers drawn from
  `SECURITY.md`, `docs/security.md` and CI.
- In the release workflow, sign the source archive and the binaries from 0619, attach SLSA
  provenance through `actions/attest-build-provenance`, and attach a CycloneDX/SPDX export of
  `sbom/components.json` to the release.

**Done when.** The Scorecard runs weekly with its badge in the README, a dry-run release on a
test tag produces verifiable attestations (`gh attestation verify`), and the SBOM appears
as a release asset.

**State.** `scorecard.yml` (weekly, badge in the README), `release.yml` (source archive, SBOM,
checksums, provenance; draft release on a tag; dry run on demand and on pull requests that
change it), and top-level read permissions for CodeQL.

**First Scorecard run** (2026-12-23, master c1ecd1f). The results are in the job log of the
`scorecard` workflow (the SARIF is printed there), so no extra artifact is needed.

| Finding | Score | Disposition |
|---|---|---|
| Vulnerabilities: RUSTSEC-2026-0649, -0650, -0659 (`serde_json`, dev-only bench) | 5 | fixed: `bench/rust/Cargo.lock` updated |
| Vulnerabilities: PYSEC-2026-1845, GHSA-p9cj-vqc4-6qf6 (test-only Python pins) | | expected to be the two Dependabot alerts: PRs #807 and #1085 (merge steward) |
| Security-Policy: no linked content | 4 | fixed: `SECURITY.md` links the report form |
| Pinned-Dependencies: `pip install` without hashes, 13 places | 5 | fixed: every CI install is from a hash lock |
| Dependency-Update-Tool: none | 0 | fixed: `.github/dependabot.yml`, with `scripts/sbom.py --sync` |
| Branch-Protection: none on `master` and old release branches | 0 | Ruslan's repository setting; blocking force pushes and deletion of `master` is the first tier |
| Code-Review: no approved changesets | 0 | accepted: one maintainer cannot approve their own pull requests |
| CII-Best-Practices: no badge | 0 | Ruslan applies, see below |
| SAST: 28 of 30 commits | 9 | accepted: docs-only changes skip CodeQL |

**Pinned installs and updates** (2026-12-28). Every `requirements.txt` is a hash lock compiled from
the `requirements.in` next to it (`scripts/lock_requirements.sh`); the tools CI installs have theirs
in `.github/requirements/`. Dependabot proposes monthly updates, and `sbom.py --check` fails an update
until `sbom.py --sync` records it. The locks take in the two alerts: pytest 9.0.3 (#807; the upstream
Jinja2 suite gives the same 651 of 856 as with 8.3.4) and transformers 5.25.0 (#1085; the chat-template
expectations are unchanged). Not pinned by hash: what cibuildwheel installs inside its own build
environment to build a wheel, and the venv of the developer-only `JINJA2CPP_TEST_ORACLE=venv`.

**Next.**
- Ruslan applies for the Best Practices badge with
  [openssf-best-practices.md](../openssf-best-practices.md).
- Ruslan turns on branch protection for `master`.
