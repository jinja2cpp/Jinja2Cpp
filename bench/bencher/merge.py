#!/usr/bin/env python3
"""Join the shards of a bare-metal run into one results.json of bench/run.py.

Reads what `bencher run --format json` printed for each shard of shard.py, and writes the file
that bench/report.py takes as --bare-metal. A benchmark given by several rounds gets the
median of its times, so a ratio is taken between medians.

Usage: merge.py --out results.json shard-1.json shard-2.json ...
"""
import argparse
import collections
import json
import pathlib
import statistics
import sys

from shard import MODULE


def report(path):
    """The report among the JSON documents and lines that the CLI prints"""
    text, decoder, at, found = path.read_text(encoding="utf-8"), json.JSONDecoder(), 0, None
    while (at := text.find("{", at)) >= 0:
        document, at = decoder.raw_decode(text, at)
        if "uuid" in document and "results" in document:
            found = document
    if not found:
        sys.exit(f"{path}: no Bencher report in it")
    return found


def values(node, out):
    """(benchmark, measure) -> value of every measure below `node`"""
    if isinstance(node, list):
        for item in node:
            values(item, out)
    elif isinstance(node, dict):
        if "benchmark" in node and "measures" in node:
            for measure in node["measures"]:
                metric = measure.get("metric") or measure["metrics"][0]
                out[(node["benchmark"]["name"], measure["measure"]["slug"])] = metric["value"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("shards", nargs="+", type=pathlib.Path)
    ap.add_argument("--out", required=True, type=pathlib.Path)
    args = ap.parse_args()

    rounds, cpus, pythons = collections.defaultdict(list), set(), set()
    context = {}
    for path in args.shards:
        found = {}
        values(report(path)["results"], found)
        for (name, measure), value in found.items():
            if name.startswith("cpu/"):
                cpus.add(name.split("/", 1)[1])
                context["num_cpus" if measure == "cores" else "mhz_per_cpu"] = round(value)
            elif name.startswith("python/"):
                pythons.add(name.split("/", 1)[1])
            else:
                rounds[(name, measure)].append(value)
    if len(cpus) != 1 or len(pythons) > 1:
        sys.exit(f"the shards ran on different machines or Pythons: {sorted(cpus)} {sorted(pythons)}")
    context["cpu"] = cpus.pop()
    results = {"cpp_context": context, "python_context": {"python_version": "".join(pythons)}, "cpp": {}, "cpp_cv": {},
               "python": {}, "engines": {}, "python_module": {}}
    for (name, measure), seen in sorted(rounds.items()):
        bench, engine = name.rsplit("/", 1)
        if engine == "jinja2cpp":
            results["cpp" if measure == "latency" else "cpp_cv"][bench] = statistics.median(seen)
        elif measure == "latency":
            times = {"python": results["python"], MODULE: results["python_module"]}.get(engine)
            (results["engines"].setdefault(engine, {}) if times is None else times)[bench] = statistics.median(seen)
    args.out.write_text(json.dumps(results, indent=1) + "\n", encoding="utf-8")
    print(f"{len(results['cpp'])} benchmarks of {len(args.shards)} shards on {context['cpu']}")


if __name__ == "__main__":
    main()
