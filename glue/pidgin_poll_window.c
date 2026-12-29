#include "pidgin_poll_window.h"

#ifdef GOWHATSAPP_PIDGIN_UI

#include <gmodule.h>
#include <string.h>
#include <gtk/gtk.h>
#include <purple.h>
#include "gowhatsapp.h"

#define FRONT_END_FUNCTION(name) static __typeof__(&name) p_##name
#define LOOK_UP(module, name) g_module_symbol(module, #name, (gpointer *)&p_##name)

FRONT_END_FUNCTION(gtk_dialog_new_with_buttons);
FRONT_END_FUNCTION(gtk_dialog_get_content_area);
FRONT_END_FUNCTION(gtk_dialog_set_default_response);
FRONT_END_FUNCTION(gtk_window_set_default_size);
FRONT_END_FUNCTION(gtk_label_new);
FRONT_END_FUNCTION(gtk_label_new_with_mnemonic);
FRONT_END_FUNCTION(gtk_label_set_mnemonic_widget);
FRONT_END_FUNCTION(gtk_label_set_markup);
FRONT_END_FUNCTION(gtk_label_set_line_wrap);
FRONT_END_FUNCTION(gtk_misc_set_alignment);
FRONT_END_FUNCTION(gtk_entry_new);
FRONT_END_FUNCTION(gtk_entry_get_text);
FRONT_END_FUNCTION(gtk_check_button_new_with_mnemonic);
FRONT_END_FUNCTION(gtk_toggle_button_get_active);
FRONT_END_FUNCTION(gtk_button_new_with_mnemonic);
FRONT_END_FUNCTION(gtk_button_new_from_stock);
FRONT_END_FUNCTION(gtk_vbox_new);
FRONT_END_FUNCTION(gtk_hbox_new);
FRONT_END_FUNCTION(gtk_box_pack_start);
FRONT_END_FUNCTION(gtk_scrolled_window_new);
FRONT_END_FUNCTION(gtk_scrolled_window_set_policy);
FRONT_END_FUNCTION(gtk_scrolled_window_add_with_viewport);
FRONT_END_FUNCTION(gtk_container_set_border_width);
FRONT_END_FUNCTION(gtk_widget_set_sensitive);
FRONT_END_FUNCTION(gtk_widget_show_all);
FRONT_END_FUNCTION(gtk_widget_show);
FRONT_END_FUNCTION(gtk_widget_hide);
FRONT_END_FUNCTION(gtk_widget_destroy);
FRONT_END_FUNCTION(gtk_widget_grab_focus);

static gboolean found = FALSE;
// not parented to any window, so they outlive any conversation, though not the plug-in
static GSList *open_windows = NULL;

void gowhatsapp_pidgin_poll_window_load(void) {
    if (found || !purple_strequal(purple_core_get_ui(), "gtk-gaim")) {
        return;
    }
    GModule *self = g_module_open(NULL, 0);
    if (self == NULL) {
        return;
    }
    found = LOOK_UP(self, gtk_dialog_new_with_buttons) && LOOK_UP(self, gtk_dialog_get_content_area) &&
        LOOK_UP(self, gtk_dialog_set_default_response) && LOOK_UP(self, gtk_window_set_default_size) &&
        LOOK_UP(self, gtk_label_new) && LOOK_UP(self, gtk_label_new_with_mnemonic) &&
        LOOK_UP(self, gtk_label_set_mnemonic_widget) && LOOK_UP(self, gtk_label_set_markup) &&
        LOOK_UP(self, gtk_label_set_line_wrap) && LOOK_UP(self, gtk_misc_set_alignment) &&
        LOOK_UP(self, gtk_entry_new) && LOOK_UP(self, gtk_entry_get_text) &&
        LOOK_UP(self, gtk_check_button_new_with_mnemonic) && LOOK_UP(self, gtk_toggle_button_get_active) &&
        LOOK_UP(self, gtk_button_new_with_mnemonic) && LOOK_UP(self, gtk_button_new_from_stock) &&
        LOOK_UP(self, gtk_vbox_new) && LOOK_UP(self, gtk_hbox_new) && LOOK_UP(self, gtk_box_pack_start) &&
        LOOK_UP(self, gtk_scrolled_window_new) && LOOK_UP(self, gtk_scrolled_window_set_policy) &&
        LOOK_UP(self, gtk_scrolled_window_add_with_viewport) && LOOK_UP(self, gtk_container_set_border_width) &&
        LOOK_UP(self, gtk_widget_set_sensitive) && LOOK_UP(self, gtk_widget_show_all) &&
        LOOK_UP(self, gtk_widget_show) && LOOK_UP(self, gtk_widget_hide) &&
        LOOK_UP(self, gtk_widget_destroy) && LOOK_UP(self, gtk_widget_grab_focus);
    g_module_close(self);
    if (!found) {
        purple_debug_warning(GOWHATSAPP_NAME, "Cannot make polls: some of GTK is not found\n");
    }
}

gboolean gowhatsapp_can_show_poll_window(void) {
    return found;
}

typedef struct {
    GtkWidget *box;
    GtkWidget *entry;
    GtkWidget *remove;
} answer_row;

typedef struct {
    gowhatsapp_poll_send_cb send;
    gpointer data;
    GDestroyNotify destroy;
    gowhatsapp_poll_limits limits;
    GtkWidget *dialog;
    GtkWidget *question;
    GtkWidget *answers;
    GArray *rows; // of answer_row
    GtkWidget *add_answer;
    GtkWidget *multiple_answers;
    GtkWidget *error;
} poll_window;

static void update_poll_window(poll_window *window) {
    for (guint i = 0; i < window->rows->len; i++) {
        p_gtk_widget_set_sensitive(g_array_index(window->rows, answer_row, i).remove, window->rows->len > 1);
    }
    p_gtk_widget_set_sensitive(window->add_answer, !window->limits.max_options || window->rows->len < window->limits.max_options);
}

static void add_answer_row(poll_window *window);

// Enter in an answer goes on to the next, a new one after the last
static void answer_activated(GtkWidget *entry, gpointer data) {
    poll_window *window = data;
    for (guint i = 0; i < window->rows->len; i++) {
        if (g_array_index(window->rows, answer_row, i).entry == entry) {
            if (i + 1 < window->rows->len) {
                p_gtk_widget_grab_focus(g_array_index(window->rows, answer_row, i + 1).entry);
            } else if (!window->limits.max_options || window->rows->len < window->limits.max_options) {
                add_answer_row(window);
            }
            return;
        }
    }
}

static void remove_answer_clicked(GtkWidget *button, gpointer data) {
    poll_window *window = data;
    for (guint i = 0; i < window->rows->len; i++) {
        answer_row *row = &g_array_index(window->rows, answer_row, i);
        if (row->remove == button) {
            GtkWidget *box = row->box;
            g_array_remove_index(window->rows, i);
            p_gtk_widget_destroy(box);
            break;
        }
    }
    update_poll_window(window);
}

static void add_answer_row(poll_window *window) {
    answer_row row;
    row.box = p_gtk_hbox_new(FALSE, 4);
    row.entry = p_gtk_entry_new();
    row.remove = p_gtk_button_new_from_stock(GTK_STOCK_REMOVE);
    p_gtk_box_pack_start((GtkBox *)(row.box), row.entry, TRUE, TRUE, 0);
    p_gtk_box_pack_start((GtkBox *)(row.box), row.remove, FALSE, FALSE, 0);
    p_gtk_box_pack_start((GtkBox *)(window->answers), row.box, FALSE, FALSE, 0);
    g_signal_connect(row.entry, "activate", G_CALLBACK(answer_activated), window);
    g_signal_connect(row.remove, "clicked", G_CALLBACK(remove_answer_clicked), window);
    g_array_append_val(window->rows, row);
    p_gtk_widget_show_all(row.box);
    update_poll_window(window);
    p_gtk_widget_grab_focus(row.entry);
}

static void add_answer_clicked(GtkWidget *button, gpointer data) {
    add_answer_row(data);
}

static void question_activated(GtkWidget *entry, gpointer data) {
    poll_window *window = data;
    if (window->rows->len > 0) {
        p_gtk_widget_grab_focus(g_array_index(window->rows, answer_row, 0).entry);
    }
}

// the draft as filled in, and what keeps it from being sent, or NULL
static char *read_poll_window(poll_window *window, gowhatsapp_poll_draft *draft) {
    draft->question = g_strdup(p_gtk_entry_get_text((GtkEntry *)(window->question)));
    // answers left empty are no answers, and do not count
    for (guint i = 0; i < window->rows->len; i++) {
        const char *text = p_gtk_entry_get_text((GtkEntry *)(g_array_index(window->rows, answer_row, i).entry));
        if (text[strspn(text, " \t")] != '\0') {
            g_ptr_array_add(draft->options, g_strdup(text));
        }
    }
    draft->multiple_answers = p_gtk_toggle_button_get_active((GtkToggleButton *)(window->multiple_answers));
    return gowhatsapp_check_poll_draft(draft, &window->limits);
}

static void show_poll_window_error(poll_window *window, const char *error) {
    char *markup = g_markup_printf_escaped("<span foreground=\"red\">%s</span>", error);
    p_gtk_label_set_markup((GtkLabel *)(window->error), markup);
    g_free(markup);
    p_gtk_widget_show(window->error);
}

static void poll_window_response(GtkDialog *dialog, gint response, gpointer data) {
    poll_window *window = data;
    if (response == GTK_RESPONSE_OK) {
        gowhatsapp_poll_draft *draft = gowhatsapp_poll_draft_new();
        char *error = read_poll_window(window, draft);
        // not taken, as by an account gone offline meanwhile: the draft stays, to be sent again
        if (error == NULL) {
            error = window->send(draft, window->data);
        }
        gowhatsapp_poll_draft_free(draft);
        if (error != NULL) {
            show_poll_window_error(window, error);
            g_free(error);
            return;
        }
    }
    p_gtk_widget_destroy((GtkWidget *)(dialog));
}

static void delete_poll_window(gpointer data) {
    poll_window *window = data;
    open_windows = g_slist_remove(open_windows, window->dialog);
    if (window->destroy != NULL) {
        window->destroy(window->data);
    }
    g_array_free(window->rows, TRUE);
    g_free(window);
}

void gowhatsapp_pidgin_poll_window_unload(void) {
    // each takes itself off the list, as it is destroyed
    while (open_windows != NULL) {
        p_gtk_widget_destroy(open_windows->data);
    }
}

gboolean gowhatsapp_open_poll_window(const char *title, const gowhatsapp_poll_limits *limits, gowhatsapp_poll_send_cb send, gpointer data, GDestroyNotify destroy) {
    if (!found) {
        return FALSE;
    }
    poll_window *window = g_new0(poll_window, 1);
    window->send = send;
    window->data = data;
    window->destroy = destroy;
    window->limits = *limits;
    window->rows = g_array_new(FALSE, FALSE, sizeof(answer_row));
    window->dialog = p_gtk_dialog_new_with_buttons(title, NULL, 0, GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, "_Send", GTK_RESPONSE_OK, NULL);
    p_gtk_dialog_set_default_response((GtkDialog *)(window->dialog), GTK_RESPONSE_OK);
    p_gtk_window_set_default_size((GtkWindow *)(window->dialog), 450, 500);
    // let go of with the window
    g_object_set_data_full((GObject *)window->dialog, "gowhatsapp-poll", window, delete_poll_window);
    open_windows = g_slist_prepend(open_windows, window->dialog);

    GtkWidget *content = p_gtk_dialog_get_content_area((GtkDialog *)(window->dialog));
    GtkWidget *box = p_gtk_vbox_new(FALSE, 6);
    p_gtk_container_set_border_width((GtkContainer *)(box), 8);
    GtkWidget *scrolled = p_gtk_scrolled_window_new(NULL, NULL);
    p_gtk_scrolled_window_set_policy((GtkScrolledWindow *)(scrolled), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    p_gtk_scrolled_window_add_with_viewport((GtkScrolledWindow *)(scrolled), box);
    p_gtk_box_pack_start((GtkBox *)(content), scrolled, TRUE, TRUE, 0);

    GtkWidget *label = p_gtk_label_new_with_mnemonic("_Question:");
    p_gtk_misc_set_alignment((GtkMisc *)(label), 0, 0.5);
    window->question = p_gtk_entry_new();
    p_gtk_label_set_mnemonic_widget((GtkLabel *)(label), window->question);
    p_gtk_box_pack_start((GtkBox *)(box), label, FALSE, FALSE, 0);
    p_gtk_box_pack_start((GtkBox *)(box), window->question, FALSE, FALSE, 0);
    g_signal_connect(window->question, "activate", G_CALLBACK(question_activated), window);

    label = p_gtk_label_new("Answers:");
    p_gtk_misc_set_alignment((GtkMisc *)(label), 0, 0.5);
    p_gtk_box_pack_start((GtkBox *)(box), label, FALSE, FALSE, 0);
    window->answers = p_gtk_vbox_new(FALSE, 2);
    p_gtk_box_pack_start((GtkBox *)(box), window->answers, FALSE, FALSE, 0);
    window->add_answer = p_gtk_button_new_with_mnemonic("_Add an answer");
    GtkWidget *row = p_gtk_hbox_new(FALSE, 4);
    p_gtk_box_pack_start((GtkBox *)(row), window->add_answer, FALSE, FALSE, 0);
    p_gtk_box_pack_start((GtkBox *)(box), row, FALSE, FALSE, 0);
    g_signal_connect(window->add_answer, "clicked", G_CALLBACK(add_answer_clicked), window);

    window->multiple_answers = p_gtk_check_button_new_with_mnemonic("Se_veral answers may be chosen");
    p_gtk_box_pack_start((GtkBox *)(box), window->multiple_answers, FALSE, FALSE, 0);

    window->error = p_gtk_label_new("");
    p_gtk_label_set_line_wrap((GtkLabel *)(window->error), TRUE);
    p_gtk_misc_set_alignment((GtkMisc *)(window->error), 0, 0.5);
    p_gtk_box_pack_start((GtkBox *)(content), window->error, FALSE, FALSE, 4);

    g_signal_connect(window->dialog, "response", G_CALLBACK(poll_window_response), window);
    p_gtk_widget_show_all(window->dialog);
    p_gtk_widget_hide(window->error);
    // two answers to begin with, as WhatsApp's apps have
    add_answer_row(window);
    add_answer_row(window);
    p_gtk_widget_grab_focus(window->question);
    return TRUE;
}

#else

void gowhatsapp_pidgin_poll_window_load(void) {
}

void gowhatsapp_pidgin_poll_window_unload(void) {
}

gboolean gowhatsapp_can_show_poll_window(void) {
    return FALSE;
}

gboolean gowhatsapp_open_poll_window(const char *title, const gowhatsapp_poll_limits *limits, gowhatsapp_poll_send_cb send, gpointer data, GDestroyNotify destroy) {
    return FALSE;
}

#endif
