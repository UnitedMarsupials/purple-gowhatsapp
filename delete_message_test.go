package main

import "testing"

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
