#include "pidgin_paste.h"
#include "gowhatsapp.h"
#include "libwhatsmeow.h"

#ifdef GOWHATSAPP_PIDGIN_UI
#include <gmodule.h>
#include <glib/gstdio.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
// Pidgin 2 is built on GTK 2, whose headers use what GLib has deprecated since
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
#include <gtkconv.h>
#include <gtkimhtml.h>
G_GNUC_END_IGNORE_DEPRECATIONS

static void *(*p_pidgin_conversations_get_handle)(void);
static GType (*p_gtk_text_view_get_type)(void);
static GType (*p_gtk_widget_get_type)(void);
static GtkClipboard *(*p_gtk_widget_get_clipboard)(GtkWidget *widget, GdkAtom selection);
static gchar **(*p_gtk_clipboard_wait_for_uris)(GtkClipboard *clipboard);
static GdkPixbuf *(*p_gtk_clipboard_wait_for_image)(GtkClipboard *clipboard);
static void (*p_gtk_text_buffer_insert_at_cursor)(GtkTextBuffer *buffer, const gchar *text, gint len);
static void (*p_gtk_drag_finish)(GdkDragContext *context, gboolean success, gboolean del, guint32 time_);
static GdkAtom (*p_gdk_atom_intern)(const gchar *atom_name, gboolean only_if_exists);
static void (*p_gtk_widget_grab_focus)(GtkWidget *widget);
static gboolean (*p_gdk_pixbuf_save)(GdkPixbuf *pixbuf, const char *filename, const char *type, GError **error, ...);

#define LOOK_UP(module, name) g_module_symbol(module, #name, (gpointer *)&p_##name)

static gboolean ui_available = FALSE;
static guint connect_source = 0;
static guint paste_signal = 0, drop_signal = 0;
static gulong paste_hook = 0, drop_hook = 0;
static char *picture_directory = NULL; // pictures of the clipboard's, saved to be sent

static gboolean is_ours(PurpleConversation *conv) {
    return conv != NULL && purple_strequal(purple_account_get_protocol_id(purple_conversation_get_account(conv)), GOWHATSAPP_PRPL_ID);
}

// The conversation whose input field the widget is
static PurpleConversation *entry_conversation(GtkWidget *widget) {
    for (GList *c = purple_get_conversations(); widget != NULL && c != NULL; c = c->next) {
        PidginConversation *gtkconv = is_ours(c->data) ? PIDGIN_CONVERSATION((PurpleConversation *)c->data) : NULL;
        if (gtkconv != NULL && gtkconv->entry == widget) {
            return c->data;
        }
    }
    return NULL;
}

// The chat a conversation is with, as Go knows it
static const char *chat_of(PurpleConversation *conv) {
    if (purple_conversation_get_type(conv) == PURPLE_CONV_TYPE_CHAT) {
        return purple_conversation_get_data(conv, "name");
    }
    return purple_conversation_get_name(conv);
}

/*
 * Pidgin's own handlers of a signal run before any connected later, and its paste stops the
 * signal: the plug-in's emission hook, which runs before them all, takes such an emission over by
 * blocking them, and its own handler, connected last, unblocks them and stops the emission. As
 * tdlib-purple does.
 */
typedef struct {
    GtkWidget *widget;
    guint signal;
    const char *name;
    gulong own_handler;
    GArray *blocked;
} takeover;

static void taken_over(takeover *taken) {
    if (taken->blocked->len == 0) {
        return;
    }
    for (guint i = 0; i < taken->blocked->len; i++) {
        g_signal_handler_unblock(taken->widget, g_array_index(taken->blocked, gulong, i));
    }
    g_array_set_size(taken->blocked, 0);
    g_signal_stop_emission_by_name(taken->widget, taken->name);
}

static void takeover_free(gpointer data) {
    takeover *taken = data;
    g_array_free(taken->blocked, TRUE);
    g_free(taken);
}

static char *takeover_key(const char *name) {
    return g_strconcat("gowhatsapp-takeover-", name, NULL);
}

static void watch_signal(GtkWidget *widget, guint signal, const char *name) {
    char *key = takeover_key(name);
    if (signal != 0 && g_object_get_data(G_OBJECT(widget), key) == NULL) {
        takeover *taken = g_new0(takeover, 1);
        taken->widget = widget;
        taken->signal = signal;
        taken->name = name;
        taken->blocked = g_array_new(FALSE, FALSE, sizeof(gulong));
        taken->own_handler = g_signal_connect_swapped(widget, name, G_CALLBACK(taken_over), taken);
        g_object_set_data_full(G_OBJECT(widget), key, taken, takeover_free);
    }
    g_free(key);
}

static void unwatch_signal(GtkWidget *widget, const char *name) {
    char *key = takeover_key(name);
    takeover *taken = g_object_get_data(G_OBJECT(widget), key);
    if (taken != NULL) {
        for (guint i = 0; i < taken->blocked->len; i++) {
            g_signal_handler_unblock(widget, g_array_index(taken->blocked, gulong, i));
        }
        g_signal_handler_disconnect(widget, taken->own_handler);
        g_object_set_data(G_OBJECT(widget), key, NULL);
    }
    g_free(key);
}

// The emission under way is the plug-in's from here on; FALSE if the widget is not watched for it
static gboolean take_over(GtkWidget *widget, const char *name) {
    char *key = takeover_key(name);
    takeover *taken = g_object_get_data(G_OBJECT(widget), key);
    g_free(key);
    if (taken == NULL) {
        return FALSE;
    }
    g_signal_handler_block(widget, taken->own_handler);
    gulong handler;
    while ((handler = g_signal_handler_find(widget, G_SIGNAL_MATCH_ID | G_SIGNAL_MATCH_UNBLOCKED, taken->signal, 0, NULL, NULL, NULL)) != 0) {
        g_signal_handler_block(widget, handler);
        g_array_append_val(taken->blocked, handler);
    }
    g_signal_handler_unblock(widget, taken->own_handler);
    return TRUE;
}

// The local paths among the URIs
static GPtrArray *local_paths(gchar **uris) {
    GPtrArray *paths = g_ptr_array_new_with_free_func(g_free);
    for (gchar **uri = uris; uri != NULL && *uri != NULL; uri++) {
        char *path = g_filename_from_uri(*uri, NULL, NULL);
        if (path != NULL && g_file_test(path, G_FILE_TEST_IS_REGULAR)) {
            g_ptr_array_add(paths, path);
        } else {
            g_free(path);
        }
    }
    return paths;
}

// Each file numbered for the conversation, its placeholder written into the input field at the cursor
static void insert_placeholders(PurpleConversation *conv, GPtrArray *paths, gboolean temporary) {
    PidginConversation *gtkconv = PIDGIN_CONVERSATION(conv);
    for (guint i = 0; i < paths->len; i++) {
        char *placeholder = gowhatsapp_go_paste_file(purple_conversation_get_account(conv), (char *)chat_of(conv), g_ptr_array_index(paths, i), temporary);
        char *text = g_strconcat(placeholder, " ", NULL);
        purple_debug_info(GOWHATSAPP_NAME, "Pasted %s as %s.\n", (char *)g_ptr_array_index(paths, i), placeholder);
        p_gtk_text_buffer_insert_at_cursor(gtkconv->entry_buffer, text, -1);
        g_free(text);
        free(placeholder);
    }
}

// A picture of the clipboard's, saved to a file of its own to be sent
static char *save_picture(GdkPixbuf *picture) {
    if (picture_directory == NULL) {
        picture_directory = g_dir_make_tmp("whatsapp-pasted-XXXXXX", NULL);
    }
    if (picture_directory == NULL) {
        return NULL;
    }
    static guint count = 0;
    char *name = g_strdup_printf("image-%u.png", ++count);
    char *path = g_build_filename(picture_directory, name, NULL);
    g_free(name);
    if (!p_gdk_pixbuf_save(picture, path, "png", NULL, NULL)) {
        g_free(path);
        return NULL;
    }
    return path;
}

/*
 * Pasted into an input field: the files copied, as a file manager copies them, or else a picture,
 * go in as placeholders; anything else, as Pidgin pastes it.
 */
static gboolean pasting_clipboard(GSignalInvocationHint *hint, guint count, const GValue *params, gpointer data) {
    GtkWidget *entry = count > 0 ? g_value_get_object(&params[0]) : NULL;
    PurpleConversation *conv = entry_conversation(entry);
    GtkClipboard *clipboard = conv != NULL ? p_gtk_widget_get_clipboard(entry, GDK_SELECTION_CLIPBOARD) : NULL;
    if (clipboard == NULL) {
        return TRUE;
    }
    gchar **uris = p_gtk_clipboard_wait_for_uris(clipboard);
    GPtrArray *paths = local_paths(uris);
    g_strfreev(uris);
    if (paths->len > 0) {
        if (take_over(entry, "paste-clipboard")) {
            insert_placeholders(conv, paths, FALSE);
        }
    } else {
        GdkPixbuf *picture = p_gtk_clipboard_wait_for_image(clipboard);
        char *path = picture != NULL ? save_picture(picture) : NULL;
        if (path != NULL && take_over(entry, "paste-clipboard")) {
            g_ptr_array_add(paths, path);
            insert_placeholders(conv, paths, TRUE);
        } else if (path != NULL) {
            g_unlink(path);
            g_free(path);
        }
        if (picture != NULL) {
            g_object_unref(picture);
        }
    }
    g_ptr_array_free(paths, TRUE);
    // kept for the next paste
    return TRUE;
}

// Dropped onto an input field: files go in as placeholders
static gboolean dropping_data(GSignalInvocationHint *hint, guint count, const GValue *params, gpointer data) {
    if (count < 7) {
        return TRUE;
    }
    GtkWidget *widget = g_value_get_object(&params[0]);
    PurpleConversation *conv = entry_conversation(widget);
    GtkSelectionData *selection = g_value_get_boxed(&params[4]);
    if (conv == NULL || selection == NULL || selection->length <= 0 || selection->target != p_gdk_atom_intern("text/uri-list", FALSE)) {
        return TRUE;
    }
    char *list = g_strndup((const char *)selection->data, selection->length);
    gchar **uris = g_uri_list_extract_uris(list);
    g_free(list);
    GPtrArray *paths = local_paths(uris);
    g_strfreev(uris);
    if (paths->len > 0 && take_over(widget, "drag-data-received")) {
        p_gtk_drag_finish(g_value_get_object(&params[1]), TRUE, FALSE, g_value_get_uint(&params[6]));
        insert_placeholders(conv, paths, FALSE);
        p_gtk_widget_grab_focus(widget);
    }
    g_ptr_array_free(paths, TRUE);
    return TRUE;
}

static void watch_conversation(PidginConversation *gtkconv) {
    PurpleConversation *conv = gtkconv != NULL ? gtkconv->active_conv : NULL;
    if (is_ours(conv) && gtkconv->entry != NULL) {
        watch_signal(gtkconv->entry, paste_signal, "paste-clipboard");
        watch_signal(gtkconv->entry, drop_signal, "drag-data-received");
    }
}

static void conversation_displayed(PidginConversation *gtkconv, gpointer data) {
    watch_conversation(gtkconv);
}

// Pidgin registers its conversation window's signals after protocol plug-ins are loaded
static gboolean connect_signals(gpointer plugin) {
    connect_source = 0;
    paste_signal = g_signal_lookup("paste-clipboard", p_gtk_text_view_get_type());
    drop_signal = g_signal_lookup("drag-data-received", p_gtk_widget_get_type());
    paste_hook = paste_signal ? g_signal_add_emission_hook(paste_signal, 0, pasting_clipboard, NULL, NULL) : 0;
    drop_hook = drop_signal ? g_signal_add_emission_hook(drop_signal, 0, dropping_data, NULL, NULL) : 0;
    purple_signal_connect(p_pidgin_conversations_get_handle(), "conversation-displayed", plugin, PURPLE_CALLBACK(conversation_displayed), NULL);
    for (GList *c = purple_get_conversations(); c != NULL; c = c->next) {
        if (is_ours(c->data)) {
            watch_conversation(PIDGIN_CONVERSATION((PurpleConversation *)c->data));
        }
    }
    return FALSE;
}

void gowhatsapp_pidgin_paste_init(PurplePlugin *plugin) {
    if (!purple_strequal(purple_core_get_ui(), "gtk-gaim")) {
        return;
    }
    GModule *self = g_module_open(NULL, 0);
    if (self == NULL) {
        return;
    }
    ui_available =
        LOOK_UP(self, pidgin_conversations_get_handle) &&
        LOOK_UP(self, gtk_text_view_get_type) &&
        LOOK_UP(self, gtk_widget_get_type) &&
        LOOK_UP(self, gtk_widget_get_clipboard) &&
        LOOK_UP(self, gtk_clipboard_wait_for_uris) &&
        LOOK_UP(self, gtk_clipboard_wait_for_image) &&
        LOOK_UP(self, gtk_text_buffer_insert_at_cursor) &&
        LOOK_UP(self, gtk_drag_finish) &&
        LOOK_UP(self, gdk_atom_intern) &&
        LOOK_UP(self, gtk_widget_grab_focus) &&
        LOOK_UP(self, gdk_pixbuf_save);
    g_module_close(self);
    if (!ui_available) {
        purple_debug_warning(GOWHATSAPP_NAME, "Pidgin's functions not found, pasting files is left to ?paste.\n");
        return;
    }
    connect_source = g_idle_add(connect_signals, plugin);
}

void gowhatsapp_pidgin_paste_uninit(void) {
    // the conversation signal is disconnected with the plug-in's others
    if (connect_source) {
        g_source_remove(connect_source);
        connect_source = 0;
    }
    if (paste_hook) {
        g_signal_remove_emission_hook(paste_signal, paste_hook);
        paste_hook = 0;
    }
    if (drop_hook) {
        g_signal_remove_emission_hook(drop_signal, drop_hook);
        drop_hook = 0;
    }
    for (GList *c = purple_get_conversations(); ui_available && c != NULL; c = c->next) {
        PidginConversation *gtkconv = is_ours(c->data) ? PIDGIN_CONVERSATION((PurpleConversation *)c->data) : NULL;
        if (gtkconv != NULL && gtkconv->entry != NULL) {
            unwatch_signal(gtkconv->entry, "paste-clipboard");
            unwatch_signal(gtkconv->entry, "drag-data-received");
        }
    }
    if (picture_directory != NULL) {
        // the pictures saved go with it
        GDir *dir = g_dir_open(picture_directory, 0, NULL);
        const char *name;
        while (dir != NULL && (name = g_dir_read_name(dir)) != NULL) {
            char *path = g_build_filename(picture_directory, name, NULL);
            g_unlink(path);
            g_free(path);
        }
        if (dir != NULL) {
            g_dir_close(dir);
        }
        g_rmdir(picture_directory);
        g_free(picture_directory);
        picture_directory = NULL;
    }
    ui_available = FALSE;
}

#else
// built without Pidgin's headers: ?paste only

void gowhatsapp_pidgin_paste_init(PurplePlugin *plugin) {
}

void gowhatsapp_pidgin_paste_uninit(void) {
}

#endif
