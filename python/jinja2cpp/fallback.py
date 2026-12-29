"""The fallback to real Jinja2 for what the engine does not do (docs/python.md, "Fallback").

The decision is made in two places and never in the middle of an output: when an environment
is constructed with an option outside the subset (Tier B), and when a template is loaded that the
engine cannot parse. A template the engine renders that includes one it cannot parse raises the
engine's error (task 0430 would route those names at load time). The policy is
``fallback=`` of the environment, or the module default (``set_fallback``, the environment
variable ``JINJA2CPP_FALLBACK``): ``"auto"``, ``"warn"`` or ``"never"``.
"""

import collections
import contextlib
import os
import sys
import threading
import typing as t
import warnings

from . import _jinja2cpp
from .exceptions import TemplateError
from .exceptions import TemplateSyntaxError
from .exceptions import UnsupportedError

MODES = ("auto", "warn", "never")


class FallbackWarning(UserWarning):
    """The ``warn`` mode: jinja2cpp handed something to real Jinja2 (once for each reason)."""


# ---------------------------------------------------------------------------------------------
# Policy and statistics
# ---------------------------------------------------------------------------------------------

_default_mode: t.Optional[str] = None
# The reasons warned about, at most _MAX_WARNED: a reason quotes the engine's error, so there is no end of them, and
# Python's own warning registry keeps each message too
_warned: t.Set[str] = set()
_MAX_WARNED = 100
_counts: t.Dict[str, int] = {
    "environments_native": 0,
    "environments_fallback": 0,
    "loads_native": 0,
    "loads_fallback": 0,
    "renders_fallback": 0,
}
_native_base = 0
# Private, for the module's tests: the engine's Settings::Limits::maxExpressionDepth in the environments
# built while it is set, so that a template Jinja2 compiles fails only the engine's parse (None: the default)
_test_max_expression_depth: t.Optional[int] = None
_lock = threading.Lock()
# Guards the checks and inserts of the caches below, never user code (loaders, extensions, finalize): a class,
# a Jinja2 environment or a wrapper is built outside it, and the first to insert wins
_cache_lock = threading.Lock()


def _check_mode(mode: t.Any) -> str:
    if mode not in MODES:
        raise ValueError(f"fallback must be one of {', '.join(map(repr, MODES))}, not {mode!r}")
    return t.cast(str, mode)


def get_fallback() -> str:
    """The module default of ``fallback=``: JINJA2CPP_FALLBACK when set, else ``"auto"``."""
    global _default_mode
    if _default_mode is None:
        value = os.environ.get("JINJA2CPP_FALLBACK", "auto").strip().lower() or "auto"
        _default_mode = _check_mode(value)
    return _default_mode


def set_fallback(mode: str) -> str:
    """Set the module default of ``fallback=`` (for environments that do not pass it) and return the previous one.

    A test suite calls ``set_fallback("never")`` so that every use of Jinja2 raises UnsupportedError.
    """
    global _default_mode
    previous = get_fallback()
    _default_mode = _check_mode(mode)
    return previous


def resolve_mode(mode: t.Optional[str]) -> str:
    return get_fallback() if mode is None else _check_mode(mode)


def stats(reset: bool = False) -> t.Dict[str, int]:
    """How often the engine and Jinja2 were used since the start (or the last reset).

    ``environments_*`` count constructed environments, ``loads_*`` the templates made by
    ``from_string``, ``get_template``, ``select_template`` and ``Template(...)``, and ``renders_*``
    the calls of ``render``.
    """
    global _native_base
    with _lock:
        result = dict(_counts)
        result["renders_native"] = _jinja2cpp._native_renders() - _native_base
        if reset:
            for key in _counts:
                _counts[key] = 0
            _native_base = _jinja2cpp._native_renders()
            _warned.clear()
    return {key: result[key] for key in sorted(result)}


def _count(key: str) -> None:
    with _lock:
        _counts[key] += 1


def _jinja2() -> t.Any:
    """The jinja2 package, or None when it is not installed."""
    try:
        import jinja2
        import jinja2.sandbox  # noqa: F401
    except ImportError:
        return None
    return jinja2


def _caller_stacklevel() -> int:
    """The stacklevel of warnings.warn that points at the first frame outside this package (the caller's)."""
    level = 2  # the caller of the function that calls this one is frame 2 of its warn
    frame: t.Any = sys._getframe(2)
    while frame is not None:
        name = frame.f_globals.get("__name__", "")
        if name != "jinja2cpp" and not name.startswith("jinja2cpp."):
            break
        level += 1
        frame = frame.f_back
    return level


def require(reason: str, mode: t.Optional[str] = None) -> t.Any:
    """Allow the use of Jinja2 for `reason` or raise UnsupportedError; returns the jinja2 package."""
    mode = resolve_mode(mode)
    if mode == "never":
        raise UnsupportedError(f"{reason} is outside the jinja2cpp subset and fallback='never' (docs/python.md)")
    jinja2 = _jinja2()
    if jinja2 is None:
        raise UnsupportedError(f"{reason} is outside the jinja2cpp subset, and Jinja2 is not installed for the fallback (docs/python.md)")
    if mode == "warn":
        with _lock:
            fresh = reason not in _warned and len(_warned) < _MAX_WARNED
            if fresh:
                _warned.add(reason)
                if len(_warned) == _MAX_WARNED:
                    reason += f" (the {_MAX_WARNED}th reason: further ones are not reported until stats(reset=True))"
        if fresh:
            warnings.warn(f"jinja2cpp falls back to Jinja2: {reason}", FallbackWarning, stacklevel=_caller_stacklevel())
    return jinja2


# ---------------------------------------------------------------------------------------------
# Exceptions
# ---------------------------------------------------------------------------------------------


def map_exception(exc: BaseException) -> BaseException:
    """The jinja2cpp exception of a Jinja2 one (same message and attributes), so that ``except jinja2cpp.X`` catches it."""
    from . import exceptions as ours

    jinja2 = _jinja2()
    if jinja2 is None or not isinstance(exc, jinja2.exceptions.TemplateError) or isinstance(exc, ours.TemplateError):
        return exc
    for cls in type(exc).__mro__:
        name = cls.__name__
        if cls.__module__ != "jinja2.exceptions" or not hasattr(ours, name):
            continue
        target = getattr(ours, name)
        if name in ("TemplateSyntaxError", "TemplateAssertionError"):
            mapped = target(exc.message, exc.lineno, exc.name, exc.filename)
            mapped.source = exc.source
            # translated stays False: str() shows the location, as for an error the engine raises
        elif name == "TemplateNotFound":
            mapped = target(exc.name, exc.message)
        elif name == "TemplatesNotFound":
            mapped = target(exc.templates, exc.message)
        else:
            mapped = target(exc.message)
        mapped.__cause__ = exc
        return t.cast(BaseException, mapped)
    return exc


@contextlib.contextmanager
def mapped() -> t.Iterator[None]:
    """Raise Jinja2's template errors as jinja2cpp's."""
    try:
        yield
    except TemplateError:
        raise
    except Exception as exc:
        new = map_exception(exc)
        if new is exc:
            raise
        raise new.with_traceback(exc.__traceback__)  # __cause__ is the Jinja2 exception


# ---------------------------------------------------------------------------------------------
# Building a Jinja2 environment from a jinja2cpp one
# ---------------------------------------------------------------------------------------------

#: Environment's keyword arguments (not enable_async, which is a Tier B reason itself)
OPTION_NAMES = (
    "block_start_string",
    "block_end_string",
    "variable_start_string",
    "variable_end_string",
    "comment_start_string",
    "comment_end_string",
    "line_statement_prefix",
    "line_comment_prefix",
    "trim_blocks",
    "lstrip_blocks",
    "newline_sequence",
    "keep_trailing_newline",
    "extensions",
    "optimized",
    "undefined",
    "finalize",
    "autoescape",
    "loader",
    "cache_size",
    "auto_reload",
    "bytecode_cache",
    "enable_async",
)

_OURS_EXTENSIONS = ("do", "loopcontrols", "i18n")
_EXTENSION_CLASSES = {"ExprStmtExtension": "do", "LoopControlExtension": "loopcontrols", "InternationalizationExtension": "i18n"}
_loader_class: t.Any = None


def is_own_extension(extension: t.Any) -> bool:
    """Whether the engine implements `extension`: one of jinja2.ext.do, loopcontrols and i18n, by name or class."""
    if isinstance(extension, str):
        module, _, name = extension.rpartition(".")
        return module in ("jinja2.ext", "jinja2cpp.ext") and name in _OURS_EXTENSIONS
    if isinstance(extension, type):
        return extension.__module__ in ("jinja2.ext", "jinja2cpp.ext") and extension.__name__ in _EXTENSION_CLASSES
    return False


def _jinja2_extension(extension: t.Any) -> t.Any:
    if not is_own_extension(extension):
        return extension
    name = extension.rpartition(".")[2] if isinstance(extension, str) else _EXTENSION_CLASSES[extension.__name__]
    return f"jinja2.ext.{name}"


def _wrap_loader(jinja2: t.Any, loader: t.Any) -> t.Any:
    """A jinja2 loader that asks `loader.get_source`: jinja2cpp's loaders compile with the engine, Jinja2's with its own."""
    global _loader_class
    if loader is None or isinstance(loader, jinja2.loaders.BaseLoader):
        return loader
    if _loader_class is None:
        from .loaders import BaseLoader as OurBase

        class WrappedLoader(jinja2.loaders.BaseLoader):  # type: ignore[name-defined, misc]
            def __init__(self, inner: t.Any) -> None:
                self.inner = inner
                self.has_source_access = getattr(inner, "has_source_access", True)

            def get_source(self, environment: t.Any, template: str) -> t.Any:
                # The loader is the jinja2cpp environment's: it reads that one, not the delegate
                return self.inner.get_source(loader_environment(environment), template)

            def list_templates(self) -> t.List[str]:
                return t.cast(t.List[str], self.inner.list_templates())

            def load(self, environment: t.Any, name: str, globals: t.Optional[t.MutableMapping[str, t.Any]] = None) -> t.Any:
                if type(self.inner).load is not OurBase.load:  # a loader of its own: it calls environment.compile
                    return self.inner.load(environment, name, globals)
                return super().load(environment, name, globals)

        _loader_class = WrappedLoader
    return _loader_class(loader)


_UNDEFINED_NAMES = ("Undefined", "ChainableUndefined", "DebugUndefined", "StrictUndefined")


def _convert_undefined(jinja2: t.Any, value: t.Any) -> t.Any:
    """Jinja2's Undefined class for the `undefined` option: the four classes of jinja2cpp are mapped, a class of Jinja2's is
    and a subclass of theirs (all ``jinja2.Undefined`` subclasses) are given as they are, any other is refused (Jinja2
    asserts a ``jinja2.Undefined`` subclass)."""
    if isinstance(value, type) and value.__module__ == "jinja2cpp.runtime" and value.__name__ in _UNDEFINED_NAMES:
        return getattr(jinja2.runtime, value.__name__)
    if isinstance(value, type) and issubclass(value, jinja2.Undefined):
        return value
    name = getattr(value, "__qualname__", repr(value))
    raise UnsupportedError(f"the undefined class {name} is not a jinja2.Undefined subclass, so Jinja2 cannot use it (docs/python.md, \"Fallback\")")


def _convert_option(jinja2: t.Any, name: str, value: t.Any) -> t.Any:
    if name == "extensions":
        return [_jinja2_extension(e) for e in value]
    if name == "undefined":
        return _convert_undefined(jinja2, value)
    if name == "loader":
        return _wrap_loader(jinja2, value)
    return value


#: The classes of Jinja2's Environment that a jinja2cpp one can replace, on its class or on an instance
CUSTOM_CLASS_NAMES = ("context_class", "code_generator_class")


def is_stock_class(value: t.Any) -> bool:
    """Whether a ``context_class`` or ``code_generator_class`` is unset or Jinja2's own."""
    if value is None:
        return True
    return str(getattr(value, "__module__", "")).split(".")[0] in ("jinja2", "jinja2cpp") and getattr(value, "__name__", "") in ("Context", "CodeGenerator")


def set_custom_class(jenv: t.Any, name: str, value: t.Any) -> None:
    """A ``context_class`` or ``code_generator_class`` set on the instance, on the delegate: it wins over the class's,
    also when it is Jinja2's default (ours, and None, stand for that one)."""
    if is_stock_class(value):
        value = getattr(_jinja2().Environment, name)
    setattr(jenv, name, value)


def loader_environment(environment: t.Any) -> t.Any:
    """What a loader of jinja2cpp gets for the Jinja2 environment `environment`: the jinja2cpp environment it stands for.
    An overlay has settings of its own, so it is passed as it is, as in Jinja2."""
    if environment.overlayed:
        return environment
    return environment.__dict__.get("_jinja2cpp_owner", environment)


def _custom_class(env_class: type, name: str) -> t.Any:
    """``context_class`` or ``code_generator_class`` of a jinja2cpp Environment class when it is not Jinja2's own, else None."""
    value = getattr(env_class, name, None)
    return None if is_stock_class(value) else value


def instance_reason(env: t.Any) -> t.Optional[str]:
    """Why an environment with a ``context_class`` or ``code_generator_class`` set on the instance needs Jinja2."""
    for name in CUSTOM_CLASS_NAMES:
        if not is_stock_class(env.__dict__.get(name)):
            return f"a custom {name}"
    return None


def _owner_of(jenv: t.Any) -> t.Any:
    """The jinja2cpp environment a delegate Jinja2 environment stands for (a strong reference: a ``compile_expression``
    result or a template can outlive every other reference to the jinja2cpp environment, and keeps its policy)."""
    owner = jenv.__dict__.get("_jinja2cpp_owner")
    if owner is None:
        from .exceptions import SecurityError

        raise SecurityError("the sandbox policy of this environment is not available")  # fail closed
    return owner


def _owner_override(owner: t.Any, name: str) -> t.Any:
    """The owner's method `name` when it is not the sandbox's own, else None: the stock one then runs, Jinja2's.

    Stock means the original function (``sandbox.is_stock_sandbox_hook`` and its snapshots) bound to this very environment: an override
    of the class, a patch of it, a function set on the instance, or a method of another environment is an override.
    """
    from .sandbox import _STOCK_OTHER_HOOK_FUNCTIONS
    from .sandbox import is_stock_sandbox_hook

    method = getattr(owner, name)
    if name in _STOCK_OTHER_HOOK_FUNCTIONS:
        stock = getattr(method, "__self__", None) is owner and getattr(method, "__func__", None) is _STOCK_OTHER_HOOK_FUNCTIONS[name]
    else:
        stock = is_stock_sandbox_hook(owner, name)
    if stock:
        return None
    return method


def _jinja2_missing() -> t.Any:
    import jinja2.utils

    return jinja2.utils.missing


def _to_jinja2_undefined(jenv: t.Any, value: t.Any) -> t.Any:
    """`value` as a value of Jinja2's runtime: an undefined of jinja2cpp (made by ``super().getattr`` of an override,
    ``self.undefined``) becomes an undefined of Jinja2 of the same kind, with its hint, object, name and exception.

    A value of exactly the environment's own ``undefined`` class becomes the delegate's ``undefined`` (which keeps a
    user subclass of Jinja2's); any other by its nearest stock base (Undefined, ChainableUndefined, DebugUndefined,
    StrictUndefined), so a ``StrictUndefined`` an override returns stays strict on a default environment.
    """
    from .runtime import Undefined as OurUndefined
    from .runtime import missing as our_missing

    if not isinstance(value, OurUndefined):
        return value
    jinja2 = _jinja2()
    cls = type(value)
    owner = _owner_of(jenv)
    if cls is owner.undefined:
        target = jenv.undefined
    else:
        target = next((getattr(jinja2.runtime, c.__name__) for c in cls.__mro__ if c.__module__ == "jinja2cpp.runtime" and c.__name__ in _UNDEFINED_NAMES), jenv.undefined)
    obj = value._undefined_obj
    return target(
        hint=value._undefined_hint,
        obj=_jinja2_missing() if obj is our_missing else obj,
        name=value._undefined_name,
        exc=value._undefined_exception,
    )


def _forwarding_sandbox(base: type) -> type:
    """`base` (a Jinja2 sandbox class) whose policy hooks ask the jinja2cpp environment that owns it, each time they run.

    All of them: ``is_safe_attribute``, ``is_safe_callable``, ``unsafe_undefined``, ``call``, ``getattr``, ``getitem``,
    ``wrap_str_format``, ``call_binop``, ``call_unop`` and the compile-time ``intercepted_binops`` and
    ``intercepted_unops``. So a hook overridden on the class, patched onto it or set on the instance, before or after a
    template was made, is what Jinja2 runs, as in Jinja2 (docs/python.md, "Fallback"). A hook the owner has not
    overridden is Jinja2's own (the owner's would make jinja2cpp undefined values); what an override returns as a
    jinja2cpp undefined value becomes the delegate's undefined class. ``call_binop`` and ``call_unop`` always go to the
    owner: the stock ones read its ``binop_table`` and ``unop_table``.
    """

    class ForwardingSandbox(base):  # type: ignore[valid-type, misc]
        @property  # type: ignore[misc]
        def intercepted_binops(self) -> t.Any:  # read by the compiler of Jinja2, at compile time
            return _owner_of(self).intercepted_binops

        @property  # type: ignore[misc]
        def intercepted_unops(self) -> t.Any:
            return _owner_of(self).intercepted_unops

        def is_safe_attribute(self, obj: t.Any, attr: str, value: t.Any) -> bool:
            return t.cast(bool, _owner_of(self).is_safe_attribute(obj, attr, value))

        def is_safe_callable(self, obj: t.Any) -> bool:
            return t.cast(bool, _owner_of(self).is_safe_callable(obj))

        def unsafe_undefined(self, obj: t.Any, attribute: str) -> t.Any:
            method = _owner_override(_owner_of(self), "unsafe_undefined")
            return _to_jinja2_undefined(self, method(obj, attribute)) if method is not None else super().unsafe_undefined(obj, attribute)

        def wrap_str_format(self, value: t.Any) -> t.Any:
            method = _owner_override(_owner_of(self), "wrap_str_format")
            return method(value) if method is not None else super().wrap_str_format(value)

        def getattr(self, obj: t.Any, attribute: str) -> t.Any:
            method = _owner_override(_owner_of(self), "getattr")
            return _to_jinja2_undefined(self, method(obj, attribute)) if method is not None else super().getattr(obj, attribute)

        def getitem(self, obj: t.Any, argument: t.Any) -> t.Any:
            method = _owner_override(_owner_of(self), "getitem")
            return _to_jinja2_undefined(self, method(obj, argument)) if method is not None else super().getitem(obj, argument)

        def call_binop(self, context: t.Any, operator: str, left: t.Any, right: t.Any) -> t.Any:
            return _owner_of(self).call_binop(context, operator, left, right)

        def call_unop(self, context: t.Any, operator: str, arg: t.Any) -> t.Any:
            return _owner_of(self).call_unop(context, operator, arg)

        def call(__self, __context: t.Any, __obj: t.Any, *args: t.Any, **kwargs: t.Any) -> t.Any:  # noqa: B902, N805
            method = _owner_override(_owner_of(__self), "call")
            if method is not None:
                return _to_jinja2_undefined(__self, method(__context, __obj, *args, **kwargs))
            return super().call(__context, __obj, *args, **kwargs)

    ForwardingSandbox.__name__ = base.__name__
    ForwardingSandbox.__qualname__ = base.__qualname__
    return ForwardingSandbox


def _publish_class(owner: type, attribute: str, cls: type) -> type:
    """Keep `cls` on the class `owner` unless another thread did first; returns the one kept. Only a dict read and
    a ``setattr`` under the lock: no hash or equality of the user's objects runs."""
    with _cache_lock:
        kept = owner.__dict__.get(attribute)
        if kept is None:
            setattr(owner, attribute, cls)  # (nanobind's metaclass has its own __setattr__)
            kept = cls
    return t.cast(type, kept)


def jinja2_class(jinja2: t.Any, env_class: type) -> t.Any:
    """The Jinja2 class a jinja2cpp Environment class stands for (``_jinja2_class_path``), with its ``context_class`` and
    ``code_generator_class`` and, for a sandbox, hooks that forward to the jinja2cpp environment."""
    import importlib

    cached = env_class.__dict__.get("_jinja2cpp_jinja2_class")  # on the class, so that it goes with it
    if cached is not None:
        return cached
    path: str = getattr(env_class, "_jinja2_class_path", "jinja2.Environment")
    module, _, name = path.rpartition(".")
    cls = getattr(importlib.import_module(module), name)
    if issubclass(cls, jinja2.sandbox.SandboxedEnvironment):
        cls = _forwarding_sandbox(cls)
    extra = {n: v for n in ("context_class", "code_generator_class") if (v := _custom_class(env_class, n)) is not None}
    if extra:
        cls = type(cls.__name__, (cls,), extra)
    return _publish_class(env_class, "_jinja2cpp_jinja2_class", cls)


def build_environment(env: t.Any, options: t.Optional[t.Dict[str, t.Any]] = None) -> t.Any:
    """A jinja2 Environment with `env`'s configuration: `options` (the constructor's arguments), else read from `env`.

    Its filters, tests, globals and policies are chains over `env`'s live dicts, so a change to them is seen by
    the templates made before it.
    """
    jinja2 = _jinja2()
    construction = options is not None
    if options is None:
        options = {name: getattr(env, name) for name in OPTION_NAMES}
    kwargs = {name: _convert_option(jinja2, name, value) for name, value in options.items()}
    jenv = jinja2_class(jinja2, type(env))(**kwargs)
    jenv.__dict__["_jinja2cpp_owner"] = env
    for name in CUSTOM_CLASS_NAMES:  # set on the instance: it wins over the class's, as in Jinja2
        if name in env.__dict__:
            set_custom_class(jenv, name, env.__dict__[name])
    if construction:
        return jenv  # the environment has no filters, tests or globals of its own yet
    callables = env._gettext_newstyle
    if callables is not None and hasattr(jenv, "install_gettext_callables"):
        # Newstyle gettext runs in the engine and is not in env.globals: Jinja2 installs its own wrappers, before the
        # dicts are chained, so that they go to the delegate's own globals
        jenv.install_gettext_callables(callables[0], callables[1], newstyle=True, pgettext=callables[2], npgettext=callables[3])
    jenv.newstyle_gettext = env.newstyle_gettext  # it may have changed since the install, which `{% trans %}` follows
    for name in ("filters", "tests", "globals"):
        setattr(jenv, name, collections.ChainMap(getattr(env, name), getattr(jenv, name)))
    jenv.policies = env.policies
    return jenv


def delegate_for(env: t.Any) -> t.Any:
    """The Jinja2 environment of a native `env`, made once and again when its options (or the dicts it holds) change.

    Jinja2 caches the templates it loads in it, so ``get_template`` is as cached as Jinja2's.
    """
    key = [getattr(env, name) for name in OPTION_NAMES]
    key += [type(env), env.filters, env.tests, env.globals, env.policies, env.newstyle_gettext, env._gettext_newstyle]
    key += [env.__dict__.get(name) for name in CUSTOM_CLASS_NAMES]
    def matches(cached: t.Any) -> bool:  # compares the user's objects (loader, extensions): never under the lock
        return cached is not None and all(a is b or (not isinstance(a, dict) and a == b) for a, b in zip(cached[0], key))

    seen = env.__dict__.get("_fb_delegate")
    if matches(seen):
        return seen[1]
    jenv = build_environment(env)  # user code (extensions' __init__) runs here, outside the lock
    with _cache_lock:
        latest = env.__dict__.get("_fb_delegate")
        if latest is seen:  # nobody published meanwhile
            env.__dict__["_fb_delegate"] = (key, jenv)
            return jenv
    if matches(latest):  # another thread built it for the same settings: its environment (and cache) is the one
        return latest[1]
    with _cache_lock:
        env.__dict__["_fb_delegate"] = (key, jenv)
    return jenv


# ---------------------------------------------------------------------------------------------
# What is outside the subset
# ---------------------------------------------------------------------------------------------

#: Jinja2's default policies (jinja2.defaults.DEFAULT_POLICIES)
DEFAULT_POLICIES: t.Dict[str, t.Any] = {
    "compiler.ascii_str": True,
    "urlize.rel": "noopener",
    "urlize.target": None,
    "urlize.extra_schemes": None,
    "truncate.leeway": 5,
    "json.dumps_function": None,
    "json.dumps_kwargs": {"sort_keys": True},
    "ext.i18n.trimmed": False,
}


class _Unconvertible(Exception):
    """A policy value the engine cannot take as it is (native_policies)."""


def _snapshot(value: t.Any) -> t.Any:
    """A copy of the plain containers of a policy value, to notice an in-place edit later."""
    kind = type(value)
    if kind is dict:
        return {k: _snapshot(v) for k, v in value.items()}
    if kind is list:
        return [_snapshot(v) for v in value]
    if kind is set:
        return set(value)
    return value


def _policy(policies: t.Mapping[str, t.Any], key: str) -> t.Any:
    try:
        return policies[key]
    except KeyError:
        raise _Unconvertible(f"env.policies has no {key!r}") from None


def _text(key: str, value: t.Any) -> str:
    if not isinstance(value, str):
        raise _Unconvertible(f"env.policies[{key!r}] is {type(value).__name__}, not str")
    return str(value)


def _json_dumps_policy(function: t.Any, kwargs: t.Any) -> t.Dict[str, t.Any]:
    """The native fields of json.dumps_function and json.dumps_kwargs, or a wrapper of the call Jinja2 makes."""
    if not isinstance(kwargs, dict):
        raise _Unconvertible("env.policies['json.dumps_kwargs'] is not a dict")
    if function is not None and not callable(function):
        raise _Unconvertible("env.policies['json.dumps_function'] is not callable")
    native: t.Dict[str, t.Any] = {"sort_keys": False, "ensure_ascii": True, "indent": None, "separators": None, "dumps": None}
    plain = function is None and all(isinstance(k, str) for k in kwargs) and set(kwargs) <= {"sort_keys", "ensure_ascii", "indent", "separators"}
    if plain:
        try:
            native["sort_keys"] = bool(kwargs.get("sort_keys", False))
            native["ensure_ascii"] = bool(kwargs.get("ensure_ascii", True))
            indent = kwargs.get("indent")
            if isinstance(indent, int):  # bool too: json.dumps takes ' ' * indent
                indent = " " * indent
            elif indent is not None and not isinstance(indent, str):
                plain = False
            native["indent"] = indent
            separators = kwargs.get("separators")
            if separators is not None:
                if isinstance(separators, (tuple, list)) and len(separators) == 2 and all(isinstance(x, str) for x in separators):
                    native["separators"] = (str(separators[0]), str(separators[1]))
                else:
                    plain = False
        except Exception:
            plain = False
    if plain:
        return native
    import json

    dumps = json.dumps if function is None else function
    frozen = _snapshot(kwargs)

    def wrapper(value: t.Any, **extra: t.Any) -> t.Any:
        # htmlsafe_json_dumps(value, dumps=dumps, **{**kwargs, indent}) of Jinja2's tojson
        return dumps(value, **{**frozen, **extra})

    native["dumps"] = wrapper
    return native


def native_policies(policies: t.Any) -> t.Tuple[t.Any, t.Optional[t.Dict[str, t.Any]], t.Optional[str]]:
    """What the engine takes of ``env.policies`` (python/src/environment.cpp, PyEnvironment::Enter): a copy of them to
    compare the next time, the values as native fields, and why not (the policy key and what is wrong) when the engine
    cannot take them. The fallback to Jinja2 is for the last case only."""
    if not isinstance(policies, dict):
        return None, None, f"env.policies is {type(policies).__name__}, not a dict"
    snapshot = {k: _snapshot(v) for k, v in policies.items()}
    try:
        rel = _policy(policies, "urlize.rel")
        target = _policy(policies, "urlize.target")
        schemes = _policy(policies, "urlize.extra_schemes")
        leeway = _policy(policies, "truncate.leeway")
        trimmed = _policy(policies, "ext.i18n.trimmed")
        fields: t.Dict[str, t.Any] = {"rel": _text("urlize.rel", rel) if rel else ""}
        if target:
            if type(target) is not str:
                raise _Unconvertible(f"env.policies['urlize.target'] is {type(target).__name__}, not str")
            fields["target"] = target
        else:
            fields["target"] = None
        if schemes:
            if iter(schemes) is schemes:
                raise _Unconvertible("env.policies['urlize.extra_schemes'] is an iterator, which only one render could read")
            fields["schemes"] = [_text("urlize.extra_schemes", x) for x in schemes]
        else:
            fields["schemes"] = []
        if not isinstance(leeway, int) or not -(2**63) <= leeway < 2**63:
            raise _Unconvertible(f"env.policies['truncate.leeway'] is not an int that fits 64 bits: {leeway!r}")
        fields["leeway"] = int(leeway)
        fields["trimmed"] = bool(trimmed)
        fields.update(_json_dumps_policy(_policy(policies, "json.dumps_function"), _policy(policies, "json.dumps_kwargs")))
    except _Unconvertible as error:
        return snapshot, None, str(error)
    except Exception as error:  # e.g. a policy value whose truthiness or iteration raises
        return snapshot, None, f"env.policies cannot be read: {error!r}"
    return snapshot, fields, None


def policies_reason(policies: t.Any) -> t.Optional[str]:
    """Why an environment with these policies needs Jinja2 (Tier B), or None: a value the engine cannot take."""
    return native_policies(policies)[2]


def options_reason(env_class: type, options: t.Mapping[str, t.Any]) -> t.Optional[str]:
    """Why an environment with these constructor arguments needs Jinja2 (Tier B), or None."""
    reason: t.Optional[str] = getattr(env_class, "_tier_b_reason", None)
    if reason:
        return reason
    if options.get("enable_async"):
        return "enable_async=True"
    for name in ("context_class", "code_generator_class"):
        if _custom_class(env_class, name) is not None:
            return f"a custom {name}"
    for extension in options.get("extensions", ()):
        if not is_own_extension(extension):
            return f"the extension {extension!r}"
    return None


# ---------------------------------------------------------------------------------------------
# Templates
# ---------------------------------------------------------------------------------------------

def fallback_class(template_class: type) -> type:
    """The subclass of `template_class` whose instances are Jinja2's templates.

    ``environment.FallbackTemplate`` is put before `template_class`, so its methods win over the engine's. That is
    also over a user's override, which is refused: ``UnsupportedError`` names the methods (nanobind allows
    one nanobind base, so the mixin cannot sit between the user's class and the engine's ``Template``).
    """
    cls = template_class.__dict__.get("_jinja2cpp_fallback_class")  # on the class, so that it goes with it
    if cls is not None:
        return t.cast(type, cls)
    from . import environment

    stock = (environment.Template, _jinja2cpp.Template, object)
    overridden = sorted(
        name
        for name in environment.FallbackTemplate.__dict__
        # What Python itself puts in every class's __dict__ (3.13 adds __firstlineno__ and __static_attributes__)
        if name not in ("__dict__", "__weakref__", "__module__", "__doc__", "__qualname__", "__firstlineno__", "__static_attributes__")
        and (owner := next((c for c in template_class.__mro__ if name in c.__dict__), None)) is not None
        and owner not in stock
    )
    if overridden:
        raise UnsupportedError(
            f"the template_class {template_class.__qualname__} overrides {', '.join(overridden)}, which a template made by Jinja2 "
            "(the fallback) implements itself: the override would be ignored (docs/python.md, \"Fallback\")"
        )
    # named as the user's class, so that repr() and tracebacks show it
    cls = type(template_class.__name__, (environment.FallbackTemplate, template_class), {"__module__": template_class.__module__})
    cls.__qualname__ = template_class.__qualname__
    return _publish_class(template_class, "_jinja2cpp_fallback_class", cls)


def fallback_template(env: t.Any, jinja2_template: t.Any, template_class: t.Optional[type] = None, source: t.Any = None) -> t.Any:
    """The jinja2cpp template for a template of Jinja2 that `env` loaded: the same object while Jinja2 keeps the template
    (its ``get_template`` cache), counted as a load once."""
    template_class = template_class or env.template_class
    if not (isinstance(template_class, type) and issubclass(template_class, _jinja2cpp.Template)):
        raise TypeError(f"template_class must be a subclass of jinja2cpp.Template, not {template_class!r}")
    cls = fallback_class(template_class)
    # Keyed by id(cls) (the instance keeps the class alive), so no hash of the user's class runs under the lock
    wrappers = jinja2_template.__dict__.get("_jinja2cpp_wrappers")
    if wrappers is not None and (found := wrappers.get(id(cls))) is not None:
        return found
    instance = cls.__new__(cls)  # the user's __new__ may load other templates: outside the lock
    instance.__dict__["_jt"] = jinja2_template
    instance.__dict__["_fb_jt"] = jinja2_template
    instance.__dict__["_environment"] = env
    if isinstance(source, str):
        instance.__dict__["_fb_source"] = source
    with _cache_lock:
        wrappers = jinja2_template.__dict__.setdefault("_jinja2cpp_wrappers", {})
        found = wrappers.get(id(cls))
        if found is None:
            wrappers[id(cls)] = instance
    if found is not None:
        return found
    _count("loads_fallback")
    return instance


def _via_jinja2(env: t.Any, error: BaseException, make: t.Callable[[t.Any], t.Any], what: str) -> t.Any:
    """`error` is the engine's refusal to parse: `make(jinja2_env)` is the answer of Jinja2, whose own error is raised
    (as the jinja2cpp class) when it fails too. The engine's error stays when fallback is off or Jinja2 is missing."""
    mode = env._fallback_mode_
    if mode == "never" or _jinja2() is None:
        raise error
    try:
        jenv = delegate_for(env)
    except UnsupportedError as unsupported:
        raise unsupported from error
    except Exception as exc:
        raise error from exc
    with mapped():
        result = make(jenv)
    require(f"a {what} the engine cannot parse ({_first_line(error)})", mode)
    return result


def is_unparsable(error: BaseException) -> bool:
    """Whether `error` is the engine's refusal to parse the template it loaded: a syntax error, or a template nested deeper
    than the engine's own limits, which are not Jinja2's. A RecursionError of Python's (a loader's) is not."""
    return isinstance(error, TemplateSyntaxError) or getattr(error, "_jinja2cpp_unparsable", False) is True


def load_fallback(env: t.Any, error: BaseException, make: t.Callable[[t.Any], t.Any], template_class: t.Optional[type] = None, source: t.Any = None) -> t.Any:
    """`error` is the engine's refusal to parse a template: let Jinja2 parse it (``make(jinja2_env)``)."""
    jt = _via_jinja2(env, error, make, "template")
    return fallback_template(env, jt, template_class, source)


def parse_fallback(env: t.Any, error: BaseException, make: t.Callable[[t.Any], t.Any]) -> t.Any:
    """Jinja2's node tree of a source the engine cannot parse (``Environment.parse``)."""
    return _via_jinja2(env, error, make, "source")


def _first_line(error: BaseException) -> str:
    message = getattr(error, "message", None) or str(error)
    return str(message).splitlines()[0] if message else type(error).__name__


def jinja2_template_of(template: t.Any, reason: str) -> t.Any:
    """Jinja2's template for a template of the engine (made from its source or name), for what only Jinja2 has."""
    jt = template.__dict__.get("_fb_jt")
    if jt is not None:
        return jt
    env = template.environment
    require(reason, env._fallback_mode_)
    source = template.__dict__.get("_fb_source")
    name = template.__dict__.get("_fb_name")
    own_globals = dict(template.globals.maps[0])
    with mapped():
        jenv = delegate_for(env)
        if source is not None:
            jt = jenv.from_string(source, own_globals)
        elif name is not None:
            jt = jenv.get_template(name, None, own_globals)
        else:
            raise UnsupportedError(f"{reason}: this template was not made by from_string or get_template, so Jinja2 has no source for it")
    _count("loads_fallback")
    template.__dict__["_fb_jt"] = jt
    return jt


def remember(template: t.Any, source: t.Any = None, name: t.Any = None) -> t.Any:
    """Keep what Jinja2 needs to load `template` again (``blocks``, ``new_context``, ...)."""
    try:
        if source is not None:
            template.__dict__["_fb_source"] = source
        if name is not None:
            template.__dict__["_fb_name"] = name
    except (AttributeError, TypeError):  # pragma: no cover - a template class with __slots__
        pass
    return template
