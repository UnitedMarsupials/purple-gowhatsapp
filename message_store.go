package main

/*
#include "bridge.h"
*/
import "C"

import (
	"database/sql"
	"encoding/base64"
	"encoding/json"
	"io"
	"os"
	"strings"
	"sync"
	"time"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/types"
	"google.golang.org/protobuf/proto"
)

/*
 * The messages heard, kept in the plug-in's database (as the reactions are), for what is done with
 * them later: replies, reactions, edits, deletions, forwards, poll votes. Kept is only what Pidgin's
 * logs lack: the message's parts with their text taken out (media keys and paths, quoted context,
 * poll options), where it came from, and where in Pidgin's log its line is, the text read back
 * from there when wanted. One row per message:
 *
 *   gowhatsapp_messages(account, message_id, chat, sender, source, sent, parts, log_path, log_end,
 *                       log_edit, deleted)
 *
 * source the whatsmeow MessageSource (JSON), parts the message without its text (protobuf, in
 * base64, as SQLite and PostgreSQL name binary columns differently), log_end where the line ends
 * in the log, log_edit whether it is an edit's notice, which has the new text, deleted whether
 * deleted, for everyone (1) or for us (2): no more to be acted on.
 *
 * The messages since the account came on are kept in memory too (the message cache), with their
 * text, as before; one not there is read from here.
 */
const messages_schema = `CREATE TABLE IF NOT EXISTS gowhatsapp_messages (
	account    TEXT NOT NULL,
	message_id TEXT NOT NULL,
	chat       TEXT NOT NULL DEFAULT '',
	sender     TEXT NOT NULL DEFAULT '',
	source     TEXT NOT NULL DEFAULT '',
	sent       BIGINT NOT NULL DEFAULT 0,
	parts      TEXT NOT NULL DEFAULT '',
	log_path   TEXT NOT NULL DEFAULT '',
	log_end    BIGINT NOT NULL DEFAULT 0,
	log_edit   INTEGER NOT NULL DEFAULT 0,
	deleted    INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY (account, message_id)
)`

type message_db struct {
	db    *sql.DB
	owner string
}

var message_dbs = struct {
	sync.Mutex
	stores map[*PurpleAccount]*message_db
}{stores: map[*PurpleAccount]*message_db{}}

func (handler *Handler) message_db() *message_db {
	message_dbs.Lock()
	defer message_dbs.Unlock()
	return message_dbs.stores[handler.account]
}

/*
 * Opens the store as the account logs in, making its table where there is none yet. The cache an
 * earlier version wrote to a file whole, as the account went offline, is read in once, and renamed.
 */
func (handler *Handler) open_message_store(db *sql.DB, old_file string) {
	if _, err := db.Exec(messages_schema); err != nil {
		handler.log.Errorf("Failed to make the table of messages: %v", err)
		return
	}
	message_dbs.Lock()
	message_dbs.stores[handler.account] = &message_db{db: db, owner: handler.username}
	message_dbs.Unlock()
	if _, err := os.Stat(old_file); err == nil {
		handler.LoadCachedMessages(old_file)
		for i := range handler.cachedMessages {
			cached := &handler.cachedMessages[i]
			handler.store_message(&cached.Message, cached.ID, cached.Chat, cached.Sender, cached.Source, cached.Timestamp)
		}
		os.Rename(old_file, old_file+".imported")
		handler.log.Infof("Read %d cached messages from %s into the database.", len(handler.cachedMessages), old_file)
	}
}

// the message without its text, which Pidgin's log has
func without_text(message *waE2E.Message) *waE2E.Message {
	parts := proto.Clone(message).(*waE2E.Message)
	parts.Conversation = nil
	if etm := parts.GetExtendedTextMessage(); etm != nil {
		etm.Text = nil
	}
	if image := parts.GetImageMessage(); image != nil {
		image.Caption = nil
	}
	if video := parts.GetVideoMessage(); video != nil {
		video.Caption = nil
	}
	if document := parts.GetDocumentMessage(); document != nil {
		document.Caption = nil
	}
	return parts
}

// the text put back into the message's parts, where the message has it
func with_text(parts *waE2E.Message, text string) {
	switch {
	case parts.GetExtendedTextMessage() != nil:
		parts.ExtendedTextMessage.Text = proto.String(text)
	case parts.GetImageMessage() != nil:
		parts.ImageMessage.Caption = proto.String(text)
	case parts.GetVideoMessage() != nil:
		parts.VideoMessage.Caption = proto.String(text)
	case parts.GetDocumentMessage() != nil:
		parts.DocumentMessage.Caption = proto.String(text)
	case parts.GetAudioMessage() != nil, parts.GetStickerMessage() != nil, parts.GetPtvMessage() != nil, GetAnyPollCreationMessage(parts) != nil:
		// no text of its own
	default:
		parts.Conversation = proto.String(text)
	}
}

// keeps a message heard or sent, its log pointer, if already set, left as it is
func (handler *Handler) store_message(message *waE2E.Message, id types.MessageID, chat types.JID, sender types.JID, source types.MessageSource, timestamp time.Time) {
	store := handler.message_db()
	if store == nil || message == nil {
		return
	}
	data, err := proto.Marshal(without_text(message))
	if err != nil {
		return
	}
	source_json, _ := json.Marshal(source)
	_, err = store.db.Exec(`INSERT INTO gowhatsapp_messages (account, message_id, chat, sender, source, sent, parts) VALUES ($1, $2, $3, $4, $5, $6, $7)
		ON CONFLICT (account, message_id) DO UPDATE SET chat = excluded.chat, sender = excluded.sender, source = excluded.source, sent = excluded.sent, parts = excluded.parts`,
		store.owner, id, chat.String(), sender.String(), string(source_json), timestamp.Unix(), base64.StdEncoding.EncodeToString(data))
	if err != nil {
		handler.log.Errorf("Failed to keep message %s: %v", id, err)
	}
}

// how a message was deleted, as the store keeps it
const (
	not_deleted         = 0
	deleted_for_all     = 1
	deleted_for_me_only = 2
)

// a message deleted for everyone: kept as deleted, its parts gone
func (handler *Handler) store_deleted(id types.MessageID) {
	handler.store_deletion(id, deleted_for_all)
}

func (handler *Handler) store_deletion(id types.MessageID, how int) {
	if store := handler.message_db(); store != nil {
		store.db.Exec(`UPDATE gowhatsapp_messages SET deleted = $3, parts = '' WHERE account = $1 AND message_id = $2`, store.owner, id, how)
	}
}

/*
 * Whether a message was deleted, as the conversation filled from the logs shows it again: 1 for
 * everyone (struck out, or taken out), 2 for us only (taken out), 0 if not, or not known.
 */
//export gowhatsapp_go_message_deleted
func gowhatsapp_go_message_deleted(account *PurpleAccount, id *C.char) C.int {
	handler, ok := handlers[account]
	if !ok {
		return not_deleted
	}
	store := handler.message_db()
	if store == nil {
		return not_deleted
	}
	deleted := not_deleted
	store.db.QueryRow(`SELECT deleted FROM gowhatsapp_messages WHERE account = $1 AND message_id = $2`, store.owner, C.GoString(id)).Scan(&deleted)
	return C.int(deleted)
}

// a chat cleared or deleted: its messages are gone
func (handler *Handler) store_cleared(chat types.JID) {
	if store := handler.message_db(); store != nil {
		store.db.Exec(`DELETE FROM gowhatsapp_messages WHERE account = $1 AND chat = $2`, store.owner, chat.ToNonAD().String())
	}
}

/*
 * Where a message's line is in Pidgin's log: told by the C part as the line is written, the end of
 * the log file then where the line ends; an edit's notice, with the new text, takes the place of
 * the line before it.
 */
//export gowhatsapp_go_message_logged
func gowhatsapp_go_message_logged(account *PurpleAccount, id *C.char, path *C.char, end C.long, edit C.int) {
	handler, ok := handlers[account]
	if !ok {
		return
	}
	store := handler.message_db()
	if store == nil {
		return
	}
	_, err := store.db.Exec(`INSERT INTO gowhatsapp_messages (account, message_id, log_path, log_end, log_edit) VALUES ($1, $2, $3, $4, $5)
		ON CONFLICT (account, message_id) DO UPDATE SET log_path = excluded.log_path, log_end = excluded.log_end, log_edit = excluded.log_edit`,
		store.owner, C.GoString(id), C.GoString(path), int64(end), int(edit))
	if err != nil {
		handler.log.Errorf("Failed to keep where message %s is logged: %v", C.GoString(id), err)
	}
}

const log_marker_start = "<!--gowhatsapp-message "
const edit_marker_start = "<!--gowhatsapp-edit "
const text_marker = "<!--gowhatsapp-text-->"
const log_header_end = "</b></span> "

/*
 * The text of a message, as Pidgin's log has its line (or its latest edit's notice), in WhatsApp's
 * marks: "" if the log has it no more.
 */
func logged_text(path string, end int64, edit bool, id string) string {
	file, err := os.Open(path)
	if err != nil {
		return ""
	}
	defer file.Close()
	const most = 256 * 1024 // no line is longer
	start := end - most
	if start < 0 {
		start = 0
	}
	buffer := make([]byte, end-start)
	if _, err := file.ReadAt(buffer, start); err != nil && err != io.EOF {
		return ""
	}
	content := strings.TrimRight(string(buffer), "\r\n")
	line := content[strings.LastIndex(content, "\n")+1:]
	var html string
	if edit {
		from := strings.Index(line, text_marker)
		to := strings.Index(line, edit_marker_start+id+"-->")
		if from < 0 || to < from {
			return ""
		}
		html = line[from+len(text_marker) : to]
	} else {
		to := strings.Index(line, log_marker_start+id+"-->")
		if to < 0 {
			return ""
		}
		html = line[:to]
		// a medium's caption follows its link
		if link := strings.LastIndex(html, "</a>"); link >= 0 && strings.Contains(html, "href=\"whatsmeow://") {
			html = strings.TrimPrefix(strings.TrimPrefix(html[link+len("</a>"):], "<br>"), "<br/>")
		} else if header := strings.Index(html, log_header_end); header >= 0 {
			html = html[header+len(log_header_end):]
		}
	}
	text, _, _ := decompose_html(html)
	return text
}

// a message not in memory, from the store: with its text from the log; nil if not kept, or deleted
func (handler *Handler) stored_message(id string) *CachedMessage {
	store := handler.message_db()
	if store == nil || id == "" {
		return nil
	}
	var chat, sender, source, parts, log_path string
	var sent, log_end int64
	var log_edit, deleted int
	err := store.db.QueryRow(`SELECT chat, sender, source, sent, parts, log_path, log_end, log_edit, deleted FROM gowhatsapp_messages WHERE account = $1 AND message_id = $2`,
		store.owner, id).Scan(&chat, &sender, &source, &sent, &parts, &log_path, &log_end, &log_edit, &deleted)
	// a row with no chat has only where the log has it: never stored whole
	if err != nil || deleted != 0 || chat == "" {
		return nil
	}
	data, err := base64.StdEncoding.DecodeString(parts)
	if err != nil {
		return nil
	}
	cached := &CachedMessage{ID: id, Timestamp: time.Unix(sent, 0)}
	if err := proto.Unmarshal(data, &cached.Message); err != nil {
		return nil
	}
	cached.Chat, _ = types.ParseJID(chat)
	cached.Sender, _ = types.ParseJID(sender)
	json.Unmarshal([]byte(source), &cached.Source)
	if log_path != "" {
		if text := logged_text(log_path, log_end, log_edit != 0, id); text != "" {
			with_text(&cached.Message, text)
		}
	}
	return cached
}

/*
 * Done on another device (the phone): a message deleted for us, a chat cleared or deleted. Taken
 * out of the conversation, or the conversation emptied or closed, with a notice in its log; the
 * store forgets them. Actions replayed by a full sync, as when linking, are of the past: let be.
 */
func (handler *Handler) handle_delete_for_me(chat types.JID, id types.MessageID) {
	handler.forget_cached_message(id)
	handler.store_deletion(id, deleted_for_me_only)
	purple_chat_action(handler.account, handler.lidToPn(chat, "deleted for me").ToNonAD(), id, C.gowhatsapp_chat_action_delete_for_me)
}

func (handler *Handler) handle_clear_chat(chat types.JID, deleted bool) {
	chat = handler.lidToPn(chat, "cleared").ToNonAD()
	handler.store_cleared(chat)
	var action C.int = C.gowhatsapp_chat_action_clear
	if deleted {
		action = C.gowhatsapp_chat_action_delete
	}
	purple_chat_action(handler.account, chat, "", action)
}

func purple_chat_action(account *PurpleAccount, chat types.JID, id string, action C.int) {
	cmessage := C.struct_gowhatsapp_message{
		account:   account,
		msgtype:   C.char(C.gowhatsapp_message_type_chat_action),
		subtype:   C.char(action),
		remoteJid: C.CString(chat.String()),
		messageId: C.CString(id),
		isGroup:   bool_to_Cchar(chat.Server == types.GroupServer),
	}
	C.gowhatsapp_process_message_bridge(cmessage)
}
