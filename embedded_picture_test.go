package main

import (
	"testing"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/proto"
)

func TestPreviewTarget(t *testing.T) {
	for address, want := range map[string]string{
		"https://example.com/a": "https://example.com/a",
		"HTTP://example.com":    "HTTP://example.com",
		"www.example.com":       "https://www.example.com",
		"example.com:8080/a":    "https://example.com:8080/a",
		"file:///etc/passwd":    "",
		"smb://host/share":      "",
		"javascript:alert(1)":   "https://javascript:alert(1)",
		"":                      "",
	} {
		if got := preview_target(address); got != want {
			t.Errorf("%q: got %q, want %q", address, got, want)
		}
	}
}

func TestFindEmbeddedPicture(t *testing.T) {
	if picture := find_embedded_picture(&waE2E.Message{ExtendedTextMessage: &waE2E.ExtendedTextMessage{MatchedText: proto.String("https://example.com")}}); picture != nil {
		t.Errorf("a link without a picture: %v", picture)
	}
	location := &waE2E.LocationMessage{DegreesLatitude: proto.Float64(50.45), DegreesLongitude: proto.Float64(-30.5), JPEGThumbnail: []byte{1}}
	if picture := find_embedded_picture(&waE2E.Message{LocationMessage: location}); picture == nil || picture.target != "file://geo:50.450000,-30.500000" || picture.cover != nil {
		t.Errorf("a map: %v", picture)
	}
	link := &waE2E.ExtendedTextMessage{MatchedText: proto.String("https://example.com"), ThumbnailDirectPath: proto.String("/path"), MediaKey: []byte{2}}
	if picture := find_embedded_picture(&waE2E.Message{ExtendedTextMessage: link}); picture == nil || picture.target != "https://example.com" || picture.cover == nil || len(picture.media_key) != 1 {
		t.Errorf("a link's preview: %v", picture)
	}
	invite := &waE2E.GroupInviteMessage{JPEGThumbnail: []byte{3}}
	if picture := find_embedded_picture(&waE2E.Message{GroupInviteMessage: invite}); picture == nil || picture.target != "" {
		t.Errorf("an invitation: %v", picture)
	}
}
