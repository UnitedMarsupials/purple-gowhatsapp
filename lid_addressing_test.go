package main

import (
	"context"
	"errors"
	"testing"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/store"
	"go.mau.fi/whatsmeow/types"
	waLog "go.mau.fi/whatsmeow/util/log"
)

// the store's mapping of numbers to LIDs, of which it knows one, and fails for another
type one_lid struct{ store.LIDStore }

func (one_lid) GetLIDForPN(_ context.Context, pn types.JID) (types.JID, error) {
	switch pn.User {
	case "1":
		return types.NewJID("77", types.HiddenUserServer), nil
	case "2":
		return types.EmptyJID, errors.New("database is locked")
	}
	return types.EmptyJID, nil
}

func TestPnToLid(t *testing.T) {
	handler := &Handler{log: waLog.Noop, client: &whatsmeow.Client{Store: &store.Device{LIDs: one_lid{}}}}
	for given, want := range map[string]string{
		"1@s.whatsapp.net": "77@lid",
		"2@s.whatsapp.net": "2@s.whatsapp.net", // the lookup failed
		"3@s.whatsapp.net": "3@s.whatsapp.net", // not known
		"77@lid":           "77@lid",
		"1@g.us":           "1@g.us", // a group, not that person
		"1@newsletter":     "1@newsletter",
	} {
		jid, err := types.ParseJID(given)
		if err != nil {
			t.Fatal(err)
		}
		if got := handler.pnToLid(jid, "a test").String(); got != want {
			t.Errorf("%s: %s, not %s", given, got, want)
		}
	}
}

func TestQuotedParticipant(t *testing.T) {
	pn := types.NewJID("1", types.DefaultUserServer)
	lid := types.JID{User: "77", Device: 5, Server: types.HiddenUserServer}
	// by LID in a chat which has it so, though Pidgin knows the sender by number
	cached := &CachedMessage{ID: "ID1", Sender: pn, Source: types.MessageSource{Sender: lid}}
	if got := quoted_participant(cached); got != "77@lid" {
		t.Errorf("by LID: %s", got)
	}
	if got := cached_context(cached).GetParticipant(); got != "77@lid" {
		t.Errorf("a medium's reply, by LID: %s", got)
	}
	// by number in one which has it so, or where the source was not kept
	cached.Source.Sender = pn
	if got := quoted_participant(cached); got != "1@s.whatsapp.net" {
		t.Errorf("by number: %s", got)
	}
	cached.Source = types.MessageSource{}
	if got := quoted_participant(cached); got != "1@s.whatsapp.net" {
		t.Errorf("source not kept: %s", got)
	}
}
