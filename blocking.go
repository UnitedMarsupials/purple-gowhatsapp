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
