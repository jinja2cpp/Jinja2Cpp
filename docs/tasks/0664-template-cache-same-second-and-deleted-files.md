---
status: open
priority: low
area: api
depends: []
touches: [src/filesystem_handler.cpp, src/template_env.cpp, test/filesystem_handler_test.cpp]
---
# The template cache misses a file rewritten in the same second, and a deleted file

**Problem.** Found by the 0618 phase 3 check; both are older than the C API.
- `RealFileSystem` and `ConfinedFileSystem` round modification times down to seconds (`ToSystemTime` in
  `src/filesystem_handler.cpp`), and the cache reloads only a newer date. A file loaded and then rewritten within
  one second keeps its old text until the next change.
- A file deleted after it was cached is still served: its handler gives no date, which the cache reads as "keeps
  no dates" (`TemplateEnvImpl::LoadTemplate`). Jinja2's `FileSystemLoader.uptodate` returns false then, so
  the reload raises `TemplateNotFound`.

**Proposal.** Keep the file clock's full resolution. The epoch offset is what is rounded today, and
only it needs to be. Reload on a date that differs, not only on a newer one (Jinja2 compares with `==`), which also
covers a file restored from an older copy. For deletion, reload when an entry cached with a date no longer
has one.

**Done when.** Tests rewrite a file twice in one second, put back an older one and delete one, for both handlers,
and `bench/count.py` shows no change on the cached load rows.
