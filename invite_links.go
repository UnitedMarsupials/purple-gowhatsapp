package main

/*
#include "constants.h"
#include "bridge.h"
*/
import "C"

import (
	"context"
	"fmt"
)

/*
 * A group's invite link, whatsapp://chat?code=..., followed: the group is looked up, and joined
 * once the user agrees, as the phone app asks too.
 */
//export gowhatsapp_go_follow_invite
func gowhatsapp_go_follow_invite(account *PurpleAccount, code *C.char) {
	handler, ok := handlers[account]
	if !ok {
		return
	}
	invite := C.GoString(code)
	go func() {
		group, err := handler.client.GetGroupInfoFromLink(context.TODO(), invite)
		if err != nil || group == nil {
			purple_invite(handler.account, 2, "", "", fmt.Sprintf("The invitation cannot be looked up: %v", err))
			return
		}
		purple_invite(handler.account, 0, group.JID.ToNonAD().String(), group.Name, invite)
	}()
}

//export gowhatsapp_go_join_invite
func gowhatsapp_go_join_invite(account *PurpleAccount, code *C.char) {
	handler, ok := handlers[account]
	if !ok {
		return
	}
	invite := C.GoString(code)
	go func() {
		jid, err := handler.client.JoinGroupWithLink(context.TODO(), invite)
		if err != nil {
			purple_invite(handler.account, 2, "", "", fmt.Sprintf("The group cannot be joined: %v", err))
			return
		}
		name := ""
		if group, err := handler.client.GetGroupInfo(context.TODO(), jid); err == nil && group != nil {
			group.Participants = handler.groupChatParticipantsLidToPn(group.Participants, "group joined by a link")
			purple_update_group(handler.account, group)
			name = group.Name
		}
		purple_invite(handler.account, 1, jid.ToNonAD().String(), name, "")
	}()
}

/*
 * An invitation's progress, for purple: looked up (0), asking to join the group; joined (1), its
 * conversation entered; or failed (2), the text saying why.
 */
func purple_invite(account *PurpleAccount, stage int, remoteJid string, name string, text string) {
	cmessage := C.struct_gowhatsapp_message{
		account: account,
		msgtype: C.char(C.gowhatsapp_message_type_invite),
		subtype: C.char(stage),
		text:    C.CString(text),
	}
	if remoteJid != "" {
		cmessage.remoteJid = C.CString(remoteJid)
	}
	if name != "" {
		cmessage.name = C.CString(name)
	}
	C.gowhatsapp_process_message_bridge(cmessage)
}
