package main

import (
	"strconv"
	"strings"
)

/*
 * Examines the text for a request to send it to disappear, as "Send to Disappear" in Pidgin's
 * input field makes. Syntax is
 * ?expire SECONDS text
 * Returns how long the message is to stay, in seconds (0 for the account's setting), and the
 * text to send.
 */
func parse_expire_command(text string) (uint32, string) {
	parts := strings.SplitN(text, " ", 3)
	if len(parts) == 3 && parts[0] == "?expire" {
		if seconds, err := strconv.ParseUint(parts[1], 10, 32); err == nil && seconds > 0 {
			return uint32(seconds), parts[2]
		}
	}
	return 0, text
}
