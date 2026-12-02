package main

import (
	"html"
	"strings"
	"unicode"
)

/*
 * WhatsApp formats text by marks around it: *bold*, _italic_, ~strikethrough~, `code` and
 * ```blocks of code```, and quotes by "> " starting a line. Pidgin's conversation window shows
 * them as such, as tdlib-purple shows Telegram's formatting; what Pidgin's formatting toolbar
 * makes of a message is sent as these marks.
 */

// the marks around a word or words, and the HTML they stand for
var inline_marks = map[rune]string{'*': "b", '_': "i", '~': "s"}

const monospace_start = `<font face="monospace">`
const monospace_end = `</font>`

// a mark opens only after the start, a space or a punctuation mark, and before what is not a space
func opens_at(text []rune, i int) bool {
	before_ok := i == 0 || !(unicode.IsLetter(text[i-1]) || unicode.IsDigit(text[i-1]))
	return before_ok && i+1 < len(text) && !unicode.IsSpace(text[i+1])
}

// a mark closes only after what is not a space, and before the end, a space or a punctuation mark
func closes_at(text []rune, i int, start int) bool {
	after_ok := i+1 == len(text) || !(unicode.IsLetter(text[i+1]) || unicode.IsDigit(text[i+1]))
	return i > start+1 && !unicode.IsSpace(text[i-1]) && after_ok
}

// one line's text as HTML, its marks as formatting, nested as written
func format_inline(text []rune) string {
	var out strings.Builder
	last := 0
	for i := 0; i < len(text); i++ {
		mark := text[i]
		tag, is_mark := inline_marks[mark]
		if mark == '`' {
			is_mark = true
		}
		if !is_mark || !opens_at(text, i) {
			continue
		}
		end := -1
		for j := i + 2; j < len(text); j++ {
			if text[j] == mark && closes_at(text, j, i) {
				end = j
				break
			}
		}
		if end < 0 {
			continue
		}
		out.WriteString(html.EscapeString(string(text[last:i])))
		if mark == '`' {
			// code: no formatting inside
			out.WriteString(monospace_start + html.EscapeString(string(text[i+1:end])) + monospace_end)
		} else {
			out.WriteString("<" + tag + ">" + format_inline(text[i+1:end]) + "</" + tag + ">")
		}
		last = end + 1
		i = end
	}
	out.WriteString(html.EscapeString(string(text[last:])))
	return out.String()
}

// lines of text as HTML: a quote's lines after a bar, as the phone app has them
func format_lines(text string) string {
	lines := strings.Split(text, "\n")
	for i, line := range lines {
		if strings.HasPrefix(line, "> ") {
			lines[i] = `<font color="#777777">┃</font> ` + format_inline([]rune(line[len("> "):]))
		} else {
			lines[i] = format_inline([]rune(line))
		}
	}
	return strings.Join(lines, "<br>")
}

/*
 * WhatsApp's text as Pidgin's markup: escaped, which Pidgin needs (a "<" would otherwise start a
 * tag), its lines broken with <br>, and its formatting shown as such. Blocks of code between
 * ``` are kept as written, in a monospace font.
 */
func escape_text(text string) string {
	var out strings.Builder
	for {
		start := strings.Index(text, "```")
		end := -1
		if start >= 0 {
			end = strings.Index(text[start+3:], "```")
		}
		if end < 0 {
			out.WriteString(format_lines(text))
			return out.String()
		}
		end += start + 3
		out.WriteString(format_lines(text[:start]))
		code := strings.ReplaceAll(html.EscapeString(text[start+3:end]), "\n", "<br>")
		out.WriteString(monospace_start + code + monospace_end)
		text = text[end+3:]
	}
}

/*
 * Pidgin's markup of a message typed, as WhatsApp's marks: <b> as *, <i> as _, <s> as ~.
 * Pidgin does not mind where a formatting starts or ends, WhatsApp needs it on words: a mark is
 * put after the spaces a formatting starts with, and before those it ends with, and one around
 * nothing is left out.
 */
type marked_text struct {
	text    strings.Builder
	pending []string // marks opened before any text of theirs
}

var html_marks = map[string]string{"b": "*", "strong": "*", "i": "_", "em": "_", "s": "~", "strike": "~", "del": "~"}

func (marked *marked_text) open(tag string) {
	if mark, ok := html_marks[strings.ToLower(tag)]; ok {
		marked.pending = append(marked.pending, mark)
	}
}

func (marked *marked_text) close(tag string) {
	mark, ok := html_marks[strings.ToLower(tag)]
	if !ok {
		return
	}
	for i := len(marked.pending) - 1; i >= 0; i-- {
		if marked.pending[i] == mark {
			// around nothing: left out
			marked.pending = append(marked.pending[:i], marked.pending[i+1:]...)
			return
		}
	}
	written := marked.text.String()
	trimmed := strings.TrimRightFunc(written, unicode.IsSpace)
	marked.text.Reset()
	marked.text.WriteString(trimmed + mark + written[len(trimmed):])
}

func (marked *marked_text) write(text string) {
	if len(marked.pending) > 0 {
		trimmed := strings.TrimLeftFunc(text, unicode.IsSpace)
		if trimmed == "" {
			marked.text.WriteString(text)
			return
		}
		marked.text.WriteString(text[:len(text)-len(trimmed)] + strings.Join(marked.pending, ""))
		marked.pending = nil
		text = trimmed
	}
	marked.text.WriteString(text)
}

func (marked *marked_text) String() string {
	return marked.text.String()
}
