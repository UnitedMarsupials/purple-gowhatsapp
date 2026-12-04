package main

import (
	"os"
	"path/filepath"
	"testing"
)

// a log as libpurple's HTML logger writes it, each line's end where the store keeps it
func test_log(t *testing.T, lines ...string) (string, []int64) {
	path := filepath.Join(t.TempDir(), "2026-12-03.195844-0500EST.html")
	content := "<html><head><title>Conversation</title></head><body><h1>Conversation</h1><p>\n"
	ends := []int64{}
	for _, line := range lines {
		content += line + "<br>\n"
		ends = append(ends, int64(len(content)))
	}
	if err := os.WriteFile(path, []byte(content), 0600); err != nil {
		t.Fatal(err)
	}
	return path, ends
}

func TestLoggedText(t *testing.T) {
	path, ends := test_log(t,
		`<span style="color: #16569E"><span style="font-size: smaller">(19:58:50)</span> <b>MT:</b></span> Тепер, гадаю, знайде путь &amp; &lt;місце&gt;<!--gowhatsapp-message ID1-->`,
		`<span style="font-size: smaller">(20:05:08)</span><b> MT edited the message from 19:58:49: <!--gowhatsapp-text-->Тепер виправлено!<!--gowhatsapp-edit ID1--></b>`,
		`<span style="color: #A82F2F"><span style="font-size: smaller">(10:02:20)</span> <b>A Z:</b></span> <a href="whatsmeow://x">image/png, 4 kB</a><br>Підпис<!--gowhatsapp-message ID2-->`,
	)
	for _, c := range []struct {
		end  int64
		edit bool
		id   string
		want string
	}{
		{ends[0], false, "ID1", "Тепер, гадаю, знайде путь & <місце>"},
		{ends[1], true, "ID1", "Тепер виправлено!"},
		{ends[2], false, "ID2", "Підпис"},
		// the line there is another message's
		{ends[0], false, "ID2", ""},
	} {
		if got := logged_text(path, c.end, c.edit, c.id); got != c.want {
			t.Errorf("%s at %d (edit %v): got %q, want %q", c.id, c.end, c.edit, got, c.want)
		}
	}
	if got := logged_text(filepath.Join(t.TempDir(), "gone.html"), 10, false, "ID1"); got != "" {
		t.Errorf("a log gone: got %q", got)
	}
}
