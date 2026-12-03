package main

/*
#include "constants.h"
*/
import "C"

import (
	"context"

	"go.mau.fi/whatsmeow/types/events"
)

/*
 * Blocking contacts, with libpurple's own "Block" and "Unblock" (prpl add_deny and rem_deny), as
 * tdlib-purple has a member's or a stranger's menu block them: purple's list of those blocked
 * follows WhatsApp's, as it is on connecting and as it changes, on any device.
 */

// Purple's list of those blocked is WhatsApp's from now on
func (handler *Handler) sync_blocklist() {
	blocklist, err := handler.client.GetBlocklist(context.TODO(), "")
	if err != nil || blocklist == nil {
		handler.log.Warnf("Cannot get the list of those blocked: %v", err)
		return
	}
	jids := make([]string, 0, len(blocklist.Items))
	for _, item := range blocklist.Items {
		jid := item.PN
		if jid.IsEmpty() {
			jid = handler.lidToPn(item.LID, "blocklist")
		}
		jids = append(jids, jid.ToNonAD().String())
	}
	purple_set_blocklist(handler.account, jids)
}

func (handler *Handler) handle_blocklist(evt *events.Blocklist) {
	if evt.Action == events.BlocklistActionModify || len(evt.Changes) == 0 {
		// the whole list is to be asked for again
		go handler.sync_blocklist()
		return
	}
	for _, change := range evt.Changes {
		jid := handler.lidToPn(change.JID, "blocklist change").ToNonAD().String()
		purple_set_blocked(handler.account, jid, change.Action == events.BlocklistChangeActionBlock)
	}
}

//export gowhatsapp_go_block
func gowhatsapp_go_block(account *PurpleAccount, who *C.char, block C.int) {
	handler, ok := handlers[account]
	if !ok {
		return
	}
	name := C.GoString(who)
	go func() {
		jid, err := parseJID(name)
		if err == nil {
			action := events.BlocklistChangeActionUnblock
			if block != 0 {
				action = events.BlocklistChangeActionBlock
			}
			_, err = handler.client.UpdateBlocklist(context.TODO(), jid.ToNonAD(), action, "")
		}
		if err != nil {
			verb := "unblock"
			if block != 0 {
				verb = "block"
			}
			// told in the log, not in a conversation of the contact's, which it would open; purple's
			// list, changed by libpurple already, is WhatsApp's again
			handler.log.Warnf("Unable to %s %s: %v", verb, name, err)
			handler.sync_blocklist()
		}
	}()
}

/*
 * Who sent a message, for its menu in Pidgin's window to block or unblock them, as tdlib-purple's
 * menu of a message does: their JID, or NULL if the message is ours or not in the cache. The caller
 * frees it.
 */
//export gowhatsapp_go_message_sender
func gowhatsapp_go_message_sender(account *PurpleAccount, chat *C.char, id *C.char) *C.char {
	handler, ok := handlers[account]
	if !ok {
		return nil
	}
	jid, err := parseJID(C.GoString(chat))
	cached_message := handler.lookup_cached_message_by_id(C.GoString(id))
	if err != nil || cached_message == nil || cached_message.Source.IsFromMe || cached_message.Chat.ToNonAD() != jid.ToNonAD() {
		return nil
	}
	return C.CString(cached_message.Sender.ToNonAD().String())
}
