package main

/*
#include "constants.h"
#include "bridge.h"
*/
import "C"

import (
	"context"
	"errors"
	"html"
	"os"
	"path/filepath"
	"sync"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/types"
)

/*
 * A file sent by "Send File", in the background: Pidgin goes on while it is uploaded and its
 * message sent, and its transfer is ended once the message is sent, or not. Cancelled meanwhile,
 * the file is sent no more, and its message, if sent already, is deleted for everyone.
 */
type file_sending struct {
	mutex     sync.Mutex
	handler   *Handler
	recipient types.JID
	id        types.MessageID // of the message, once sent
	cancelled bool
	done      bool
	// what is shown of the file once its transfer is completed
	response *whatsmeow.SendResponse
	filename string
	data     []byte
}

var file_sendings = map[C.uintptr_t]*file_sending{}
var file_sendings_mutex sync.Mutex

// its message deleted for everyone, as one deleted from its menu
func (sending *file_sending) revoke() {
	client := sending.handler.client
	_, err := client.SendMessage(context.Background(), sending.recipient, client.BuildRevoke(sending.recipient, types.EmptyJID, sending.id))
	if err != nil {
		sending.handler.log.Warnf("Message %s of a file cancelled not deleted: %v", sending.id, err)
	} else {
		sending.handler.log.Infof("Message %s of a file cancelled deleted.", sending.id)
	}
}

//export gowhatsapp_go_send_file_start
func gowhatsapp_go_send_file_start(account *PurpleAccount, who *C.char, filename *C.char, xfer C.uintptr_t) *C.char {
	handler, ok := handlers[account]
	if !ok {
		return C.CString("Not connected.")
	}
	recipient, err := parseJID(C.GoString(who))
	if err != nil {
		return C.CString(err.Error())
	}
	path := C.GoString(filename)
	sending := &file_sending{handler: handler, recipient: recipient}
	file_sendings_mutex.Lock()
	file_sendings[xfer] = sending
	file_sendings_mutex.Unlock()
	go func() {
		data, err := os.ReadFile(path)
		sending.mutex.Lock()
		if err == nil && sending.cancelled {
			err = errors.New("Cancelled.")
		}
		sending.mutex.Unlock()
		// uploaded, it is sent only if not cancelled meanwhile
		may_send := func() bool {
			sending.mutex.Lock()
			defer sending.mutex.Unlock()
			return !sending.cancelled
		}
		var response *whatsmeow.SendResponse
		if err == nil {
			// a group's address says it is one
			response, err = handler.send_file_bytes(recipient, recipient.Server == types.GroupServer, data, filepath.Base(path), true, "", may_send)
		}
		// cancelled before this, it is deleted here; after, by the cancelling
		sending.mutex.Lock()
		sending.done = true
		if err == nil {
			sending.id = response.ID
			sending.response, sending.filename, sending.data = response, filepath.Base(path), data
		}
		revoke := err == nil && sending.cancelled
		sending.mutex.Unlock()
		if revoke {
			sending.revoke()
		}
		message := ""
		if err != nil {
			message = err.Error()
		}
		C.gowhatsapp_send_file_done(xfer, C.CString(message))
	}()
	return nil
}

/*
 * Shows a file just sent, by the message's ID, as one sent from another device is shown: its
 * picture, its link and what it is. Set where media are shown so; false if it is not shown.
 */
var show_sent_file_media func(handler *Handler, recipient types.JID, isGroup bool, id string, data []byte) bool

/*
 * A file sent shown in its conversation as a message of ours, as this device gets no echo of what
 * it sends and Pidgin echoes no file: by its name, unless shown as media are. Not with the echo
 * setting "never".
 */
func (handler *Handler) show_file_sent(recipient types.JID, isGroup bool, response *whatsmeow.SendResponse, filename string, data []byte) {
	if purple_get_string(handler.account, C.GOWHATSAPP_ECHO_OPTION, C.GOWHATSAPP_ECHO_CHOICE_ON_SUCCESS) == C.GoString(C.GOWHATSAPP_ECHO_CHOICE_NEVER) || handler.client.Store.ID == nil {
		return
	}
	if show_sent_file_media != nil && show_sent_file_media(handler, recipient, isGroup, response.ID, data) {
		return
	}
	id := response.ID
	purple_display_text_message(handler.account, recipient.ToNonAD().String(), isGroup, true, handler.client.Store.ID.ToNonAD().String(), nil, response.Timestamp, "<i>"+html.EscapeString(filename)+"</i>", &id)
}

// Cancelled by the user: its message deleted, if sent already, or not sent at all
//
//export gowhatsapp_go_send_file_cancel
func gowhatsapp_go_send_file_cancel(xfer C.uintptr_t) {
	file_sendings_mutex.Lock()
	sending, ok := file_sendings[xfer]
	file_sendings_mutex.Unlock()
	if !ok {
		return
	}
	sending.mutex.Lock()
	sending.cancelled = true
	// sent already, the goroutine past its check: deleted here
	revoke := sending.done && sending.id != ""
	sending.mutex.Unlock()
	if revoke {
		go sending.revoke()
	}
}

// Whether the file's message is sent already, its transfer not yet ended
//
//export gowhatsapp_go_send_file_sent
func gowhatsapp_go_send_file_sent(xfer C.uintptr_t) C.int {
	file_sendings_mutex.Lock()
	sending, ok := file_sendings[xfer]
	file_sendings_mutex.Unlock()
	if !ok {
		return 0
	}
	sending.mutex.Lock()
	defer sending.mutex.Unlock()
	if sending.done && sending.id != "" && !sending.cancelled {
		return 1
	}
	return 0
}

/*
 * The transfer ended, in the main loop, as a cancel is told: forgotten, and its file shown as sent
 * if it was sent and not cancelled before this.
 */
//
//export gowhatsapp_go_send_file_finish
func gowhatsapp_go_send_file_finish(xfer C.uintptr_t, shown C.int) {
	file_sendings_mutex.Lock()
	sending, ok := file_sendings[xfer]
	delete(file_sendings, xfer)
	file_sendings_mutex.Unlock()
	if !ok || shown == 0 {
		return
	}
	sending.mutex.Lock()
	response, filename, data := sending.response, sending.filename, sending.data
	sending.data = nil
	sending.mutex.Unlock()
	if response != nil {
		sending.handler.show_file_sent(sending.recipient, sending.recipient.Server == types.GroupServer, response, filename, data)
	}
}
