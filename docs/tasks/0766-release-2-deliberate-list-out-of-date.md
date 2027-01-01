---
status: open
priority: low
area: docs
depends: []
touches: [docs/release-2.0.md]
shares: [test/parity/divergences/]
---
# The deliberate list in docs/release-2.0.md section 5 is out of date

**Problem.** Section 5 of `docs/release-2.0.md` says the corpus has 22 `deliberate:` lines and lists their causes. On master
670edd6 the divergence allow-lists hold 52 lines containing `deliberate:` (`grep -h 'deliberate:' test/parity/divergences/*.txt`).
The G7 gate of the same file requires "the deliberate list (section 5) is current", so the release cannot pass it as written.
Found by the batch 37 docs thread; the merge steward noted it while syncing the parity summary.

**Acceptance.**
- Section 5 names the count as it is at the time of the edit and lists every cause the allow-lists name, one bullet per cause
  with its task number and line count, as the existing bullets do.
- A cause whose line names no task is either given one or reported as a finding.
- The count in the text is the output of the grep above on the commit that lands.
