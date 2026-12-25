# Jinja2C++ API reference {#mainpage}

Jinja2C++ is a C++17 implementation of the Python [Jinja2](https://jinja.palletsprojects.com)
template engine. This reference is generated from the public headers in `include/jinja2cpp/`.

Where to start:

- `jinja2::Template` (and `jinja2::TemplateW` for wide strings) loads and renders one template.
- `jinja2::TemplateEnv` holds settings, global values and the filesystem handlers that
  `{% include %}`, `{% import %}` and `{% extends %}` load templates from.
- `jinja2::Value`, `jinja2::ValuesMap` and `jinja2::ValuesList` carry the data a template sees;
  `jinja2::Reflect` turns your own C++ types into values.
- `jinja2::UserCallable` and `jinja2::MakeCallable` expose C++ functions to templates.
- `jinja2::ErrorInfo` describes why loading or rendering failed.

`#include <jinja2cpp/jinja2cpp.h>` brings in the whole public API. The C API is in
`jinja2cpp/c/jinja2cpp_c.h`.

The usage guide and the migration notes from 1.x are on the
[website](https://jinja2cpp.github.io) and in `MIGRATION.md` of the repository.
