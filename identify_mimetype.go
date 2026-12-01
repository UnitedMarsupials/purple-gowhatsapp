//go:build windows

package main

import (
	"bytes"
	"os"
	"strings"

	"github.com/gabriel-vasile/mimetype"
)

/*
 * Windows has no magic(3): the mimetype module tells what a file is, from fewer types, in Go.
 * It knows scripts by a list of interpreters only: any other "#!" is taken for a script too.
 */
func identify(path string, data []byte) (detected string, description string) {
	defer func() {
		// whatever it does with a stranger's file, it does not take Pidgin down
		if recover() != nil {
			detected, description = "", ""
		}
	}()
	var found *mimetype.MIME
	if data != nil {
		found = mimetype.Detect(data)
	} else {
		var err error
		if found, err = mimetype.DetectFile(path); err != nil {
			return "", ""
		}
		data = make([]byte, 2)
		if file, err := os.Open(path); err == nil {
			n, _ := file.Read(data)
			data = data[:n]
			file.Close()
		}
	}
	detected = mime_base(found.String())
	if strings.HasPrefix(detected, "text/") && bytes.HasPrefix(data, []byte("#!")) {
		detected = "text/x-shellscript"
	}
	return detected, ""
}

// mark_downloaded marks a file as come from the Internet, as browsers do: Explorer, SmartScreen
// and Office warn of such a file, or refuse it, by this "Mark of the Web"
func mark_downloaded(path string) {
	os.WriteFile(path+":Zone.Identifier", []byte("[ZoneTransfer]\r\nZoneId=3\r\n"), 0644)
}
