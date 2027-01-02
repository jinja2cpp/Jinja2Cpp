---
status: open
priority: medium
area: ci
depends: [0621]
touches: [test/chat_templates/requirements.in, test/chat_templates/hub/requirements.in, .github/dependabot.yml]
---
# Dependabot's uv update fails: two requirements.in files constrain each other

**Problem.** After #1191 (0621) merged, the first Dependabot version-update run on master (run 52351953155, job
`uv in /.github/requirements, /python/tests, ... /test/parity`, 2026-12-28) failed in step "Run Dependabot" with
`RequirementsFileParseError: test/chat_templates/requirements.in recursively references itself in
test/chat_templates/hub/requirements.in`. The two files point at each other: `test/chat_templates/requirements.in`
has `-c hub/requirements.in` and `test/chat_templates/hub/requirements.in` has `-c ../requirements.in`. `uv pip
compile` accepts it for the locks, Dependabot's parser does not. The consequence is that Dependabot opens no uv
update PR for any of the directories in that run, and the hash locks of 0621 go stale without a signal.

**Proposal.** Break the cycle so that only one file constrains the other: the hub client file keeps
`-c ../../parity/requirements.in` only, and `test/chat_templates/requirements.in` keeps `-c hub/requirements.in`
(or the reverse). Check that both locks still compile to the same pins with `scripts/lock_requirements.sh`, then watch
the next Dependabot run.

**Acceptance.** The next `Dependabot Updates` run on master is green for every uv directory; the hub sweep and the
chat-template tests install the same versions as before; the hash locks verify.

**State.** The cycle is gone (#1203), and the run of 2027-01-01 (53210871642, c0c4e5f) gets past the parser, but it still opens no PR.
Dependabot works out the grouped update, and GitHub refuses it at `create_pull_request` with status 400, "The request contains invalid or
unauthorized changes" (`dependency_file_not_supported`). The log does not name the file. Not confirmed, to check first: the group also covers
`/.github/requirements`, and the log names constraint files by paths with `/../`. Splitting the group by directory would show which one.

**Found by.** The merge steward, on the red `Dependabot` job of master 4568574 (2026-12-28). Found in #1191, which
the batch 32 S thread owned; filed here because the PR had already merged.
