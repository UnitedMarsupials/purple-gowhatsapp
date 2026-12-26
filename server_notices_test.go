package main

import (
	"slices"
	"testing"
	"time"

	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
)

var (
	notice_own     = types.NewJID("15550001", types.DefaultUserServer)
	notice_own_lid = types.NewJID("90001", types.HiddenUserServer)
	notice_caller  = types.NewJID("15550002", types.DefaultUserServer)
	notice_other   = types.NewJID("15550003", types.DefaultUserServer)
)

func on_device(jid types.JID, device uint16) types.JID {
	jid.Device = device
	return jid
}

func TestBanText(t *testing.T) {
	now := time.Date(2026, time.December, 31, 23, 30, 0, 0, time.UTC)
	ban := &events.TemporaryBan{Code: events.TempBanBlockedByUsers, Expire: time.Hour}
	want := "WhatsApp has banned this account temporarily (102: too many people blocked you)." +
		" The ban ends on Fri, 1 Jan 2027, at 00:30."
	if got := ban_text_at(ban, now); got != want {
		t.Errorf("%q", got)
	}
	ban.Expire = 0
	want = "WhatsApp has banned this account temporarily (102: too many people blocked you)."
	if got := ban_text_at(ban, now); got != want {
		t.Errorf("without its end: %q", got)
	}
}

func TestNewPhone(t *testing.T) {
	for _, test := range []struct {
		what    string
		changed types.JID
		want    bool
	}{
		{"a contact's phone", notice_caller, true},
		{"a contact's linked device", on_device(notice_caller, 7), false},
		{"our phone", notice_own, false},
		{"our phone by its LID", notice_own_lid, false},
	} {
		if got := is_new_phone(test.changed, notice_own, notice_own_lid); got != test.want {
			t.Errorf("%s: %v", test.what, got)
		}
	}
}

func TestTakenElsewhere(t *testing.T) {
	group := types.NewJID("1203630001", types.GroupServer)
	for _, test := range []struct {
		what                 string
		from, creator, group types.JID
		want                 bool
	}{
		{"told by the caller's address", notice_caller, notice_caller, types.EmptyJID, true},
		{"told by our own", on_device(notice_own, 3), notice_caller, types.EmptyJID, true},
		{"our call, answered by the one called", notice_caller, notice_own, types.EmptyJID, false},
		{"answered by another one called", notice_other, notice_caller, types.EmptyJID, false},
		{"a group's call", notice_caller, notice_caller, group, false},
	} {
		if got := is_taken_elsewhere(test.from, test.creator, test.group, notice_own); got != test.want {
			t.Errorf("%s: %v", test.what, got)
		}
	}
}

func TestNoticeConversations(t *testing.T) {
	number, lid := notice_caller.String(), notice_own_lid.String()
	for _, test := range []struct {
		what         string
		known, given types.JID
		want         []string
	}{
		{"by the number", notice_caller, on_device(notice_caller, 2), []string{number}},
		{"by a LID, its number not known", notice_own_lid, on_device(notice_own_lid, 2), []string{lid}},
		{"by a LID, its number known since", notice_caller, on_device(notice_own_lid, 2), []string{number, lid}},
	} {
		if got := notice_conversations(test.known, test.given); !slices.Equal(got, test.want) {
			t.Errorf("%s: %v", test.what, got)
		}
	}
}
