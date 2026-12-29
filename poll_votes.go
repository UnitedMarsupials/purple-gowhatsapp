package main

/*
#include "constants.h"
#include "bridge.h"
*/
import "C"

import (
	"database/sql"
	"encoding/hex"
	"fmt"
	"strings"
	"sync"
	"time"
	"unsafe"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/types"
)

/*
 * The votes in polls, each voter's latest, as WhatsApp tells of them: one message each, kept
 * nowhere to be asked for later. So they are kept here, in the plug-in's database as reactions
 * are, one row per voter in a poll, the answers voted for by their hashes (as WhatsApp names
 * them), hex, tab-separated:
 *
 *   gowhatsapp_poll_votes(account, poll_id, voter, options, given)
 *
 * A vote for nothing takes the voter's back, and is kept as one for no answers: a vote given
 * before another may come after it, and is told by when it was given. The poll is drawn under its message in Pidgin's
 * window anew with each (see pidgin_poll.c).
 */
type vote_store struct {
	mutex sync.Mutex
	votes map[types.MessageID]map[types.JID]poll_vote
	db    *sql.DB
	owner string
	// held from reading a poll's votes until its drawing is queued: the last one queued has the newest
	drawing sync.Mutex
}

type poll_vote struct {
	hashes []string  // of the answers voted for, in upper-case hex; none if taken back
	given  time.Time // by the voter's clock
}

const poll_votes_schema = `CREATE TABLE IF NOT EXISTS gowhatsapp_poll_votes (
	account TEXT NOT NULL,
	poll_id TEXT NOT NULL,
	voter   TEXT NOT NULL,
	options TEXT NOT NULL,
	given   BIGINT NOT NULL,
	PRIMARY KEY (account, poll_id, voter)
)`

var votes_by_account = struct {
	sync.Mutex
	stores map[*PurpleAccount]*vote_store
}{stores: map[*PurpleAccount]*vote_store{}}

func (handler *Handler) vote_store() *vote_store {
	votes_by_account.Lock()
	defer votes_by_account.Unlock()
	store, ok := votes_by_account.stores[handler.account]
	if !ok {
		store = &vote_store{votes: map[types.MessageID]map[types.JID]poll_vote{}}
		votes_by_account.stores[handler.account] = store
	}
	return store
}

func (handler *Handler) load_poll_votes(db *sql.DB) {
	if _, err := db.Exec(poll_votes_schema); err != nil {
		handler.log.Errorf("Failed to make the table of poll votes: %v", err)
		return
	}
	if err := handler.vote_store().load(db, handler.username); err != nil {
		handler.log.Errorf("Failed to read the poll votes: %v", err)
	}
}

func (store *vote_store) load(db *sql.DB, owner string) error {
	store.mutex.Lock()
	defer store.mutex.Unlock()
	store.db = db
	store.owner = owner
	rows, err := db.Query(`SELECT poll_id, voter, options, given FROM gowhatsapp_poll_votes WHERE account = $1`, owner)
	if err != nil {
		return err
	}
	defer rows.Close()
	for rows.Next() {
		var id, voter, options string
		var given int64
		if err := rows.Scan(&id, &voter, &options, &given); err != nil {
			return err
		}
		jid, err := types.ParseJID(voter)
		if err != nil {
			continue
		}
		vote := poll_vote{given: time.Unix(0, given)}
		if options != "" {
			vote.hashes = strings.Split(options, "\t")
		}
		if store.votes[id] == nil {
			store.votes[id] = map[types.JID]poll_vote{}
		}
		store.votes[id][jid] = vote
	}
	return rows.Err()
}

/*
 * A voter's vote kept in place of the one before it; FALSE if it is itself the one before: given
 * earlier than the one kept, only come later.
 */
func (store *vote_store) keep(poll_id types.MessageID, voter types.JID, vote poll_vote) (bool, error) {
	store.mutex.Lock()
	defer store.mutex.Unlock()
	if last, voted := store.votes[poll_id][voter]; voted && vote.given.Before(last.given) {
		return false, nil
	}
	if store.votes[poll_id] == nil {
		store.votes[poll_id] = map[types.JID]poll_vote{}
	}
	store.votes[poll_id][voter] = vote
	if store.db == nil {
		return true, nil
	}
	_, err := store.db.Exec(`INSERT INTO gowhatsapp_poll_votes (account, poll_id, voter, options, given) VALUES ($1, $2, $3, $4, $5)
		ON CONFLICT (account, poll_id, voter) DO UPDATE SET options = excluded.options, given = excluded.given`,
		store.owner, poll_id, voter.String(), strings.Join(vote.hashes, "\t"), vote.given.UnixNano())
	return true, err
}

// a poll's votes for each answer, by its hash, and how many voted; those taken back do not count
func (store *vote_store) count(poll_id types.MessageID, is_own func(types.JID) bool) (votes map[string]int, ours map[string]bool, voters int) {
	store.mutex.Lock()
	defer store.mutex.Unlock()
	votes = map[string]int{}
	ours = map[string]bool{}
	for voter, vote := range store.votes[poll_id] {
		if len(vote.hashes) > 0 {
			voters++
		}
		for _, hash := range vote.hashes {
			votes[hash]++
			if is_own(voter) {
				ours[hash] = true
			}
		}
	}
	return votes, ours, voters
}

/*
 * When a vote was given: as the voter's device says, to the millisecond, else when its message
 * was sent
 */
func vote_given(message *waE2E.PollUpdateMessage, sent time.Time) time.Time {
	if at := message.GetSenderTimestampMS(); at > 0 {
		return time.UnixMilli(at)
	}
	return sent
}

// the hashes, as WhatsApp names a poll's answers, of those answers
func option_hashes(names []string) []string {
	hashes := []string{}
	for _, hash := range whatsmeow.HashPollOptions(names) {
		hashes = append(hashes, strings.ToUpper(hex.EncodeToString(hash)))
	}
	return hashes
}

/*
 * A voter's vote in a poll, replacing any given earlier, or taking it back (no answers), kept;
 * the poll is drawn anew.
 */
func (handler *Handler) note_vote(chat types.JID, isGroup bool, voter types.JID, poll_id types.MessageID, hashes []string, given time.Time) {
	if handler.is_own(voter) && handler.client.Store.ID != nil {
		// ours by our anonymous id (@lid) too, from another device: one voter, by our number
		voter = *handler.client.Store.ID
	}
	kept, err := handler.vote_store().keep(poll_id, voter.ToNonAD(), poll_vote{hashes: hashes, given: given})
	if err != nil {
		handler.log.Errorf("Failed to keep the vote in poll %s: %v", poll_id, err)
	}
	if !kept {
		handler.log.Infof("A vote in poll %s given before the one kept, dropped.", poll_id)
		return
	}
	handler.show_poll(chat, isGroup, poll_id)
}

/*
 * The poll as pidgin_poll.c draws it: a first line of whether several answers may be chosen
 * ("1" or "0"), whether we voted, and what it says under it; then a line for each answer, its
 * number (1 for the first), its votes, their percentage, whether ours is among them, and its
 * text, all tab-separated. Empty if the poll is not known.
 */
func (handler *Handler) poll_text(poll_id types.MessageID) string {
	cached := handler.poll_by_id(poll_id)
	if cached == nil {
		return ""
	}
	pcm := GetAnyPollCreationMessage(&cached.Message)
	votes, ours, voters := handler.vote_store().count(poll_id, handler.is_own)
	multiple := "0"
	if pcm.GetSelectableOptionsCount() != 1 {
		multiple = "1"
	}
	voted := "0"
	if len(ours) > 0 {
		voted = "1"
	}
	status := "No votes yet"
	if voters == 1 {
		status = "1 voted"
	} else if voters > 1 {
		status = fmt.Sprintf("%d voted", voters)
	}
	lines := []string{fmt.Sprintf("%s\t%s\t%s", multiple, voted, status)}
	names := []string{}
	for _, option := range pcm.GetOptions() {
		names = append(names, option.GetOptionName())
	}
	for i, hash := range option_hashes(names) {
		percent := 0
		if voters > 0 {
			percent = votes[hash] * 100 / voters
		}
		chosen := "0"
		if ours[hash] {
			chosen = "1"
		}
		lines = append(lines, fmt.Sprintf("%d\t%d\t%d\t%s\t%s", i+1, votes[hash], percent, chosen, line_field(names[i])))
	}
	return strings.Join(lines, "\n")
}

/*
 * The poll as poll_text writes it, for a message written from the logs: NULL if it is not known.
 * The caller frees it.
 */
//export gowhatsapp_go_poll_text
func gowhatsapp_go_poll_text(account *PurpleAccount, id *C.char) *C.char {
	handler, ok := handlers[account]
	if !ok {
		return nil
	}
	text := handler.poll_text(types.MessageID(C.GoString(id)))
	if text == "" {
		return nil
	}
	return C.CString(text)
}

// Draws the poll under its message anew, in Pidgin's window
func (handler *Handler) show_poll(chat types.JID, isGroup bool, poll_id types.MessageID) {
	store := handler.vote_store()
	store.drawing.Lock()
	defer store.drawing.Unlock()
	if text := handler.poll_text(poll_id); text != "" {
		purple_show_poll(handler.account, chat.ToNonAD().String(), isGroup, poll_id, text, 0)
	}
}

// refused: the number of the vote of ours which was, 0 if none
func purple_show_poll(account *PurpleAccount, remoteJid string, isGroup bool, id string, text string, refused C.int) {
	cmessage := C.struct_gowhatsapp_message{
		account:    account,
		msgtype:    C.char(C.gowhatsapp_message_type_poll),
		remoteJid:  C.CString(remoteJid),
		messageId:  C.CString(id),
		text:       C.CString(text),
		isGroup:    bool_to_Cchar(isGroup),
		submission: refused,
	}
	C.gowhatsapp_process_message_bridge(cmessage)
}

/*
 * The poll with that very ID, or nil. The one drawn is voted in, or none: unlike a reference typed
 * with ?vote, its ID is never looked for in other polls' questions.
 */
func (handler *Handler) poll_by_id(id types.MessageID) *CachedMessage {
	cached := handler.lookup_cached_message_by_id(id)
	if cached == nil || GetAnyPollCreationMessage(&cached.Message) == nil {
		return nil
	}
	return cached
}

/*
 * A vote given in a poll drawn in Pidgin's window: for those answers, by their numbers (1 for
 * the first), or none, taking ours back. Sent in the background. The submission, if not 0, numbers
 * the vote, to say which one was refused.
 */
//export gowhatsapp_go_poll_vote
func gowhatsapp_go_poll_vote(account *PurpleAccount, who *C.char, isGroup C.int, poll_id *C.char, choices *C.int, count C.int, submission C.int) {
	handler, ok := handlers[account]
	if !ok {
		return
	}
	recipient, err := parseJID(C.GoString(who))
	if err != nil {
		return
	}
	numbers := []int{}
	if count > 0 {
		for _, choice := range unsafe.Slice(choices, int(count)) {
			numbers = append(numbers, int(choice))
		}
	}
	id := C.GoString(poll_id)
	go func() {
		if !handler.send_poll_vote(recipient, isGroup != 0, handler.poll_by_id(id), numbers) {
			// drawn again as it stands, over what was chosen, to choose again; or, not known any more, taken out
			store := handler.vote_store()
			store.drawing.Lock()
			defer store.drawing.Unlock()
			purple_show_poll(handler.account, recipient.ToNonAD().String(), isGroup != 0, id, handler.poll_text(id), submission)
		}
	}()
}
