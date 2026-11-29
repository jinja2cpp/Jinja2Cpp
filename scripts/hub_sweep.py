#!/usr/bin/env python3
"""Render the chat templates of the most-downloaded Hugging Face models with Jinja2C++ and transformers.

docs/tasks/0614. test/chat_templates holds 72 templates checked byte for byte; this sweep asks the
wider question: of the templates the top N ungated text-generation models on the Hub ship, how
many does Jinja2C++ render exactly as transformers does?

Steps:

1. ``fetch``: list the top N models by downloads (huggingface_hub, ``gated=False``), take each
   one's chat templates the way transformers loads them (``chat_template.jinja`` and
   ``additional_chat_templates/*.jinja``, else ``chat_template`` in ``tokenizer_config.json``, a
   string or a list of named templates, else ``chat_template.json``), and keep each distinct text
   once, by sha256, with the models, revisions and licenses it came from (``index.json``).
2. ``render``: render every template with test/chat_templates' conversations through transformers'
   own environment (test/chat_templates/generate.py, the oracle of the corpus) and through the
   Python module's ``chat_template_environment()`` (``ConfigureForChatTemplates``, no fallback to
   Python Jinja2), each template in a child process so that a crash or a hang is one template's
   result, not the sweep's.
3. Report: per unique template ``identical`` (every render matches), ``divergent`` (a render's
   text or failure differs), ``rejected`` (Jinja2C++ cannot load a template transformers renders)
   or ``crashed`` (the child died or timed out), with a minimal diff for each divergence, in
   ``report.md`` and ``report.json``.

A template whose sha256 is in test/chat_templates/SOURCES.json is in the corpus, where
divergences.txt names the task of each divergence; the sweep counts its divergences as known. Any
other divergent, rejected or crashed template is new, and ``--fail-on-new`` (the workflow) fails:
add it to the corpus (test/chat_templates/hub/README.md) with its divergences.txt lines.

    pip install -r test/parity/requirements.txt -r test/chat_templates/requirements.txt \
        -r test/chat_templates/hub/requirements.txt
    PYTHONPATH=build-py/python python3 scripts/hub_sweep.py --top 500 --work /tmp/hub
    # offline: every *.jinja in a directory stands for one model
    PYTHONPATH=build-py/python python3 scripts/hub_sweep.py --from-dir test/chat_templates/templates --work /tmp/hub
"""
import argparse
import concurrent.futures
import datetime
import hashlib
import importlib.util
import json
import os
import pathlib
import subprocess
import sys
import time

sys.dont_write_bytecode = True
ROOT = pathlib.Path(__file__).resolve().parents[1]
CHAT = ROOT / "test" / "chat_templates"
# Seconds one template's renders (both engines) may take in its child process
TIMEOUT = 120
# Characters of context around the first difference of a divergent render
CONTEXT = 60


def load_generate():
    """test/chat_templates/generate.py, the oracle and the conversations of the corpus."""
    spec = importlib.util.spec_from_file_location("chat_generate", CHAT / "generate.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def sha256(text):
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


# ---------------------------------------------------------------------------------------------
# fetch


def license_of(info):
    for tag in info.tags or []:
        if tag.startswith("license:"):
            return tag.split(":", 1)[1]
    return None


def templates_of(api, repo, revision, files):
    """The named chat templates a repo ships, as transformers loads them: {name: text}."""
    from huggingface_hub import hf_hub_download

    def read(name):
        return pathlib.Path(hf_hub_download(repo, name, revision=revision)).read_text(encoding="utf-8")

    found = {}
    if "chat_template.jinja" in files:
        found["default"] = read("chat_template.jinja")
    for name in sorted(files):
        if name.startswith("additional_chat_templates/") and name.endswith(".jinja"):
            found[name[len("additional_chat_templates/"):-len(".jinja")]] = read(name)
    if found:
        return found
    if "tokenizer_config.json" in files:
        template = json.loads(read("tokenizer_config.json")).get("chat_template")
        if isinstance(template, str):
            return {"default": template}
        if isinstance(template, list):
            return {t["name"]: t["template"] for t in template if isinstance(t, dict) and isinstance(t.get("template"), str)}
    if "chat_template.json" in files:
        template = json.loads(read("chat_template.json")).get("chat_template")
        if isinstance(template, str):
            return {"default": template}
    return {}


def fetch(top, work, jobs):
    """Fetch the templates of the top `top` ungated text-generation models into work/templates."""
    from huggingface_hub import HfApi
    from huggingface_hub.utils import GatedRepoError, HfHubHTTPError, RepositoryNotFoundError

    api = HfApi()
    # Over-ask: a few listed models turn out gated or gone; the sweep keeps the first `top` it can read
    infos = list(api.list_models(pipeline_tag="text-generation", sort="downloads", gated=False, limit=top + top // 5 + 20,
                                 expand=["downloads", "gated", "sha", "siblings", "tags"]))

    def one(info):
        files = {s.rfilename for s in info.siblings or []}
        try:
            return info, templates_of(api, info.id, info.sha, files), None
        except (GatedRepoError, RepositoryNotFoundError) as e:
            return info, None, type(e).__name__
        except (HfHubHTTPError, OSError, ValueError) as e:  # a broken file is one model's result
            return info, None, f"{type(e).__name__}: {str(e)[:200]}"

    models, unique = [], {}
    readable = [i for i in infos if not i.gated][: top + top // 5 + 20]
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        for info, found, error in pool.map(one, readable):
            if len([m for m in models if m["error"] is None]) >= top:
                break
            model = {"id": info.id, "revision": info.sha, "downloads": info.downloads, "license": license_of(info),
                     "templates": {}, "error": error}
            for name, text in (found or {}).items():
                digest = sha256(text)
                model["templates"][name] = digest
                entry = unique.setdefault(digest, {"sha256": digest, "models": []})
                entry["models"].append({"id": info.id, "name": name, "revision": info.sha, "license": model["license"],
                                        "origin": f"https://huggingface.co/{info.id}/tree/{info.sha}"})
                (work / "templates").mkdir(parents=True, exist_ok=True)
                (work / "templates" / f"{digest}.jinja").write_text(text, encoding="utf-8")
            models.append(model)
    return {"source": "hub", "top": top, "fetched": datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"),
            "models": models, "templates": list(unique.values())}


def from_dir(directory, work):
    """Every *.jinja in `directory` as one model's template: the sweep without the Hub."""
    models, unique = [], {}
    (work / "templates").mkdir(parents=True, exist_ok=True)
    for path in sorted(directory.glob("*.jinja")):
        text = path.read_text(encoding="utf-8")
        digest = sha256(text)
        models.append({"id": path.stem, "revision": None, "downloads": None, "license": None, "templates": {"default": digest}, "error": None})
        unique.setdefault(digest, {"sha256": digest, "models": []})["models"].append(
            {"id": path.stem, "name": "default", "revision": None, "license": None, "origin": str(path)})
        (work / "templates" / f"{digest}.jinja").write_text(text, encoding="utf-8")
    return {"source": str(directory), "top": len(models), "fetched": None, "models": models, "templates": list(unique.values())}


# ---------------------------------------------------------------------------------------------
# render (in a child process: --child TEMPLATE CONTEXTS)


def child(template_path, contexts_path):
    """Render one template with every conversation through both engines; JSON on stdout."""
    gen = load_generate()
    from transformers.utils import chat_template_utils

    import jinja2cpp
    from jinja2cpp.integrations import transformers as integration

    chat_template_utils.datetime = gen._FixedClock
    source = pathlib.Path(template_path).read_text(encoding="utf-8")
    contexts = json.loads(pathlib.Path(contexts_path).read_text(encoding="utf-8"))
    env = integration.chat_template_environment(lambda: gen.FIXED_NOW.timestamp())
    result = {"load_error": None, "renders": {}}
    try:
        template = env.from_string(source)
    except jinja2cpp.TemplateError as e:
        template = None
        result["load_error"] = f"{type(e).__name__}: {e}"
    for cid, ctx in contexts.items():
        want = gen.render(source, ctx)
        want.pop("generation", None)  # the assistant mask goes through transformers' template in the module
        if template is None:
            got = {"error": "load"}
        else:
            try:
                got = {"output": template.render(**ctx)}
            # TypeError and ValueError where Jinja2 raises them (docs/tasks/0432)
            except (jinja2cpp.TemplateError, TypeError, ValueError) as e:
                got = {"error": type(e).__name__, "message": str(e)}
        result["renders"][cid] = {"transformers": want, "jinja2cpp": got}
    json.dump(result, sys.stdout, ensure_ascii=False)


def compare(want, got):
    """How Jinja2C++'s result differs from transformers' (chat_template_test.cpp Compare); "" when they agree."""
    if "output" in want:
        if "output" not in got:
            return "rejects"
        return "" if got["output"] == want["output"] else "output"
    if "output" in got:
        return "accepts"
    if want["error"] == "TemplateError" and "message" in want and want["message"] not in got.get("message", ""):
        return "message"
    return ""


def minimal_diff(want, got):
    """The first difference of two renders, with CONTEXT characters around it."""
    if "output" not in want or "output" not in got:
        describe = lambda r: r["output"][:200] if "output" in r else f"{r['error']}: {r.get('message', '')}"[:300]
        return {"transformers": describe(want), "jinja2cpp": describe(got)}
    a, b = want["output"], got["output"]
    at = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
    start = max(0, at - CONTEXT)
    return {"offset": at, "transformers": a[start:at + CONTEXT], "jinja2cpp": b[start:at + CONTEXT]}


def render_one(template_file, contexts_file):
    env = dict(os.environ, TRANSFORMERS_VERBOSITY="error")
    started = time.monotonic()
    try:
        proc = subprocess.run([sys.executable, __file__, "--child", str(template_file), str(contexts_file)],
                              capture_output=True, text=True, encoding="utf-8", timeout=TIMEOUT, env=env)
    except subprocess.TimeoutExpired:
        return {"status": "crashed", "detail": f"timeout after {TIMEOUT} s"}
    seconds = round(time.monotonic() - started, 2)
    if proc.returncode != 0:
        return {"status": "crashed", "seconds": seconds,
                "detail": f"exit {proc.returncode}: " + "\n".join(proc.stderr.strip().splitlines()[-15:])}
    data = json.loads(proc.stdout)
    diverging = {}
    for cid, pair in data["renders"].items():
        kind = compare(pair["transformers"], pair["jinja2cpp"])
        if kind:
            diverging[cid] = {"kind": kind, **minimal_diff(pair["transformers"], pair["jinja2cpp"])}
    renders = len(data["renders"])
    oracle_renders = any("output" in p["transformers"] for p in data["renders"].values())
    if data["load_error"] and oracle_renders:
        status = "rejected"
    elif diverging:
        status = "divergent"
    else:
        status = "identical"
    outputs = sum(1 for p in data["renders"].values() if "output" in p["transformers"])
    return {"status": status, "seconds": seconds, "renders": renders, "outputs": outputs, "load_error": data["load_error"], "diverging": diverging}


# ---------------------------------------------------------------------------------------------
# report


def corpus():
    """{sha256: corpus file} of test/chat_templates, and the ids divergences.txt lists."""
    sources = json.loads((CHAT / "SOURCES.json").read_text(encoding="utf-8"))
    listed = set()
    for raw in (CHAT / "divergences.txt").read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if line and not line.startswith("#"):
            listed.add(line.split()[0].removeprefix("wide."))
    return {e["sha256"]: e["file"] for e in sources["templates"]}, listed


def known(entry, in_corpus, listed):
    """Whether every divergence of a corpus template, a load rejection too, is a divergences.txt line (so owned by a task); a crash is always new."""
    stem = in_corpus.get(entry["sha256"], "").removesuffix(".jinja")
    if not stem:
        return False
    return all(f"{stem}.{cid.split(':', 1)[-1]}" in listed for cid in entry["result"].get("diverging", {})) \
        and entry["result"]["status"] != "crashed"


def write_report(index, work, gen_versions):
    in_corpus, listed = corpus()
    counts = {"identical": 0, "divergent": 0, "rejected": 0, "crashed": 0}
    # outputs: renders where transformers renders text; the others are failures both sides must share
    renders = {"total": 0, "outputs": 0, "diverging": 0}
    new = []
    for entry in index["templates"]:
        r = entry["result"]
        counts[r["status"]] += 1
        renders["total"] += r.get("renders", 0)
        renders["outputs"] += r.get("outputs", 0)
        renders["diverging"] += len(r.get("diverging", {}))
        entry["corpus"] = in_corpus.get(entry["sha256"])
        entry["known"] = r["status"] == "identical" or known(entry, in_corpus, listed)
        if not entry["known"]:
            new.append(entry)
    models = index["models"]
    with_template = [m for m in models if m["templates"]]
    summary = {
        "source": index["source"], "fetched": index["fetched"], "versions": gen_versions,
        "models": len(models), "models_unreadable": sum(1 for m in models if m["error"]),
        "models_with_template": len(with_template),
        "models_identical": sum(1 for m in with_template
                                if all(next(t for t in index["templates"] if t["sha256"] == d)["result"]["status"] == "identical"
                                       for d in m["templates"].values())),
        "unique_templates": len(index["templates"]), "counts": counts, "renders": renders, "new": len(new),
    }
    (work / "report.json").write_text(json.dumps({"summary": summary, **index}, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")

    lines = ["# Hub chat-template sweep (docs/tasks/0614)", ""]
    lines.append(f"Source: {index['source']}" + (f", fetched {index['fetched']}" if index["fetched"] else "")
                 + f"; transformers {gen_versions['transformers']}, Jinja2 {gen_versions['jinja2']}.")
    lines.append("")
    lines.append(f"**{counts['identical']} of {summary['unique_templates']} unique templates byte-identical** "
                 f"({renders['total'] - renders['diverging']} of {renders['total']} renders, of which transformers "
                 f"renders text in {renders['outputs']} and fails in the rest); "
                 f"{summary['models_identical']} of {summary['models_with_template']} models with a chat template "
                 f"render identically.")
    lines.append("")
    lines.append("| | templates |")
    lines.append("|---|---:|")
    for k, v in counts.items():
        lines.append(f"| {k} | {v} |")
    lines.append(f"| new (not in the corpus or not listed) | {len(new)} |")
    lines.append("")
    lines.append(f"Models: {summary['models']} read, {summary['models_with_template']} with a chat template, "
                 f"{summary['models_unreadable']} unreadable.")
    for entry in sorted(index["templates"], key=lambda e: (e["known"], e["result"]["status"] == "identical")):
        r = entry["result"]
        if r["status"] == "identical":
            continue
        first = entry["models"][0]
        lines += ["", f"## {first['id']} ({first['name']}): {r['status']}{'' if entry['known'] else ', NEW'}", ""]
        lines.append(f"sha256 `{entry['sha256']}`, corpus `{entry['corpus']}`, license {first['license']}, "
                     f"{len(entry['models'])} model(s): " + ", ".join(m["id"] for m in entry["models"][:8]))
        if r.get("detail"):
            lines += ["", "```", r["detail"], "```"]
        if r.get("load_error"):
            lines += ["", f"Load error: `{r['load_error'][:300]}`"]
        for cid, d in r.get("diverging", {}).items():
            lines += ["", f"- `{cid}` {d['kind']}" + (f" at offset {d['offset']}" if "offset" in d else ""),
                      f"  - transformers: `{json.dumps(d['transformers'], ensure_ascii=False)}`",
                      f"  - Jinja2C++: `{json.dumps(d['jinja2cpp'], ensure_ascii=False)}`"]
    (work / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return summary, new


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--top", type=int, default=500, help="models to read from the Hub (default 500)")
    parser.add_argument("--from-dir", type=pathlib.Path, help="sweep the *.jinja files of a directory instead of the Hub")
    parser.add_argument("--work", type=pathlib.Path, help="directory for templates/, index.json and the reports")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 2, help="parallel downloads and renders")
    parser.add_argument("--fail-on-new", action="store_true", help="exit 1 when a template diverges, is rejected or crashes and is not in the corpus")
    parser.add_argument("--print-new", action="store_true", help="print each new template's source in a GitHub Actions log group")
    parser.add_argument("--child", nargs=2, metavar=("TEMPLATE", "CONTEXTS"), help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.child:
        child(*args.child)
        return
    if not args.work:
        parser.error("--work is required")

    gen = load_generate()
    import jinja2
    import transformers

    if transformers.__version__ != gen.TRANSFORMERS_VERSION or jinja2.__version__ != gen.JINJA2_VERSION:
        sys.exit(f"need transformers {gen.TRANSFORMERS_VERSION} and jinja2 {gen.JINJA2_VERSION}, "
                 f"found {transformers.__version__} and {jinja2.__version__}")
    import jinja2cpp  # noqa: F401 - fail here, not in every child, when the module is missing

    args.work.mkdir(parents=True, exist_ok=True)
    index = from_dir(args.from_dir, args.work) if args.from_dir else fetch(args.top, args.work, min(args.jobs * 2, 16))
    contexts_file = args.work / "contexts.json"
    contexts_file.write_text(json.dumps(gen.build_contexts(), ensure_ascii=False), encoding="utf-8")
    (args.work / "index.json").write_text(json.dumps(index, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        futures = {pool.submit(render_one, args.work / "templates" / f"{e['sha256']}.jinja", contexts_file): e for e in index["templates"]}
        for future in concurrent.futures.as_completed(futures):
            futures[future]["result"] = future.result()

    summary, new = write_report(index, args.work, {"transformers": transformers.__version__, "jinja2": jinja2.__version__})
    print((args.work / "report.md").read_text(encoding="utf-8"))
    if args.print_new:
        for entry in new:
            print(f"::group::{entry['models'][0]['id']} {entry['sha256']}")
            print((args.work / "templates" / f"{entry['sha256']}.jinja").read_text(encoding="utf-8"))
            print("::endgroup::")
    print(json.dumps(summary, indent=1))
    if args.fail_on_new and new:
        sys.exit(f"{len(new)} new divergent, rejected or crashed template(s): see report.md and test/chat_templates/hub/README.md")


if __name__ == "__main__":
    main()
