package main

/*
#include "constants.h"
#include "bridge.h"
*/
import "C"

import (
	"fmt"
	"strings"
	"time"
	"unicode"
	"unicode/utf8"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/types"
)

/*
 * A picture a message carries of what it tells of, rather than as a file: the map of a
 * location, the preview of a link, a group's picture with an invitation to it.
 */
type embedded_picture struct {
	thumbnail []byte       // in the message, small
	cover     *media_cover // a bigger one to download, nil if there is none
	media_key []byte       // the cover's
	width     uint32       // the cover's, as the message says, 0 if it does not
	height    uint32
	target    string // what clicking it opens, if anything
}

// the picture a message carries that is not a medium of its own; nil if it has none
func find_embedded_picture(message *waE2E.Message) *embedded_picture {
	if m := message.GetLocationMessage(); m != nil && len(m.GetJPEGThumbnail()) > 0 {
		return &embedded_picture{thumbnail: m.GetJPEGThumbnail(), target: geo_target(m.GetDegreesLatitude(), m.GetDegreesLongitude())}
	}
	if m := message.GetLiveLocationMessage(); m != nil && len(m.GetJPEGThumbnail()) > 0 {
		return &embedded_picture{thumbnail: m.GetJPEGThumbnail(), target: geo_target(m.GetDegreesLatitude(), m.GetDegreesLongitude())}
	}
	if m := message.GetExtendedTextMessage(); m != nil && (len(m.GetJPEGThumbnail()) > 0 || m.GetThumbnailDirectPath() != "") {
		picture := &embedded_picture{thumbnail: m.GetJPEGThumbnail(), target: preview_target(m.GetMatchedText())}
		if m.GetThumbnailDirectPath() != "" {
			picture.cover = &media_cover{m.GetThumbnailDirectPath(), m.GetThumbnailSHA256(), m.GetThumbnailEncSHA256(), whatsmeow.MediaLinkThumbnail, "thumbnail-link"}
			picture.media_key = m.GetMediaKey()
			picture.width, picture.height = m.GetThumbnailWidth(), m.GetThumbnailHeight()
		}
		return picture
	}
	thumbnail := []byte(nil)
	switch {
	case message.GetGroupInviteMessage() != nil:
		thumbnail = message.GetGroupInviteMessage().GetJPEGThumbnail()
	case message.GetEventInviteMessage() != nil:
		thumbnail = message.GetEventInviteMessage().GetJPEGThumbnail()
	case message.GetNewsletterAdminInviteMessage() != nil:
		thumbnail = message.GetNewsletterAdminInviteMessage().GetJPEGThumbnail()
	case message.GetOrderMessage() != nil:
		thumbnail = message.GetOrderMessage().GetThumbnail()
	}
	if len(thumbnail) > 0 {
		return &embedded_picture{thumbnail: thumbnail}
	}
	return nil
}

/*
 * The address of a link's preview, which its sender chose: only one of the web is opened, and it is
 * shown before that, so none with characters that are not seen, or that turn the text around.
 */
func preview_target(address string) string {
	if strings.ContainsFunc(address, func(r rune) bool { return unicode.IsSpace(r) || unicode.In(r, unicode.C) }) || !utf8.ValidString(address) {
		return ""
	}
	lower := strings.ToLower(address)
	switch {
	case strings.HasPrefix(lower, "https://"), strings.HasPrefix(lower, "http://"):
		return address
	case address == "" || strings.Contains(lower, "://"):
		return ""
	}
	return "https://" + address // as WhatsApp matches it in a text, with no scheme
}

// a geo: URI, as Pidgin opens it: through the desktop, as a file:// link
func geo_target(latitude float64, longitude float64) string {
	return fmt.Sprintf("file://geo:%.6f,%.6f", latitude, longitude)
}

/*
 * Shows the picture a message carries, after the message, in Pidgin's window only. It is
 * shown as it came; a bigger one, where there is one, is fetched as a video's cover is.
 * Nothing is shown for a message without one.
 */
func (handler *Handler) handle_embedded_picture(message *waE2E.Message, id string, source types.MessageSource, timestamp time.Time) {
	if !pidgin_shows_media() {
		return
	}
	picture := find_embedded_picture(message)
	if picture == nil {
		return
	}
	pixels, width, height, err := thumbnail_pixels(picture.thumbnail)
	if err != nil && len(picture.thumbnail) > 0 {
		handler.log.Warnf("Picture of message %s not shown: %v", id, err)
	}
	if pixels == nil && picture.cover == nil {
		return
	}
	if pixels != nil {
		// in its own size, until the cover comes
		picture.width, picture.height = uint32(width), uint32(height)
	}
	chat := source.Chat.ToNonAD().String()
	sender := source.Sender.ToNonAD().String()
	if picture.cover != nil {
		// nothing else of it is asked for later
		handler.media.put(chat, id, &media_entry{
			sender:    sender,
			media_key: picture.media_key,
			cover:     picture.cover,
			fileless:  true,
		})
	}
	purple_handle_attachment(handler.account, chat, source.IsGroup, sender, "", id, timestamp, C.gowhatsapp_attachment_type_preview,
		picture.target, "", "", "", 0, nil, picture.width, picture.height, pixels, width, height, picture.cover != nil, nil, "")
}
