#!/usr/bin/env python3
"""Feature-parity matrix of the engine comparison (docs/tasks/0246).

Renders the parity corpus (test/parity/expected/*.json, Python Jinja2's output at the pinned
version) through Jinja2C++ and every rival engine that has a driver, and counts per area how
many cases each engine reproduces. Only the cases an engine can be asked about on equal terms
are used: the default Environment (a case that sets autoescape, an extension, an undefined
policy and so on is left out, as is every case that needs loader files).

A case matches when the engine renders exactly the text Python rendered, or when Python fails
and the engine reports an error too (the messages are not compared; the same rule as
test/parity/README.md). A crash, a hang or a memory outcome never matches.

  python3 bench/parity_matrix.py --driver build-rel/bench/robustness/robustness_driver \
      [--engines jinja2cpp,inja,minja,llama,jinjacpp] [--out parity.json]

The driver may be a release build: no sanitizer is needed to compare outputs. The result is
the input of bench/report.py (--parity).
"""

import argparse
import collections
import importlib.util
import json
import pathlib
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent


def load_robustness():
    spec = importlib.util.spec_from_file_location("robustness_run", HERE / "robustness" / "run.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def corpus(robustness):
    """[(area, case id, expected outcome, input line)] for the cases every engine can be given."""
    rows = []
    for path in sorted((ROOT / "test" / "parity" / "expected").glob("*.json")):
        if path.name == "index.json":
            continue
        data = json.loads(path.read_text(encoding="utf-8"))
        for case in data["cases"]:
            if case.get("templates") or case.get("env"):
                continue
            context = case.get("context")
            line = robustness.encode(case["template"].encode("utf-8"), context if isinstance(context, dict) else {})
            expected = ("error", None) if "error" in case else ("output", case["output"])
            rows.append((data["area"], case["id"], expected, line))
    return rows


def matches(expected, outcome, text):
    kind, output = expected
    if kind == "error":
        return outcome == "rejected"
    return outcome == "accepted" and text == output


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--driver", required=True, type=pathlib.Path)
    ap.add_argument("--engines", default=",".join(load_robustness().ENGINES))
    ap.add_argument("--memory-mb", type=int, default=1024)
    ap.add_argument("--deadline", type=float, default=10.0, help="seconds per input")
    ap.add_argument("--out", type=pathlib.Path)
    args = ap.parse_args()

    robustness = load_robustness()
    rows = corpus(robustness)
    lines = [row[3] for row in rows]
    areas = collections.Counter(row[0] for row in rows)
    result = {"cases": len(rows), "areas": dict(sorted(areas.items())), "engines": {}}
    with tempfile.TemporaryDirectory() as tmp:
        for engine in args.engines.split(","):
            record = {}
            robustness.run_engine(str(args.driver.resolve()), engine, lines, pathlib.Path(tmp),
                                  args.memory_mb, args.deadline, None, record)
            per_area = collections.Counter()
            outcomes = collections.Counter()
            for index, (area, _case, expected, _line) in enumerate(rows):
                outcome, text = record.get(index, ("crash", ""))
                outcomes[outcome] += 1
                if matches(expected, outcome, text):
                    per_area[area] += 1
            result["engines"][engine] = {"matching": {a: per_area.get(a, 0) for a in sorted(areas)},
                                         "total": sum(per_area.values())}
            print(f"{engine:10} {sum(per_area.values())}/{len(rows)} identical to Python Jinja2", file=sys.stderr)
    if args.out:
        args.out.write_text(json.dumps(result, indent=1) + "\n", encoding="utf-8")
    else:
        json.dump(result, sys.stdout, indent=1)
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
