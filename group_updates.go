package main

import (
	"context"
	"fmt"
	"html"
	"strings"
	"sync"
	"time"

	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
)

/*
 * Names the members of a group as the conversation shows them: we are "you".
 */
func (handler *Handler) member_names(jids []types.JID) string {
	names := make([]string, 0, len(jids))
	for _, jid := range jids {
		names = append(names, handler.member_name(jid))
	}
	switch len(names) {
	case 0:
		return ""
	case 1:
		return names[0]
	}
	return strings.Join(names[:len(names)-1], ", ") + " and " + names[len(names)-1]
}

func (handler *Handler) member_name(jid types.JID) string {
	jid = handler.lidToPn(jid, "naming a group member").ToNonAD()
	if handler.client.Store.ID != nil && jid == handler.client.Store.ID.ToNonAD() {
		return "you"
	}
	return purple_get_alias(handler.account, jid.String())
}

// whether the only member in the list is the one who made the change
func is_only(jids []types.JID, who *types.JID) bool {
	return who != nil && len(jids) == 1 && jids[0].ToNonAD() == who.ToNonAD()
}

/*
 * A group's members, name or description changed. Its conversation, if open, gets a line saying
 * so, and the group is queried again, so that its list of members is the group's as it is now.
 */
func (handler *Handler) handle_group_info(evt *events.GroupInfo) {
	sender := evt.Sender
	if evt.SenderPN != nil {
		sender = evt.SenderPN
	}
	by := "Someone"
	if sender != nil {
		by = capitalized(handler.member_name(*sender))
	}
	lines := []string{}
	if len(evt.Join) > 0 {
		if sender == nil || is_only(evt.Join, sender) {
			how := ""
			if evt.JoinReason == "invite" {
				how = " by an invite link"
			}
			lines = append(lines, fmt.Sprintf("%s joined%s.", capitalized(handler.member_names(evt.Join)), how))
		} else {
			lines = append(lines, fmt.Sprintf("%s added %s.", by, handler.member_names(evt.Join)))
		}
	}
	if len(evt.Leave) > 0 {
		if sender == nil || is_only(evt.Leave, sender) {
			lines = append(lines, fmt.Sprintf("%s left.", capitalized(handler.member_names(evt.Leave))))
		} else {
			lines = append(lines, fmt.Sprintf("%s removed %s.", by, handler.member_names(evt.Leave)))
		}
	}
	if len(evt.Promote) > 0 {
		lines = append(lines, fmt.Sprintf("%s made %s an admin.", by, handler.member_names(evt.Promote)))
	}
	if len(evt.Demote) > 0 {
		lines = append(lines, fmt.Sprintf("%s made %s no longer an admin.", by, handler.member_names(evt.Demote)))
	}
	if evt.Name != nil {
		lines = append(lines, fmt.Sprintf("%s renamed the group to „%s“.", by, evt.Name.Name))
	}
	if evt.Topic != nil {
		if evt.Topic.TopicDeleted || evt.Topic.Topic == "" {
			lines = append(lines, fmt.Sprintf("%s removed the group's description.", by))
		} else {
			lines = append(lines, fmt.Sprintf("%s changed the group's description to: %s", by, evt.Topic.Topic))
		}
	}
	if evt.Locked != nil {
		if evt.Locked.IsLocked {
			lines = append(lines, fmt.Sprintf("%s allowed only admins to edit the group's info.", by))
		} else {
			lines = append(lines, fmt.Sprintf("%s allowed all members to edit the group's info.", by))
		}
	}
	if evt.Announce != nil {
		if evt.Announce.IsAnnounce {
			lines = append(lines, fmt.Sprintf("%s allowed only admins to send messages.", by))
		} else {
			lines = append(lines, fmt.Sprintf("%s allowed all members to send messages.", by))
		}
	}
	if evt.Ephemeral != nil {
		if evt.Ephemeral.IsEphemeral && evt.Ephemeral.DisappearingTimer > 0 {
			lines = append(lines, fmt.Sprintf("%s turned on disappearing messages: new messages disappear after %s.", by, timer_text(evt.Ephemeral.DisappearingTimer)))
		} else {
			lines = append(lines, fmt.Sprintf("%s turned off disappearing messages.", by))
		}
	}
	if evt.MembershipApprovalMode != nil {
		if evt.MembershipApprovalMode.IsJoinApprovalRequired {
			lines = append(lines, fmt.Sprintf("%s required admins to approve new members.", by))
		} else {
			lines = append(lines, fmt.Sprintf("%s let new members join without admins' approval.", by))
		}
	}
	if evt.NewInviteLink != nil {
		lines = append(lines, fmt.Sprintf("%s reset the group's invite link, now %s", by, *evt.NewInviteLink))
	}
	if evt.Link != nil {
		lines = append(lines, link_text(by, "linked", evt.Link))
	}
	if evt.Unlink != nil {
		if evt.Unlink.UnlinkReason == types.GroupUnlinkReasonDelete {
			lines = append(lines, fmt.Sprintf("The community „%s“ was deleted.", evt.Unlink.Group.Name))
		} else {
			lines = append(lines, link_text(by, "unlinked", evt.Unlink))
		}
	}
	if evt.Suspended {
		lines = append(lines, "WhatsApp suspended the group.")
	}
	if evt.Unsuspended {
		lines = append(lines, "WhatsApp lifted the group's suspension.")
	}
	if evt.Delete != nil {
		deleted := "The group was deleted"
		if sender != nil {
			deleted = fmt.Sprintf("%s deleted the group", by)
		}
		if evt.Delete.DeleteReason != "" {
			deleted += fmt.Sprintf(" (reason: %s)", evt.Delete.DeleteReason)
		}
		lines = append(lines, deleted+".")
	}
	// told as they come, whatever WhatsApp sends that whatsmeow does not understand
	for _, node := range evt.UnknownChanges {
		if node != nil {
			lines = append(lines, fmt.Sprintf("%s changed the group in a way not understood here (%s).", by, node.Tag))
		}
	}
	for i := range lines {
		lines[i] = escape_text(lines[i])
	}
	if len(lines) > 0 {
		purple_display_group_update(handler.account, evt.JID.ToNonAD().String(), evt.Timestamp, strings.Join(lines, "<br>"))
	}
	if len(evt.Join) > 0 || len(evt.Leave) > 0 || evt.Name != nil {
		go handler.refresh_group(evt.JID)
	}
}

// a group linked to or unlinked from a community, or another of its groups
func link_text(by string, done string, change *types.GroupLinkChange) string {
	name := change.Group.Name
	if name == "" {
		name = change.Group.JID.String()
	}
	switch change.Type {
	case types.GroupLinkChangeTypeParent:
		if done == "linked" {
			return fmt.Sprintf("%s added the group to the community „%s“.", by, name)
		}
		return fmt.Sprintf("%s removed the group from the community „%s“.", by, name)
	case types.GroupLinkChangeTypeSub:
		if done == "linked" {
			return fmt.Sprintf("%s added the group „%s“ to the community.", by, name)
		}
		return fmt.Sprintf("%s removed the group „%s“ from the community.", by, name)
	}
	return fmt.Sprintf("%s %s the group „%s“ (%s).", by, done, name, change.Type)
}

// how long a disappearing message lasts, as the phone app offers it: in days, else in hours
func timer_text(seconds uint32) string {
	plural := func(n uint32, unit string) string {
		if n == 1 {
			return "1 " + unit
		}
		return fmt.Sprintf("%d %ss", n, unit)
	}
	switch {
	case seconds%86400 == 0:
		return plural(seconds/86400, "day")
	case seconds%3600 == 0:
		return plural(seconds/3600, "hour")
	case seconds%60 == 0:
		return plural(seconds/60, "minute")
	}
	return plural(seconds, "second")
}

// starting a sentence: "you" capitalized, names as they are
func capitalized(text string) string {
	if strings.HasPrefix(text, "you") {
		return "You" + text[len("you"):]
	}
	return text
}

/*
 * We were added to a group, or joined it: it is listed as the groups we were in already are,
 * and its conversation, if open, says so.
 */
func (handler *Handler) handle_joined_group(evt *events.JoinedGroup) {
	group := evt.GroupInfo
	group.Participants = handler.groupChatParticipantsLidToPn(group.Participants, "joined group")
	purple_update_group(handler.account, &group)
	text := "You joined the group."
	if evt.Reason == "invite" {
		text = "You joined the group by an invite link."
	} else if sender := evt.Sender; sender != nil {
		if evt.SenderPN != nil {
			sender = evt.SenderPN
		}
		text = fmt.Sprintf("%s added you to the group.", capitalized(handler.member_name(*sender)))
	}
	purple_display_group_update(handler.account, group.JID.ToNonAD().String(), time.Now(), html.EscapeString(text))
}

/*
 * The queries of each group, numbered as they start: an answer is passed on only if none to a
 * later query was, so that the members shown never go back to an earlier list.
 */
var group_refreshes = struct {
	sync.Mutex
	started   map[types.JID]uint64
	published map[types.JID]uint64
}{started: map[types.JID]uint64{}, published: map[types.JID]uint64{}}

/*
 * Queries the group anew, as joining its conversation does: its name and its members.
 * This joins no conversation, as a group known already does not when it changes.
 */
func (handler *Handler) refresh_group(jid types.JID) {
	jid = jid.ToNonAD()
	group_refreshes.Lock()
	group_refreshes.started[jid]++
	query := group_refreshes.started[jid]
	group_refreshes.Unlock()
	group, err := handler.client.GetGroupInfo(context.TODO(), jid)
	if err != nil || group == nil {
		handler.log.Warnf("Cannot get information on group %s after its update: %v", jid.String(), err)
		return
	}
	group.Participants = handler.groupChatParticipantsLidToPn(group.Participants, "group update")
	group_refreshes.Lock()
	defer group_refreshes.Unlock()
	if query < group_refreshes.published[jid] {
		// a later query's answer is shown already
		return
	}
	group_refreshes.published[jid] = query
	purple_update_group_info(handler.account, group, true)
}

// a group's picture changed or removed: its conversation, if open, says by whom, as for the rest
func (handler *Handler) handle_group_picture(evt *events.Picture) {
	if evt.JID.Server != types.GroupServer {
		return
	}
	by := "Someone"
	if !evt.Author.IsEmpty() {
		by = capitalized(handler.member_name(evt.Author))
	}
	text := fmt.Sprintf("%s changed the group's picture.", by)
	if evt.Remove {
		text = fmt.Sprintf("%s removed the group's picture.", by)
	}
	purple_display_group_update(handler.account, evt.JID.ToNonAD().String(), evt.Timestamp, html.EscapeString(text))
}
