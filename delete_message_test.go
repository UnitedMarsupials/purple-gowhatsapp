package main

import (
	"strconv"
	"testing"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/proto"
)

// A message found in the cache stays the same one while another is taken out: a deletion being
// sent must not name the one after it
func TestForgetCachedMessage(t *testing.T) {
	handler, _ := test_store(t)
	for _, id := range []string{"A", "B", "C"} {
		handler.cachedMessages = append(handler.cachedMessages, CachedMessage{ID: id})
	}
	first, second := handler.lookup_cached_message_by_id("A"), handler.lookup_cached_message_by_id("B")
	handler.forget_cached_message("A")
	if first.ID != "A" || second.ID != "B" {
		t.Errorf("found before: now %s and %s", first.ID, second.ID)
	}
	if len(handler.cachedMessages) != 2 || handler.cachedMessages[0].ID != "B" || handler.cachedMessages[1].ID != "C" {
		t.Errorf("left: %v", handler.cachedMessages)
	}
}

// Many taken out at once, as a chat is cleared: those left are copied once, not for each
func TestDropCached(t *testing.T) {
	const count = 600
	handler := &Handler{}
	for i := range count {
		handler.cachedMessages = append(handler.cachedMessages, CachedMessage{ID: strconv.Itoa(i)})
	}
	all := handler.cachedMessages
	drop_odd := func(cached *CachedMessage) bool {
		i, _ := strconv.Atoi(cached.ID)
		return i%2 == 1
	}
	if allocated := testing.AllocsPerRun(5, func() {
		handler.cachedMessages = all
		handler.drop_cached(drop_odd)
	}); allocated > 30 {
		t.Errorf("%v allocations", allocated)
	}
	if len(handler.cachedMessages) != count/2 {
		t.Fatalf("%d left", len(handler.cachedMessages))
	}
	for i := range handler.cachedMessages {
		if handler.cachedMessages[i].ID != strconv.Itoa(2*i) {
			t.Fatalf("%s in place %d", handler.cachedMessages[i].ID, i)
		}
	}
	// none to take out: as it was; all: none left
	before := &handler.cachedMessages[0]
	handler.drop_cached(drop_odd)
	if before != &handler.cachedMessages[0] {
		t.Error("copied for nothing")
	}
	handler.drop_cached(func(*CachedMessage) bool { return true })
	if len(handler.cachedMessages) != 0 {
		t.Errorf("%d left of all", len(handler.cachedMessages))
	}
}

// A message being edited while another is deleted is edited in the cache as it is after that
func TestEditWhileForgetting(t *testing.T) {
	handler, _ := test_store(t)
	for _, id := range []string{"B", "A"} {
		handler.cachedMessages = append(handler.cachedMessages, CachedMessage{ID: id, Message: waE2E.Message{Conversation: proto.String("old")}})
	}
	found := handler.lookup_cached_message_by_id("B")
	handler.forget_cached_message("A")
	handler.set_cached_text(found.ID, "new")
	if text := handler.lookup_cached_message_by_id("B").Message.GetConversation(); text != "new" {
		t.Errorf("the cache has %q", text)
	}
}

// A message found stays as it was while it is edited in the cache, by another thread, say
func TestEditWhileReading(t *testing.T) {
	handler, _ := test_store(t)
	for _, message := range []*waE2E.Message{
		{Conversation: proto.String("old")},
		{ExtendedTextMessage: &waE2E.ExtendedTextMessage{Text: proto.String("old")}},
		{ImageMessage: &waE2E.ImageMessage{Caption: proto.String("old")}},
	} {
		handler.cachedMessages = []CachedMessage{{ID: "OTHER"}, {ID: "A"}}
		proto.Merge(&handler.cachedMessages[1].Message, message)
		found := handler.lookup_cached_message_by_id("A")
		done := make(chan bool)
		go func() {
			handler.set_cached_text("A", "new")
			done <- true
		}()
		for range 100 {
			if text := message_text(&found.Message); text != "old" {
				t.Errorf("found before the edit: %q", text)
				break
			}
		}
		<-done
		if text := message_text(&found.Message); text != "old" {
			t.Errorf("found before the edit, after it: %q", text)
		}
		if text := message_text(&handler.lookup_cached_message_by_id("A").Message); text != "new" {
			t.Errorf("the cache has %q", text)
		}
	}
}
