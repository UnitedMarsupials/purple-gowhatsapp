package main

/*
#include <stdlib.h>
#cgo LDFLAGS: -lmagic
#include <magic.h>
*/
import "C"

import (
	"crypto/aes"
	"crypto/cipher"
	"fmt"
	"io"
	"mime"
	"net/http"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"unsafe"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/util/hkdfutil"
)

/*
 * What a medium's file is, as its contents say, against what its sender says it is.
 *
 * Only pictures are decoded in Pidgin, and only those found to be what they are said to be.
 * Everything else is offered by a link, for the desktop's program for it: what is found is said
 * next to the link, and a file just downloaded with something found against it is not opened,
 * until its link is clicked once more. A program said to be something else gets no link at all,
 * only its path, to be copied by whoever wants to.
 *
 * What a file is, magic(3) tells. More inspectors, such as a virus scanner, can be added to
 * the list below: each says what it finds, and what is to be done about it.
 */

// what an inspector finds in a file
type finding struct {
	note        string // said next to the link
	withhold    bool   // not opened as it is downloaded: a click on its link once more opens it
	unclickable bool   // not linked at all: its path is given instead
}

// what is known of a file being inspected
type inspection struct {
	claimed     string // the MIME type its sender says
	detected    string // the MIME type its contents say, as magic(3) tells; empty if not known
	description string // magic(3)'s description, of a program
	path        string // the file, once downloaded in full; empty while only its start is here
	findings    []finding
}

type inspector func(*inspection)

var inspectors = []inspector{inspect_program, inspect_type}

// whether a file found not to be what its sender says gets no link, as a program does
const mismatches_unclickable = false

// what inspectors found, for the front-end
type verdict struct {
	note        string
	withhold    bool
	unclickable bool
	picture     bool // a picture, as its sender says: it may be shown
}

func (inspected *inspection) verdict() verdict {
	var result verdict
	notes := []string{}
	for _, found := range inspected.findings {
		if found.note != "" {
			notes = append(notes, found.note)
		}
		result.withhold = result.withhold || found.withhold
		result.unclickable = result.unclickable || found.unclickable
	}
	result.note = strings.Join(notes, "; ")
	result.picture = strings.HasPrefix(inspected.detected, "image/") && media_family(inspected.claimed) == media_family(inspected.detected)
	return result
}

// MIME types of programs and scripts, as magic(3) and senders' apps name them
var program_types = map[string]bool{
	"application/x-executable": true, "application/x-pie-executable": true, "application/x-sharedlib": true,
	"application/x-dosexec": true, "application/vnd.microsoft.portable-executable": true,
	"application/x-msdownload": true, "application/x-msdos-program": true, "application/x-mach-binary": true,
	"application/x-msi": true, "application/x-ms-installer": true, "application/x-ms-shortcut": true,
	"application/x-java-applet": true, "application/java-archive": true, "application/x-sh": true,
	"application/x-shellscript": true, "text/x-shellscript": true, "text/x-msdos-batch": true,
	"application/x-bat": true, "text/x-perl": true, "text/x-python": true, "text/x-ruby": true,
	"text/x-php": true, "text/x-tcl": true, "text/x-lua": true, "text/x-awk": true,
	"application/vnd.android.package-archive": true,
}

func mime_base(mimetype string) string {
	return strings.ToLower(strings.TrimSpace(strings.SplitN(mimetype, ";", 2)[0]))
}

func is_program(mimetype string) bool {
	base := mime_base(mimetype)
	return program_types[base] || strings.HasPrefix(base, "text/x-script.") || strings.HasSuffix(base, "-executable")
}

// a type that says nothing of what the file is
func is_generic(mimetype string) bool {
	base := mime_base(mimetype)
	return base == "" || base == "application/octet-stream" || base == "binary/octet-stream" || base == "application/x-binary"
}

// a program is linked to only if its sender says it is one, or says nothing
func inspect_program(inspected *inspection) {
	if !is_program(inspected.detected) {
		return
	}
	what := inspected.description
	if what == "" {
		what = inspected.detected
	}
	if is_program(inspected.claimed) || is_generic(inspected.claimed) {
		inspected.findings = append(inspected.findings, finding{
			note:     fmt.Sprintf("a program (%s): do not open programs from strangers", what),
			withhold: true,
		})
		return
	}
	inspected.findings = append(inspected.findings, finding{
		note:        fmt.Sprintf("said to be %s, but a program (%s): not linked", mime_base(inspected.claimed), what),
		withhold:    true,
		unclickable: true,
	})
}

// a file not of the type its sender says
func inspect_type(inspected *inspection) {
	if is_program(inspected.detected) || is_generic(inspected.claimed) || inspected.detected == "" || same_type(inspected.claimed, inspected.detected) {
		return
	}
	seems := "nothing recognised"
	if !is_generic(inspected.detected) {
		seems = inspected.detected
	}
	inspected.findings = append(inspected.findings, finding{
		note:        fmt.Sprintf("%s, but seems like %s", mime_base(inspected.claimed), seems),
		withhold:    true,
		unclickable: mismatches_unclickable,
	})
}

func same_type(claimed string, detected string) bool {
	claimed_family, detected_family := media_family(claimed), media_family(detected)
	switch {
	case claimed_family == detected_family:
		return true
	case detected_family == "text/plain" && strings.HasPrefix(claimed_family, "text/"):
		// text of a kind magic(3) does not tell apart, such as CSV
		return true
	case claimed_family == "ole" && is_generic(detected):
		// documents of old office suites, which magic(3) is not let to parse
		return true
	}
	return false
}

/*
 * magic(3), as safe as it is made: it does not parse documents of old office suites (where its
 * worst flaws were) nor decompress anything, and reads no more than so much of a file.
 * A cookie is not to be used by two threads at once.
 */
const magic_bytes_max = 100 * 1024 * 1024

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

// inspect runs the inspectors on the file downloaded, or on the start of one still coming
func inspect(path string, data []byte, claimed string) verdict {
	inspected := inspection{claimed: claimed, path: path}
	inspected.detected, inspected.description = identify(path, data)
	for _, run := range inspectors {
		run(&inspected)
	}
	return inspected.verdict()
}

// files inspected already, by their path, so that a click on a big one does not read it again
var inspected_files = struct {
	sync.Mutex
	verdicts map[string]verdict
}{verdicts: map[string]verdict{}}

func inspect_file(path string, claimed string) verdict {
	key := path + "\x00" + claimed
	inspected_files.Lock()
	result, ok := inspected_files.verdicts[key]
	inspected_files.Unlock()
	if ok {
		return result
	}
	result = inspect(path, nil, claimed)
	inspected_files.Lock()
	inspected_files.verdicts[key] = result
	inspected_files.Unlock()
	return result
}

// name_note says how a file's name does not fit what its sender says it is, before it is downloaded
func name_note(extension string, claimed string) string {
	named := mime_base(mime.TypeByExtension(extension))
	if named == "" || is_generic(claimed) || same_type(claimed, named) || same_type(named, claimed) {
		return ""
	}
	if is_generic(named) {
		// such as a program, as mime.types may have it
		return fmt.Sprintf("said to be %s, but named %s", mime_base(claimed), filepath.Base(extension))
	}
	return fmt.Sprintf("said to be %s, but named %s, as %s is", mime_base(claimed), filepath.Base(extension), named)
}

/*
 * A file being downloaded, whose start is inspected as soon as so much of it is here as magic(3)
 * reads, while the rest is still coming: a file bigger than that is otherwise inspected only once
 * it is all here. whatsmeow writes what comes, encrypted, then checks it and decrypts it in place:
 * the start is decrypted here as it is written, with the keys whatsmeow derives from the message.
 * What is found then cannot be trusted to be so (the file is not checked yet), only reported.
 */
type inspecting_file struct {
	inner      whatsmeow.File
	key, iv    []byte // nil for a file not encrypted
	decrypter  cipher.BlockMode
	pending    []byte // encrypted, not a whole block
	start      []byte // decrypted
	done       bool   // inspected, or downloaded already
	on_start   func([]byte)
}

func new_inspecting_file(inner whatsmeow.File, media_key []byte, media_type whatsmeow.MediaType, on_start func([]byte)) *inspecting_file {
	file := &inspecting_file{inner: inner, on_start: on_start}
	if media_key != nil {
		expanded := hkdfutil.SHA256(media_key, nil, []byte(media_type), 112)
		file.iv, file.key = expanded[:16], expanded[16:48]
	}
	file.restart()
	return file
}

func (file *inspecting_file) restart() {
	file.pending, file.start, file.decrypter = nil, nil, nil
	if file.key != nil {
		if block, err := aes.NewCipher(file.key); err == nil {
			file.decrypter = cipher.NewCBCDecrypter(block, file.iv)
		} else {
			file.done = true
		}
	}
}

func (file *inspecting_file) take(data []byte) {
	if file.key == nil {
		file.start = append(file.start, data...)
	} else {
		file.pending = append(file.pending, data...)
		whole := len(file.pending) / aes.BlockSize * aes.BlockSize
		if whole > 0 {
			decrypted := make([]byte, whole)
			file.decrypter.CryptBlocks(decrypted, file.pending[:whole])
			file.start = append(file.start, decrypted...)
			file.pending = append([]byte(nil), file.pending[whole:]...)
		}
	}
	if len(file.start) >= magic_bytes_max {
		file.done = true
		start := file.start[:magic_bytes_max]
		file.start, file.pending = nil, nil
		// inspected while the rest still comes
		go file.on_start(start)
	}
}

func (file *inspecting_file) Write(data []byte) (int, error) {
	n, err := file.inner.Write(data)
	if !file.done && n > 0 {
		file.take(data[:n])
	}
	return n, err
}

func (file *inspecting_file) Seek(offset int64, whence int) (int64, error) {
	if !file.done && offset == 0 && whence == io.SeekStart {
		// whatsmeow starts over, after a failed attempt
		file.restart()
	}
	return file.inner.Seek(offset, whence)
}

func (file *inspecting_file) Truncate(size int64) error {
	// whatsmeow cuts off the checksum: all of it is here, and inspected as such
	file.done = true
	file.start, file.pending = nil, nil
	return file.inner.Truncate(size)
}

func (file *inspecting_file) Read(data []byte) (int, error) { return file.inner.Read(data) }
func (file *inspecting_file) ReadAt(data []byte, offset int64) (int, error) {
	return file.inner.ReadAt(data, offset)
}
func (file *inspecting_file) WriteAt(data []byte, offset int64) (int, error) {
	return file.inner.WriteAt(data, offset)
}
func (file *inspecting_file) Stat() (os.FileInfo, error) { return file.inner.Stat() }
