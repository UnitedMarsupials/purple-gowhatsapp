#pragma once

#include <purple.h>

struct _GtkIMHtml; // Pidgin's, without needing its headers here
struct _GtkTextTag;

/*
 * In Pidgin's windows, what is being done with a link clicked, said in grey right after it, with
 * a spinner, and taken off again. It is said on the screen only, never logged.
 * Each is known by a key of the caller's; one not known, as where there is no such window, or
 * NULL, is passed over by all but the first two of these.
 */

// The link being acted on, wherever it is shown, as in a window of the log's: what is begun meanwhile is said after it; NULL once it is not
void gowhatsapp_pidgin_progress_link(struct _GtkIMHtml *imhtml, struct _GtkTextTag *link);
// Begun, once it lasts long enough to be read: shown after the link being acted on, or, if there is none, or it is gone, after one to the URL in the message so marked in the conversation, or, no message being so marked, after the only one there, or else at the end of the message
void gowhatsapp_pidgin_progress_start(PurpleConversation *conv, const char *key, const char *url, const char *mark_name, const char *text);
// Gone on to something else, said at once; the number of the click it is said for, 0 if none
unsigned gowhatsapp_pidgin_progress_say(const char *key, const char *text);
// Over: the last word stays for a while, without the spinner; NULL if there is none, which may still be followed by more to say in the same turn of the main loop. Passed over if there was another click since the one so numbered; 0 for whichever was the last
void gowhatsapp_pidgin_progress_end(const char *key, unsigned number, const char *text);
// All taken off, as the plug-in is unloaded
void gowhatsapp_pidgin_progress_uninit(void);
