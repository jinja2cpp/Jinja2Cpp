package jinja2cpp

// The functions the library calls. A file with //export may only declare in its C preamble, so the C side is in jinja2cpp.go.

/*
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

// value is what the `ud` pointer of a callback stands for.
func value(ud unsafe.Pointer) any { return cgo.Handle(uintptr(ud)).Value() }

// guard runs f. A panic must not unwind the library's frames, so it becomes an error.
func guard(f func() error) (err error) {
	defer func() {
		if reason := recover(); reason != nil {
			err = fmt.Errorf("panic: %v", reason)
		}
	}()
	return f()
}

// message is the text of err for a NUL-terminated string, which a NUL would cut short.
func message(err error) string { return strings.ReplaceAll(err.Error(), "\x00", "\uFFFD") + "\x00" }

//export jinja2cppGoLoad
func jinja2cppGoLoad(ud unsafe.Pointer, name *C.char, length C.size_t, out *C.j2_source) C.int {
	load := value(ud).(LoadFunc)
	wanted := strings.Clone(unsafe.String((*byte)(unsafe.Pointer(name)), int(length)))
	var source string
	err := guard(func() (err error) {
		source, err = load(wanted)
		return err
	})
	if errors.Is(err, ErrNotFound) {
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
func jinja2cppGoCall(ud unsafe.Pointer, args *C.char, length C.size_t, out *C.j2_result) C.int {
	f := value(ud).(Func)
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
func jinja2cppGoWrite(ud unsafe.Pointer, chunk *C.char, length C.size_t) C.int {
	target := value(ud).(*output)
	target.err = guard(func() error {
		// A copy: a Writer may not keep the bytes, but one that does must not read freed memory
		_, err := target.writer.Write(bytes.Clone(unsafe.Slice((*byte)(unsafe.Pointer(chunk)), int(length))))
		return err
	})
	if target.err != nil {
		return C.J2_ERROR
	}
	return C.J2_OK
}

//export jinja2cppGoDestroy
func jinja2cppGoDestroy(ud unsafe.Pointer) { cgo.Handle(uintptr(ud)).Delete() }
