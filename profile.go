package main

/*
#include "constants.h"
*/
import "C"
import (
	"context"
	"errors"
	"time"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/types"
	waLog "go.mau.fi/whatsmeow/util/log"
)

type ProfilePictureRequest struct {
	jid          types.JID // JID of the contact whos profile picture is being requested (as known by purple)
	picture_date string    // age of profile picture currently being displayed (may be "" in case of no picture)
	picture_id   string    // id of profile picture currently being displayed (may be "" in case of no picture)
}

func (handler *Handler) request_profile_picture(jid types.JID, picture_date string, picture_id string) {
	if purple_icons_setting(handler.account) != C.GoString(C.GOWHATSAPP_ICONS_CHOICE_NO) {
		select {
		case handler.pictureRequests <- ProfilePictureRequest{jid: jid, picture_date: picture_date, picture_id: picture_id}:
			// do nothing
		default:
			handler.log.Warnf("Unable to request profile picture: Channel is full.")
		}
	}
}

// the longest side of a contact's picture given to purple as it came; WhatsApp's are 640 by 640
const profile_picture_size = 640

// between two contacts asked about: as the account connects, all of them are, hundreds maybe
const profile_picture_pause = time.Second

// before the next, once WhatsApp finds them too many
const profile_picture_long_pause = 5 * time.Minute

/*
 * Background worker for downloading contact profile pictures
 */
func (handler *Handler) profile_picture_downloader() {
	if handler.httpClient != nil {
		// there already is a httpClient on this connection
		// do not start another downloader
		// TODO: protect against concurrent invocation
		return
	}
	log := handler.log.Sub("Profile")
	client, err := info_http_client(handler.proxy_address)
	if err != nil {
		// the error has the address, maybe with a password
		log.Warnf("The proxy's address is not to be used, no profile pictures are downloaded.")
		return
	}
	handler.httpClient = client
	emptyRequest := ProfilePictureRequest{}
	for pdr := range handler.pictureRequests {
		if pdr == emptyRequest {
			// an emptyRequest may be put into the queue to signal clean exit
			log.Infof("WhatsApp session disconnected. Profile picture downloader is shutting down.")
			return
		}
		if handler.httpClient == nil {
			log.Infof("Profile picture downloader has been removed.")
			return
		}
		if handler.client == nil || !handler.client.IsConnected() {
			// drop requests while not connected to WhatsApp
			continue
		}
		setting := purple_icons_setting(handler.account)
		if setting == C.GoString(C.GOWHATSAPP_ICONS_CHOICE_NO) {
			// chosen since they were asked for
			continue
		}
		// small previews or big original pictures
		preview := setting == C.GoString(C.GOWHATSAPP_ICONS_CHOICE_PREVIEW)
		if errors.Is(handler.update_profile_picture(pdr, preview, log), whatsmeow.ErrIQRateOverLimit) {
			time.Sleep(profile_picture_long_pause)
			// after the others, or, with too many of them, when the account connects again
			handler.request_profile_picture(pdr.jid, pdr.picture_date, pdr.picture_id)
		} else {
			time.Sleep(profile_picture_pause)
		}
	}
}

/*
 * Asks for a contact's picture, and gives it to purple if it is another than the one there, or
 * takes that away if the contact has none any more. The error is WhatsApp's answer, if one.
 */
func (handler *Handler) update_profile_picture(pdr ProfilePictureRequest, preview bool, log waLog.Logger) error {
	who := pdr.jid.ToNonAD().String()
	ppi, err := handler.client.GetProfilePictureInfo(
		context.TODO(),
		handler.pnToLid(pdr.jid, "requesting profile picture"), &whatsmeow.GetProfilePictureParams{
			Preview:     preview,
			ExistingID:  pdr.picture_id,
			IsCommunity: false, // TODO: find out if we do or do not want this
		},
	)
	if errors.Is(err, whatsmeow.ErrProfilePictureNotSet) || errors.Is(err, whatsmeow.ErrProfilePictureUnauthorized) {
		// taken away, or hidden from us: not shown any more, as on the phone
		purple_set_profile_picture(handler.account, who, nil, "", "")
		return err
	}
	if err != nil || ppi == nil || ppi.URL == "" {
		// no (updated) picture available for this contact
		return err
	}
	data, picture_date, err := download_picture(handler.httpClient, ppi.URL, pdr.picture_date)
	if err != nil {
		log.Warnf("Error downloading profile picture for %s: %v", who, err)
		if errors.Is(err, picture_too_long) {
			purple_withhold_profile_picture(handler.account, who, err.Error())
		}
		return nil
	}
	if data == nil {
		return nil // not modified
	}
	picture, withheld := inspected_picture(data, profile_picture_size)
	if picture == nil {
		log.Warnf("The profile picture of %s is not shown: %s.", who, withheld)
		purple_withhold_profile_picture(handler.account, who, withheld)
		return nil
	}
	purple_set_profile_picture(handler.account, who, picture, picture_date, ppi.ID)
	return nil
}

func (handler *Handler) lidToPn(jid types.JID, application_context string) types.JID {
	// our own, which the store of mappings need not have (as after linking the device anew)
	if own := handler.client.Store; jid.Server == types.HiddenUserServer && own.ID != nil && !own.LID.IsEmpty() && jid.User == own.LID.User {
		return own.ID.ToNonAD()
	}
	if jid.Server == types.HiddenUserServer {
		pnJid, err := handler.client.Store.LIDs.GetPNForLID(context.TODO(), jid)
		if err == nil {
			//handler.log.Infof("Looked up LID \"%s\" -> \"%s\" for %s.", jid.ToNonAD().String(), pnJid.ToNonAD().String(), application_context)
			if !pnJid.IsEmpty() {
				jid = pnJid
			}
		} else {
			handler.log.Warnf("Error while looking up LID \"%s\" for %s: %v", jid.ToNonAD().String(), application_context, err)
		}
	}
	return jid
}

/*
 * Counterpart to lidToPn. Use this for addressing individual contacts in requests to WhatsApp servers.
 *
 * Purple knows contacts by their phone number ID, but WhatsApp servers appear to prefer the ID from
 * the hidden user server (LID), notably for presence subscriptions.
 * In case the LID is not known (yet), the phone number ID is returned as a fallback.
 * IDs of groups, channels etc. are returned unmodified.
 */
func (handler *Handler) pnToLid(jid types.JID, application_context string) types.JID {
	if jid.Server == types.DefaultUserServer {
		lid, err := handler.client.Store.LIDs.GetLIDForPN(context.TODO(), jid)
		if err != nil {
			handler.log.Warnf("Error while looking up LID for \"%s\" for %s: %v", jid.ToNonAD().String(), application_context, err)
		} else if lid.IsEmpty() {
			handler.log.Infof("No LID known for \"%s\" for %s. Falling back to phone number.", jid.ToNonAD().String(), application_context)
		} else {
			jid = lid
		}
	}
	return jid
}

func (handler *Handler) groupChatParticipantsLidToPn(participants []types.GroupParticipant, application_context string) []types.GroupParticipant {
	for pi, participant := range participants {
		jid := handler.lidToPn(participant.JID, application_context)
		if jid.Server == types.HiddenUserServer && !participant.PhoneNumber.IsEmpty() {
			// when the group chat participant is anonymized, we sometimes still get their actual JID in the PhoneNumber field
			jid = participant.PhoneNumber
		}
		participants[pi].JID = jid
	}
	return participants
}
