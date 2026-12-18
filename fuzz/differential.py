#!/usr/bin/env python3
"""Differential check of a fuzz corpus against Python Jinja2 (fuzz/README.md).

Renders every input of a corpus directory with Jinja2C++ (jinja2cpp_fuzz_replay --json, the
same environment and context as the fuzz_render target) and with Python Jinja2, and reports
where they disagree: different output, or one side rendering what the other rejects.
Crashes are the fuzzers' job; this finds behaviour gaps the parity corpus does not cover yet.
The corpus may be a fuzz corpus or templates from fuzz/generate_templates.py (docs/tasks/0095); the
report gives the share of inputs that both engines render, the inputs that teach the check most.

    python3 fuzz/differential.py build/jinja2cpp_fuzz_replay CORPUS_DIR [--out report.md] [--title TITLE]

Both engines run each input under a memory cap (RLIMIT_AS, --memory-mb) and a deadline (--input-timeout), each
Python input in a forked worker and the C++ replay in a process that reports one JSON line per input. An input that
passes either bound counts as `resource` on that side, not as a divergence, and costs only itself: a replay that
hangs or dies is killed and restarted after the last input it reported (docs/tasks/0624). The run fails (exit
status 1) when C++ reported no outcome for an input, when the C++ replay crashed, or when an input C++ rendered in
the --baseline run now passes a bound.

Python's outcome depends on the input and the bounds alone, so --python-cache keeps it between runs (docs/tasks/0647): a nightly run
renders only the inputs the growing corpus gained, where rendering them all, a fifth of them to the deadline, took
past the job's half hour.
"""
import argparse
import collections
import concurrent.futures
import copy
import hashlib
import importlib.metadata
import json
import os
import pathlib
import resource
import selectors
import signal
import subprocess
import sys
import time

import jinja2
import jinja2.ext

# Mirrors fuzz/fuzz_common.h: AddSupportTemplates, ConfigureEnv and MakeContext. `d` keeps the
# insertion order of MakeContext, as ValuesMap does since docs/tasks/0043.
SUPPORT_TEMPLATES = {
    "base": "<{% block content %}base{% endblock %}|{% block other %}{% endblock %}>",
    "header": "[{{ foo }}|{{ bar }}]",
    "macros": "{% macro m(a, b=2) %}{{ a }}-{{ b }}-{{ varargs }}-{{ kwargs }}{{ caller() if caller }}{% endmacro %}{% set v = 42 %}",
}
CONTEXT = {
    "x": 3, "neg": -3, "y": 2.567, "s": "Hello World", "l": [3, 1, 2], "dup": [3, 1, 3, 2, 1],
    "words": ["b", "A", "c"], "d": {"b": 2, "a": 1, "C": 3}, "e": [], "n": None, "t": True,
    "html": "<b>Tom & \"Jerry\"</b>",
    "users": [{"name": "bob", "age": 30}, {"name": "alice", "age": 25, "city": "Rome"}],
    "foo": 42, "ws": "wide é",
}
MAX_INPUT_SIZE = 4096

# Any exception counts as Jinja2 rejecting the template: Jinja2 also lets Python's own
# errors through (SyntaxError for `break` outside a loop, RecursionError, ...)
REJECTIONS = (Exception,)


RESOURCE = "resource"
# Per side, on top of the outcome kinds: the C++ replay died on an input (a crash: the fuzzers' job, but it hides
# the input from this check)
CRASH = "crash"


class Timeout(BaseException):
    """Not an Exception, so that REJECTIONS does not take it for Jinja2 rejecting the template"""


def on_alarm(signum, frame):
    raise Timeout()


def address_space_bytes():
    """The calling process's address space now (/proc/self/statm), 0 where it cannot be read"""
    try:
        with open("/proc/self/statm", encoding="ascii") as statm:
            return int(statm.read().split()[0]) * resource.getpagesize()
    except (OSError, ValueError, IndexError):
        return 0


def limit_memory(megabytes, above_current=False):
    """RLIMIT_AS for the calling process: past it an allocation fails (MemoryError, std::bad_alloc). A forked Python
    worker inherits the parent's address space, which grows with the results collected so far: `above_current`
    gives it the cap on top of that, so that the budget of an input does not depend on its place in the corpus"""
    if megabytes:
        limit = megabytes * 1024 * 1024 + (address_space_bytes() if above_current else 0)
        resource.setrlimit(resource.RLIMIT_AS, (limit, limit))


def python_worker(source, megabytes, seconds, out):
    """Runs in a forked child: renders one input and writes its outcome to the pipe `out`, then exits"""
    data = json.dumps([RESOURCE, ""]).encode()
    try:
        limit_memory(megabytes, above_current=True)
        # The child's own deadline lets it answer; the parent's SIGKILL a little later is the hard one
        signal.signal(signal.SIGALRM, on_alarm)
        signal.alarm(seconds)
        try:
            kind, output = render_python_unguarded(source)
        except (MemoryError, Timeout):
            kind, output = RESOURCE, ""
        signal.alarm(0)
        data = json.dumps([kind, output]).encode()
    except BaseException:  # noqa: BLE001: a child must never return into the parent's loop
        pass
    try:
        while data:
            data = data[os.write(out, data):]
    finally:
        os._exit(0)


def render_python_all(sources, megabytes, seconds, jobs):
    """{name: (kind, output)}: each input in a forked worker, `jobs` at a time. A worker past the memory cap or the
    deadline (or killed by the kernel) is a `resource` outcome"""
    results = {}
    pending = sorted(sources.items(), reverse=True)
    running = {}  # read end of the pipe -> [name, pid, deadline, chunks]
    selector = selectors.DefaultSelector()

    def finish(fd, outcome):
        name, pid = running[fd][0], running[fd][1]
        selector.unregister(fd)
        os.close(fd)
        if outcome is None:
            try:
                outcome = tuple(json.loads(b"".join(running[fd][3])))
            except ValueError:
                outcome = (RESOURCE, "")
        else:
            os.kill(pid, signal.SIGKILL)
        os.waitpid(pid, 0)
        del running[fd]
        results[name] = outcome

    while pending or running:
        while pending and len(running) < jobs:
            name, source = pending.pop()
            read_fd, write_fd = os.pipe()
            sys.stdout.flush()
            sys.stderr.flush()
            pid = os.fork()
            if pid == 0:
                os.close(read_fd)
                python_worker(source, megabytes, seconds, write_fd)
            os.close(write_fd)
            running[read_fd] = [name, pid, time.monotonic() + seconds + 5, []]
            selector.register(read_fd, selectors.EVENT_READ)
        timeout = max(0.0, min(entry[2] for entry in running.values()) - time.monotonic())
        for key, _ in selector.select(timeout):
            chunk = os.read(key.fd, 1 << 16)
            if chunk:
                running[key.fd][3].append(chunk)
            else:
                finish(key.fd, None)
        now = time.monotonic()
        for fd in [fd for fd, entry in running.items() if now >= entry[2]]:
            finish(fd, (RESOURCE, ""))
    return results


# An output longer than this is not cached: a few such inputs would make most of the cache file
CACHED_OUTPUT_LIMIT = 1 << 16
# The cache is rewritten after each this many rendered inputs, so that a run cut short keeps what it rendered
CACHE_CHUNK = 1000


def oracle_fingerprint(megabytes, seconds):
    """What a cached Python outcome depends on besides the input: this file (the context, the environment), the
    bounds a `resource` outcome came from, the interpreter and the pinned packages"""
    digest = hashlib.sha256(pathlib.Path(__file__).read_bytes())
    packages = "|".join(f"{name}={importlib.metadata.version(name)}" for name in ("jinja2", "markupsafe"))
    digest.update(f"{sys.version}|{packages}|{megabytes}|{seconds}".encode())
    return digest.hexdigest()


def source_key(source):
    return hashlib.sha256(source.encode("utf-8", "surrogatepass")).hexdigest()


def load_python_cache(path, fingerprint):
    """{source key: (kind, output)} from an earlier run with the same oracle; empty when there is none or it is
    unreadable"""
    if not path or not path.is_file():
        return {}
    try:
        cached = json.loads(path.read_text(encoding="utf-8"))
        if cached.get("oracle") != fingerprint:
            return {}
        return {key: (kind, output) for key, (kind, output) in cached["outcomes"].items()
                if isinstance(kind, str) and isinstance(output, str)}
    except (ValueError, TypeError, AttributeError, KeyError):
        return {}


def save_python_cache(path, fingerprint, outcomes):
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps({"oracle": fingerprint, "outcomes": outcomes}, sort_keys=True), encoding="utf-8")
    temporary.replace(path)


def render_python_cached(sources, megabytes, seconds, jobs, cache_path):
    """render_python_all over the inputs `cache_path` does not hold, the rest from it. Rewrites it as it goes, with
    this corpus's outcomes only so that it does not outgrow the corpus; a `resource` outcome is kept like any other
    (the bounds are in the fingerprint), an output past CACHED_OUTPUT_LIMIT is not"""
    fingerprint = oracle_fingerprint(megabytes, seconds)
    cached = load_python_cache(cache_path, fingerprint)
    keys = {name: source_key(source) for name, source in sources.items()}
    kept = {keys[name]: cached[keys[name]] for name in sources if keys[name] in cached}
    missing = sorted(name for name in sources if keys[name] not in cached)
    rendered = {}
    for start in range(0, len(missing), CACHE_CHUNK):
        chunk = render_python_all({name: sources[name] for name in missing[start:start + CACHE_CHUNK]}, megabytes,
                                  seconds, jobs)
        rendered.update(chunk)
        if cache_path:
            kept.update({keys[name]: list(outcome) for name, outcome in chunk.items()
                         if len(outcome[1]) <= CACHED_OUTPUT_LIMIT})
            save_python_cache(cache_path, fingerprint, kept)
    if cache_path and not missing:
        save_python_cache(cache_path, fingerprint, kept)
    results = {name: tuple(rendered[name]) if name in rendered else tuple(cached[keys[name]]) for name in sources}
    return results, len(sources) - len(missing)


def render_python_unguarded(source):
    env = jinja2.Environment(loader=jinja2.DictLoader(dict(SUPPORT_TEMPLATES, self=source)),
                             extensions=["jinja2.ext.do", "jinja2.ext.loopcontrols", "jinja2.ext.i18n"])
    env.install_null_translations(newstyle=True)
    env.globals["bar"] = 23
    try:
        template = env.from_string(source)
    except MemoryError:
        raise
    except REJECTIONS as error:
        return "parse_error", type(error).__name__ + ": " + str(error)[:200]
    try:
        # a deep copy: `{% do l.append(1) %}` must not leak into the next input
        return "rendered", template.render(copy.deepcopy(CONTEXT))
    except MemoryError:
        raise
    except REJECTIONS as error:
        return "render_error", type(error).__name__ + ": " + str(error)[:200]


def replay_cpp_all(replay, files, megabytes, seconds, jobs):
    """replay_cpp over `jobs` interleaved slices of the inputs at once, so the inputs that run to the deadline do not
    add up in one replay (the Compare step has 30 minutes)"""
    names = sorted(files)
    slices = [names[i::jobs] for i in range(max(1, jobs)) if names[i::jobs]]
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, len(slices))) as pool:
        for part in pool.map(lambda part: replay_cpp(replay, {n: files[n] for n in part}, megabytes, seconds), slices):
            results.update(part)
    return results


def replay_cpp(replay, files, megabytes, seconds, chunk=500):
    """{name: (kind, output)} from `replay --json`, which prints one line per input as it finishes. An input that
    passes the deadline is killed and counts as `resource`, one the replay dies on as `resource` when it ran out of
    memory (std::bad_alloc) and as `crash` otherwise; the replay restarts after it, so one input costs only itself"""
    results = {}
    names = sorted(files)
    position = 0
    while position < len(names):
        batch = names[position:position + chunk]
        proc = subprocess.Popen([replay, "--json", *(str(files[n]) for n in batch)], stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE, preexec_fn=lambda: limit_memory(megabytes))
        selector = selectors.DefaultSelector()
        selector.register(proc.stdout, selectors.EVENT_READ, "out")
        selector.register(proc.stderr, selectors.EVENT_READ, "err")
        pieces, errors, done, failed = [], b"", 0, None
        deadline = time.monotonic() + seconds
        open_streams = 2
        while open_streams and failed is None:
            events = selector.select(max(0.0, deadline - time.monotonic()))
            if not events:
                failed = RESOURCE
                break
            for key, _ in events:
                chunk_bytes = os.read(key.fileobj.fileno(), 1 << 16)
                if not chunk_bytes:
                    selector.unregister(key.fileobj)
                    open_streams -= 1
                    continue
                if key.data == "err":
                    errors = (errors + chunk_bytes)[-4096:]
                    continue
                # Split only on a read that ends a line: re-splitting the whole buffer on every 64 KiB read was
                # quadratic in a long output line, 190 s for one chunk of the render corpus (2026-12-01)
                pieces.append(chunk_bytes)
                if b"\n" not in chunk_bytes:
                    continue
                *lines, rest = b"".join(pieces).split(b"\n")
                pieces = [rest]
                for line in lines:
                    row = json.loads(line)
                    results[row["file"]] = (row["kind"], bytes.fromhex(row["output"]).decode("utf-8", "replace"))
                    done += 1
                    # What the replay printed to stderr before belongs to the inputs it has finished
                    errors = b""
                    deadline = time.monotonic() + seconds
        if failed is not None:
            proc.kill()
        proc.wait()
        selector.close()
        proc.stdout.close()
        proc.stderr.close()
        position += done
        # A replay that reported every input of its chunk and then failed on its way out blames none of them
        if done == len(batch):
            continue
        if position >= len(names):
            break
        # The input after the last one reported is the one the replay hung or died on
        if failed is None:
            failed = RESOURCE if b"std::bad_alloc" in errors or b"out of memory" in errors.lower() else CRASH
        name = names[position]
        results[name] = (failed, "")
        reason = "timed out" if failed == RESOURCE and proc.returncode == -signal.SIGKILL else f"exited {proc.returncode}"
        print(f"replay {reason} on {name} ({failed}): {errors.decode('utf-8', 'replace')[-300:]!r}", file=sys.stderr)
        position += 1
    return results


def classify(source, cpp_kind, cpp_output, py_kind, py_output):
    if cpp_kind == CRASH:
        return "cpp_crash"
    if cpp_kind == RESOURCE or py_kind == RESOURCE:
        # Counted per side in main(); never a divergence
        return "resource"
    # Random (lipsum, random) and address-dependent (object reprs) output cannot match
    if py_kind == "rendered" and (" object at 0x" in py_output or "lipsum" in source or "random" in source):
        return "nondeterministic"
    cpp_ok = cpp_kind == "rendered"
    py_ok = py_kind == "rendered"
    if cpp_ok and py_ok:
        return "match" if cpp_output == py_output else "output"
    if not cpp_ok and not py_ok:
        return "match"
    return "rejects" if py_ok else "accepts"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("replay", help="path to jinja2cpp_fuzz_replay")
    parser.add_argument("corpus", type=pathlib.Path)
    parser.add_argument("--out", type=pathlib.Path, help="write the divergent inputs to this markdown report")
    parser.add_argument("--input-timeout", type=int, default=20,
                        help="seconds one input may take on either side before it counts as `resource`")
    parser.add_argument("--memory-mb", type=int, default=1024,
                        help="address-space cap of each side (RLIMIT_AS); 0 for none")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 1, help="replays and Python workers at a time")
    parser.add_argument("--title", default="Differential fuzzing report", help="heading of the report")
    parser.add_argument("--known", type=pathlib.Path, action="append", default=[],
                        help="corpus whose inputs are not reported, e.g. the seeds: parity cases already list theirs")
    parser.add_argument("--baseline", type=pathlib.Path,
                        help="outcomes of an earlier run (--save-outcomes); an input C++ rendered there must not pass a bound now")
    parser.add_argument("--save-outcomes", type=pathlib.Path, help="write each input's outcome per side as JSON")
    parser.add_argument("--python-cache", type=pathlib.Path,
                        help="Python outcomes of earlier runs, read and rewritten: only inputs it lacks are rendered")
    args = parser.parse_args()

    known = {p.name for directory in args.known for p in directory.iterdir()}
    files = {}
    sources = {}
    for path in args.corpus.iterdir():
        if not path.is_file() or path.stat().st_size > MAX_INPUT_SIZE or path.name in known:
            continue
        try:
            # Python sees text, Jinja2C++ bytes: invalid UTF-8 only shows that difference
            sources[path.name] = path.read_bytes().decode("utf-8")
        except UnicodeDecodeError:
            continue
        files[path.name] = path
    names = sorted(files)
    started = time.monotonic()
    cpp = replay_cpp_all(args.replay, files, args.memory_mb, args.input_timeout, args.jobs)
    cpp_seconds = time.monotonic() - started
    python, reused = render_python_cached(sources, args.memory_mb, args.input_timeout, args.jobs, args.python_cache)
    print(f"{len(names)} inputs: Jinja2C++ {cpp_seconds:.0f} s, Python {time.monotonic() - started - cpp_seconds:.0f} s "
          f"for {len(names) - reused} ({reused} cached, {args.jobs} at a time)", file=sys.stderr)

    stats = collections.Counter()
    divergent = collections.defaultdict(list)
    both_rendered = 0
    outcomes = {}
    for name in names:
        if name not in cpp:
            stats["cpp_missing"] += 1
            continue
        source = sources[name]
        py_kind, py_output = python[name]
        outcomes[name] = {"cpp": cpp[name][0], "py": py_kind}
        stats["resource_cpp"] += cpp[name][0] == RESOURCE
        stats["resource_py"] += py_kind == RESOURCE
        kind = classify(source, cpp[name][0], cpp[name][1], py_kind, py_output)
        stats[kind] += 1
        if cpp[name][0] == "rendered" and py_kind == "rendered":
            both_rendered += 1
        if kind not in ("match", "nondeterministic"):
            divergent[kind].append((name, source, cpp[name], (py_kind, py_output)))

    # Inputs C++ rendered on the baseline run and now passes a bound on: a regression the cap hides otherwise
    regressed = []
    if args.baseline and args.baseline.is_file():
        before = json.loads(args.baseline.read_text(encoding="utf-8"))
        regressed = sorted(name for name, now in outcomes.items()
                           if now["cpp"] == RESOURCE and before.get(name, {}).get("cpp") == "rendered")
    stats["resource_regressed"] = len(regressed)
    if args.save_outcomes:
        args.save_outcomes.write_text(json.dumps(outcomes, sort_keys=True), encoding="utf-8")

    compared = sum(v for k, v in stats.items() if k not in ("cpp_missing", "resource_cpp", "resource_py", "resource_regressed"))
    share = f"both engines render {both_rendered} of {compared} inputs ({100 * both_rendered / max(compared, 1):.1f}%)"
    print(" ".join(f"{k}={v}" for k, v in sorted(stats.items())) + "; " + share)
    if args.out:
        with args.out.open("w", encoding="utf-8") as report:
            report.write(f"# {args.title}\n\n" + ", ".join(f"{k}: {v}" for k, v in sorted(stats.items())) + "\n\n" + share.capitalize() + ".\n")
            if regressed:
                report.write("\n## C++ rendered these on the baseline run and now passes a bound\n\n" + "".join(f"- {n}\n" for n in regressed))
            for kind, rows in sorted(divergent.items()):
                report.write(f"\n## {kind} ({len(rows)})\n")
                for name, source, (ck, co), (pk, po) in sorted(rows, key=lambda r: len(r[1])):
                    report.write(f"\n### {name}\n\n```jinja\n{source}\n```\n\n- C++ {ck}: `{co[:300]!r}`\n- Python {pk}: `{po[:300]!r}`\n")
    failures = []
    if stats["cpp_missing"]:
        failures.append(f"{stats['cpp_missing']} input(s) without a C++ outcome")
    if stats["cpp_crash"]:
        failures.append(f"the C++ replay crashed on {stats['cpp_crash']} input(s); replay them with jinja2cpp_fuzz_replay")
    if regressed:
        failures.append(f"{len(regressed)} input(s) C++ rendered on the baseline run now pass a bound: {', '.join(regressed[:10])}")
    # A replay that cannot start under the cap (an ASan build reserves terabytes of address space: use --memory-mb 0)
    # would otherwise pass as a corpus of inputs past their bounds
    if compared >= 10 and stats["resource_cpp"] * 2 > compared:
        failures.append(f"{stats['resource_cpp']} of {compared} inputs passed a bound in C++: is the replay able to run under --memory-mb?")
    for failure in failures:
        print(f"::error::differential check: {failure}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
