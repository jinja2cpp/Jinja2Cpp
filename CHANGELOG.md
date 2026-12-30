# Changelog

## Unreleased

2.0 is the first release since 1.3.2. Moving a 1.x project: [MIGRATION.md](MIGRATION.md).

### Highlights
- **Python Jinja2 parity.** Templates render what Python Jinja2 3.1 renders and fail where it
  fails, with its messages. A corpus of over 4,000 templates is rendered by both engines on
  every pull request; [docs/parity.md](docs/parity.md) lists each remaining difference. New in
  the language since 1.3.2: Python's methods on strings, lists and dicts, `break`/`continue`,
  `namespace`, the `i18n` extension (`trans`, `gettext`), autoescape and `Markup`, `required`
  and `scoped` blocks, `*args`/`**kwargs` in calls, slices, chained comparisons, and the missing
  filters, tests and globals.
- **Templates from untrusted users.** `Settings::limits` bounds render steps, time,
  output, memory and value sizes (`UntrustedSettings()` is a starting point); `ConfinedFileSystem` never opens a file outside
  its root; `Settings::sandboxPolicy` refuses attributes and operations the host chooses.
  [docs/security.md](docs/security.md) states what is promised for each kind of template and data.
- **LLM chat templates.** `ConfigureForChatTemplates` (`jinja2cpp/chat_template.h`) renders
  Hugging Face chat templates as `transformers` does, with prompt filters (`neutralize`,
  `fence`, `count_tokens`, `truncate_tokens`, `pack`) against special-token injection and
  generation spans for assistant masks.
- **One error contract.** Every load and render returns a `jinja2::Result`; exceptions from host
  code, limits and template errors all arrive as an `ErrorInfo` with a stable code, the
  `file:line:col` of the failing tag and the original exception. Only `std::bad_alloc` escapes.
- **Embedding API.** Output to any container or sink (`RenderTo`, `ContainerSink`), modules from
  C++ (`Template::MakeModule`), `FindUndeclaredVariables` and `FindReferencedTemplates`, custom
  filters and tests, `TemplateEnv::FromString`, ownership-aware `Reflect`, objects with behaviour
  (`IHostObject`), and a stable C API for other languages (opt-in, `-DJINJA2CPP_BUILD_C_API=ON`),
  with a sample Go binding.
- **Integers of any size, opt-in.** Templates print, compare and convert integers of any size;
  arithmetic whose result leaves `int64_t` needs a big-integer backend, otherwise it fails with
  `IntegerOutOfRange`. The library's backend uses Boost.Multiprecision (`-DJINJA2CPP_WITH_BIGINT=boost`,
  header-only, compiled in), and `jinja2cpp/big_int/boost_cpp_int.h` or your own backend plugs into
  any build (`TemplateEnv::SetBigIntBackend`).
- **Speed.** Faster than Python Jinja2 on the benchmark cases of [bench/](bench/README.md); every
  pull request is checked against an instruction-count gate.
- **Leaner build.** C++17 floor (C++20, C++23 tested), no Boost in the core library (only the
  big-integer backend and the Boost.JSON binding use it, both opt-in), JSON
  bindings (nlohmann, Boost.JSON) as optional package components, an SBOM installed with the
  package, and hardening flags on by default.
- **Python module.** `jinja2cpp` renders Jinja2's API subset with this engine and falls back to
  Jinja2 for the rest ([docs/python.md](docs/python.md)). It needs CPython 3.12 or later and is
  built from source: wheels are not published yet.

### Breaking changes
[MIGRATION.md](MIGRATION.md) has each change with the fix; `scripts/jinja2cpp_migrate.py` renames
the deprecated names. In short, besides the entries below:
- **Template syntax Jinja2 rejects fails to load**: `{'a' = 1}`, `{% macro m %}` without
  parentheses, positional arguments after keyword ones, `{{ x +}}`.
- **Unknown filters and tests fail at load** (`ErrorCode::UnknownFilter`, `UnknownTest`); a
  `UserCallable` passed as a parameter no longer acts as a filter: register it with `AddFilter`
  (or set `Settings::userCallablesAsFilters`).
- **Lazy filter results are not lists**: `map`, `select`, `reject`, `batch` and the like return
  generators, as in Python, so `|last`, `|length` or a subscript of one is an error; add `|list`.
- **`format` is printf-style only**, as in Python.
- **`Load` and `Render` results are `[[nodiscard]]`**, and failures arrive only as a
  `jinja2::Result`; out of memory is `std::bad_alloc`.
- **ABI**: everything is in the inline namespace `jinja2::v2`, the SOVERSION is 2, and the install
  layout changed (`lib/cmake/jinja2cpp`, `lib`, `lib/pkgconfig`); 1.x headers and 2.x libraries
  fail to link together. Forward-declare with `<jinja2cpp/fwd.h>`.
- **Renamed API**: `Value::isString()` and the like become `IsString()`, `asString()` becomes
  `AsString()`, `EmptyValue` becomes `NoneValue`; the 1.x names compile, deprecated, until 3.0.
  `error_handler.h`, `polymorphic_value.h`, the RapidJSON binding and the `toxml` filter are gone,
  and the public headers no longer include `<iostream>` or the -lite libraries.

- Values print the way Python Jinja2 prints them (`str()`): booleans as `True`/`False`,
  floats in shortest round-trip form with `.0` on whole numbers (`2.0`, `0.30000000000000004`,
  `1e+16`), lists, tuples and dicts as `[1, 'a']`, `(1, 2)`, `{'a': 1}` instead of nothing,
  and `join` converts non-string items instead of dropping them. Templates that relied on
  `true`/`false` or on 8-digit floats need updating.
- `jinja2::Value` stores a C++ `float` as a `float` (its last alternative): `IsFloat()` and
  `AsFloat()` read it, and `IsDouble()` is false for it, so code that read `Value(1.5f)` as a
  `double` must test for both. A template sees the Python float its shortest digits name, so
  `12.123f` prints `12.123` (not `12.123000144958496`) and compares equal to `12.123`; values
  coming back from a template are `double`. `Reflect` keeps `float` members `float`.
- A single newline at the end of a template is removed, as Jinja2 does by default; set
  `Settings::keepTrailingNewline` to keep it. `\r\n` and `\r` in templates become `\n`, or
  `Settings::newlineSequence` when set. `trim_blocks` now removes only a newline directly
  after a tag (not spaces before it) and no longer applies after `{% raw %}`, and `-%}`
  strips all following whitespace, several newlines included.
- Tag delimiters and line statement/comment prefixes are configurable (`Settings::variableStartString`,
  `blockStartString`, `commentStartString`, their `...EndString` pairs, `lineStatementPrefix`,
  `lineCommentPrefix`); set `lineStatementPrefix = "#"` for the old `useLineStatements`.
  As in Jinja2, an end delimiter inside a string literal or open brackets does not end a tag
  (`{{ {'a': {'b': 1}} }}` parses), and a stray `}}`, `%}` or `#}` in text is text, not an error.
- `None` and undefined are told apart. A `jinja2::Value()` (empty) in the context, in
  globals or returned by a user callable is Python's `None`: it prints as `None` and
  `is defined` is true. A missing name, attribute or item is undefined and still prints
  as nothing. `undefined == none` is now false, and the `none` test is available.
- Undefined values follow Jinja2's `Undefined`: printing, testing and iterating one is
  fine (`nope|length` is `0`), but an attribute, item or call of a missing name, or of a
  missing attribute (`{{ user.adress.city }}`), is an error (`ErrorCode::UndefinedError`)
  instead of rendering empty. `Settings::undefinedPolicy` selects `Strict` (any use but
  `is defined` and `default` fails), `Chainable` (attributes of undefined stay undefined)
  or `Debug` (prints `{{ name }}`), as Jinja2's `undefined` option does.
- `Settings` fields follow the `camelBack` naming: `m_defaultMetadataType` is
  `defaultMetadataType` and `extensions.Do` is `extensions.doStatement`. `useLineStatements`
  (use `lineStatementPrefix = "#"`) and the unused `jinja2CompatMode`/`Jinja2CompatMode` are
  removed. `TemplateEnv` keeps its state behind a pointer: its layout no longer changes when
  it gains a member, templates keep that state alive (they may outlive the environment), and
  the internal `IsEqual`, `TimePoint` and `TimeStamp` are gone. `ApplyGlobals` passes the
  globals as `const ValuesMap&`. New: `TemplateEnv::FromString` (Jinja2 `env.from_string`),
  `AddTest`/`RemoveTest`/`FindTest` for custom tests.
- Macro bodies, `{% call %}` bodies, a recursive loop's `loop(...)` and `super()` resolve
  names where they are defined, as in Jinja2, not where they are called: a macro no longer
  sees its caller's loop variables or `set` names, and a call body sees the names around the
  `{% call %}`, not the macro's. A macro that read its caller's loop variable should take it
  as an argument: `{% macro row(item) %}{{ item }}{% endmacro %}{% for item in items %}{{ row(item) }}{% endfor %}`.
  A macro or call body kept and called after the loop, macro call or include that defined it
  has ended reads that frame's names as undefined.
- `jinja2::ValuesMap` keeps insertion order, like a Python dict: it is based on
  `jinja2::OrderedMap` (`jinja2cpp/utils/ordered_map.h`) instead of `std::unordered_map`.
  Iteration over a context dict, its repr (`{{ d }}`), `items()`, `first`, `join` and
  `xmlattr` follow the order the C++ code inserted the keys, the same on every standard
  library, and `**kwargs` handed to a user callable follow the call order. Dict reprs no
  longer sort their keys; reflected structs still list theirs sorted. The map keeps the
  `std::unordered_map` interface except the bucket API, node handles, `hash_function`,
  `key_eq` and `get_allocator`, and no longer converts to `std::unordered_map<std::string, Value>&`.
  The library's SOVERSION is now 2.
- `jinja2::Reflect` accepts `nlohmann::ordered_json` (nlohmann 3.9 and later), whose objects
  keep document order; `nlohmann::json` objects iterate sorted, as before. A view of an
  object of 64 members or more indexes its keys after a few lookups, in memory `maxRenderMemory`
  does not count (docs/tasks/0732); a library of your own whose lookups
  scan the members gets the same by adding `MemberAt` to its `JsonTraits`.
- Ordering by an undefined item (`[u, 1]|sort`, `[u] < [1]`) fails with `ErrorCode::UndefinedError`,
  as in Python, no longer with `TemplateRuntimeError` (docs/tasks/0720).

- Boost is no longer a dependency of the library (docs/tasks/0230). The installed package
  names no Boost in any dependencies mode: the internal mode no longer installs Boost's
  headers and libraries next to Jinja2C++, the installed CMake config no longer calls
  `find_dependency(Boost)`, and the exported target no longer defines
  `BOOST_SYSTEM_NO_DEPRECATED` and `BOOST_ERROR_CODE_HEADER_ONLY`. A consumer that used the
  Boost installed with Jinja2C++, or relied on those defines, must provide them itself. The
  `external-boost` dependencies mode is deprecated (it now builds as `internal`), and Conan
  builds use a header-only Boost.

### Changes and improvements
- Boost.Regex is no longer a dependency, so external and Conan Boost builds need no compiled
  regex library. The `JINJA2CPP_USE_REGEX` CMake option is deprecated and ignored.
- With `Settings::autoReload` a cached template is loaded again when its file's date differs at all, as in
  Jinja2: also when the file was rewritten within one second, put back to an older version or deleted (then
  the load fails with `ErrorCode::FileNotFound`; it used to serve the cached text). `RealFileSystem` and
  `ConfinedFileSystem` report dates with the resolution of `std::chrono::system_clock`, not in whole seconds.
- A string view an `IMapItemAccessor` or a list accessor returns may point into the accessor's own text: a template
  that keeps the item keeps the accessor, or a copy of a short text (docs/tasks/0670). A view inside a `ValuesList`
  or `ValuesMap` such an accessor builds is copied, and `maxSequenceSize` bounds the copy.

## Version 1.3.2

### What's Changed
- Fix empty dict literal parsing in https://github.com/jinja2cpp/Jinja2Cpp/pull/243
- Fixing missing life rage protection for the reverse filter (and others). by @jferreyra-sc in https://github.com/jinja2cpp/Jinja2Cpp/pull/246
- Ability to disable JinjaCpp installation rules by @ilya-lavrenov in https://github.com/jinja2cpp/Jinja2Cpp/pull/250
- Cmake finds only downloaded rapidjson by @ilya-lavrenov in https://github.com/jinja2cpp/Jinja2Cpp/pull/254
- Update boost dependencies by @Cheaterdev in https://github.com/jinja2cpp/Jinja2Cpp/pull/253

### New Contributors
- @jferreyra-sc made their first contribution in https://github.com/jinja2cpp/Jinja2Cpp/pull/246
- @ilya-lavrenov made their first contribution in https://github.com/jinja2cpp/Jinja2Cpp/pull/250
- @Cheaterdev made their first contribution in https://github.com/jinja2cpp/Jinja2Cpp/pull/253

## Version 1.3.1

### Changes and improvements
- bump deps versions
- add new json binding - boost::json
- speedup regex parsing by switching to boost::regex(std::regex extremely slow)
    - templates are now loading faster

### Fixed bugs
- small fixes across code base

### Breaking changes
- internal deps now used through cmake fetch_content
- default json serializer/deserializer is switched to boost::json

## Version 1.2.1

### Changes and improvements
- bump deps versions
- support modern compilers(up to Clang 12) and standards(C++20)
- tiny code style cleanup

### Fixed bugs
- small fixes across code base

### Breaking changes
- internal deps point to make based boost build

## Version 1.1.0
### Changes and improvements
- `batch` filter added
- `slice` filter added
- `format` filter added
- `tojson` filter added
- `striptags` filter added
- `center` filter added
- `xmlattr` filter added
- `raw`/`endraw` tags added
- repeat string operator added (e. g. `'a' * 5` will produce `'aaaaa'`)
- support for templates metadata (`meta`/`endmeta` tags) added
- `-fPIC` flag added to Linux build configuration

### Fixed bugs
- Fix behavior of lstripblock/trimblocks global settings. Now it fully corresponds to the origina jinja2
- Fix bug with rendering parent `block` content if child doesn't override this block
- Fix compilation issues with user-defined callables with number of arguments more than 2
- Fix access to global Jinja2 functions from included/extended templates
- Fix point of evaluation of macro params
- Fix looping over the strings
- Cleanup warnings

### Breaking changes
- From now with C++17 standard enabled Jinja2C++ uses standard versions of types `variant`, `string_view` and `optional`

## Version 1.0.0
### Changes and improvements
- `default` attribute added to the `map` filter (#48)
- escape sequences support added to the string literals (#49)
- arbitrary ranges, generated sequences, input iterators, etc. now can be used with `GenericList` type (#66)
- nonstd::string_view is now one of the possible types for the `Value`
- `filter` tag support added to the template parser (#44)
- `escape` filter support added to the template parser (#140)
- `capitalize` filter support added to the template parser (#137)
- the multiline version of `set` tag added to the parser (#45)
- added built-in reflection for nlohmann JSON and RapidJSON libraries (#78)
- `loop.depth` and `loop.depth0` variables support added
- {fmt} is now used as a formatting library instead of iostreams
- robin hood hash map is now used for internal value storage
- rendering performance improvements
- template cache implemented in `TemplateEnv`
- user-defined callables now can accept global context via `*context` special param
- MinGW, clang >= 7.0, XCode >= 9, gcc >= 7.0 are now officially supported as a target compilers (#79)

### Fixed bugs
- Fixed pipe (`|`) operator precedence (#47)
- Fixed bug in internal char <-> wchar_t converter on Windows
- Fixed crash in parsing `endblock` tag
- Fixed scope control for `include` and `for` tags
- Fixed bug with macros call within expression context

### Breaking changes
- MSVC runtime type is now defined by `JINJA2CPP_MSVC_RUNTIME_TYPE` CMake variable

## Version 0.9.2
### Major changes
- User-defined callables implemented. Now you can define your own callable objects, pass them as input parameters and use them inside templates as regular (global) functions, filters or testers. See details here: https://jinja2cpp.github.io/docs/usage/ud_callables.html
- Now you can define global (template environment-wide) parameters that are accessible for all templates bound to this environment.
- `include`, `import` and `from` statements implemented. Now it's possible to include other templates and use macros from other templates.
- `with` statement implemented
- `do` statement implemented
- Sample build projects for various Jinja2C++ usage variants created: https://github.com/jinja2cpp/examples-build](https://github.com/jinja2cpp/examples-build)
- Documentation site created for Jinja2C++: https://jinja2cpp.github.io

### Minor changes
- Render-time error handling added
- Dependency management mode added to the build script
- Fix bugs with error reporting during the parse time
- Upgraded versions of external dependencies

### Breaking changes
- `RenderAsString` method now returns `nonstd::expected` instead of regular `std::string`
- Templates with `import`, `extends` and `include` generate errors if parsed without `TemplateEnv` set
- Release bundles (archives) are configured with `external` dependency management mode by default

## Version 0.9.1
-  `applymacro` filter added which allows applying arbitrary macro as a filter
-  dependencies to boost removed from the public interface
-  CMake scripts improved
-  Various bugs fixed
-  Improve reflection
-  Warnings cleanup

## Version 0.9
-  Support of 'extents'/'block' statements
-  Support of 'macro'/'call' statements
-  Rich error reporting
-  Support for recursive loops
-  Support for space control before and after control blocks
-  Improve reflection

## Version 0.6
-  A lot of filters have been implemented. Full set of supported filters listed here: [https://github.com/flexferrum/Jinja2Cpp/issues/7](https://github.com/flexferrum/Jinja2Cpp/issues/7)
-  A lot of testers have been implemented. Full set of supported testers listed here: [https://github.com/flexferrum/Jinja2Cpp/issues/8](https://github.com/flexferrum/Jinja2Cpp/issues/8)
-  'Concatenate as string' operator ('~') has been implemented
-  For-loop with 'if' condition has been implemented
-  Fixed some bugs in parser
