#!/usr/bin/env python3
"""Builds the seed corpus for the fuzz targets (fuzz/README.md).

Seeds are the templates the project already has: every case of the parity corpus
(test/parity/expected/*.json, valid and invalid templates alike, plus the templates they
include), the template literals of the unit tests (test/*.cpp), test/test_data and the
regression inputs in fuzz/regressions/. Files are named by content hash, as libFuzzer
names its own, so re-running the script into a grown corpus only adds what is missing.

--generated N adds N templates of the grammar in generate_templates.py (docs/tasks/0095), with a
fixed seed so that every run writes the same ones: they give the structure-aware mutator deep,
well-formed templates to start from.

The untrusted, host, loader, alloc_failure, c_api and embed targets read a few bytes before the template
(fuzz_common.h, docs/tasks/0267); --prefix TARGET writes each seed with the default bytes and
once more with bytes picked from its hash, its delimiters rewritten to the ones they select.

The data and tools targets read documents, not templates (docs/tasks/0744): `--documents data` writes the JSON contexts
of the parity corpus and the hostile documents below, each under a few of data_target.cpp's templates, and
`--documents tools` writes them bare, with YAML ones.
"""
import argparse
import ast
import hashlib
import json
import pathlib
import re
import sys

import generate_templates

ROOT = pathlib.Path(__file__).resolve().parent.parent
MAX_SIZE = 4096  # fuzz_common.h MaxInputSize

RAW_STRING = re.compile(r'R"([^()\s\\]{0,16})\((.*?)\)\1"', re.S)
PLAIN_STRING = re.compile(r'L?"((?:[^"\\\n]|\\.)*)"')


def parity_templates():
    for path in sorted((ROOT / "test/parity/expected").glob("*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        for case in data.get("cases", []):
            if isinstance(case.get("template"), str):
                yield case["template"]
            for text in (case.get("templates") or {}).values():
                if isinstance(text, str):
                    yield text


def unit_test_templates():
    for path in sorted((ROOT / "test").glob("*.cpp")):
        source = path.read_text(encoding="utf-8", errors="replace")
        for match in RAW_STRING.finditer(source):
            yield match.group(2)
        for match in PLAIN_STRING.finditer(source):
            body = match.group(1)
            if "{{" not in body and "{%" not in body and "{#" not in body:
                continue
            try:
                # C and Python escapes agree on everything the tests use
                yield ast.literal_eval('"' + body + '"')
            except (ValueError, SyntaxError):
                yield body


# fuzz_common.h DelimiterSet: variable start/end, block start/end, comment start/end
DELIMITERS = [
    ("{{", "}}", "{%", "%}", "{#", "#}"),
    ("${", "}", "<%", "%>", "<#", "#>"),
    ("\\VAR{", "}", "\\BLOCK{", "}", "\\#{", "}"),
    ("[[", "]]", "[%", "%]", "[#", "#]"),
]
DELIMITER_SHIFT = 4  # fuzz_common.h settings_byte
WIDE = 0x80
# The bytes before the template, and whether the target reads the wide bit
PREFIXES = {"untrusted": (1, True), "host": (1, True), "loader": (2, False), "alloc_failure": (3, False), "c_api": (2, False),
            "embed": (3, True)}
# fuzz_common.h gettext_bits: oldstyle, two bits of install style, i18nTrimmed and non-default filter policies. The loader target reads them above its
# `confined` bit, the allocation-failure target reads its spare wide bit as oldstyle with a FollowLoad install
GETTEXT_OLDSTYLE = 0x01
GETTEXT_MASK = 0x1F
I18N_MARKERS = (b"trans", b"gettext", b"_(")


# c_api_target.cpp: the data, callback answer and settings that may follow the template, and templates that call back
C_API_DATA = [b"", b'{"x": 1.5e3, "s": "\\ud83d\\ude00", "l": [[], {"a": [null, true]}], "d": {"": -0}, "users": []}', b'{"x": [1, 2', b"[]"]
C_API_ANSWERS = [b"", b"[1, 2, {\"a\": null}]", b"<b>text</b>", b"123456789012345678901234567890", b"{"]
C_API_SETTINGS = [b"", b'{"trimBlocks": true, "undefinedPolicy": "chainable", "extensions": {"i18nNewstyle": true}}',
                  b'{"autoescapeSelector": {"enabledExtensions": ["html"]}, "cacheSize": 0}', b'{"limits": {"maxRange": -1}}', b'{"nosuch": 1}']
C_API_TEMPLATES = [
    b"{{ identity(1, l, k=d) }}{{ kw(a=users, b='\\x00\"<').kwargs.a }}",
    b"{{ make(3).title }}{{ add(1, x)['items'][1] }}{% if x is positive %}{{ s|twice }}{% endif %}",
    b"{% for i in range(3) %}{{ lookup(i) }}{{ concat(loop.index, ints) }}{% endfor %}",
    b"{% include 'dir/header' %}{% include ['what', 'nothing', 'fail'] ignore missing %}{% import 'dir/macros' as m %}{{ m.m(identity) }}",
    b"{{ l|map('twice')|list }}{{ users|selectattr('age', 'positive')|list }}{{ fail(1) }}",
    b"{% set ns = namespace(a=l) %}{% set ns.a = [ns.a, identity(ns.a)] %}{{ identity(ns.a) }}{{ kw(**d) }}",
]


# embed_target.cpp: templates over its host objects, chat variables and module exports
EMBED_TEMPLATES = [
    b"{{ hm.k }}{{ hm['in'].b }}{% for k, v in hm.items() %}{{ k }}={{ v }}{% endfor %}{{ hm.clear_all() }}{{ hm|length }}{{ hm|tojson }}",
    b"{% for i in hs %}{{ i }}{{ hs.clear_all() if loop.index == 2 }}{% endfor %}{{ hs|list }}{{ hs[-1] }}{{ hs[1:] }}",
    b"{% set y = hs[1] %}{% do hs.clear_all() %}{{ y.a }}{{ y }}{% do hm.update({'k': [hm]}) %}{{ hm.k }}",
    b"{{ hn.next.next }}{{ hn + 2 }}{{ -hn }}{{ hn < 7 }}{{ hn(x, s) }}{{ [hn, 5]|unique|list }}{{ {hn: 1}[5] }}{{ hn|e }}",
    b"{% macro f(a, b=[1]) %}{% do b.append(a) %}{{ b }}{{ caller() if caller }}{% endmacro %}{% set ns = namespace(f=f, l=l) %}{% set g = ns %}",
    b"{% set c = cycler('a', 'b') %}{% set j = joiner() %}{% set d2 = {'d': d, 'c': c} %}{% macro m() %}{{ c.next() }}{{ d2 }}{% endmacro %}{{ m() }}",
    b"{% extends 'base' %}{% block content %}{{ super() }}{% set z = self.other %}{% endblock %}{% macro top() %}{{ x }}{% endmacro %}",
    b"{% for m in messages %}{% if m.role == 'assistant' %}{% generation %}{{ m.content }}{% endgeneration %}{% else %}{{ bos_token ~ m.content }}{% endif %}{% endfor %}",
    b"{{ strftime_now('%Y-%m-%d %H') }}{{ raise_exception('no') if x > 5 }}{{ messages|tojson(indent=2) }}{{ messages[0].content|neutralize|fence }}",
    b"{{ s.upper() }}{{ s.__class__ }}{{ s|attr('__init__') }}{{ 2 ** x }}{{ -x }}{{ '{0.a}'.format(hm) }}{{ '{a}'.format_map(d) }}{{ n }}",
    b"{{ words|pack(5)|list }}{{ s|count_tokens }}{{ s|truncate_tokens(2) }}{% do l.append(1) %}{{ l }}{% do d.update(z=1) %}{{ d }}",
    b"{% import 'macros' as mac %}{% set q = mac.m %}{% call q(1) %}{{ hs }}{% endcall %}{{ html|identity }}{{ x|hn }}",
]

DOCUMENTS = [
    b'{"a": {"b": "<b>x</b>"}, "k<": "it\'s & \\u003c", "n": null, "t": [true, false, []]}',
    b'[{"a": 1, "c": "<"}, {"a": "1"}, {"a": null}, {}]',
    b'[1, -0.0, 1e308, 5e-324, 9223372036854775807, -9223372036854775808, 18446744073709551615, 123456789012345678901234567890]',
    b'["b", "A", "\\u0000", "\\ud83d\\ude00", "\\u2028", "\xc3\x9f", "<script>alert(1)</script>", ""]',
    b'"&lt;b&gt; <a href=\'x\'> %s {} {{ x }} \\n http://x.y/<z> a@b.c"',
    b'{"items": 1, "keys": [2], "a": [3, {"a": 4}], "": "", "a": "last"}',
    b"[[1, 2], [3, 4], [[5], {}]]",
    b"[" * 200 + b"]" * 200,
    b"0", b"-12.50", b"true", b"null", b'""', b"{}", b"[]", b"<b>not json</b> & 'quotes' \xff",
]
YAML_DOCUMENTS = [
    b"a: &x [1, 0755, 0x1F, 1_000, .inf, -.NaN, 1:30, 2001-12-14]\nb: *x\nc: {<<: {d: yes, e: Off}, f: ~}\n",
    b"- |\n  text <b>\n   more\n- >-\n  folded\n  line\n- 'it''s'\n- \"\\x41\\u263A\\n\"\n- !!str 12\n- !!int '7'\n",
    b"a: &a [x, x]\nb: &b [*a, *a]\nc: &c [*b, *b]\nd: [*c, *c]\n",
    b"base: &b {k: 1, l: 2}\nm:\n  <<: [*b, {n: 3}]\n  k: 9\n? [complex, key]\n: v\n",
    b"--- \na: 123456789012345678901234567890\nb: 1e400\nc: 1.5e3\n...\n", b"%YAML 1.1\n---\n- a\n---\n- b\n", b"a: b: c\n", b"!!binary aGk=\n", b"&a [*a]\n",
]
DATA_TEMPLATES = 29  # data_target.cpp Templates


def documents(target):
    """Inputs of the data or the tools target"""
    found = list(DOCUMENTS)
    for path in sorted((ROOT / "test/parity/expected").glob("*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        for case in data.get("cases", []):
            found += [json.dumps(value).encode() for value in (case.get("context") or {}).values()]
    found = list(dict.fromkeys(found))
    if target == "tools":
        yield from found + YAML_DOCUMENTS
        return
    for doc in DOCUMENTS:
        yield from (bytes([template]) + doc for template in range(DATA_TEMPLATES))
    for doc in found:
        digest = hashlib.sha1(doc).digest()
        yield from (bytes([digest[n] % DATA_TEMPLATES]) + doc for n in range(3))
    # The input's own template after a NUL
    for doc in DOCUMENTS[:6]:
        for template in EMBED_TEMPLATES:
            yield b"\0" + doc + b"\0" + re.sub(rb"\b(hm|hs|messages|d|l)\b", b"x", template)


def with_delimiters(data, index):
    pattern = re.compile(b"{{|}}|{%|%}|{#|#}")
    table = dict(zip(DELIMITERS[0], DELIMITERS[index]))
    return pattern.sub(lambda m: table[m.group(0).decode()].encode(), data)


def prefixed(data, target):
    """The seed with the default prefix, and with one picked from its hash"""
    length, wide = PREFIXES[target]
    yield bytes(length) + data
    digest = hashlib.sha1(data).digest()
    settings = digest[0] if wide else digest[0] & ~WIDE
    body = with_delimiters(data, (settings >> DELIMITER_SHIFT) & 3)
    # A template that uses gettext also gets an oldstyle seed, so the corpus reaches that parser (docs/tasks/0534)
    i18n = any(marker in data for marker in I18N_MARKERS)
    if target == "loader":
        yield bytes([settings, (digest[1] & 1) | ((digest[2] & GETTEXT_MASK) << 1)]) + body
        if i18n:
            yield bytes([0, GETTEXT_OLDSTYLE << 1]) + data
    elif target == "alloc_failure":
        # Small templates make a few hundred allocations; the fuzzer grows the count from there
        yield bytes([digest[1], 0, settings | (digest[2] & WIDE)]) + body
        if i18n:
            yield bytes([digest[1], 0, WIDE]) + data
    elif target == "embed":
        yield bytes([settings, digest[1], digest[2]]) + body
        yield bytes([0, 1 << (digest[3] % 8), digest[4] & 0x13]) + data
    elif target == "c_api":
        parts = [body] + [choices[digest[2 + n] % len(choices)] for n, choices in enumerate((C_API_DATA, C_API_ANSWERS, C_API_SETTINGS))]
        yield bytes([settings, digest[1] & 0x7F]) + b"\0".join(parts)
    else:
        yield bytes([settings]) + body


def file_templates(directory):
    if directory.is_dir():
        for path in sorted(directory.iterdir()):
            if path.is_file() and not path.name.startswith("."):
                yield path.read_bytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("out", type=pathlib.Path, help="corpus directory (created if missing)")
    parser.add_argument("--prefix", choices=sorted(PREFIXES),
                        help="write the seeds for this target, with its prefix bytes")
    parser.add_argument("--documents", choices=["data", "tools"], help="write documents for this target instead of templates")
    parser.add_argument("--parity-only", action="store_true",
                        help="only the parity corpus: differential.py --known skips what it already covers")
    parser.add_argument("--generated", type=int, default=0, metavar="N",
                        help="add N templates from generate_templates.py (not with --parity-only)")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)

    sources = [documents(args.documents)] if args.documents else [parity_templates()]
    if args.prefix == "embed":
        sources.append(EMBED_TEMPLATES)
    if args.prefix == "c_api":
        sources.append(C_API_TEMPLATES)
    if not args.parity_only and not args.documents:
        sources += [unit_test_templates(), file_templates(ROOT / "test/test_data"), file_templates(ROOT / "fuzz/regressions")]
        # Not filtered through Python Jinja2, so the seeds do not depend on it being installed
        sources.append(generate_templates.generate(args.generated, generate_templates.DEFAULT_SEED, lambda source: True))
    added = total = 0
    for source in sources:
        for item in source:
            data = item if isinstance(item, bytes) else item.encode("utf-8", errors="surrogatepass")
            if not data:
                continue
            for seed in prefixed(data, args.prefix) if args.prefix else [data]:
                if len(seed) > MAX_SIZE:
                    continue
                total += 1
                target = args.out / hashlib.sha1(seed).hexdigest()
                if not target.exists():
                    target.write_bytes(seed)
                    added += 1
    print(f"{total} seeds, {added} new files in {args.out}", file=sys.stderr)


if __name__ == "__main__":
    main()
