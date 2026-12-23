---
status: in-progress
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

**Next.**
- After the first Scorecard run on master, fix or file what it reports. Expected: unpinned pip
  and `curl` downloads in workflows, branch protection (a repository setting for Ruslan), and no
  dependency update tool (Dependabot would have to keep `sbom/components.json` in step).
- Two Dependabot alerts are open on test-only dependencies (transformers, high; pytest, medium).
  PRs #1085 and #807 are the merge steward's; merge them before the badge application.
- Ruslan applies for the Best Practices badge with
  [openssf-best-practices.md](../openssf-best-practices.md).
- 0619 adds its binaries to `release.yml`, so that they are attested with the archive.
