#!/usr/bin/env python3
"""Run the benchmark suite with both engines and print a comparison table.

  1. Checks that jinja2cpp_bench and Python Jinja2 render every case to the same text
     (a benchmark that does different work on the two sides compares nothing).
  2. Runs jinja2cpp_bench (median of --repetitions) and bench/python_bench.py.
  3. Prints a Markdown table: Jinja2Cpp time, Python Jinja2 time, and the speedup
     (Python / C++; above 1 means Jinja2Cpp is faster). With --baseline, adds the
     change against an earlier results file and exits with 2 when a benchmark got
     slower than --threshold.
  4. With --python-module, also times every case through the Python module jinja2cpp
     (python/bench/bench_module.py --bench-json; the module must be importable, e.g.
     PYTHONPATH=build-py-rel/python) and adds the `jinja2cpp (Python)` column: its time and
     how many times faster than Python Jinja2 it is, so the cost of crossing from Python
     shows next to both engines (docs/tasks/0355, 0246).
  5. With --engines build-rel/bench/engines_bench (-DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON),
     also runs inja and minja on every case where their output matches Python Jinja2's,
     and adds a column per engine: its time and how many times faster Jinja2Cpp is.
     --engines repeats: build-rel/bench/rust_engines_bench (-DJINJA2CPP_BENCH_WITH_RUST_ENGINES=ON)
     adds MiniJinja and Tera the same way.

Usage: run.py --bench build-rel/bench/jinja2cpp_bench [--out results.json]
              [--baseline old.json] [--threshold 0.10] [--repetitions 5] [--no-python]
              [--python-module] [--engines build-rel/bench/engines_bench] [--engines build-rel/bench/rust_engines_bench]
"""
import argparse
import json
import pathlib
import re
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent


def check_outputs(bench, cases_dir):
    with tempfile.TemporaryDirectory() as tmp:
        cpp_dir, py_dir = pathlib.Path(tmp, "cpp"), pathlib.Path(tmp, "py")
        subprocess.run([bench, f"--cases-dir={cases_dir}", f"--dump-dir={cpp_dir}"], check=True)
        subprocess.run([sys.executable, HERE / "python_bench.py", "--cases-dir", cases_dir,
                        "--dump-dir", py_dir], check=True)
        bad = [p.stem for p in sorted(py_dir.glob("*.txt"))
               if not (cpp_dir / p.name).exists() or (cpp_dir / p.name).read_bytes() != p.read_bytes()]
    return bad


# Jinja2's tojson escapes <, >, & and ' for HTML; Hugging Face's chat environments, and
# minja with them, do not. The rest of the work is the same, so other engines are compared
# with these escapes undone.
HTML_JSON_ESCAPES = {"\\u003c": "<", "\\u003e": ">", "\\u0026": "&", "\\u0027": "'"}


def engine_cases(engines, cases_dir):
    """{engine: [case, ...]} of the cases each other engine renders as Python Jinja2 does."""
    with tempfile.TemporaryDirectory() as tmp:
        eng_dir, py_dir = pathlib.Path(tmp, "engines"), pathlib.Path(tmp, "py")
        for binary in engines:
            subprocess.run([binary, f"--cases-dir={cases_dir}", f"--dump-dir={eng_dir}"], check=True)
        subprocess.run([sys.executable, HERE / "python_bench.py", "--cases-dir", cases_dir,
                        "--dump-dir", py_dir], check=True)
        result = {}
        for engine in sorted(p for p in eng_dir.iterdir() if p.is_dir()):
            same = []
            for expected in sorted(py_dir.glob("*.txt")):
                got = engine / expected.name
                if not got.exists():
                    continue
                want = expected.read_text(encoding="utf-8")
                for escaped, plain in HTML_JSON_ESCAPES.items():
                    want = want.replace(escaped, plain)
                if got.read_text(encoding="utf-8") == want:
                    same.append(expected.stem)
            result[engine.name] = same
    return result


def cpu_model():
    """The CPU's name on Linux, "" elsewhere: Google Benchmark's context has only its frequency"""
    info = pathlib.Path("/proc/cpuinfo")
    found = re.search(r"^model name\s*:\s*(.+)$", info.read_text(encoding="utf-8"), re.M) if info.exists() else None
    return found.group(1).strip() if found else ""


def run_cpp(bench, cases_dir, repetitions, min_time, bench_filter):
    with tempfile.NamedTemporaryFile(suffix=".json") as out:
        cmd = [bench, f"--cases-dir={cases_dir}", f"--benchmark_out={out.name}",
               "--benchmark_out_format=json", f"--benchmark_min_time={min_time}s",
               f"--benchmark_repetitions={repetitions}", "--benchmark_report_aggregates_only=true"]
        if bench_filter:
            cmd.append(f"--benchmark_filter={bench_filter}")
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
        text = pathlib.Path(out.name).read_text(encoding="utf-8")
    if not text:  # no benchmark of this binary matches the filter
        return {}, {}, {}
    data = json.loads(text)
    times, cv = {}, {}
    for b in data["benchmarks"]:
        name = b.get("run_name", b["name"])
        if b.get("aggregate_name") == "median" or (repetitions == 1 and b.get("run_type") == "iteration"):
            times[name] = b["cpu_time"]
        elif b.get("aggregate_name") == "cv":
            cv[name] = b["cpu_time"]
    return data["context"], times, cv


def run_python(cases_dir, min_time, bench_filter):
    cmd = [sys.executable, HERE / "python_bench.py", "--cases-dir", cases_dir, "--min-time", str(min_time)]
    if bench_filter:
        cmd += ["--filter", bench_filter]
    data = json.loads(subprocess.run(cmd, check=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                     text=True).stdout)
    return data["context"], {b["name"]: b["cpu_time"] for b in data["benchmarks"]}


def run_module(cases_dir, min_time, bench_filter):
    """The Python module's times, as run_python gives Jinja2's (python/bench/bench_module.py)."""
    cmd = [sys.executable, HERE.parent / "python" / "bench" / "bench_module.py", "--bench-json",
           "--cases-dir", cases_dir, "--min-time", str(min_time)]
    if bench_filter:
        cmd += ["--filter", bench_filter]
    data = json.loads(subprocess.run(cmd, check=True, stdout=subprocess.PIPE, text=True).stdout)
    return data["context"], {b["name"]: b["cpu_time"] for b in data["benchmarks"]}


def fmt_ns(ns):
    for unit, scale in (("s", 1e9), ("ms", 1e6), ("µs", 1e3)):
        if ns >= scale:
            return f"{ns / scale:.3g} {unit}"
    return f"{ns:.3g} ns"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bench", required=True, type=pathlib.Path)
    ap.add_argument("--cases-dir", type=pathlib.Path, default=HERE / "cases")
    ap.add_argument("--out", type=pathlib.Path)
    ap.add_argument("--baseline", type=pathlib.Path)
    ap.add_argument("--threshold", type=float, default=0.10)
    ap.add_argument("--repetitions", type=int, default=5)
    ap.add_argument("--min-time", type=float, default=0.2)
    ap.add_argument("--filter", default="")
    ap.add_argument("--no-python", action="store_true")
    ap.add_argument("--python-module", action="store_true",
                    help="add the jinja2cpp (Python) column: the cases through the Python module")
    ap.add_argument("--engines", type=pathlib.Path, action="append", default=[],
                    help="engines_bench (inja, minja) or rust_engines_bench (MiniJinja, Tera); repeatable")
    args = ap.parse_args()
    if (args.engines or args.python_module) and args.no_python:
        print("--engines and --python-module need Python Jinja2 to check the output", file=sys.stderr)
        return 1

    bad = [] if args.no_python else check_outputs(args.bench, args.cases_dir)
    if bad:
        print(f"output differs between the engines for: {', '.join(bad)}", file=sys.stderr)
        return 1

    cpp_ctx, cpp, cv = run_cpp(args.bench, args.cases_dir, args.repetitions, args.min_time, args.filter)
    cpp_ctx["cpu"] = cpu_model()
    py_ctx, py = ({}, {}) if args.no_python else run_python(args.cases_dir, args.min_time, args.filter)
    module_ctx, module = run_module(args.cases_dir, args.min_time, args.filter) if args.python_module else ({}, {})
    base = json.load(open(args.baseline))["cpp"] if args.baseline else {}
    supported, others = {}, {}
    if args.engines:
        supported = engine_cases(args.engines, args.cases_dir)
        names = [f"{e}/(Load|Render)/{c}" for e, cases in supported.items() for c in cases]
        for binary in args.engines if names else []:
            _, times, _ = run_cpp(binary, args.cases_dir, args.repetitions, args.min_time,
                                  f"^({'|'.join(names)})$")
            for name, t in times.items():
                engine, bench = name.split("/", 1)
                if not args.filter or re.search(args.filter, bench):
                    others.setdefault(engine, {})[bench] = t

    header = "| Benchmark | Jinja2Cpp | CV | Python Jinja2 | Speedup |"
    rule = "|---|---:|---:|---:|---:|"
    if base:
        header += " vs baseline |"
        rule += "---:|"
    if args.python_module:
        header += " jinja2cpp (Python) |"
        rule += "---:|"
    for engine in supported:
        header += f" {engine} |"
        rule += "---:|"
    print(header)
    print(rule)
    regressions = []
    for name in sorted(cpp, key=lambda n: (n.split("/", 1)[1], n)):
        row = f"| {name} | {fmt_ns(cpp[name])} | {cv.get(name, 0) * 100:.1f}% |"
        row += f" {fmt_ns(py[name])} | {py[name] / cpp[name]:.2f}x |" if name in py else " | |"
        if base:
            if name in base:
                change = cpp[name] / base[name] - 1
                row += f" {change * 100:+.1f}% |"
                if change > args.threshold:
                    regressions.append((name, change))
            else:
                row += " new |"
        if args.python_module:
            t = module.get(name)
            row += f" {fmt_ns(t)} ({py[name] / t:.2f}x) |" if t and name in py else (f" {fmt_ns(t)} |" if t else " |")
        for engine in supported:
            t = others.get(engine, {}).get(name)
            row += f" {fmt_ns(t)} ({t / cpp[name]:.2f}x) |" if t else " |"
        print(row)

    if args.out:
        json.dump({"cpp_context": cpp_ctx, "python_context": py_ctx, "cpp": cpp, "cpp_cv": cv, "python": py,
                   "engines": others, "python_module_context": module_ctx, "python_module": module},
                  open(args.out, "w"), indent=1)
    if regressions:
        print(f"\nslower than baseline by more than {args.threshold * 100:.0f}%:", file=sys.stderr)
        for name, change in regressions:
            print(f"  {name}: {change * 100:+.1f}%", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
