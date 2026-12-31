#!/usr/bin/env python3
"""Generate docs/comparison.md: Jinja2Cpp against Python Jinja2 and the other template engines.

The page is built from the outputs of four commands, so every number in it can be rerun:

  run.py --out results.json         Load and Render per case and engine (speed)
  parity_matrix.py --out parity.json  cases per area rendered as Python Jinja2 renders them
  robustness/run.py --out counts.json crashes, hangs and memory outcomes per engine
  injection_probe > injection.txt   special tokens that leak out of user text (chat templates)

and of four more that are optional, because they come from other workflows (comparison.yml
downloads the artifacts of the latest successful run of each):

  jinja2cpp_bench --threads --benchmark_filter=^MT/ --benchmark_out=threads.json
                                    multi-threaded throughput of one shared template
  pytest -s python/tests/test_parity_corpus.py > module.txt
                                    the Python module's pass rate on the parity corpus
  scripts/hub_sweep.py report.json  the chat templates of the most-downloaded Hub models (hub-sweep.yml)
  footprint/run.py --json footprint.json   size, build time, dependencies and license (footprint.yml)

  python3 bench/report.py --bench results.json [--bare-metal bare-metal.json] [--parity parity.json] [--robustness counts.json]
                          [--injection injection.txt] [--threads threads.json] [--module-tests module.txt]
                          [--hub hub.json] [--footprint footprint.json] [--footprint-minsize minsize.json]
                          [--out docs/comparison.md]

Every input but --bench is optional; a section whose input is missing says so instead of
disappearing. Versions and the pinned commits of the engines are read from bench/CMakeLists.txt,
bench/rust/Cargo.lock and test/parity/requirements.txt, the commit from git. The page ends with
the commands that reproduce it. Nothing is rounded in a rival's favour or ours: a ratio is
printed as measured, the cases where a rival is faster are listed in their own section, and a
case an engine cannot render as Python Jinja2 does is left out of its column rather than timed
(bench/run.py checks the output of every engine before it times it).

With --bare-metal (bench/bencher/merge.py: the same programs on a machine without neighbours),
the summary, the headline speed tables and the list of rival wins come from that run, and the page
shows the first run's tables beside it (docs/tasks/0758).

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
ROBUSTNESS_ENGINES = [("jinja2cpp", "Jinja2Cpp"), ("inja", "inja"), ("minja", "minja"),
                      ("llama", "llama.cpp engine"), ("jinjacpp", "jinja.cpp")]
PARITY_ENGINES = ROBUSTNESS_ENGINES
# A ratio up to this far from 1.00 is a tie: runs on shared hardware differ by 5-15%
TIE = 1.10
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
    cmake = ""
    for name in ("engines/fetch.cmake", "CMakeLists.txt"):  # the pins moved to fetch.cmake (0615)
        path = HERE / name
        if path.exists():
            cmake += path.read_text(encoding="utf-8") + "\n"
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


def speed_intro(out):
    out.append("## Speed\n")
    out.append("Each cell is how many times faster Jinja2Cpp is than the engine on that case "
               "(engine time divided by Jinja2Cpp time): above 1.00 Jinja2Cpp is faster, below 1.00 the "
               "engine is. **Load** is parsing and compiling the template; **Render** is rendering it "
               "once the template is loaded. A blank cell is a case that engine cannot render as Python "
               "Jinja2 does (a different dialect, a missing feature, or different output), so it is not timed. "
               "The first column is Jinja2Cpp's own median CPU time and its coefficient of variation over the "
               "repetitions, the noise to read the ratios against. These are CPU times on the machine named; "
               "runs of the same build differ by 5-15% on shared hardware, and another CPU moves a ratio too, so a "
               "ratio within about 10% of 1.00 is a tie. The project's own performance gate counts instructions "
               "instead (`bench/count.py`, `bench/README.md`).\n")


def speed_sections(results, out, where=""):
    """The Render and Load tables of one run; `where` names its machine in the headings"""
    cpp, cv, py = results["cpp"], results.get("cpp_cv", {}), results.get("python", {})
    engines = results.get("engines", {})
    module = results.get("python_module", {})
    columns = [(key, label) for key, label in SPEED_ENGINES if key in engines]
    cases = sorted({split_name(n)[1] for n in cpp})
    summary = []
    for kind in ("Render", "Load"):
        out.append(f"### {kind}{where}\n")
        head = "| Case | Jinja2Cpp | CV | Python Jinja2 |" + "".join(f" {label} |" for _, label in columns)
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


def two_machines(runs, out):
    """The means of the same build on each machine, side by side"""
    out.append("### The same build on two machines\n")
    out.append("Both runs time the same programs with the same Python interpreter, so what differs is the "
               "hardware and its other tenants. An average that holds on both is a property of the "
               "engines; a case that changes sides is not.\n")
    for name, machine, _, _ in runs:
        out.append(f"- **{name}:** {machine}")
    out.append("")
    out.append("| Against |" + "".join(f" {name} | |" for name, *_ in runs))
    out.append("|---|" + "---:|---|" * len(runs))
    first = runs[0]
    for at, (kind, _, _) in enumerate(first[3]):
        for key, label in [("python", "Python Jinja2"), *first[2]]:
            row = f"| {kind}, {label} |"
            for _, _, _, summary in runs:
                _, py_ratios, ratios = summary[at]
                have = py_ratios if key == "python" else [r for _, r in ratios.get(key, [])]
                row += f" {geomean(have):.2f}x | {standing(have)} |" if have else " | |"
            out.append(row)
    out.append("")


def rival_wins(runs, columns, out):
    """runs: [(machine name, results.json)], the headline run first"""
    out.append("## Where another engine is faster\n")
    rows = {}
    for at, (_, results) in enumerate(runs):
        cpp = results["cpp"]
        for key, label in [("python", "Python Jinja2"), *columns]:
            times = results.get("python", {}) if key == "python" else results["engines"].get(key, {})
            for name, t in times.items():
                if name in cpp:
                    rows.setdefault((label, *split_name(name)), [None] * len(runs))[at] = cpp[name] / t
    rows = {k: v for k, v in rows.items() if any(a and a > 1 for a in v)}
    if not rows:
        out.append("No engine is faster than Jinja2Cpp on any case it renders correctly.\n")
        return
    out.append("Every case and engine where the engine's median time is below Jinja2Cpp's"
               + (" on either machine" if len(runs) > 1 else "") + ". The number is how many times faster the engine "
               "is: 1.10x or less is within the noise of a shared machine, and below 1.00x Jinja2Cpp is faster there.\n")
    out.append("| Engine | Phase | Case |" + "".join(f" {name} |" for name, _ in runs))
    out.append("|---|---|---|" + "---:|" * len(runs))
    for (label, kind, case), advantages in sorted(rows.items(), key=lambda r: (-(r[1][0] or 0), r[0])):
        out.append(f"| {label} | {kind} | {case} |" + "".join(f" {a:.2f}x |" if a else " |" for a in advantages))
    out.append("")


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
               "(about a third of the corpus) are in `docs/parity.md` for Jinja2Cpp only. The cases Jinja2Cpp does not "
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
                   "published, never an input that takes an engine down. The inputs are Jinja2Cpp's own corpus, "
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
               "injection added to the output. Jinja2Cpp breaks the tokens that come from a value "
               "(prompt autoescape); llama.cpp marks them and relies on the server to tokenize the marked text "
               "as plain text, so a token that lands in marked text is not a leak but one outside it is.\n")
    out.append("```text")
    out.append(injection.strip().replace("Jinja2C++", "Jinja2Cpp"))
    out.append("```\n")


def threads_section(threads, out):
    """Throughput of one shared template rendered from N threads (MT/Render/<case>/threads:N)."""
    out.append("## Multi-threaded throughput\n")
    if not threads:
        out.append("*No thread benchmark output was given to the generator (`--threads`).*\n")
        return
    rates = {}
    for b in threads.get("benchmarks", []):
        m = re.match(r"MT/Render/(.+?)(?:/real_time)?/threads:(\d+)(?:/real_time)?$", b.get("run_name", b["name"]))
        iteration = b.get("run_type", "iteration") == "iteration" and "aggregate_name" not in b
        if m and b.get("items_per_second") and (iteration or b.get("aggregate_name") == "median"):
            rates[(m.group(1), int(m.group(2)))] = b["items_per_second"]
    counts = sorted({n for _, n in rates})
    cases = sorted({c for c, _ in rates})
    if not rates or 1 not in counts:
        out.append("*The thread benchmark output has no `MT/Render` rows.*\n")
        return
    out.append("A server renders one loaded template from many threads. Each cell is renders per second of one "
               "shared template (`jinja2cpp_bench --threads`, real time), and the last column is how many "
               "times the one-thread rate the highest thread count reaches. Jinja2Cpp shares nothing "
               "mutable between renders (docs/api-2.0.md), so the rate should grow with the cores; a runner's "
               "virtual CPUs share cores, so read the scaling against the physical core count. The rival "
               "engines are not measured here: none of them documents rendering one template from several "
               "threads.\n")
    out.append("| Case |" + "".join(f" {n} thread{'s' if n > 1 else ''} |" for n in counts) + " Scaling at most |")
    out.append("|---|" + "---:|" * len(counts) + "---:|")
    best = []
    for case in cases:
        if (case, 1) not in rates:
            continue
        row = f"| {case} |"
        for n in counts:
            r = rates.get((case, n))
            row += f" {r:,.0f}/s |" if r else " |"
        top = max((n for n in counts if (case, n) in rates))
        scale = rates[(case, top)] / rates[(case, 1)]
        best.append(scale)
        out.append(row + f" {scale:.1f}x at {top} |")
    out.append("")
    if best:
        out.append(f"Median scaling at the highest thread count: {sorted(best)[len(best) // 2]:.1f}x "
                   f"on {counts[-1]} threads.\n")


def module_section(module_tests, out):
    """The Python module's pass rate on the parity corpus (python/tests/test_parity_corpus.py)."""
    out.append("## The Python module\n")
    if not module_tests:
        out.append("*No pytest report of the Python module was given to the generator (`--module-tests`).*\n")
        return None
    found = re.search(r"(\d+) of (\d+) cases match \(C\+\+ ParityTest: (\d+)", module_tests)
    if not found:
        out.append("*The pytest output of the Python module has no parity line.*\n")
        return None
    passed, total, cpp = (int(g) for g in found.groups())
    out.append("The `jinja2cpp` Python module is a drop-in for `jinja2` on the same C++ engine (`docs/python.md`). "
               "Its column in the speed tables above is the same cases timed through the module, so the cost of "
               "crossing from Python shows next to both engines. Its feature parity is the same corpus the "
               "C++ suite runs, rendered through the module with Python callables, finalize and the fallback in "
               "the loop (`python/tests/test_parity_corpus.py`): every case must end as the C++ suite ends it, "
               "that is, rendering as Python Jinja2 renders unless a recorded divergence lists it.\n")
    out.append(f"**{passed} of {total} corpus cases render as Python Jinja2 renders them through the module**, "
               f"{cpp} through the C++ suite; the cases that differ are listed with their tasks in "
               "`test/parity/divergences/` and `python/tests/parity/module-divergences.txt`. A case that ends "
               "differently from the C++ suite fails the test.\n")
    return passed, total


def hub_section(hub, out):
    """The Hub sweep (docs/tasks/0614): the chat templates of the most-downloaded models, against transformers."""
    out.append("## Chat templates of Hugging Face models\n")
    if not hub:
        out.append("*No Hub sweep report was given to the generator (`--hub`).*\n")
        return None
    s = hub["summary"]
    c = s["counts"]
    versions = s.get("versions", {})
    out.append("The point of an engine for LLM runtimes is the chat templates real models ship. "
               "`scripts/hub_sweep.py` reads the templates of the most-downloaded text-generation models on the "
               "Hugging Face Hub, keeps each distinct template once, and renders each with a fixed set of "
               "conversations through Jinja2Cpp (the `ConfigureForChatTemplates` preset) and through the pinned "
               "`transformers`, whose output is the reference. Identical means byte for byte, including the "
               "cases where both reject the input.\n")
    out.append(f"**{c['identical']} of {s['unique_templates']} unique templates render byte-identically** "
               f"({s['models_identical']} of {s['models_with_template']} models with a chat template); "
               f"{c['divergent']} diverge, {c['rejected']} are rejected and {c['crashed']} crash "
               f"({s['models']} models read, {s['source']}"
               + (f", fetched {s['fetched']}" if s.get("fetched") else "")
               + (f"; transformers {versions['transformers']}, Jinja2 {versions['jinja2']}" if versions else "")
               + "). The sweep runs weekly and fails on a divergence that is not recorded in "
               "`test/chat_templates/`.\n")
    return c["identical"], s["unique_templates"], s["models_identical"], s["models_with_template"]


def footprint_section(footprint, minsize, out):
    out.append("## Footprint, build time and license\n")
    if not footprint:
        out.append("*No footprint table was given to the generator (`--footprint`).*\n")
        return
    small = {r["name"]: r["added_kib"] for r in (minsize or {}).get("rows", [])}
    out.append("Runtimes pick an engine for what it adds to a program and for what it takes to build, so this is "
               "the table where Jinja2Cpp is behind. Each row is a hello-world program (load one template, "
               "render it) built with `-ffunction-sections` and `--gc-sections`; *added* is the stripped size "
               "minus the stripped empty program, and the clean build includes every library the program needs "
               "(ccache off). Jinja2Cpp is a compiled library with every filter, the sandbox, autoescape, "
               "narrow and wide strings and the Unicode tables; the rivals are header-only and implement a "
               "subset, which the parity and robustness sections count. Task 0699 is about the size.\n")
    out.append("| Engine | Added, Release (KiB) | Added, -Os (KiB) | Clean build (s) | Headers (count, KiB) | "
               "Needs besides the standard library | License |")
    out.append("|---|---:|---:|---:|---:|---|---|")
    for r in footprint["rows"]:
        os_size = f"{small[r['name']]:.0f}" if r["name"] in small else "n/a"
        out.append(f"| {r['name']} | {r['added_kib']:.0f} | {os_size} | {r['build_seconds']:.0f} | "
                   f"{r['headers']}, {r['header_kib']:.0f} | {r['deps_text']} | {r['license']} |")
    env = footprint.get("environment", {})
    out.append("")
    out.append(f"{env.get('compiler', 'compiler unknown')} on {env.get('system', 'unknown system')} "
               f"({env.get('machine', '?')}), Jinja2Cpp commit `{env.get('commit', '?')}`. A consumer of the "
               "library includes a few headers where a header-only engine compiles its whole implementation into "
               "the consumer's translation unit; the build-time column carries that cost. The three cross-builds "
               "(Android arm64, the iOS simulator, Emscripten) are in `.github/workflows/cross-build.yml`.\n")
    out.append("**License.** Jinja2Cpp is MPL-2.0 (`docs/licensing.md`): file-level copyleft. If you change one "
               "of its files and ship the result, you publish that change to the file; your own code that calls "
               "or links the library stays yours and can be closed source, in a product you sell. You ship the "
               "license notice and `THIRD-PARTY-NOTICES.txt` with it. inja, minja and llama.cpp's engine are MIT "
               "and jinja.cpp is Apache-2.0: permissive, with no obligation to publish changes.\n")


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
    out.append("build-rel/bench/jinja2cpp_bench --threads --benchmark_filter='^MT/' --benchmark_out=threads.json")
    out.append("PYTHONPATH=build-py/python python3 -m pytest -s python/tests/test_parity_corpus.py > module.txt")
    out.append("python3 scripts/hub_sweep.py --top 500 --work hub   # needs the Hugging Face Hub; writes hub/report.json")
    out.append("python3 bench/footprint/run.py --json footprint.json      # about 20 minutes")
    out.append("python3 bench/footprint/run.py --build-type MinSizeRel --only static inja minja \\")
    out.append("  \"llama.cpp common/jinja\" jinja.cpp --json footprint-minsize.json")
    out.append("# bare metal: bench/README.md \"Bare metal\" gives bare-metal.json, for --bare-metal below")
    out.append("python3 bench/report.py --bench results.json --parity parity.json --robustness counts.json \\")
    out.append("  --injection injection.txt --threads threads.json --module-tests module.txt --hub hub/report.json \\")
    out.append("  --footprint footprint.json --footprint-minsize footprint-minsize.json --out docs/comparison.md")
    out.append("```\n")
    out.append("`bench/README.md` has the details of each step: the cases and where each came from, how the noise is "
               "kept down, and the instruction-count method (`bench/count.py`) that the project's own performance "
               "gate uses instead of wall-clock time.\n")


def machine_text(results):
    """The machine and interpreter of a results.json"""
    ctx = results.get("cpp_context", {})
    python = results.get("python_context", {}).get("python_version")
    return (f"{ctx.get('num_cpus', '?')} cores of {ctx.get('cpu') or 'an unnamed CPU'} at {ctx.get('mhz_per_cpu', '?')} MHz"
            + (f", CPython {python}" if python else ""))


def standing(ratios):
    """"faster on 38 of 41 cases, level on 2, slower on 1": level is within TIE of 1.00, which another
    machine or run may turn either way (docs/tasks/0758)"""
    slower = sum(1 for r in ratios if r < 1 / TIE)
    level = sum(1 for r in ratios if 1 / TIE <= r <= TIE)
    text = f"faster on {len(ratios) - slower - level} of {len(ratios)} cases"
    if level:
        text += f", level (within {round((TIE - 1) * 100)}%) on {level}"
    if slower:
        text += f", slower on {slower}"
    return text


def headline(summary, columns, parity, robustness, module, hub, footprint, out):
    out.append("## Summary\n")
    bullets = []
    for kind, py_ratios, ratios in summary:
        if py_ratios:
            bullets.append(f"**{kind} vs Python Jinja2:** Jinja2Cpp is {standing(py_ratios)}, "
                           f"{geomean(py_ratios):.2f}x on the geometric mean.")
        for key, label in columns:
            values = [r for _, r in ratios[key]]
            if values:
                bullets.append(f"**{kind} vs {label}:** of the cases both render identically to Python Jinja2, "
                               f"{standing(values)}, {geomean(values):.2f}x on the geometric mean.")
    if parity:
        mine = parity["engines"].get("jinja2cpp", {}).get("total")
        if mine is not None:
            others = ", ".join(f"{label} {parity['engines'][k]['total']}" for k, label in PARITY_ENGINES
                               if k != "jinja2cpp" and k in parity["engines"])
            bullets.append(f"**Parity with Python Jinja2:** Jinja2Cpp renders {mine} of {parity['cases']} corpus "
                           f"cases identically ({others}).")
    if robustness:
        mine = robustness["engines"].get("jinja2cpp")
        if mine:
            bad = sum(s[o] for s in mine.values() for o in ("crash", "hang", "memory"))
            bullets.append(f"**Robustness:** {bad} crashes, hangs or memory blow-ups for Jinja2Cpp on "
                           f"{sum(robustness['inputs'].values())} inputs.")
    if module:
        bullets.append(f"**Python module:** {module[0]} of {module[1]} parity corpus cases render as Python Jinja2 renders them through the `jinja2cpp` module.")
    if hub:
        bullets.append(f"**Hugging Face chat templates:** {hub[0]} of {hub[1]} unique templates of the most-downloaded "
                       f"models render byte-identically to `transformers` ({hub[2]} of {hub[3]} models).")
    if footprint:
        rows = {r["name"]: r for r in footprint["rows"]}
        mine = rows.get("Jinja2Cpp static")
        rivals = [r["added_kib"] for n, r in rows.items() if not n.startswith("Jinja2Cpp")]
        if mine and rivals:
            bullets.append(f"**Where Jinja2Cpp is behind, footprint:** a static program adds {mine['added_kib'] / 1024:.1f} MiB "
                           f"where the header-only rivals add {min(rivals) / 1024:.2f}-{max(rivals) / 1024:.2f} MiB, "
                           f"and takes {mine['build_seconds']:.0f} s to build clean (MPL-2.0 against their MIT and Apache-2.0).")
    out.extend(f"- {b}" for b in bullets)
    out.append("")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bench", required=True, type=pathlib.Path, help="results.json of bench/run.py --out")
    ap.add_argument("--bare-metal", type=pathlib.Path, help="the same programs on bare metal, of bench/bencher/merge.py")
    ap.add_argument("--parity", type=pathlib.Path, help="parity.json of bench/parity_matrix.py --out")
    ap.add_argument("--robustness", type=pathlib.Path, help="counts.json of bench/robustness/run.py --out")
    ap.add_argument("--injection", type=pathlib.Path, help="the output of injection_probe")
    ap.add_argument("--threads", type=pathlib.Path, help="Google Benchmark JSON of jinja2cpp_bench --threads")
    ap.add_argument("--module-tests", type=pathlib.Path, help="pytest -s output of python/tests/test_parity_corpus.py")
    ap.add_argument("--hub", type=pathlib.Path, help="report.json of scripts/hub_sweep.py")
    ap.add_argument("--footprint", type=pathlib.Path, help="footprint.json of bench/footprint/run.py")
    ap.add_argument("--footprint-minsize", type=pathlib.Path, help="the same for --build-type MinSizeRel")
    ap.add_argument("--commit", default="", help="commit the numbers were measured on (default: git HEAD)")
    ap.add_argument("--date", default="", help="date of the run, YYYY-MM-DD (default: today)")
    ap.add_argument("--out", type=pathlib.Path)
    args = ap.parse_args()

    results = json.loads(args.bench.read_text(encoding="utf-8"))
    parity = json.loads(args.parity.read_text(encoding="utf-8")) if args.parity else None
    robustness = json.loads(args.robustness.read_text(encoding="utf-8")) if args.robustness else None
    injection = args.injection.read_text(encoding="utf-8") if args.injection else ""
    def load(path):
        return json.loads(path.read_text(encoding="utf-8")) if path else None

    threads, hub = load(args.threads), load(args.hub)
    footprint, minsize = load(args.footprint), load(args.footprint_minsize)
    # Footprint artifacts written before the rows were renamed say "Jinja2C++ static" and so on.
    for table in (footprint, minsize):
        for row in table["rows"] if table else ():
            row["name"] = row["name"].replace("Jinja2C++", "Jinja2Cpp")
    module_tests = args.module_tests.read_text(encoding="utf-8") if args.module_tests else ""
    commit = args.commit or git("rev-parse", "--short=9", "HEAD") or "unknown"
    date = args.date or datetime.date.today().isoformat()
    # (name, results), the run that the summary quotes first
    runs = [("GitHub runner", results)]
    if args.bare_metal:
        runs.insert(0, ("Bare metal", load(args.bare_metal)))

    out = ["<!-- Generated by bench/report.py from bench/run.py, bench/parity_matrix.py and "
           "bench/robustness/run.py output (and the thread, module, Hub and footprint reports). Do not edit by hand: regenerate it (see Reproduce). -->",
           "# Jinja2Cpp compared with other template engines\n",
           f"Measured {date} on commit `{commit}`, release build of Jinja2Cpp. "
           + "; ".join(f"{name}: {machine_text(run)}" for name, run in runs) + ".\n",
           "This page is generated, not written: the tables are the output of the commands under "
           "[Reproduce](#reproduce), and a release regenerates it. It lists where Jinja2Cpp is behind "
           "as well as where it is ahead, and it compares only what can be compared: a case an engine "
           "cannot render as Python Jinja2 does is left out of its column instead of being timed.\n"]
    speed, tables, machines = [], [], []
    speed_intro(speed)
    for name, run in runs:
        columns, summary = speed_sections(run, tables, f" on {'bare metal' if name == 'Bare metal' else 'the GitHub runner'}"
                                          if len(runs) > 1 else "")
        machines.append((name, machine_text(run), columns, summary))
    columns, summary = machines[0][2:]
    if len(runs) > 1:
        two_machines(machines, speed)
    speed += tables
    wins = []
    rival_wins(runs, columns, wins)
    parity_out = []
    parity_section(parity, parity_out)
    robust = []
    robustness_section(robustness, injection, robust)
    thread_out, module_out, hub_out, foot_out = [], [], [], []
    threads_section(threads, thread_out)
    module = module_section(module_tests, module_out)
    hub_numbers = hub_section(hub, hub_out)
    footprint_section(footprint, minsize, foot_out)
    head = []
    headline(summary, columns, parity, robustness, module, hub_numbers, footprint, head)
    sections = head + speed + thread_out + wins + parity_out + module_out + hub_out + robust + foot_out

    out.extend(sections)
    out.append("## Engines and versions\n")
    out.append("| Engine | Version |")
    out.append("|---|---|")
    out.append(f"| Jinja2Cpp | commit `{commit}` |")
    for label, version in pinned_versions().items():
        out.append(f"| {label} | {version} |")
    out.append("")
    out.append("Each engine runs at the version above, built and configured as its own documentation describes "
               "(`bench/engines/fetch.cmake`, `bench/rust/Cargo.toml`). Python Jinja2 and the Python module are timed "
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
