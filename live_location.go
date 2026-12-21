package main

import (
	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/proto"
)

/*
 * A live location as the plain location it starts from: its position, caption
 * and preview. Updates to the position are not followed.
 */
func live_location(llm *waE2E.LiveLocationMessage) *waE2E.LocationMessage {
	comment := "(Shared as a live location: only its initial position can be shown here.)"
	if caption := llm.GetCaption(); caption != "" {
		comment = caption + "\n" + comment
	}
	return &waE2E.LocationMessage{
		DegreesLatitude:  proto.Float64(llm.GetDegreesLatitude()),
		DegreesLongitude: proto.Float64(llm.GetDegreesLongitude()),
		AccuracyInMeters: llm.AccuracyInMeters,
		Name:             proto.String("Live location"),
		Comment:          proto.String(comment),
		JPEGThumbnail:    llm.JPEGThumbnail,
		ContextInfo:      llm.ContextInfo,
	}
}
