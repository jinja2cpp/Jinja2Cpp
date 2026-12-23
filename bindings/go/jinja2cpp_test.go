package jinja2cpp

import (
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"testing"
)

func newEnv(t *testing.T, preset Preset) *Env {
	t.Helper()
	env, err := NewEnv(preset)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(env.Close)
	return env
}

func must(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}

// render renders source with data and fails the test on an error.
func render(t *testing.T, env *Env, source string, data any) string {
	t.Helper()
	tmpl, err := env.FromString(source, "")
	must(t, err)
	defer tmpl.Close()
	out, err := tmpl.Render(data)
	must(t, err)
	return out
}

// failure renders source and returns its *Error.
func failure(t *testing.T, env *Env, source string, data any) *Error {
	t.Helper()
	tmpl, err := env.FromString(source, "page")
	if err == nil {
		defer tmpl.Close()
		_, err = tmpl.Render(data)
	}
	var result *Error
	if !errors.As(err, &result) {
		t.Fatalf("%q: got %v, want an *Error", source, err)
	}
	return result
}

func expect(t *testing.T, got, want any) {
	t.Helper()
	if got != want {
		t.Errorf("got %q, want %q", got, want)
	}
}

func Example() {
	env, err := NewEnv(Untrusted)
	if err != nil {
		panic(err)
	}
	defer env.Close()
	tmpl, err := env.FromString("Hello, {{ name }}!", "greeting")
	if err != nil {
		panic(err)
	}
	defer tmpl.Close()
	out, err := tmpl.Render(map[string]any{"name": "<World>"})
	fmt.Println(out, err)
	// Output: Hello, &lt;World&gt;! <nil>
}

func TestRender(t *testing.T) {
	env := newEnv(t, Default)
	type user struct {
		Name string `json:"name"`
		Age  int    `json:"age"`
	}
	data := map[string]any{"users": []user{{"Ann", 30}, {"Bob", 41}}, "big": json.Number("123456789012345678901234567890")}
	expect(t, render(t, env, "{% for u in users %}{{ u.name }}:{{ u.age }} {% endfor %}{{ big }}", data), "Ann:30 Bob:41 123456789012345678901234567890")
	expect(t, render(t, env, "", nil), "")
	expect(t, render(t, env, "x", map[string]any(nil)), "x")
	expect(t, render(t, env, "a\x00b", nil), "a\x00b")
}

func TestErrors(t *testing.T) {
	env := newEnv(t, Default)
	err := failure(t, env, "line\n{{ 1 + }}", nil)
	expect(t, err.File, "page")
	expect(t, err.Line, 2)
	if err.Code < 1000 || err.Message == "" {
		t.Errorf("not a syntax error: %+v", err)
	}
	expect(t, failure(t, env, "{{ a.b.c }}", nil).Code, CodeUndefined)
	expect(t, failure(t, env, "x", []int{1}).Code, CodeDataReadError)

	_, loadErr := env.Load("absent")
	var typed *Error
	if !errors.As(loadErr, &typed) || typed.Code != CodeFileNotFound {
		t.Errorf("got %v", loadErr)
	}
	// A NUL would make the library see another name
	if err := env.AddTemplate("a\x00b", ""); !errors.Is(err, ErrInvalid) {
		t.Errorf("got %v", err)
	}
	closed, newErr := NewEnv(Default)
	must(t, newErr)
	closed.Close()
	closed.Close()
	if _, err := closed.Load("x"); !errors.Is(err, ErrInvalid) {
		t.Errorf("got %v", err)
	}
}

func TestConfigure(t *testing.T) {
	env := newEnv(t, Untrusted)
	must(t, env.Configure(map[string]any{"trimBlocks": true, "limits": map[string]any{"maxRange": 10}}))
	expect(t, render(t, env, "{% if true %}\nx{% endif %}", nil), "x")
	expect(t, failure(t, env, "{{ range(11)|list }}", nil).Code, CodeResourceLimitExceeded)
	var typed *Error
	if err := env.Configure(map[string]any{"nosuch": 1}); !errors.As(err, &typed) || typed.Code != CodeDataReadError {
		t.Errorf("got %v", err)
	}
}

func TestLoaders(t *testing.T) {
	env := newEnv(t, Default)
	dir := t.TempDir()
	must(t, os.WriteFile(filepath.Join(dir, "base.j2"), []byte("<{% block b %}{% endblock %}>"), 0o600))
	must(t, os.WriteFile(filepath.Join(filepath.Dir(dir), "secret"), []byte("secret"), 0o600))
	must(t, env.AddDirectory("files/", dir))
	must(t, env.AddLoader("db/", func(name string) (string, error) {
		switch name {
		case "page":
			return "{% extends 'files/base.j2' %}{% block b %}{% include 'part' %}{% endblock %}", nil
		case "broken":
			return "", errors.New("the database is down")
		case "panic":
			panic("oops")
		}
		return "", ErrNotFound
	}))
	must(t, env.AddTemplate("part", "{{ x }}"))
	tmpl, err := env.Load("db/page")
	must(t, err)
	defer tmpl.Close()
	out, err := tmpl.Render(map[string]int{"x": 1})
	must(t, err)
	expect(t, out, "<1>")

	for name, want := range map[string]struct {
		code int
		text string
	}{
		"db/absent":       {CodeFileNotFound, ""},
		"files/../secret": {CodeFileNotFound, ""},
		"db/broken":       {CodeUserCallableException, "the database is down"},
		"db/panic":        {CodeUserCallableException, "panic: oops"},
	} {
		_, err := env.Load(name)
		var typed *Error
		if !errors.As(err, &typed) || typed.Code != want.code || !strings.Contains(typed.Message, want.text) {
			t.Errorf("%s: got %v", name, err)
		}
	}
}

func TestCallables(t *testing.T) {
	env := newEnv(t, Default)
	must(t, env.Configure(map[string]any{"autoescape": true}))
	must(t, env.AddFunction("show", func(args []any, kwargs map[string]any) (any, error) {
		return fmt.Sprint(args, kwargs), nil
	}))
	must(t, env.AddFunction("link", func(args []any, _ map[string]any) (any, error) {
		return Markup("<a>" + args[0].(string) + "</a>"), nil
	}))
	must(t, env.AddFilter("pair", func(args []any, _ map[string]any) (any, error) { return []any{args[0], args[0]}, nil }))
	must(t, env.AddTest("long", func(args []any, _ map[string]any) (any, error) { return len(args[0].(string)) > 3, nil }))
	must(t, env.AddFunction("fail", func([]any, map[string]any) (any, error) { return nil, errors.New("no\x00 luck") }))
	must(t, env.AddGlobal("site", map[string]string{"name": "home"}))

	expect(t, render(t, env, "{{ show(1, nothing, k=12345678901234567890) }}", nil), "[1 &lt;nil&gt;] map[k:12345678901234567890]")
	expect(t, render(t, env, "{{ link('x') }}{{ (3|pair)[1] }}{{ 'four' is long }}{{ site.name }}", nil), "<a>x</a>3Truehome")
	err := failure(t, env, "{{ fail() }}", nil)
	expect(t, err.Code, CodeUserCallableException)
	if !strings.Contains(err.Message, "no\uFFFD luck") {
		t.Errorf("got %q", err.Message)
	}
	// A type assertion of the function that fails is a panic
	expect(t, failure(t, env, "{{ link(1) }}", nil).Code, CodeUserCallableException)
}

type brokenError struct{ text string }

func (e *brokenError) Error() string { return e.text }

type panickingIs struct{ error }

func (panickingIs) Is(error) bool { panic("Is") }

// The methods of an error a callback returns are the program's code as well: their panics must stay on this side.
func TestPanickingErrors(t *testing.T) {
	env := newEnv(t, Default)
	must(t, env.AddFunction("typed_nil", func([]any, map[string]any) (any, error) {
		var err *brokenError
		return 1, err
	}))
	must(t, env.AddLoader("", func(name string) (string, error) {
		if name == "is" {
			return "", panickingIs{errors.New("x")}
		}
		var err *brokenError
		return "", err
	}))
	for i := 0; i < 3; i++ {
		expect(t, failure(t, env, "{{ typed_nil() }}", nil).Code, CodeUserCallableException)
		expect(t, failure(t, env, "{% include 'x' %}", nil).Code, CodeUserCallableException)
		expect(t, failure(t, env, "{% include 'is' %}", nil).Code, CodeUserCallableException)
		expect(t, render(t, env, "{{ 1 }}", nil), "1")
	}
}

type shortWriter struct{}

func (shortWriter) Write(p []byte) (int, error) { return len(p) - 1, nil }

type limitedWriter struct {
	strings.Builder
	left int
}

var errFull = errors.New("full")

func (w *limitedWriter) Write(p []byte) (int, error) {
	if w.left == 0 {
		return 0, errFull
	}
	w.left--
	return w.Builder.Write(p)
}

func TestRenderTo(t *testing.T) {
	env := newEnv(t, Default)
	tmpl, err := env.FromString("{% for i in range(20000) %}{{ i }},{% endfor %}", "")
	must(t, err)
	defer tmpl.Close()
	want, err := tmpl.Render(nil)
	must(t, err)
	var all strings.Builder
	must(t, tmpl.RenderTo(&all, nil))
	expect(t, all.String(), want)
	if err := tmpl.RenderTo(shortWriter{}, nil); !errors.Is(err, io.ErrShortWrite) {
		t.Errorf("got %v", err)
	}
	short := &limitedWriter{left: 1}
	if err := tmpl.RenderTo(short, nil); !errors.Is(err, errFull) {
		t.Errorf("got %v", err)
	}
	if !strings.HasPrefix(want, short.String()) || short.Len() == 0 {
		t.Errorf("wrote %d bytes that do not start the output", short.Len())
	}
}

// One environment and one template on many goroutines, with callbacks into Go that render again.
func TestGoroutines(t *testing.T) {
	env := newEnv(t, Default)
	must(t, env.AddTemplate("inner", "[{{ n }}]"))
	must(t, env.AddFunction("inner", func(args []any, _ map[string]any) (any, error) {
		tmpl, err := env.Load("inner")
		if err != nil {
			return nil, err
		}
		defer tmpl.Close()
		return tmpl.Render(map[string]any{"n": args[0]})
	}))
	tmpl, err := env.FromString("{{ inner(i) }}{% include 'inner' %}", "")
	must(t, err)
	defer tmpl.Close()
	var group sync.WaitGroup
	for i := 0; i < 16; i++ {
		group.Add(1)
		go func() {
			defer group.Done()
			for k := 0; k < 50; k++ {
				out, err := tmpl.Render(map[string]int{"i": i, "n": k})
				if want := fmt.Sprintf("[%d][%d]", i, k); err != nil || out != want {
					t.Errorf("got %q, %v, want %q", out, err, want)
					return
				}
			}
		}()
	}
	group.Wait()
}

// The template keeps the functions after its environment is closed.
func TestLifetime(t *testing.T) {
	env, err := NewEnv(Default)
	must(t, err)
	must(t, env.AddFunction("f", func([]any, map[string]any) (any, error) { return 5, nil }))
	tmpl, err := env.FromString("{{ f() }}", "")
	must(t, err)
	env.Close()
	out, err := tmpl.Render(nil)
	must(t, err)
	expect(t, out, "5")
	tmpl.Close()
}
