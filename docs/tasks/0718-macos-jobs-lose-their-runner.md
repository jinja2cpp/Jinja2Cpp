---
status: in-progress
priority: high
area: ci
depends: [0162]
touches: [.github/workflows/macos-build.yml, .github/workflows/python-wheels.yml, .github/workflows/bazel.yml, .github/workflows/packaging.yml]
---
# Half of the macOS runs lose a job because no runner comes

**Problem.** Of the last 42 `CI-macos-build` runs that were not skipped (2026-12-26 to 2026-12-28), 20 needed a
re-run, and in all 20 a job of the first attempt was cancelled without ever getting a runner. On 2026-12-28 such jobs
ended after 21 to 30 minutes, well under the 60 minute `timeout-minutes`, so the limit is not ours. Wheels, Bazel and
the Homebrew job lose theirs the same way: runs 52335781006, 52314915411 and 52287424808 of `CI-python-wheels` are red
on master with no failed step. A merge waits for the re-run by hand, and a red master no longer says that something is
broken.

The jobs compete with each other. The plan has 5 macOS runners (0162), and one push to master that touches `src/`
asks for 7: four of `macos-build`, two wheels and one of Bazel, on top of the open PRs. A merge train runs the four
again for a tree that its PR has already tested.

**Proposal.** Ask for fewer macOS runners at once, without losing a row before a release:
1. Wheels: on tags, weekly, by hand and on PRs that edit the workflow; drop the push to master, or its macOS rows.
2. `macos-build`: `max-parallel: 2`, so that a run does not queue four jobs whose wait runs out together. Measure the
   length of a run before and after.
3. On master, `cancel-in-progress` or one weekly full run in place of a run per merge, when the merged PR was green.
4. If jobs are still lost, one automatic re-run of jobs that ended without a runner (`runner_name` empty), never of a
   job that ran and failed.

**Done when.** Over a week no more than one `CI-macos-build` run in ten needs a re-run for a missing runner, and every
macOS row still runs before a merge or, for wheels, at least weekly.
