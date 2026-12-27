package main

import (
	"testing"

	"go.mau.fi/whatsmeow/types/events"
)

func TestMediaRetries(t *testing.T) {
	var retries retry_store
	first, second := media_entry_key("1@s.whatsapp.net", "ID"), media_entry_key("2@s.whatsapp.net", "ID")
	evt := &events.MediaRetry{MessageID: "ID"}

	if retries.answered(first, evt) {
		t.Error("an answer nobody waits for was taken")
	}
	one, two := retries.begin(first), retries.begin(second)
	if one == nil || two == nil {
		t.Fatal("the same ID in two chats is one request")
	}
	if retries.begin(first) != nil {
		t.Error("asked twice at once")
	}
	if !retries.answered(second, evt) || <-two != evt {
		t.Error("the second chat's answer did not come")
	}
	if len(one) != 0 {
		t.Error("the second chat's answer came to the first")
	}
	if retries.answered(second, evt) {
		t.Error("a second answer was taken")
	}
	retries.end(first, one)
	if retries.answered(first, evt) {
		t.Error("an answer after the end was taken")
	}

	// one given up does not end the next
	next := retries.begin(first)
	retries.end(first, one)
	if !retries.answered(first, evt) || <-next != evt {
		t.Error("the later request was ended with the earlier")
	}

	three := retries.begin(first)
	retries.abandon()
	if <-three != nil {
		t.Error("abandoned with an answer")
	}
	if retries.begin(first) == nil {
		t.Error("an abandoned request is still awaited")
	}
}
