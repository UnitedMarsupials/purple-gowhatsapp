package main

/*
#include "constants.h"
#include "bridge.h"
*/
import "C"

import (
	"context"
	"fmt"
	"strings"
	"unsafe"

	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
)

/*
 * Sends a poll made in Pidgin's poll window (see pidgin_poll_window.c): its question and
 * answers, and whether several of them may be chosen.
 * Returns why it cannot be sent, which the window shows, keeping the draft; or NULL once
 * it is on its way. Sending it can still fail, which is then said in its conversation, with
 * the poll itself, as the window is gone by then.
 * The caller frees what is returned.
 */
//export gowhatsapp_go_send_poll
func gowhatsapp_go_send_poll(account *PurpleAccount, who *C.char, question *C.char, options **C.char, count C.int, multiple C.int) *C.char {
	handler, ok := handlers[account]
	if !ok || handler.client == nil || !handler.client.IsLoggedIn() {
		return C.CString("The account is not connected.")
	}
	recipient, err := parseJID(C.GoString(who))
	if err != nil {
		return C.CString(fmt.Sprintf("Cannot send to %s: %v", C.GoString(who), err))
	}
	answers := make([]string, 0, int(count))
	for _, option := range unsafe.Slice(options, int(count)) {
		answers = append(answers, C.GoString(option))
	}
	// none but one, or as many as there are answers
	selectable := 1
	if multiple != 0 {
		selectable = 0
	}
	go handler.send_poll(recipient, C.GoString(question), answers, selectable)
	return nil
}

func unsent_poll_text(question string, answers []string, err error) string {
	return escape_text(fmt.Sprintf("The poll could not be sent: %v\n%s\n- %s", err, question, strings.Join(answers, "\n- ")))
}

func (handler *Handler) send_poll(recipient types.JID, question string, answers []string, selectable int) {
	isGroup := recipient.Server == types.GroupServer
	content := handler.client.BuildPollCreation(question, answers, selectable)
	response, err := handler.client.SendMessage(context.Background(), recipient, content)
	if err != nil {
		purple_display_system_message(handler.account, recipient.ToNonAD().String(), isGroup, unsent_poll_text(question, answers, err))
		return
	}
	// this device gets no echo of what it sends: shown as one sent from another of our devices is, unless never
	setting := purple_get_string(handler.account, C.GOWHATSAPP_ECHO_OPTION, C.GOWHATSAPP_ECHO_CHOICE_ON_SUCCESS)
	// ours by our number, as send_message.go has it: the response may name our LID, which libpurple would not take for us
	own := response.Sender
	if handler.client.Store.ID != nil {
		own = handler.client.Store.ID.ToNonAD()
	}
	source := types.MessageSource{Chat: recipient, Sender: own, IsFromMe: true, IsGroup: isGroup}
	if setting == C.GoString(C.GOWHATSAPP_ECHO_CHOICE_NEVER) {
		handler.add_to_cache(content, response.ID, recipient, own, source, response.Timestamp)
		return
	}
	info := types.MessageInfo{MessageSource: source, ID: response.ID, Timestamp: response.Timestamp}
	handler.handle_message(content, info, &events.Message{Info: info, Message: content})
}
