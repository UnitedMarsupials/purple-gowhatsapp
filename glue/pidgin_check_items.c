#include "pidgin_check_items.h"
#include "gowhatsapp.h"

// the items of the menus made so far: what a menu's data is told by, never read before that
static GSList *known_items = NULL;
static gboolean shown_as_boxes = FALSE;

PurpleMenuAction *gowhatsapp_check_action(const char *label, const gowhatsapp_check_item *item, PurpleCallback callback) {
    if (g_slist_find(known_items, item) == NULL) {
        known_items = g_slist_prepend(known_items, (gpointer)item);
    }
    char *marked = shown_as_boxes ? g_strdup(label) : g_strconcat(item->checked ? "[x] " : "[ ] ", label, NULL);
    PurpleMenuAction *action = purple_menu_action_new(marked, callback, (gpointer)item, NULL);
    g_free(marked);
    return action;
}

int gowhatsapp_check_value(gconstpointer data) {
    return ((const gowhatsapp_check_item *)data)->value;
}

#ifdef GOWHATSAPP_PIDGIN_UI

#include <gmodule.h>
#include <gtk/gtk.h>

static GType (*p_gtk_widget_get_type)(void);
static GtkWidget *(*p_gtk_widget_get_parent)(GtkWidget *widget);
static void (*p_gtk_widget_show)(GtkWidget *widget);
static void (*p_gtk_widget_destroy)(GtkWidget *widget);
static void (*p_gtk_widget_set_tooltip_text)(GtkWidget *widget, const gchar *text);
static void (*p_gtk_container_remove)(GtkContainer *container, GtkWidget *widget);
static void (*p_gtk_menu_shell_insert)(GtkMenuShell *menu_shell, GtkWidget *child, gint position);
static GType (*p_gtk_menu_item_get_type)(void);
static const gchar *(*p_gtk_menu_item_get_label)(GtkMenuItem *menu_item);
static void (*p_gtk_menu_item_activate)(GtkMenuItem *menu_item);
static GtkWidget *(*p_gtk_check_menu_item_new_with_label)(const gchar *label);
static void (*p_gtk_check_menu_item_set_active)(GtkCheckMenuItem *check_menu_item, gboolean is_active);

#define LOOK_UP(module, name) g_module_symbol(module, #name, (gpointer *)&p_##name)

static guint show_signal = 0;
static gulong show_hook = 0;
static guint connect_source = 0;

// on an item with a box, the plain one it replaced, which it activates
#define PLAIN_ITEM_KEY "gowhatsapp-plain-item"

GtkWidget *gowhatsapp_pidgin_check_widget(const char *label, gconstpointer data) {
    if (!shown_as_boxes || data == NULL || g_slist_find(known_items, data) == NULL) {
        return NULL;
    }
    const gowhatsapp_check_item *item = data;
    GtkWidget *check = p_gtk_check_menu_item_new_with_label(label);
    // before anything is connected to it: this activates it
    p_gtk_check_menu_item_set_active((GtkCheckMenuItem *)check, item->checked);
    p_gtk_widget_set_tooltip_text(check, item->tooltip);
    return check;
}

// an item and its label hold each other until it is destroyed
static void delete_plain_item(gpointer item) {
    p_gtk_widget_destroy(item);
    g_object_unref(item);
}

/*
 * An item is shown with the rest of its menu, before that opens. Pidgin puts the action's data on
 * it: one of ours gives its place to an item with a box.
 */
static gboolean item_shown(GSignalInvocationHint *hint, guint count, const GValue *params, gpointer data) {
    GtkWidget *item = count > 0 ? g_value_get_object(&params[0]) : NULL;
    if (item == NULL || !g_type_check_instance_is_a((GTypeInstance *)item, p_gtk_menu_item_get_type())) {
        return TRUE;
    }
    GtkWidget *menu = p_gtk_widget_get_parent(item);
    GtkWidget *check = menu != NULL ? gowhatsapp_pidgin_check_widget(p_gtk_menu_item_get_label((GtkMenuItem *)item), g_object_get_data(G_OBJECT(item), "purplecallbackdata")) : NULL;
    if (check == NULL) {
        return TRUE;
    }
    gint place = g_list_index(((GtkMenuShell *)menu)->children, item);
    g_object_set_data_full(G_OBJECT(check), PLAIN_ITEM_KEY, g_object_ref(item), delete_plain_item);
    g_signal_connect_swapped(check, "activate", G_CALLBACK(p_gtk_menu_item_activate), item);
    p_gtk_container_remove((GtkContainer *)menu, item);
    p_gtk_menu_shell_insert((GtkMenuShell *)menu, check, place);
    p_gtk_widget_show(check);
    return TRUE;
}

// GTK's widgets may not have their signals yet as the plug-in loads
static gboolean connect_show(gpointer data) {
    connect_source = 0;
    show_signal = g_signal_lookup("show", p_gtk_widget_get_type());
    show_hook = show_signal ? g_signal_add_emission_hook(show_signal, 0, item_shown, NULL, NULL) : 0;
    shown_as_boxes = show_hook != 0;
    if (!shown_as_boxes) {
        purple_debug_warning(GOWHATSAPP_NAME, "No check boxes in menus: GTK's \"show\" is not found\n");
    }
    return FALSE;
}

void gowhatsapp_pidgin_check_items_init(PurplePlugin *plugin) {
    if (!purple_strequal(purple_core_get_ui(), "gtk-gaim") || show_hook != 0 || connect_source != 0) {
        return;
    }
    GModule *self = g_module_open(NULL, 0);
    if (self == NULL) {
        return;
    }
    gboolean found =
        LOOK_UP(self, gtk_widget_get_type) &&
        LOOK_UP(self, gtk_widget_get_parent) &&
        LOOK_UP(self, gtk_widget_show) &&
        LOOK_UP(self, gtk_widget_destroy) &&
        LOOK_UP(self, gtk_widget_set_tooltip_text) &&
        LOOK_UP(self, gtk_container_remove) &&
        LOOK_UP(self, gtk_menu_shell_insert) &&
        LOOK_UP(self, gtk_menu_item_get_type) &&
        LOOK_UP(self, gtk_menu_item_get_label) &&
        LOOK_UP(self, gtk_menu_item_activate) &&
        LOOK_UP(self, gtk_check_menu_item_new_with_label) &&
        LOOK_UP(self, gtk_check_menu_item_set_active);
    g_module_close(self);
    if (!found) {
        purple_debug_warning(GOWHATSAPP_NAME, "No check boxes in menus: some of GTK is not found\n");
        return;
    }
    connect_source = g_idle_add(connect_show, NULL);
}

void gowhatsapp_pidgin_check_items_uninit(void) {
    if (connect_source != 0) {
        g_source_remove(connect_source);
        connect_source = 0;
    }
    if (show_hook != 0) {
        g_signal_remove_emission_hook(show_signal, show_hook);
        show_hook = 0;
    }
    shown_as_boxes = FALSE;
    g_slist_free(known_items);
    known_items = NULL;
}

#else

struct _GtkWidget *gowhatsapp_pidgin_check_widget(const char *label, gconstpointer data) {
    return NULL;
}

void gowhatsapp_pidgin_check_items_init(PurplePlugin *plugin) {
}

void gowhatsapp_pidgin_check_items_uninit(void) {
    g_slist_free(known_items);
    known_items = NULL;
}

#endif
