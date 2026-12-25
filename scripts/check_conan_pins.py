#!/usr/bin/env python3
"""Keep conanfile.txt aligned with the pins of the internal dependency mode (docs/tasks/0006).

Every `[requires]` line of conanfile.txt names a package that internal mode also pins
(thirdparty/internal_deps.cmake, thirdparty/thirdparty-internal.cmake for Boost). A Conan pin
must equal the internal one, except where ConanCenter lags: CONANCENTER_NEWEST lists those
packages with the newest version ConanCenter had when the allowance was recorded. Such a pin
must be exactly that version, and below the internal one. An allowance whose package is
aligned again, or whose internal pin ConanCenter now has, fails: delete it or bump the pin.

    scripts/check_conan_pins.py             offline: files against each other
    scripts/check_conan_pins.py --online    also asks ConanCenter (`conan list`) for the newest versions; run weekly by conan-pins-online.yml

Exit status is 1 when a pin is misaligned.
"""

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# Conan package -> (file, regex with the version as group 1) of the internal-mode pin
INTERNAL = {
    "expected-lite": ("thirdparty/internal_deps.cmake", r"nonstd-lite/expected-lite/archive/refs/tags/v([0-9][^/]*?)\.tar\.gz"),
    "fmt": ("thirdparty/internal_deps.cmake", r"fmtlib/fmt/archive/refs/tags/([0-9][^/]*?)\.tar\.gz"),
    "fast_float": ("thirdparty/internal_deps.cmake", r"fastfloat/fast_float/archive/refs/tags/v([0-9][^/]*?)\.tar\.gz"),
    "nlohmann_json": ("thirdparty/internal_deps.cmake", r"nlohmann/json/archive/refs/tags/v([0-9][^/]*?)\.tar\.gz"),
    "yaml-cpp": ("thirdparty/internal_deps.cmake", r"jbeder/yaml-cpp/archive/refs/tags/yaml-cpp-([0-9][^/]*?)\.tar\.gz"),
    "boost": ("thirdparty/thirdparty-internal.cmake", r"download/boost-([0-9][^/]*?)/boost-"),
}

# Packages where ConanCenter has no version as new as the internal pin: newest ConanCenter
# version, checked 2026-12-25. Same facts as `conan_why` in sbom/components.json.
CONANCENTER_NEWEST = {
    "boost": "1.91.0",
    "expected-lite": "0.9.0",
}


def vkey(version):
    return [int(p) if p.isdigit() else p for p in re.split(r"[.\-]", version)]


def internal_pins(root):
    pins = {}
    for name, (rel, pattern) in INTERNAL.items():
        match = re.search(pattern, (root / rel).read_text(encoding="utf-8"))
        if not match:
            raise SystemExit(f"{rel}: no pin for {name} matches {pattern}")
        pins[name] = match.group(1)
    return pins


def conan_requires(root):
    requires, section = {}, None
    for line in (root / "conanfile.txt").read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if line.startswith("["):
            section = line
        elif line and not line.startswith("#") and section == "[requires]":
            name, _, version = line.partition("/")
            requires[name] = version
    return requires


def check(internal, requires, newest, online=None):
    """Return the list of problems; `online` maps package -> newest version on ConanCenter."""
    problems = []
    for name, version in sorted(requires.items()):
        if name not in internal:
            problems.append(f"conanfile.txt: {name}/{version} has no internal-mode pin to compare with; add it to INTERNAL")
            continue
        want = internal[name]
        if version == want:
            if name in newest:
                problems.append(f"{name}: aligned at {want}, so the ConanCenter allowance {newest[name]} is stale; delete it")
        elif name not in newest:
            problems.append(f"{name}: conanfile.txt pins {version}, internal mode {want}, and no ConanCenter allowance explains it")
        elif version != newest[name]:
            problems.append(f"{name}: conanfile.txt pins {version}, but the allowance says ConanCenter's newest is {newest[name]}")
        elif vkey(version) >= vkey(want):
            problems.append(f"{name}: conanfile.txt {version} is not below the internal pin {want}; the allowance is unused")
    for name in sorted(set(internal) - set(requires)):
        problems.append(f"{name}: internal mode pins {internal[name]} but conanfile.txt does not require it")
    for name in sorted(set(newest) - set(requires)):
        problems.append(f"{name}: a ConanCenter allowance for a package conanfile.txt does not require")
    if online:
        for name, best in sorted(online.items()):
            want = internal.get(name)
            if want is None:
                continue
            if name in newest and best != newest[name]:
                problems.append(f"{name}: ConanCenter's newest is now {best}, the allowance says {newest[name]}; update the pin, the allowance and conan_why")
            if name not in newest and vkey(best) < vkey(want):
                problems.append(f"{name}: ConanCenter's newest is {best}, below internal {want}; add an allowance")
            if name not in newest and name in requires and vkey(requires[name]) < vkey(best):
                problems.append(f"{name}: ConanCenter has {best}, conanfile.txt pins {requires[name]}")
    return problems


def conancenter_newest(names):
    newest = {}
    for name in names:
        out = subprocess.run(["conan", "list", f"{name}/*", "-r", "conancenter", "-f", "json"],
                             check=True, capture_output=True, text=True).stdout
        versions = set()
        for remote in json.loads(out).values():
            if isinstance(remote, dict) and "error" in remote:
                raise SystemExit(f"conan list {name}: {remote['error']}")
            if isinstance(remote, dict):
                for ref in remote:
                    versions.add(ref.partition("/")[2].partition("#")[0])
        versions = {v for v in versions if re.fullmatch(r"[0-9]+(\.[0-9]+)*", v)}
        if not versions:
            raise SystemExit(f"conan list found no release of {name} on conancenter")
        newest[name] = max(versions, key=vkey)
    return newest


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--online", action="store_true", help="also compare with the newest versions on ConanCenter (needs conan and network)")
    parser.add_argument("--root", type=Path, default=ROOT)
    args = parser.parse_args()
    internal, requires = internal_pins(args.root), conan_requires(args.root)
    online = conancenter_newest(sorted(set(requires) & set(internal))) if args.online else None
    problems = check(internal, requires, CONANCENTER_NEWEST, online)
    for problem in problems:
        print(f"check_conan_pins: {problem}", file=sys.stderr)
    if problems:
        return 1
    print("conanfile.txt matches internal mode apart from the recorded ConanCenter allowances: "
          + ", ".join(f"{n} {requires[n]}" + (f" (internal {internal[n]})" if requires[n] != internal[n] else "") for n in sorted(requires)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
