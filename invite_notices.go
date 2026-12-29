package main

import (
	"context"
	"fmt"
	"html"
	"net/url"
	"regexp"
	"strings"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/types"
)

// a group's invitation link, as WhatsApp writes it
var invite_link = regexp.MustCompile(`https?://chat\.whatsapp\.com/(?:invite/)?([0-9A-Za-z]{10,})`)

// the longest description told of a group, in characters
const invite_description_most = 100

// the texts of a message that may have links: its text, or a picture's, video's or document's caption
func message_texts(message *waE2E.Message) []string {
	return []string{
		message.GetConversation(),
		message.GetExtendedTextMessage().GetText(),
		message.GetImageMessage().GetCaption(),
		message.GetVideoMessage().GetCaption(),
		message.GetDocumentMessage().GetCaption(),
	}
}

// whether the user is among the group's members, by number or by LID
func (handler *Handler) is_member(group *types.GroupInfo) bool {
	me := handler.client.Store.ID
	lid := handler.client.Store.GetLID()
	for _, member := range group.Participants {
		for _, jid := range []types.JID{member.JID, member.PhoneNumber, member.LID} {
			if (me != nil && jid.User == me.User && jid.Server == me.Server) || (!lid.IsEmpty() && jid.User == lid.User && jid.Server == lid.Server) {
				return true
			}
		}
	}
	return false
}

/*
 * The notice telling of an invitation, after its message: who invites to which group, with its
 * description and number of members, and "Accept" (or "Ask to join", if the group's admins approve
 * those joining), a link that joins it; or that the user is a member already. Not logged, as
 * system notices are not.
 */
func (handler *Handler) tell_invitation(info types.MessageInfo, group *types.GroupInfo, accept string) {
	what := "Invitation to join %s"
	if !info.MessageSource.IsFromMe {
		sender := purple_get_alias(handler.account, handler.lidToPn(info.MessageSource.Sender, "invitation").ToNonAD().String())
		if sender == "" {
			sender = info.PushName
		}
		what = html.EscapeString(sender) + " invites you to join %s"
	}
	notice := fmt.Sprintf(what, "<b>"+html.EscapeString(group.Name)+"</b>")
	about := []string{}
	if description := strings.TrimSpace(strings.SplitN(group.Topic, "\n", 2)[0]); description != "" {
		if runes := []rune(description); len(runes) > invite_description_most {
			description = string(runes[:invite_description_most]) + "…"
		}
		about = append(about, html.EscapeString(description))
	}
	members := group.ParticipantCount
	if members == 0 {
		members = len(group.Participants)
	}
	if members > 0 {
		about = append(about, fmt.Sprintf("%d members", members))
	}
	if len(about) > 0 {
		notice += " (" + strings.Join(about, ", ") + ")"
	}
	notice += "."
	if handler.is_member(group) {
		notice += " You are a member already."
	} else {
		label := "Accept"
		if group.GroupMembershipApprovalMode.IsJoinApprovalRequired {
			label = "Ask to join"
		}
		notice += ` <a href="` + html.EscapeString(accept) + `">` + label + `</a>`
	}
	purple_display_system_message(handler.account, info.MessageSource.Chat.ToNonAD().String(), info.MessageSource.IsGroup, notice)
}

/*
 * Each invitation of a message, by a link in its text or as WhatsApp's own invitation, told after
 * it, as its group is looked up, in the background: the message itself stays as it is.
 */
func (handler *Handler) expand_invitations(message *waE2E.Message, info types.MessageInfo) {
	codes := []string{}
	seen := map[string]bool{}
	for _, text := range message_texts(message) {
		for _, match := range invite_link.FindAllStringSubmatch(text, -1) {
			if !seen[match[1]] {
				seen[match[1]] = true
				codes = append(codes, match[1])
			}
		}
	}
	invitation := message.GetGroupInviteMessage()
	if len(codes) == 0 && invitation == nil {
		return
	}
	go func() {
		for _, code := range codes {
			group, err := handler.client.GetGroupInfoFromLink(context.TODO(), code)
			if err != nil || group == nil {
				handler.log.Infof("Could not look up the group invited to by %s: %v", code, err)
				continue
			}
			handler.tell_invitation(info, group, "whatsapp://chat?code="+url.QueryEscape(code)+"&join=1")
		}
		if invitation != nil {
			jid, err := types.ParseJID(invitation.GetGroupJID())
			if err != nil {
				return
			}
			inviter := info.MessageSource.Sender.ToNonAD()
			group, err := handler.client.GetGroupInfoFromInvite(context.TODO(), jid, inviter, invitation.GetInviteCode(), invitation.GetInviteExpiration())
			if err != nil || group == nil {
				// as the invitation itself says, if it cannot be looked up
				group = &types.GroupInfo{JID: jid}
				group.Name = invitation.GetGroupName()
			}
			accept := fmt.Sprintf("whatsapp://invite?group=%s&inviter=%s&code=%s&expiration=%d", url.QueryEscape(jid.String()), url.QueryEscape(inviter.String()),
				url.QueryEscape(invitation.GetInviteCode()), invitation.GetInviteExpiration())
			handler.tell_invitation(info, group, accept)
		}
	}()
}
