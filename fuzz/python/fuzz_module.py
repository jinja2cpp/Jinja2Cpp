#!/usr/bin/env python3
"""Fuzzes the Python module's conversion of Python objects (docs/tasks/0746, fuzz/README.md).

The module (python/src) turns arbitrary Python objects into values of the engine and back, which no libFuzzer target
reaches. Each case builds a graph of odd objects from a seed (subclasses of the builtins, host objects whose methods
raise or change what is being read, generators, recursive containers), renders a template with it through Python Jinja2
and through jinja2cpp, and checks that

- the module neither crashes nor hangs (run it under AddressSanitizer and UBSan, below);
- both give the same output, or errors of the same class (not asked of a case whose objects change while they are read,
  as the two engines read in their own order);
- the module keeps no reference: once the context is dropped, every object of the graph is collected, and the exact
  dicts, lists and tuples have the references they had before.

    python3 fuzz/python/fuzz_module.py --seed 1 --cases 20000
    python3 fuzz/python/fuzz_module.py --seed 1 --case 137 -v    # one case again, with its template and objects

`jinja2cpp` is the one PYTHONPATH finds (build-py/python). Under ASan:

    LD_PRELOAD="$(clang++-18 -print-file-name=libclang_rt.asan-x86_64.so) $(g++ -print-file-name=libstdc++.so)" \\
        ASAN_OPTIONS=detect_leaks=0 PYTHONPATH=build-py-asan/python python3 fuzz/python/fuzz_module.py

The cases run in a worker process; one that dies or hangs is reported with its seed and case, and the run goes on
after it. The exit status is 1 when anything was found.
"""
import argparse
import collections
import collections.abc
import copy
import gc
import json
import os
import pathlib
import random
import re
import select
import subprocess
import sys
import time
import types
import weakref

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import generate_templates  # noqa: E402: fuzz/, next to this directory

EXTENSIONS = ["jinja2.ext.do", "jinja2.ext.loopcontrols", "jinja2.ext.i18n"]
# As fuzz/differential.py, which the grammar's templates are written for
SUPPORT_TEMPLATES = {
    "base": "<{% block content %}base{% endblock %}|{% block other %}{% endblock %}>",
    "header": "[{{ foo }}|{{ bar }}]",
    "macros": "{% macro m(a, b=2) %}{{ a }}-{{ b }}-{{ varargs }}-{{ kwargs }}{{ caller() if caller }}{% endmacro %}{% set v = 42 %}",
}


class Boom(Exception):
    """What a hostile method raises: both engines have to let it through"""


Pair = collections.namedtuple("Pair", "name age")


class Graph:
    """The objects of one case. Building the same case twice gives equal, separate graphs, one for each engine"""

    def __init__(self, rng, small_ints=False):
        self.rng = rng
        self.small_ints = small_ints  # for `**`, which Python computes without any bound
        self.hostile = False  # something changes while it is read: the outputs may differ
        self.refs = []        # weak references to what the graph made
        self.exact = []       # exact dicts, lists and tuples, for the reference count check
        self.notes = []

    def chance(self, p):
        return self.rng.random() < p

    def pick(self, *items):
        return self.rng.choice(items)

    def track(self, obj):
        try:
            self.refs.append(weakref.ref(obj))
        except TypeError:
            pass
        if type(obj) in (dict, list, tuple) and obj:
            self.exact.append(obj)
        return obj

    # Scalars

    def integer(self):
        small = (0, 1, -1, 2, 7, 42, 100)
        value = self.pick(*small) if self.small_ints else self.pick(*small, -(2 ** 63), 2 ** 63 - 1, 2 ** 64, -(2 ** 80), 10 ** 30)
        if self.chance(0.25):
            return self.track(IntSub(value))
        return value

    def number(self):
        if self.chance(0.6):
            return self.integer()
        value = self.pick(0.0, -0.0, 1.5, 2.567, -1.25, float("inf"), float("-inf"), float("nan"), 1e308, 5e-324)
        if self.chance(0.2):
            return self.track(FloatSub(value))
        return value

    def text(self):
        value = self.pick("", "a", "Hello World", "<b>&\"'</b>", "été ǅ ß İ", "a,b,c", " pad ", "\x00z", "\n\t", "𝒳 😀", "x" * 70, "name", "age")
        kind = self.rng.randrange(10)
        if kind == 0:
            return self.track(StrSub(value))
        if kind == 1:
            return self.markup(value)
        if kind == 2:
            return self.track(HtmlObject(value))
        return value

    def markup(self, value):
        import markupsafe

        return markupsafe.Markup(value)

    def scalar(self):
        return self.pick(lambda: None, lambda: self.pick(True, False), self.integer, self.number, self.text, self.text)()

    def key(self):
        kind = self.rng.randrange(8)
        if kind == 0:
            return self.rng.randrange(-3, 4)
        if kind == 1:
            return self.pick(None, True, 1.5, 2 ** 70)
        if kind == 2:
            return (self.rng.randrange(3), "k")
        if kind == 3:
            return self.track(StrSub(self.pick("a", "b", "name")))
        return self.pick("a", "b", "c", "name", "age", "items", "keys", "get", "__class__", "0", "été", "")

    # Containers

    def items(self, depth):
        return [self.value(depth - 1) for _ in range(self.pick(0, 1, 2, 2, 3, 5))]

    def list_(self, depth):
        items = self.items(depth)
        kind = self.rng.randrange(12)
        if kind == 0:
            return self.track(ListSub(items))
        if kind == 1:
            return self.track(tuple(items))
        if kind == 2:
            return self.track(Pair(self.text(), self.integer()))
        if kind == 3:
            return self.generator(items)
        if kind == 4:
            return self.track(Iterable(items))
        if kind == 5:
            return self.track(Sequence(items))
        if kind == 6:
            return self.pick(range(0), range(3), range(-5, 5, 3), range(2 ** 62, 2 ** 62 + 3))
        if kind == 7:
            return self.track(TupleSub(items))
        out = self.track(list(items))
        if self.chance(0.06):
            out.append(out)  # holds itself
            if type(out) is list and not any(out is kept for kept in self.exact):
                self.exact.append(out)
        return out

    def dict_(self, depth):
        pairs = [(self.key(), self.value(depth - 1)) for _ in range(self.pick(0, 1, 2, 2, 3, 5))]
        kind = self.rng.randrange(10)
        if kind == 0:
            return self.track(DictSub(pairs))
        if kind == 1:
            return self.track(Mapping(pairs))
        if kind == 2:
            return self.track(types.MappingProxyType(self.track(dict(pairs))))
        if kind == 3:
            return self.track(collections.OrderedDict(pairs))
        if kind == 4:
            return self.track(collections.defaultdict(int, pairs))
        if kind == 5:
            return self.track(OwnItems(pairs))
        out = self.track(dict(pairs))
        if self.chance(0.06):
            out["me"] = out
            if not any(out is kept for kept in self.exact):
                self.exact.append(out)
        return out

    def generator(self, items):
        def produce(values, fail_at):
            for i, item in enumerate(values):
                if i == fail_at:
                    raise Boom("generator")
                yield item

        fail_at = self.rng.randrange(len(items) + 1) if self.chance(0.1) else -1
        self.notes.append(f"generator of {len(items)}, fails at {fail_at}")
        # A second read sees what the first left, so how often each engine reads it shows
        return self.track(produce(items, fail_at))

    # Objects

    def record(self, depth):
        kind = self.rng.randrange(6)
        name, age = self.text(), self.integer()
        if kind == 0:
            return self.track(Record(name=name, age=age, city=self.value(depth - 1)))
        if kind == 1:
            return self.track(Slots(name, age))
        if kind == 2:
            return self.track(Pair(name, age))
        if kind == 3:
            return self.track(Dynamic({"name": name, "age": age}))
        if kind == 4:
            return self.track(Mapping([("name", name), ("age", age)]))
        return self.track({"name": name, "age": age})

    def hostile_object(self, depth):
        """One whose method raises, or changes a container while the engine reads it"""
        action = self.pick("raise", "raise", "mutate")
        method = self.pick("__len__", "__iter__", "__getitem__", "__getattr__", "__str__", "__repr__", "__bool__", "__eq__",
                           "__hash__", "__contains__", "__lt__", "__html__", "__int__", "__add__", "__call__", "items", "__reversed__")
        target = None
        if action == "mutate":
            self.hostile = True
            target = [self.scalar() for _ in range(3)] if self.chance(0.5) else {k: self.scalar() for k in ("a", "b", "name")}
            target = self.track(target)
        self.notes.append(f"{action} in {method}")
        obj = make_hostile(method, action, target, self.value(depth - 1))
        self.track(obj)
        if target is not None and self.chance(0.7):
            # The object sits in the container it changes
            if isinstance(target, list):
                target.insert(self.rng.randrange(len(target) + 1), obj)
            else:
                target[self.pick("a", "b", "c", "name")] = obj
            return target
        return obj

    def value(self, depth):
        if depth <= 0 or self.chance(0.4):
            return self.scalar()
        kind = self.rng.randrange(10)
        if kind < 3:
            return self.list_(depth)
        if kind < 5:
            return self.dict_(depth)
        if kind == 5:
            return self.record(depth)
        if kind == 6:
            return self.hostile_object(depth)
        if kind == 7:
            return self.track(Callee(self.value(depth - 1)))
        if kind == 8:
            return self.track(Iterable(self.items(depth)))
        return self.scalar()

    def odd(self, plain):
        """A stand-in for `plain`, a value of differential.py's context, of about its shape"""
        kind = self.rng.randrange(10)
        if kind == 0:
            return self.value(3)
        if kind == 1:
            return self.hostile_object(2)
        if isinstance(plain, bool) or plain is None:
            return self.scalar()
        if isinstance(plain, int):
            return self.integer()
        if isinstance(plain, float):
            return self.number()
        if isinstance(plain, str):
            return self.text()
        if isinstance(plain, list):
            if plain and isinstance(plain[0], dict):
                return self.track([self.record(2) for _ in range(self.pick(1, 2, 3))])
            out = [copy.copy(self.pick(*plain)) if self.chance(0.7) else self.value(1) for _ in range(len(plain))]
            shape = self.rng.randrange(6)
            if shape == 0:
                return self.track(ListSub(out))
            if shape == 1:
                return self.track(tuple(out))
            if shape == 2:
                return self.generator(out)
            if shape == 3:
                return self.track(Sequence(out))
            return self.track(out)
        if isinstance(plain, dict):
            out = {k: self.integer() if self.chance(0.7) else self.value(1) for k in plain}
            shape = self.rng.randrange(5)
            if shape == 0:
                return self.track(DictSub(out.items()))
            if shape == 1:
                return self.track(Mapping(out.items()))
            if shape == 2:
                return self.track(OwnItems(out.items()))
            return self.track(out)
        return self.value(2)


class IntSub(int):
    pass


class FloatSub(float):
    pass


class StrSub(str):
    pass


class ListSub(list):
    pass


class TupleSub(tuple):
    pass


class DictSub(dict):
    pass


class OwnItems(dict):
    """A dict subclass with its own items(), which dictsort, items and tojson have to read"""

    def items(self):
        return [(k, v) for k, v in reversed(list(dict.items(self)))]


class Mapping(collections.abc.Mapping):
    def __init__(self, pairs):
        self._data = dict(pairs)

    def __getitem__(self, key):
        return self._data[key]

    def __iter__(self):
        return iter(self._data)

    def __len__(self):
        return len(self._data)

    def __repr__(self):
        return f"Mapping({self._data!r})"


class Sequence(collections.abc.Sequence):
    def __init__(self, items):
        self._items = list(items)

    def __getitem__(self, index):
        return self._items[index]

    def __len__(self):
        return len(self._items)

    def __repr__(self):
        return f"Sequence({self._items!r})"


class Iterable:
    def __init__(self, items):
        self._items = list(items)

    def __iter__(self):
        return iter(self._items)

    def __repr__(self):
        return f"Iterable({len(self._items)})"


class Record:
    def __init__(self, **attributes):
        self.__dict__.update(attributes)

    @property
    def label(self):
        return f"{self.name}:{self.age}"

    @property
    def broken(self):
        raise Boom("property")

    def greet(self, other="you"):
        return f"hi {other}"

    def __repr__(self):
        return f"Record({self.__dict__!r})"


class Slots:
    __slots__ = ("name", "age", "__weakref__")

    def __init__(self, name, age):
        self.name, self.age = name, age

    def __repr__(self):
        return f"Slots({self.name!r}, {self.age!r})"


class Dynamic:
    def __init__(self, attributes):
        self._attributes = attributes

    def __getattr__(self, name):
        try:
            return self.__dict__["_attributes"][name]
        except KeyError:
            raise AttributeError(name) from None

    def __repr__(self):
        return f"Dynamic({self._attributes!r})"


class HtmlObject:
    def __init__(self, value):
        self._value = value

    def __html__(self):
        return f"<i>{self._value}</i>"

    def __str__(self):
        return f"plain {self._value}"


class Callee:
    def __init__(self, result):
        self._result = result

    def __call__(self, *args, **kwargs):
        return self._result if not args else args[0]

    def __repr__(self):
        return "Callee()"


def make_hostile(method, action, target, payload):
    """An instance of a class whose `method` raises Boom or changes `target`, and otherwise behaves as a small
    container of `payload`"""
    defaults = {
        "__len__": lambda self: 2,
        "__iter__": lambda self: iter([payload, 1]),
        "__getitem__": lambda self, key: {0: payload, 1: 1, "name": payload, "age": 3}[key],
        "__str__": lambda self: "hostile",
        "__repr__": lambda self: "Hostile()",
        "__bool__": lambda self: True,
        "__eq__": lambda self, other: other is self,
        "__hash__": lambda self: 17,
        "__contains__": lambda self, item: item == 1,
        "__lt__": lambda self, other: True,
        "__html__": lambda self: "<hostile>",
        "__int__": lambda self: 3,
        "__add__": lambda self, other: payload,
        "__call__": lambda self, *args, **kwargs: payload,
        "items": lambda self: [("name", payload)],
        "__reversed__": lambda self: iter([1, payload]),
    }

    def missing(name):
        raise AttributeError(name)

    defaults["__getattr__"] = lambda self, name: payload if name in ("name", "age", "x") else missing(name)
    original = defaults[method]

    def misbehave(self, *args, **kwargs):
        if action == "raise":
            raise Boom(method)
        if isinstance(target, list):
            if len(target) > 6:
                del target[:]
            else:
                target.extend(["new", len(target)])
                del target[0]
        elif len(target) > 6:
            target.clear()
        else:
            target.pop(next(iter(target), None), None)
            target[f"new{len(target)}"] = len(target)
        return original(self, *args, **kwargs)

    members = dict(defaults) if method in ("__len__", "__iter__", "__getitem__") else {
        name: defaults[name] for name in ("__str__", "__repr__", "__hash__", "__eq__")}
    members[method] = misbehave
    return type("Hostile", (), members)()


# Templates that walk the ways an object crosses: printing, loops, filters, tests, operators, calls, modules

CONVERSIONS = [
    "{{ o }}", "{{ o|string }}", "{{ o|pprint }}", "{{ [o, p] }}", "{{ {'k': o} }}", "{{ (o, p) }}", "{{ o|e }}", "{{ o|safe }}",
    "{% for x in o %}{{ x }};{% endfor %}", "{% for x in o %}{{ loop.index }}/{{ loop.length }} {{ x }};{% else %}-{% endfor %}",
    "{% for a, b in o %}{{ a }}={{ b }};{% endfor %}", "{% for x in o %}{% for y in o %}{{ y }}{% endfor %}{% endfor %}",
    "{% for x in o recursive %}{{ x }}{% if x is iterable and x is not string and loop.depth < 4 %}({{ loop(x) }}){% endif %}{% endfor %}",
    "{{ o|length }}", "{{ o|list }}", "{{ o|list|length }}{{ o|list }}", "{{ o|sort }}", "{{ o|reverse|list }}", "{{ o|unique|list }}",
    "{{ o|join(',') }}", "{{ o|join(d=', ', attribute='name') }}", "{{ o|map('string')|list }}", "{{ o|map(attribute='name')|list }}",
    "{{ o|selectattr('age')|list }}", "{{ o|sum(attribute='age') }}", "{{ o|sum(start=[]) }}", "{{ o|min }}|{{ o|max }}",
    "{{ o|first }}|{{ o|last }}", "{{ o|batch(2)|list }}", "{{ o|slice(2)|list }}", "{{ o|groupby('age') }}", "{{ o|tojson }}",
    "{{ o|dictsort }}", "{{ o|items|list }}", "{{ o|xmlattr }}", "{{ o|urlencode }}", "{{ o|int }}|{{ o|float }}", "{{ o|abs }}", "{{ o|round }}",
    "{{ o|count }}", "{{ o|wordcount }}", "{{ o|trim }}|{{ o|upper }}", "{{ o|replace('a', 'b') }}", "{{ o|format(p) }}",
    "{{ '%s|%r'|format(o, p) }}", "{{ '{0}|{1!r}'.format(o, p) }}", "{{ '%(name)s' % o }}", "{{ o|filesizeformat }}",
    "{{ o.name }}|{{ o.age }}", "{{ o['name'] }}|{{ o[0] }}|{{ o[-1] }}", "{{ o[1:3] }}", "{{ o[::-1] }}", "{{ o.missing|default('m') }}",
    "{{ o.label }}|{{ o.greet(p) }}", "{{ o.items() }}", "{% for k, v in o.items() %}{{ k }}:{{ v }};{% endfor %}", "{{ o.keys()|list }}|{{ o.values()|list }}",
    "{{ o.get('a', p) }}", "{{ o|attr('name') }}",
    "{{ o is defined }}{{ o is none }}{{ o is string }}{{ o is mapping }}{{ o is sequence }}{{ o is iterable }}{{ o is callable }}{{ o is number }}",
    "{{ o is integer }}{{ o is float }}{{ o is boolean }}{{ o is escaped }}{{ o is true }}{{ o is false }}",
    "{{ o == p }}|{{ o != p }}|{{ o in p }}|{{ p in o }}", "{{ o < p }}", "{{ o + p }}", "{{ o * 2 }}", "{{ o - p }}", "{{ -o }}", "{{ o ~ p }}",
    "{% if o %}t{% else %}f{% endif %}{{ not o }}{{ o or p }}", "{{ o is sameas o }}{{ o is eq p }}",
    "{{ o() }}", "{{ o(p, k=o) }}", "{{ f(o) is sameas o }}", "{{ f(o) }}|{{ f(v=[o, p]) }}", "{{ f(*o) }}", "{{ f(**o) }}",
    "{{ f(namespace(a=o)) }}", "{% set a = [o, (p, o), {'x': o}] %}{{ f(a) }}{{ a }}", "{{ f(o.items()) }}", "{{ f(loop) if false }}{% for x in [1] %}{{ f([x, o]) }}{% endfor %}",
    "{% macro m(a, b=p) %}{{ a }}{{ b }}{{ varargs }}{{ kwargs }}{% endmacro %}{{ m(o) }}{{ m(*o) }}",
    "{% macro m() %}{{ varargs }}{{ kwargs }}{% endmacro %}{{ m(**o) }}",
    "{% set ns = namespace(v=o) %}{% for i in [1, 2] %}{% set ns.v = [ns.v] %}{% endfor %}{{ ns.v }}",
    "{% set x = o %}{% do x.append(p) %}{{ x }}{{ o }}", "{% do o.update(a=p) %}{{ o }}", "{% do o.pop() %}{{ o }}",
    "{% for x in o %}{% do o.append(x) if loop.index < 4 %}{{ x }}{% endfor %}",
    "{% set c = cycler(*o) %}{{ c.next() }}{{ c.next() }}{{ c.current }}", "{% include 'header' %}{% import 'macros' as mac %}{{ mac.m(o) }}",
    "{% autoescape true %}{{ o }}|{{ o ~ '<' }}|{{ [o] }}|{{ o|safe + '<' }}{% endautoescape %}",
    "{% trans a=o %}x {{ a }} y{% endtrans %}", "{{ _('%(v)s', v=o) }}",
]

# Exported by a template's module and read back from Python
MODULE_SOURCE = ("{% set a = o %}{% set b = [o, (p, o)] %}{% set c = {'k': o} %}{% set ns = namespace(v=o) %}"
                 "{% macro m(v, w=o) %}{{ v }}|{{ w }}|{{ a }}{% endmacro %}")


def build_case(seed, case):
    """(template source, mode, a function making a fresh (context, graph))"""
    rng = random.Random(f"{seed}/{case}")
    object_seed = rng.getrandbits(64)
    mode = rng.choice(["render", "render", "render", "generate", "module"])
    if mode == "module":
        source = MODULE_SOURCE
    elif rng.random() < 0.55:
        source = rng.choice(CONVERSIONS)
    else:
        source = generate_templates.Generator(rng).template(rng.randint(2, 6)) or "{{ x }}"

    def make():
        import differential

        graph = Graph(random.Random(object_seed), small_ints="**" in source)
        context = copy.deepcopy(differential.CONTEXT)
        if source in CONVERSIONS or source == MODULE_SOURCE:
            context["o"] = graph.value(4)
            context["p"] = context["o"] if graph.chance(0.15) else graph.value(3)
            context["f"] = echo
        else:
            names = sorted(context)
            for name in graph.rng.sample(names, graph.rng.randint(1, 5)):
                context[name] = graph.odd(context[name])
        return context, graph

    return source, mode, make


def echo(*args, **kwargs):
    if kwargs:
        return f"{args!r} {kwargs!r}"
    return args[0] if len(args) == 1 else args


def environment(library, source):
    env = library.Environment(loader=library.DictLoader(dict(SUPPORT_TEMPLATES, self=source)), extensions=EXTENSIONS,
                              **({"fallback": "never"} if library.__name__ == "jinja2cpp" else {}))
    env.install_null_translations(newstyle=True)
    env.globals["bar"] = 23
    return env


def scrub(text):
    # Addresses differ (also after a `replace` filter changed the text around them), and the engine's own classes
    # live in other modules
    text = re.sub(r"0[xX][0-9a-fA-F]{6,}", "0x?", text)
    text = re.sub(r"\bid=\d+", "id=?", text)
    return text.replace("jinja2cpp.", "jinja2.")


def run(library, source, mode, context):
    """(kind, text): ("ok", output) or ("error", class name)"""
    try:
        template = environment(library, source).get_template("self")
        if mode == "render":
            output = template.render(context)
        elif mode == "generate":
            output = "".join(template.generate(context))
        else:
            module = template.make_module(context)
            parts = [str(module)]
            for name in ("a", "b", "c", "ns"):
                value = getattr(module, name)
                parts.append(repr(value))
            parts.append(str(module.m(context["p"])))
            parts.append(str(module.m(module.a, w=module.b)))
            output = "|".join(parts)
        return "ok", scrub(str(output))
    except Boom as error:
        return "error", f"Boom({error})"
    except MemoryError:
        return "error", "MemoryError"
    except Exception as error:  # noqa: BLE001: any error is an outcome
        return "error", type(error).__name__


def same(oracle, ours):
    if oracle == ours:
        return True
    # A broken C API call, never an outcome to tolerate
    if ours == ("error", "SystemError"):
        return False
    # An object's address split into characters, which scrub() cannot mask
    if "'0', 'x', " in oracle[1]:
        return True
    if oracle[0] != "error" or ours[0] != "error":
        return False
    # Both fail where an object raises, at whichever of its methods each engine asks first
    if oracle[1].startswith("Boom") or ours[1].startswith("Boom"):
        return True
    # The engine caps what it would build where Python runs out of memory
    if oracle[1] == "MemoryError" and ours[1] == "TemplateRuntimeError":
        return True
    # Python's own errors of a template's operators are TemplateRuntimeError in the engine (docs/python.md)
    if ours[1] == "TemplateRuntimeError" and oracle[1] in ("TypeError", "ValueError", "ZeroDivisionError", "OverflowError",
                                                          "AttributeError", "KeyError", "IndexError", "RuntimeError"):
        return True
    return False


def collect():
    """Until nothing more is collected: what one pass frees can leave more for the next"""
    for _ in range(10):
        if not gc.collect():
            return


def counts(exact):
    collect()
    # By index, so that nothing here holds the object while it is counted
    return [sys.getrefcount(exact[i]) for i in range(len(exact))]


def check_references(jinja2cpp, source, mode, make, hostile):
    """Renders once more with the module alone, and looks at what is left once the context is dropped. The exact
    containers are compared with those of an equal graph that nothing rendered, unless the template or a hostile object
    stores values in them"""
    context, graph = make()
    unread = graph.exact
    del context, graph
    expected = counts(unread)

    context, graph = make()
    exact, refs = graph.exact, graph.refs
    del graph
    run(jinja2cpp, source, mode, context)
    del context
    found = counts(exact)
    left = []
    if not re.search(r"\bdo\b", source) and not hostile:
        for i, (was, now) in enumerate(zip(expected, found)):
            if now > was:
                left.append(f"a {type(exact[i]).__name__} has {now - was} reference(s) more than an unrendered one")
                break
    del exact, unread
    collect()
    alive = [ref() for ref in refs if ref() is not None]
    if alive:
        left.append(f"{len(alive)} object(s) not collected, e.g. {type(alive[0]).__name__}")
    return left


def error(outcome, *names):
    return outcome[0] == "error" and outcome[1] in names


def raises(detail, method):
    return f"raise in {method}" in detail["notes"]


# Differences already looked at: (why, whether a case shows it). A fixed one goes from here with its task
KNOWN = [
    ("0745: a fractional power of a negative number is complex in Python, nan here",
     lambda d: "**" in d["source"] and "j)" in d["jinja2"][1] and "nan" in d["jinja2cpp"][1]),
    ("0752: {}.pop of an unhashable key returns the default",
     lambda d: "{}.pop([" in d["source"] and error(d["jinja2cpp"], "TemplateRuntimeError") and d["jinja2"][0] == "ok"),
    ("docs/python.md: a module's argument that contains itself is cut where it repeats",
     lambda d: d["mode"] == "module" and re.search(r"\[\.\.\.\]|\{\.\.\.\}", d["jinja2"][1])),
    ("docs/python.md: tojson writes any mapping",
     lambda d: "tojson" in d["source"] and error(d["jinja2"], "TypeError") and d["jinja2cpp"][0] == "ok"),
    ("docs/python.md: pprint orders keys of mixed types by __name__; a str or int subclass is the plain scalar",
     lambda d: "pprint" in d["source"] and d["jinja2"][0] == d["jinja2cpp"][0] == "ok"
     and sorted(d["jinja2"][1]) == sorted(d["jinja2cpp"][1])),
    ("0755: an engine error of a filter's arguments or undefined value is a TemplateRuntimeError",
     lambda d: error(d["jinja2"], "FilterArgumentError", "UndefinedError") and error(d["jinja2cpp"], "TemplateRuntimeError")),
    ("0755: a str.format or % field of an object that is no mapping",
     lambda d: ("format" in d["source"] or "%(" in d["source"])
     and (error(d["jinja2"], "TypeError") and error(d["jinja2cpp"], "KeyError")
          or raises(d, "__getitem__") and error(d["jinja2cpp"], "TypeError"))),
    ("0755: a callee that is undefined is reported before its arguments' errors",
     lambda d: re.search(r"\.append\(|\{% (call|macro) ", d["source"]) and error(d["jinja2"], "TypeError", "KeyError") and error(d["jinja2cpp"], "UndefinedError")),
    ("0755: int of an infinite float gives the default",
     lambda d: "int" in d["source"] and error(d["jinja2"], "OverflowError") and d["jinja2cpp"][0] == "ok"),
    ("0755: lower and upper are false for what is no string",
     lambda d: re.search(r"is (lower|upper)", d["source"]) and d["jinja2"][0] == d["jinja2cpp"][0] == "ok"
     and re.sub("True|False|T|F", "", d["jinja2"][1]) == re.sub("True|False|T|F", "", d["jinja2cpp"][1])),
    ("docs/python.md: a float is copied into the engine, so a NaN is not the same object",
     lambda d: "sameas" in d["source"] and ":nan" in d["context"]),
    ("0756: urlize of an object with __html__ takes its str()",
     lambda d: "urlize" in d["source"] and ("Hostile" in d["context"] or "HtmlObject" in d["context"])),
    ("0756: Markup + an object with __html__ raises",
     lambda d: " + " in d["source"] and error(d["jinja2cpp"], "TypeError") and "Markup" in d["context"]
     and ("Hostile" in d["context"] or "HtmlObject" in d["context"])),
    ("0756: dictsort and xmlattr take items() of a mapping only",
     lambda d: re.search(r"\|(dictsort|xmlattr)", d["source"]) and "Hostile" in d["context"] and error(d["jinja2cpp"], "TemplateRuntimeError", "AttributeError")),
    ("0756: Python asks __len__ and keys() on the way, which raises there",
     lambda d: raises(d, "__len__") and error(d["jinja2"], "Boom(__len__)")
     or "**o" in d["source"] and raises(d, "__getattr__") and error(d["jinja2cpp"], "TemplateRuntimeError")),
    ("0756: `is sequence` and `%` let __len__ raise where Python does not",
     lambda d: raises(d, "__len__") and ("is sequence" in d["source"] and error(d["jinja2cpp"], "Boom(__len__)")
                                         or "%(" in d["source"] and error(d["jinja2cpp"], "TypeError"))),
    ("0756: a call of an object asks __getitem__",
     lambda d: raises(d, "__getitem__") and "o(" in d["source"] and error(d["jinja2cpp"], "Boom(__getitem__)")),
    ("0756: %x, %X and %o take an object that has __int__ and no __index__",
     lambda d: re.search(r"%[-+# 0]*\d*[xXo]", d["source"]) and "Hostile" in d["context"]
     and error(d["jinja2"], "TypeError") and d["jinja2cpp"][0] == "ok"),
    ("0756: tojson of what contains itself raises RecursionError",
     lambda d: "tojson" in d["source"] and error(d["jinja2"], "ValueError") and error(d["jinja2cpp"], "RecursionError")),
    ("0756: str.format under autoescape escapes the Markup of tojson again",
     lambda d: ".format(" in d["source"] and "tojson" in d["source"] and d["jinja2"][0] == d["jinja2cpp"][0] == "ok"
     and d["jinja2"][1].replace("&#34;", '"') == d["jinja2cpp"][1].replace("&#34;", '"')),
    ("0756: `~` and join ask __html__ of an object where Jinja2 takes its str()",
     lambda d: raises(d, "__getattr__") and ("~" in d["source"] or "join" in d["source"])
     and error(d["jinja2cpp"], "Boom(__getattr__)")),
]


def run_case(jinja2, jinja2cpp, seed, case, verbose=False):
    source, mode, make = build_case(seed, case)
    context, graph = make()
    oracle = run(jinja2, source, mode, context)
    hostile = graph.hostile
    notes = graph.notes
    described = scrub(describe(context, source))
    context, graph = make()
    ours = run(jinja2cpp, source, mode, context)
    hostile = hostile or graph.hostile
    del context, graph
    finding = None
    if ours == ("error", "SystemError") or not hostile and not same(oracle, ours):
        finding = "difference"
    left = check_references(jinja2cpp, source, mode, make, hostile)
    if left:
        finding = "reference"
    detail = {"mode": mode, "source": source, "context": described, "notes": notes, "jinja2": oracle, "jinja2cpp": ours, "left": left}
    if finding == "difference":
        detail["known"] = next((why for why, shows in KNOWN if shows(detail)), None)
        finding = "known" if detail["known"] else finding
    if verbose:
        print(json.dumps(detail, indent=1, default=str))
    return finding, detail


def describe(context, source):
    """The objects the template names, before anything read them"""
    parts = []
    for name, value in context.items():
        if re.search(rf"\b{name}\b", source):
            try:
                parts.append(f"{name}={type(value).__name__}:{value!r}"[:300])
            except Exception as error:  # noqa: BLE001: a hostile repr
                parts.append(f"{name}={type(value).__name__}: repr raises {type(error).__name__}")
    return ", ".join(parts)


def worker(seed, first, last):
    import jinja2

    import jinja2cpp

    sys.setrecursionlimit(400)  # a self-containing graph ends early, in both engines alike
    # The modules' objects stay out of the collections each case makes, which are most of its time
    gc.collect()
    gc.freeze()
    for case in range(first, last):
        print(json.dumps({"start": case}), flush=True)
        finding, detail = run_case(jinja2, jinja2cpp, seed, case)
        print(json.dumps({"done": case, "finding": finding, "detail": detail if finding else None,
                          "mode": detail["mode"], "outcome": detail["jinja2cpp"][0]}, default=str), flush=True)


def drive(seed, first, cases, timeout):
    """Runs the cases in workers; yields ("done", case, row) and ("crash", case, what)"""
    # A UBSan report stops the worker, so that it is seen
    environ = dict(os.environ, PYTHONHASHSEED="0")
    environ.setdefault("UBSAN_OPTIONS", "print_stacktrace=1:halt_on_error=1")
    last = first + cases
    next_case = first
    while next_case < last:
        errors = open(f"/tmp/fuzz_module_{os.getpid()}.err", "w+b")
        process = subprocess.Popen([sys.executable, __file__, "--worker", str(next_case), str(last), "--seed", str(seed)],
                                   stdout=subprocess.PIPE, stderr=errors, env=environ)
        current, buffer, deadline, hung = None, b"", time.monotonic() + timeout, False
        while True:
            ready = select.select([process.stdout], [], [], max(0.0, deadline - time.monotonic()))[0]
            if not ready:
                process.kill()
                hung = True
                break
            chunk = os.read(process.stdout.fileno(), 1 << 16)
            if not chunk:
                break
            *lines, buffer = (buffer + chunk).split(b"\n")
            for line in lines:
                if not line.startswith(b"{"):
                    continue
                row = json.loads(line)
                deadline = time.monotonic() + timeout
                if "start" in row:
                    current = row["start"]
                else:
                    current = None
                    next_case = row["done"] + 1
                    yield "done", row["done"], row
        process.wait()
        errors.seek(0)
        stderr = errors.read().decode("utf-8", "replace")
        errors.close()
        os.unlink(errors.name)
        if process.returncode == 0 and not hung:
            if next_case < last:
                raise SystemExit(f"the worker ended at case {next_case} of {last} with status 0:\n{stderr[-4000:]}")
            return
        if current is None:
            raise SystemExit(f"the worker failed outside a case (status {process.returncode}):\n{stderr[-4000:]}")
        what = f"no answer in {timeout} s" if hung else f"exit status {process.returncode}"
        match = re.search(r"(ERROR: \w*Sanitizer|runtime error).*", stderr, re.S)
        yield "crash", current, what + "\n" + (match.group(0)[:4000] if match else stderr[-2000:])
        next_case = current + 1


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--seed", type=int, default=746)
    parser.add_argument("--cases", type=int, default=2000)
    parser.add_argument("--case", type=int, help="run this one case in this process")
    parser.add_argument("--timeout", type=int, default=60, help="seconds a case may take")
    parser.add_argument("--report", type=pathlib.Path, help="write the findings to this file, as JSON lines")
    parser.add_argument("--worker", type=int, nargs=2, help=argparse.SUPPRESS)
    parser.add_argument("-v", "--verbose", action="store_true")
    args = parser.parse_args()
    if args.worker:
        worker(args.seed, *args.worker)
        return 0
    if args.case is not None:
        import jinja2

        import jinja2cpp

        sys.setrecursionlimit(400)
        finding, _ = run_case(jinja2, jinja2cpp, args.seed, args.case, verbose=args.verbose)
        print(finding or "no finding")
        return 1 if finding else 0

    print(f"seed {args.seed}, {args.cases} cases", flush=True)
    stats = collections.Counter()
    findings = []
    for kind, case, row in drive(args.seed, 0, args.cases, args.timeout):
        if kind == "crash":
            stats["crash"] += 1
            findings.append({"case": case, "finding": "crash", "detail": row})
            print(f"case {case}: crash: {row}", flush=True)
            continue
        stats[f"{row['mode']} {row['outcome']}"] += 1
        if row["finding"] == "known":
            stats["known: " + row["detail"]["known"]] += 1
        elif row["finding"]:
            stats[row["finding"]] += 1
            findings.append({"case": case, "finding": row["finding"], "detail": row["detail"]})
            if stats[row["finding"]] <= 20:
                print(f"case {case}: {row['finding']}: {json.dumps(row['detail'])[:1500]}", flush=True)
    print("\n".join(f"{k}: {v}" for k, v in sorted(stats.items())))
    if args.report:
        args.report.write_text("".join(json.dumps(f) + "\n" for f in findings), encoding="utf-8")
    if findings:
        print(f"::error::{len(findings)} finding(s); reproduce one with --seed {args.seed} --case N -v", file=sys.stderr)
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
