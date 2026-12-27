#pragma once

#include "poll_draft.h"

/*
 * In Pidgin, a window to make a poll in: its question and answers, and whether several may be
 * chosen, as tdlib-purple's (pidgin-poll-window.h) has them, less what WhatsApp has not.
 * Sent, it closes, handing the draft over, unless the sender says why it cannot be sent; what
 * the draft lacks is said in it, in red, and it stays. GTK's functions are looked up at run time;
 * without them, there is no such window.
 */

// why the draft cannot be sent, freed by the caller, or NULL once it is on its way
typedef char *(*gowhatsapp_poll_send_cb)(const gowhatsapp_poll_draft *draft, gpointer data);

void gowhatsapp_pidgin_poll_window_load(void);
// closes the windows still open, which would call into the plug-in unloaded
void gowhatsapp_pidgin_poll_window_unload(void);
gboolean gowhatsapp_can_show_poll_window(void);
// FALSE if there is no window to show; data is let go of with destroy when the window closes
gboolean gowhatsapp_open_poll_window(const char *title, const gowhatsapp_poll_limits *limits, gowhatsapp_poll_send_cb send, gpointer data, GDestroyNotify destroy);
