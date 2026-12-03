package main

import (
	"strings"
	"testing"
	"unicode/utf8"
)

func TestTruncateUTF8(t *testing.T) {
	long := strings.Repeat("ї", 200) // 400 bytes
	got := truncate_utf8(long, 255)
	if len(got) > 255 || !utf8.ValidString(got) || len(got) != 254 {
		t.Errorf("truncate_utf8 gave %d bytes, valid %v", len(got), utf8.ValidString(got))
	}
	if truncate_utf8("short", 255) != "short" {
		t.Errorf("a short name was changed")
	}
}
