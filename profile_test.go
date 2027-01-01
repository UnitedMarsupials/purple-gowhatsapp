package main

import (
	"bytes"
	"errors"
	"image"
	"image/color"
	"image/gif"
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
		if data, _, err := download_picture(client, server.URL+path, ""); data != nil || err == nil || errors.Is(err, picture_too_long) != (path == "/longer") {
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
	png := test_picture(t, 300, 300)
	if picture, withheld := inspected_picture(png, profile_picture_size); withheld != "" || !bytes.Equal(picture, png) {
		t.Errorf("PNG is not left as it was: %d bytes of %d, %q", len(picture), len(png), withheld)
	}
	var animated bytes.Buffer
	if err := gif.Encode(&animated, source, nil); err != nil {
		t.Fatal(err)
	}
	elf := append([]byte("\x7fELF\x02\x01\x01\x09"), make([]byte, 200)...)
	elf[16], elf[18], elf[20] = 2, 62, 1 // an executable, of amd64
	for name, data := range map[string][]byte{
		"a program":                     elf,
		"a script":                      []byte("#!/bin/sh\necho hello\n"),
		"a page":                        []byte("<!DOCTYPE html><html><body>hello</body></html>"),
		"another format":                animated.Bytes(),
		"half a PNG":                    png[:len(png)/2],
		"a PNG by its first bytes only": append([]byte("\x89PNG\r\n\x1a\n"), elf...),
		"cut short":                     good[:len(good)/2],
		"without an end":                good[:len(good)-2],
		"overwritten":                   append(append([]byte{}, good[:len(good)/3]...), bytes.Repeat([]byte{0xff, 0xda}, 500)...),
		"nothing":                       {},
	} {
		picture, withheld := inspected_picture(data, profile_picture_size)
		if picture != nil || withheld == "" {
			t.Errorf("%s: %d bytes, %q", name, len(picture), withheld)
		}
		t.Logf("%s: %s", name, withheld)
	}
}

// where GIO knows no type of anything, as on Windows
func TestDecodedPicture(t *testing.T) {
	var b, g bytes.Buffer
	small := image.NewPaletted(image.Rect(0, 0, 64, 64), color.Palette{color.Black, color.White})
	if jpeg.Encode(&b, small, nil) != nil || gif.Encode(&g, small, nil) != nil {
		t.Fatal("not encoded")
	}
	for name, data := range map[string][]byte{"JPEG": b.Bytes(), "PNG": test_picture(t, 64, 64)} {
		if picture, withheld := decoded_picture(data, profile_picture_size); withheld != "" || !bytes.Equal(picture, data) {
			t.Errorf("%s: %d bytes, %q", name, len(picture), withheld)
		}
	}
	if picture, withheld := decoded_picture(g.Bytes(), profile_picture_size); picture != nil || withheld != "neither JPEG nor PNG, but gif" {
		t.Errorf("GIF: %d bytes, %q", len(picture), withheld)
	}
}

func TestSettleType(t *testing.T) {
	photo, program, shortcut := []byte("\xff\xd8\xff\xe0"), []byte("MZ\x90\x00"), []byte("L\x00\x00\x00\x01\x14\x02\x00\x00\x00")
	for _, test := range []struct{ guessed, system, data, want string }{
		{"application/octet-stream", "windows", string(photo), ""},
		{"application/octet-stream", "windows", string(program), "application/x-msdownload"},
		{"application/octet-stream", "windows", string(shortcut), "application/x-ms-shortcut"},
		{"text/plain", "windows", "hello", "text/plain"},
		{"application/octet-stream", "freebsd", string(photo), "application/octet-stream"},
		{"image/jpeg", "freebsd", string(photo), "image/jpeg"},
	} {
		if got := settle_type(test.guessed, []byte(test.data), test.system); got != test.want {
			t.Errorf("%+v: %q", test, got)
		}
	}
	// and nothing told is no mismatch
	inspected := inspection{claimed: "image/jpeg", detected: ""}
	inspect_type(&inspected)
	if len(inspected.findings) != 0 {
		t.Errorf("a photo not known: %+v", inspected.findings)
	}
	// a shortcut said to be a document cannot be clicked on
	inspected = inspection{claimed: "application/pdf", detected: "application/x-ms-shortcut"}
	inspect_program(&inspected)
	if len(inspected.findings) != 1 || !inspected.findings[0].unclickable {
		t.Errorf("a shortcut: %+v", inspected.findings)
	}
}
