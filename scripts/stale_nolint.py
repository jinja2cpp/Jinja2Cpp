#!/usr/bin/env python3
"""List NOLINT comments that name a clang-tidy check the configuration has switched off.

A suppression of a disabled check suppresses nothing, and nobody can tell whether the reason it carries
still holds (docs/tasks/0603). The effective check list of a file is its directory's `.clang-tidy`
chain (`InheritParentConfig`), evaluated as clang-tidy does: patterns in order, the last match wins.

Usage: scripts/stale_nolint.py [--fix] [PATH ...]
  PATH   files or directories to scan (default: src include test bindings fuzz python bench)
  --fix  rewrite the comments: the disabled names go, a NOLINT left without a name is replaced by its
         reason (the text after the colon) or removed; BEGIN/END pairs go together

Exit status: 0 when no NOLINT names a disabled check, 1 otherwise (after --fix, 0).
"""
import argparse
import fnmatch
import os
import re
import sys

import yaml

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_PATHS = ["src", "include", "test", "bindings", "fuzz", "python", "bench"]
SUFFIXES = (".cpp", ".h", ".hpp", ".inc")
# Vendored or generated; their NOLINTs are not ours to keep in step
SKIP = ("src/ankerl/", "src/lexertk.h", "include/jinja2cpp/polymorphic_value/", "src/unicode_tables.h")
NOLINT = re.compile(r"NOLINT(?P<kind>NEXTLINE|BEGIN|END)?\((?P<names>[^)]*)\)")

_config_cache = {}


def load_config(directory):
    if directory not in _config_cache:
        path = os.path.join(directory, ".clang-tidy")
        config = None
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:
                config = yaml.safe_load(handle) or {}
        _config_cache[directory] = config
    return _config_cache[directory]


def patterns_for(directory):
    """The Checks patterns in effect for files in `directory`, outermost configuration first."""
    chain = []
    current = directory
    while True:
        config = load_config(current)
        if config is not None:
            chain.insert(0, config)
            if not config.get("InheritParentConfig", False):
                break
        if os.path.normpath(current) == os.path.normpath(ROOT):
            break
        current = os.path.dirname(current)
    patterns = []
    for config in chain:
        checks = config.get("Checks", "") or ""
        patterns += [item.strip() for item in checks.replace("\n", " ").split(",") if item.strip()]
    return patterns


def enabled(name, patterns):
    state = False
    for pattern in patterns:
        negative = pattern.startswith("-")
        glob = pattern[1:] if negative else pattern
        if fnmatch.fnmatchcase(name, glob):
            state = not negative
    return state


def is_check_name(name):
    # `clang-diagnostic-*` names a compiler warning, always available; free text is no check
    return bool(re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9.]+)+", name)) and "*" not in name and not name.startswith("clang-diagnostic-")


def files(paths):
    for path in paths:
        full = path if os.path.isabs(path) else os.path.join(ROOT, path)
        if os.path.isfile(full):
            yield full
            continue
        for base, _, names in os.walk(full):
            for name in names:
                if name.endswith(SUFFIXES):
                    yield os.path.join(base, name)


def rewrite(line, stale_by_match):
    """`line` without the disabled names; None when the whole line goes."""
    out = line
    for match, stale in stale_by_match:
        names = [n.strip() for n in match.group("names").split(",")]
        kept = [n for n in names if n not in stale]
        if kept:
            replacement = match.group(0).replace(match.group("names"), ", ".join(kept))
            out = out.replace(match.group(0), replacement, 1)
            continue
        # No name left: keep the reason (`NOLINT(x): reason` -> `reason`), drop the marker. A block
        # comment (`/* NOLINT(x) */ code`) keeps whatever follows its closing `*/`
        start = out.index(match.group(0))
        tail = out[start + len(match.group(0)):]
        before = out[:start].rstrip()
        if before.endswith("/*"):
            close = tail.find("*/")
            if close < 0:
                return out  # a block comment that goes on past this line: leave it to a person
            suffix = tail[close + 2:]
            before = before[:-2].rstrip()
            out = before + suffix if not before or suffix[:1].isspace() or not suffix else before + " " + suffix.lstrip()
            if not before:
                out = suffix.lstrip()
            continue
        reason = re.match(r":\s*(?P<text>.*?)\s*$", tail)
        text = reason.group("text") if reason else ""
        if before.endswith("//"):
            before = before[:-2].rstrip()
        if text:
            out = (before + " " if before else out[: len(out) - len(out.lstrip())]) + "// " + text
        else:
            out = before
        if not out.strip():
            return None
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fix", action="store_true")
    parser.add_argument("paths", nargs="*", default=DEFAULT_PATHS)
    args = parser.parse_args()

    found = 0
    for path in sorted(files(args.paths)):
        rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
        if rel.startswith(SKIP):
            continue
        patterns = patterns_for(os.path.dirname(path))
        with open(path, encoding="utf-8", errors="surrogateescape") as handle:
            lines = handle.read().split("\n")
        changed = False
        result = []
        for index, line in enumerate(lines):
            matches = list(NOLINT.finditer(line))
            stale_by_match = []
            for match in matches:
                names = [n.strip() for n in match.group("names").split(",")]
                stale = {n for n in names if is_check_name(n) and not enabled(n, patterns)}
                if stale:
                    found += len(stale)
                    print(f"{rel}:{index + 1}: NOLINT names disabled check {', '.join(sorted(stale))}")
                    stale_by_match.append((match, stale))
            if not (args.fix and stale_by_match):
                result.append(line)
                continue
            new = rewrite(line, stale_by_match)
            changed = True
            if new is not None:
                result.append(new)
        if changed:
            with open(path, "w", encoding="utf-8", errors="surrogateescape") as handle:
                handle.write("\n".join(result))
    if args.fix:
        return 0
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
