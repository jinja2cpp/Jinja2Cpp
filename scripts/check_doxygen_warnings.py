#!/usr/bin/env python3
"""Compare Doxygen's warning log with the checked-in baseline (docs/tasks/0241).

    scripts/check_doxygen_warnings.py build-docs/warnings.log            # exit 1 on any difference
    scripts/check_doxygen_warnings.py build-docs/warnings.log --update   # rewrite the baseline

cmake/doxygen.cmake writes the log; docs/Doxyfile.in turns on the warnings for undocumented
public names, broken \\ref targets and malformed comments. The baseline,
docs/api/doxygen-warnings.txt, lists the warnings that are known and not fixed yet, one per line,
as `<path>: <message>` without line numbers, so that editing a header elsewhere does not move it.
The check fails both ways, as a ratchet:

- a warning that is not in the baseline is new: document the name or fix the reference;
- a baseline line that Doxygen no longer reports is stale: delete it (or run --update).

The baseline belongs to the Doxygen version pinned in scripts/install_doxygen.sh.
"""

import argparse
import collections
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASELINE = os.path.join(REPO, "docs", "api", "doxygen-warnings.txt")
HEADER = """\
# Doxygen warnings on the public headers that are known and not fixed yet (docs/tasks/0241).
# Checked by scripts/check_doxygen_warnings.py in .github/workflows/docs.yml: a warning missing
# here fails the job, and so does a line here that Doxygen no longer reports. Delete lines as
# you fix them; never add one for a new name (document it instead). Doxygen version: see
# scripts/install_doxygen.sh.
"""
LOCATION = re.compile(r"^(?P<path>.*?):(?P<line>-?\d+): (?:warning|error): (?P<message>.*)$")


def normalize(log_text, source):
    """Return the warnings of a Doxygen log as `path: message` strings, line numbers dropped."""
    source = os.path.realpath(source) + os.sep
    entries = []
    for raw in log_text.splitlines():
        line = raw.rstrip()
        if not line:
            continue
        match = LOCATION.match(line)
        if not match:
            # A continuation line of the previous warning
            if entries:
                entries[-1] += " " + line.strip()
            else:
                entries.append(line.strip())
            continue
        path = match.group("path")
        if path.startswith(source):
            path = path[len(source):]
        message = match.group("message").replace(source, "")
        # Doxygen names the start of a block by absolute path and line in some messages
        message = re.sub(r"(at line|line) \d+", r"\1 N", message)
        entries.append(f"{path}: {message}")
    return entries


def read_baseline(path):
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8") as f:
        return [line.rstrip("\n") for line in f if line.strip() and not line.startswith("#")]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("log", help="warnings.log written by cmake/doxygen.cmake")
    parser.add_argument("--source", default=REPO, help="the documented source tree (default: this repository)")
    parser.add_argument("--baseline", default=BASELINE)
    parser.add_argument("--update", action="store_true", help="rewrite the baseline from the log")
    args = parser.parse_args()

    with open(args.log, encoding="utf-8", errors="replace") as f:
        current = normalize(f.read(), args.source)

    if args.update:
        with open(args.baseline, "w", encoding="utf-8") as f:
            f.write(HEADER)
            for entry in sorted(current):
                f.write(entry + "\n")
        print(f"{args.baseline}: {len(current)} warnings")
        return 0

    have = collections.Counter(current)
    known = collections.Counter(read_baseline(args.baseline))
    new = sorted((have - known).elements())
    stale = sorted((known - have).elements())
    for entry in new:
        print(f"::error::new Doxygen warning: {entry}")
    for entry in stale:
        print(f"::error::fixed, delete from {os.path.relpath(args.baseline, REPO)}: {entry}")
    if new or stale:
        print(
            f"{len(new)} new and {len(stale)} stale Doxygen warnings. Document new public names and fix broken "
            "references; delete fixed lines from the baseline (or run this script with --update after fixing).",
            file=sys.stderr,
        )
        return 1
    print(f"Doxygen warnings match the baseline ({len(current)} known).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
