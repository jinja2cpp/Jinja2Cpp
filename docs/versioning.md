# Compatibility and versioning

- **Names.** The 1.x names that 2.0 could keep still compile, marked `[[deprecated]]`;
  they are removed in 3.0.
- **ABI across majors.** Everything is declared in `jinja2::v2`, an inline namespace: you
  keep writing `jinja2::Value`, but the major version is part of every mangled name, so a
  program compiled against 1.x headers fails to link with a 2.x library (static or shared)
  instead of misbehaving at run time. Never spell `v2` yourself. To declare Jinja2Cpp types
  without their definitions, include `<jinja2cpp/fwd.h>`: a hand-written
  `namespace jinja2 { class Value; }` declares a different, undefined class and makes later
  uses ambiguous. `<jinja2cpp/jinja2cpp.h>` includes the whole API except the JSON bindings.
  If your code says `using namespace jinja2;` and has its own namespace-scope `v2`, qualify
  one of them. Specialise the extension points inside `namespace jinja2 { ... }` or with their
  qualified name (`template<> struct jinja2::Reflector<MyType>`). A 1.x-style
  `detail::Reflector` specialisation must use the qualified form
  (`template<> struct jinja2::detail::Reflector<MyType>`): MSVC does not look through the
  inline namespace when `namespace detail` is reopened inside `namespace jinja2`, and declares
  a second `jinja2::detail` instead.
- **ABI within 2.x.** The shared library's SONAME carries the ABI version
  (`libjinja2cpp.so.2`, `libjinja2cpp.2.dylib`). It is bumped by any release that changes the
  layout of a type you allocate (a `Settings` field, a `Value` alternative) or the signature
  of an exported function, so a shared consumer is never loaded against an incompatible
  library. A static consumer has no such guard and rebuilds after a minor upgrade; patch
  releases keep the ABI.
