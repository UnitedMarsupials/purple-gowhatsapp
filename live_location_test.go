package main

import (
	"strings"
	"testing"

	"go.mau.fi/whatsmeow/proto/waE2E"
	"google.golang.org/protobuf/proto"
)

func TestLiveLocation(t *testing.T) {
	live := &waE2E.LiveLocationMessage{
		DegreesLatitude:  proto.Float64(50.45),
		DegreesLongitude: proto.Float64(-30.52),
		JPEGThumbnail:    []byte{1},
		ContextInfo:      &waE2E.ContextInfo{StanzaID: proto.String("quoted")},
	}
	location := live_location(live)
	if location.GetDegreesLatitude() != 50.45 || location.GetDegreesLongitude() != -30.52 {
		t.Errorf("position: %v, %v", location.GetDegreesLatitude(), location.GetDegreesLongitude())
	}
	if location.GetName() != "Live location" || len(location.GetJPEGThumbnail()) != 1 || location.GetContextInfo().GetStanzaID() != "quoted" {
		t.Errorf("name, preview or context lost: %v", location)
	}
	if strings.HasPrefix(location.GetComment(), "\n") {
		t.Errorf("without a caption: %q", location.GetComment())
	}
	live.Caption = proto.String("on my way")
	if comment := live_location(live).GetComment(); !strings.HasPrefix(comment, "on my way\n") {
		t.Errorf("caption: %q", comment)
	}
}
