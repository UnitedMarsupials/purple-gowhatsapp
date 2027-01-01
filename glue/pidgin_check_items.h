#pragma once

#include <purple.h>

/*
 * Menu items for settings which are on or off: named the same either way, in Pidgin with a check
 * box saying which it is, and a tooltip saying what picking the item will do. libpurple knows no
 * such items: Pidgin makes plain ones, and they are replaced as their menu is shown. Without
 * Pidgin, or should some of GTK not be found, "[x] " or "[ ] " is put before the name.
 */
typedef struct {
    gboolean checked;
    const char *tooltip;
    int value; // the setting picking it makes
} gowhatsapp_check_item;

/*
 * The menu's action, whose callback gets the item, as its data: one of those which stay as long as
 * the plug-in does, since a menu may be used after its actions are freed.
 */
PurpleMenuAction *gowhatsapp_check_action(const char *label, const gowhatsapp_check_item *item, PurpleCallback callback);

// The value of the item picked, for the callback
int gowhatsapp_check_value(gconstpointer data);

struct _GtkWidget;
// An item with a check box for a menu made here, not by Pidgin; NULL if the data is not of such an action, or there is no Pidgin
struct _GtkWidget *gowhatsapp_pidgin_check_widget(const char *label, gconstpointer data);

void gowhatsapp_pidgin_check_items_init(PurplePlugin *plugin);
void gowhatsapp_pidgin_check_items_uninit(void);
