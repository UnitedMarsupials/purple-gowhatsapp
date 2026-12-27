package main

import (
	"database/sql"
	"testing"
	"time"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/types"
	"google.golang.org/protobuf/proto"
	_ "modernc.org/sqlite"
)

// Each voter's vote given last counts, in whatever order they come, before and after a restart
func TestPollVotes(t *testing.T) {
	db, err := sql.Open("sqlite", ":memory:")
	if err != nil {
		t.Fatal(err)
	}
	defer db.Close()
	db.SetMaxOpenConns(1) // one connection: one in-memory database
	if _, err := db.Exec(poll_votes_schema); err != nil {
		t.Fatal(err)
	}
	fresh := func() *vote_store {
		store := &vote_store{votes: map[types.MessageID]map[types.JID]poll_vote{}}
		if err := store.load(db, "owner"); err != nil {
			t.Fatal(err)
		}
		return store
	}
	at := func(ms int64) time.Time { return time.UnixMilli(1700000000000 + ms) }
	us, one, two := types.NewJID("1", types.DefaultUserServer), types.NewJID("2", types.DefaultUserServer), types.NewJID("3", types.DefaultUserServer)
	store := fresh()
	for i, vote := range []struct {
		voter  types.JID
		hashes []string
		given  int64
		kept   bool
	}{
		{us, []string{"A", "B"}, 100, true},
		{one, []string{"A"}, 200, true},
		{one, []string{"B"}, 150, false}, // given before, come after
		{one, []string{"C"}, 200, true},  // of the same moment: as come
		{two, []string{"A"}, 300, true},
		{two, nil, 400, true},            // taken back
		{two, []string{"B"}, 350, false}, // given before that
	} {
		kept, err := store.keep("POLL", vote.voter, poll_vote{hashes: vote.hashes, given: at(vote.given)})
		if err != nil || kept != vote.kept {
			t.Errorf("vote %d: kept %v, %v", i, kept, err)
		}
	}
	check := func(when string, store *vote_store) {
		votes, ours, voters := store.count("POLL", func(voter types.JID) bool { return voter == us })
		if voters != 2 || votes["A"] != 1 || votes["B"] != 1 || votes["C"] != 1 || len(ours) != 2 || !ours["A"] || !ours["B"] {
			t.Errorf("%s: %v, ours %v, of %d", when, votes, ours, voters)
		}
	}
	check("as they came", store)
	store = fresh()
	check("read back", store)
	if kept, _ := store.keep("POLL", two, poll_vote{hashes: []string{"B"}, given: at(350)}); kept {
		t.Error("a vote taken back is back after a restart")
	}
}

func TestVoteGiven(t *testing.T) {
	sent := time.Unix(1700000000, 0)
	if at := vote_given(&waE2E.PollUpdateMessage{}, sent); !at.Equal(sent) {
		t.Errorf("not told: %v", at)
	}
	if at := vote_given(&waE2E.PollUpdateMessage{SenderTimestampMS: proto.Int64(1600000000123)}, sent); at.UnixMilli() != 1600000000123 {
		t.Errorf("told: %v", at)
	}
}

// A poll drawn is found by its ID alone, whatever another's question says
func TestPollByID(t *testing.T) {
	poll := func(question string) waE2E.Message {
		return waE2E.Message{PollCreationMessage: &waE2E.PollCreationMessage{Name: proto.String(question)}}
	}
	handler := &Handler{cachedMessages: []CachedMessage{
		{ID: "TEXT", Message: waE2E.Message{Conversation: proto.String("GONE")}},
		{ID: "OTHER", Message: poll("Is GONE gone?")},
	}}
	if found := handler.poll_by_id("OTHER"); found == nil || found.ID != "OTHER" {
		t.Error("the poll is not found")
	}
	for _, id := range []string{"GONE", "TEXT"} {
		if found := handler.poll_by_id(id); found != nil {
			t.Errorf("%s: found %s", id, found.ID)
		}
	}
}
