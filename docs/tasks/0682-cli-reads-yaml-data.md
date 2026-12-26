---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1158
priority: low
area: build
depends: [0619]
touches: [tools/cli/, thirdparty/, sbom/components.json, docs/cli.md]
---
# `jinja2cpp render --data` reads YAML

**Problem.** Task 0619 asked for `--data FILE.json|.yaml`. j2cli and ansible-style users keep
their data in YAML, but the library has no YAML parser, and adding one is a dependency (pin, hash,
SBOM entry, licence, and the attack surface of a second parser for the tool). 0619 therefore reads
JSON only and rejects `.yaml` and `.yml` with a message that says to convert (`yq -o=json`).

**Proposal.** Choose a small, permissively licensed YAML parser (rapidyaml and yaml-cpp are the
candidates; compare size, build time, static-link cost and its fuzzing record), vendor or fetch it
with a pinned hash for the tool only, and map the document to params through `ToValue`-like code
with the same depth and size limits as the JSON path. Decide the YAML 1.1 versus 1.2 scalar rules
(`yes`/`no`, octal) against what PyYAML gives, since Python is the oracle for j2cli.

**Done when.** `--data FILE.yaml` renders the same output as `--data FILE.json` for the same
document on a few cases, anchors and merge keys do not allow an expansion past the limits (a
billion-laughs case is rejected), the SBOM lists the parser, and `docs/cli.md` drops the note.
