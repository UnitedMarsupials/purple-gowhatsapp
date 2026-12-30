package main

import (
	"bytes"
	"image"
	"image/jpeg"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
)

func TestDownloadPicture(t *testing.T) {
	const day = "Tue, 29 Dec 2026 14:36:00 GMT"
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/there":
			if r.Header.Get("If-Modified-Since") == day {
				w.WriteHeader(http.StatusNotModified)
				return
			}
			w.Header().Set("Last-Modified", day)
			w.Write([]byte("a picture"))
		case "/longest":
			w.Write(make([]byte, picture_max_bytes))
		case "/longer":
			w.Write(make([]byte, picture_max_bytes+1))
		default:
			// its page is not a picture
			http.Error(w, "gone", http.StatusGone)
		}
	}))
	defer server.Close()
	client := server.Client()

	data, date, err := download_picture(client, server.URL+"/there", "")
	if !bytes.Equal(data, []byte("a picture")) || date != day || err != nil {
		t.Errorf("there: %q, %q, %v", data, date, err)
	}
	if data, _, err := download_picture(client, server.URL+"/there", day); data != nil || err != nil {
		t.Errorf("not modified: %q, %v", data, err)
	}
	if data, _, err := download_picture(client, server.URL+"/longest", ""); len(data) != picture_max_bytes || err != nil {
		t.Errorf("as long as may be: %d bytes, %v", len(data), err)
	}
	for _, path := range []string{"/longer", "/gone"} {
		if data, _, err := download_picture(client, server.URL+path, ""); data != nil || err == nil {
			t.Errorf("%s: %d bytes, %v", path, len(data), err)
		}
	}
	// the address, by which anyone could fetch the picture, not told
	server.Close()
	for _, address := range []string{server.URL + "/secret", "http://[secret"} {
		if _, _, err := download_picture(client, address, ""); err == nil || strings.Contains(err.Error(), "secret") {
			t.Errorf("no server: %v", err)
		}
	}
}

// a contact's picture made to be something else, or broken, does not get to Pidgin
func TestInspectedPicture(t *testing.T) {
	source, _, err := image.Decode(bytes.NewReader(test_picture(t, 640, 640)))
	if err != nil {
		t.Fatal(err)
	}
	var b bytes.Buffer
	if err := jpeg.Encode(&b, source, nil); err != nil {
		t.Fatal(err)
	}
	good := b.Bytes()
	picture, withheld := inspected_picture(good, profile_picture_size)
	if withheld != "" || !bytes.Equal(picture, good) {
		t.Errorf("a good one is not left as it was: %d bytes of %d, %q", len(picture), len(good), withheld)
	}
	elf := append([]byte("\x7fELF\x02\x01\x01\x09"), make([]byte, 200)...)
	elf[16], elf[18], elf[20] = 2, 62, 1 // an executable, of amd64
	for name, data := range map[string][]byte{
		"a program":      elf,
		"a script":       []byte("#!/bin/sh\necho hello\n"),
		"a page":         []byte("<!DOCTYPE html><html><body>hello</body></html>"),
		"another format": test_picture(t, 64, 64),
		"cut short":      good[:len(good)/2],
		"overwritten":    append(append([]byte{}, good[:len(good)/3]...), bytes.Repeat([]byte{0xff, 0xda}, 500)...),
		"nothing":        {},
	} {
		picture, withheld := inspected_picture(data, profile_picture_size)
		if picture != nil || withheld == "" {
			t.Errorf("%s: %d bytes, %q", name, len(picture), withheld)
		}
		t.Logf("%s: %s", name, withheld)
	}
}
