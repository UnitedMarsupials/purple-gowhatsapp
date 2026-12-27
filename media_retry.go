package main

import (
	"context"
	"errors"
	"fmt"
	"sync"
	"time"

	"go.mau.fi/whatsmeow"
	"go.mau.fi/whatsmeow/proto/waMmsRetry"
	"go.mau.fi/whatsmeow/types"
	"go.mau.fi/whatsmeow/types/events"
)

// how long the phone is given to upload a medium again
const media_retry_wait = 60 * time.Second

// whether a download failed because WhatsApp's servers no longer have the medium
func media_expired(err error) bool {
	return errors.Is(err, whatsmeow.ErrMediaDownloadFailedWith404) || errors.Is(err, whatsmeow.ErrMediaDownloadFailedWith410)
}

// the requests whose answers are awaited, each by its chat and message
type retry_store struct {
	mutex   sync.Mutex
	waiting map[string]chan *events.MediaRetry
}

// begin gives where the answer will come, nil if one is awaited already
func (retries *retry_store) begin(key string) chan *events.MediaRetry {
	retries.mutex.Lock()
	defer retries.mutex.Unlock()
	if retries.waiting[key] != nil {
		return nil
	}
	if retries.waiting == nil {
		retries.waiting = make(map[string]chan *events.MediaRetry)
	}
	retries.waiting[key] = make(chan *events.MediaRetry, 1)
	return retries.waiting[key]
}

// end forgets the request, if it is still the one awaited
func (retries *retry_store) end(key string, answer chan *events.MediaRetry) {
	retries.mutex.Lock()
	defer retries.mutex.Unlock()
	if retries.waiting[key] == answer {
		delete(retries.waiting, key)
	}
}

// answered passes the answer on to whoever waits for it, if anyone does
func (retries *retry_store) answered(key string, evt *events.MediaRetry) bool {
	retries.mutex.Lock()
	defer retries.mutex.Unlock()
	answer := retries.waiting[key]
	if answer == nil {
		return false
	}
	delete(retries.waiting, key)
	answer <- evt // there is room for one, and it is the only one
	return true
}

// abandon ends all waiting, as the connection is closed: each gets nil
func (retries *retry_store) abandon() {
	retries.mutex.Lock()
	defer retries.mutex.Unlock()
	for key, answer := range retries.waiting {
		delete(retries.waiting, key)
		answer <- nil
	}
}

// the phone may name the chat by a LID or by a number, whichever we asked by
func (handler *Handler) media_retry_key(chat types.JID, id types.MessageID) string {
	return media_entry_key(handler.lidToPn(chat, "handling media retry").ToNonAD().String(), id)
}

/*
 * Asks the phone to upload a medium WhatsApp's servers dropped, as the phone app does when an old
 * one is opened, and waits for its answer: where the medium is now.
 */
func (handler *Handler) ask_phone_for_media(entry *media_entry) (string, error) {
	key := handler.media_retry_key(entry.info.Chat, entry.info.ID)
	answer := handler.media_retries.begin(key)
	if answer == nil {
		return "", errors.New("the phone was already asked")
	}
	defer handler.media_retries.end(key, answer)
	// for the asking and the answer together
	ctx, cancel := context.WithTimeout(context.Background(), media_retry_wait)
	defer cancel()
	if err := handler.client.SendMediaRetryReceipt(ctx, &entry.info, entry.media_key); err != nil {
		return "", err
	}
	var evt *events.MediaRetry
	select {
	case evt = <-answer:
	case <-ctx.Done():
		return "", errors.New("the phone did not answer; it may be offline")
	}
	if evt == nil {
		return "", errors.New("disconnected before the phone answered")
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
	if !handler.media_retries.answered(handler.media_retry_key(evt.ChatID, evt.MessageID), evt) {
		handler.log.Infof("Nobody waits for the phone's answer on the medium of message %s.", evt.MessageID)
	}
}
