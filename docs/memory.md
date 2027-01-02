# Memory and threads

What the library allocates, what it keeps, and what a host that caps or watches memory has to know.

- **Concurrent use.** A loaded template can be rendered from several threads at once. `Load` and `LoadFromFile` must not
  run at the same time as another call on the same object. Configure a `TemplateEnv` (settings, loaders) before loading
  templates from it; its templates can then be loaded and rendered from many threads.
- **Allocation.** Jinja2Cpp allocates with the global `operator new` and takes no allocator or memory resource in
  2.0. Replacing `operator new` routes or caps those allocations. One exception: destroying a deeply nested value keeps
  its pending work in a small buffer grown with `std::realloc`, which a replaced `operator new` does not see (it exists
  so that a destructor never throws).
- **What is kept where.** `Template::Load` copies the source, builds the parse tree and frees the parser's transient
  memory before it returns; a template keeps its source and tree (1.4 to 30 times its source, see
  [bench/README.md](../bench/README.md)), and a failed `Load` keeps the template loaded before. `TemplateEnv` keeps up to
  `Settings::cacheSize` parsed templates, its globals, filters and tests, and drops them when destroyed. A render
  allocates for the values the template creates and frees them before it returns; the params you pass are read in place,
  not copied. The builtin globals and filter tables are built on first use and live until exit.
- **Output.** `RenderAsString` allocates its result. `RenderTo(std::string&)` appends and allocates only when the string
  lacks capacity; on an error it is cut back to its size at the call. `RenderTo(sink)` never holds the output, and chunks
  already written stay written. `ContainerSink` appends to any container with `append` or `insert` (`std::string`,
  `std::vector`, `fmt::memory_buffer`) without exposing its library in a signature. The sink must outlive the `RenderTo`
  call. `Render(std::ostream&)` holds the whole output and writes it only on success.

```c++
std::string out;
auto appended = tpl.RenderTo(out, params);   // appends to out

std::vector<char> bytes;
jinja2::ContainerSink sink(bytes);           // any container with append() or insert()
auto streamed = tpl.RenderTo(sink, params);  // sink must outlive this call

jinja2::ReleaseThreadCaches();               // e.g. before an idle pool thread parks
```

- **Per thread.** A thread that renders keeps reusable frames, parameter tables, an escape buffer and the globals of the
  last environment it rendered with, which keeps them alive after that `TemplateEnv` is destroyed.
  `jinja2::ReleaseThreadCaches()` frees them on the calling thread, for example before an idle pool thread parks or a
  plugin is unloaded. It returns `false`, freeing nothing, while a render runs on that thread.
- **Out of memory and budgets.** A failed allocation throws `std::bad_alloc` out of the call that hit it, and means only
  that the system is out of memory. If your own code enforces a budget (in a callable, a sink or your allocator), signal
  it by throwing `jinja2::Exception` with `ErrorCode::ResourceLimitExceeded`: the call returns it as a `Result` error,
  like the library's own limits. The template, the environment and your output string stay usable; a template that asks
  for an absurd size (`'x' * 10**12`) fails earlier, as a `Result` error.
- **Untrusted templates.** Set `Settings::Limits` (`UntrustedLimits()`) to bound what a template can ask for; see
  [security.md](security.md).
- **Known limits.** When memory stays exhausted, the reference cycles of a failed render leak, and a failed
  `list.sort()` on a module's list handed to the host may leave the list empty.

The full contract is section 3.9 of [api-2.0.md](api-2.0.md).
