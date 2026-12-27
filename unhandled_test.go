package main

import (
	"encoding/json"
	"strings"
	"testing"

	"go.mau.fi/whatsmeow/proto/waAICommon"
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

// After the header, each part is a line of JSON, by its name in the protocol
func TestUnhandledLines(t *testing.T) {
	got := describe_unhandled(&waE2E.Message{
		ProductMessage: &waE2E.ProductMessage{Body: proto.String("one\ntwo")},
		CommentMessage: &waE2E.CommentMessage{Message: &waE2E.Message{Conversation: proto.String("a comment")}},
	})
	lines := strings.Split(got, "\n")
	if len(lines) != 3 {
		t.Fatalf("a header and two parts expected, got %q", got)
	}
	parts := map[string]json.RawMessage{}
	for _, line := range lines[1:] {
		if err := json.Unmarshal([]byte(line), &parts); err != nil {
			t.Errorf("%q: %v", line, err)
		}
	}
	if len(parts) != 2 || parts["productMessage"] == nil || parts["commentMessage"] == nil {
		t.Errorf("parts: %v", parts)
	}
}

// Of a list of bytes, those as long as keys go, the short ones stay
func TestUnhandledListsOfBytes(t *testing.T) {
	short, long := []byte("0123456789abcdef"), []byte("0123456789abcdefg")
	proof := &waAICommon.BotSignatureVerificationUseCaseProof{CertificateChain: [][]byte{long, short, long, short[:3]}}
	drop_long_bytes(proof.ProtoReflect())
	if left := proof.CertificateChain; len(left) != 2 || string(left[0]) != string(short) || string(left[1]) != string(short[:3]) {
		t.Errorf("left: %q", left)
	}
	proof.CertificateChain = [][]byte{long}
	drop_long_bytes(proof.ProtoReflect())
	if len(proof.CertificateChain) != 0 {
		t.Errorf("left: %q", proof.CertificateChain)
	}
}
