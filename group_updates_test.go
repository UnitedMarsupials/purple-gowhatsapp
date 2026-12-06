package main

import (
	"testing"

	"go.mau.fi/whatsmeow/types"
)

func TestTimerText(t *testing.T) {
	for seconds, want := range map[uint32]string{
		86400:   "1 day",
		604800:  "7 days",
		7776000: "90 days",
		3600:    "1 hour",
		7200:    "2 hours",
		90:      "90 seconds",
		120:     "2 minutes",
	} {
		if got := timer_text(seconds); got != want {
			t.Errorf("timer_text(%d) = %q, want %q", seconds, got, want)
		}
	}
}

func TestLinkText(t *testing.T) {
	change := &types.GroupLinkChange{Type: types.GroupLinkChangeTypeParent}
	change.Group.Name = "Marsupials"
	if got, want := link_text("You", "linked", change), "You added the group to the community „Marsupials“."; got != want {
		t.Errorf("got %q, want %q", got, want)
	}
	change.Type = types.GroupLinkChangeTypeSub
	if got, want := link_text("Bob", "unlinked", change), "Bob removed the group „Marsupials“ from the community."; got != want {
		t.Errorf("got %q, want %q", got, want)
	}
	change.Type = types.GroupLinkChangeTypeSibling
	if got, want := link_text("Bob", "linked", change), "Bob linked the group „Marsupials“ (sibling_group)."; got != want {
		t.Errorf("got %q, want %q", got, want)
	}
}
