// Package jinja2cpp renders Jinja2 templates with Jinja2C++, through its stable C API
// (include/jinja2cpp/c/jinja2cpp_c.h).
//
// It is a sample of a binding, built and tested in the library's CI against the installed package
// (docs/tasks/0618). pkg-config finds the library as jinja2cpp-c.
//
// Configure an Env first (Configure, AddDirectory, AddLoader), from one goroutine. After that any number of
// goroutines may load templates from it and render. Close an Env and a Template when no other call uses it.
//
// A panic of a function the library calls becomes an error. runtime.Goexit cannot be stopped, so such a function must not
// call it, nor testing.T's FailNow and Fatal, which do: the goroutine would leave the library in the middle of a render.
package jinja2cpp

/*
#cgo pkg-config: jinja2cpp-c
#include <stdint.h>
#include <stdlib.h>
#include <jinja2cpp/c/jinja2cpp_c.h>

// callbacks.go exports these. A cgo.Handle is a number that travels as the `ud` pointer: the casts stay on this side, as Go
// must not see a pointer that is none. So does the const of the callbacks' texts, which Go cannot spell
int jinja2cppGoLoad(uintptr_t handle, char* name, size_t len, j2_source* out);
int jinja2cppGoCall(uintptr_t handle, char* args, size_t len, j2_result* out);
int jinja2cppGoWrite(uintptr_t handle, char* chunk, size_t len);
void jinja2cppGoDestroy(uintptr_t handle);

static int load(void* ud, const char* name, size_t len, j2_source* out) {
    return jinja2cppGoLoad((uintptr_t)ud, (char*)name, len, out);
}
static int call(void* ud, const char* args, size_t len, j2_result* out) {
    return jinja2cppGoCall((uintptr_t)ud, (char*)args, len, out);
}
static int write_piece(void* ud, const char* chunk, size_t len) {
    return jinja2cppGoWrite((uintptr_t)ud, (char*)chunk, len);
}
static void destroy(void* ud) {
    jinja2cppGoDestroy((uintptr_t)ud);
}

static j2_status add_loader(j2_env* env, const char* prefix, uintptr_t handle) {
    return j2_env_add_loader(env, prefix, load, (void*)handle, destroy);
}
static j2_status add_function(j2_env* env, const char* name, uintptr_t handle) {
    return j2_env_add_function(env, name, call, (void*)handle, destroy);
}
static j2_status add_filter(j2_env* env, const char* name, uintptr_t handle) {
    return j2_env_add_filter(env, name, call, (void*)handle, destroy);
}
static j2_status add_test(j2_env* env, const char* name, uintptr_t handle) {
    return j2_env_add_test(env, name, call, (void*)handle, destroy);
}
static j2_status render_to(const j2_template* tmpl, const char* json, size_t len, uintptr_t handle, j2_error** err) {
    return j2_render_json_to(tmpl, json, len, write_piece, (void*)handle, err);
}
*/
import "C"

import (
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"runtime/cgo"
	"strings"
	"unsafe"
)

// Preset is the settings an Env starts with.
type Preset int

const (
	// Default is Jinja2's defaults, for templates the program trusts.
	Default Preset = C.J2_PRESET_DEFAULT
	// Untrusted is for templates the program's users write: autoescape on, and limits, 30 seconds of render
	// time among them: limits.maxRenderTime with Configure changes it.
	Untrusted Preset = C.J2_PRESET_UNTRUSTED
)

// The codes of an Error a program most often asks for; jinja2cpp_c.h lists all, J2_CODE_*.
const (
	CodeFileNotFound          = int(C.J2_CODE_FILE_NOT_FOUND)
	CodeUndefined             = int(C.J2_CODE_UNDEFINED_ERROR)
	CodeUserCallableException = int(C.J2_CODE_USER_CALLABLE_EXCEPTION)
	CodeResourceLimitExceeded = int(C.J2_CODE_RESOURCE_LIMIT_EXCEEDED)
	CodeDataReadError         = int(C.J2_CODE_DATA_READ_ERROR)
	CodeUnexpectedToken       = int(C.J2_CODE_UNEXPECTED_TOKEN)
)

var (
	// ErrNotFound is what a LoadFunc returns for a name it does not have: the next loader is asked.
	ErrNotFound = errors.New("jinja2cpp: template not found")
	// ErrNoMemory is returned when the library ran out of memory.
	ErrNoMemory = errors.New("jinja2cpp: out of memory")
	// ErrInvalid is returned for a wrong call: a closed Env or Template, or a name with a NUL character.
	ErrInvalid = errors.New("jinja2cpp: invalid argument")
)

// Error is a failure of a template, of its data or of settings. Its texts may quote the template and the data: escape them
// before showing them in HTML.
type Error struct {
	Code    int
	Message string
	// The place in the template, or "", 0, 0 when the error is in none
	File         string
	Line, Column int
	Details      []string
}

func (e *Error) Error() string { return e.Message }

// Markup is a string that is safe HTML: a Func returns it for text that autoescape must not escape.
type Markup string

// LoadFunc returns the source of a template, or ErrNotFound. The name may be untrusted text such as "../../etc/passwd".
// It may run on several goroutines at once.
type LoadFunc func(name string) (string, error)

// Func answers a call from a template; a filter or a test gets the value it is applied to as args[0]. The values are
// those of encoding/json, with a json.Number for a number. The result is a Markup, a string or anything json.Marshal
// takes. It may run on several goroutines at once.
type Func func(args []any, kwargs map[string]any) (any, error)

// Env holds settings, loaders, functions and globals.
type Env struct{ ptr *C.j2_env }

// Template is a loaded template. It stays valid when its Env is closed.
type Template struct{ ptr *C.j2_template }

// Version is the version of the Jinja2C++ library.
func Version() string { return C.GoString(C.j2_version_string()) }

// NewEnv makes an environment. There is no default preset: whether the templates are trusted is the program's decision.
func NewEnv(preset Preset) (*Env, error) {
	if C.j2_abi_version() < C.J2_ABI_VERSION {
		return nil, fmt.Errorf("jinja2cpp: the library has ABI version %d, older than %d", C.j2_abi_version(), C.J2_ABI_VERSION)
	}
	env := &Env{}
	if err := result(C.j2_env_new(C.int(preset), &env.ptr), nil); err != nil {
		return nil, err
	}
	return env, nil
}

// Close frees the environment. Closing it again does nothing.
func (e *Env) Close() {
	C.j2_env_free(e.ptr)
	e.ptr = nil
}

// Configure changes settings of the templates made from now on: any value that marshals to the JSON object
// j2_env_configure_json describes, such as map[string]any{"trimBlocks": true}.
func (e *Env) Configure(settings any) error {
	text, err := json.Marshal(settings)
	if err != nil {
		return err
	}
	var failure *C.j2_error
	return result(C.j2_env_configure_json(e.ptr, bytesPtr(text), C.size_t(len(text)), &failure), &failure)
}

// AddTemplate adds a template kept in memory, or replaces it.
func (e *Env) AddTemplate(name, source string) error {
	return withName(name, func(cName *C.char) error {
		return result(C.j2_env_add_template(e.ptr, cName, stringPtr(source), C.size_t(len(source))), nil)
	})
}

// AddDirectory adds a directory of templates, which no name leads out of. It has the names that start with prefix.
func (e *Env) AddDirectory(prefix, root string) error {
	return withName(prefix, func(cPrefix *C.char) error {
		return withName(root, func(cRoot *C.char) error {
			return result(C.j2_env_add_directory(e.ptr, cPrefix, cRoot), nil)
		})
	})
}

// AddLoader adds a function that finds the templates whose names start with prefix, which it gets without the prefix.
func (e *Env) AddLoader(prefix string, load LoadFunc) error {
	return withName(prefix, func(cPrefix *C.char) error {
		// The library calls jinja2cppGoDestroy once in every case, a failure included
		return result(C.add_loader(e.ptr, cPrefix, C.uintptr_t(cgo.NewHandle(load))), nil)
	})
}

// AddFunction adds a global function, or replaces the one of that name.
func (e *Env) AddFunction(name string, f Func) error {
	return withName(name, func(cName *C.char) error {
		return result(C.add_function(e.ptr, cName, C.uintptr_t(cgo.NewHandle(f))), nil)
	})
}

// AddFilter adds a filter, or replaces the one of that name. Add it before loading the templates that use it.
func (e *Env) AddFilter(name string, f Func) error {
	return withName(name, func(cName *C.char) error {
		return result(C.add_filter(e.ptr, cName, C.uintptr_t(cgo.NewHandle(f))), nil)
	})
}

// AddTest adds a test, or replaces the one of that name. Add it before loading the templates that use it.
func (e *Env) AddTest(name string, f Func) error {
	return withName(name, func(cName *C.char) error {
		return result(C.add_test(e.ptr, cName, C.uintptr_t(cgo.NewHandle(f))), nil)
	})
}

// AddGlobal adds a global variable, or replaces it.
func (e *Env) AddGlobal(name string, value any) error {
	text, err := json.Marshal(value)
	if err != nil {
		return err
	}
	return withName(name, func(cName *C.char) error {
		var failure *C.j2_error
		return result(C.j2_env_add_global_json(e.ptr, cName, bytesPtr(text), C.size_t(len(text)), &failure), &failure)
	})
}

// FromString parses a template. Its errors report name, which may be "".
func (e *Env) FromString(source, name string) (*Template, error) {
	tmpl := &Template{}
	err := withName(name, func(cName *C.char) error {
		var failure *C.j2_error
		return result(C.j2_template_from_string(e.ptr, stringPtr(source), C.size_t(len(source)), cName, &tmpl.ptr, &failure), &failure)
	})
	if err != nil {
		return nil, err
	}
	return tmpl, nil
}

// Load loads a template by its name.
func (e *Env) Load(name string) (*Template, error) {
	tmpl := &Template{}
	err := withName(name, func(cName *C.char) error {
		var failure *C.j2_error
		return result(C.j2_env_load_template(e.ptr, cName, &tmpl.ptr, &failure), &failure)
	})
	if err != nil {
		return nil, err
	}
	return tmpl, nil
}

// Close frees the template. Closing it again does nothing.
func (t *Template) Close() {
	C.j2_template_free(t.ptr)
	t.ptr = nil
}

// Render renders the template. The variables are the members of the JSON object data marshals to; nil is none.
func (t *Template) Render(data any) (string, error) {
	text, err := variables(data)
	if err != nil {
		return "", err
	}
	var out *C.char
	var outLen C.size_t
	var failure *C.j2_error
	if err := result(C.j2_render_json(t.ptr, bytesPtr(text), C.size_t(len(text)), &out, &outLen, &failure), &failure); err != nil {
		return "", err
	}
	defer C.j2_string_free(out)
	// Not C.GoStringN, whose length is an int of C
	return strings.Clone(unsafe.String((*byte)(unsafe.Pointer(out)), int(outLen))), nil
}

// RenderTo renders the template to w piece by piece. After an error w may have a part of the output. An error of w ends
// the render and is returned.
func (t *Template) RenderTo(w io.Writer, data any) error {
	text, err := variables(data)
	if err != nil {
		return err
	}
	target := &output{writer: w}
	handle := cgo.NewHandle(target)
	defer handle.Delete()
	var failure *C.j2_error
	err = result(C.render_to(t.ptr, bytesPtr(text), C.size_t(len(text)), C.uintptr_t(handle), &failure), &failure)
	if target.err != nil {
		return target.err
	}
	return err
}

func variables(data any) ([]byte, error) {
	text, err := json.Marshal(data)
	// nil, and a nil map or pointer too
	if err != nil || string(text) == "null" {
		return nil, err
	}
	return text, nil
}

// result turns what a call returned into an error, and frees the library's. It takes the address of the pointer the call
// set, as Go may read a variable among the arguments before it makes the call.
func result(status C.j2_status, set **C.j2_error) error {
	var failure *C.j2_error
	if set != nil {
		failure = *set
	}
	defer C.j2_error_free(failure)
	switch {
	case status == C.J2_OK:
		return nil
	case status == C.J2_ENOMEM:
		return ErrNoMemory
	// Settings that cannot be read are J2_EINVAL too, with an error that has a code
	case failure == nil || (status == C.J2_EINVAL && C.j2_error_code(failure) == C.J2_CODE_UNSPECIFIED):
		return ErrInvalid
	}
	err := &Error{
		Code:    int(C.j2_error_code(failure)),
		Message: C.GoString(C.j2_error_message(failure)),
		File:    C.GoString(C.j2_error_file(failure)),
		Line:    int(C.j2_error_line(failure)),
		Column:  int(C.j2_error_column(failure)),
	}
	for i := C.size_t(0); i < C.j2_error_detail_count(failure); i++ {
		err.Details = append(err.Details, C.GoString(C.j2_error_detail(failure, i)))
	}
	return err
}

// withName calls f with a NUL-terminated copy of name. A NUL inside would cut the name short, so it is refused.
func withName(name string, f func(*C.char) error) error {
	if strings.IndexByte(name, 0) >= 0 {
		return ErrInvalid
	}
	cName := C.CString(name)
	defer C.free(unsafe.Pointer(cName))
	return f(cName)
}

// The library reads a source and a document during the call only, so it may read Go's memory.
func stringPtr(s string) *C.char { return (*C.char)(unsafe.Pointer(unsafe.StringData(s))) }

func bytesPtr(b []byte) *C.char { return (*C.char)(unsafe.Pointer(unsafe.SliceData(b))) }
