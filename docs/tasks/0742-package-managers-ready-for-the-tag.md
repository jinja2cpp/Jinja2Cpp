---
status: in-progress
priority: high
area: release
depends: [0006, 0622]
touches: [packaging/, .bcr/, .github/workflows/packaging.yml, docs/project-support.md]
shares: [docs/release-2.0.md, docs/launch/checklist.md]
---
# Have every package manager ready before the 2.0 tag

**Problem.** Every registry publishes a tagged release, so nothing can be submitted before the tag; but whatever is not
written and tested by then is written in launch week, when people first try to install 2.0. Five recipes are ready
(0622). The two managers most C++ projects use are not: ConanCenter stops at 1.3.2 and there is no 2.0 recipe, only
`conanfile.txt` for our own dependencies; vcpkg has no port at all. The rest is spread over 0006, 0397, 0488, 0622, 0698
and 0712, and no list says what is missing for the tag.

**Proposal.** Ruslan asked for this on 2026-12-30. Everything that needs no tag is done here; nothing is submitted to
another project.

1. **vcpkg.** `packaging/vcpkg/` as an overlay port, usable from a checkout before the tag. Features for the JSON binding
   components and `bigint-boost` (0272, 0311); static and shared triplets.
2. **Conan.** `packaging/conan/` in conan-center-index's layout (`config.yml`, `all/conanfile.py`, `all/conandata.yml`,
   `test_package`): Conan 2, components, options `shared` and `bigint`, no Boost by default, `license = "MPL-2.0"` and the
   notices file (0397), dependency versions ConanCenter has (`scripts/check_conan_pins.py`).
3. **Bazel Central Registry.** The `.bcr/` templates and presubmit of 0698, and the check that `fast_float` and expected-lite
   are accepted as they are declared in `MODULE.bazel`.
4. **Checks.** Both recipes join `packaging.yml` and `prepare.py --check` like the other five: build from an archive of
   the commit, then build and run `packaging/consumer`. vcpkg and Conan run on Linux, macOS and Windows with MSVC.
5. **Tag-day step.** `prepare.py` fills the release archive's hash into every recipe in one command, so that no hash is
   copied by hand. Test it against an existing tag's archive.
6. **Submission sheet** in `packaging/README.md`, one row for each registry: where it goes, what goes first (`expected-lite`
   where the registry lacks it), the account that submits it, the registry's own rules (Homebrew's popularity rule,
   ConanCenter's and vcpkg's contribution rules, read again at that time) and the pull request text, ready for Ruslan's approval.
7. **PyPI.** The pending publisher on pypi.org with the environment `pypi` (0712). Ruslan sets it up.
8. **Decide and record** in `docs/project-support.md` whether others are supported for 2.0: Nix, Debian and Fedora, AUR, and a
   versioned Go module instead of the sample in `bindings/go`.

The submissions themselves stay where they are: 0397 and 0488 (ConanCenter, vcpkg), 0622 (the five recipes), 0698 (Bazel) and
0712 (PyPI). Each one needs Ruslan's approval.

**Done when.** `packaging.yml` is green for all seven recipes against the release candidate's archive, `prepare.py` fills the
hashes in one command, and the submission sheet has no empty cell, so that tag day is approving and sending.

**Next.** Registries review at their own pace, so for some weeks after the tag the ways to install 2.0 differ by manager.
0743 keeps the website true during that time.

**Progress (2026-12-31).** Items 1 to 6 and 8 are done: `packaging/vcpkg/`, `packaging/conan/`, `.bcr/`,
`prepare.py --release`, [SUBMISSIONS.md](../../packaging/SUBMISSIONS.md) and the decisions in
`docs/project-support.md`. The recipes name the tag `v2.0.0` of release-2.0.md section 7: before, they named
`2.0.0`, on which the PyPI publish job does not run. Locally (Linux, GCC 13) the vcpkg port with its features,
the Conan package (static and shared) and the Bazel registry entry built and passed their consumers; macOS,
Windows and Boost big integers under Conan run in `packaging.yml`. Open: item 7 (Ruslan, 0712) and
**Done when**, which needs the release candidate's archive.
