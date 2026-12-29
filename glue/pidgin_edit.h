#pragma once

#include <purple.h>

/*
 * What only Pidgin's conversation window can do with edits: write an edited message over its
 * earlier version, and edit a message of ours in the conversation's input field.
 * Pidgin's and GTK's functions are looked up at run time, not linked against, so Finch, Spectrum,
 * BitlBee and others can still load the plug-in.
 * Without Pidgin (or built without its headers), all of this does nothing.
 */

// The comment after a message logged, saying which message it is: <!--gowhatsapp-message ID-->
#define GOWHATSAPP_LOG_MARKER_START "<!--gowhatsapp-message "
#define GOWHATSAPP_LOG_MARKER_END "-->"
// an edit's notice in the log: the new text after this, the edited message's ID in a comment after it
#define GOWHATSAPP_TEXT_MARKER "<!--gowhatsapp-text-->"
#define GOWHATSAPP_EDIT_MARKER_START "<!--gowhatsapp-edit "
// where a chat was cleared or deleted on another device: the logs before it are not filled in
#define GOWHATSAPP_CLEARED_MARKER "<!--gowhatsapp-cleared-->"

// An edit's new HTML, its words compared with the earlier HTML's: those added and removed marked in colours
char *gowhatsapp_mark_changes(const char *previous_html, const char *html, const char *removed_color, const char *added_color);

// Looks Pidgin up, and follows what its conversation window writes once it can
void gowhatsapp_pidgin_edit_init(PurplePlugin *plugin);
void gowhatsapp_pidgin_edit_uninit(void);
struct gowhatsapp_message;
// A message of the phone's history, written to a log of its own; with no ID, the answer's end
void gowhatsapp_pidgin_history_logged(struct gowhatsapp_message *gwamsg);
// Whether conversations are filled from their logs, and scrolled back into the phone's history
gboolean gowhatsapp_pidgin_history_available(void);
// Forgets the answers of the phone an account was getting, as its connection closes
void gowhatsapp_pidgin_history_forget(PurpleAccount *account);
// The conversation emptied, filled anew from its logs after the notice that it was cleared
void gowhatsapp_pidgin_history_cleared(PurpleConversation *conv);

// The message with this ID is being written into a conversation, which marks where it is; NULL once it is written
void gowhatsapp_pidgin_writing_message(const char *id);

// The next message written into a conversation, libpurple's echo of one sent, has this ID (none if NULL)
void gowhatsapp_pidgin_echo_message(const char *id);

// What is written into a conversation meanwhile goes to its log only
void gowhatsapp_pidgin_log_only(gboolean log_only);

// Writes the message's new text over its earlier version, the changes marked; FALSE if the conversation does not show it
gboolean gowhatsapp_pidgin_write_edit(PurpleConversation *conv, const char *id, const char *html);

// Writes the line of a message's reactions under it anew; see show_reactions in reactions.go for the text
void gowhatsapp_pidgin_show_reactions(PurpleConversation *conv, const char *id, const char *text);

struct _GtkWidget;
// Whether widgets, as a poll's, can be put into conversations under their messages
gboolean gowhatsapp_pidgin_can_show_message_widgets(void);
// Puts the widget right after the message, in place of any put there before; FALSE, letting go of it, if the message is not shown
gboolean gowhatsapp_pidgin_show_message_widget(PurpleConversation *conv, const char *id, struct _GtkWidget *widget);
// ...and takes it out, if there is one
void gowhatsapp_pidgin_remove_message_widget(PurpleConversation *conv, const char *id);
// Shows the poll's answers under its message, to vote by; see poll_text in poll_votes.go for the text, NULL for nothing
void gowhatsapp_pidgin_show_poll(PurpleConversation *conv, const char *id, const char *text);

// A message deleted for everyone: struck out where it stands if kept, else taken out
void gowhatsapp_pidgin_delete_message(PurpleConversation *conv, const char *id, gboolean keep);

// ...wiped from the logs, but kept: its text replaced by "(deleted)", as a tab filled from the logs shows it
void gowhatsapp_pidgin_blank_message(PurpleConversation *conv, const char *id);

// The message with this ID, written anew by someone else, ends where the named mark is
void gowhatsapp_pidgin_message_ends_at(PurpleConversation *conv, const char *id, const char *mark_name);

// The ID of the message being edited in the conversation's input field, if any, ending the edit
char *gowhatsapp_pidgin_take_edit(PurpleConversation *conv);

/*
 * Get Info in Pidgin: the window of information about a person or group, opened at its first tab,
 * which asks WhatsApp; FALSE where there is no such window (not Pidgin), Pidgin's own then shown.
 */
gboolean gowhatsapp_pidgin_open_info(PurpleAccount *account, const char *name);
// What WhatsApp told, in HTML, into that tab, if open and asking; dropped if closed since: FALSE without the window (not Pidgin)
gboolean gowhatsapp_pidgin_info_answer(PurpleAccount *account, const char *name, const char *html);

/*
 * Asks to pick from the labels, several to be ticked, in a dialog of Pidgin's whose list is
 * searched by typing; each label's details, if any (details or an item of it NULL for none), are
 * shown under it, in grey, and searched too; each account's protocol icon, if any, before it; then calls chosen with the indices picked, if any, and destroy with data.
 * FALSE, without Pidgin's window, and nothing asked.
 */
typedef void (*gowhatsapp_chosen_func)(GArray *indices, gpointer data);
gboolean gowhatsapp_pidgin_choose_from_list(const char *title, const char *prompt, const char *const *labels, const char *const *details, PurpleAccount *const *accounts, guint count, gowhatsapp_chosen_func chosen, gpointer data, GDestroyNotify destroy);

/*
 * Asks to pick one of the labels, as gowhatsapp_pidgin_choose_from_list does, with no ticks: Enter
 * takes the first one found by the search, Up and Down in the search's field move in the list.
 * The details are searched, not shown; each row's tooltip, if any, is its markup in tooltips.
 * What is found comes best first: the label starting with what is searched, then a word of it.
 * typed, if any, is in the field at first, selected, to be changed.
 * With typed_format, a button "As Typed" (and Ctrl+Enter in the field) takes what was typed, whatever is picked.
 * With typed_format (a "%s" in it, for the text typed, as markup), a row first says what was
 * typed, to be taken as it is. Calls chosen with the index picked, or -1 and the text typed, then
 * destroy with data. FALSE, without Pidgin's window, and nothing asked.
 */
typedef void (*gowhatsapp_chosen_one_func)(int index, const char *typed, gpointer data);
gboolean gowhatsapp_pidgin_choose_one(const char *title, const char *prompt, const char *const *labels, const char *const *details, const char *const *tooltips, guint count, const char *typed_format, const char *typed, gowhatsapp_chosen_one_func chosen, gpointer data, GDestroyNotify destroy);
// Read on another device of ours: the conversation shows none of its messages as unseen (see read_sync.go)
void gowhatsapp_pidgin_read_elsewhere(PurpleConversation *conv);
// How long, in seconds, a message sent from the conversation's input field is to stay, if it is to
// disappear: 0 for the account's own setting
guint gowhatsapp_pidgin_take_expiration(PurpleConversation *conv);
