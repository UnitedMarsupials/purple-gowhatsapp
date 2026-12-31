# Testing in the GUI

What Pidgin's conversation window does with a message cannot be seen from the code alone:
whether a picture is written over its stand-in, a click on it is taken, a link opens its file, or
the log keeps the right picture. This list is what a person checks in a real Pidgin, against a
real account, after changing the parts each test names.

Each test says what to do, what should be seen, and where the debug log can confirm it. The
"Since" line names the change the test was written for: a test is added whenever a failure is
found that only the GUI showed.

## Setting up

* Pidgin with the plugin installed, started with its debug output kept, in a file only you can
  read, in a directory only you can write to, such as your home:
  `cd; rm -f pidgin.log; (umask 077; pidgin -d > pidgin.log 2>&1)`, the file removed first, as
  one already there keeps its permissions. The log holds messages, names and phone numbers: take
  out what is private before showing any of it to others.
* A group of your own to test in, with no other members or only ones who know it is for testing.
  Do not test in others' groups.
* WhatsApp on the phone, on the same account: media sent from it to the test group reach Pidgin
  as received ones. Pidgin does not get back what it sends itself, so the media to test with are
  sent, or forwarded, from the phone.

In the log, the plugin's own lines start with `whatsmeow:`. A medium being fetched is
`Fetching medium <variant> of message <id>`, with `, as asked` when a click asked for it; its
outcome is a `recieved media` line, with the file's path, or `Medium ... not fetched` and why.
The variants are `o`, the file as sent (in standard quality, if one in HD follows), `h`, the one
sent in HD, `c`, a cover bigger than the thumbnail, and `v0`, `v1`... a video's other encodings.

Downloaded files go where the account's file-naming template says, or, without one, into
`~/.purple/whatsapp-media/<chat>/`, the plug-in's cache; pictures only shown go into the cache
whatever the template says. Each is listed, by its SHA-256, in `~/.purple/whatsmeow-media.index`,
and not downloaded again while it is there.

## Driving Pidgin with synthetic input

The tests can be done by a script or an agent, with input made up by a tool, on the tester's
own display. Such input is not a hand on the mouse, and whatever tool is used, look out for:

* A click that lets the button go at once, before the menu it opens is up. GTK's menu then
  still takes the right button for the one that picks, from the menu and its submenus, and a
  left click in a submenu closes it with nothing picked: pick with the right button too.
* A screenshot that grabs the pointer or the display, which closes any open menu.
* Input going to whatever is under the pointer and has the focus: the tester should not be
  using the display meanwhile.
* A window found by its title may not be the one meant: check its title again before sending it
  a key or a click, and capture single windows, never the whole screen, which shows whatever
  else is open.

With X11's `xdotool`, for example, `click 3` is such a click; `xwd -id <window>` captures one
window without a grab, where ImageMagick's `import` grabs; and `xdotool search --onlyvisible --pid`
finds a menu, as one of Pidgin's windows.

## Media

### P1. A photo as it comes

With "Download media automatically" ticked for the account, send the test group a photo with a
caption, from the phone.

* The message shows at once: a blurred stand-in, of the size the photo is shown in (no taller than
  23 lines of the conversation's text, nor wider than it), then the
  caption. Nothing waits for the download.
* The photo takes the stand-in's place when it is here; what is below it does not move. Below
  it, a link gives the photo as sent, saying only what the message says of it: "image/jpeg,
  2048×1536, 256 kB".
* Log: `Fetching medium o`, then `recieved media` with the file's path: named after the
  caption's first words and the date, in the template's directory or the default one.
* Pointing at the photo says "Click to open the picture"; a click opens it in the desktop's
  viewer: `Fetching medium o ..., as asked`, answered at once from the index, not downloaded
  again, then `gtknotify: Executing xdg-open`. Its menu (right button) has Pidgin's own items, then
  "Open File", "Save File..." and "Copy File" (see P14).

Since: a photo was shown only once downloaded, on the main loop, which stopped Pidgin meanwhile.

### P2. Not downloaded

Pick "Stop downloading media automatically" from the test group's menu (in the buddy list, or
Conversation > More), and send the group another photo.

* It stays a blurred stand-in, with a link below it giving its size; the log has no `Fetching`
  for it.
* Pointing at it says "Click to download the picture"; a click fetches it (`, as asked`) and
  writes it over the stand-in, without opening it. A second click opens it.
* The link, clicked instead, fetches the photo, writes it over the stand-in and opens it.
* "Download media automatically" picked again from the menu fetches the stand-ins still left in
  the conversation, without a click.
* With the account's "Download media automatically" unticked, a contact's photos stay stand-ins
  too, until the contact's menu turns it on.

### P3. The log

Open the test group's log (Conversation > View Log) after P1 and P2.

* Each message is there once, with its links as they ended up. Pidgin's log viewer shows no
  pictures; the log's directory has them, as files the log's HTML names: one whose photo was
  downloaded as it came has the photo itself, not the blurred stand-in, one not downloaded the
  stand-in.
* A message whose photo did not come before the tab was closed, or Pidgin quit, is logged with
  its stand-in.

Since: the log kept the stand-in of a photo downloaded a moment later.

### P4. Videos

Send the group a video recorded on the phone, in HD if the phone offers it, and forward it an
older video.

* Each shows at once with its cover as a stand-in, and a link for each form it can be had in:
  its size, length and file size ("video/mp4, 768×576, 36 s, 6.3 MB"), and, where WhatsApp made other
  encodings, one for each, with its bit rate too. A forwarded video often has the first only. One
  sent in HD has two: see P10.
* Clicking a link, or the cover, downloads that form, with no dialog asking where, and opens it in
  the desktop's player. Clicking again opens the same file, without downloading it again.
* Right after the link clicked (the video's own, if its cover was), it says in grey what is being
  done, with a spinner: "Downloading…", unless the file is here already, then "Launching the
  viewer…", then for three seconds "Handed to the viewer". None of it stays, nor is it in the log.
  The same goes for a link in the log's window, or in that of the information about a chat.
  If the download fails, a dialog says so; if `xdg-open` does, a line in the conversation. A viewer
  that fails after `xdg-open` left is not known of here.
* Its file is named after the caption, or `VID-<date>-<message id>.mp4`; another encoding gets
  its quality and height added to the name.

Since: each video asked where to save it, by a file-transfer dialog, before it could be watched.

### P5. Stickers

Send the group a still sticker and an animated one, the same animated one twice.

* Each shows at once as a clear stand-in of its size, then the sticker; an animated one moves,
  where the gdk-pixbuf loader for WebP is installed, and keeps moving after the window is
  resized.
* The second of the same sticker is not downloaded again (the index has it).

### P6. Recordings and documents

Send the group a voice message and a PDF.

* Each is a link: the recording's type, length and size ("audio/ogg, 12 s, 30 kB"), the PDF's
  name, type and size.
* Clicking one downloads it and opens it in the desktop's program for it.

### P7. Media from before a restart

After P1 to P6, quit Pidgin and start it again; open the group's log and click a video's link,
and a link to a file never downloaded.

* The video downloaded before opens at once: the link names its file by its hash, which the
  index has.
* The other says the message's media are no longer known.

### P8. Pictures not shown

Set the account's "How to handle images" to "download to user-defined location only", and send
a photo.

* It is a link, as a document's is, with no stand-in; a click downloads and opens it.

### P9. Other front-ends

Run the same account in Finch, or another front-end without Pidgin's window.

* The log has no `Media are shown at once in Pidgin`; media are handled as before this change:
  downloaded to the template's directory, or offered by file transfer, and linked.

### P10. Sent in HD

Send the group a photo, and a video, with "HD quality" picked in the phone's editor (its "HD"
button, shown for pictures bigger than standard quality).

* The message shows at once, the picture in standard quality, as without HD, with its link.
  Nothing is said of an HD version to come, even if the message says one will.
* A moment later, as the HD one's own message comes (`recieved media_variant`), a link to it is
  added under the picture: "image/jpeg, 4032×3024, 3.1 MB", its type and its size, not what its
  message calls it. Nothing is downloaded for it. A second such message (as `ORIGINAL_IMAGE_...`
  or `HEVC_VIDEO_...` in the log) adds its link after the first.
* The log has the message, and then the added link on a line of its own, "For an earlier
  message".
* Clicking the link downloads the HD one, next to the other, its size added to its name
  ("IMG-... (4032x3024).jpg"), and opens it.
* Where media are downloaded automatically and the HD picture's message comes before the photo
  in standard quality is downloaded (a slow connection shows it), the HD picture is downloaded
  too, and whichever is here first, and not too big to decode, takes the stand-in's place.
* A message of another form whose earlier message is not known here, as an album's photos are,
  is shown as a message of its own (`... is shown on its own` in the log), not dropped.

Since: the HD one's message was dropped, and the HD version could not be had at all.

### P11. Big pictures and previews

Send the group a tall photo (a screenshot of a long page will do), a PDF whose message shows a
preview of its first page, and a video. Make the conversation's font bigger (Pidgin's
preferences), and send another photo.

* No picture is taller than 23 lines of the conversation's text, or wider than it: a bigger one
  is shrunk, keeping its shape, a smaller one shown as it is. The second photo is taller, with the
  bigger font.
* The PDF's preview and the video's cover are shown in their own size, or shrunk to the same
  limit, never enlarged; clicking one opens the file.
* Each file opened from its link is as sent, in full.
* A video or document whose message has a bigger cover (`Medium of message ... has a cover to
  download` in the log) shows it in place of its thumbnail, shrunk to the same limits, once
  `Fetching medium c` is answered. If the cover cannot be decrypted (`Medium c of message ... not
  fetched`), the thumbnail stays.

Since: pictures were shown as big as the window, and decoded in full however big they were.

### P12. Files not what they are said to be

Send the group, as documents, from the phone: a PNG picture renamed `photo.jpg`, a shell script
renamed `notes.txt`, a program for Windows (any `.exe`), and a PDF renamed `report.exe`.

* The PDF's link says, from the start, "named .exe, as programs are".
* Clicking the PNG's link downloads it, says "seems to be image/png; not opened:
  click again to open it anyway" next to the link, and opens nothing; a second click opens it.
* Clicking the script's link downloads it, and its link becomes the plain path of the file, with
  "really a program (application/x-shellscript)" next to it. Nothing
  is opened, then or later; the log has the path on a line of its own.
* The program's link, clicked, gets "a program (application/x-msdownload): do not open programs from strangers";
  a second click opens it, as the desktop opens such files.
* After a restart, the script's link, followed in the log, opens nothing: a notice gives its path.

Since: files were opened, and pictures decoded, whatever their contents were.

### P13. Pictures written into the message

Send the group a photo; once it is shown, forward the same photo to the group again. Send an
animated sticker.

* The photo, once downloaded, takes its stand-in's place as the message is written again: the
  header (time, sender) stays, and nothing else in the conversation moves or changes.
* The forwarded photo, downloaded already, shows at once, with no stand-in first.
* The animated sticker moves; resized narrower than it, the window shows it still and shrunk.
* A note added later ("seems to be ...") and a link to an HD form come later are in
  the message, after its links, and stay there when the message is written again.

Since: links, notes and pictures were inserted into the message where they went, each its own way.

### P14. A picture's file, from its menu or dragged

Send the group a photo, with "Download media automatically" off for the group, and another one
with it on. Have a file manager and an image editor (GIMP, say) open.

* The right button on either picture shows Pidgin's menu ("Save Image...", which saves the picture
  as shown) with, after a separator, "Open File", "Save File..." and "Copy File".
* "Save File..." on the photo not downloaded downloads it (`Fetching medium o ..., as asked`), then
  asks where to save it, suggesting its name; the file saved is the one sent, byte for byte
  (`cmp` with the one in the media directory).
* "Copy File", then Paste in the file manager, copies the file there; pasted into the image editor,
  it is the picture in its own size.
* Dragging the picture to the file manager drops the file; to the image editor, the picture. The
  one not downloaded is downloaded as the drag begins, and dropped when it is here.
* A double click opens the picture once, not twice.
* A file found not to be what its sender says (see P12), asked for from the menu, is not given at
  first: the note next to its link says "not given: ask again to have it anyway".

Since: saving, copying and dragging a picture gave the picture shown, not the file sent.

### P15. The cache

With no file-naming template, receive a photo and a document, click both; then, with `touch -a -t
<date 40 days ago>` (`touch -a -d '40 days ago'` with GNU's), age the access time of the
document's file in `~/.purple/whatsapp-media/<chat>/`, and of a file the template put elsewhere
(from an account that has one), and restart Pidgin.

* The account's settings show "Keep files in <purple>/whatsapp-media unopened for (days, 0: for
  ever)", 29 by default; its menu has "Open the Folder of Downloads", which opens that folder in
  the desktop's file manager.
* The photo's file shows today's access time after each showing or click: wanted, it is marked so.
* After the restart (the first login prunes; then once a day) the aged document is gone from the
  cache, with its directory if that is left empty, and its line from the index; the photo stays.
  The aged file outside the cache stays: the template's files are the user's.
* A file only written long ago (`touch -m`), but opened since, stays: it goes by access time.
* With the setting at 0, or at 50, nothing is taken off.
* A file taken off by hand from the folder is downloaded again when clicked; its line leaves the
  index at the next pruning.
* Its link, clicked, downloads it again into the cache.
* With "How to handle images" set to "download to the folder of downloads and show only", a photo
  goes into the cache too; after a restart it is shown at once, not downloaded again.

Since: pictures only shown went into a temporary directory, taken off when Pidgin quit, and were
downloaded again after each restart; nothing in the cache was ever taken off.

### P16. The cache with other front-ends

With a front-end other than Pidgin (Spectrum, Bitlbee, or Pidgin with its UI symbols hidden), and
a file-naming template set, have the same photo sent twice, to two chats.

* The first is downloaded to where the template says, and indexed; the second is linked there
  (the same inode, `ls -i`), or copied across file systems, not downloaded again: the debug log
  has one download.
* With "download to the folder of downloads and show only", a photo goes into
  `~/.purple/whatsapp-media/<chat>/`, is shown, and stays there, to be pruned as in P15.

Since: other front-ends downloaded every file anew, and pictures only shown went to a temporary
file, removed at once.

### P17. Pictures of links and places

Have the test group sent, from a phone, a link the phone shows a preview of, and a location.

* Under each its picture, the link's turned sharper once its bigger one is downloaded. Over it, the
  pointer says what a click opens: the address, or the place in a map.
* A click opens that, once, a double click too. The picture's menu has, after Pidgin's own items,
  "Open Link" or "Open Map" only, nothing of a file; it is not dragged out as one.

## Messages from a second account

Some tests need messages from another member of the test group, sent and edited at will: a second
WhatsApp account, in a libpurple client of its own (on another machine, or as another user), with
this plug-in, in the test group. `?edit` and `?react` typed there do what the tests ask of the
other member, and a tool such as `purplepost`, handing messages to that client's running instance
over D-Bus, can send them from a script. A second client signed in to the same account at once
disconnects the first: hand messages to the running one.

## Edits

### E1. An edit received

From the phone or the second account, send the test group a message of a few words, then edit
it: change a word, and add one (`?edit <a word of it> <the new text>` from the second account).

* The message's text is written anew where it stands, its header (time, sender) kept: the words
  added on a green background, those taken out put back on a red one, and "(edited)" after it.
* A line follows at the end of the conversation: "<sender> edited the message from <time>", the
  time the message was sent, not that of the edit. It is not logged.
* The log has the message as it was, and after it "<sender> edited the message from <time>:
  <the new text>".
* Edited again, the next change is marked against the text as last edited.

Since: an edit was shown as a message of its own, "[EDIT] <the new text>"; and the line said the
time of the edit, as the second call of `localtime()` overwrote the first one's result.

### E2. A caption edited

From the phone, send the test group a photo with a caption, then edit the caption.

* The caption is replaced, marked as in E1; the photo stays.

### E3. Editing a message of ours

Send the test group a message from Pidgin; right-click its text.

* The menu has "Edit Message", after Pidgin's own items. One of someone else's, or of ours sent
  more than 20 minutes ago, has none.

Pick it, change the text in the input field, and send it.

* While editing, the input field is tinted, holding the message's text, and a grey line at the
  end of the conversation says how to send the edit or leave it.
* Sent, the message is written anew where it stands, as in E1, with nothing sent as a new
  message; the phone and the second account show the edit.

### E4. Giving up an edit

Type a message without sending it; start editing one of ours from its menu, and press Escape. Do
it again, and send the edit this time.

* Escape leaves the message as it was; either way, the text typed before comes back into the
  input field, and the grey line goes.

### E5. Edits elsewhere

In Finch, or another front-end without Pidgin's window, edit a message of ours with
`?edit <a word of it> <the new text>`, and have the second account edit one of its own.

* Each edit is a line with the new text, "<sender> edited the message from <time>: ...", shown
  and logged; the phone shows ours edited.

### E6. An edited message's versions

Send the test group a message from Pidgin and edit it twice (E3), changing a word each time.

* Its "(edited)" is a link; clicked, a window opens, "Versions of a message in <the group>":
  the message as sent, under its time and "Sent", then each edit under its time and "Edited",
  its changes from the one before marked as in E1.
* The log has each edit's notice with its new text between `<!--gowhatsapp-text-->` and
  `<!--gowhatsapp-edit <ID>-->`; the conversation shows neither marker.
* With the message's own line gone from the logs (an edit of a message logged before the
  plug-in wrote IDs), the window starts with "Earlier versions are not in the log."
* A message of several lines (Shift+Enter) shows whole in the window, and when its
  conversation is read back from the logs.

Delete the edited message for everyone (D1), and have the second account delete one it edited.

* Each notice "deleted message ..." ends with "(edited)", which opens the same window; so does
  the notice when the conversation is read back from the logs, and when the chat takes deleted
  messages out.
* The notice of a deleted message never edited has no "(edited)".

Since: the versions of a message could only be found by reading the log; a deleted message's,
once it was taken out, not even so.

## Reactions

### R1. A reaction received

Have the second account react to a message in the test group (`?react <a word of it> 👍`), then
another member, or the phone, give the same reaction.

* A line under the message lists the reaction, with its count once more than one gave it; the
  line is not in the log. The notice "reacted with 👍 to message ..." is shown and logged, as
  before.
* Taken back (`?react <a word of it>`), the reaction goes from the line, or the line with it.

### R2. Reacting from a message's menu

Right-click a message, and pick a reaction from "React". Pick another one; then "Take Back
Reaction".

* The reaction is under the message, in bold as ours, in Pidgin and on the phone; the second
  replaces the first, as WhatsApp has one reaction per member; taking it back removes it.
* "React" marks ours with a tick; "Take Back Reaction" is there only while we gave one.
* Log: `Reaction <emoji> to message <id> picked`.

Then pick "Other Emoji…" under "React". With CLDR's annotations installed (textproc/CLDR), or
else Unicode's emoji-test.txt (misc/unicode-emoji), a window lists the emoji by name, in the
desktop's language and English.

* Each row is an emoji and its name (in the desktop's language where CLDR has it), no keywords.
  Typing a word ("серце", "heart", "чудово") narrows the list to the emoji whose name or keywords
  have it, best first (a word of the name being it, then starting with it, then names having it,
  then keywords likewise: "heart" lists the hearts before 😉, whose keyword is "heartbreaker"),
  the first of them picked: Enter reacts with it; the row of what was typed stays in sight above. Up and Down in the field move in the
  list; a double-click reacts too.
* Pointed at, a row's tooltip shows its emoji big (72 points), with its name.
* The window can be made narrower than its longest name: names and the question above wrap to
  it (a horizontal scroll bar may show for a moment as it is being sized), and widened again,
  they unwrap.
* The first row says «what was typed», as typed: picked (Up to it, or with no emoji found), or with
  "As Typed" (or Ctrl+Enter in the field) whatever is picked, the text itself is the reaction, as WhatsApp takes any: 🎉 pasted, a flag, one with a skin tone, a
  letter, a word, words with spaces. Too long (over 64 bytes), a grey line says so.
* The reaction is given as ours, as the six are, on the phone too; "React" now lists it after the
  six, ticked, and "Other Emoji…" opens with it in the field, selected, to change. Cancelling sends
  nothing.
* Without either file, or Pidgin's window, a field asks for it, as before, taking any text too.
* Each source alone: start Pidgin with `XDG_DATA_DIRS` naming a copy of the data directory (say
  `/usr/local/share`) made of symbolic links to all but its `unicode`, in which only `cldr`, or
  only `emoji`, or nothing is linked. With CLDR alone, the names are in the desktop's language,
  in CLDR's order (skin tones first); with emoji-test.txt alone, in English, in Unicode's groups;
  with neither, the field. With both, every emoji has its CLDR name, none listed twice (CLDR
  names "❣" what emoji-test.txt has as "❣️"), in Unicode's groups.
* Typing keeps up: the list, at most 600 rows (a last one says how many more there are), is
  filled anew at each change.
* `?react <a word of the message> <any text>` reacts with the rest of the line, spaces and all.
* Log: `Reaction <emoji> to message <id> typed`.

Since: only the six could be picked, where the phone app takes any emoji; then any emoji typed, but no letters, which WhatsApp takes too.

### R3. Clicking a reaction

Click a reaction someone else gave, on the line under a message; then click it again.

* The first click gives it as ours too, in bold, its count one more; the second takes it back.
* Log: `Reaction <emoji> to message <id> clicked: giving it`, then `taking it back`.

### R4. Who reacted

Point at a reaction under a group's message.

* The tooltip lists who gave it: their names, and "you" for ours.

### R5. Reactions and edits

React to a message, then have it edited (as in E1).

* The edit is written over the text; the line of reactions stays under it.

### R6. Reactions across a restart

React to a message (as in R2), have the other account react to it too, and restart Pidgin.

* The reactions, all those ever heard, are kept in the plug-in's database (`whatsmeow.db` in
  purple's directory, or the PostgreSQL one `database-address` names), table
  `gowhatsapp_reactions`, each as it comes: `sqlite3 ~/.purple/whatsmeow.db "SELECT * FROM
  gowhatsapp_reactions"` shows it at once. Read back as the account comes on: log `Loaded the
  reactions to <n> messages.` Killed with `kill -9` right after a reaction, Pidgin still has it.
* A file `<account>-reactions.json` an earlier version wrote is read in once, then renamed
  `.imported`: log `Read the reactions to <n> messages from ...`.
* A reaction coming after the restart joins those before: the line shows them all, counts
  included, and ours stays bold, not taken for a new one.
* (With the branch "history", which fills a conversation from its logs, its H1: the message
  written from them has its line of reactions under it as it opens. Not on this branch alone.)

Since: reactions were kept only while connected; after a restart a message's line had only those
come since.

## Polls

The polls are sent from the phone, or, with the branch "poll-create", by "New Poll..." in the
conversation's menu, under More. Have a second account in the group (see above).

### V1. Voting

Send a poll of two answers, several allowed, to the test group. Tick one, press "Vote"; tick the
other too, press "Change vote"; untick both, press "Retract vote". Then the same with a poll of
which only one answer may be chosen.

* Under the poll's text is each answer with a box to tick and a bar of its votes, then the button
  and how many voted. The button can be pressed only once the ticks differ from the vote.
* Each vote is counted at once, and the phone shows the same.
* With one answer only, the boxes are round, choosing one votes at once, and once voted there is
  a button "Retract vote".

### V2. Others' votes, and ticks not voted yet

In a poll with several answers allowed, tick one and do not vote. Meanwhile have the second
account vote for the other answer, then for both, then withdraw its vote (`?vote <id> 2`,
`?vote <id> 1 2` and `?vote <id>`, if it uses this plug-in).

* The bars and the number of voters follow each vote; a changed vote replaces the one before.
* Our tick stays through all of it, and is not counted until "Vote" is pressed.

### V3. A vote missed

Vote with the second account while the account in Pidgin is offline, then connect again.

* The vote is counted after the reconnection; our own vote is still there.

Then take the account in Pidgin offline again. In a poll which allows one answer choose one, other
than our vote. In a poll which allows several and has no vote of ours yet, tick an answer (the
button cannot be pressed before that) and press "Vote".

* A window tells that the account is not connected. The round buttons go back to our vote, and the
  ticks stay: after the reconnection both can be voted with.

### V4. A poll deleted

Delete the poll for everyone (`?delete <id>`).

* Its answers, bars and button go; there is nothing left to vote with.

Since: a poll drawn anew forgot what was ticked, or ticked another answer of the same name.

## Deletions

### D1. A message deleted for everyone

Have the second account send the test group a message, and delete it for everyone (from the phone
of that account, or `?delete <a word of it>` from its client).

* The message is struck out where it stands; the notice "deleted message ..." follows, as before.
* With "Keep messages deleted for everyone, struck out" unticked in the account's settings, it is
  taken out of the conversation instead, with the line of its reactions, if any.
* The log has the message as it was, and the notice.

### D2. Deleting a message of ours

With the account's "Number of messages to cache" above zero (say 100), send the test group a
message from Pidgin, right-click it, and pick "Delete Message...".

* A dialog asks first, with "Wipe it from the log too" ticked as set for the chat (D4), and
  "Cancel" as its default: Enter leaves the message as it was, as does "Cancel".
* "Delete" takes it off every member's device; in Pidgin it shows "(deleted)" in its place (or is
  taken out), as wiped (D4), and a notice says we deleted a message. Log: `Deleting message <id>`.
* A message of someone else's has no "Delete Message..." in its menu.

### D3. Deleted messages as chosen for a chat

Right-click the test group in the buddy list (or its conversation's tab, or Conversation > More).

* With the account keeping deleted messages, the menu offers "Take Out Messages Deleted for
  Everyone"; picked, a message then deleted for everyone in that group (as in D2) is taken out,
  while another chat's are still struck out. The menu now offers "Strike Out Messages Deleted
  for Everyone" and "Messages Deleted for Everyone as for the Account".
* "Messages Deleted for Everyone as for the Account" brings the account's setting back, and the
  item goes from the menu.
* With the message store, a conversation filled again from the logs (closed and opened) shows its
  deleted messages as the chat has it.

Since: the choice for a chat.

### D4. Deleted messages wiped from the logs

With the account's "Wipe my own deleted messages from the logs, and from the phone" ticked (the
default), send the test group a message with a picture and a caption from Pidgin, edit its
caption (E3), and delete it for everyone (D2).

* In the tab, its text and picture give way to "(deleted)"; the notice says "deleted a message."
  with no text of it, and no "(edited)".
* Every log of the group since it was sent has blanks where its text, its picture and its edit's
  new caption were: the file is as long as before, its lines where they were, the time, the
  sender's name and the `<!--gowhatsapp-message <ID>-->` marker kept. Debug log:
  `Message <ID> wiped from <n> logs of <group>`. The picture's file beside the log is gone.
* On the phone, the message is gone, not "You deleted this message". Debug log: `Deleted message
  <ID> from the phone`.
* A reply quoting it keeps its quote.
* Closed and opened, the conversation shows "(deleted)" where the message was.

Have the second account send and delete a message: with "Wipe others' deleted messages" unticked
(the default), it stays in the log, as D1 has it. Right-click the group and pick "Wipe Others'
Deleted Messages from the Log", and repeat: now it is wiped (not from anyone's phone), and the menu
offers "Keep Others' Deleted Messages in the Log". "Keep My Deleted Messages in the Log" likewise
leaves our own as in D2 before.

Untick "Wipe it from the log too" in the dialog of D2: that message stays in the log, struck out,
while the chat still wipes the next one. Ticked where the chat keeps them, it is wiped. Typed,
`?delete <ID> keep` and `?delete <ID> wipe` choose likewise.

Since: a deleted message stayed in the logs, with its pictures, and on the phone.

## History

Before these: the conversations logged, as HTML (Preferences, Logging: "HTML", conversations
logged), as only those logs are read back; the account's "Number of messages to cache" above zero
(say 100), so that a message shown can be reacted to, edited and deleted; and the test group with
well over 100 lines logged (send or receive them, or keep its logs from earlier tests), so that H2
and H3 reach past one page and past the window: in two logs at least (a restart of Pidgin begins
another), each with a picture in it. The menus of messages need them in the cache, which a restart
empties: send one or two after the last restart, and try the menus on those.

### H1. A conversation opened

Close the test group's conversation, or restart Pidgin, and have a message come to it (or open it
from the buddy list).

* The conversation opens with its latest 50 lines from its logs, as logged, pictures and all, and
  then the message that came; the debug log says `Filled the conversation with <chat> with <n>
  lines of its log`. Nothing is logged twice: the log has the new message only.
* It opens at its end, the newest line at the bottom, not at the top of the lines written.
* A message from those lines that the plug-in wrote, with its ID in the log (a comment the
  conversation does not show), has its menu: it can be reacted to, and, if ours and recent, edited
  and deleted, as one shown since.
* A message from those lines with reactions kept by the plug-in (R6) has its line of reactions
  under it, as one shown since; going back (H2) writes those of earlier messages too.
* With Pidgin's own History plugin loaded, its lines come too: leave it off.

### H2. Going back

Scroll the test group's conversation, filled as in H1, to its top; then turn the mouse wheel up
there, until both logs' pictures have been seen.

* The next 50 older lines of its logs come above, the line read before staying where it was in
  the window; the debug log says `Filled the conversation with <chat> with <n> earlier lines of its
  log`. Again, at the top, until the logs have no more.
* Lines from more than one log, across days and restarts, come in their order, each picture with
  its own log's.

### H2b. Past the logs: the phone's history

With "History to fetch from the phone" set (say 20) in the account's settings, the device linked
anew since the readiness for it was fixed, and WhatsApp running on the phone, scroll the test
group's conversation back past the oldest line of its logs, and turn the wheel up at the top.

* The debug log says `Asking the phone for 20 messages of <chat> before <the oldest ID>`, then
  `History for <chat>: ...` and `The phone's answer for <chat> is logged`.
* A new log of the conversation, dated by the first message of the answer, holds those messages,
  each with its ID; the conversation, at its top again, goes on into it, as into any other log:
  the messages have their menus and reactions.
* Nothing is logged twice: the answer stops before the oldest message of the logs, and before
  their oldest line, where older lines have no ID (logged before the plug-in wrote IDs): what the
  phone tells from then on is dropped (`<n> of the answer the logs have already`), and, with
  nothing left, the phone is asked again before the oldest of its answer, until it gets past the
  logs (at most 20 times).
* Asked again past that log, the phone is asked for what came before it; with nothing more, the
  debug log says `has nothing more`, and it is not asked again in that conversation.
* Elsewhere than in Pidgin (Finch, Bitlbee), the phone is asked when a conversation opens, as
  before: one opened by hand at least 15 seconds after the account came online (before then,
  conversations appear by themselves, and none asks).

### H3. Kept to a window

With Pidgin's scrollback (`/pidgin/conversations/scrollback_lines` in `prefs.xml`) set low for the
test, say 120 lines, so that the window is 100, go back as in H2 past 100 lines. Pidgin reads that
file as it starts only, and writes it as it goes: quit Pidgin, note the value and change it, then
start Pidgin again; the same to put it back.

* The newest lines go off the end, whole messages, as earlier ones come above (debug log: `Taking
  the lines from <n> of <m> off the conversation's end`); a message coming meanwhile is logged, not
  shown.
* Scrolled to the end, the next 50 lines come from the logs, the earliest going off the top, until
  the newest, the message that came among them (`... later lines of its log, up to the newest`);
  what comes after that is shown at once again.
* Sending a message while it stops short takes the conversation to the newest, the message sent
  last, once.
* A message coming meanwhile, with another tab or window in front, marks the tab as having unseen
  messages, as one shown does; looking at the tab clears that.
* With logging turned off for the conversation (its menu Options), a message received, and logging
  turned on again, going back and sending take nothing off: that message, in no log, stays.
* A message read back and still in the cache is reacted to, edited and deleted from its menu as any
  other.

Put the scrollback back afterwards, with Pidgin not running.

## The store of messages

### S1. Messages kept, their text in Pidgin's log

Have the test group get a message, and send one there; restart Pidgin.

* With the default database, `sqlite3 ~/.purple/whatsmeow.db "SELECT message_id, chat, log_path, log_end, log_edit, deleted
  FROM gowhatsapp_messages ORDER BY sent DESC LIMIT 5"` lists both, each with its log and where its
  line ends there (with a database path or PostgreSQL set in the account, the same query there).
  For a plain-text message `parts` has no text: it is the message without it. A reply keeps the
  quoted line's text in `parts`. To see that, `SELECT parts FROM gowhatsapp_messages WHERE
  message_id = '<ID>'`, decoded (`| openssl base64 -d -A | strings`): the plain message's words are
  not there, the reply's quoted ones are.
* Our own messages' lines in the log carry their IDs too (`<!--gowhatsapp-message ...-->`).
* After the restart, the earlier message (no longer in the cache) can still be replied to,
  reacted to, forwarded, and, if ours and recent, edited and deleted: its text is read back from
  its line in the log, WhatsApp's marks (`*bold*` and the like) as they were.
* With that log made unreadable (`chmod 000`) after the restart, `?edit <id> text` and
  `?reply <id> text` are refused with a notice, and `?react <id> 🔒` still works. With its mode put
  back, the reply quotes the message, and the edit goes through.
* A file `<account>.json` an earlier version wrote is read in once, then renamed `.imported`.

### S2. Edits and deletions

Have a message edited (from the phone, or the other account), and another deleted for everyone.

* The edit's notice in the log has the new text between `<!--gowhatsapp-text-->` and
  `<!--gowhatsapp-edit <id>-->`; once the message is deleted, the notice replays without it; the message's row points at it (`log_edit` 1): forwarded after a
  restart, the message goes with its new text.
* The deleted one's row is `deleted` 1, its parts gone: its menu offers nothing to do with it.

### S3. Done on the phone

On the phone: delete a message of the test group for yourself; clear another chat; delete a third.

* The message deleted for us is taken out of the conversation, with the notice "A message was
  deleted for you on another device."
* The cleared chat's conversation is emptied but for "The chat was cleared on another device.";
  reopened, or after a restart, it is filled from the logs after that notice only, though the logs
  keep what came before. Its rows are gone from the table.
* The deleted chat's conversation is emptied but left open, "The chat was deleted on another
  device." written to it and its log; its buddy-list entry stays.
* Linking the device anew (a full sync) does none of this again for what was done long ago.
## Media, files and links

### M1. The window of information about a person or group

In a conversation with the test partner, press Ctrl+O (Get Info), or choose Get Info from the
partner's menu in the buddy list; for the test group, Get Info from its menu in the buddy list.

* A window titled with their name opens, with their picture as its icon, and the tabs
  "Information", "Photos and Videos", "Files", "Voice and Music" and "Links". Pidgin's own
  "Retrieving..." window does not stay open.
* "Information" says "Asking WhatsApp..." at first, then what WhatsApp tells: the picture (no
  bigger than 320 pixels), the phone number, names, the hidden ID, the wa.me link, when last seen;
  for the group its name, settings, invite link and members. Pidgin stays responsive however the
  window is sized.
* Get Info again brings the open window up at "Information"; "Media, Files and Links..." (the
  buddy list's menu, or Conversation > More) brings it up, or opens it, at "Photos and Videos".
* Each other tab is filled when first chosen.
* Each of these lists the lines of the conversation's logs with such a thing, newest first, each after
  the date of its log: pictures and videos with their previews and links, documents with theirs,
  voice messages, and lines with web links. At most 200; then a line says the logs have more.
* A tab of a kind the logs have none of says so.
* A link clicked opens (or fetches, then opens) its file, as in the conversation.
* Chosen again, the window is brought up, not opened twice; closed, it is gone; with the plug-in
  unloaded, it closes.
* The same for a contact, from their menu in the buddy list.
## Blocking

### B1. Blocking a contact

In the buddy list, right-click the second account's buddy (add it first, if need be), and pick
"Block"; then "Unblock".

* WhatsApp has them blocked: the phone lists them under blocked contacts, and messages from them
  stop coming; unblocked, they come again.
* Only they are blocked: everyone blocked before stays blocked (compare the phone's list before
  and after). The account's privacy setting is "Block only the users below" from the first
  connection on.
* A failure is in the debug log, and Pidgin's list of those blocked goes back to WhatsApp's once
  the list is fetched; if it cannot be, the debug log says so, and it is tried again each minute.

Since: with the account's privacy setting at libpurple's default, "Allow all users", libpurple's
"Block" emptied the list first, and every contact blocked before was unblocked on WhatsApp.

### B2. Blocking elsewhere

Block a contact from the phone, then unblock them.

* Pidgin's list of those blocked (Tools > Privacy) follows each, without a restart.
* After a restart, the list is WhatsApp's as it is then.

### B3. Blocking a message's sender

Right-click a message of the second account's in the test group; pick "Block <its name>". Right-click
it again, and pick "Unblock <its name>".

* No dialog asks first. WhatsApp has them blocked: the phone lists them under blocked contacts,
  and Pidgin's list of those blocked (Tools > Privacy) has them; one request goes out (debug log:
  `Blocking <jid> from a message's menu`), and no one blocked before is unblocked. Unblocked, they
  are taken off both lists.
* Blocked, a message they send to this account directly does not come; unblocked, it does.
  WhatsApp does not hold back what they write in a group shared with them: their messages in the
  test group keep coming either way.
* A message of ours has neither item.
## Forwarding

### F1. Forwarding within WhatsApp

Right-click a message of the test group, one with text, then a photo; pick "Forward...". In the
dialog, type part of the test group's name, and check the full label of what is left: another
chat may have the same name. Tick it; type part of the name of the buddy that is the second
account, in this WhatsApp account's buddy list (not a buddy of another account in Pidgin), tick
that too, and press OK.

* Typing narrows the list to the labels with what is typed; the one ticked first stays ticked
  while the list shows only the second. With none ticked, Enter forwards to the one picked.

Forward one more, typing a few letters that leave several in the list, then pressing Down and Up
in the field, past both ends too.

* The one picked moves down and up the list, scrolled to; the text typed and the cursor stay in
  the field, and at either end the pick stays put. Enter forwards to the one picked.

* Each arrives at both, marked "Forwarded" on the phone and in the second account; the photo as a
  photo, with its caption.
* The test group shows ours once sent, "Forwarded" over it, with any echo setting but "never":
  "internal" too, as nothing typed is echoed by libpurple.
* A message of ours forwards as well; one cached no more has no "Forward..." item.
* A message edited just now has the item too, clicked on its changed words or the others. After a
  restart, so has its line, with the edit made in it if the build keeps the messages in the
  database, else as first sent; the notice of the edit has none.
* With a community joined, look for it in the list: its own group, which takes no messages, is
  not there; its announcements group is, "— announcements" after the community's name. Chats of
  one name, as two groups called alike, are each labelled with their JIDs, not only the later.
* Under each group of this account, in grey, are its members by name, as on the phone: five at
  most, "and N more" after them, "You" last. Typing a member's name finds the groups with them.
* Each entry has its protocol's icon before it, as in the buddy list; other accounts' buddies
  and chats have the protocol and the account after their names, "(Telegram: +1...)".

Since: a community and its announcements group were both listed by the community's name, one of
them with its JID and the other without; groups called alike could be told apart only by JID.

### F2. Forwarding to another account

Forward a message with text, then a photo, to a buddy of another account (an XMPP or Telegram
one, say), and to a chat of another account that is open.

* The buddy gets "Forwarded from <sender>:" and the text, in bold over it; the photo follows as a
  file sent, where the protocol takes files from a buddy, under its own name.
* To a chat whose protocol takes files there (a Telegram group, say), the text goes, then the
  photo as a file sent to the chat (tdlib-purple sends it as a document, a link without a
  preview, unless its account option "Send a file as a picture, video or voice message when it
  is one" is on). To one of a protocol that does not, the conversation the
  message is in says the file was not forwarded there: files cannot be sent there.
* A chat of another account in the buddy list, but closed (a Telegram group, say), is offered
  too: forwarded to, it opens, and the text is sent there once it is entered. Log: `Entering
  <chat> of <account>, to forward message <id> there`, then `Forwarding message <id> to ...`.
  One that cannot be entered within a minute is told as such in the conversation the message is
  in. Another chat of that account joined by hand meanwhile gets nothing: the forward waits for
  its own chat, by name. Two forwards to one closed chat both arrive. A closed chat of IRC or
  XMPP, or one left with its window still open, says under it "Not joined: forwarding joins the
  room"; forwarded to, the room is joined, and stays so. A closed group of Telegram, WhatsApp or
  Google Chat says nothing so: entering it only opens its window.
* A location or a contact goes as the text it is shown with, a location's position under it as a
  `geo:<latitude>,<longitude>` URI.
* The file is downloaded into `whatsapp-forwarded/<its SHA-256>/` in purple's directory, or, built
  with the media of PR #318, into its cache (`whatsapp-media/<its SHA-256>/`), and stays there:
  forwarded again, to any destination, it is not downloaded again (no download in the debug
  log); built with the media of PR #318, nor is one downloaded already for its message (shown,
  or clicked), which without them is downloaded once more, for forwarding. Only the cache is
  pruned (see P15 there). A transfer cancelled, or failed, is told in the conversation the
  message is in.

## Groups

### G1. Members coming and going

With the test group's conversation open, add a member from the phone (the second account, say),
remove them, and add them again; have them leave by themselves.

* Each is told in a line of the conversation, and logged: "You added X.", "You removed X.", "X
  left.", in the names the buddy list has for them.
* The list of members follows each change, without the conversation being closed and opened
  again.

Since: a group's members were known only as they were when its conversation was opened.

### G2. Name and description

Rename the test group from the phone, and change its description; then remove the description.

* Each is told in a line: "You renamed the group to „...“.", "You changed the group's
  description to: ...", "You removed the group's description."
* The group's entry in the buddy list takes the new name.

### G3. A group's change with its conversation closed

Close the test group's conversation, and add or remove a member from the phone.

* No conversation opens; opened later, the group's list of members is the one it has now.

### G4. Being added to a group

Have the second account create a group with this account in it, or add this account to one.

* The group is in the buddy list at once, as the groups this account was in already are; its
  conversation, if it is open by then (as with "Automatically join all chats"), says who added us.
  That is told once: a conversation opened later does not say it.

## Formatting

### T1. Formatting received

From the phone, send the test group a message using each of WhatsApp's formats: *bold*,
_italic_, ~strikethrough~, `code`, a block between ``` on lines of its own, and a line starting
with "> "; and one with marks that are not formatting, as in `2*3*4` or `snake_case_name`.

* Each is shown as such, without its marks: bold, italic, struck through, in a monospace font; the
  quote's line after a grey bar.
* The block of code keeps its lines and spaces, and nothing in it is formatted.
* Marks between letters or digits stay as written.

### T2. Formatting sent

Type a message in Pidgin with its toolbar: a word in bold, one in italic, one struck through, one
underlined; select a word with the space after it before making it bold.

* The phone shows the bold, italic and struck-through words as such; the underlined one plain.
* The word selected with its space is bold too: the mark is put before the space.
* The conversation in Pidgin shows the message as typed.

## Files and pictures

### F1. Pasting

Copy a picture in an image viewer, and a few files in a file manager, other than JPEG or PNG
pictures, MP4 videos (which go as photos and videos, placeholders `[Image#N]` and `[Video#N]`);
paste each into a message, with some text before the first placeholder and after each one, and
send.

* Each goes into the input field at the cursor as a thumbnail five lines of its font tall, its
  placeholder (`[Image#1]` for the picture, `[name#2]` for a file) and path in its tooltip: the
  picture itself, the thumbnail the file manager keeps, or one the thumbnailer for its type makes
  (`Making a thumbnail of <path>` in the log), which takes the place of the placeholder's text once
  made. A file with none stays its placeholder's text. The log says `Pasted <path> as <placeholder>`.
* Backspace after a thumbnail takes it out, leaving no "[Image#1]" text behind. (Paste the
  picture again before sending.)
* The message arrives on the phone in parts: the text before the first placeholder as a message of
  its own, the picture as a photo, the files as files, each with the text after it as its caption.
* Pidgin shows each part sent: the file's name in italics, with its caption.

### F2. Dropping

Drop a file from a file manager onto the input field.

* It gets its placeholder at the cursor, and arrives when the message is sent.

### F3. As a file, under another name

Paste a picture, and note its number in the thumbnail's tooltip (`[Image#1]`). Take the thumbnail
out with Backspace, type `[shot.png#1]` in its place, with that number, and send.

* It arrives as a file named `shot.png`, not as a photo.
* A placeholder of a number never pasted stays text.
* A file other than a picture or video whose name has `#`, `[` or `]` gets them as `_` in its
  placeholder, and goes under its own name. (A JPEG or PNG picture, `a#b.jpg` say, gets `[Image#N]`
  and goes as a photo; an MP4 video gets `[Video#N]` and goes as a video. Other pictures, a GIF
  say, are files like any other.)

### F4. Pasting without Pidgin's window

In Finch, with files copied in a file manager, send `?paste`.

* A line says the placeholders, to be written into the message; the files go with it as in F1.
* Without `xclip` in `PATH`, the line says it is needed.

## Contacts and locations

### C1. A shared contact

From the phone, share a contact with the test group, and then two at once.

* The message says the contact's name and phone numbers, as before, and after them a link to its
  vCard, saved in `~/.purple/whatsapp-contacts/`, named after the contact and the message.
* Clicking the link opens the vCard in the desktop's address book, also where the contact's name
  has spaces or letters beyond ASCII. Each of two contacts shared at once has a link of its own.

### C2. A shared location

From the phone, share a location with the test group.

* The message says the place, its address and the map's address, as before, and after them its
  coordinates as a link.
* Clicking the coordinates opens the location in the desktop's map (the program for `geo:` URIs).
* In Finch, the link is `geo:<latitude>,<longitude>` as written.

## Links to WhatsApp

### W1. A link to a phone number

With `purple-gowhatsapp-wa-link` installed as the desktop's handler of `whatsapp:` links (its
`.desktop` file), open `whatsapp://send?phone=<the second account's number>&text=Hello` from a
web browser, or run `purple-gowhatsapp-wa-link 'whatsapp://send?phone=...&text=Hello'`.

* The conversation with that number opens, or comes to the front, with "Hello" in its input field.
* Without a WhatsApp account connected, a dialog says so; without libpurple running, a desktop
  notification.

### W2. A group's invitation

Open a group's invite link as `whatsapp://chat?code=<the code from its https://chat.whatsapp.com/ link>`.

* A dialog asks whether to join the group, named; "Join" joins it, and its conversation opens.
* An invalid code is told in a dialog.

## The buddy list

### L1. A stranger who writes

Have a number that is not in the phone's address book, and not in the buddy list, write to this
account (the second account, removed from the address book and from the buddy list first, will
do: a buddy already listed keeps the group it is in).

* They appear in the buddy list under "Whatsapp: not in contacts", by the name they chose.
* Added to the phone's address book, they move into "Whatsapp" the next time the contacts are
  fetched (`?contacts`, or the next connection if the account fetches the contacts after logging
  in); one the user put in another group stays there.

### L2. Contacts by their hidden IDs

WhatsApp takes a person's hidden ID (`...@lid`) where Pidgin has their number. Connect, with
Pidgin's debug log kept (`pidgin -d`) and "Download user profile pictures" in the account's settings
set to "preview", and have the second account come online, write, and change its picture. In a group,
reply to a text and with a picture to messages of others.

* The log has `<presence ... to="...@lid" type="subscribe">` for the contacts whose hidden ID is
  known, and presences come in answer; contacts online in the phone are so in the buddy list, and
  those who go offline follow.
* Pointing at a contact who went offline shows "Last seen", in local time.
* The second account is told that we are typing.
* Its new picture appears in the buddy list, with no reconnection.
* The phone shows each reply with the message answered over it, under its sender's name.
* No conversation or buddy named by a hidden ID appears.

Since: online statuses were asked for by numbers, and none came; a changed picture was asked for as
one we have already, and would have been set for the hidden ID, which no buddy has.

### L3. Contacts' pictures

In the account's settings, set "Download user profile pictures" to "preview", and connect with
Pidgin's debug log kept.

* A new account has "preview" chosen already; in Finch, "no".
* The buddy list shows the contacts' pictures, coming one a second or so; Pidgin answers at once
  meanwhile. Connected again, those not changed are not downloaded again.
* A contact's new picture replaces the old one; one taken away is shown no more.
* With "no" chosen while they come, no more are asked for.
* The pictures put in `~/.purple/icons` during this test are JPEG, a few PNG, of 640 by 640 at most (those
  there from before are kept as they were).
* With the account's proxy set, the pictures come through it.
* "Get Info" shows the contact's picture as before.

Since: they came to Pidgin not looked at, however big, past the proxy, all at once.
