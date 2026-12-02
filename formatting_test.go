package main

// The package links against the plug-in's C glue, which a test binary does not have: to run these,
// give the linker a static library defining process_message_bridge and gowhatsapp_blist_get_alias
// (CGO_LDFLAGS), with CGO_CFLAGS for libpurple's and this repository's headers.

import "testing"

func TestEscapeText(t *testing.T) {
	cases := map[string]string{
		"plain <text> & more":         "plain &lt;text&gt; &amp; more",
		"*bold* and _italic_":         "<b>bold</b> and <i>italic</i>",
		"~gone~, `code *not bold*`":   `<s>gone</s>, <font face="monospace">code *not bold*</font>`,
		"*bold _both_ here*":          "<b>bold <i>both</i> here</b>",
		"2*3*4 and snake_case_name":   "2*3*4 and snake_case_name",
		"* not bold *":                "* not bold *",
		"> quoted\nreply":             `<font color="#777777">┃</font> quoted<br>reply`,
		"```\nif a < b {\n}\n```done": `<font face="monospace"><br>if a &lt; b {<br>}<br></font>done`,
		"*Привіт*, _світе_":           "<b>Привіт</b>, <i>світе</i>",
	}
	for in, want := range cases {
		if got := escape_text(in); got != want {
			t.Errorf("escape_text(%q) = %q, want %q", in, got, want)
		}
	}
}

func TestDecomposeHtml(t *testing.T) {
	cases := map[string]string{
		"plain text":                        "plain text",
		"<b>bold</b> and <i>italic</i>":     "*bold* and _italic_",
		"<b>bold </b>word":                  "*bold* word",
		"a<b> spaced</b>":                   "a *spaced*",
		"<s>gone</s><br>next":               "~gone~\nnext",
		"<b><i>both</i></b>":                "*_both_*",
		"<b></b>empty":                      "empty",
		"<u>underlined</u> &amp; &lt;b&gt;": "underlined & <b>",
	}
	for in, want := range cases {
		got, _, err := decompose_html(in)
		if err != nil || got != want {
			t.Errorf("decompose_html(%q) = %q, %v; want %q", in, got, err, want)
		}
	}
}
