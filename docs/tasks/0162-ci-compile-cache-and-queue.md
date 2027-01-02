---
status: in-progress
priority: high
area: ci
touches: [.github/actions/setup-ccache/action.yml, .github/workflows/linux-build.yml, .github/workflows/macos-build.yml, .github/workflows/windows-build.yml, .github/workflows/conan-build.yml, .github/workflows/fuzz.yml, .github/workflows/fuzz-replay.yml, .github/workflows/smoke.yml, .github/actions/replay-fuzz-target/, CMakeLists.txt#tests, test/cli/cli_test.cpp]
---
# CI got slow: no compile cache, serial MSVC builds, macOS queue

**Finding (2026-10-11, from the Actions API).** `CI-macos-build` on master took 15-26 min
on 2026-10-03 and 35-150 min on 2026-10-10/11 (57 min on 89aa3b7). Two causes, split by job:
- *Build time.* The macOS build step summed to 47 job-minutes on 0374491 (2026-10-03) and 166
  on 89aa3b7 (2026-10-11): `macos-15 C++23 Debug` 16 -> 46 min, `macos-14 C++20 Debug`
  4 -> 26 min. The library and its tests grew; every job compiled everything from scratch
  (no ccache anywhere; only Conan packages and the fuzz corpus were cached).
- *Queue.* Six macOS jobs share the free plan's 5 macOS runners with every other run, so on
  89aa3b7 the jobs started 1, 8, 14, 23, 29 min after creation. Linux (up to 20 concurrent)
  queued its last jobs 14-18 min on the same push.
- Windows built with `NMake Makefiles`, which compiles one file at a time (15-20 min per job).

**Fix in this task.** `.github/actions/setup-ccache` (ccache through `hendrikmuhs/ccache-action`,
launcher through `CMAKE_<LANG>_COMPILER_LAUNCHER`, caches per job, saved by master pushes only;
PRs restore master's cache) on Linux, sanitizer, macOS, Windows (now Ninja with `/Z7`), Conan
and fuzz jobs.

**Measured on PR #464 (cold run, then warm re-run of the same commit).** Build step per job:
macOS 14-47 min -> 4-10 s (run: 60 min cold -> 6.5 min warm, which includes the 5-runner queue);
Windows 9-20 min (NMake) -> 1 min; Linux and fuzz are in the PR conversation.

**Not done here (decide with the numbers from the first master runs).**
- CodeQL (~30 min) cannot use ccache: a cache hit skips the compiler its extractor traces.
- `benchmark.yml` builds three times in Release; its instruction-count gate is path-sensitive
  (`-ffile-prefix-map`), so it was left alone.
- Coverage job: `.gcno` files with ccache need care.
- macOS rows: cut from 6 to 4 here at Ruslan's request (2026-10-11): Release on 14/17,
  14/23 and 15/20, and one Debug on 15/20. The three Debug rows removed took 28, 28 and
  47 build-min on #462 (about 100 of 166).

**The queue again (2026-12-31).** A ready pull request starts 70-79 checks and about 20 run at once. The median wait of a
Linux job was 22-24 minutes on 2026-12-29 and 30, and 49 on 2026-12-31 (90th percentile 129). Four causes, and what changed:
- *The 200 MB cache limit was too small for GCC with debug information.* Four jobs (GCC ASan, libstdc++ debug containers, the
  GCC 12 and GCC 14 RelWithDebInfo rows) hit 34-63% on a change without source edits; the other rows about 100%. They now
  keep 400 or 800 MB. The full effect shows once master has saved a larger cache.
- *`ctest` ran one test at a time.* The unit tests are four shards now, and ctest runs in parallel. Tests that compare times
  or share files run alone (`jinja2cpp_tests_serial`): put a new one there.
- *The pull-request fuzz replay built the library 13 times* (94 runner-minutes of building for 15 of replay). It is four
  jobs in `fuzz-replay.yml`, one per way the library is compiled and two for the eleven core targets.
- *The nightly fuzz run started at 09:20-09:55 UTC, not at 02:17*, and took 11-13 runners for over an hour in the busiest
  part of the day. It is scheduled for 19:17 UTC, so that a late start is still at night.

**Next.** Compare the median wait over a week with the numbers above. If it still passes 15 minutes, the limit itself is
what is left: fewer rows per pull request, or a plan with more concurrent jobs.

**First check after the merge (2027-01-02).**
- The median wait of a Linux job was 3-15 minutes over the 33 hours from 2027-01-01 00:00 UTC, against 22-49 before. Part of
  that is the holiday: fewer jobs ran.
- The nightly fuzz run started at 00:46 UTC and ended at 02:55, green.
- On a change without source edits (run 53211235493) GCC ASan went from 53% to 100% ccache hits (build 2 minutes), the GCC 12
  RelWithDebInfo row from 61% to 100%, libstdc++ debug containers from 62% to 86% and the GCC 14 RelWithDebInfo row from 34%
  to 71%. The last two still overflow their limit.
- *Open: whole caches are evicted.* Six Linux jobs of master run 53046900330 and three of 53205445713 logged "No cache found"
  and compiled everything. The first of these started before any larger cache was saved, so this is older than the new limits;
  the likely cause is the repository's 10 GB allowance, as every push to master saves a new copy of each cache. Raising the
  limits of the two rows above would make it worse. Proposal: after a save, delete the older entries of the same key (needs
  `actions: write` in the jobs on master), then raise those two limits.

**Done when.** Over a week the median wait of a Linux job is under 15 minutes, and no Linux job of a master run logs "No cache
found" for a cache that an earlier run saved.
