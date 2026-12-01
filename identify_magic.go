//go:build !windows

package main

/*
#cgo LDFLAGS: -lmagic
#include <stdlib.h>
#include <magic.h>
*/
import "C"

import (
	"io"
	"net/http"
	"os"
	"strings"
	"sync"
	"unsafe"
)

/*
 * magic(3), as safe as it is made: it does not parse documents of old office suites (where its
 * worst flaws were) nor decompress anything, and reads no more than so much of a file.
 * A cookie is not to be used by two threads at once.
 */
var magic_lock sync.Mutex
var magic_types, magic_words C.magic_t
var magic_tried bool

func open_magic(flags C.int) C.magic_t {
	cookie := C.magic_open(flags | C.MAGIC_NO_CHECK_CDF | C.MAGIC_NO_CHECK_COMPRESS)
	if cookie == nil {
		return nil
	}
	if C.magic_load(cookie, nil) != 0 {
		C.magic_close(cookie)
		return nil
	}
	bytes_max := C.size_t(magic_bytes_max)
	C.magic_setparam(cookie, C.MAGIC_PARAM_BYTES_MAX, unsafe.Pointer(&bytes_max))
	return cookie
}

// identify says the MIME type of the file or data, and a description of it if it is a program;
// without magic(3), Go's few types are told
func identify(path string, data []byte) (string, string) {
	magic_lock.Lock()
	defer magic_lock.Unlock()
	if !magic_tried {
		magic_tried = true
		magic_types = open_magic(C.MAGIC_MIME_TYPE)
		magic_words = open_magic(C.MAGIC_NONE)
	}
	if magic_types == nil || magic_words == nil {
		if data == nil {
			file, err := os.Open(path)
			if err != nil {
				return "", ""
			}
			data = make([]byte, 512)
			n, _ := io.ReadFull(file, data)
			data = data[:n]
			file.Close()
		}
		return mime_base(http.DetectContentType(data)), ""
	}
	ask := func(cookie C.magic_t) string {
		var result *C.char
		if data != nil {
			if len(data) == 0 {
				return ""
			}
			result = C.magic_buffer(cookie, unsafe.Pointer(&data[0]), C.size_t(len(data)))
		} else {
			cpath := C.CString(path)
			defer C.free(unsafe.Pointer(cpath))
			result = C.magic_file(cookie, cpath)
		}
		if result == nil {
			return ""
		}
		return C.GoString(result)
	}
	mimetype := mime_base(ask(magic_types))
	description := ""
	if is_program(mimetype) {
		description = strings.Trim(ask(magic_words), ", ")
	}
	return mimetype, description
}


// mark_downloaded marks a file as come from the Internet, where the system keeps such marks
func mark_downloaded(path string) {
}
