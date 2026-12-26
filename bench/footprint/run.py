#!/usr/bin/env python3
"""Footprint table of Jinja2C++ and the rival engines (docs/tasks/0615).

    python3 bench/footprint/run.py [--work DIR] [--jobs N] [--out table.md] [--json counts.json]

For every engine this builds the hello world of bench/footprint (one template, one variable) and
measures
  - size: the stripped program minus the stripped empty program of the same build, in KiB (for a shared
    library, the library is added to the program),
  - build time: wall-clock seconds of a clean build of the program and every library it needs, with
    ccache off and -j N,
  - headers: the non-system headers one translation unit of the program includes, with their size,
  - dependencies: the third-party code the engine needs (a table below, checked against the SBOM for
    Jinja2C++), and the license (sbom/components.json).
Jinja2C++ is measured in three configurations (static, shared, trimmed: no Unicode name table and no
chat-template preset); the rivals in one tree that also builds a Jinja2C++ static program, so every
row has an empty program of the same compiler and flags to subtract. `--only` limits the rows.

The numbers are for the machine that runs it (compiler, flags, Release, -ffunction-sections and
--gc-sections); the table says which. Nothing here is a wall-clock benchmark of rendering: see
bench/run.py for that.
"""
import argparse
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# name -> (sbom id, third-party code the engine needs besides the standard library). The Jinja2C++
# row is read from the SBOM ("mandatory" components); the rivals' rows are what their headers and
# sources include in the pinned versions of bench/engines/fetch.cmake.
RIVALS = {
    "inja": ("inja", ["nlohmann_json"]),
    "minja": ("minja", ["nlohmann_json"]),
    "llama.cpp common/jinja": ("llama.cpp (common/jinja)", ["nlohmann_json"]),
    "jinja.cpp": ("jinja.cpp", ["nlohmann_json"]),
}
RIVAL_TARGETS = {
    "inja": "footprint_inja",
    "minja": "footprint_minja",
    "llama.cpp common/jinja": "footprint_llama",
    "jinja.cpp": "footprint_jinjacpp",
}
# Mandatory SBOM components that are data tables, not code someone has to ship or build
DATA_COMPONENTS = ("Unicode Character Database", "HTML5 named character references")


def run(cmd, **kw):
    kw.setdefault("check", True)
    kw.setdefault("text", True)
    return subprocess.run(cmd, **kw)


def cmake_configure(src, build, extra, build_type="Release"):
    cmd = ["cmake", "-S", str(src), "-B", str(build), "-G", "Ninja", f"-DCMAKE_BUILD_TYPE={build_type}"]
    init = os.environ.get("JINJA2CPP_CMAKE_INIT")
    if init:
        cmd += ["-C", init]
    cmd += extra
    run(cmd, stdout=subprocess.DEVNULL)


def find_file(build, name):
    for p in sorted(Path(build).rglob(name)):
        if p.is_file() and not p.is_symlink():
            return p
    raise SystemExit(f"{name} not found under {build}")


def stripped_size(path):
    with tempfile.TemporaryDirectory() as d:
        copy = Path(d) / path.name
        shutil.copy2(path, copy)
        run(["strip"] + (["-x"] if platform.system() == "Darwin" else ["-s"]) + [str(copy)])
        return copy.stat().st_size


def build_clean(build, target, jobs):
    """Seconds of a build of `target` after cleaning it and everything it depends on."""
    build = Path(build)
    env = dict(os.environ, CCACHE_DISABLE="1")
    # ninja cleans a rule's outputs, not a target's dependencies: take the outputs from the commands
    # that build the target (-o of a compile or a link, the `rm -f` before an archive)
    commands = run(["ninja", "-C", str(build), "-t", "commands", target], stdout=subprocess.PIPE).stdout
    for out in set(re.findall(r" -o (\S+)", commands)) | set(re.findall(r"rm -f (\S+)", commands)):
        path = build / out
        if path.is_file() or path.is_symlink():
            path.unlink()
    t0 = time.monotonic()
    run(["ninja", "-C", str(build), f"-j{jobs}", target], env=env, stdout=subprocess.DEVNULL)
    return time.monotonic() - t0


def header_stats(build, target):
    """(count, KiB) of the non-system headers of the program's hello translation unit."""
    objs = [p for p in Path(build).rglob("*.o") if f"{target}.dir" in p.as_posix()]
    if not objs:
        raise SystemExit(f"no object file of {target} under {build}")
    out = run(["ninja", "-C", str(build), "-t", "deps", str(objs[0].relative_to(build))],
              stdout=subprocess.PIPE).stdout
    headers = []
    for line in out.splitlines()[1:]:
        p = line.strip()
        if not p or p.endswith(".cpp") or p.startswith("/usr/") or p.startswith("/opt/"):
            continue
        p = os.path.normpath(os.path.join(build, p))
        if p.startswith(("/usr/", "/opt/")) or not os.path.isfile(p):
            continue
        headers.append(p)
    return len(headers), sum(os.path.getsize(p) for p in headers) / 1024


def measure(build, target, baseline_target, jobs, shared=False):
    seconds = build_clean(build, target, jobs)
    run(["ninja", "-C", str(build), baseline_target], stdout=subprocess.DEVNULL)
    exe = stripped_size(find_file(build, target))
    base = stripped_size(find_file(build, baseline_target))
    lib = 0
    if shared:
        lib = stripped_size(max((p for p in Path(build).rglob("libjinja2cpp.so*") if p.is_file() and not p.is_symlink()),
                                key=lambda p: p.stat().st_size))
    count, kib = header_stats(build, target)
    return {
        "added_kib": (exe - base + lib) / 1024,
        "build_seconds": seconds,
        "headers": count,
        "header_kib": kib,
    }


def sbom():
    data = json.load(open(ROOT / "sbom" / "components.json"))
    return {c["id"]: c for c in data["components"]}, data["root"]["license"]


def jinja2cpp_deps(components):
    return [c["name"] for c in components.values()
            if c.get("role") == "mandatory" and not c["name"].startswith(DATA_COMPONENTS)]


def environment(build):
    """The compiler is the one CMake picked for `build` (CXX, the initial cache), not whatever `c++` is."""
    cache = (Path(build) / "CMakeCache.txt").read_text()
    compiler = re.search(r"^CMAKE_CXX_COMPILER:\w+=(.+)$", cache, re.M).group(1)
    cxx = run([compiler, "--version"], stdout=subprocess.PIPE).stdout.splitlines()[0]
    commit = run(["git", "-C", str(ROOT), "rev-parse", "--short", "HEAD"], stdout=subprocess.PIPE).stdout.strip()
    return {"compiler": cxx, "machine": platform.machine(), "system": platform.platform(), "commit": commit}


def table(rows, env, jobs, build_type):
    out = [
        "| Engine | Added to a program (KiB, stripped) | Clean build (s) | Headers (count, KiB) | Third-party code | License |",
        "|---|---:|---:|---:|---|---|",
    ]
    for r in rows:
        out.append(
            f"| {r['name']} | {r['added_kib']:.0f} | {r['build_seconds']:.0f} | "
            f"{r['headers']}, {r['header_kib']:.0f} | {r['deps_text']} | {r['license']} |")
    out += ["", f"{env['compiler']} on {env['system']} ({env['machine']}), {build_type} with -ffunction-sections and "
            f"--gc-sections, `-j{jobs}`, ccache off, Jinja2C++ commit {env['commit']}. Size is the stripped hello "
            "world minus the stripped empty program; build time includes the libraries the program needs; "
            "headers are the non-system files one translation unit includes."]
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--work", default=str(ROOT / "build-footprint"), help="directory for the build trees")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    ap.add_argument("--out", help="write the markdown table here")
    ap.add_argument("--json", help="write the numbers here")
    ap.add_argument("--only", nargs="*", help="rows to measure (default all): "
                    "static shared trimmed " + " ".join(f'"{n}"' for n in RIVALS))
    ap.add_argument("--build-type", default="Release", help="CMAKE_BUILD_TYPE of every tree (MinSizeRel: -Os)")
    ap.add_argument("--cxx-flags", default="", help="extra flags for every build (CMAKE_CXX_FLAGS)")
    args = ap.parse_args()

    work = Path(args.work) / args.build_type
    work.mkdir(parents=True, exist_ok=True)
    components, own_license = sbom()
    wanted = set(args.only) if args.only else None
    pick = lambda n: wanted is None or n in wanted
    flags = [f"-DCMAKE_CXX_FLAGS={args.cxx_flags}"] if args.cxx_flags else []
    env = None
    rows = []
    mine = ", ".join(jinja2cpp_deps(components))
    
    standalone = {
        "Jinja2C++ static": ("static", []),
        "Jinja2C++ shared": ("shared", ["-DJINJA2CPP_BUILD_SHARED=ON"]),
        "Jinja2C++ trimmed (no Unicode names, no chat preset)": (
            "trimmed", ["-DJINJA2CPP_WITH_UNICODE_NAMES=OFF", "-DJINJA2CPP_WITH_CHAT_TEMPLATES=OFF"]),
    }
    for name, (key, extra) in standalone.items():
        if not pick(key):
            continue
        build = work / key
        cmake_configure(ROOT / "bench" / "footprint", build, flags + extra, args.build_type)
        m = measure(build, "footprint_jinja2cpp", "footprint_baseline", args.jobs, shared=key == "shared")
        env = env or environment(build)
        rows.append(dict(name=name, deps_text=mine, license=own_license, deps=mine.split(", "), **m))

    if any(pick(n) for n in RIVALS):
        build = work / "rivals"
        cmake_configure(ROOT, build, flags + ["-DJINJA2CPP_BUILD_TESTS=ON", "-DJINJA2CPP_BUILD_BENCHMARKS=ON",
                                              "-DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON"],
                        args.build_type)
        env = env or environment(build)
        for name, (sbom_id, deps) in RIVALS.items():
            if not pick(name):
                continue
            m = measure(build, RIVAL_TARGETS[name], "footprint_baseline", args.jobs)
            cid = next(i for i, c in components.items() if c["name"] == sbom_id)
            rows.append(dict(name=name, deps_text=", ".join(deps), license=components[cid]["license"],
                             deps=deps, **m))

    text = table(rows, env, args.jobs, args.build_type)
    print(text)
    if args.out:
        Path(args.out).write_text(text + "\n")
    if args.json:
        Path(args.json).write_text(json.dumps({"environment": env, "rows": rows}, indent=2) + "\n")


if __name__ == "__main__":
    sys.exit(main())
