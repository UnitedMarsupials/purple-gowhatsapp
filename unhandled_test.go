package main

import (
	"strings"
	"testing"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/proto"
)

func TestDescribeUnhandled(t *testing.T) {
	handled := &waE2E.Message{
		Conversation:       proto.String("text"),
		MessageContextInfo: &waE2E.MessageContextInfo{MessageSecret: make([]byte, 32)},
		AlbumMessage:       &waE2E.AlbumMessage{ExpectedImageCount: proto.Uint32(5)},
	}
	if got := describe_unhandled(handled); got != "" {
		t.Errorf("nothing to describe, got %q", got)
	}
	if got := describe_unhandled(&waE2E.Message{}); got != "" {
		t.Errorf("empty message, got %q", got)
	}
	key := []byte("0123456789abcdef0123456789abcdef")
	message := &waE2E.Message{
		Conversation: proto.String("shown"),
		ProductMessage: &waE2E.ProductMessage{
			Body:    proto.String("a <kettle>"),
			Product: &waE2E.ProductMessage_ProductSnapshot{Title: proto.String("Kettle"), ProductImage: &waE2E.ImageMessage{MediaKey: key}},
		},
	}
	got := describe_unhandled(message)
	for _, want := range []string{"[UNSUPPORTED]", "productMessage", "Kettle"} {
		if !strings.Contains(got, want) {
			t.Errorf("%q is not in %q", want, got)
		}
	}
	for _, unwanted := range []string{"shown", "mediaKey"} {
		if strings.Contains(got, unwanted) {
			t.Errorf("%q is in %q", unwanted, got)
		}
	}
	if string(message.ProductMessage.Product.ProductImage.MediaKey) != string(key) {
		t.Error("the message itself was changed")
	}
}
