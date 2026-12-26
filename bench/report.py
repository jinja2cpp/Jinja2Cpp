#!/usr/bin/env python3
"""Generate docs/comparison.md: Jinja2C++ against Python Jinja2 and the other template engines.

The page is built from the outputs of four commands, so every number in it can be rerun:

  run.py --out results.json         Load and Render per case and engine (speed)
  parity_matrix.py --out parity.json  cases per area rendered as Python Jinja2 renders them
  robustness/run.py --out counts.json crashes, hangs and memory outcomes per engine
  injection_probe > injection.txt   special tokens that leak out of user text (chat templates)

  python3 bench/report.py --bench results.json [--parity parity.json] [--robustness counts.json]
                          [--injection injection.txt] [--out docs/comparison.md]

Every input but --bench is optional; a section whose input is missing says so instead of
disappearing. Versions and the pinned commits of the engines are read from bench/CMakeLists.txt,
bench/rust/Cargo.lock and test/parity/requirements.txt, the commit from git. The page ends with
the commands that reproduce it. Nothing is rounded in a rival's favour or ours: a ratio is
printed as measured, the cases where a rival is faster are listed in their own section, and a
case an engine cannot render as Python Jinja2 does is left out of its column rather than timed
(bench/run.py checks the output of every engine before it times it).

docs/tasks/0246. Release gate G13 (docs/release-2.0.md).
"""
import argparse
import datetime
import json
import math
import pathlib
import re
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent

# Display names, in column order; the keys are the names run.py and the drivers use
SPEED_ENGINES = [("inja", "inja"), ("minja", "minja"), ("minijinja", "MiniJinja"), ("tera", "Tera")]
ROBUSTNESS_ENGINES = [("jinja2cpp", "Jinja2C++"), ("inja", "inja"), ("minja", "minja"),
                      ("llama", "llama.cpp engine"), ("jinjacpp", "jinja.cpp")]
PARITY_ENGINES = ROBUSTNESS_ENGINES
OUTCOMES = ["accepted", "rejected", "crash", "hang", "memory"]


def fmt_ns(ns):
    for unit, scale in (("s", 1e9), ("ms", 1e6), ("µs", 1e3)):
        if ns >= scale:
            return f"{ns / scale:.3g} {unit}"
    return f"{ns:.3g} ns"


def geomean(values):
    return math.exp(sum(math.log(v) for v in values) / len(values)) if values else None


def git(*args):
    try:
        return subprocess.run(["git", "-C", str(ROOT), *args], check=True, stdout=subprocess.PIPE,
                              stderr=subprocess.DEVNULL, text=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return ""


def pinned_versions():
    """{display name: version text} of the engines, from the files that pin them."""
    versions = {}
    cmake = (HERE / "CMakeLists.txt").read_text(encoding="utf-8")
    labels = {"inja": "inja", "minja": "minja (ochafik/minja)", "llamacpp": "llama.cpp engine (common/jinja)",
              "jinjacpp": "jinja.cpp"}
    for name, commit, note in re.findall(r"FetchContent_Declare\((\w+)[^)]*?GIT_TAG\s+(\w+)\s*#\s*([^\n]+)", cmake):
        if name in labels:
            versions[labels[name]] = f"{note.strip()} ({commit[:9]})"
    lock = (HERE / "rust" / "Cargo.lock").read_text(encoding="utf-8")
    for crate, label in (("minijinja", "MiniJinja"), ("tera", "Tera")):
        found = re.search(rf'name = "{crate}"\nversion = "([^"]+)"', lock)
        if found:
            versions[label] = found.group(1)
    requirements = (ROOT / "test" / "parity" / "requirements.txt").read_text(encoding="utf-8")
    found = re.search(r"^jinja2==(\S+)", requirements, re.M)
    if found:
        versions["Python Jinja2"] = found.group(1)
    return versions


def split_name(name):
    kind, case = name.split("/", 1)
    return kind, case


def speed_sections(results, out):
    cpp, cv, py = results["cpp"], results.get("cpp_cv", {}), results.get("python", {})
    engines = results.get("engines", {})
    module = results.get("python_module", {})
    columns = [(key, label) for key, label in SPEED_ENGINES if key in engines]
    cases = sorted({split_name(n)[1] for n in cpp})

    out.append("## Speed\n")
    out.append("Each cell is how many times faster Jinja2C++ is than the engine on that case "
               "(engine time divided by Jinja2C++ time): above 1.00 Jinja2C++ is faster, below 1.00 the "
               "engine is. **Load** is parsing and compiling the template; **Render** is rendering it "
               "once the template is loaded. A blank cell is a case that engine cannot render as Python "
               "Jinja2 does (a different dialect, a missing feature, or different output), so it is not timed. "
               "The first column is Jinja2C++'s own median CPU time and its coefficient of variation over the "
               "repetitions, the noise to read the ratios against. These are wall-clock CPU times of one run on "
               "one machine; runs of the same build differ by 5-15% on shared hardware, so a ratio within about "
               "10% of 1.00 is a tie. The project's own performance gate counts instructions instead "
               "(`bench/count.py`, `bench/README.md`).\n")
    summary = []
    for kind in ("Render", "Load"):
        out.append(f"### {kind}\n")
        head = "| Case | Jinja2C++ | CV | Python Jinja2 |" + "".join(f" {label} |" for _, label in columns)
        if module:
            head += " jinja2cpp (Python module) |"
        out.append(head)
        out.append("|---|---:|---:|---:|" + "---:|" * len(columns) + ("---:|" if module else ""))
        ratios = {key: [] for key, _ in columns}
        py_ratios = []
        for case in cases:
            name = f"{kind}/{case}"
            if name not in cpp:
                continue
            row = f"| {case} | {fmt_ns(cpp[name])} | {cv.get(name, 0) * 100:.0f}% |"
            if name in py:
                py_ratios.append(py[name] / cpp[name])
                row += f" {py[name] / cpp[name]:.2f}x |"
            else:
                row += " |"
            for key, _ in columns:
                t = engines[key].get(name)
                if t:
                    ratios[key].append((case, t / cpp[name]))
                    row += f" {t / cpp[name]:.2f}x |"
                else:
                    row += " |"
            if module:
                t = module.get(name)
                row += f" {py[name] / t:.2f}x |" if t and name in py else " |"
            out.append(row)
        geo = "| **geometric mean** | | |"
        geo += f" {geomean(py_ratios):.2f}x |" if py_ratios else " |"
        for key, _ in columns:
            values = [r for _, r in ratios[key]]
            geo += f" {geomean(values):.2f}x |" if values else " |"
        if module:
            geo += " |"
        out.append(geo)
        out.append("")
        summary.append((kind, py_ratios, ratios))
    out.append("The Python module column is how many times faster the `jinja2cpp` Python module is than "
               "Python Jinja2 on the same case, including the cost of crossing from Python.\n"
               if module else "")
    return columns, summary


def rival_wins(results, columns, out):
    cpp, cv, py = results["cpp"], results.get("cpp_cv", {}), results.get("python", {})
    engines = results.get("engines", {})
    rows = []
    for key, label in columns:
        for name, t in sorted(engines[key].items()):
            if name in cpp and t < cpp[name]:
                kind, case = split_name(name)
                rows.append((label, kind, case, cpp[name] / t, cv.get(name, 0)))
    for name, t in sorted(py.items()):
        if name in cpp and t < cpp[name]:
            kind, case = split_name(name)
            rows.append(("Python Jinja2", kind, case, cpp[name] / t, cv.get(name, 0)))
    out.append("## Where another engine is faster\n")
    if not rows:
        out.append("On this run no engine is faster than Jinja2C++ on any case it renders correctly.\n")
        return rows
    out.append("Every case and engine in this run where the engine's median time is below Jinja2C++'s. "
               "*Advantage* is how many times faster the engine is. A difference smaller than the CV of "
               "Jinja2C++'s own repetitions is within the noise.\n")
    out.append("| Engine | Phase | Case | Advantage | Jinja2C++ CV |")
    out.append("|---|---|---|---:|---:|")
    for label, kind, case, adv, noise in sorted(rows, key=lambda r: (-r[3], r[0], r[2])):
        out.append(f"| {label} | {kind} | {case} | {adv:.2f}x | {noise * 100:.0f}% |")
    out.append("")
    return rows


def parity_section(parity, out):
    out.append("## Feature parity with Python Jinja2\n")
    if not parity:
        out.append("*No parity matrix was given to the generator (`--parity`).*\n")
        return
    engines = [(k, label) for k, label in PARITY_ENGINES if k in parity["engines"]]
    total = parity["cases"]
    out.append(f"The {total} cases of the parity corpus (`test/parity/cases/`) that use the default environment and "
               "need no loader files, each rendered by Python Jinja2 and by the engine. A case counts for an engine "
               "when its output is exactly Python's, or when Python fails and the engine reports an error too. A "
               "crash, a hang or a memory blow-up never counts. The corpus is written against Python Jinja2, so "
               "it measures how closely an engine follows Jinja2, not how good its own dialect is: inja has its own "
               "syntax and is not trying to be Jinja2. The cases that need an environment option or loader files "
               "(about a third of the corpus) are in `docs/parity.md` for Jinja2C++ only. The cases Jinja2C++ does not "
               "match are its recorded divergences (`test/parity/divergences/`), each with a reason and an owning "
               "task.\n")
    out.append("| Area | Cases |" + "".join(f" {label} |" for _, label in engines))
    out.append("|---|---:|" + "---:|" * len(engines))
    for area, n in parity["areas"].items():
        row = f"| {area} | {n} |"
        for key, _ in engines:
            row += f" {parity['engines'][key]['matching'].get(area, 0)} |"
        out.append(row)
    row = f"| **all** | **{total}** |"
    for key, _ in engines:
        have = parity["engines"][key]["total"]
        row += f" **{have}** ({have / total * 100:.1f}%) |"
    out.append(row)
    out.append("")


def robustness_section(robustness, injection, out):
    out.append("## Robustness\n")
    if not robustness:
        out.append("*No robustness counts were given to the generator (`--robustness`).*\n")
    else:
        total = sum(robustness["inputs"].values())
        out.append(f"{total} inputs (the fuzz regressions, the parity corpus and the chat templates with their "
                   f"conversations) replayed through each engine built with AddressSanitizer, under a "
                   f"{robustness['memory_mb']} MiB memory cap and {robustness['deadline_s']:g} s per input. "
                   "*Rejected* and *accepted* are not grades: an engine that accepts almost everything is not "
                   "more correct. A crash is a signal, a sanitizer report or an abort (a stack overflow counts); "
                   "a hang ran past the time cap; a memory blow-up hit the cap or `bad_alloc`. Only counts are "
                   "published, never an input that takes an engine down. The inputs are Jinja2C++'s own corpus, "
                   "so a rival's counts are a floor on what a template author or an attacker can do, not a "
                   "ranking. MiniJinja and Tera are Rust and are not in this table.\n")
        out.append("| Engine | Accepted | Rejected | Crashes | Hangs | Memory blow-ups |")
        out.append("|---|---:|---:|---:|---:|---:|")
        for key, label in ROBUSTNESS_ENGINES:
            per_set = robustness["engines"].get(key)
            if not per_set:
                continue
            sums = {o: sum(s[o] for s in per_set.values()) for o in OUTCOMES}
            out.append(f"| {label} | {sums['accepted']} | {sums['rejected']} | {sums['crash']} | "
                       f"{sums['hang']} | {sums['memory']} |")
        out.append("")
    out.append("### Special-token injection through chat templates\n")
    if not injection:
        out.append("*No injection probe output was given to the generator (`--injection`).*\n")
        return
    out.append("A chat server renders text from users into a prompt, and that text may hold a model's special "
               "token (`<|im_start|>`). `injection_probe` renders each chat template with each conversation, "
               "then again with 15 special tokens appended to every message, and counts the tokens the "
               "injection added to the output. Jinja2C++ breaks the tokens that come from a value "
               "(prompt autoescape); llama.cpp marks them and relies on the server to tokenize the marked text "
               "as plain text, so a token that lands in marked text is not a leak but one outside it is.\n")
    out.append("```text")
    out.append(injection.strip())
    out.append("```\n")


def how_to_rerun(out):
    out.append("## Reproduce\n")
    out.append("From the repository root, with CMake, Ninja, a C++17 compiler, Python 3 with `jinja2==3.1.6` and "
               "`markupsafe` (`test/parity/requirements.txt`) and, for MiniJinja and Tera, `cargo`:\n")
    out.append("```bash")
    out.append("cmake -S . -B build-rel -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_BENCHMARKS=ON \\")
    out.append("  -DJINJA2CPP_BENCH_WITH_OTHER_ENGINES=ON -DJINJA2CPP_BENCH_WITH_RUST_ENGINES=ON")
    out.append("cmake --build build-rel --parallel")
    out.append("python3 bench/run.py --bench build-rel/bench/jinja2cpp_bench \\")
    out.append("  --engines build-rel/bench/engines_bench --engines build-rel/bench/rust/release/rust_engines_bench \\")
    out.append("  --out results.json   # add --python-module (module on PYTHONPATH) for its column")
    out.append("python3 bench/parity_matrix.py --driver build-rel/bench/robustness/robustness_driver --out parity.json")
    out.append("# robustness needs AddressSanitizer: the build of bench/README.md \"Robustness column\"")
    out.append("python3 bench/robustness/run.py --driver build-asan/bench/robustness/robustness_driver --out counts.json")
    out.append("build-rel/bench/robustness/injection_probe > injection.txt")
    out.append("python3 bench/report.py --bench results.json --parity parity.json --robustness counts.json \\")
    out.append("  --injection injection.txt --out docs/comparison.md")
    out.append("```\n")
    out.append("`bench/README.md` has the details of each step: the cases and where each came from, how the noise is "
               "kept down, and the instruction-count method (`bench/count.py`) that the project's own performance "
               "gate uses instead of wall-clock time.\n")


def headline(results, summary, columns, parity, robustness, out):
    out.append("## Summary\n")
    bullets = []
    for kind, py_ratios, ratios in summary:
        if py_ratios:
            faster = sum(1 for r in py_ratios if r > 1)
            bullets.append(f"**{kind} vs Python Jinja2:** Jinja2C++ is faster on {faster} of {len(py_ratios)} cases, "
                           f"{geomean(py_ratios):.2f}x on the geometric mean.")
        for key, label in columns:
            values = [r for _, r in ratios[key]]
            if values:
                faster = sum(1 for r in values if r > 1)
                bullets.append(f"**{kind} vs {label}:** faster on {faster} of {len(values)} cases both render "
                               f"identically to Python Jinja2, {geomean(values):.2f}x on the geometric mean.")
    if parity:
        mine = parity["engines"].get("jinja2cpp", {}).get("total")
        if mine is not None:
            others = ", ".join(f"{label} {parity['engines'][k]['total']}" for k, label in PARITY_ENGINES
                               if k != "jinja2cpp" and k in parity["engines"])
            bullets.append(f"**Parity with Python Jinja2:** Jinja2C++ renders {mine} of {parity['cases']} corpus "
                           f"cases identically ({others}).")
    if robustness:
        mine = robustness["engines"].get("jinja2cpp")
        if mine:
            bad = sum(s[o] for s in mine.values() for o in ("crash", "hang", "memory"))
            bullets.append(f"**Robustness:** {bad} crashes, hangs or memory blow-ups for Jinja2C++ on "
                           f"{sum(robustness['inputs'].values())} inputs.")
    out.extend(f"- {b}" for b in bullets)
    out.append("")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bench", required=True, type=pathlib.Path, help="results.json of bench/run.py --out")
    ap.add_argument("--parity", type=pathlib.Path, help="parity.json of bench/parity_matrix.py --out")
    ap.add_argument("--robustness", type=pathlib.Path, help="counts.json of bench/robustness/run.py --out")
    ap.add_argument("--injection", type=pathlib.Path, help="the output of injection_probe")
    ap.add_argument("--commit", default="", help="commit the numbers were measured on (default: git HEAD)")
    ap.add_argument("--date", default="", help="date of the run, YYYY-MM-DD (default: today)")
    ap.add_argument("--out", type=pathlib.Path)
    args = ap.parse_args()

    results = json.loads(args.bench.read_text(encoding="utf-8"))
    parity = json.loads(args.parity.read_text(encoding="utf-8")) if args.parity else None
    robustness = json.loads(args.robustness.read_text(encoding="utf-8")) if args.robustness else None
    injection = args.injection.read_text(encoding="utf-8") if args.injection else ""
    commit = args.commit or git("rev-parse", "--short=9", "HEAD") or "unknown"
    date = args.date or datetime.date.today().isoformat()
    ctx = results.get("cpp_context", {})

    out = ["<!-- Generated by bench/report.py from bench/run.py, bench/parity_matrix.py and "
           "bench/robustness/run.py output. Do not edit by hand: regenerate it (see Reproduce). -->",
           "# Jinja2C++ compared with other template engines\n",
           f"Measured {date} on commit `{commit}`. "
           f"{ctx.get('num_cpus', '?')} CPUs at {ctx.get('mhz_per_cpu', '?')} MHz, "
           f"{ctx.get('library_build_type', 'release')} build of Jinja2C++.\n",
           "This page is generated, not written: the tables are the output of the commands under "
           "[Reproduce](#reproduce), and a release regenerates it. It lists where Jinja2C++ is behind "
           "as well as where it is ahead, and it compares only what can be compared: a case an engine "
           "cannot render as Python Jinja2 does is left out of its column instead of being timed.\n"]
    speed = []
    columns, summary = speed_sections(results, speed)
    wins = []
    rival_wins(results, columns, wins)
    parity_out = []
    parity_section(parity, parity_out)
    robust = []
    robustness_section(robustness, injection, robust)
    head = []
    headline(results, summary, columns, parity, robustness, head)
    sections = head + speed + wins + parity_out + robust

    out.extend(sections)
    out.append("## Engines and versions\n")
    out.append("| Engine | Version |")
    out.append("|---|---|")
    out.append(f"| Jinja2C++ | commit `{commit}` |")
    for label, version in pinned_versions().items():
        out.append(f"| {label} | {version} |")
    out.append("")
    out.append("Each engine runs at the version above, built and configured as its own documentation describes "
               "(`bench/CMakeLists.txt`, `bench/rust/Cargo.toml`). Python Jinja2 and the Python module are timed "
               "by the same harness (`bench/python_bench.py`, `python/bench/bench_module.py`). Where a rival is "
               "told to render with different settings than its default (the chat-template cases drop the HTML "
               "escapes of `tojson`, as Hugging Face's environment does), `bench/run.py` says so in its source.\n")
    how_to_rerun(out)
    text = "\n".join(out).rstrip() + "\n"
    if args.out:
        args.out.write_text(text, encoding="utf-8")
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
