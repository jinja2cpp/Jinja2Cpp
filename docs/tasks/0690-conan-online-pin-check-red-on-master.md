---
status: done
priority: medium
area: ci
depends: [0006]
touches: [conanfile.txt, scripts/check_conan_pins.py, thirdparty/internal_deps.cmake]
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1151
---
# The `--online` Conan pin check is red on master

**Problem.** `check_conan_pins.py --online` (step "Pins match internal mode" of the `conan-build` matrix, added
by task 0006 / PR #1139) runs only after a merge on master, and its first run on be04790 failed because ConanCenter
moved on since the allowances were recorded:

- boost: ConanCenter's newest is now 1.93.0, the allowance says 1.91.0;
- fast_float: ConanCenter has 9.0.1, `conanfile.txt` pins 8.2.10;
- fmt: ConanCenter has 12.2.1, `conanfile.txt` pins 12.2.0.

The check is doing its job: it names pins that can move. Until they move, every master push shows a red Conan row,
which hides a real Conan failure.

**Proposal.** Decide per package whether the internal pin follows ConanCenter (`thirdparty/internal_deps.cmake` with
its `URL_HASH`, `sbom/components.json`) or the Conan pin and the allowance in `scripts/check_conan_pins.py` follow
the internal one, then align both. Consider running `--online` as a scheduled job instead of every master push, so
a new upstream release opens one issue and does not redden unrelated merges.

**Done when.** The `conan-build` rows are green on master and a ConanCenter release cannot redden an unrelated push.
