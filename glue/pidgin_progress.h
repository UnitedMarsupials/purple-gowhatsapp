#pragma once

#include <purple.h>

/*
 * In Pidgin's conversation window, what is being done with a link clicked, said in grey right
 * after it, with a spinner, and taken off again. It is said on the screen only, never logged.
 * Each is known by a key of the caller's; one not known, as where there is no such window or
 * link, or NULL, is passed over by all but the first of these.
 */

// Begun: shown after the link, or else at the end of the message so marked, once it lasts long enough to be read
void gowhatsapp_pidgin_progress_start(PurpleConversation *conv, const char *key, const char *url, const char *mark_name, const char *text);
// Gone on to something else, said at once
void gowhatsapp_pidgin_progress_say(const char *key, const char *text);
// Over: the last word stays for a while, without the spinner; NULL if there is none, which may still be followed by more to say in the same turn of the main loop
void gowhatsapp_pidgin_progress_end(const char *key, const char *text);
// All taken off, as the plug-in is unloaded
void gowhatsapp_pidgin_progress_uninit(void);
