package main

import (
	"context"
	"errors"
	"fmt"
	"time"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waMmsRetry"
	"go.mau.fi/whatsmeow/types/events"
)

// how long the phone is given to upload a medium again
const media_retry_wait = 60 * time.Second

// whether a download failed because WhatsApp's servers no longer have the medium
func media_expired(err error) bool {
	return errors.Is(err, whatsmeow.ErrMediaDownloadFailedWith404) || errors.Is(err, whatsmeow.ErrMediaDownloadFailedWith410)
}

/*
 * Asks the phone to upload a medium WhatsApp's servers dropped, as the phone app does when an old
 * one is opened, and waits for its answer: where the medium is now.
 */
func (handler *Handler) ask_phone_for_media(entry *media_entry) (string, error) {
	answer := make(chan *events.MediaRetry, 1)
	if _, waiting := handler.media_retries.LoadOrStore(entry.info.ID, answer); waiting {
		return "", errors.New("the phone was already asked")
	}
	defer handler.media_retries.Delete(entry.info.ID)
	if err := handler.client.SendMediaRetryReceipt(context.TODO(), &entry.info, entry.media_key); err != nil {
		return "", err
	}
	var evt *events.MediaRetry
	select {
	case evt = <-answer:
	case <-time.After(media_retry_wait):
		return "", errors.New("the phone did not answer; it may be offline")
	}
	notification, err := whatsmeow.DecryptMediaRetryNotification(evt, entry.media_key)
	if err != nil {
		return "", err
	}
	switch notification.GetResult() {
	case waMmsRetry.MediaRetryNotification_SUCCESS:
		if notification.GetDirectPath() == "" {
			return "", errors.New("the phone answered with no path")
		}
		return notification.GetDirectPath(), nil
	case waMmsRetry.MediaRetryNotification_NOT_FOUND:
		return "", errors.New("the phone no longer has it")
	default:
		return "", fmt.Errorf("the phone could not upload it (%s)", notification.GetResult())
	}
}

// the phone's answer, to whoever waits for it
func (handler *Handler) media_retried(evt *events.MediaRetry) {
	if answer, ok := handler.media_retries.Load(evt.MessageID); ok {
		select {
		case answer.(chan *events.MediaRetry) <- evt:
		default:
		}
	}
}
