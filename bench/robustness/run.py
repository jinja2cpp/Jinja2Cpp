#!/usr/bin/env python3
"""Robustness column of the engine comparison (docs/tasks/0613).

Replays three input sets through every engine, each built with AddressSanitizer, under one
memory cap and one time cap per input, and counts what happened:

  regressions  fuzz/regressions/*.j2, rendered with an empty context
  parity       the parity corpus (test/parity/expected/*.json) cases that need no loader files
  chat         every Hugging Face chat template in test/chat_templates/templates/ with every
               conversation of test/chat_templates/expected/conversations.json

Outcomes per engine and set: accepted (parsed and rendered), rejected (the engine reported
an error), crash (a signal, an ASan report or an abort), hang (one input ran past the time
cap), memory (bad_alloc, or the RSS cap of ASAN_OPTIONS=hard_rss_limit_mb was hit).

Only counts are published: an input that crashes a rival is not written anywhere unless
--reproducers-dir is given, and that directory is for the engine's maintainers.

  python3 bench/robustness/run.py --driver build-asan/bench/robustness/robustness_driver \
      [--engines jinja2cpp,inja,minja,llama,jinjacpp] [--sets regressions,parity,chat] \
      [--memory-mb 1024] [--deadline 10] [--out counts.json] [--expect-clean jinja2cpp]

Exit status is 1 when an engine named by --expect-clean has a crash, hang or memory outcome.
"""

import argparse
import base64
import collections
import json
import os
import pathlib
import selectors
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
ENGINES = ["jinja2cpp", "inja", "minja", "llama", "jinjacpp"]
SETS = ["regressions", "parity", "chat"]
OUTCOMES = ["accepted", "rejected", "crash", "hang", "memory"]


def encode(template: bytes, context, chat=False):
    return json.dumps({"template_b64": base64.b64encode(template).decode("ascii"),
                       "context": context, "chat": chat}, ensure_ascii=True)


def input_set(name):
    """The JSONL lines of one input set."""
    lines = []
    if name == "regressions":
        for path in sorted((ROOT / "fuzz" / "regressions").glob("*.j2")):
            lines.append(encode(path.read_bytes(), {}))
    elif name == "parity":
        for path in sorted((ROOT / "test" / "parity" / "expected").glob("*.json")):
            if path.name == "index.json":
                continue
            for case in json.loads(path.read_text(encoding="utf-8"))["cases"]:
                if case.get("templates"):
                    continue
                context = case.get("context")
                lines.append(encode(case["template"].encode("utf-8"), context if isinstance(context, dict) else {}))
    elif name == "chat":
        chats = json.loads((ROOT / "test" / "chat_templates" / "expected" / "conversations.json").read_text("utf-8"))
        for path in sorted((ROOT / "test" / "chat_templates" / "templates").glob("*.jinja")):
            source = path.read_bytes()
            for context in chats.values():
                lines.append(encode(source, context, chat=True))
    else:
        raise SystemExit(f"unknown set {name}")
    return lines


def classify_death(returncode, stderr):
    if "hard rss limit" in stderr or "out of memory" in stderr or returncode == -9:
        return "memory"
    return "crash"


def run_engine(driver, engine, lines, workdir, memory_mb, deadline, reproducers, record=None):
    """{outcome: count} for one engine over one set; restarts the driver after each crash.

    With a dict as `record` the driver runs with --emit and record[index] = (outcome, text)
    for every input, text being the rendered output of an accepted one (bench/parity_matrix.py)."""
    inputs = workdir / "inputs.jsonl"
    inputs.write_text("\n".join(lines) + "\n", encoding="utf-8")
    counts = collections.Counter()
    env = dict(os.environ)
    env["ASAN_OPTIONS"] = (f"hard_rss_limit_mb={memory_mb}:exitcode=86:detect_leaks=0:"
                           "allocator_may_return_null=1:handle_abort=0:symbolize=0")
    env["UBSAN_OPTIONS"] = "print_stacktrace=0"
    nxt = 0
    while nxt < len(lines):
        # stderr goes to a file: a sanitizer report larger than a pipe would block the driver
        # while this loop only reads stdout, and a crash would be counted as a hang
        errfile = tempfile.TemporaryFile()
        proc = subprocess.Popen(
            [driver, f"--engine={engine}", f"--inputs={inputs}", f"--start={nxt}",
             f"--deadline-ms={int(deadline * 1000)}", f"--memory-mb={memory_mb}"]
            + (["--emit"] if record is not None else []),
            stdout=subprocess.PIPE, stderr=errfile, env=env, text=True, errors="replace")
        selector = selectors.DefaultSelector()
        selector.register(proc.stdout, selectors.EVENT_READ)
        stalled = False
        while True:
            if not selector.select(timeout=deadline + 15):
                # The driver's own watchdog did not fire: the process is wedged
                proc.kill()
                stalled = True
                break
            line = proc.stdout.readline()
            if not line:
                break
            fields = line.split()
            index, outcome = fields[:2]
            counts[outcome] += 1
            if record is not None:
                record[int(index)] = (outcome, base64.b64decode(fields[2]).decode("utf-8", errors="replace")
                                      if len(fields) > 2 else "")
            nxt = int(index) + 1
        proc.stdout.close()
        proc.wait()
        errfile.seek(0)
        stderr = errfile.read().decode("utf-8", errors="replace")
        errfile.close()
        if nxt >= len(lines):
            break
        if proc.returncode == 0 and not stalled:
            continue  # a hang line ended the process normally: carry on after it
        # The input at nxt took the process down
        kind = "hang" if stalled else classify_death(proc.returncode, stderr)
        counts[kind] += 1
        if record is not None:
            record[nxt] = (kind, "")
        if reproducers:
            reproducers.mkdir(parents=True, exist_ok=True)
            (reproducers / f"{engine}-{kind}-{nxt}.json").write_text(lines[nxt], encoding="utf-8")
        nxt += 1
    return counts


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--driver", required=True, type=pathlib.Path)
    ap.add_argument("--engines", default=",".join(ENGINES))
    ap.add_argument("--sets", default=",".join(SETS))
    ap.add_argument("--memory-mb", type=int, default=1024)
    ap.add_argument("--deadline", type=float, default=10.0, help="seconds per input")
    ap.add_argument("--out", type=pathlib.Path)
    ap.add_argument("--expect-clean", default="", help="comma-separated engines that must have no crash, hang or memory outcome")
    ap.add_argument("--reproducers-dir", type=pathlib.Path)
    args = ap.parse_args()

    engines = args.engines.split(",")
    sets = args.sets.split(",")
    inputs = {name: input_set(name) for name in sets}
    result = {"memory_mb": args.memory_mb, "deadline_s": args.deadline,
              "inputs": {name: len(lines) for name, lines in inputs.items()}, "engines": {}}
    with tempfile.TemporaryDirectory() as tmp:
        for engine in engines:
            per_set = {}
            for name, lines in inputs.items():
                counts = run_engine(str(args.driver.resolve()), engine, lines, pathlib.Path(tmp),
                                    args.memory_mb, args.deadline, args.reproducers_dir)
                per_set[name] = {o: counts.get(o, 0) for o in OUTCOMES}
                print(f"{engine:10} {name:12} " + " ".join(f"{o}={per_set[name][o]}" for o in OUTCOMES),
                      file=sys.stderr)
            result["engines"][engine] = per_set

    print("| Engine | Inputs | Accepted | Rejected | Crashes | Hangs | Memory blow-ups |")
    print("|---|---:|---:|---:|---:|---:|---:|")
    total = sum(result["inputs"].values())
    for engine, per_set in result["engines"].items():
        sums = {o: sum(s[o] for s in per_set.values()) for o in OUTCOMES}
        print(f"| {engine} | {total} | {sums['accepted']} | {sums['rejected']} | {sums['crash']} | "
              f"{sums['hang']} | {sums['memory']} |")
    if args.out:
        args.out.write_text(json.dumps(result, indent=1) + "\n", encoding="utf-8")

    bad = []
    for engine in filter(None, args.expect_clean.split(",")):
        for name, counts in result["engines"].get(engine, {}).items():
            if counts["crash"] or counts["hang"] or counts["memory"]:
                bad.append(f"{engine}/{name}: {counts}")
    if bad:
        print("expected clean but not:\n  " + "\n  ".join(bad), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
