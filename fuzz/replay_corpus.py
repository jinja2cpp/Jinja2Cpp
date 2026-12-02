#!/usr/bin/env python3
"""Runs a libFuzzer target once over every input of a corpus, without generating new ones.

This is the pull-request mode of .github/workflows/fuzz.yml (docs/tasks/0185): the same
corpus gives the same verdict on every run, so the job fails only when the change under
test makes a known input crash. Finding new inputs is the nightly job's work.

libFuzzer stops at the first input that crashes, times out or runs out of memory; this
script records that input and carries on with the next one. Crashes and leaks fail the run
and their inputs are copied to the artifacts directory. Timeouts and out-of-memory inputs
are reported only, unless --strict is given: the targets that run under limits
(docs/tasks/0267) treat both as findings.
"""
import argparse
import concurrent.futures
import os
import pathlib
import shutil
import subprocess
import sys
import threading
import time

BATCH = 256
FLAGS = ["-timeout=25", "-rss_limit_mb=2560", "-runs=1"]


def classify(log):
    # The SUMMARY line too: libFuzzer's RSS thread can print the ERROR header before the main
    # thread's "Running:" line of the input it then reports, which leaves only the summary after it
    if "ERROR: libFuzzer: timeout" in log or "SUMMARY: libFuzzer: timeout" in log:
        return "timeout"
    if "ERROR: libFuzzer: out-of-memory" in log or "SUMMARY: libFuzzer: out-of-memory" in log:
        return "oom"
    return "crash"


OUTPUT_LOCK = threading.Lock()


def replay(binary, files, artifacts, log_file, flags, strict):
    outcomes = {"crash": [], "timeout": [], "oom": []}
    pos = 0
    while pos < len(files):
        batch = files[pos:pos + BATCH]
        started = time.monotonic()
        proc = subprocess.run([binary, *flags, *map(str, batch)], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True, errors="replace")
        with OUTPUT_LOCK:
            log_file.write(proc.stdout)
            # The step's own log shows the progress: the log file is only in the artifact
            print(f"{len(batch)} inputs from {batch[0].name}: status {proc.returncode}, "
                  f"{time.monotonic() - started:.0f} s", flush=True)
        if proc.returncode == 0:
            pos += len(batch)
            continue
        # libFuzzer prints "Running: <file>" before each input, so the last one is the culprit
        running = [line[len("Running: "):] for line in proc.stdout.splitlines() if line.startswith("Running: ")]
        if not running:
            sys.exit(f"{binary} exited with status {proc.returncode} before running any input:\n"
                     + proc.stdout[-4000:])
        culprit = pathlib.Path(running[-1])
        index = pos + [str(f) for f in batch].index(str(culprit))
        kind = classify(proc.stdout[proc.stdout.rfind("Running: " + str(culprit)):])
        outcomes[kind].append(culprit)
        if kind == "crash" or strict:
            shutil.copyfile(culprit, artifacts / f"{kind}-{culprit.name}")
            with OUTPUT_LOCK:
                print(proc.stdout[proc.stdout.rfind("Running: " + str(culprit)):][-6000:], flush=True)
        pos = index + 1
    return outcomes


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("binary")
    parser.add_argument("corpus", nargs="+", type=pathlib.Path, help="corpus directories or files")
    parser.add_argument("--artifacts", type=pathlib.Path, default=pathlib.Path("artifacts"))
    parser.add_argument("--log", type=pathlib.Path, default=pathlib.Path("fuzz.log"))
    parser.add_argument("--summary", type=pathlib.Path, help="append a Markdown summary here")
    parser.add_argument("--strict", action="store_true",
                        help="timeouts and out-of-memory inputs fail the run too (the limits-on targets)")
    parser.add_argument("--timeout", type=int, default=25, help="libFuzzer -timeout, seconds per input")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1,
                        help="replays at a time, each over an interleaved slice of the inputs")
    args = parser.parse_args()

    files = sorted(f for c in args.corpus for f in (c.iterdir() if c.is_dir() else [c]) if f.is_file())
    args.artifacts.mkdir(parents=True, exist_ok=True)
    with args.log.open("w") as log_file:
        flags = [f"-timeout={args.timeout}", *FLAGS[1:]]
        # One replay at a time passed the pull-request job's 45 minutes on the grown loader corpus (2026-12-02)
        slices = [files[i::args.jobs] for i in range(max(1, args.jobs)) if files[i::args.jobs]]
        outcomes = {"crash": [], "timeout": [], "oom": []}
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, len(slices))) as pool:
            for part in pool.map(lambda part: replay(args.binary, part, args.artifacts, log_file, flags, args.strict),
                                 slices):
                for kind, found in part.items():
                    outcomes[kind] += found

    name = pathlib.Path(args.binary).name
    lines = [f"### replay {name}", "",
             f"{len(files)} inputs; crashes: {len(outcomes['crash'])}, timeouts: {len(outcomes['timeout'])}, "
             f"out of memory: {len(outcomes['oom'])}"]
    for kind in ("crash", "timeout", "oom"):
        lines += [f"- {kind}: `{f.name}`" for f in outcomes[kind]]
    print("\n".join(lines))
    if args.summary:
        with args.summary.open("a") as summary:
            summary.write("\n".join(lines) + "\n")
    if outcomes["crash"]:
        print(f"::error::{name} crashed or leaked on {len(outcomes['crash'])} corpus input(s)")
        return 1
    if args.strict and (outcomes["timeout"] or outcomes["oom"]):
        print(f"::error::{name} runs under limits, and {len(outcomes['timeout'])} corpus input(s) timed out, "
              f"{len(outcomes['oom'])} ran out of memory")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
