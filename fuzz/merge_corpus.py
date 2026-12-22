#!/usr/bin/env python3
"""Minimizes a fuzz corpus across nightly runs (docs/tasks/0648).

`jinja2cpp_fuzz_TARGET -merge=1 OUT CORPUS` runs every input once under ASan (13-80 a second), so a
corpus of 30000 inputs needs longer than any one night's budget, and a merge killed at its limit loses
all its work. This script gives the merge a control file (`-merge_control_file`) kept in STATE next to
the corpus in the Actions cache: libFuzzer records each input's coverage there as it goes and a later run
continues from the first input not yet processed.

- The control file lists the inputs it started with. Inputs the fuzzer adds afterwards are not in it, and an
  input the merge was killed on is skipped on resume as "unlucky"; the finished merge copies both back
  unminimized and the next merge takes them.
- The features in the control file belong to one binary (edge numbering differs between builds), so
  STATE also holds the binary's SHA-256 and a different one starts the merge again. A control file that
  names an input the corpus no longer holds starts again too.
- Exit status 0 means the corpus was replaced, 1 that the merge is still going (resumes next run) or
  failed; either way CORPUS is left intact and usable. A one-line summary goes to --summary.
"""
import argparse
import hashlib
import os
import pathlib
import shutil
import signal
import subprocess
import sys


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def read_control(path):
    """Returns (listed paths, processed count, unlucky paths) of a libFuzzer merge control file, or None if malformed."""
    try:
        with open(path, encoding="utf-8", errors="surrogateescape") as f:
            lines = f.read().split("\n")
        total = int(lines[0])
        int(lines[1])  # inputs of the first corpus dir
        files = lines[2:2 + total]
        if len(files) != total:
            return None
        started = {line.split()[1] for line in lines[2 + total:] if line.startswith("STARTED ")}
        finished = {line.split()[1] for line in lines[2 + total:] if line.startswith("FT ") and len(line.split()) > 1}
        # An input started without its features was killed or crashed the merge (libFuzzer skips it as "unlucky")
        unlucky = [files[int(i)] for i in started - finished if int(i) < total]
        return files, len(started), unlucky
    except (OSError, ValueError, IndexError):
        return None


def run_merge(binary, out, corpus, control, budget, extra):
    """Runs the merge in its own process group, killed whole at the budget; returns the exit status or None."""
    cmd = [binary, "-merge=1", "-timeout=25", "-rss_limit_mb=2560", f"-merge_control_file={control}", *extra,
           out, corpus]
    with open("merge.log", "ab") as log:
        proc = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        try:
            return proc.wait(timeout=budget)
        except subprocess.TimeoutExpired:
            os.killpg(proc.pid, signal.SIGKILL)  # the inner merge process too, or it keeps writing the control file
            proc.wait()
            return None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("binary")
    parser.add_argument("corpus")
    parser.add_argument("--state", required=True, help="directory kept between runs (the cache)")
    parser.add_argument("--budget", type=int, required=True, help="seconds the merge may run")
    parser.add_argument("--summary", help="file the one-line result is appended to")
    parser.add_argument("extra", nargs="*", help="further libFuzzer flags (after --)")
    args = parser.parse_args()

    corpus = pathlib.Path(args.corpus)
    state = pathlib.Path(args.state)
    state.mkdir(parents=True, exist_ok=True)
    control = state / "merge.ctl"
    stamp = state / "binary.sha256"
    out = pathlib.Path("corpus-min")
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir()

    digest = sha256(args.binary)
    note = ""
    if control.exists():
        parsed = read_control(control)
        if not stamp.exists() or stamp.read_text().strip() != digest:
            note = "binary changed, merge restarted"
        elif parsed is None or any(not pathlib.Path(p).exists() for p in parsed[0]):
            note = "control file stale, merge restarted"
        if note:
            control.unlink()
    stamp.write_text(digest + "\n")

    status = run_merge(args.binary, str(out), str(corpus), str(control), args.budget, args.extra)
    parsed = read_control(control) if control.exists() else None
    done, total = (parsed[1], len(parsed[0])) if parsed else (0, 0)
    unlucky = {pathlib.Path(p).name for p in parsed[2]} if parsed else set()
    kept = list(out.iterdir())

    if status == 0 and kept:
        listed = {pathlib.Path(p).name for p in parsed[0]} if parsed else set()
        added = 0
        for item in corpus.iterdir():
            # Inputs the merge never finished (killed at the budget) are kept: it knows nothing of their coverage
            if (item.name not in listed or item.name in unlucky) and not (out / item.name).exists():
                shutil.copy2(item, out / item.name)
                added += 1
        shutil.rmtree(corpus)
        out.rename(corpus)
        control.unlink(missing_ok=True)
        line = (f"corpus minimized: {len(list(corpus.iterdir()))} inputs from {total}"
                f" ({added} kept unminimized: added since the merge began or never finished){'; ' + note if note else ''}")
        code = 0
    else:
        shutil.rmtree(out, ignore_errors=True)
        why = "passed its budget" if status is None else f"exited with status {status}"
        line = (f"corpus not minimized yet (merge {why}): {done} of {total} inputs processed,"
                f" resumes next run, {len(list(corpus.iterdir()))} inputs kept{'; ' + note if note else ''}")
        code = 1
    print(line)
    if args.summary:
        with open(args.summary, "a", encoding="utf-8") as f:
            f.write(line + "\n")
    return code


if __name__ == "__main__":
    sys.exit(main())
