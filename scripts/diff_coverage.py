#!/usr/bin/env python3
"""Fail when the lines a change adds to src/ are not run by the tests.

The global coverage percentage hardly moves when a small feature lands untested, so the
`coverage` job of .github/workflows/linux-build.yml checks the changed lines instead
(docs/tasks/0010). It reads the lcov report the job collects and `git diff` against the
base commit, keeps the added or edited lines that the compiler made code for, and counts
how many of them ran.

Usage: diff_coverage.py --info coverage.info [--base HEAD^1] [--threshold 0.8]
                        [--allow-uncovered 5]

It exits with 1 when both hold: less than --threshold of the changed executable lines ran,
and more than --allow-uncovered of them did not (so that a two-line change with one
unreachable branch passes). Each uncovered range is printed to stderr as a GitHub warning
annotation, whether the check fails or not. A line that no test can reach takes an
`// LCOV_EXCL_LINE` comment (or LCOV_EXCL_START/STOP around a block) with the reason.

Only src/ is checked: the report covers the objects of the library, so a template in
include/ that only a user instantiates would look uncovered.
"""
import argparse
import os
import pathlib
import re
import subprocess
import sys

VENDORED = ("src/ankerl/", "src/lexertk.h")
SOURCE_SUFFIXES = (".cpp", ".cc", ".h", ".hpp", ".inl")
HUNK = re.compile(r"^@@ -\S+ \+(\d+)(?:,(\d+))? @@")


def read_coverage(path, root):
    """{file relative to root: {line: hit count}} from the DA records of an lcov report."""
    coverage = {}
    lines = None
    for record in path.read_text().splitlines():
        if record.startswith("SF:"):
            name = os.path.relpath(record[3:], root)
            lines = coverage.setdefault(pathlib.PurePath(name).as_posix(), {})
        elif record.startswith("DA:") and lines is not None:
            number, hits = record[3:].split(",")[:2]
            lines[int(number)] = lines.get(int(number), 0) + int(hits)
        elif record == "end_of_record":
            lines = None
    return coverage


def changed_lines(diff):
    """{file: set of line numbers added or edited} from `git diff -U0` output."""
    changed = {}
    lines = None
    for text in diff.splitlines():
        if text.startswith("+++ "):
            lines = changed.setdefault(text[6:], set()) if text.startswith("+++ b/") else None
            continue
        m = HUNK.match(text)
        if m and lines is not None:
            start, count = int(m.group(1)), int(m.group(2) or 1)
            lines.update(range(start, start + count))
    return changed


def ranges(numbers):
    """[1, 2, 3, 7] -> [(1, 3), (7, 7)]"""
    found = []
    for number in sorted(numbers):
        if found and number == found[-1][1] + 1:
            found[-1] = (found[-1][0], number)
        else:
            found.append((number, number))
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--info", required=True, type=pathlib.Path)
    ap.add_argument("--base", default="HEAD^1", help="commit to diff against (default: the first "
                    "parent, which on a pull request's merge commit is the base branch)")
    ap.add_argument("--threshold", type=float, default=0.8)
    ap.add_argument("--allow-uncovered", type=int, default=5)
    args = ap.parse_args()

    root = subprocess.run(["git", "rev-parse", "--show-toplevel"], check=True, stdout=subprocess.PIPE,
                          text=True).stdout.strip()
    diff = subprocess.run(["git", "-c", "core.quotepath=off", "diff", "-U0", "--no-color", "--no-ext-diff",
                           "--src-prefix=a/", "--dst-prefix=b/", args.base, "--", "src"],
                          cwd=root, check=True, stdout=subprocess.PIPE, text=True, errors="replace").stdout
    coverage = read_coverage(args.info, root)
    # A report with no src/ file means the paths did not match; that must not pass as "nothing to check"
    if not any(name.startswith("src/") for name in coverage):
        print(f"{args.info} has no records for {root}/src", file=sys.stderr)
        return 1

    total = missed = 0
    rows, missing = [], []
    for name, lines in sorted(changed_lines(diff).items()):
        if not name.endswith(SOURCE_SUFFIXES) or name.startswith(VENDORED) or not lines:
            continue
        if name not in coverage:
            # A header with declarations only has no record; a .cpp without one was never compiled
            if name.endswith((".cpp", ".cc")):
                missing.append(name)
            continue
        counted = [n for n in lines if n in coverage[name]]
        uncovered = [n for n in counted if not coverage[name][n]]
        if not counted:
            continue
        total += len(counted)
        missed += len(uncovered)
        spans = ranges(uncovered)
        rows.append(f"| {name} | {len(counted)} | {len(uncovered)} | "
                    f"{', '.join(str(a) if a == b else f'{a}-{b}' for a, b in spans)} |")
        for first, last in spans:
            print(f"::warning file={name},line={first},endLine={last}::No test runs this new code",
                  file=sys.stderr)

    print("### Coverage of the changed lines in src/")
    if missing:
        print(f"\nNot in the coverage report (not compiled in this configuration): {', '.join(missing)}")
    if not total:
        print("\nNo executable lines changed.")
        return 0
    ratio = (total - missed) / total
    failed = ratio < args.threshold and missed > args.allow_uncovered
    print(f"\n{total - missed} of {total} executable lines ran ({ratio:.1%}); the check fails below "
          f"{args.threshold:.0%} with more than {args.allow_uncovered} lines not run: "
          f"**{'failed' if failed else 'passed'}**.\n")
    print("| File | Changed executable lines | Not run | Lines |")
    print("|---|---:|---:|---|")
    print("\n".join(rows))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
