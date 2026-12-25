# Jinja2C++ from Go

A small cgo package over the [C API](../../include/jinja2cpp/c/jinja2cpp_c.h) of Jinja2C++. It is a sample: it proves
that a binding can be written against the installed package alone, and CI tests it that way on Linux and macOS
(docs/tasks/0618). It is not published as a module with a version of its own.

```go
env, err := jinja2cpp.NewEnv(jinja2cpp.Untrusted) // or jinja2cpp.Default, for templates you wrote
if err != nil { ... }
defer env.Close()
tmpl, err := env.FromString("Hello, {{ name }}!", "greeting")
if err != nil { ... }
defer tmpl.Close()
out, err := tmpl.Render(map[string]any{"name": "World"})
```

Data goes in as whatever `encoding/json` marshals to an object. Loaders, functions, filters and tests are Go functions
(`AddLoader`, `AddFunction`, `AddFilter`, `AddTest`); a failure is an `*Error` with a code, a file, a line and a column.

## Building

It needs Go 1.22, a C compiler and `pkg-config`. Install the library with the C API, then point `pkg-config` at it:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJINJA2CPP_BUILD_C_API=ON -DJINJA2CPP_BUILD_TESTS=OFF
cmake --build build
cmake --install build --prefix "$HOME/jinja2cpp"

cd bindings/go
export PKG_CONFIG_PATH="$HOME/jinja2cpp/lib/pkgconfig"
export CGO_LDFLAGS="-Wl,-rpath,$HOME/jinja2cpp/lib"
go test ./...
```

The library directory may be `lib64` or `lib/<architecture>`. Without the run path, set `LD_LIBRARY_PATH` when the program
runs, or install to a directory the loader searches. Windows is untested: cgo there builds with MinGW, and CI builds the library with MSVC.

## What a binding has to get right

Notes for a binding in another language; the code marks each place.

- Names are NUL-terminated and may come from a user: refuse one that holds a NUL, or the library sees a shorter name.
- `ud` is a handle and not a pointer to memory of a garbage collector. `destroy` runs once, also when the call that adds the callback fails.
- An exception or a panic must not cross the library's frames: turn it into an error result. The methods of an error
  object are the program's code too. What cannot be caught, such as Go's `runtime.Goexit`, the documentation must forbid.
- A callback may run on several threads at once, and may use the environment again.
- Decode the numbers of a call's arguments exactly: an integer may have any number of digits.
- Closing a handle while another thread uses it is a use after free. Nothing in the library checks it.
