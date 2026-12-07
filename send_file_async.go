package main

/*
#include "bridge.h"
*/
import "C"

import (
	"context"
	"errors"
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
		var response *whatsmeow.SendResponse
		if err == nil {
			// a group's address says it is one
			response, err = handler.send_file_bytes(recipient, recipient.Server == types.GroupServer, data, filepath.Base(path), true, "")
		}
		// cancelled before this, it is deleted here; after, by the cancelling
		sending.mutex.Lock()
		sending.done = true
		if err == nil {
			sending.id = response.ID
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

// The transfer ended: forgotten
//
//export gowhatsapp_go_send_file_forget
func gowhatsapp_go_send_file_forget(xfer C.uintptr_t) {
	file_sendings_mutex.Lock()
	delete(file_sendings, xfer)
	file_sendings_mutex.Unlock()
}
