# Trust model

This page says which combinations of templates, data, loaders and host callables Jinja2C++
supports, what the library enforces for each, and what isolation the host has to provide
itself. It describes the 2.0 line. To report a vulnerability, see [SECURITY.md](../SECURITY.md).

Python Jinja2 needs a `SandboxedEnvironment` because a template can reach Python objects
through attributes. A Jinja2C++ template reaches only the values, callables and loaders the
host hands it, so there is no sandbox mode to switch on (see the Sandbox row in
[parity.md](parity.md)). A host that wants to narrow what templates may do with the engine's
own values can set the optional `Settings::sandboxPolicy` (`jinja2cpp/sandbox_policy.h`).
A template can still ask for CPU time and memory, call host code and load files. The rest of
this page is about those.

## Tiers

| | Templates | Data | Configuration | Supported |
|---|---|---|---|---|
| Tier 0 | written by the host's developers | untrusted (user input, documents, API responses) | defaults | yes |
| Tier 1 | written by the host's users | untrusted | `UntrustedSettings()` (or `UntrustedLimits()` and tighter values), a loader whose root holds only templates (`ConfinedFileSystem` recommended), no callables the host would not hand to the template author | yes, with the limits listed below |
| | written by the host's users | any | default settings, or a loader root that holds other files | no: nothing bounds the render's time or memory, and every file under the root is readable |
| | hostile, several tenants in one process | any | any | no: run each tenant's renders in its own process or container (see [Containment](#containment)) |

**Tier 0.** Data never executes and never names a file: only template text reaches the
parser, and only names written in the template (or computed from data by template code the
host wrote) reach the loader. A crash or memory error that data alone can cause is a security
bug. Autoescape protects this data as described in [Escaping](#escaping).

Time and memory in tier 0 grow with the data: a trusted `{{ items|join('') }}` builds a string
as long as the data it is given. The host bounds the size of the data it passes (or sets
`Settings::Limits`, which apply in tier 0 too). Beyond that, a hang or an allocation out of
proportion to the data (a small input that makes the engine build a huge value or loop without
end) is a security bug, except where [Known gaps](#known-gaps) lists the operation: those gaps
apply to both tiers.

**Tier 1.** In addition:

- Template text that crashes the process, corrupts memory or reads memory it should not is a
  security bug, whatever the template does.
- A template reaches files only through the configured loaders, by the name rules of
  [Loaders](#loaders). With `ConfinedFileSystem` it never reads a file outside the root, links
  included; with `RealFileSystem` the links inside the root are the host's choice.
- Every `Settings::Limits` field that is set ends a render that passes it with an error
  `Result`, code `ResourceLimitExceeded` (18) with the field name in `ExtraParams[1]`; depth
  limits report `RecursionLimitExceeded` (12). Load and Render report errors as a `Result`;
  only `std::bad_alloc` passes through, which the contract reserves for real system memory
  exhaustion: every operation that grows a string or list checks `maxSequenceSize` before it
  allocates ([0263](tasks/0263-per-operation-size-checks.md)). The memory contract is the README's
  "Memory and threads" section and [api-2.0.md 3.9](api-2.0.md#39-memory-and-allocation).
- Counted render work is bounded by `maxRenderSteps`; wall-clock time by `maxRenderTime`, when
  the host sets it. Both are cooperative, and Load runs under neither. The step count is checked
  between engine steps, and a step is not a bounded amount of CPU (a filter over a long string is
  one step, whose time grows with the string, and `sum` of lists or a comparison of long equal
  lists takes more). The time is also checked inside a step, each few thousand characters or
  items, so `maxRenderTime` stops such a filter; host code,
  one bulk copy or encoding conversion of a value and the freeing of the values run to their end.
  Load does evaluate the constant expressions Jinja2 folds when it compiles, also in code that
  never renders: under the template's limits, or, when it sets none, under a small built-in budget
  past which an expression is left unfolded ([0569](tasks/0569-load-fold-cpu-budget.md)).
  `UntrustedLimits()` sets a step budget and a time limit of 30 seconds but leaves `maxTemplateSize` unset;
  set `maxTemplateSize` when template sources come from users, and enforce a host timeout over
  Load and Render wherever availability matters (see [Containment](#containment)).
- The template author sees whatever the template renders, and the text of any error the host
  shows them (see [Errors](#errors)).

What the library does not yet deliver is listed under [Known gaps](#known-gaps): until those
tasks land, the memory one render uses is not bounded by the library alone.

## Escaping

Autoescape is off by default, as in Python; `UntrustedSettings()` turns it on, and
`Settings::autoescapeSelector` chooses it per template name like Python's `select_autoescape`.
With autoescape on, string data printed by `{{ }}` is escaped for `& < > " '`, which makes it
safe in HTML text and in quoted values of attributes that hold plain text (`title`, `alt`,
`value`, `class`, ...). It cannot make data safe where the browser interprets the value as code
or markup: inside `<script>` or `<style>`, in event-handler attributes (`onclick`), `style` or
`srcdoc`, in unquoted attributes, or as a URL (`href="javascript:..."`). `|tojson` escapes
`< > & '` for embedding JSON in HTML.

Autoescape protects against untrusted *data*, not untrusted *templates*: a template author can
always print raw HTML with `|safe`, `{% autoescape false %}` or by writing it as template text.
A `jinja2::Markup` value the host passes (or a callable returns) is trusted as safe HTML and is
printed unescaped; never build one from untrusted text.

## Host code

The host decides what a template can call: values and callables in the render parameters and
globals, filters and tests added with `AddFilter`/`AddTest`, reflected objects and their
accessors, `Settings::finalize`, gettext callables, custom `IFilesystemHandler`s. Jinja2C++
treats all of them as trusted host code:

- A callable runs with whatever arguments the template passes. Give a tier 1 template only
  callables that are safe for any arguments its author can write. A callable declared with a
  `*context` parameter sees the whole render context.
- Nothing preempts a running callable, accessor or loader. A callable that blocks or loops
  holds the render; `maxRenderTime` is checked when it returns.
- An exception a callable throws becomes an error `Result` (`UserCallableException`, 15)
  carrying its `what()` text.
- A render started from inside a callable gets the limits of its own template, not what is
  left of the outer render's budget, and shares the thread's stack check with it.
- Unknown filters and tests fail at Load; user callables are not usable as filters unless
  `Settings::userCallablesAsFilters` is set.

## Loaders

`MemoryFileSystem` serves only the names the host added.

`RealFileSystem` follows the name rules of Python's `FileSystemLoader` since 2.0:

- A name is split at `/`. A name with a `..` piece is not found.
- Empty and `.` pieces are skipped, so `/a.j2`, `./a.j2` and `a.j2` name the same file under
  the root; an absolute host path names a file under the root too, never the host file.
- On Windows a name holding `\` or `:` is not found: `dir\a.j2` is not another spelling of
  `dir/a.j2`, and a drive letter never names a host path.
- A name holding NUL is not found. Only regular files are found: no directories, FIFOs or
  devices.
- Symbolic links are followed wherever they point, as in Python. A root that holds links the
  host does not control is not confined.
- Failures give an empty stream or optional; `GetLastModificationDate` does not throw and no
  message carries the host path.

**1.x.** Up to 1.3.2, `RealFileSystem` appended the name to the root without checks: a name
with `../` pieces, or `../` pieces followed by an absolute path, opened files outside the root.
A 1.x host that loads templates whose names users can influence must vet those names itself.

`ConfinedFileSystem` (new in 2.0) follows the same name rules and opens a file only if the
file actually read lies under the root:

- The root path itself is trusted, links in it included. Below it, a link is followed only
  while it resolves inside the root: on POSIX an absolute link target, or a `..` that climbs
  above the root, is not found. On Windows the opened file's final path must lie under the
  root's final path.
- The check applies to the opened descriptor or handle, so a link swapped while a template
  loads cannot reach outside, and a FIFO or device is never read.
- Hard links and POSIX mount points under the root count as inside it.

Recommended for tier 1. Custom `IFilesystemHandler`s are host code: they enforce whatever
rules they implement.

The rules are pinned by the `RealFsNamesTest` and `ConfinedFsTest` rows in
[test/filesystem_handler_test.cpp](../test/filesystem_handler_test.cpp), which build a
disposable root with a file outside it, links leading in and out, a FIFO and a thread that
swaps a link while another loads through it.

## Resource limits

Built in, whatever the settings:

| Bound | Value | Reported as |
|---|---|---|
| Items or characters one checked operation builds (`range`, `*`, `center`, `indent`, `tojson`, ...) | 2^26 (`maxSequenceSize` can lower it) | 18 |
| Width and precision in `%` formatting | clamped to ±2^20 | no error |
| Width in string methods (`'x'.center(n)`, `ljust`, `zfill`, ...) | 2^28 (Python's `OverflowError`) | `TemplateRuntimeError` (17) |
| Thread stack | checked in the parser, the evaluator and deep-value walks | 12 |
| Template that includes, imports or extends itself | refused | 12 |

The template cache keeps at most `Settings::cacheSize` templates per character width (default
400, Jinja2's `cache_size`) and drops the least recently used one past it. It is keyed by the
name as given, so names a template builds (`'./' * n ~ 'a.j2'`) take separate entries but
stay within that count ([0264](tasks/0264-template-cache-bound.md)). A negative `cacheSize`
removes the bound; do not use one in tier 1.

Nesting is bounded by `Settings::Limits` fields with defaults set close to where Python Jinja2
stops: render nesting `maxRenderDepth` 256, expression nesting `maxExpressionDepth` 70,
operator chains `maxExpressionOperators` 491, block nesting `maxBlockNesting` 248, each
reported as 12. These are defaults, not hard ceilings: a host can raise them, and 0 turns a
counter off, leaving only the thread stack check (with `maxBlockNesting` 0, a name is looked for in every
scope open around it, so deeply nested loops load in quadratic time). Keep the
defaults, or lower values, for tier 1.

`Settings::Limits` adds bounds that are off by default (see `template_env.h` for each field's
exact unit): `maxRange`, `maxSequenceSize`, `maxOutputSize`, `maxTemplateSize`,
`maxTemplateLoads`, `maxRenderSteps`, `maxRenderTime`, `maxRenderMemory`. `UntrustedLimits()`
sets values anchored on Python's `SandboxedEnvironment`: `range()` of at most 100000 items,
sequences of at most 2^20 items, 16 MiB of output, 10^7 steps, 30 seconds, and 256 MiB of
values held at once (Python's sandbox has no time or memory bound to copy). Host callables, writes to
a slow sink and the pauses of a suspended render count towards the time, so a host whose renders
wait longer sets its own. The values may change between releases. `maxRenderMemory` counts what a render holds, not what it
allocates in total: each string, list and dict is counted when it is built or grows and given
back when it is freed, if it was counted ([0459](tasks/0459-render-memory-budget.md); a string, list or dict made
before the render, without a budget or by a cache gives nothing back, and what a render adds to
such a container stays counted, [0483](tasks/0483-render-memory-uncharged-release.md)), and the other objects the
render makes (loop state, macros, generators, undefined values, big integers) by its own size
([0478](tasks/0478-render-memory-uncounted-objects.md)), as well as the scopes' name maps, the modules an
`import` makes and the names a closure kept past its frame copies
([0508](tasks/0508-render-memory-scopes-modules.md)), and a macro's function storage
([0530](tasks/0530-render-memory-callable-and-context-storage.md)): a macro call's scope takes about a kilobyte while it runs,
so a budget under a few hundred KiB can stop deep recursion before `maxRenderDepth` does. It is an estimate of the engine's own
storage; what such an object allocates apart, the host's data and allocator overhead are not
counted, so give the host process room beyond it. A step is an approximate unit that can change between releases too; set
`maxRenderSteps` with a wide margin over what the host's real templates take.

## Errors

Error text is meant for the host's developers. `ErrorInfo` carries the `what()` of host
exceptions and quotes the template line where the error happened, including lines of
templates the loader read. A host that shows errors to tier 1 template authors shows them that
text; filter it first if it may hold something the author should not see.

## Known gaps

These apply to both tiers. The claims above stop here until these tasks land:

- The fuzz targets for untrusted
  templates ([0267](tasks/0267-untrusted-mode-fuzzing.md)) run under `UntrustedLimits()` with a
  shorter time limit; the structure-aware mutator and the continuous service they are meant to
  feed are [0095](tasks/0095-structure-aware-fuzzing.md) and
  [0096](tasks/0096-continuous-fuzzing-service.md).
  The library builds with hardening flags by default (`JINJA2CPP_HARDENING`) and its
  internal invariant checks fail the render, not the process
  ([0265](tasks/0265-hardening-by-default.md)); a consumer's own build flags are its own.
- Cancellation, stack bounds for fibers and coroutines, error redaction:
  [0268](tasks/0268-untrusted-mode-followups.md).

## Never promised

- Preempting a running host callable, accessor, reflector or loader.
- A total memory bound per render. Process limits (see [Containment](#containment)) are the
  way to enforce one. A replaced `operator new` that throws
  `jinja2::Exception(ErrorCode::ResourceLimitExceeded, message)` is a partial budget only: it
  sees allocations made through `operator new`, not the thread's list of values waiting to be
  destroyed (`std::realloc`, grown while deeply nested values are freed), not host code or
  dependencies that allocate otherwise, and the engine's allocation paths have not been audited
  for it. The allocator design of [0252](design/0252-memory-contract-plan.md) is a plan, not an
  implemented mechanism.
- Process isolation between renders or tenants.
- Timing and other side channels.
- XSS safety of a template's own output.
- Stack checks on stacks other than the OS thread's (fibers, coroutines).
- Builds with `-fno-exceptions`.

## Containment

For tier 1, and for any host where a runaway render must not take the service down, run
renders where the operating system bounds them: a worker process with a memory limit
(`RLIMIT_AS`, a cgroup, a Windows job object) and a wall-clock timeout the host enforces by
killing the worker. Use separate processes or containers for tenants that must not affect each
other. The library's limits make a well-behaved render fail early and cleanly; process limits
are the backstop for the gaps above and for host code.
