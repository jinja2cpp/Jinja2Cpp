#!/usr/bin/env python3
"""Run one shard of bench/run.py and print it as Bencher Metric Format JSON.

A shared bare-metal runner limits the length of a job, so the cases are dealt over `--shards`
jobs. Every engine runs a case in the same job, so a ratio never mixes two machines. Each
benchmark is printed as `<phase>/<case>/<engine>` with its `latency` in ns; Jinja2Cpp's also
has the `cv` of its repetitions, and the others `speedup`, the engine's time divided by
Jinja2Cpp's (above 1 means Jinja2Cpp is faster). merge.py joins the shards again.

Usage: shard.py --shard 1 --shards 5 --bin DIR [arguments for run.py, such as --python-module]
"""
import argparse
import json
import pathlib
import platform
import subprocess
import sys
import tempfile

BENCH = pathlib.Path(__file__).resolve().parent.parent
# The Python module's name among the engines
MODULE = "jinja2cpp-python"


def bmf(results):
    """Bencher Metric Format (version 0) of a results.json of run.py"""
    context = results["cpp_context"]
    out = {f"cpu/{context['cpu'] or 'unknown'}": {"mhz": {"value": context["mhz_per_cpu"]}, "cores": {"value": context["num_cpus"]}},
           f"python/{platform.python_version()}": {"cores": {"value": context["num_cpus"]}}}
    engines = {"python": results["python"], **results["engines"], MODULE: results["python_module"]}
    for name, ours in results["cpp"].items():
        out[f"{name}/jinja2cpp"] = {"latency": {"value": ours}, "cv": {"value": results["cpp_cv"].get(name, 0)}}
        for engine, times in engines.items():
            if name in times:
                out[f"{name}/{engine}"] = {"latency": {"value": times[name]}, "speedup": {"value": times[name] / ours}}
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--shard", type=int, required=True, help="from 1")
    ap.add_argument("--shards", type=int, required=True)
    ap.add_argument("--bin", type=pathlib.Path, required=True, help="directory with the three benchmark programs")
    args, rest = ap.parse_known_args()
    if not 1 <= args.shard <= args.shards:
        ap.error("--shard is from 1 to --shards")

    cases = sorted(p for p in (BENCH / "cases").iterdir() if p.is_dir())
    with tempfile.TemporaryDirectory() as tmp:
        cases_dir, out = pathlib.Path(tmp, "cases"), pathlib.Path(tmp, "results.json")
        cases_dir.mkdir()
        for case in cases[args.shard - 1::args.shards]:
            (cases_dir / case.name).symlink_to(case, target_is_directory=True)
        subprocess.run([sys.executable, BENCH / "run.py", "--bench", args.bin / "jinja2cpp_bench",
                        "--engines", args.bin / "engines_bench", "--engines", args.bin / "rust_engines_bench",
                        "--cases-dir", cases_dir, "--filter", "^(Load|Render)/", "--out", out, *rest],
                       check=True, stdout=sys.stderr)
        results = json.loads(out.read_text(encoding="utf-8"))
    print(json.dumps(bmf(results), indent=1))


if __name__ == "__main__":
    main()
