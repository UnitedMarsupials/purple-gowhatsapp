package main

import (
	"fmt"
	"time"

	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
)

/*
 * A temporary ban with its reason, and the time it ends: the text stays with the account for as
 * long as it is offline, so "in 24 hours" would soon be wrong.
 */
func ban_text(ban *events.TemporaryBan) string {
	return ban_text_at(ban, time.Now())
}

func ban_text_at(ban *events.TemporaryBan, now time.Time) string {
	text := fmt.Sprintf("WhatsApp has banned this account temporarily (%s).", ban.Code)
	if ban.Expire > 0 {
		text += now.Add(ban.Expire).Format(" The ban ends on Mon, 2 Jan 2006, at 15:04.")
	}
	return text
}

/*
 * Whether a changed identity is that of a contact's phone. Those of their other devices, linked to
 * it, change with every linking, which the phone does not tell of; nor are our own told of.
 */
func is_new_phone(changed types.JID, own types.JID, own_lid types.JID) bool {
	return changed.Device == 0 && !is_same_user(changed, own) && !is_same_user(changed, own_lid)
}

func is_same_user(a types.JID, b types.JID) bool {
	return a.User == b.User && a.Server == b.Server
}

/*
 * Whether a call was answered or declined on another of our devices: a call of somebody else's, to
 * us alone, and not by another one called. Such an event comes from the caller or from ourselves.
 */
func is_taken_elsewhere(from types.JID, creator types.JID, group types.JID, own types.JID) bool {
	if !group.IsEmpty() || is_same_user(creator, own) {
		return false
	}
	return is_same_user(from, creator) || is_same_user(from, own)
}

/*
 * The conversations a contact may have: by the address known now, and by the one an event gives. A
 * conversation begun before a LID's number was known keeps the LID.
 */
func notice_conversations(known types.JID, given types.JID) []string {
	conversations := []string{known.ToNonAD().String()}
	if !is_same_user(known, given) {
		conversations = append(conversations, given.ToNonAD().String())
	}
	return conversations
}

func (handler *Handler) display_notice(known types.JID, given types.JID, text string) {
	for _, conversation := range notice_conversations(known, given) {
		purple_display_notice_if_open(handler.account, conversation, text)
	}
}

/*
 * A call to us answered or declined on another of our devices, told where its offer was, if that
 * conversation is open.
 */
func (handler *Handler) call_taken_elsewhere(call types.BasicCallMeta, how string) {
	own := handler.client.Store.GetJID()
	from := handler.lidToPn(call.From, "handling call "+how)
	creator := handler.lidToPn(call.CallCreator, "handling call "+how)
	if is_taken_elsewhere(from, creator, call.GroupJID, own) {
		handler.display_notice(creator, call.CallCreator, "The call was "+how+" on another device.")
	}
}

/*
 * A contact's new phone, or WhatsApp installed anew, told as the phone tells it.
 */
func (handler *Handler) handle_identity_change(evt *events.IdentityChange) {
	store := handler.client.Store
	contact := handler.lidToPn(evt.JID, "handling identity change")
	if is_new_phone(contact, store.GetJID(), store.GetLID()) {
		handler.display_notice(contact, evt.JID, "Your security code with this contact changed: they may have reinstalled WhatsApp or changed phones.")
	}
}
