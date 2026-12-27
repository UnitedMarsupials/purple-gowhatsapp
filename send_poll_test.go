package main

import (
	"errors"
	"testing"
)

func TestUnsentPollText(t *testing.T) {
	want := "The poll could not be sent: timed out &lt;1&gt;<br>Tea &amp; what?<br>- Milk<br>- &lt;Nothing&gt;"
	if got := unsent_poll_text("Tea & what?", []string{"Milk", "<Nothing>"}, errors.New("timed out <1>")); got != want {
		t.Errorf("%q", got)
	}
}
