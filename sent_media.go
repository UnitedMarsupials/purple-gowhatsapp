package main

import (
	"crypto/sha256"
	"encoding/hex"
	"path/filepath"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"go.mau.fi/whatsmeow/types"
)

func init() {
	show_sent_file = func(handler *Handler, recipient types.JID, isGroup bool, id string, data []byte) bool {
		cached := handler.lookup_cached_message_by_id(id)
		cache := downloaded_media.cache
		if cached == nil || cache == "" || handler.client.Store.ID == nil {
			return false
		}
		message := &waE2E.Message{
			ImageMessage:    cached.Message.GetImageMessage(),
			VideoMessage:    cached.Message.GetVideoMessage(),
			AudioMessage:    cached.Message.GetAudioMessage(),
			DocumentMessage: cached.Message.GetDocumentMessage(),
			StickerMessage:  cached.Message.GetStickerMessage(),
		}
		var name, mimetype string
		switch {
		case message.ImageMessage != nil:
			mimetype = message.ImageMessage.GetMimetype()
			name = media_file_name("IMG", message.ImageMessage.GetCaption(), id, cached.Timestamp)
		case message.VideoMessage != nil:
			mimetype = message.VideoMessage.GetMimetype()
			name = media_file_name("VID", message.VideoMessage.GetCaption(), id, cached.Timestamp)
		case message.AudioMessage != nil:
			mimetype = message.AudioMessage.GetMimetype()
			name = media_file_name("PTT", "", id, cached.Timestamp)
		case message.StickerMessage != nil:
			mimetype = message.StickerMessage.GetMimetype()
			name = media_file_name("STK", "", id, cached.Timestamp)
		case message.DocumentMessage != nil:
			mimetype = message.DocumentMessage.GetMimetype()
			name = sanitize_file_name(message.DocumentMessage.GetFileName())
		default:
			return false
		}
		sum := sha256.Sum256(data)
		hash := hex.EncodeToString(sum[:])
		length := uint64(len(data))
		if downloaded_media.find(hash, length) == "" {
			path, file, err := reserve_path(filepath.Join(cache, name+extension_from_mimetype(&mimetype)), hash, length)
			if err != nil {
				handler.log.Warnf("File sent as %s not kept among the downloaded: %v", id, err)
				return false
			}
			if file != nil {
				_, err = file.Write(data)
				if close_err := file.Close(); err == nil {
					err = close_err
				}
				if err != nil {
					handler.log.Warnf("File sent as %s not kept among the downloaded: %v", id, err)
					return false
				}
			}
			downloaded_media.add(hash, length, path)
		}
		own := handler.client.Store.ID.ToNonAD()
		source := types.MessageSource{Chat: recipient.ToNonAD(), Sender: own, IsFromMe: true, IsGroup: isGroup}
		handler.handle_attachment(message, id, source, source, cached.Timestamp)
		return true
	}
	// a file sent by Send File (send-file-async) shown so too
	show_sent_file_media = show_sent_file
}
