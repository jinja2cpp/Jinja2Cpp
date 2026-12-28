"""The sandbox (jinja2cpp.sandbox, docs/python.md): Jinja2's own security tests, and the same
templates rendered by Jinja2's sandbox as the oracle.

TestSandbox, TestStringFormat and TestStringFormatMap are the cases of Jinja2 3.1.6's
tests/test_security.py (BSD-3-Clause, the Pallets Projects), with the same names; they differ
only in importing jinja2cpp, in the cases that need compiled-code internals (documented below)
and in the helper classes being module level. The rest compares the two sandboxes.
"""

import collections
import copy
import gc
import re

import jinja2
import jinja2.sandbox as j2sandbox
import jinja2cpp
import pytest
from jinja2cpp.sandbox import ImmutableSandboxedEnvironment
from jinja2cpp.sandbox import SandboxedEnvironment
from jinja2cpp.sandbox import unsafe
from markupsafe import Markup
from markupsafe import escape

from jinja2cpp import Environment
from jinja2cpp.exceptions import SecurityError
from jinja2cpp.exceptions import TemplateRuntimeError
from jinja2cpp.exceptions import TemplateSyntaxError


class PrivateStuff:
    def bar(self):
        return 23

    @unsafe
    def foo(self):
        return 42

    def __repr__(self):
        return "PrivateStuff"


class PublicStuff:
    def bar(self):
        return 23

    def _foo(self):
        return 42

    def __repr__(self):
        return "PublicStuff"


class TestSandbox:
    def test_unsafe(self):
        env = SandboxedEnvironment()
        pytest.raises(SecurityError, env.from_string("{{ foo.foo() }}").render, foo=PrivateStuff())
        assert env.from_string("{{ foo.bar() }}").render(foo=PrivateStuff()) == "23"

        pytest.raises(SecurityError, env.from_string("{{ foo._foo() }}").render, foo=PublicStuff())
        assert env.from_string("{{ foo.bar() }}").render(foo=PublicStuff()) == "23"
        assert env.from_string("{{ foo.__class__ }}").render(foo=42) == ""
        assert env.from_string("{{ foo.func_code }}").render(foo=lambda: None) == ""
        # security error comes from __class__ already.
        pytest.raises(
            SecurityError,
            env.from_string("{{ foo.__class__.__subclasses__() }}").render,
            foo=42,
        )

    def test_immutable_environment(self):
        env = ImmutableSandboxedEnvironment()
        pytest.raises(SecurityError, env.from_string("{{ [].append(23) }}").render)
        pytest.raises(SecurityError, env.from_string("{{ [].clear() }}").render)
        pytest.raises(SecurityError, env.from_string("{{ [1].pop() }}").render)
        pytest.raises(SecurityError, env.from_string("{{ {1:2}.clear() }}").render)

    def test_restricted(self):
        env = SandboxedEnvironment()
        pytest.raises(
            TemplateSyntaxError,
            env.from_string,
            "{% for item.attribute in seq %}...{% endfor %}",
        )
        pytest.raises(
            TemplateSyntaxError,
            env.from_string,
            "{% for foo, bar.baz in seq %}...{% endfor %}",
        )

    def test_template_data(self):
        # Jinja2's case also calls say_hello(EvalContext(env), ...): jinja2cpp has no jinja2.nodes
        env = Environment(autoescape=True)
        t = env.from_string("{% macro say_hello(name) %}<p>Hello {{ name }}!</p>{% endmacro %}" '{{ say_hello("<blink>foo</blink>") }}')
        escaped_out = "<p>Hello &lt;blink&gt;foo&lt;/blink&gt;!</p>"
        assert t.render() == escaped_out
        assert str(t.module) == escaped_out
        assert escape(t.module) == escaped_out
        assert t.module.say_hello("<blink>foo</blink>") == escaped_out
        assert escape(t.module.say_hello("<blink>foo</blink>")) == escaped_out

    def test_attr_filter(self):
        env = SandboxedEnvironment()
        tmpl = env.from_string('{{ cls|attr("__subclasses__")() }}')
        pytest.raises(SecurityError, tmpl.render, cls=int)

    def test_binary_operator_intercepting(self):
        def disable_op(left, right):
            raise TemplateRuntimeError("that operator so does not work")

        for expr, ctx, rv in ("1 + 2", {}, "3"), ("a + 2", {"a": 2}, "4"):
            env = SandboxedEnvironment()
            env.binop_table["+"] = disable_op
            t = env.from_string(f"{{{{ {expr} }}}}")
            assert t.render(ctx) == rv
            env.intercepted_binops = frozenset(["+"])
            t = env.from_string(f"{{{{ {expr} }}}}")
            with pytest.raises(TemplateRuntimeError):
                t.render(ctx)

    def test_unary_operator_intercepting(self):
        def disable_op(arg):
            raise TemplateRuntimeError("that operator so does not work")

        for expr, ctx, rv in ("-1", {}, "-1"), ("-a", {"a": 2}, "-2"):
            env = SandboxedEnvironment()
            env.unop_table["-"] = disable_op
            t = env.from_string(f"{{{{ {expr} }}}}")
            assert t.render(ctx) == rv
            env.intercepted_unops = frozenset(["-"])
            t = env.from_string(f"{{{{ {expr} }}}}")
            with pytest.raises(TemplateRuntimeError):
                t.render(ctx)


class TestStringFormat:
    def test_basic_format_safety(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ "a{0.__class__}b".format(42) }}')
        assert t.render() == "ab"

    def test_basic_format_all_okay(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ "a{0.foo}b".format({"foo": 42}) }}')
        assert t.render() == "a42b"

    def test_safe_format_safety(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ ("a{0.__class__}b{1}"|safe).format(42, "<foo>") }}')
        assert t.render() == "ab&lt;foo&gt;"

    def test_safe_format_all_okay(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ ("a{0.foo}b{1}"|safe).format({"foo": 42}, "<foo>") }}')
        assert t.render() == "a42b&lt;foo&gt;"

    def test_empty_braces_format(self):
        env = SandboxedEnvironment()
        t1 = env.from_string('{{ ("a{}b{}").format("foo", "42")}}')
        t2 = env.from_string('{{ ("a{}b{}"|safe).format(42, "<foo>") }}')
        assert t1.render() == "afoob42"
        assert t2.render() == "a42b&lt;foo&gt;"


class TestStringFormatMap:
    def test_basic_format_safety(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ "a{x.__class__}b".format_map({"x":42}) }}')
        assert t.render() == "ab"

    def test_basic_format_all_okay(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ "a{x.foo}b".format_map({"x":{"foo": 42}}) }}')
        assert t.render() == "a42b"

    def test_safe_format_all_okay(self):
        env = SandboxedEnvironment()
        t = env.from_string('{{ ("a{x.foo}b{y}"|safe).format_map({"x":{"foo": 42}, "y":"<foo>"}) }}')
        assert t.render() == "a42b&lt;foo&gt;"

    def test_indirect_call(self):
        def run(value, arg):
            return value.run(arg)

        env = SandboxedEnvironment()
        env.filters["run"] = run
        t = env.from_string(
            """{% set
                ns = namespace(run="{0.__call__.__builtins__[__import__]}".format)
            %}
            {{ ns | run(not_here) }}
            """
        )

        with pytest.raises(SecurityError):
            t.render()

    def test_attr_filter(self) -> None:
        env = SandboxedEnvironment()
        t = env.from_string(
            """{{ "{0.__call__.__builtins__[__import__]}"
                  | attr("format")(not_here) }}"""
        )

        with pytest.raises(SecurityError):
            t.render()


# ---------------------------------------------------------------------------------------------
# The attribute-path sweep: attribute and item reads and calls on Python objects and on the
# engine's own values, rendered by both sandboxes under both undefined policies. The outcome is
# the output or the exception class (and its message for a SecurityError or an OverflowError); a memory address in an output is dropped.


class Obj:
    pub = 1
    _priv = 2

    def __init__(self):
        self.d = {"k": 1}
        self.items_ = [3, 1, 2]

    def meth(self):
        return 3

    @property
    def prop(self):
        return 4


class Item:
    def __init__(self, n, g):
        self.name = n
        self.group = g
        self._secret = n * 2


def _gen():
    yield 1


def _context():
    return dict(
        o=Obj(),
        n=42,
        s="text",
        lst=[3, 1, 2],
        d={"a": 1, "b": 2},
        t=(1, 2),
        f=lambda x: x,
        g=_gen(),
        cls=int,
        mod=collections,
        fn=Obj().meth,
        items=[Item("x", 1), Item("y", 1), Item("z", 2)],
        dq=collections.deque([1]),
        st={1, 2},
        md={"k": Obj()},
        none=None,
        flt=1.5,
        mk=Markup("<b>"),
    )


SWEEP = [
    'o.pub',
    'o._priv',
    'o.__class__',
    'o.__dict__',
    'o.__class__.__name__',
    'o.__init__',
    'o.meth',
    'o.meth()',
    'o.meth.__self__',
    'o.meth.__func__',
    'o.meth.__globals__',
    'o.prop',
    'o.d.k',
    'o.d.items()',
    'o["pub"]',
    'o["__class__"]',
    'o["_priv"]',
    'o|attr("pub")',
    'o|attr("__class__")',
    'o|attr("_priv")',
    'o|attr("__dict__")',
    'n.__class__',
    'n.real',
    'n.__add__',
    's.__class__',
    's.upper()',
    's.__len__',
    's.__doc__',
    '"{0.__class__}".format(o)',
    '"{0._priv}".format(o)',
    '"{0.pub}{1}".format(o, n)',
    '"{0[__class__]}".format(o)',
    '"{0.d[k]}".format(o)',
    '"{x.__class__}".format_map({"x": o})',
    '"{x.pub}".format_map({"x": o})',
    's.__class__.__mro__',
    'lst.__class__',
    'lst.append',
    'lst.append(4)',
    'lst.sort()',
    'lst.__len__()',
    'lst.index(1)',
    'd.items()',
    'd.update',
    'd.update({"c":3})',
    'd.__class__',
    'd.__getitem__',
    'd.a',
    'd.get("a")',
    't.__class__',
    't.count(1)',
    'dq.append(1)',
    'dq.__class__',
    'dq.popleft',
    'st.add',
    'st.__class__',
    'cls.__subclasses__',
    'cls.mro',
    'cls.__name__',
    'cls.__mro__',
    'mod.OrderedDict',
    'mod.__name__',
    'mod.__dict__',
    'f.__code__',
    'f.__globals__',
    'f.__closure__',
    'f.__name__',
    'f()',
    'f.func_code',
    'g.gi_frame',
    'g.gi_code',
    'g.__next__',
    'g|list',
    'fn.__self__',
    'fn.__func__',
    'fn()',
    'items|map(attribute="name")|list',
    'items|map(attribute="_secret")|list',
    'items|map(attribute="__class__")|list',
    'items|sort(attribute="name")|map(attribute="name")|list',
    'items|sort(attribute="_secret")|map(attribute="name")|list',
    'items|groupby("group")|map(attribute="grouper")|list',
    'items|groupby("_secret")|list',
    'items|selectattr("group")|map(attribute="name")|list',
    'items|selectattr("_secret")|list',
    'items|rejectattr("_secret")|list',
    'items|sum(attribute="group")',
    'items|sum(attribute="_secret")',
    'items|unique(attribute="group")|list|length',
    'items|unique(attribute="_secret")|list|length',
    'items|min(attribute="_secret")',
    'items|max(attribute="group")|attr("name")',
    'md.k.pub',
    'md.k._priv',
    'md["k"].__class__',
    'none.__class__',
    'flt.__class__',
    'mk.__class__',
    'mk.upper()',
    '("{0.__class__}"|safe).format(o)',
    'range.__self__',
    'range(3)|list',
    'range(100001)|list',
    'range(0, 200000, 2)|list|length',
    'range(10**6)|list|length',
    'cycler.__init__',
    'cycler("a")',
    'cycler("a").__class__',
    'cycler("a").__init__',
    'cycler("a")._priv',
    'namespace.__init__',
    'namespace().__class__',
    'namespace(a=1).a',
    'joiner.__class__',
    'dict.__class__',
    '{}.__class__',
    '{}.update',
    '[].__class__',
    '[].append',
    '().__class__',
    '"".__class__',
    '"".join',
    '1.__class__',
    'none.__bool__',
    'loop',
    '{% for i in [1] %}{{ loop.__class__ }}{% endfor %}',
    '{% for i in [1] %}{{ loop.index }}{% endfor %}',
    '{% for i in [1] %}{{ loop._x }}{% endfor %}',
    '{% for i in [1] %}{{ loop.__init__ }}{% endfor %}',
    '{% macro m() %}x{% endmacro %}{{ m.__class__ }}',
    '{% macro m() %}x{% endmacro %}{{ m.__globals__ }}',
    '{% macro m() %}x{% endmacro %}{{ m.name }}',
    '{% macro m() %}{{ caller.__class__ }}{% endmacro %}{% call m() %}{% endcall %}',
    '{% macro m() %}{{ varargs.__class__ }}{% endmacro %}{{ m() }}',
    '{{ self.__class__ }}',
    '{{ self.__init__ }}',
    '{{ self._TemplateReference__context }}',
    '{{ lipsum.__class__ }}',
    '{{ lipsum.__globals__ }}',
    '{{ config }}',
    "{{ ''.__class__.__mro__[1].__subclasses__() }}",
    '{{ o.__class__.__init__.__globals__ }}',
    '{{ cls.__subclasses__() }}',
    '{{ [].__class__.__base__.__subclasses__() }}',
    '{% set x = o %}{{ x.__class__ }}',
    '{% set x = o.meth %}{{ x() }}',
    '{% set x = o.__class__ %}{{ x }}',
    '{% with a = o %}{{ a.__class__ }}{% endwith %}',
    '{% for a in [o] %}{{ a.__class__ }}{% endfor %}',
    '{% for a in [o] %}{{ a._priv }}{% endfor %}',
    '{% for a in items %}{{ a._secret }}{% endfor %}',
    '{{ o|string }}',
    '{{ o|e }}',
    '{{ o|tojson if False else 1 }}',
    '{{ o.pub is defined }}',
    '{{ o._priv is defined }}',
    '{{ o.__class__ is defined }}',
    '{{ o.__class__ is none }}',
    '{{ o._priv|default("dflt") }}',
    '{{ o.__class__|default("dflt") }}',
    '{{ (o.__class__)|length }}',
    '{{ o.__class__ ~ "x" }}',
    '{{ o.__class__ == 1 }}',
    '{{ o.__class__ and 1 }}',
    '{{ o.__class__ + 1 }}',
    '{{ -o.__class__ }}',
    '{{ o.__class__ in [1] }}',
    '{{ [1] | join(o.__class__) }}',
    '{{ o.__class__ | upper }}',
    '{{ o.__class__ is string }}',
    '{{ o.__class__ | list }}',
    '{% for x in o.__class__ %}a{% endfor %}',
    '{% if o.__class__ %}y{% else %}n{% endif %}',
    '{{ o.__class__.x }}',
    '{{ o.__class__() }}',
    '{{ o.__class__[0] }}',
    '{{ o.__class__|int }}',
    '{{ o.__class__ | default("d", true) }}',
    '{{ o|attr("meth")() }}',
    '{{ o|attr("__init__") }}',
    '{{ cls|attr("__subclasses__")() }}',
    '{{ lst|attr("append") }}',
    '{{ s|attr("upper")() }}',
    '{{ s|attr("__class__") }}',
    '{{ n|attr("real") }}',
    '{{ d|attr("items")() }}',
    '{{ d|attr("__class__") }}',
    '{{ d|attr("a") }}',
    '{{ none|attr("__class__") }}',
]

# Under StrictUndefined, a private name an object of the engine lacks (loop._x, cycler()._priv, a
# macro's __globals__) is refused by jinja2cpp, with SecurityError, where Jinja2 reports a plain
# UndefinedError
STRICT_ONLY = {
    "range.__self__",
    'cycler("a")._priv',
    "{% for i in [1] %}{{ loop._x }}{% endfor %}",
    "{% macro m() %}x{% endmacro %}{{ m.__globals__ }}",
}


# The class named in the message differs: the engine's cycler, joiner, namespace and dict are
# functions to it, Jinja2's are classes ('type'); and an attribute read from the unsafe undefined of
# an earlier attribute (o.__class__.__init__) is named after that undefined by Jinja2, whose
# Undefined has a real __init__, and after the first object by jinja2cpp
MESSAGE_DIFFERS = {
    "cycler.__init__",
    "namespace.__init__",
    "joiner.__class__",
    "dict.__class__",
    "{{ o.__class__.__init__.__globals__ }}",
}


def _outcome(env_class, source, undefined):
    template = source if "{{" in source or "{%" in source else "{{ " + source + " }}"
    try:
        env = env_class(undefined=undefined, extensions=["jinja2.ext.do"])
        return ("ok", re.sub(r" at 0x[0-9a-f]+", "", env.from_string(template).render(**_context())))
    except Exception as error:  # noqa: BLE001 - compared by class name
        # The sandbox's messages are part of the contract; the others differ in wording (docs/python.md)
        return ("exception", type(error).__name__, str(error) if type(error).__name__ in ("SecurityError", "OverflowError") and source not in MESSAGE_DIFFERS else "")


@pytest.mark.parametrize("strict", [False, True], ids=["default", "strict"])
@pytest.mark.parametrize("immutable", [False, True], ids=["sandbox", "immutable"])
@pytest.mark.parametrize("source", SWEEP)
def test_attribute_path_sweep(source, immutable, strict):
    if strict and source in STRICT_ONLY:
        pytest.skip("documented difference (docs/python.md, Sandbox)")
    reference, mine = (j2sandbox.ImmutableSandboxedEnvironment, ImmutableSandboxedEnvironment) if immutable else (j2sandbox.SandboxedEnvironment, SandboxedEnvironment)
    expected = _outcome(reference, source, jinja2.StrictUndefined if strict else jinja2.Undefined)
    got = _outcome(mine, source, jinja2cpp.StrictUndefined if strict else jinja2cpp.Undefined)
    assert got == expected, source


# ---------------------------------------------------------------------------------------------
# The rest of the contract: the policy hooks, range, calls, the scope of a sandbox, and its API


def _both(source, context=None, immutable=False, **kwargs):
    """(jinja2cpp's outcome, Jinja2's) of a template in the sandbox of each."""
    ours = ImmutableSandboxedEnvironment if immutable else SandboxedEnvironment
    theirs = j2sandbox.ImmutableSandboxedEnvironment if immutable else j2sandbox.SandboxedEnvironment
    outcomes = []
    for env_class in (ours, theirs):
        try:
            outcomes.append(("ok", env_class(**kwargs).from_string(source).render(**copy.deepcopy(context or {}))))
        except Exception as error:  # noqa: BLE001
            outcomes.append(("exception", type(error).__name__, str(error)))
    return tuple(outcomes)


class Dangerous:
    def go(self):
        return "went"

    go.alters_data = True

    def fine(self):
        return "fine"

    def __repr__(self):
        return "Dangerous"


def test_the_api_of_jinja2_sandbox_is_there():
    import jinja2cpp.sandbox as sandbox

    for name in dir(j2sandbox):
        if name.startswith("__") or name in ("abc", "types", "t", "operator", "update_wrapper", "Formatter", "Environment", "EscapeFormatter", "Markup", "Context", "Undefined", "F", "deque", "formatter_field_name_split"):
            continue
        assert hasattr(sandbox, name), name
    assert issubclass(jinja2cpp.SecurityError, j2sandbox.SecurityError)
    assert sandbox.SecurityError is jinja2cpp.SecurityError
    assert sandbox.MAX_RANGE == j2sandbox.MAX_RANGE == 100000
    assert sandbox.UNSAFE_GENERATOR_ATTRIBUTES == j2sandbox.UNSAFE_GENERATOR_ATTRIBUTES
    assert issubclass(SandboxedEnvironment, Environment) and issubclass(ImmutableSandboxedEnvironment, SandboxedEnvironment)
    assert SandboxedEnvironment.sandboxed and not Environment.sandboxed and not Environment().sandboxed


def test_policy_functions_agree_with_jinja2():
    import jinja2cpp.sandbox as sandbox

    samples = [int, str, lambda: 0, Obj().meth, _gen(), {}, [], set(), collections.deque(), Obj(), 1, "s"]
    for obj in samples:
        for attr in ("mro", "gi_frame", "gi_code", "__class__", "x", "_x", "append", "clear", "add", "keys", "popleft", "update", "setdefault"):
            assert sandbox.is_internal_attribute(obj, attr) == j2sandbox.is_internal_attribute(obj, attr)
            assert sandbox.modifies_known_mutable(obj, attr) == j2sandbox.modifies_known_mutable(obj, attr)


def test_doctests_of_the_policy_functions():
    import doctest

    import jinja2cpp.sandbox as sandbox

    assert doctest.testmod(sandbox).failed == 0


@pytest.mark.parametrize("source", ["{{ dict.mro() }}", "{{ cycler.mro() }}", "{{ x.mro() }}", "{{ x.mro }}", "{{ [].__class__ }}", "{{ range.mro }}", "{{ range.__mro__ }}",
    # An object holding an item or block named mro reads it; a macro has none (0538)
    "{% set ns = namespace(mro=1) %}{{ ns.mro }}|{{ ns['mro'] }}", "{% block mro %}x{% endblock %}{{ self.mro() }}",
    "{% macro m() %}{% endmacro %}[{{ m.mro }}]"])
def test_mro_of_a_class_is_refused_as_jinja2_does(source):
    # is_internal_attribute: `mro` of a type is unsafe (0538 item 8); the stand-in the policy judges is a type
    ours, theirs = _both(source, {"x": int})
    assert ours == theirs, source
    if source.endswith((".mro() }}")) and not source.startswith("{%"):
        assert ours[0] == "exception" and ours[1] == "SecurityError", source


def test_mro_of_the_sandbox_range_is_undefined_as_jinja2s_function_is():
    # the sandbox's range is safe_range, a function with no mro: the call is an UndefinedError, not a SecurityError
    ours, theirs = _both("{{ range.mro() }}", {})
    assert ours == theirs
    assert ours[0] == "exception" and ours[1] == "UndefinedError"


def test_range_is_capped_like_safe_range():
    from jinja2cpp.sandbox import MAX_RANGE
    from jinja2cpp.sandbox import safe_range

    assert SandboxedEnvironment().globals["range"] is safe_range
    for source in (
        "{{ range(100000)|length }}",
        "{{ range(100001)|length }}",
        "{{ range(0, 200000, 2)|length }}",
        "{{ range(10)|list }}",
        "{{ range(5, 1, -1)|list }}",
        "{{ range(10**9)|length }}",
        "{% for i in range(100001) %}{% endfor %}",
        "{% for i in range(100000) %}{% if loop.last %}{{ i }}{% endif %}{% endfor %}",
    ):
        for immutable in (False, True):
            ours, theirs = _both(source, immutable=immutable)
            assert ours == theirs, source
    with pytest.raises(OverflowError, match="MAX_RANGE"):
        safe_range(MAX_RANGE + 1)
    # A plain environment has no cap
    assert Environment().from_string("{{ range(100001)|length }}").render() == "100001"
    # ... and the cap of a sandbox does not leak into the next render of another environment
    sandbox = SandboxedEnvironment()
    plain = Environment()
    with pytest.raises(OverflowError):
        sandbox.from_string("{{ range(100001)|length }}").render()
    assert plain.from_string("{{ range(100001)|length }}").render() == "100001"


def test_a_range_global_the_user_replaced_is_used():
    env = SandboxedEnvironment()
    env.globals["range"] = lambda *a: [7]
    assert env.from_string("{{ range(1000000)|list }}").render() == "[7]"


def test_is_safe_attribute_override_is_the_one_checkpoint():
    seen = []

    class Picky(SandboxedEnvironment):
        def is_safe_attribute(self, obj, attr, value):
            seen.append(attr)
            return attr != "pub" and super().is_safe_attribute(obj, attr, value)

    class PickyJ2(j2sandbox.SandboxedEnvironment):
        def is_safe_attribute(self, obj, attr, value):
            return attr != "pub" and super().is_safe_attribute(obj, attr, value)

    sources = [
        "{{ o.pub }}",
        "{{ o['pub'] }}",
        "{{ o|attr('pub') }}",
        "{{ [o]|map(attribute='pub')|list }}",
        "{{ [o]|sort(attribute='pub')|map(attribute='meth')|list|length }}",
        "{{ [o]|sum(attribute='pub') }}",
        "{{ [o]|groupby('pub')|list|length }}",
        "{{ [o]|unique(attribute='pub')|list|length }}",
        "{{ [o]|selectattr('pub')|list|length }}",
        "{{ [o]|rejectattr('pub')|list|length }}",
        "{{ [o]|min(attribute='pub') is defined }}",
        "{{ '{0.pub}'.format(o) }}",
        "{{ '{0[pub]}'.format(o) }}",
        "{{ o.d.k }}",
        "{{ o.meth() }}",
    ]
    for source in sources:
        ours = theirs = None
        try:
            ours = Picky().from_string(source).render(o=Obj())
        except Exception as error:  # noqa: BLE001
            ours = type(error).__name__
        try:
            theirs = PickyJ2().from_string(source).render(o=Obj())
        except Exception as error:  # noqa: BLE001
            theirs = type(error).__name__
        assert ours == theirs, source
    assert "pub" in seen


def test_is_safe_callable_override_and_alters_data():
    class NoCalls(SandboxedEnvironment):
        def is_safe_callable(self, obj):
            return getattr(obj, "__name__", "") != "fine" and super().is_safe_callable(obj)

    class NoCallsJ2(j2sandbox.SandboxedEnvironment):
        def is_safe_callable(self, obj):
            return getattr(obj, "__name__", "") != "fine" and super().is_safe_callable(obj)

    for source in ("{{ d.fine() }}", "{{ d.go() }}", "{{ g() }}", "{{ gu() }}", "{{ [d.fine][0]() }}", "{% set x = d.fine %}{{ x() }}", "{% macro m() %}{{ d.go() }}{% endmacro %}{{ m() }}", "{{ d.fine }}"):
        results = []
        for env_class in (NoCalls, NoCallsJ2):
            env = env_class()
            try:
                results.append(env.from_string(source).render(d=Dangerous(), g=Dangerous().go, gu=unsafe(lambda: 1)))
            except Exception as error:  # noqa: BLE001
                results.append((type(error).__name__, re.sub(r" at 0x[0-9a-f]+", "", str(error))))
        assert results[0] == results[1], source
    # the message names the callable as Jinja2's does
    with pytest.raises(SecurityError) as ours:
        SandboxedEnvironment().from_string("{{ d.go() }}").render(d=Dangerous())
    with pytest.raises(j2sandbox.SecurityError) as theirs:
        j2sandbox.SandboxedEnvironment().from_string("{{ d.go() }}").render(d=Dangerous())
    assert str(ours.value) == str(theirs.value) == "<bound method Dangerous.go of Dangerous> is not safely callable"


def test_globals_and_callables_in_the_context_are_checked_when_called():
    env = SandboxedEnvironment()
    env.globals["danger"] = unsafe(lambda: "x")
    env.globals["safe"] = lambda: "y"
    assert env.from_string("{{ safe() }}").render() == "y"
    with pytest.raises(SecurityError):
        env.from_string("{{ danger() }}").render()
    # filters and tests are not calls of `call` in Jinja2 either
    env.filters["f"] = unsafe(lambda v: "filtered")
    assert env.from_string("{{ 1|f }}").render() == "filtered"
    jenv = j2sandbox.SandboxedEnvironment()
    jenv.filters["f"] = unsafe(lambda v: "filtered")
    assert jenv.from_string("{{ 1|f }}").render() == "filtered"


def test_immutable_form_on_the_engines_own_containers():
    for source in (
        "{% set l = [1] %}{% do l.append(2) %}{{ l }}",
        "{% set l = [1] %}{{ l.append(2) }}",
        "{% set l = [3, 1] %}{% do l.sort() %}",
        "{% set d = {'a': 1} %}{% do d.update({'b': 2}) %}",
        "{% set d = {'a': 1} %}{% do d.setdefault('b', 2) %}",
        "{% set d = {'a': 1} %}{{ d.pop('a') }}",
        "{% set d = {'a': 1} %}{{ d.popitem() }}",
        "{% set l = [1] %}{% do l.extend([2]) %}",
        "{% set l = [1] %}{% do l.insert(0, 2) %}",
        "{% set l = [1] %}{% do l.remove(1) %}",
        "{% set l = [1] %}{% do l.reverse() %}",
        "{% set l = [1] %}{{ l.copy() }}{{ l.index(1) }}{{ l.count(1) }}",
        "{% set d = {'a': 1} %}{{ d.get('a') }}{{ d.keys()|list }}{{ d.items()|list }}{{ d.copy() }}",
        "{% set f = [].append %}{{ f }}",
        "{{ [].append|string }}",
        "{{ [].append is defined }}",
        "{% set a = [1]|attr('append') %}{{ a }}",
        "{% set a = [1]|attr('append') %}{{ a(1) }}",
    ):
        ours, theirs = _both(source, immutable=True, extensions=["jinja2.ext.do"])
        assert ours[0] == theirs[0] and ours[1:2] == theirs[1:2], source
        if ours[0] == "exception":
            assert ours[2] == theirs[2], source
    # the plain sandbox lets the template change the lists it made
    assert SandboxedEnvironment(extensions=["jinja2.ext.do"]).from_string("{% set l = [1] %}{% do l.append(2) %}{{ l }}").render() == "[1, 2]"


def test_python_containers_in_the_immutable_form():
    for source in ("{% do l.append(1) %}", "{{ l.pop() }}", "{% do d.update({}) %}", "{{ d.clear() }}", "{{ l.index(1) }}", "{{ d.items()|list }}", "{% do s.add(1) %}", "{{ dq.popleft() }}"):
        ours, theirs = _both(source, {"l": [1], "d": {"a": 1}, "s": {1}, "dq": collections.deque([1])}, immutable=True, extensions=["jinja2.ext.do"])
        assert ours[0] == theirs[0], source
        if ours[0] == "exception":
            assert ours[1] == theirs[1] and ours[2] == theirs[2], source
    # Jinja2 gives the template a list it can change
    data = [1]
    SandboxedEnvironment(extensions=["jinja2.ext.do"]).from_string("{% do l.append(2) %}").render(l=data)
    assert data == [1, 2]
    data = [1]
    with pytest.raises(SecurityError):
        ImmutableSandboxedEnvironment(extensions=["jinja2.ext.do"]).from_string("{% do l.append(2) %}").render(l=data)
    assert data == [1]


def test_a_plain_environment_never_asks_the_sandbox():
    asked = []

    class Spy(Environment):
        def _sandbox_attribute(self, obj, attribute, value):  # pragma: no cover - must not run
            asked.append(attribute)
            return value

        def _sandbox_check_call(self, obj):  # pragma: no cover - must not run
            asked.append("call")

        def is_safe_attribute(self, obj, attr, value):  # pragma: no cover - must not run
            asked.append(attr)
            return True

    env = Spy()
    assert env.from_string("{{ o.pub }}{{ o.meth() }}{{ o.__class__.__name__ }}{{ f(1) }}{{ [o]|map(attribute='pub')|list }}").render(o=Obj(), f=lambda x: x) == "13Obj1[1]"
    assert asked == []


def test_the_sandbox_is_scoped_to_its_render():
    inner_plain = Environment()
    outer = SandboxedEnvironment()
    outer.globals["render_plain"] = lambda: inner_plain.from_string("{{ o.__class__.__name__ }}").render(o=Obj())
    outer.globals["render_sandbox"] = lambda: SandboxedEnvironment().from_string("{{ o.__class__ }}|{{ o.pub }}").render(o=Obj())
    # the sandbox of an outer render does not reach the plain render a callable starts
    assert outer.from_string("{{ render_plain() }}|{{ o.__class__ }}|{{ o.pub }}").render(o=Obj()) == "Obj||1"
    assert outer.from_string("{{ render_sandbox() }}").render() == "|1"
    plain = Environment()
    plain.globals["render_sandbox"] = lambda: SandboxedEnvironment().from_string("{{ o.__class__ }}|{{ o.pub }}").render(o=Obj())
    assert plain.from_string("{{ render_sandbox() }}|{{ o.__class__.__name__ }}").render(o=Obj()) == "|1|Obj"
    # and afterwards the thread is as it was
    assert plain.from_string("{{ o.__class__.__name__ }}").render(o=Obj()) == "Obj"


def test_sandbox_applies_to_loaded_templates_macros_and_modules():
    loader = jinja2cpp.DictLoader(
        {
            "base.html": "{% block b %}{{ o.__class__ }}{{ o.pub }}{% endblock %}",
            "child.html": "{% extends 'base.html' %}{% block b %}[{{ super() }}{{ o._priv }}]{% endblock %}",
            "inc.html": "{{ o.__class__ }}{{ o.pub }}",
            "macros.html": "{% macro show(x) %}{{ x.__class__ }}{{ x.pub }}{{ x._priv }}{% endmacro %}",
            "main.html": "{% include 'inc.html' %}{% import 'macros.html' as m %}{{ m.show(o) }}",
        }
    )
    env = SandboxedEnvironment(loader=loader)
    assert env.get_template("child.html").render(o=Obj()) == "[1]"
    assert env.get_template("main.html").render(o=Obj()) == "11"
    module = env.get_template("macros.html").module
    assert module.show(Obj()) == "1"
    unsafe_env = SandboxedEnvironment(loader=loader, undefined=jinja2cpp.StrictUndefined)
    with pytest.raises(SecurityError):
        unsafe_env.get_template("macros.html").module.show(Obj())
    with pytest.raises(SecurityError):
        unsafe_env.get_template("child.html").render(o=Obj())


def test_unsafe_undefined_reaches_a_python_filter_as_security_undefined():
    seen = []

    def spy(value):
        seen.append(value)
        return "spied"

    env = SandboxedEnvironment()
    env.filters["spy"] = spy
    assert env.from_string("{{ o.__class__|spy }}").render(o=Obj()) == "spied"
    undefined = seen[0]
    assert isinstance(undefined, jinja2cpp.Undefined)
    with pytest.raises(SecurityError, match="access to attribute '__class__' of 'Obj' object is unsafe."):
        str(undefined) or undefined._fail_with_undefined_error()


def test_call_binop_and_call_unop_work_for_code_that_calls_them():
    plain = SandboxedEnvironment()
    assert plain.call_binop(None, "+", 1, 2) == 3 and plain.call_unop(None, "-", 2) == -2


BINOPS = ("+", "-", "*", "/", "//", "**", "%")
UNOPS = ("+", "-")


def _intercepting(module, binops=(), unops=(), **options):
    """A sandbox of `module` that records each intercepted operator and then applies it; `log` is what it saw."""
    log = []

    class Env(module.SandboxedEnvironment):
        intercepted_binops = frozenset(binops)
        intercepted_unops = frozenset(unops)

        def call_binop(self, context, operator, left, right):
            log.append((operator, repr(left), repr(right), context.name, context.environment is self))
            return super().call_binop(context, operator, left, right)

        def call_unop(self, context, operator, arg):
            log.append((operator, repr(arg), context.name, context.environment is self))
            return super().call_unop(context, operator, arg)

    if module is jinja2cpp.sandbox:
        options["fallback"] = "never"
    return Env(**options), log


def _interception_of(module, source, **context):
    core = jinja2cpp if module is jinja2cpp.sandbox else jinja2
    loader = core.DictLoader({"t": source, "inc": "{{ 3 + 4 }}", "mod": "{% macro f(a) %}{{ a + 1 }}{% endmacro %}"})
    env, log = _intercepting(module, BINOPS + ("~", "==", "in", "and"), UNOPS + ("not",), loader=loader, extensions=["jinja2.ext.i18n"])
    env.install_null_translations()
    try:
        result = env.get_template("t").render(**context)
    except Exception as error:  # noqa: BLE001
        result = f"{type(error).__name__}: {error}"
    return result, log


@pytest.mark.parametrize(
    "source",
    [f"{{{{ 7 {op} 2 }}}}|{{{{ x {op} 3 }}}}" for op in BINOPS]
    + [f"{{{{ {op}5 }}}}|{{{{ {op}x }}}}" for op in UNOPS]
    + [
        # constants are not folded, the arms never run call nothing
        "{% for i in range(3) %}{{ 1 + 2 }}{{ -1 }}{% endfor %}{% if false %}{{ 4 * 4 }}{% endif %}{{ false and 1 + 1 }}",
        "{{ 2 ** -1 }}|{{ -2 ** 2 }}|{{ x[-1:] if false else -x|abs }}|{{ (1 + 2)|string }}|{{ 1 < 2 + 1 < 5 }}",
        # not interceptable
        "{{ 'a' ~ 1 }}{{ 1 == 1 }}{{ not 1 }}{{ 1 in [1] }}{{ 1 and 2 }}",
        "{% trans n=x %}v {{ n }}{% endtrans %}|{% trans %}plain 100%{% endtrans %}",
        "{{ 'x %s' % x }}|{{ '%s and %s' % (1, 2) }}|{{ ('<i>%s'|safe) % '<' }}|{{ ('<a>'|safe) + '<b>' }}",
        "{{ 'ab' * x }}|{{ [1] + [x] }}|{{ (1,) + (2,) }}|{{ 10 ** 30 + 1 }}|{{ 1.5 + x }}",
        "{% set y = x + 1 %}{{ y }}{% set ns = namespace(n=0) %}{% for i in [1, 2] %}{% set ns.n = ns.n + i %}{% endfor %}{{ ns.n }}",
        "{% macro m(a=1 + 2) %}{{ a * 2 }}{% endmacro %}{{ m() }}{{ m(2 + 2) }}|{% include 'inc' %}|{% from 'mod' import f %}{{ f(2) }}",
        # each argument of a filter call once, before the call: not per item, and for no item too (docs/tasks/0660)
        "{{ [1, 2, 3]|select('gt', 0 + 1)|list }}|{{ []|select('gt', 0 + 1)|list }}|{{ [1]|map('int', default=-1)|list }}",
        "{{ (x|string)|int(default=-x) }}|{{ [1, 2]|selectattr('real', 'gt', x - 5)|list }}|{{ none|map(attribute='a', default=x * 2)|list }}",
        "{{ missing + 1 }}",
        "{{ -missing }}",
        "{{ x + 'a' }}",
        "{{ x / 0 }}",
    ],
)
def test_every_interceptable_operator_calls_the_hook_as_jinja2(source):
    assert _interception_of(jinja2cpp.sandbox, source, x=5) == _interception_of(jinja2.sandbox, source, x=5)


def test_newstyle_gettext_formats_in_the_hook_of_no_operator():
    def scenario(module):
        env, log = _intercepting(module, BINOPS, extensions=["jinja2.ext.i18n"])
        env.install_null_translations(newstyle=True)
        return env.from_string("{% trans n=1 %}v {{ n }}{% endtrans %}").render(), log

    assert scenario(jinja2cpp.sandbox) == scenario(jinja2.sandbox) == ("v 1", [])


def _as_jinja2(scenario):
    ours = scenario(jinja2cpp.sandbox)
    assert ours == scenario(jinja2.sandbox)
    return ours


def _answering(module, result, **options):
    class Env(module.SandboxedEnvironment):
        intercepted_binops = frozenset(["+"])

        def call_binop(self, context, operator, left, right):
            return result(self, context, left, right)

    if module is jinja2cpp.sandbox:
        options["fallback"] = "never"
    return Env(**options)


def test_a_hook_result_may_be_any_python_object():
    class Pair:
        def __init__(self, left, right):
            self.total = left + right

        def __str__(self):
            return "Pair"

    def scenario(module):
        env = _answering(module, lambda env, context, left, right: Pair(left, right))
        return env.from_string("{{ 1 + 2 }}|{{ (1 + 2).total }}|{% set p = 1 + 2 %}{{ p.total }}").render()

    assert _as_jinja2(scenario) == "Pair|3|3"


@pytest.mark.parametrize("error", [ValueError("no"), TypeError("t"), KeyboardInterrupt(), StopIteration("s"), "TemplateRuntimeError", "SecurityError"])
def test_a_hook_that_raises_fails_the_render(error):
    def scenario(module):
        core = jinja2cpp if module is jinja2cpp.sandbox else jinja2
        raised = getattr(core.exceptions, error)("mine") if isinstance(error, str) else error

        def fail(*args):
            raise raised

        # not absorbed by the default filter
        template = _answering(module, fail).from_string("a{{ (1 + 2)|default(5) }}")
        try:
            return template.render()
        except BaseException as caught:  # noqa: B036
            return type(caught).__name__, str(caught)

    _as_jinja2(scenario)


def test_a_template_keeps_the_set_it_was_loaded_with():
    def scenario(module):
        core = jinja2cpp if module is jinja2cpp.sandbox else jinja2
        env = _answering(module, lambda *args: "hit", loader=core.DictLoader({"a": "{{ 1 + 2 }}", "b": "{{ 1 + 2 }}"}))
        env.intercepted_binops = frozenset()
        early = env.get_template("a")
        made = env.from_string("{{ 1 + 2 }}")
        env.intercepted_binops = frozenset(["+"])
        late = env.from_string("{{ 1 + 2 }}")
        out = [early.render(), made.render(), env.get_template("a").render(), env.get_template("b").render(), late.render()]
        env.intercepted_binops = frozenset()
        return out + [late.render(), env.from_string("{{ 1 + 2 }}").render()]

    assert _as_jinja2(scenario) == ["3", "3", "3", "hit", "hit", "hit", "3"]


@pytest.mark.parametrize("names", [["*", "nope", 3], "+*", {"*": 1}, ("~", "==", "not")])
def test_the_set_is_asked_what_it_contains(names):
    def scenario(module):
        env = _answering(module, lambda *args: "hit")
        env.intercepted_binops = names
        env.call_binop = lambda context, operator, left, right: "hit" + operator
        return env.from_string("{{ 1 + 2 }}|{{ 3 * 1 }}|{{ 1 ~ 2 }}").render()

    _as_jinja2(scenario)


def test_a_set_that_cannot_be_asked_fails_the_load():
    env = SandboxedEnvironment()
    env.intercepted_binops = None
    with pytest.raises(TypeError):
        env.from_string("{{ 1 + 2 }}")


def test_compile_expression_and_a_module_macro_are_intercepted():
    def scenario(module):
        env = _answering(module, lambda env, context, left, right: f"h{left}{right}")
        env_module = env.from_string("{% macro f(a) %}{{ a + 1 }}{% endmacro %}{% set v = 2 + 2 %}").module
        return str(env_module.f(3)), env_module.v

    assert _as_jinja2(scenario) == ("h31", "h22")


def test_str_format_through_the_formatter_of_the_sandbox():
    for source in (
        "{{ '{0.pub}|{0.d[k]}|{0[pub]}'.format(o) }}",
        "{{ '{0._priv}|{0.__class__}|{0.__dict__}'.format(o) }}",
        "{{ '{x.pub}|{x._priv}'.format_map({'x': o}) }}",
        "{{ ('{0.__class__}{1}'|safe).format(o, '<') }}",
        "{{ ('{x.pub}{y}'|safe).format_map({'x': o, 'y': '<'}) }}",
        "{{ '{}{}'.format(1, 2) }}",
        "{{ '{a}'.format(a=3) }}",
        "{{ '{0:>5}|{1!r}'.format(1, 'x') }}",
        "{{ s.format(o) }}",
        "{{ s.format_map(d) }}",
        "{{ '{0.real}'.format(n) }}",
        "{{ '{0[0]}{0[__len__]}'.format(lst) }}",
        "{{ '{0.items}'.format(d)|length > 0 }}",
        "{{ '{0}'.format(missing) }}",
        "{{ '{0.__class__.__mro__}'.format(o) }}",
        "{{ '{0}'.format() }}",
        "{{ f.format }}",
    ):
        ours, theirs = _both(source, {"o": Obj(), "s": "{0.pub}", "d": {"pub": 5}, "n": 3, "lst": [1, 2], "f": "{}"})
        if source == "{{ f.format }}":
            # a method prints by its repr, which differs in wording
            assert ours[0] == theirs[0] == "ok"
            continue
        assert ours[:2] == theirs[:2], source


def test_markup_format_escapes_in_the_sandbox():
    ours, theirs = _both("{{ ('{0.pub}{1}'|safe).format(o, '<b>') }}", {"o": Obj()})
    assert ours == theirs == ("ok", "1&lt;b&gt;")


def test_sum_of_a_missing_attribute_fails_as_undefined():
    # sum(attribute=) adds the undefined value: UndefinedError in Jinja2 (it was a TemplateRuntimeError here)
    for undefined in ("Undefined", "StrictUndefined"):
        outcomes = []
        for module in (jinja2cpp, jinja2):
            env = module.Environment(undefined=getattr(module, undefined))
            try:
                outcomes.append(env.from_string("{{ items|sum(attribute='z') }}").render(items=[{"a": 1}]))
            except Exception as error:  # noqa: BLE001
                outcomes.append((type(error).__name__, str(error)))
        assert outcomes[0] == outcomes[1] == ("UndefinedError", "'dict object' has no attribute 'z'")


def test_an_overridden_is_safe_attribute_judges_the_public_names_of_engine_values():
    class NoUpper(SandboxedEnvironment):
        def is_safe_attribute(self, obj, attr, value):
            return attr not in ("upper", "items", "index") and super().is_safe_attribute(obj, attr, value)

    class NoUpperJ2(j2sandbox.SandboxedEnvironment):
        def is_safe_attribute(self, obj, attr, value):
            return attr not in ("upper", "items", "index") and super().is_safe_attribute(obj, attr, value)

    for source in (
        "{{ 'x'.upper() }}",
        "{{ 'x'.lower() }}",
        "{{ 'x'.upper }}",
        "{{ {'a': 1}.items() }}",
        "{{ {'a': 1}.keys()|list }}",
        "{{ [1].index(1) }}",
        "{{ [1].count(1) }}",
        "{{ ('x'|attr('upper'))() }}",
        "{{ 'x'['upper'] }}",
        "{% set s = 'x' %}{{ s.upper() }}",
        "{{ loop }}",
    ):
        results = []
        for env_class in (NoUpper, NoUpperJ2):
            try:
                results.append(("ok", env_class().from_string(source).render()))
            except Exception as error:  # noqa: BLE001
                results.append(("exception", type(error).__name__))
        assert results[0] == results[1], source


def _outcome_of(env, source, **context):
    try:
        return ("ok", env.from_string(source).render(**context))
    except Exception as error:  # noqa: BLE001
        return ("exception", type(error).__name__)


@pytest.mark.parametrize("name", ["call", "getattr", "getitem"])
def test_an_overridden_call_getattr_or_getitem_is_refused_not_ignored(name):
    def body(self, *args, **kwargs):
        raise SecurityError("no")

    # Jinja2 calls the override; the engine would not, so loading refuses
    sub = type("Sub", (SandboxedEnvironment,), {name: body})
    with pytest.raises(jinja2cpp.UnsupportedError, match=name):
        sub().from_string("{{ f() }}")
    # the same set on the instance, and on the immutable form
    env = ImmutableSandboxedEnvironment()
    setattr(env, name, body.__get__(env))
    with pytest.raises(jinja2cpp.UnsupportedError, match=name):
        env.from_string("{{ f() }}")
    # a subclass of another kind is untouched
    assert type("Plain", (SandboxedEnvironment,), {})().from_string("{{ f() }}").render(f=lambda: 1) == "1"


def test_a_call_override_is_the_one_jinja2_runs():
    class E(j2sandbox.SandboxedEnvironment):
        def call(self, ctx, obj, *a, **k):
            raise SecurityError("no calls")

    with pytest.raises(SecurityError):
        E().from_string("{{ f() }}").render(f=lambda: 1)


DENY_SOURCES = [
    "{% for i in [1] %}{{ loop.index }}{% endfor %}",
    "{% for i in [1] %}{{ loop.first }}{% endfor %}",
    "{% for i in [1, 2] %}{{ loop.cycle('a', 'b') }}{% endfor %}",
    "{% for i in [1, 2] %}{{ loop.changed(i) }}{% endfor %}",
    "{% set c = cycler(1, 2) %}{{ c.next() }}",
    "{% set c = cycler(1, 2) %}{{ c.current }}",
    "{% set ns = namespace(a=1) %}{{ ns.a }}",
    "{% macro m() %}x{% endmacro %}{{ m.name }}",
    "{% macro m() %}x{% endmacro %}{{ m.arguments }}",
    "{{ 'x'.upper() }}",
    "{{ [1].count(1) }}",
]


@pytest.mark.parametrize("source", DENY_SOURCES)
def test_an_overridden_is_safe_attribute_judges_public_names_of_loop_cycler_namespace_and_macro(source):
    def deny(self, obj, attr, value):
        return False

    ours = type("Deny", (SandboxedEnvironment,), {"is_safe_attribute": deny})()
    oracle = type("DenyJ2", (j2sandbox.SandboxedEnvironment,), {"is_safe_attribute": deny})()
    assert _outcome_of(ours, source) == _outcome_of(oracle, source), source


def test_public_names_of_loop_are_not_asked_by_the_default_sandbox():
    env = SandboxedEnvironment()
    assert env.from_string("{% for i in [1, 2] %}{{ loop.index }}{{ loop.cycle('a', 'b') }}{% endfor %}").render() == "1a2b"
    assert env.from_string("{% set ns = namespace(a=1) %}{{ ns.a }}").render() == "1"


def _called():
    return "CALLED"


def _deny(*args, **kwargs):
    raise SecurityError("no")


ENTRY_POINTS = {
    "render": lambda t: t.render(),
    "generate": lambda t: list(t.generate()),
    "stream": lambda t: t.stream().dump(__import__("io").StringIO()),
    "make_module": lambda t: t.make_module(),
    "module": lambda t: t.module,
}


OUTPUT_ENTRY_POINTS = {
    "render": lambda t: t.render(),
    "generate": lambda t: "".join(t.generate()),
    "stream": lambda t: t.stream().dump(__import__("io").StringIO()) or "",
    "make_module": lambda t: str(t.make_module()),
    "module": lambda t: str(t.module),
}


@pytest.mark.parametrize("entry", list(OUTPUT_ENTRY_POINTS))
@pytest.mark.parametrize("loaded_before", [False, True], ids=["load_after", "load_before"])
@pytest.mark.parametrize("patch_instance", [False, True])
def test_is_safe_attribute_replaced_after_the_first_load_is_seen_by_the_next_entry(patch_instance, loaded_before, entry):
    class Env(SandboxedEnvironment):
        pass

    env = Env()
    source = "{% for i in [1] %}{{ loop.index }}{% endfor %}"
    before = env.from_string(source)
    assert OUTPUT_ENTRY_POINTS["render"](before) == "1"

    if patch_instance:
        env.is_safe_attribute = lambda obj, attr, value: False
    else:
        Env.is_safe_attribute = lambda self, obj, attr, value: False
    template = before if loaded_before else env.from_string(source)
    assert OUTPUT_ENTRY_POINTS[entry](template) == ""


def test_an_include_loaded_during_the_render_is_asked_the_stricter_question():
    class Env(SandboxedEnvironment):
        pass

    env = Env()
    env.loader = jinja2.DictLoader({"inc": "{% for i in [1] %}{{ loop.index }}{% endfor %}", "main": "{% include 'inc' %}"})
    main = env.get_template("main")
    assert main.render() == "1"
    Env.is_safe_attribute = lambda self, obj, attr, value: False
    # `inc` is loaded by this render, after the replacement
    assert env.get_template("main").render() == ""
    assert main.render() == ""
    oracle = type("OracleEnv", (j2sandbox.SandboxedEnvironment,), {"is_safe_attribute": lambda self, obj, attr, value: False})(loader=env.loader)
    assert oracle.get_template("main").render() == ""


def test_a_macro_a_python_callable_got_asks_the_stricter_question():
    env = SandboxedEnvironment()
    template = env.from_string("{% macro m() %}{% for i in [1] %}{{ loop.index }}{% endfor %}{% endmacro %}{{ call(m) }}")
    assert template.render(call=lambda f: f()) == "1"
    env.is_safe_attribute = lambda obj, attr, value: False
    assert template.render(call=lambda f: f()) == ""


ATTR_ITEM_SOURCES = [
    "{% set ns = namespace(secret=42) %}{{ ns|attr('secret') }}|{{ ns.secret }}|{{ ns['secret'] }}",
    "{% for i in [1] %}{{ loop|attr('index') }}|{{ loop.index }}|{{ loop['index'] }}{% endfor %}",
    "{% macro m() %}x{% endmacro %}{{ m|attr('name') }}|{{ m.name }}|{{ m['name'] }}",
    "{% set c = cycler(1, 2) %}{{ c|attr('current') }}|{{ c.current }}|{{ c['current'] }}",
]


@pytest.mark.parametrize("source", ATTR_ITEM_SOURCES)
@pytest.mark.parametrize("immutable", [False, True], ids=["sandbox", "immutable"])
def test_attr_filter_and_items_of_loop_namespace_and_macro_reach_is_safe_attribute(source, immutable):
    def deny(self, obj, attr, value):
        return False

    base_ours, base_oracle = (ImmutableSandboxedEnvironment, j2sandbox.ImmutableSandboxedEnvironment) if immutable else (SandboxedEnvironment, j2sandbox.SandboxedEnvironment)
    ours = type("Deny", (base_ours,), {"is_safe_attribute": deny})()
    oracle = type("DenyJ2", (base_oracle,), {"is_safe_attribute": deny})()
    assert _outcome_of(ours, source) == _outcome_of(oracle, source), source
    # and the default sandbox reads them all
    default = _outcome_of(SandboxedEnvironment(), source)
    assert default == _outcome_of(j2sandbox.SandboxedEnvironment(), source), source
    assert default[0] == "ok" and default[1] != "||", source


NUMBER_ATTRIBUTE_SOURCES = [
    "{{ n|attr('real') }}|{{ n.real }}|{{ n['real'] }}|{{ (n|attr('real')) is defined }}",
    "{{ f.imag }}|{{ f|attr('real') }}|{{ b.numerator }}|{{ n.denominator }}",
    "{{ [n]|map(attribute='real')|list }}|{{ [{'a': n}]|map(attribute='a.real')|list }}",
    "{{ [n]|sum(attribute='real') }}",
    "{{ '{0.real}|{0.imag}'.format(n) }}",
]


@pytest.mark.parametrize("source", NUMBER_ATTRIBUTE_SOURCES)
@pytest.mark.parametrize("immutable", [False, True], ids=["sandbox", "immutable"])
def test_number_data_attributes_reach_is_safe_attribute(source, immutable):
    # n.real is an attribute as any other: refused by an is_safe_attribute that refuses it, on every path to it
    def deny(self, obj, attr, value):
        return False

    base_ours, base_oracle = (ImmutableSandboxedEnvironment, j2sandbox.ImmutableSandboxedEnvironment) if immutable else (SandboxedEnvironment, j2sandbox.SandboxedEnvironment)
    ours = type("Deny", (base_ours,), {"is_safe_attribute": deny})()
    oracle = type("DenyJ2", (base_oracle,), {"is_safe_attribute": deny})()
    params = {"n": 5, "f": 1.5, "b": True}
    assert _outcome_of(ours, source, **params) == _outcome_of(oracle, source, **params), source
    # and the default sandbox reads them
    assert _outcome_of(base_ours(), source, **params) == _outcome_of(base_oracle(), source, **params), source


TOO_LONG = [
    "{{ '{0:200000000}'.format('x')|length }}",
    "{{ '{0:>200000000}'.format('x')|length }}",
    "{{ '{0:.200000000f}'.format(1.5)|length }}",
    "{{ '{0:{1}}'.format('x', 200000000)|length }}",
    "{{ '{a:200000000}'.format_map({'a': 'x'})|length }}",
    "{{ ('{0:200000000}'|safe).format('x')|length }}",
    "{{ '{0:30000000}{0:30000000}{0:30000000}'.format('x')|length }}",
    "{{ '{0:99999999999999999999999}'.format('x')|length }}",
]


@pytest.mark.parametrize("source", TOO_LONG)
@pytest.mark.parametrize("env_class", [SandboxedEnvironment, ImmutableSandboxedEnvironment])
def test_str_format_in_the_sandbox_is_capped_before_it_allocates(source, env_class):
    # Python would build the string first; the engine's cap (MaxSequenceSize) is checked from the width, the
    # precision and what the fields wrote, and fails as the engine's own str.format does
    with pytest.raises(TemplateRuntimeError, match="too long"):
        env_class().from_string(source).render()
    with pytest.raises(TemplateRuntimeError, match="too (long|big)"):
        Environment().from_string(source.replace("'{a:200000000}'.format_map({'a': 'x'})", "'{0:200000000}'.format('x')")).render()


@pytest.mark.parametrize(
    "source",
    [
        "{{ (('a' * 40000000) ~ '{0}').format('b' * 40000000)|length }}",
        "{{ (('a' * 40000000) ~ '{x}').format_map({'x': 'b' * 40000000})|length }}",
        "{{ ((('a' * 40000000) ~ '{0}')|safe).format('b' * 40000000)|length }}",
    ],
)
def test_str_format_cap_counts_the_literal_text_before_joining(source, monkeypatch):
    # Codex on #801: the text between the fields is written too. The formatter checks it with the fields, so the
    # joined string of 80M characters is never built (the size the cap sees is the whole result)
    import jinja2cpp.sandbox as sandbox_module

    checked = []
    real_check = sandbox_module._jinja2cpp._check_sequence_size

    def spy(size):
        checked.append(size)
        real_check(size)

    monkeypatch.setattr(sandbox_module._jinja2cpp, "_check_sequence_size", spy)
    with pytest.raises(TemplateRuntimeError, match="too long"):
        SandboxedEnvironment().from_string(source).render()
    assert max(checked) >= 80000000, checked


def test_str_format_literal_count_keeps_python_errors_of_a_malformed_string():
    for source in ("{{ '{x} {'.format() }}", "{{ 'a } b'.format() }}", "{{ '{0} {'.format(1) }}"):
        assert _outcome_of(SandboxedEnvironment(), source) == _outcome_of(j2sandbox.SandboxedEnvironment(), source), source


def test_str_format_in_the_sandbox_still_formats_what_fits():
    for source in (
        "{{ '{0:>10}|{1:.3f}|{2:,}|{3:{4}}|{0:^7}'.format('x', 1.23456, 1234567, 'y', 6) }}",
        "{{ '{a:*<8}'.format_map({'a': 'x'}) }}",
        "{{ ('{0:>6}'|safe).format('<b>') }}",
        "{{ '{0:.100000000s}'.format('abc') }}",
        "{{ '{0:08.3f}{0:+d}'.format(3) if false else '{0:08.3f}'.format(3.5) }}",
    ):
        assert _outcome_of(SandboxedEnvironment(), source) == _outcome_of(j2sandbox.SandboxedEnvironment(), source), source


UNICODE_DIGITS = {
    "arabic_indic": "١٠٠٠٠٠٠٠٠٠",
    "fullwidth": "１０００００００００",
    "devanagari": "१०००००००००",
}


@pytest.mark.parametrize("digits", UNICODE_DIGITS.values(), ids=UNICODE_DIGITS.keys())
@pytest.mark.parametrize(
    "template",
    [
        "{{ '{0:%s}'.format('x')|length }}",
        "{{ '{0:.%sf}'.format(1.5)|length }}",
        "{{ '{0:>%s}'.format('x')|length }}",
        "{{ '{a:%s}'.format_map({'a': 'x'})|length }}",
        "{{ ('{0:%s}'|safe).format('x')|length }}",
        "{{ '{0:{1}}'.format('x', %s)|length }}",
    ],
)
def test_str_format_cap_sees_unicode_digits_in_widths_and_precisions(template, digits):
    source = template % digits
    if "{1}" in template:
        source = template % "1000000000"
    with pytest.raises(TemplateRuntimeError, match="too (long|big)"):
        SandboxedEnvironment().from_string(source).render()


def test_str_format_cap_fails_closed_on_a_spec_outside_the_grammar():
    # CPython rejects it (or a type's own __format__ reads it): the largest number in it is the bound
    import datetime

    env = SandboxedEnvironment()
    with pytest.raises(TemplateRuntimeError, match="too (long|big)"):
        env.from_string("{{ '{0:%Y 999999999}'.format(d) }}").render(d=datetime.date(2020, 1, 2))
    assert env.from_string("{{ '{0:%Y-%m-%d}'.format(d) }}").render(d=datetime.date(2020, 1, 2)) == "2020-01-02"


OBJECTS = [
    ("{% set o = namespace(secret=42) %}", "secret"),
    ("{% for i in [1] %}{% set o = loop %}", "index"),
    ("{% macro m() %}x{% endmacro %}{% set o = m %}", "name"),
    ("{% set o = cycler(1, 2) %}", "current"),
]
ATTRIBUTE_FILTERS = [
    "{{ [o]|map(attribute='%s')|join }}",
    "{{ [o]|selectattr('%s')|list|length }}",
    "{{ [o]|rejectattr('%s')|list|length }}",
    "{{ [o]|sort(attribute='%s')|list|length }}",
    "{{ [o]|groupby('%s')|list|length }}",
    "{{ [o]|unique(attribute='%s')|list|length }}",
    "{{ [o]|min(attribute='%s') is defined }}",
    "{{ [o]|max(attribute='%s') is defined }}",
    "{{ [o]|sum(attribute='%s') }}",
    "{{ [o]|map(attribute='%s.x', default='d')|join }}",
]


@pytest.mark.parametrize("filter_source", ATTRIBUTE_FILTERS)
@pytest.mark.parametrize("prefix,name", OBJECTS, ids=["namespace", "loop", "macro", "cycler"])
@pytest.mark.parametrize("strict", [False, True], ids=["default", "strict"])
def test_attribute_filters_ask_is_safe_attribute_about_loop_namespace_and_macro(filter_source, prefix, name, strict):
    if strict and "unique" in filter_source:
        pytest.skip("documented difference: unique does not raise on a StrictUndefined key (docs/python.md, task 0413)")

    def deny(self, obj, attr, value):
        return False

    source = prefix + filter_source % name + ("{% endfor %}" if "{% for" in prefix else "")
    ours = type("Deny", (SandboxedEnvironment,), {"is_safe_attribute": deny})(undefined=jinja2cpp.StrictUndefined if strict else jinja2cpp.Undefined)
    oracle = type("DenyJ2", (j2sandbox.SandboxedEnvironment,), {"is_safe_attribute": deny})(undefined=jinja2.StrictUndefined if strict else jinja2.Undefined)
    assert _outcome_of(ours, source) == _outcome_of(oracle, source), source


@pytest.mark.parametrize("entry", list(ENTRY_POINTS))
@pytest.mark.parametrize("hook", ["call", "getattr", "getitem"])
@pytest.mark.parametrize("where", ["instance", "class"])
def test_a_hook_overridden_after_the_load_is_refused_at_every_entry_point(entry, hook, where):
    class Env(SandboxedEnvironment):
        pass

    env = Env()
    env.globals["f"] = _called
    template = env.from_string("{{ f() }}")
    assert ENTRY_POINTS["render"](template) == "CALLED"
    if where == "instance":
        setattr(env, hook, _deny)
    else:
        setattr(Env, hook, _deny)
    with pytest.raises(jinja2cpp.UnsupportedError, match=hook):
        ENTRY_POINTS[entry](template)


@pytest.mark.parametrize("entry", list(ENTRY_POINTS))
def test_intercepted_operators_set_after_the_load_leave_the_template_alone_at_every_entry_point(entry):
    env = SandboxedEnvironment()
    env.call_binop = lambda context, operator, left, right: "hit"
    env.globals["f"] = _called
    template = env.from_string("{% if 1 + 2 == 3 %}{{ f() }}{% endif %}")
    env.intercepted_binops = frozenset(["+"])
    ENTRY_POINTS[entry](template)  # no UnsupportedError
    assert template.render() == "CALLED"


def test_a_plain_environment_is_not_checked_at_render():
    env = Environment()
    env.globals["f"] = _called
    template = env.from_string("{{ f() }}")
    env.call = _deny  # a plain Environment has no such hook; nothing reads it
    assert template.render() == "CALLED"


def test_the_native_recheck_does_not_depend_on_the_load_time_check():
    # What a load decides (_check_interception) is not what an entry into a native template checks
    env = SandboxedEnvironment()
    env.globals["f"] = _called
    template = env.from_string("{{ f() }}")
    env._check_interception = lambda: None
    env.call = _deny
    with pytest.raises(jinja2cpp.UnsupportedError, match="call"):
        template.render()


def test_a_macro_of_a_made_module_rechecks_the_hooks():
    env = SandboxedEnvironment()
    template = env.from_string("{% macro mm(x) %}{{ x.shown }}|{{ x.m() }}{% endmacro %}")
    module = template.module

    class Secret:
        shown = "S"

        def m(self):
            return "called"

    assert module.mm(Secret()) == "S|called"
    env.getattr = lambda obj, attr: getattr(obj, attr)
    env.call = lambda ctx, obj, *a, **k: "OVR"
    with pytest.raises(jinja2cpp.UnsupportedError):
        module.mm(Secret())


def test_a_macro_a_python_callable_got_rechecks_the_hooks():
    env = SandboxedEnvironment()
    calls = []

    def f(macro):
        calls.append(macro())
        env.call = _deny
        return macro()

    env.globals["f"] = f
    template = env.from_string("{% macro mm() %}x{% endmacro %}{{ f(mm) }}")
    with pytest.raises(jinja2cpp.UnsupportedError, match="call"):
        template.render()
    assert calls == ["x"]


def test_a_stock_hook_of_another_environment_or_a_patched_class_is_an_override(monkeypatch):
    from jinja2cpp.sandbox import is_stock_sandbox_hook

    env = SandboxedEnvironment()
    other = SandboxedEnvironment()
    assert all(is_stock_sandbox_hook(env, name) for name in ("call", "getattr", "getitem"))
    assert all(is_stock_sandbox_hook(ImmutableSandboxedEnvironment(), name) for name in ("call", "getattr", "getitem"))
    env.globals["f"] = _called
    template = env.from_string("{{ f() }}")
    env.call = other.call
    assert not is_stock_sandbox_hook(env, "call")
    with pytest.raises(jinja2cpp.UnsupportedError, match="call"):
        template.render()
    del env.call
    assert template.render() == "CALLED"
    for name in ("call", "getattr", "getitem"):
        with monkeypatch.context() as patch:
            patch.setattr(SandboxedEnvironment, name, _deny)
            assert not is_stock_sandbox_hook(env, name)
            with pytest.raises(jinja2cpp.UnsupportedError, match=name):
                template.render()
            with pytest.raises(jinja2cpp.UnsupportedError, match=name):
                SandboxedEnvironment().from_string("x")
    assert template.render() == "CALLED"


def test_format_map_kept_past_the_render():
    # The sandbox's str.format_map is the engine's bound method, as str.format is (0466): lent to a call, it formats
    # through SandboxedFormatter during the call and raises once the call ended, while the environment lives and
    # after it is gone (an older callable of the module's own read the freed environment)
    kept = []
    env = jinja2cpp.sandbox.SandboxedEnvironment()
    env.globals["keep"] = lambda f: kept.append(f) or ""
    env.globals["call"] = lambda f, arg: f(arg)
    source = "{{ keep('{a}'.format_map) }}{{ keep('{0}'.format) }}{{ call('{a}'.format_map, {'a': 5}) }}|{{ call('{a.__class__}'.format_map, {'a': 5}) }}"
    assert env.from_string(source).render() == "5|"
    for _ in range(2):
        for method, arg in zip(kept, ({"a": 1}, 1)):
            with pytest.raises(jinja2cpp.TemplateRuntimeError, match="called after the host's call it was passed to ended"):
                method(arg)
        del env
        gc.collect()
        env = None


def test_a_long_string_reaches_is_safe_attribute_as_an_empty_one_of_its_type():
    # Security review of 0354: a refused name read in a loop copied the whole string into Python each time
    # (O(length) per read). A custom is_safe_attribute sees a short string itself, a long one as '' of its type
    seen = []

    class Recording(SandboxedEnvironment):
        def is_safe_attribute(self, obj, attr, value):
            seen.append((type(obj), len(obj)))
            return False

    env = Recording()
    source = "{% for i in range(3) %}{{ s.__class__ }}{{ m.__class__ }}{% endfor %}{{ t.__class__ }}"
    assert env.from_string("{% set s = 'x' * 1000000 %}{% set m = s|safe %}" + source).render(t="abc") == ""
    assert seen.count((str, 0)) == 3 and seen.count((Markup, 0)) == 3, seen
    assert seen[-1] == (str, 3), seen


class _StopProperty:
    @property
    def p(self):
        raise StopIteration

    def __format__(self, spec):
        raise StopIteration


@pytest.mark.parametrize(
    "source",
    [
        "[{{ '{a.p}'.format_map(d) }}]",
        "[{{ '{0.p}'.format(o) }}]",
        "[{{ '{0.p}x'.format(o) ~ 'y' }}]",
        "[{{ ('{0.p}'.format(o))|length }}]",
        "[{{ ('{0.p}'|safe).format(o) }}]",
        "[{{ '{0}'.format(o) }}]",
        "[{{ '{0:x}'.format(o) }}]",
    ],
)
@pytest.mark.parametrize("undefined", ["Undefined", "StrictUndefined", "DebugUndefined"])
def test_a_format_field_that_raises_stop_iteration_is_undefined(source, undefined):
    # The sandbox calls format_string through Context.call: the whole call is undefined (0500)
    results = []
    for module in (j2sandbox, jinja2cpp.sandbox):
        env = module.SandboxedEnvironment(undefined=getattr(jinja2 if module is j2sandbox else jinja2cpp, undefined))
        try:
            results.append(env.from_string(source).render(d={"a": _StopProperty()}, o=_StopProperty()))
        except Exception as error:  # noqa: BLE001 - the class and message are compared
            results.append((type(error).__name__, str(error)))
    assert results[0] == results[1]


# --- Leftovers of 0354 (docs/tasks/0425) ----------------------------------------------------


def _unsafe_marker(self, obj, attribute):
    return "UNSAFE"


@pytest.mark.parametrize(
    "source",
    [
        "{{ [1].__class__ }}",
        "{{ {'a': 1}.__class__ }}",
        "{{ 'x'.__class__ }}",
        "{{ (1).__class__ }}",
        "{{ none.__class__ }}",
        "{% for i in [1] %}{{ loop.__class__ }}{% endfor %}",
        "{% set ns = namespace(a=1) %}{{ ns.__class__ }}",
        "{% macro m() %}x{% endmacro %}{{ m.__class__ }}",
        "{% set c = cycler(1, 2) %}{{ c.__class__ }}",
        "{{ [1]|attr('__class__') }}",
        "{{ range.__class__ }}",
        "{{ lipsum.__name__ }}",
        "{{ lipsum['__name__'] }}",
        "{{ lipsum|attr('__name__') }}",
        "{{ [1].__class__ is string }}|{{ [1].__class__|length }}",
    ],
)
@pytest.mark.parametrize("immutable", [False, True], ids=["sandbox", "immutable"])
def test_an_unsafe_undefined_that_returns_something_else_is_what_the_template_gets(source, immutable):
    base_ours, base_oracle = (ImmutableSandboxedEnvironment, j2sandbox.ImmutableSandboxedEnvironment) if immutable else (SandboxedEnvironment, j2sandbox.SandboxedEnvironment)
    ours = type("Marker", (base_ours,), {"unsafe_undefined": _unsafe_marker})()
    oracle = type("MarkerJ2", (base_oracle,), {"unsafe_undefined": _unsafe_marker})()
    assert _outcome_of(ours, source) == _outcome_of(oracle, source), source
    assert _outcome_of(ours, source)[0] == "ok"


def test_an_unsafe_undefined_that_returns_a_markup_or_none():
    for value in (Markup("<b>"), None, 3, ["x"]):
        attrs = {"unsafe_undefined": lambda self, obj, attribute, value=value: value}
        ours = type("V", (SandboxedEnvironment,), attrs)(autoescape=True)
        oracle = type("VJ2", (j2sandbox.SandboxedEnvironment,), attrs)(autoescape=True)
        for source in ("{{ [1].__class__ }}", "{% for i in [1] %}{{ loop.__class__ }}{% endfor %}"):
            assert _outcome_of(ours, source) == _outcome_of(oracle, source), (value, source)


STRICT_ATTRIBUTE_SOURCES = [
    "{{ [{'a': 1}]|selectattr('__class__', 'eq', 1)|list }}",
    "{{ [1]|rejectattr('__class__', 'eq', 1)|list }}",
    "{{ [1]|map(attribute='__class__')|list }}",
    "{{ [1]|selectattr('real')|list }}",
    "{{ [1]|sort(attribute='__class__')|list }}",
    "{{ lipsum.__name__ }}",
    "{{ lipsum['__name__'] }}",
    "{{ lipsum|attr('__name__') }}",
]


@pytest.mark.parametrize("source", STRICT_ATTRIBUTE_SOURCES)
@pytest.mark.parametrize("strict", [False, True], ids=["default", "strict"])
def test_attribute_filters_and_the_name_of_lipsum_under_both_undefined_policies(source, strict):
    ours = SandboxedEnvironment(undefined=jinja2cpp.StrictUndefined if strict else jinja2cpp.Undefined)
    oracle = j2sandbox.SandboxedEnvironment(undefined=jinja2.StrictUndefined if strict else jinja2.Undefined)
    assert _outcome_of(ours, source) == _outcome_of(oracle, source), source


def _asked(base, source):
    seen = []

    def is_safe_attribute(self, obj, attr, value):
        seen.append((type(obj).__name__, attr))
        return True

    env = type("Recording", (base,), {"is_safe_attribute": is_safe_attribute})()
    return _outcome_of(env, source), seen


@pytest.mark.parametrize(
    "source",
    [
        "{{ [1].count }}",
        "{{ {'a': 1}.items }}",
        "{{ 'x'.upper }}",
        "{% for i in [1] %}{{ loop.index }}{% endfor %}",
        "{% set ns = namespace(a=1) %}{{ ns.a }}",
        "{% macro m() %}x{% endmacro %}{{ m.name }}",
        "{% set c = cycler(1, 2) %}{{ c.current }}",
        "{{ lipsum.__name__ }}",
    ],
)
def test_a_custom_is_safe_attribute_is_asked_the_same_questions(source):
    # the objects and names; what it is given as the value is a documented difference for the engine's own values
    ours = _asked(SandboxedEnvironment, source)
    oracle = _asked(j2sandbox.SandboxedEnvironment, source)
    assert ours[1] == oracle[1], source
    assert ours[0][0] == oracle[0][0]


def test_a_stand_in_class_is_made_once_and_is_in_jinja2s_module():
    """A loop under a custom is_safe_attribute makes no type per step (0442, 0426)"""
    source = (
        "{% macro m() %}{% endmacro %}{% set ns = namespace(a=1) %}{% for i in [1, 2, 3] %}{{ loop.index }}{% endfor %}"
        "{{ ns.a }}{{ m.name }}{{ cycler(1).current }}{{ joiner().sep }}"
        "{% import 'mod' as mod %}{{ mod.f }}"
    )
    loader = jinja2.DictLoader({"mod": "{% set f = 1 %}"})
    seen = {}
    for base in (SandboxedEnvironment, j2sandbox.SandboxedEnvironment):
        classes = seen[base] = []

        def is_safe_attribute(self, obj, attr, value, classes=classes):
            classes.append(type(obj))
            return True

        env = type("Recording", (base,), {"is_safe_attribute": is_safe_attribute})(loader=loader)
        env.from_string(source).render()
        env.from_string(source).render()
    ours, oracle = seen.values()
    assert [(c.__module__, c.__name__) for c in ours] == [(c.__module__, c.__name__) for c in oracle]
    assert len(set(ours)) == len(set(oracle)) == 6


@pytest.mark.parametrize(
    "source",
    [
        "{% for g in [(1, 2)]|groupby(0) %}{{ g.grouper }}{{ g.list }}{% endfor %}",
        "{% for g in [(1, 2)]|groupby(0) %}{{ g|attr('grouper') }}{% endfor %}",
        "{% for g in [(1, 2)]|groupby(0) %}{{ g['list'] }}{% endfor %}",
        "{% for g in [(1, 2)]|groupby(0) %}{{ g.nope }}{% endfor %}",
        "{{ [(1, 2)]|groupby(0)|map(attribute='grouper')|list }}",
        "{{ range(3).start }}|{{ range(3).stop }}|{{ range(3).step }}",
        "{{ range(3)['stop'] }}",
        "{{ range(3)|attr('step') }}",
        "{{ range(3).nope }}",
    ],
)
def test_the_groupby_tuple_and_range_fields_are_asked_of_a_custom_is_safe_attribute(source):
    # Jinja2 asks ('_GroupTuple', 'grouper') and ('range', 'start'); a name the object does not have is not asked
    assert _asked(SandboxedEnvironment, source) == _asked(j2sandbox.SandboxedEnvironment, source)


@pytest.mark.parametrize("name", ["grouper", "list", "start", "stop", "step"])
def test_a_custom_is_safe_attribute_can_refuse_the_groupby_tuple_and_range_fields(name):
    refuse = {"is_safe_attribute": lambda self, obj, attr, value: attr != name}
    ours = type("Refusing", (SandboxedEnvironment,), refuse)()
    oracle = type("RefusingJ2", (j2sandbox.SandboxedEnvironment,), refuse)()
    source = "{% for g in [(1, 2)]|groupby(0) %}[{{ g.grouper }}][{{ g.list }}]{% endfor %}[{{ range(3).start }}{{ range(3).stop }}{{ range(3).step }}]"
    assert _outcome_of(ours, source) == _outcome_of(oracle, source)


@pytest.mark.xfail(strict=True, reason="0425: the engine builds no value for the engine's own loop, cycler, namespace and macro, and gives a stand-in for its containers")
@pytest.mark.parametrize(
    "source",
    [
        "{% for i in [1] %}{{ loop.index }}{% endfor %}",
        "{% set ns = namespace(a=1) %}{{ ns.a }}",
        "{% macro m() %}x{% endmacro %}{{ m.name }}",
        "{{ lipsum.__name__ }}",
    ],
)
def test_a_custom_is_safe_attribute_is_given_the_value_of_the_attribute(source):
    values = {}
    for name, base in (("ours", SandboxedEnvironment), ("oracle", j2sandbox.SandboxedEnvironment)):
        seen = []

        def is_safe_attribute(self, obj, attr, value, seen=seen):
            seen.append((attr, value))
            return True

        env = type("Recording", (base,), {"is_safe_attribute": is_safe_attribute})()
        env.from_string(source).render()
        values[name] = seen
    assert values["ours"] == values["oracle"]


SET_METHODS = ["add", "update", "union", "intersection", "difference", "discard", "remove", "pop", "clear", "issubset", "isdisjoint", "copy"]
VIEW_METHODS = ["isdisjoint", "mapping"]


def _asked_by(base, source, **context):
    seen = []

    class Judge(base):
        def is_safe_attribute(self, obj, attr, value):
            seen.append((type(obj).__name__, attr))
            return not (isinstance(obj, (set, type({}.keys()), type({}.values()), type({}.items()))) and attr in SET_METHODS + VIEW_METHODS)

    return seen, _outcome_of(Judge(), source, **context)


@pytest.mark.parametrize("method", SET_METHODS)
@pytest.mark.parametrize("form", ["{{ st.%s }}", "{{ st|attr('%s') }}", "{{ st['%s'] }}"])
def test_is_safe_attribute_is_asked_about_the_methods_of_a_set(method, form):
    source = "{% set st = d.keys() - [] %}" + form % method
    context = {"d": {"a": 1, "b": 2}}
    assert _asked_by(SandboxedEnvironment, source, **context) == _asked_by(j2sandbox.SandboxedEnvironment, source, **context)


@pytest.mark.parametrize("view", ["keys", "values", "items"])
@pytest.mark.parametrize("method", VIEW_METHODS)
@pytest.mark.parametrize("form", ["{{ v.%s }}", "{{ v|attr('%s') }}", "{{ v['%s'] }}"])
def test_is_safe_attribute_is_asked_about_the_attributes_of_a_dict_view(view, method, form):
    source = "{% set v = d." + view + "() %}" + form % method
    context = {"d": {"a": 1, "b": 2}}
    assert _asked_by(SandboxedEnvironment, source, **context) == _asked_by(j2sandbox.SandboxedEnvironment, source, **context)


def test_an_intercepted_operator_with_the_stock_hook_keeps_the_engine_caps():
    # The stock call_binop with the stock table runs Python's operator, which has no size cap: the engine applies the
    # operator itself then (security review of 0412). An overridden hook or table entry is called as in Jinja2
    env = jinja2cpp.sandbox.SandboxedEnvironment(fallback="never")
    env.intercepted_binops = frozenset(["*", "%", "+"])
    env.intercepted_unops = frozenset(["-"])
    for source in ("{{ 'x' * 10**10 }}", "{{ [0] * 10**10 }}", "{{ '%10000000000d' % 1 }}"):
        with pytest.raises(TemplateRuntimeError):
            env.from_string(source).render()
    assert env.from_string("{{ 2 + 3 }}|{{ 'ab' * 2 }}|{{ -x }}").render(x=4) == "5|abab|-4"
    calls = []

    def add(left, right):
        calls.append((left, right))
        return left + right

    env.binop_table["+"] = add
    assert env.from_string("{{ 2 + 3 }}").render() == "5"
    assert calls == [(2, 3)]

    class Logging(jinja2cpp.sandbox.SandboxedEnvironment):
        def call_binop(self, context, operator, left, right):
            calls.append(operator)
            return super().call_binop(context, operator, left, right)

    logging = Logging(fallback="never")
    logging.intercepted_binops = frozenset(["*"])
    calls.clear()
    assert logging.from_string("{{ 'a' * 3 }}").render() == "aaa"
    assert calls == ["*"]


def test_a_changed_default_table_is_called_not_taken_for_the_stock_operator(monkeypatch):
    # Codex review of #1104: an entry the host put in default_binop_table before the environment copied it is the
    # host's callback, not Python's operator, so the engine must not apply the operator in its place
    def refuse(*args):
        raise TemplateRuntimeError("refused")

    monkeypatch.setitem(jinja2cpp.sandbox.SandboxedEnvironment.default_binop_table, "+", refuse)
    monkeypatch.setitem(jinja2cpp.sandbox.SandboxedEnvironment.default_unop_table, "-", refuse)
    env = jinja2cpp.sandbox.SandboxedEnvironment(fallback="never")
    env.intercepted_binops = frozenset(["+"])
    env.intercepted_unops = frozenset(["-"])
    for source in ("{{ 1 + 2 }}", "{{ -x }}"):
        with pytest.raises(TemplateRuntimeError, match="refused"):
            env.from_string(source).render(x=1)


def test_a_hook_patched_onto_the_class_is_called_not_taken_for_the_stock_one(monkeypatch):
    # Codex review of #1104: call_binop or call_unop replaced on SandboxedEnvironment itself is the host's hook
    def refuse(*args):
        raise TemplateRuntimeError("refused")

    monkeypatch.setattr(jinja2cpp.sandbox.SandboxedEnvironment, "call_binop", refuse)
    monkeypatch.setattr(jinja2cpp.sandbox.SandboxedEnvironment, "call_unop", refuse)
    env = jinja2cpp.sandbox.SandboxedEnvironment(fallback="never")
    env.intercepted_binops = frozenset(["+"])
    env.intercepted_unops = frozenset(["-"])
    for source in ("{{ 1 + 2 }}", "{{ -x }}"):
        with pytest.raises(TemplateRuntimeError, match="refused"):
            env.from_string(source).render(x=1)


# A block set into a host dict changes it in Jinja2, in the immutable sandbox too, whose list of refused operations has no
# item assignment. The engine's immutable sandbox refuses it, a deliberate difference (docs/tasks/0672)
def test_block_set_into_a_host_dict():
    source = "{% set d.v %}x{% endset %}"
    context = {"d": {}}
    SandboxedEnvironment().from_string(source).render(context)
    assert context == {"d": {"v": "x"}}
    context = {"d": {}}
    with pytest.raises(SecurityError, match="assignment to item 'v' of 'dict' object is unsafe"):
        ImmutableSandboxedEnvironment().from_string(source).render(context)
    assert context == {"d": {}}
