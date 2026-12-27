package main

import (
	"fmt"
	"strings"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/encoding/protojson"
	"google.golang.org/protobuf/proto"
	"google.golang.org/protobuf/reflect/protoreflect"
)

/*
 * The parts of a message this plug-in shows or deliberately leaves out.
 * Anything else a message carries is shown as it came, so that nothing is
 * lost silently.
 */
var handled_parts = map[protoreflect.Name]bool{
	"conversation":                 true,
	"extendedTextMessage":          true,
	"groupInviteMessage":           true, // see invite_notices.go
	"imageMessage":                 true,
	"videoMessage":                 true,
	"ptvMessage":                   true,
	"audioMessage":                 true,
	"documentMessage":              true,
	"stickerMessage":               true,
	"locationMessage":              true,
	"contactMessage":               true,
	"contactsArrayMessage":         true,
	"pollCreationMessage":          true,
	"pollCreationMessageV2":        true,
	"pollCreationMessageV3":        true,
	"pollCreationMessageV5":        true,
	"pollUpdateMessage":            true,
	"reactionMessage":              true,
	"protocolMessage":              true,
	"secretEncryptedMessage":       true,
	"senderKeyDistributionMessage": true,
	"messageContextInfo":           true,
	// of the protocol, or telling only of messages that come on their own
	"fastRatchetKeySenderKeyDistributionMessage": true,
	"groupRootKeyShare":                          true,
	"rootSecretDistributeMessage":                true,
	"stickerSyncRmrMessage":                      true,
	"albumMessage":                               true,
}

// Bytes longer than this (previews, keys, hashes) are left out of what is shown.
const unhandled_bytes_limit = 16

// Clears the long byte fields of a message, and of the messages in it.
func drop_long_bytes(m protoreflect.Message) {
	m.Range(func(fd protoreflect.FieldDescriptor, v protoreflect.Value) bool {
		switch {
		case fd.IsMap():
		case fd.IsList() && fd.Message() != nil:
			l := v.List()
			for i := 0; i < l.Len(); i++ {
				drop_long_bytes(l.Get(i).Message())
			}
		case fd.IsList() && fd.Kind() == protoreflect.BytesKind:
			l := m.Mutable(fd).List()
			kept := 0
			for i := 0; i < l.Len(); i++ {
				if len(l.Get(i).Bytes()) <= unhandled_bytes_limit {
					l.Set(kept, l.Get(i))
					kept++
				}
			}
			l.Truncate(kept)
		case fd.IsList():
		case fd.Message() != nil:
			drop_long_bytes(v.Message())
		case fd.Kind() == protoreflect.BytesKind:
			if len(v.Bytes()) > unhandled_bytes_limit {
				m.Clear(fd)
			}
		}
		return true
	})
}

/*
 * Describes the parts of a message this plug-in does not handle, as one line
 * of JSON each, named as in WhatsApp's protocol. Empty if there are none.
 */
func describe_unhandled(message *waE2E.Message) string {
	lines := []string{}
	message.ProtoReflect().Range(func(fd protoreflect.FieldDescriptor, v protoreflect.Value) bool {
		if handled_parts[fd.Name()] {
			return true
		}
		part := &waE2E.Message{}
		part.ProtoReflect().Set(fd, v)
		part = proto.Clone(part).(*waE2E.Message)
		drop_long_bytes(part.ProtoReflect())
		j, err := protojson.MarshalOptions{}.Marshal(part)
		if err != nil {
			j = []byte(fmt.Sprintf("%q", err.Error()))
		}
		lines = append(lines, string(j))
		return true
	})
	if len(lines) == 0 {
		return ""
	}
	return "[UNSUPPORTED] This plug-in cannot show this yet:\n" + strings.Join(lines, "\n")
}
