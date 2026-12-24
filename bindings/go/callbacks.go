package jinja2cpp

// The functions the library calls. A file with //export may only declare in its C preamble, so the C side is in jinja2cpp.go.

/*
#include <stdint.h>
#include <jinja2cpp/c/jinja2cpp_c.h>
*/
import "C"

import (
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"runtime/cgo"
	"strings"
	"unsafe"
)

// output is the target of one RenderTo.
type output struct {
	writer io.Writer
	err    error
}

// value is what a callback was added with.
func value(handle C.uintptr_t) any { return cgo.Handle(handle).Value() }

// guard runs f. A panic must not unwind the library's frames, so it becomes an error.
func guard(f func() error) (err error) {
	defer func() {
		if reason := recover(); reason != nil {
			err = fmt.Errorf("panic: %v", reason)
		}
	}()
	return f()
}

// message is the text of err for a NUL-terminated string, which a NUL would cut short. Error is the program's code too, and
// panics when err holds a nil pointer.
func message(err error) string {
	text := "an error without a text"
	if panicked := guard(func() error { text = err.Error(); return nil }); panicked != nil {
		text = "an error whose Error method panicked"
	}
	return strings.ReplaceAll(text, "\x00", "\uFFFD") + "\x00"
}

//export jinja2cppGoLoad
func jinja2cppGoLoad(handle C.uintptr_t, name *C.char, length C.size_t, out *C.j2_source) C.int {
	load := value(handle).(LoadFunc)
	wanted := strings.Clone(unsafe.String((*byte)(unsafe.Pointer(name)), int(length)))
	var source string
	isAbsent := false
	err := guard(func() (err error) {
		source, err = load(wanted)
		// Here, as it may call a method of the program's error
		isAbsent = errors.Is(err, ErrNotFound)
		return err
	})
	if isAbsent {
		return C.J2_NOT_FOUND
	}
	if err != nil {
		C.j2_source_set_error(out, stringPtr(message(err)))
		return C.J2_LOAD_ERROR
	}
	C.j2_source_set(out, stringPtr(source), C.size_t(len(source)))
	return C.J2_FOUND
}

//export jinja2cppGoCall
func jinja2cppGoCall(handle C.uintptr_t, args *C.char, length C.size_t, out *C.j2_result) C.int {
	f := value(handle).(Func)
	err := guard(func() error {
		var call struct {
			Args   []any          `json:"args"`
			Kwargs map[string]any `json:"kwargs"`
		}
		decoder := json.NewDecoder(bytes.NewReader(unsafe.Slice((*byte)(unsafe.Pointer(args)), int(length))))
		// An integer may have any number of digits
		decoder.UseNumber()
		if err := decoder.Decode(&call); err != nil {
			return err
		}
		answer, err := f(call.Args, call.Kwargs)
		if err != nil {
			return err
		}
		switch text := answer.(type) {
		case Markup:
			C.j2_result_set_string(out, stringPtr(string(text)), C.size_t(len(text)), 1)
		case string:
			C.j2_result_set_string(out, stringPtr(text), C.size_t(len(text)), 0)
		default:
			document, err := json.Marshal(answer)
			if err != nil {
				return err
			}
			C.j2_result_set_json(out, bytesPtr(document), C.size_t(len(document)))
		}
		return nil
	})
	if err != nil {
		C.j2_result_set_error(out, stringPtr(message(err)))
		return C.J2_ERROR
	}
	return C.J2_OK
}

//export jinja2cppGoWrite
func jinja2cppGoWrite(handle C.uintptr_t, chunk *C.char, length C.size_t) C.int {
	target := value(handle).(*output)
	target.err = guard(func() error {
		// A copy: a Writer may not keep the bytes, but one that does must not read freed memory
		written, err := target.writer.Write(bytes.Clone(unsafe.Slice((*byte)(unsafe.Pointer(chunk)), int(length))))
		if err == nil && written < int(length) {
			err = io.ErrShortWrite
		}
		return err
	})
	if target.err != nil {
		return C.J2_ERROR
	}
	return C.J2_OK
}

//export jinja2cppGoDestroy
func jinja2cppGoDestroy(handle C.uintptr_t) { cgo.Handle(handle).Delete() }
