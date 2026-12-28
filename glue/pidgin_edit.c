#include "pidgin_edit.h"
#include "log_time.h"
#include "message_versions.h"
#include "gowhatsapp.h"
#include "libwhatsmeow.h"
#include "pidgin_reply.h"

#ifdef GOWHATSAPP_PIDGIN_UI
#include <gmodule.h>
#include <glib/gstdio.h>
#include <unistd.h>
// Pidgin 2 is built on GTK 2, whose headers use what GLib has deprecated since
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
#include <gtkconv.h>
#include <gtkimhtml.h>
#include <gtkutils.h>
#include <gdk/gdkkeysyms.h>
#include <glib/gstdio.h>
G_GNUC_END_IGNORE_DEPRECATIONS

static void *(*p_pidgin_conversations_get_handle)(void);
static PurpleConversation *(*p_pidgin_conv_window_get_active_conversation)(const PidginWindow *win);
static GType (*p_gtk_text_view_get_type)(void);
static GtkTextMark *(*p_gtk_text_buffer_get_mark)(GtkTextBuffer *buffer, const gchar *name);
static GtkTextMark *(*p_gtk_text_buffer_create_mark)(GtkTextBuffer *buffer, const gchar *mark_name, const GtkTextIter *where, gboolean left_gravity);
static void (*p_gtk_text_buffer_move_mark)(GtkTextBuffer *buffer, GtkTextMark *mark, const GtkTextIter *where);
static void (*p_gtk_text_buffer_delete_mark)(GtkTextBuffer *buffer, GtkTextMark *mark);
static void (*p_gtk_text_buffer_get_iter_at_mark)(GtkTextBuffer *buffer, GtkTextIter *iter, GtkTextMark *mark);
static void (*p_gtk_text_buffer_get_end_iter)(GtkTextBuffer *buffer, GtkTextIter *iter);
static gchar *(*p_gtk_text_buffer_get_text)(GtkTextBuffer *buffer, const GtkTextIter *start, const GtkTextIter *end, gboolean include_hidden_chars);
static void (*p_gtk_text_buffer_set_text)(GtkTextBuffer *buffer, const gchar *text, gint len);
static gint (*p_gtk_text_iter_compare)(const GtkTextIter *lhs, const GtkTextIter *rhs);
static gunichar (*p_gtk_text_iter_get_char)(const GtkTextIter *iter);
static gboolean (*p_gtk_text_iter_forward_char)(GtkTextIter *iter);
static gboolean (*p_gtk_text_iter_backward_char)(GtkTextIter *iter);
static GSList *(*p_gtk_text_iter_get_marks)(const GtkTextIter *iter);
static gboolean (*p_gtk_text_iter_forward_search)(const GtkTextIter *iter, const gchar *str, GtkTextSearchFlags flags, GtkTextIter *match_start, GtkTextIter *match_end, const GtkTextIter *limit);
static const gchar *(*p_gtk_text_mark_get_name)(GtkTextMark *mark);
static void (*p_gtk_text_view_window_to_buffer_coords)(GtkTextView *text_view, GtkTextWindowType win, gint window_x, gint window_y, gint *buffer_x, gint *buffer_y);
static void (*p_gtk_text_view_get_iter_at_location)(GtkTextView *text_view, GtkTextIter *iter, gint x, gint y);
static void (*p_gtk_text_view_get_iter_at_position)(GtkTextView *text_view, GtkTextIter *iter, gint *trailing, gint x, gint y);
static void (*p_gtk_widget_get_pointer)(GtkWidget *widget, gint *x, gint *y);
static void (*p_gtk_widget_modify_base)(GtkWidget *widget, GtkStateType state, const GdkColor *color);
static void (*p_gtk_widget_grab_focus)(GtkWidget *widget);
static GList *(*p_gtk_window_list_toplevels)(void);
static const gchar *(*p_gtk_window_get_role)(GtkWindow *window);
static GtkWidget *(*p_gtk_dialog_get_action_area)(GtkDialog *dialog);
static GList *(*p_gtk_container_get_children)(GtkContainer *container);
static void (*p_gtk_widget_grab_default)(GtkWidget *widget);
static void (*p_gtk_widget_show_all)(GtkWidget *widget);
static GtkWidget *(*p_gtk_separator_menu_item_new)(void);
static GtkWidget *(*p_gtk_menu_item_new_with_mnemonic)(const gchar *label);
static GtkWidget *(*p_gtk_menu_item_new_with_label)(const gchar *label);
static void (*p_gtk_menu_shell_append)(GtkMenuShell *menu_shell, GtkWidget *child);
static GtkWidget *(*p_gtk_menu_new)(void);
static void (*p_gtk_menu_item_set_submenu)(GtkMenuItem *menu_item, GtkWidget *submenu);
static GtkTextTagTable *(*p_gtk_text_buffer_get_tag_table)(GtkTextBuffer *buffer);
static GtkTextTag *(*p_gtk_text_tag_table_lookup)(GtkTextTagTable *table, const gchar *name);
static GtkTextTag *(*p_gtk_text_buffer_create_tag)(GtkTextBuffer *buffer, const gchar *tag_name, const gchar *first_property_name, ...);
static void (*p_gtk_text_buffer_apply_tag)(GtkTextBuffer *buffer, GtkTextTag *tag, const GtkTextIter *start, const GtkTextIter *end);
static void (*p_gtk_text_buffer_get_iter_at_offset)(GtkTextBuffer *buffer, GtkTextIter *iter, gint char_offset);
static gint (*p_gtk_text_iter_get_offset)(const GtkTextIter *iter);
static GSList *(*p_gtk_text_iter_get_tags)(const GtkTextIter *iter);
static void (*p_gtk_widget_set_has_tooltip)(GtkWidget *widget, gboolean has_tooltip);
static void (*p_gtk_imhtml_scroll_to_end)(GtkIMHtml *imhtml, gboolean smooth);
static void (*p_gtk_tooltip_set_text)(GtkTooltip *tooltip, const gchar *text);
static GtkTextChildAnchor *(*p_gtk_text_buffer_create_child_anchor)(GtkTextBuffer *buffer, GtkTextIter *iter);
static void (*p_gtk_text_view_add_child_at_anchor)(GtkTextView *text_view, GtkWidget *child, GtkTextChildAnchor *anchor);
// whether widgets can be put into the conversation, as a poll's
static gboolean widgets_available = FALSE;
static void (*p_gtk_text_buffer_apply_tag_by_name)(GtkTextBuffer *buffer, const gchar *name, const GtkTextIter *start, const GtkTextIter *end);
static gint (*p_gtk_text_buffer_get_line_count)(GtkTextBuffer *buffer);
static void (*p_gtk_text_buffer_get_iter_at_line)(GtkTextBuffer *buffer, GtkTextIter *iter, gint line_number);
static void (*p_gtk_text_view_scroll_to_mark)(GtkTextView *text_view, GtkTextMark *mark, gdouble within_margin, gboolean use_align, gdouble xalign, gdouble yalign);
static void (*p_gtk_widget_set_sensitive)(GtkWidget *widget, gboolean sensitive);
static gint (*p_gtk_text_buffer_get_char_count)(GtkTextBuffer *buffer);
static void (*p_gtk_imhtml_delete)(GtkIMHtml *imhtml, GtkTextIter *start, GtkTextIter *end);
static char *(*p_gtk_imhtml_get_text)(GtkIMHtml *imhtml, GtkTextIter *start, GtkTextIter *stop);
static void (*p_gtk_imhtml_insert_html_at_iter)(GtkIMHtml *imhtml, const gchar *text, GtkIMHtmlOptions options, GtkTextIter *iter);
static void (*p_gtk_imhtml_append_text_with_images)(GtkIMHtml *imhtml, const gchar *text, GtkIMHtmlOptions options, GSList *unused);
static gchar *(*p_gtk_imhtml_get_markup)(GtkIMHtml *imhtml);

/*
 * A list to pick from, as tdlib-purple's: a field above it narrows it to the items that have what
 * is typed in their labels, Enter or a double click takes the one picked, and several can be
 * ticked, those staying ticked while the list shows others. Its functions are looked up apart
 * from the rest: without them, purple's own list of request fields is asked instead.
 */
static gboolean chooser_available = FALSE;
static GtkWidget *(*p_gtk_dialog_new_with_buttons)(const gchar *title, GtkWindow *parent, GtkDialogFlags flags, const gchar *first_button_text, ...);
static void (*p_gtk_dialog_set_default_response)(GtkDialog *dialog, gint response_id);
static void (*p_gtk_dialog_response)(GtkDialog *dialog, gint response_id);
static GtkWidget *(*p_gtk_dialog_get_content_area)(GtkDialog *dialog);
static void (*p_gtk_window_set_default_size)(GtkWindow *window, gint width, gint height);
static GtkListStore *(*p_gtk_list_store_new)(gint n_columns, ...);
static void (*p_gtk_list_store_append)(GtkListStore *list_store, GtkTreeIter *iter);
static void (*p_gtk_list_store_set)(GtkListStore *list_store, GtkTreeIter *iter, ...);
static GtkTreeModel *(*p_gtk_tree_model_filter_new)(GtkTreeModel *child_model, GtkTreePath *root);
static void (*p_gtk_tree_model_filter_set_visible_func)(GtkTreeModelFilter *filter, GtkTreeModelFilterVisibleFunc func, gpointer data, GDestroyNotify destroy);
static void (*p_gtk_tree_model_filter_refilter)(GtkTreeModelFilter *filter);
static gboolean (*p_gtk_tree_model_filter_convert_iter_to_child_iter)(GtkTreeModelFilter *filter, GtkTreeIter *child_iter, GtkTreeIter *filter_iter);
static void (*p_gtk_tree_model_get)(GtkTreeModel *tree_model, GtkTreeIter *iter, ...);
static gboolean (*p_gtk_tree_model_get_iter_first)(GtkTreeModel *tree_model, GtkTreeIter *iter);
static gboolean (*p_gtk_tree_model_iter_next)(GtkTreeModel *tree_model, GtkTreeIter *iter);
static gboolean (*p_gtk_tree_model_get_iter_from_string)(GtkTreeModel *tree_model, GtkTreeIter *iter, const gchar *path_string);
static GtkWidget *(*p_gtk_tree_view_new_with_model)(GtkTreeModel *model);
static void (*p_gtk_tree_view_set_headers_visible)(GtkTreeView *tree_view, gboolean headers_visible);
static gint (*p_gtk_tree_view_append_column)(GtkTreeView *tree_view, GtkTreeViewColumn *column);
static GtkTreeViewColumn *(*p_gtk_tree_view_column_new_with_attributes)(const gchar *title, GtkCellRenderer *cell, ...);
static GtkTreeSelection *(*p_gtk_tree_view_get_selection)(GtkTreeView *tree_view);
static void (*p_gtk_tree_selection_select_iter)(GtkTreeSelection *selection, GtkTreeIter *iter);
static gboolean (*p_gtk_tree_selection_get_selected)(GtkTreeSelection *selection, GtkTreeModel **model, GtkTreeIter *iter);
static GtkCellRenderer *(*p_gtk_cell_renderer_toggle_new)(void);
static GtkCellRenderer *(*p_gtk_cell_renderer_text_new)(void);
static GtkWidget *(*p_gtk_entry_new)(void);
static void (*p_gtk_entry_set_activates_default)(GtkEntry *entry, gboolean setting);
static const gchar *(*p_gtk_entry_get_text)(GtkEntry *entry);
static GtkWidget *(*p_gtk_scrolled_window_new)(GtkAdjustment *hadjustment, GtkAdjustment *vadjustment);
static void (*p_gtk_scrolled_window_set_policy)(GtkScrolledWindow *scrolled_window, GtkPolicyType hscrollbar_policy, GtkPolicyType vscrollbar_policy);
static void (*p_gtk_container_add)(GtkContainer *container, GtkWidget *widget);
static void (*p_gtk_box_pack_start)(GtkBox *box, GtkWidget *child, gboolean expand, gboolean fill, guint padding);
static GtkWidget *(*p_gtk_label_new)(const gchar *str);
static void (*p_gtk_widget_destroy)(GtkWidget *widget);
// the protocols' icons in the list, if these are found too
static gboolean chooser_icons = FALSE;
// for picking one, with the keys of the search's field moving in the list too
static GtkTreePath *(*p_gtk_tree_model_get_path)(GtkTreeModel *tree_model, GtkTreeIter *iter);
static gboolean (*p_gtk_tree_model_get_iter)(GtkTreeModel *tree_model, GtkTreeIter *iter, GtkTreePath *path);
static gboolean (*p_gtk_tree_path_prev)(GtkTreePath *path);
static void (*p_gtk_tree_path_free)(GtkTreePath *path);
static void (*p_gtk_tree_view_scroll_to_cell)(GtkTreeView *tree_view, GtkTreePath *path, GtkTreeViewColumn *column, gboolean use_align, gfloat row_align, gfloat col_align);
static gboolean picker_available = FALSE;
static void (*p_gtk_tree_view_set_model)(GtkTreeView *tree_view, GtkTreeModel *model);
static void (*p_gtk_list_store_clear)(GtkListStore *list_store);
static void (*p_gtk_entry_set_text)(GtkEntry *entry, const gchar *text);
static void (*p_gtk_editable_select_region)(GtkEditable *editable, gint start_pos, gint end_pos);
static void (*p_gtk_label_set_line_wrap)(GtkLabel *label, gboolean wrap); // NULL if not found: not wrapped
static void (*p_gtk_tree_view_columns_autosize)(GtkTreeView *tree_view);   // NULL if not found: lines not wrapped
static void (*p_gtk_tree_view_set_tooltip_column)(GtkTreeView *tree_view, gint column); // NULL if not found: no tooltips
// GTK 2.22 on: an input method's own use of Up and Down told, NULL if not found
static gboolean (*p_gtk_entry_im_context_filter_keypress)(GtkEntry *entry, GdkEventKey *event);
static GdkPixbuf *(*p_pidgin_create_prpl_icon)(PurpleAccount *account, PidginPrplIconSize size);
static GType (*p_gdk_pixbuf_get_type)(void);
static GtkCellRenderer *(*p_gtk_cell_renderer_pixbuf_new)(void);

#define LOOK_UP(module, name) g_module_symbol(module, #name, (gpointer *)&p_##name)

static gboolean ui_available = FALSE;
static gboolean cancel_by_default = FALSE; // a dialog of fields can be given Cancel as its default
static guint connect_source = 0;
static guint popup_signal = 0;
static gulong popup_hook = 0;

/*
 * Each message written with its ID gets three marks in the conversation's buffer, named after
 * the ID: where it starts, before Pidgin's header; where its text starts, after the header; and
 * where it ends. Marks, not offsets, as Pidgin takes the oldest lines out of a long conversation.
 */
#define MARK_START "gowhatsapp-start-"
// where the first of a message's parts starts, as a picture and its caption are written apart
#define MARK_FIRST "gowhatsapp-first-"
#define MARK_BODY "gowhatsapp-body-"
#define MARK_END "gowhatsapp-end-"
// the end of the lines of widgets after the message, as of a poll, if it has them
#define MARK_WIDGETS "gowhatsapp-widgets-"
// the end of the line of its reactions under it, after them, if it has one
#define MARK_REACTIONS "gowhatsapp-reactions-"
/*
 * Each part of a message (a "Forwarded" line, its text, a picture shown once fetched) where it
 * stands, numbered from 0, as other messages may come between them: a deleted message takes them
 * out, not what is between
 */
#define MARK_PART_START "gowhatsapp-part-start-"
#define MARK_PART_END "gowhatsapp-part-end-"
// where the part's text starts, after its header: what a deletion for everyone strikes out
#define MARK_PART_BODY "gowhatsapp-part-body-"
// with the buffer, for a message struck out (deleted for everyone, kept so): its parts written later too
#define STRUCK_KEY "gowhatsapp-struck-"
// put before a message's text as it is written, to find where it starts; gone once found, a word joiner, which shows as nothing, should it stay
#define BODY_MARKER "\xe2\x81\xa0"
// with each edited message's buffer: its latest text, as HTML, against which the next edit is compared
#define EDITED_KEY "gowhatsapp-edited-"
// with the input field, while a message is edited in it
#define ENTRY_EXPIRATION_KEY "gowhatsapp-entry-expiration"
#define ENTRY_EDIT_KEY PIDGIN_UI_ENTRY_EDIT_KEY
// the lines saying a message is being edited, between these marks
#define EDIT_NOTICE "gowhatsapp-edit-notice"

static char *writing_id = NULL; // the message being written
static gboolean writing_log_only = FALSE;

static gboolean is_ours(PurpleConversation *conv) {
    // a deleted account's conversations stay open, with no account
    PurpleAccount *account = conv != NULL ? purple_conversation_get_account(conv) : NULL;
    return account != NULL && purple_strequal(purple_account_get_protocol_id(account), GOWHATSAPP_PRPL_ID);
}

static GtkIMHtml *get_imhtml(PurpleConversation *conv) {
    PidginConversation *gtkconv = ui_available && is_ours(conv) ? PIDGIN_CONVERSATION(conv) : NULL;
    return gtkconv != NULL ? (GtkIMHtml *)(gtkconv->imhtml) : NULL;
}

static void take_out_widgets(GtkIMHtml *imhtml, const char *id);

static GtkTextMark *get_mark(GtkTextBuffer *buffer, const char *kind, const char *id) {
    char *name = g_strconcat(kind, id, NULL);
    GtkTextMark *mark = p_gtk_text_buffer_get_mark(buffer, name);
    g_free(name);
    return mark;
}

static GtkTextMark *get_part_mark(GtkTextBuffer *buffer, const char *kind, guint part, const char *id) {
    char *name = g_strdup_printf("%s%u-%s", kind, part, id);
    GtkTextMark *mark = p_gtk_text_buffer_get_mark(buffer, name);
    g_free(name);
    return mark;
}

// How many parts the message was given: some may be gone since, trimmed away with their lines
static guint count_parts(GtkTextBuffer *buffer, const char *id) {
    char *key = g_strconcat(MARK_PART_START, id, NULL);
    guint parts = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(buffer), key));
    g_free(key);
    return parts;
}

/*
 * One more part of the message, from where it starts, by where its text starts, to where it ends.
 * Its text struck out, if the message was already: a part come after the deletion (the caption of
 * a file accepted since), or read from the logs again.
 */
static void add_part(GtkTextBuffer *buffer, const char *id, const GtkTextIter *from, const GtkTextIter *body, const GtkTextIter *to) {
    guint part = count_parts(buffer, id);
    char *key = g_strconcat(MARK_PART_START, id, NULL);
    g_object_set_data_full(G_OBJECT(buffer), key, GUINT_TO_POINTER(part + 1), NULL);
    g_free(key);
    char *start = g_strdup_printf("%s%u-%s", MARK_PART_START, part, id);
    char *end = g_strdup_printf("%s%u-%s", MARK_PART_END, part, id);
    char *text = g_strdup_printf("%s%u-%s", MARK_PART_BODY, part, id);
    // what is written later right before or right after it stays out of it
    p_gtk_text_buffer_create_mark(buffer, start, from, FALSE);
    p_gtk_text_buffer_create_mark(buffer, text, body, TRUE);
    p_gtk_text_buffer_create_mark(buffer, end, to, TRUE);
    g_free(start);
    g_free(text);
    g_free(end);
    char *struck_key = g_strconcat(STRUCK_KEY, id, NULL);
    if (g_object_get_data(G_OBJECT(buffer), struck_key) != NULL && p_gtk_text_iter_compare(body, to) < 0) {
        p_gtk_text_buffer_apply_tag_by_name(buffer, "STRIKE", body, to);
    }
    g_free(struck_key);
}

static void set_mark(GtkTextBuffer *buffer, const char *kind, const char *id, const GtkTextIter *where) {
    GtkTextMark *mark = get_mark(buffer, kind, id);
    if (mark != NULL) {
        p_gtk_text_buffer_move_mark(buffer, mark, where);
    } else {
        char *name = g_strconcat(kind, id, NULL);
        // left gravity: what is written later at the same place goes after the mark
        p_gtk_text_buffer_create_mark(buffer, name, where, TRUE);
        g_free(name);
    }
}

// The markers of an edit's new text, which are for the log only (see gowhatsapp_show_edit), taken out
static void strip_edit_markers(char *html) {
    char *marker;
    while ((marker = strstr(html, GOWHATSAPP_TEXT_MARKER)) != NULL) {
        memmove(marker, marker + strlen(GOWHATSAPP_TEXT_MARKER), strlen(marker + strlen(GOWHATSAPP_TEXT_MARKER)) + 1);
    }
    while ((marker = strstr(html, GOWHATSAPP_EDIT_MARKER_START)) != NULL) {
        char *end = strstr(marker + strlen(GOWHATSAPP_EDIT_MARKER_START), GOWHATSAPP_LOG_MARKER_END);
        if (end == NULL) {
            break;
        }
        end += strlen(GOWHATSAPP_LOG_MARKER_END);
        memmove(marker, end, strlen(end) + 1);
    }
}

void gowhatsapp_pidgin_writing_message(const char *id) {
    g_free(writing_id);
    writing_id = ui_available ? g_strdup(id) : NULL;
}

void gowhatsapp_pidgin_log_only(gboolean log_only) {
    writing_log_only = log_only;
}

// whether the part being written is a message's first
static gboolean writing_first = FALSE;

// libpurple's echo of an IM sent is written after the sending returns: the ID goes with the next message written only
static gboolean echo_pending = FALSE;

// no echo came (not to be shown, or held back by another plug-in): the ID is not the next message's
static gboolean echo_over(gpointer data) {
    if (echo_pending) {
        echo_pending = FALSE;
        gowhatsapp_pidgin_writing_message(NULL);
    }
    return FALSE;
}

void gowhatsapp_pidgin_echo_message(const char *id) {
    gowhatsapp_pidgin_writing_message(id);
    echo_pending = writing_id != NULL;
    if (echo_pending) {
        // the echo is written at once, before anything else is
        g_timeout_add(0, echo_over, NULL);
    }
}

/*
 * Emitted by Pidgin as it is about to write into a conversation, with the message as it will be
 * written; TRUE writes nothing.
 */
static gboolean history_hides(PurpleConversation *conv, PurpleMessageFlags flags);
static void history_shown(PurpleConversation *conv, PurpleMessageFlags flags);
static void show_unseen(PurpleConversation *conv, PurpleMessageFlags flags);

/*
 * Emitted by libpurple before a message is logged, with its text: one of ours being written, an
 * echo of what was sent among them, gets its ID as the comment after it, as display_message gives
 * those received, so that its line can be found again in the log.
 */
static gboolean writing_message(PurpleAccount *account, const char *who, char **message, PurpleConversation *conv, PurpleMessageFlags flags) {
    // a bridge reads the messages as they are: no marker, as for those received (see display_message.c)
    if (is_ours(conv) && writing_id != NULL && *message != NULL && !purple_account_get_bool(purple_conversation_get_account(conv), GOWHATSAPP_BRIDGE_COMPATIBILITY_OPTION, FALSE) && strstr(*message, GOWHATSAPP_LOG_MARKER_START) == NULL) {
        char *marked = g_strdup_printf("%s" GOWHATSAPP_LOG_MARKER_START "%s" GOWHATSAPP_LOG_MARKER_END, *message, writing_id);
        g_free(*message);
        *message = marked;
    }
    return FALSE;
}

static gboolean displaying_message(PurpleAccount *account, const char *who, char **message, PurpleConversation *conv, PurpleMessageFlags flags) {
    if (!is_ours(conv)) {
        return FALSE;
    }
    if (writing_id != NULL && !writing_log_only) {
        // in the log by now: where its line ends, for the store of messages
        gowhatsapp_store_logged_conv(conv, writing_id, FALSE);
    }
    gboolean hidden = !writing_log_only && history_hides(conv, flags);
    if (hidden) {
        show_unseen(conv, flags);
    }
    if (writing_log_only || hidden) {
        // in the log by now; an echo hidden so is done with, as one shown is (see mark_displayed)
        if (echo_pending) {
            echo_pending = FALSE;
            gowhatsapp_pidgin_writing_message(NULL);
        }
        return TRUE;
    }
    // which message it is, for the log only
    char *marker = strstr(*message, GOWHATSAPP_LOG_MARKER_START);
    char *marker_end = marker != NULL ? strstr(marker, GOWHATSAPP_LOG_MARKER_END) : NULL;
    if (marker_end != NULL) {
        memmove(marker, marker_end + strlen(GOWHATSAPP_LOG_MARKER_END), strlen(marker_end + strlen(GOWHATSAPP_LOG_MARKER_END)) + 1);
    }
    strip_edit_markers(*message);
    GtkIMHtml *imhtml = writing_id != NULL ? get_imhtml(conv) : NULL;
    if (imhtml != NULL) {
        GtkTextIter end;
        p_gtk_text_buffer_get_end_iter(imhtml->text_buffer, &end);
        set_mark(imhtml->text_buffer, MARK_START, writing_id, &end);
        writing_first = get_mark(imhtml->text_buffer, MARK_FIRST, writing_id) == NULL;
        // a message may mark its body itself, after a header of its own (a reply's quote), which an edit leaves:
        // one's own sent from here has only its quote's (see send_message.c), any received only that too
        if (strstr(*message, BODY_MARKER) == NULL) {
            char *marked = g_strconcat(BODY_MARKER, *message, NULL);
            g_free(*message);
            *message = marked;
        }
    }
    return FALSE;
}

// Emitted by Pidgin once it has written into a conversation
static void mark_displayed(PurpleConversation *conv);

static void schedule_seen_check(PurpleConversation *conv);

static void displayed_message(PurpleAccount *account, const char *who, char *message, PurpleConversation *conv, PurpleMessageFlags flags) {
    mark_displayed(conv);
    if (is_ours(conv)) {
        history_shown(conv, flags);
        schedule_seen_check(conv);
    }
}

// The message's marks, once it is written
static void mark_displayed(PurpleConversation *conv) {
    GtkIMHtml *imhtml = writing_id != NULL && is_ours(conv) ? get_imhtml(conv) : NULL;
    GtkTextMark *start_mark = imhtml != NULL ? get_mark(imhtml->text_buffer, MARK_START, writing_id) : NULL;
    if (start_mark == NULL) {
        return;
    }
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextIter start, end, marker, past_marker;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
    // Pidgin ends the line before only once it writes the message
    if (p_gtk_text_iter_get_char(&start) == '\n') {
        p_gtk_text_iter_forward_char(&start);
        set_mark(buffer, MARK_START, writing_id, &start);
    }
    if (writing_first) {
        set_mark(buffer, MARK_FIRST, writing_id, &start);
        writing_first = FALSE;
    }
    p_gtk_text_buffer_get_end_iter(buffer, &end);
    // the part's text, after its header, as found now: MARK_BODY may be left from a part before
    gboolean found = p_gtk_text_iter_forward_search(&start, BODY_MARKER, GTK_TEXT_SEARCH_TEXT_ONLY, &marker, &past_marker, &end);
    if (found) {
        p_gtk_imhtml_delete(imhtml, &marker, &past_marker);
        set_mark(buffer, MARK_BODY, writing_id, &marker);
    }
    p_gtk_text_buffer_get_end_iter(buffer, &end);
    set_mark(buffer, MARK_END, writing_id, &end);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &start, get_mark(buffer, MARK_START, writing_id));
    GtkTextIter body = start;
    if (found) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, &body, get_mark(buffer, MARK_BODY, writing_id));
    }
    add_part(buffer, writing_id, &start, &body, &end);
    if (echo_pending) {
        echo_pending = FALSE;
        gowhatsapp_pidgin_writing_message(NULL);
    }
}

static gboolean is_space(char c) {
    return c == ' ' || c == '\n' || c == '\t' || c == '\r';
}

// Whether a tag stands between words: not one of formatting, or a link's, which may be inside one
static gboolean tag_breaks_words(const char *tag) {
    static const char *const formatting[] = {"a", "b", "strong", "i", "em", "u", "s", "strike", "del", "span", "font", "sub", "sup"};
    if (g_str_has_prefix(tag, "<!--")) {
        return FALSE;
    }
    const char *name = tag + (tag[1] == '/' ? 2 : 1);
    gsize length = 0;
    while (g_ascii_isalnum(name[length])) {
        length++;
    }
    for (gsize i = 0; i < G_N_ELEMENTS(formatting); i++) {
        if (strlen(formatting[i]) == length && g_ascii_strncasecmp(name, formatting[i], length) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

/*
 * The new HTML of an edited message, its words compared with the earlier plain text's: those
 * added on a background of one colour, those removed put back where they were on another.
 * Colours, not strikes or underlines, which may be the sender's own formatting. As tdlib-purple
 * marks them.
 */
static char *mark_changes(const char *previous, const char *html, const char *removed_color, const char *added_color) {
    // the new text as words, and tags and spaces between them, all kept as they are; a word with
    // tags of formatting inside it is of several tokens
    enum { NOT_WORD, WORD_START, WORD_REST };
    GPtrArray *tokens = g_ptr_array_new_with_free_func(g_free);
    GArray *kinds = g_array_new(FALSE, FALSE, sizeof(gint));
    GPtrArray *new_words = g_ptr_array_new_with_free_func(g_free); // unescaped, to compare
    gboolean in_word = FALSE;
    for (const char *p = html; *p;) {
        const char *end = p;
        if (*p == '<') {
            end = strchr(p, '>');
            end = end ? end + 1 : p + strlen(p);
        } else if (is_space(*p)) {
            while (*end && is_space(*end)) {
                end++;
            }
        } else {
            while (*end && *end != '<' && !is_space(*end)) {
                end++;
            }
        }
        g_ptr_array_add(tokens, g_strndup(p, end - p));
        gint kind = NOT_WORD;
        if (*p == '<') {
            in_word = in_word && !tag_breaks_words(p);
        } else if (is_space(*p)) {
            in_word = FALSE;
        } else {
            char *text = purple_unescape_html(g_ptr_array_index(tokens, tokens->len - 1));
            if (in_word) {
                kind = WORD_REST;
                char **last = (char **)&g_ptr_array_index(new_words, new_words->len - 1);
                char *whole = g_strconcat(*last, text, NULL);
                g_free(*last);
                g_free(text);
                *last = whole;
            } else {
                kind = WORD_START;
                g_ptr_array_add(new_words, text);
            }
            in_word = TRUE;
        }
        g_array_append_val(kinds, kind);
        p = end;
    }
    GPtrArray *old_words = g_ptr_array_new_with_free_func(g_free);
    for (const char *p = previous; *p;) {
        const char *end = p;
        while (*end && !is_space(*end)) {
            end++;
        }
        if (end > p) {
            g_ptr_array_add(old_words, g_strndup(p, end - p));
        }
        p = *end ? end + 1 : end;
    }
#define OLD(i) ((const char *)g_ptr_array_index(old_words, (i)))
#define NEW(j) ((const char *)g_ptr_array_index(new_words, (j)))
    // words alike at either end need no comparing
    gsize old_count = old_words->len, new_count = new_words->len, head = 0, tail = 0;
    while (head < old_count && head < new_count && purple_strequal(OLD(head), NEW(head))) {
        head++;
    }
    while (tail < old_count - head && tail < new_count - head && purple_strequal(OLD(old_count - 1 - tail), NEW(new_count - 1 - tail))) {
        tail++;
    }
    gsize n = old_count - head - tail, m = new_count - head - tail;
    char *result = NULL;
    // nothing but formatting or spacing changed, or too long to compare
    if ((n == 0 && m == 0) || (n + 1) * (m + 1) > 4000000) {
        result = g_strdup(html);
    } else {
        // the longest common subsequence of the words between, from each pair of places on
        guint *common = g_new0(guint, (n + 1) * (m + 1));
#define AT(i, j) ((i) * (m + 1) + (j))
        for (gsize i = n; i-- > 0;) {
            for (gsize j = m; j-- > 0;) {
                common[AT(i, j)] = purple_strequal(OLD(head + i), NEW(head + j)) ? common[AT(i + 1, j + 1)] + 1 : MAX(common[AT(i + 1, j)], common[AT(i, j + 1)]);
            }
        }
        // which new words are added, and which old ones are removed before each new one (or at the end)
        gboolean *added = g_new0(gboolean, new_count + 1);
        GString **removed = g_new0(GString *, new_count + 1);
        for (gsize i = 0; i <= new_count; i++) {
            removed[i] = g_string_new(NULL);
        }
        for (gsize i = 0, j = 0; i < n || j < m;) {
            if (i < n && j < m && purple_strequal(OLD(head + i), NEW(head + j))) {
                i++;
                j++;
            } else if (i < n && (j == m || common[AT(i + 1, j)] >= common[AT(i, j + 1)])) {
                // removed words go before added ones in their place
                GString *before = removed[head + j];
                if (before->len > 0) {
                    g_string_append_c(before, ' ');
                }
                g_string_append(before, OLD(head + i++));
            } else {
                added[head + j++] = TRUE;
            }
        }
#undef AT
        g_free(common);
        GString *out = g_string_new(NULL);
        // removed words go outside the formatting of the words around them: before the tags opening
        // the next word, after those closing the previous one
        gsize outside = 0;
        for (guint i = 0, word = 0; i < tokens->len; i++) {
            const char *token = g_ptr_array_index(tokens, i);
            gint kind = g_array_index(kinds, gint, i);
            if (kind == NOT_WORD) {
                g_string_append(out, token);
                if (token[0] != '<' || g_str_has_prefix(token, "</")) {
                    outside = out->len;
                }
                continue;
            }
            if (kind == WORD_START) {
                word++;
            }
            if (kind == WORD_START && removed[word - 1]->len > 0) {
                char *escaped = g_markup_escape_text(removed[word - 1]->str, -1);
                char *put_back = g_strdup_printf("<font back=\"%s\">%s</font> ", removed_color, escaped);
                g_string_insert(out, outside, put_back);
                g_free(put_back);
                g_free(escaped);
            }
            if (added[word - 1]) {
                g_string_append_printf(out, "<font back=\"%s\">%s</font>", added_color, token);
            } else {
                g_string_append(out, token);
            }
            outside = out->len;
        }
        if (new_count > 0 && removed[new_count]->len > 0) {
            char *escaped = g_markup_escape_text(removed[new_count]->str, -1);
            char *put_back = g_strdup_printf("%s<font back=\"%s\">%s</font>", outside > 0 && is_space(out->str[outside - 1]) ? "" : " ", removed_color, escaped);
            g_string_insert(out, outside, put_back);
            g_free(put_back);
            g_free(escaped);
        } else if (new_count == 0 && removed[0]->len > 0) {
            // no words left, as of a caption removed: they go after what is, its pictures, as it did
            char *escaped = g_markup_escape_text(removed[0]->str, -1);
            g_string_append_printf(out, "%s<font back=\"%s\">%s</font>", out->len == 0 || is_space(out->str[out->len - 1]) ? "" : " ", removed_color, escaped);
            g_free(escaped);
        }
        for (gsize i = 0; i <= new_count; i++) {
            g_string_free(removed[i], TRUE);
        }
        g_free(removed);
        g_free(added);
        result = g_string_free(out, FALSE);
    }
#undef OLD
#undef NEW
    g_ptr_array_free(old_words, TRUE);
    g_ptr_array_free(new_words, TRUE);
    g_array_free(kinds, TRUE);
    g_ptr_array_free(tokens, TRUE);
    return result;
}

// A third of the way from the theme's own background, light or dark, to the colour, so that the text on it stays as legible
static char *tint_background(GtkWidget *widget, guint16 red, guint16 green, guint16 blue) {
    GdkColor base = widget->style->base[GTK_STATE_NORMAL];
#define MIX(from, to) (((from) / 3 * 2 + (to) / 3) >> 8)
    return g_strdup_printf("#%02x%02x%02x", MIX(base.red, red), MIX(base.green, green), MIX(base.blue, blue));
#undef MIX
}

// The words of HTML as mark_changes takes the new text's: the tags dropped, those between words a break,
// not purple_markup_strip_html's, which writes a link as "text (URL)"
static char *plain_text(const char *html) {
    GString *stripped = g_string_sized_new(strlen(html));
    for (const char *p = html; *p;) {
        if (*p == '<') {
            const char *end = strchr(p, '>');
            if (tag_breaks_words(p)) {
                g_string_append_c(stripped, ' ');
            }
            p = end != NULL ? end + 1 : p + strlen(p);
        } else {
            g_string_append_c(stripped, *p++);
        }
    }
    char *text = purple_unescape_html(stripped->str);
    g_string_free(stripped, TRUE);
    return text;
}

char *gowhatsapp_mark_changes(const char *previous_html, const char *html, const char *removed_color, const char *added_color) {
    char *previous = plain_text(previous_html);
    char *marked = mark_changes(previous, html, removed_color, added_color);
    g_free(previous);
    return marked;
}

#define VERSIONS_LINK_SCHEME "gowhatsapp-versions://"

// whether Pidgin opens links to versions: set once the plug-in is loaded
static gboolean versions_links = FALSE;

// gowhatsapp-versions://account/chat/id, each part escaped
static char *versions_link(PurpleAccount *account, const char *chat, const char *id) {
    char *username = g_uri_escape_string(purple_account_get_username(account), NULL, FALSE);
    char *name = g_uri_escape_string(chat, NULL, FALSE);
    char *message = g_uri_escape_string(id, NULL, FALSE);
    char *link = g_strdup_printf(VERSIONS_LINK_SCHEME "%s/%s/%s", username, name, message);
    g_free(message);
    g_free(name);
    g_free(username);
    return link;
}

// " (edited)", opening the message's versions, as the log has them
static char *edit_note(PurpleAccount *account, const char *chat, const char *id) {
    char *link = versions_link(account, chat, id);
    char *note = g_strdup_printf(" <font size=\"2\"><i><a href=\"%s\">(edited)</a></i></font>", link);
    g_free(link);
    return note;
}

/*
 * The note an edited message's deletion notice ends with, as the message did, so that its versions
 * can still be opened, from the notice and from the log later; NULL where Pidgin cannot open them
 */
char *gowhatsapp_versions_note(PurpleAccount *account, const char *chat, const char *id) {
    return versions_links ? edit_note(account, chat, id) : NULL;
}

gboolean gowhatsapp_pidgin_write_edit(PurpleConversation *conv, const char *id, const char *html) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    GtkTextBuffer *buffer = imhtml != NULL ? imhtml->text_buffer : NULL;
    GtkTextMark *body_mark = buffer != NULL ? get_mark(buffer, MARK_BODY, id) : NULL;
    GtkTextMark *end_mark = buffer != NULL ? get_mark(buffer, MARK_END, id) : NULL;
    if (body_mark == NULL || end_mark == NULL) {
        return FALSE;
    }
    GtkTextIter body, end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    if (p_gtk_text_iter_compare(&body, &end) >= 0) {
        // trimmed away
        return FALSE;
    }
    // compared with the text as last edited, or as the conversation shows it: its smileys, shown
    // as pictures, as the text they stand for
    char *key = g_strconcat(EDITED_KEY, id, NULL);
    const char *edited = g_object_get_data(G_OBJECT(buffer), key);
    char *previous = edited != NULL ? plain_text(edited) : p_gtk_imhtml_get_text(imhtml, &body, &end);
    char *removed_color = tint_background((GtkWidget *)(imhtml), 0xFFFF, 0, 0);
    char *added_color = tint_background((GtkWidget *)(imhtml), 0, 0xC0C0, 0);
    char *marked = mark_changes(previous, html, removed_color, added_color);
    char *note = edit_note(purple_conversation_get_account(conv), purple_conversation_get_name(conv), id);
    char *written = g_strconcat(marked, note, NULL);
    g_free(note);
    g_object_set_data_full(G_OBJECT(buffer), key, g_strdup(html), g_free);
    p_gtk_imhtml_delete(imhtml, &body, &end);
    // right gravity: after what is written
    p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
    GtkTextMark *after = p_gtk_text_buffer_create_mark(buffer, NULL, &body, FALSE);
    p_gtk_imhtml_insert_html_at_iter(imhtml, written, GTK_IMHTML_NO_SCROLL, &body);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, after);
    p_gtk_text_buffer_move_mark(buffer, end_mark, &end);
    p_gtk_text_buffer_delete_mark(buffer, after);
    g_free(written);
    g_free(marked);
    g_free(added_color);
    g_free(removed_color);
    g_free(previous);
    g_free(key);
    return TRUE;
}

// in place of a message wiped from the logs
#define WIPED_HTML "<font size=\"2\"><i>(deleted)</i></font>"

// Whether another message starts between the two places
static gboolean other_message_between(GtkTextBuffer *buffer, const GtkTextIter *from, const GtkTextIter *to, const char *id) {
    char *own_start = g_strconcat(MARK_START, id, NULL);
    char *own_first = g_strconcat(MARK_FIRST, id, NULL);
    gboolean found = FALSE;
    for (GtkTextIter iter = *from; !found && p_gtk_text_iter_compare(&iter, to) < 0; p_gtk_text_iter_forward_char(&iter)) {
        GSList *marks = p_gtk_text_iter_get_marks(&iter);
        for (GSList *m = marks; m != NULL && !found; m = m->next) {
            const char *name = p_gtk_text_mark_get_name(m->data);
            found = name != NULL && (g_str_has_prefix(name, MARK_START) || g_str_has_prefix(name, MARK_FIRST)) &&
                !purple_strequal(name, own_start) && !purple_strequal(name, own_first);
        }
        g_slist_free(marks);
    }
    g_free(own_first);
    g_free(own_start);
    return found;
}

void gowhatsapp_pidgin_blank_message(PurpleConversation *conv, const char *id) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    GtkTextBuffer *buffer = imhtml != NULL ? imhtml->text_buffer : NULL;
    GtkTextMark *body_mark = buffer != NULL ? get_mark(buffer, MARK_BODY, id) : NULL;
    GtkTextMark *end_mark = buffer != NULL ? get_mark(buffer, MARK_END, id) : NULL;
    if (body_mark == NULL || end_mark == NULL) {
        return;
    }
    // nor compared with, if edited
    char *key = g_strconcat(EDITED_KEY, id, NULL);
    g_object_set_data(G_OBJECT(buffer), key, NULL);
    g_free(key);
    GtkTextIter body, end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    if (p_gtk_text_iter_compare(&body, &end) >= 0) {
        // trimmed away: nothing shown to blank
        return;
    }
    // its parts before the last (a picture before its caption), each on lines of its own, taken out
    // with them, if nothing else came between: the last part's sender and time stand for them all
    GtkTextMark *first_mark = get_mark(buffer, MARK_FIRST, id);
    GtkTextMark *start_mark = get_mark(buffer, MARK_START, id);
    if (first_mark != NULL && start_mark != NULL) {
        GtkTextIter first, start;
        p_gtk_text_buffer_get_iter_at_mark(buffer, &first, first_mark);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
        if (p_gtk_text_iter_compare(&first, &start) < 0 && !other_message_between(buffer, &first, &start, id)) {
            p_gtk_imhtml_delete(imhtml, &first, &start);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
            p_gtk_text_buffer_move_mark(buffer, first_mark, &start);
        }
    }
    p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    // right gravity: after what is written
    GtkTextMark *after = p_gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
    p_gtk_imhtml_delete(imhtml, &body, &end);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
    p_gtk_imhtml_insert_html_at_iter(imhtml, WIPED_HTML, GTK_IMHTML_NO_SCROLL, &body);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, after);
    p_gtk_text_buffer_move_mark(buffer, end_mark, &end);
    p_gtk_text_buffer_delete_mark(buffer, after);
}

// A part of a deleted message taken out, with the line break before it
static void delete_part(GtkIMHtml *imhtml, GtkTextIter *from, GtkTextIter *to) {
    if (p_gtk_text_iter_backward_char(from) && p_gtk_text_iter_get_char(from) != '\n') {
        p_gtk_text_iter_forward_char(from);
    }
    if (p_gtk_text_iter_compare(from, to) < 0) {
        p_gtk_imhtml_delete(imhtml, from, to);
    }
}

/*
 * A message deleted for everyone: struck out where it stands, or taken out with the line break
 * before it, which Pidgin put there for it, and anything under it (the line of its reactions).
 */
void gowhatsapp_pidgin_delete_message(PurpleConversation *conv, const char *id, gboolean keep) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    GtkTextBuffer *buffer = imhtml != NULL ? imhtml->text_buffer : NULL;
    GtkTextMark *start_mark = buffer != NULL ? get_mark(buffer, MARK_START, id) : NULL;
    GtkTextMark *body_mark = buffer != NULL ? get_mark(buffer, MARK_BODY, id) : NULL;
    GtkTextMark *end_mark = buffer != NULL ? get_mark(buffer, MARK_END, id) : NULL;
    // its main part may be trimmed away while another (its "Forwarded" line) is still shown
    gboolean whole = start_mark != NULL && body_mark != NULL && end_mark != NULL;
    guint parts = buffer != NULL ? count_parts(buffer, id) : 0;
    if (!whole && parts == 0) {
        return;
    }
    // a poll deleted is voted in no more
    take_out_widgets(imhtml, id);
    GtkTextIter from, body, to;
    if (whole) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &to, end_mark);
    }
    if (keep) {
        char *key = g_strconcat(STRUCK_KEY, id, NULL);
        g_object_set_data_full(G_OBJECT(buffer), key, GINT_TO_POINTER(TRUE), NULL);
        g_free(key);
        // GtkIMHtml's own, as for <s>: a tag of ours would need a name, as GtkIMHtml compares the
        // names of all tags when it draws, and crashes on one without (so tdlib-purple found)
        if (whole) {
            p_gtk_text_buffer_apply_tag_by_name(buffer, "STRIKE", &body, &to);
        }
        // the text of each of its parts too (a caption, its "Forwarded" line), the
        // headers left as they are
        for (guint i = 0; i < parts; i++) {
            GtkTextMark *body_of = get_part_mark(buffer, MARK_PART_BODY, i, id);
            GtkTextMark *end_of = get_part_mark(buffer, MARK_PART_END, i, id);
            if (body_of == NULL || end_of == NULL) {
                continue;
            }
            GtkTextIter part_body, part_end;
            p_gtk_text_buffer_get_iter_at_mark(buffer, &part_body, body_of);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &part_end, end_of);
            if (p_gtk_text_iter_compare(&part_body, &part_end) < 0) {
                p_gtk_text_buffer_apply_tag_by_name(buffer, "STRIKE", &part_body, &part_end);
            }
        }
        return;
    }
    const char *after[] = {MARK_REACTIONS, NULL};
    for (const char **kind = after; *kind != NULL; kind++) {
        GtkTextMark *mark = get_mark(buffer, *kind, id);
        GtkTextIter at;
        if (whole && mark != NULL) {
            p_gtk_text_buffer_get_iter_at_mark(buffer, &at, mark);
            if (p_gtk_text_iter_compare(&to, &at) < 0) {
                to = at;
            }
        }
    }
    // all of its parts, each with the line break before it, the last one from the end back
    if (parts == 0) {
        GtkTextMark *first_mark = get_mark(buffer, MARK_FIRST, id);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &from, first_mark != NULL ? first_mark : start_mark);
        delete_part(imhtml, &from, &to);
    } else {
        // the parts in the order they stand, as one shown from the logs may stand before another
        GtkTextIter start;
        if (whole) {
            p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
        }
        // the ranges as marks, as each deletion moves the iters of the others
        GPtrArray *ranges = g_ptr_array_new();
        for (guint i = 0; i < parts; i++) {
            GtkTextMark *start_of = get_part_mark(buffer, MARK_PART_START, i, id);
            GtkTextMark *end_of = get_part_mark(buffer, MARK_PART_END, i, id);
            // a part trimmed away, or half of it: nothing of it to take out
            if (start_of == NULL || end_of == NULL) {
                continue;
            }
            GtkTextIter part_start, part_end;
            p_gtk_text_buffer_get_iter_at_mark(buffer, &part_start, start_of);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &part_end, end_of);
            // the part with the message's text takes the line of its reactions under it too
            GtkTextIter *end = whole && p_gtk_text_iter_compare(&part_start, &start) <= 0 && p_gtk_text_iter_compare(&start, &part_end) <= 0 ? &to : &part_end;
            g_ptr_array_add(ranges, p_gtk_text_buffer_create_mark(buffer, NULL, &part_start, TRUE));
            g_ptr_array_add(ranges, p_gtk_text_buffer_create_mark(buffer, NULL, end, TRUE));
        }
        for (guint i = 0; i < ranges->len; i += 2) {
            GtkTextIter a, b;
            p_gtk_text_buffer_get_iter_at_mark(buffer, &a, g_ptr_array_index(ranges, i));
            p_gtk_text_buffer_get_iter_at_mark(buffer, &b, g_ptr_array_index(ranges, i + 1));
            delete_part(imhtml, &a, &b);
        }
        for (guint i = 0; i < ranges->len; i++) {
            p_gtk_text_buffer_delete_mark(buffer, g_ptr_array_index(ranges, i));
        }
        g_ptr_array_free(ranges, TRUE);
        for (guint i = 0; i < parts; i++) {
            const char *kinds[] = {MARK_PART_START, MARK_PART_BODY, MARK_PART_END, NULL};
            for (const char **kind = kinds; *kind != NULL; kind++) {
                GtkTextMark *mark = get_part_mark(buffer, *kind, i, id);
                if (mark != NULL) {
                    p_gtk_text_buffer_delete_mark(buffer, mark);
                }
            }
        }
        char *key = g_strconcat(MARK_PART_START, id, NULL);
        g_object_set_data(G_OBJECT(buffer), key, NULL);
        g_free(key);
    }
    const char *kinds[] = {MARK_FIRST, MARK_START, MARK_BODY, MARK_END, MARK_REACTIONS, NULL};
    for (const char **kind = kinds; *kind != NULL; kind++) {
        GtkTextMark *mark = get_mark(buffer, *kind, id);
        if (mark != NULL) {
            p_gtk_text_buffer_delete_mark(buffer, mark);
        }
    }
    char *struck_key = g_strconcat(STRUCK_KEY, id, NULL);
    g_object_set_data(G_OBJECT(buffer), struck_key, NULL);
    g_free(struck_key);
}

void gowhatsapp_pidgin_message_ends_at(PurpleConversation *conv, const char *id, const char *mark_name) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    GtkTextMark *mark = imhtml != NULL ? p_gtk_text_buffer_get_mark(imhtml->text_buffer, mark_name) : NULL;
    if (mark != NULL && get_mark(imhtml->text_buffer, MARK_END, id) != NULL) {
        GtkTextIter end;
        p_gtk_text_buffer_get_iter_at_mark(imhtml->text_buffer, &end, mark);
        set_mark(imhtml->text_buffer, MARK_END, id, &end);
    }
}

// The chat a conversation is with, as Go knows it
static const char *chat_of(PurpleConversation *conv) {
    if (purple_conversation_get_type(conv) == PURPLE_CONV_TYPE_CHAT) {
        /*
         * the group's JID, which a conversation of a group is named by too: only that name is
         * set yet while its history is being filled, as the conversation is created
         */
        const char *name = purple_conversation_get_data(conv, "name");
        if (name != NULL) {
            return name;
        }
    }
    return purple_conversation_get_name(conv);
}

/*
 * The lines saying a message is being edited, at the end of the conversation, in grey, not
 * logged; between marks of their own, so that what comes after them stays outside.
 */
static void remove_edit_notice(GtkIMHtml *imhtml) {
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextMark *start = p_gtk_text_buffer_get_mark(buffer, EDIT_NOTICE "-start");
    GtkTextMark *end = p_gtk_text_buffer_get_mark(buffer, EDIT_NOTICE "-end");
    if (start != NULL && end != NULL) {
        GtkTextIter from, to;
        p_gtk_text_buffer_get_iter_at_mark(buffer, &from, start);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &to, end);
        if (p_gtk_text_iter_compare(&from, &to) < 0) {
            p_gtk_imhtml_delete(imhtml, &from, &to);
        }
    }
    if (start != NULL) {
        p_gtk_text_buffer_delete_mark(buffer, start);
    }
    if (end != NULL) {
        p_gtk_text_buffer_delete_mark(buffer, end);
    }
}

static void show_edit_notice(GtkIMHtml *imhtml, const char *html) {
    remove_edit_notice(imhtml);
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextIter where;
    p_gtk_text_buffer_get_end_iter(buffer, &where);
    // left gravity: before what is written
    p_gtk_text_buffer_create_mark(buffer, EDIT_NOTICE "-start", &where, TRUE);
    char *line = g_strdup_printf("<br><font color=\"#777777\">%s</font>", html);
    p_gtk_imhtml_insert_html_at_iter(imhtml, line, 0, &where);
    g_free(line);
    p_gtk_text_buffer_get_end_iter(buffer, &where);
    p_gtk_text_buffer_create_mark(buffer, EDIT_NOTICE "-end", &where, TRUE);
}

/*
 * A message of ours being edited in a conversation's input field, which is tinted meanwhile.
 * What the field held before comes back once the edit is sent or given up.
 */
typedef struct {
    char *id;
    char *draft;
    gulong key_handler;
} entry_edit;

static void entry_edit_free(gpointer data) {
    entry_edit *edit = data;
    g_free(edit->id);
    g_free(edit->draft);
    g_free(edit);
}

static void tint_entry(GtkWidget *entry, gboolean tint) {
    if (!tint) {
        p_gtk_widget_modify_base(entry, GTK_STATE_NORMAL, NULL);
        return;
    }
    GdkColor base = entry->style->base[GTK_STATE_NORMAL];
    GdkColor tinted = {0, base.red / 4 * 3 + 0xFFFF / 4, base.green / 4 * 3 + 0xC0C0 / 4, base.blue / 4 * 3};
    p_gtk_widget_modify_base(entry, GTK_STATE_NORMAL, &tinted);
}

typedef struct {
    GtkWidget *entry;
    char *draft;
} draft_to_restore;

// Once Pidgin has emptied the field after sending
static gboolean restore_draft(gpointer data) {
    draft_to_restore *restore = data;
    p_gtk_imhtml_delete((GtkIMHtml *)(restore->entry), NULL, NULL); // gtk_imhtml_clear(), a macro
    if (restore->draft != NULL && restore->draft[0]) {
        p_gtk_imhtml_append_text_with_images((GtkIMHtml *)(restore->entry), restore->draft, 0, NULL);
    }
    g_object_unref(restore->entry);
    g_free(restore->draft);
    g_free(restore);
    return FALSE;
}

// Ends the edit in the input field, giving the ID of the message that was edited
static char *end_entry_edit(PurpleConversation *conv) {
    PidginConversation *gtkconv = get_imhtml(conv) != NULL ? PIDGIN_CONVERSATION(conv) : NULL;
    entry_edit *edit = gtkconv != NULL ? g_object_get_data(G_OBJECT(gtkconv->entry), ENTRY_EDIT_KEY) : NULL;
    if (edit == NULL) {
        return NULL;
    }
    char *id = g_strdup(edit->id);
    g_signal_handler_disconnect(gtkconv->entry, edit->key_handler);
    tint_entry(gtkconv->entry, FALSE);
    remove_edit_notice((GtkIMHtml *)(gtkconv->imhtml));
    draft_to_restore *restore = g_new0(draft_to_restore, 1);
    restore->entry = g_object_ref(gtkconv->entry);
    restore->draft = g_strdup(edit->draft);
    g_idle_add(restore_draft, restore);
    g_object_set_data(G_OBJECT(gtkconv->entry), ENTRY_EDIT_KEY, NULL);
    return id;
}

char *gowhatsapp_pidgin_take_edit(PurpleConversation *conv) {
    return ui_available ? end_entry_edit(conv) : NULL;
}

static gboolean entry_key_pressed(GtkWidget *entry, GdkEventKey *event, gpointer data) {
    if (event->keyval != GDK_Escape) {
        return FALSE;
    }
    PurpleConversation *conv = data;
    if (g_list_find(purple_get_conversations(), conv) != NULL) {
        g_free(end_entry_edit(conv));
    }
    return TRUE;
}

static void begin_entry_edit(PurpleConversation *conv, const char *id, const char *text) {
    PidginConversation *gtkconv = PIDGIN_CONVERSATION(conv);
    GtkWidget *entry = gtkconv->entry;
    entry_edit *edit = g_object_get_data(G_OBJECT(entry), ENTRY_EDIT_KEY);
    if (edit == NULL) {
        // another edit begun meanwhile keeps the draft from before the first
        edit = g_new0(entry_edit, 1);
        edit->draft = p_gtk_imhtml_get_markup((GtkIMHtml *)(entry));
        edit->key_handler = g_signal_connect(entry, "key-press-event", G_CALLBACK(entry_key_pressed), conv);
        g_object_set_data_full(G_OBJECT(entry), ENTRY_EDIT_KEY, edit, entry_edit_free);
    }
    g_free(edit->id);
    edit->id = g_strdup(id);
    show_edit_notice((GtkIMHtml *)(gtkconv->imhtml), "Editing a message: send it to change the message, or press Esc to leave it as it was.");
    p_gtk_imhtml_delete((GtkIMHtml *)(entry), NULL, NULL); // gtk_imhtml_clear(), a macro
    p_gtk_text_buffer_set_text(gtkconv->entry_buffer, text, -1);
    tint_entry(entry, TRUE);
    p_gtk_widget_grab_focus(entry);
}

typedef struct {
    PurpleConversation *conv;
    char *id;
    char *text;
} edit_request;

static void edit_request_free(gpointer data, GClosure *closure) {
    edit_request *request = data;
    g_free(request->id);
    g_free(request->text);
    g_free(request);
}

static void edit_request_free_later(gpointer data) {
    edit_request *request = data;
    g_free(request->id);
    g_free(request->text);
    g_free(request);
}

/*
 * Asked first, as it cannot be undone, and whether it is wiped from the logs too. The request is
 * freed by whichever button is picked; a dialog closed by its window, which calls neither, keeps
 * its few bytes.
 */
#define DELETE_TITLE "Delete Message"
#define WIPE_FIELD "wipe"

static void deletion_confirmed(gpointer data, PurpleRequestFields *fields) {
    edit_request *request = data;
    if (g_list_find(purple_get_conversations(), request->conv) != NULL) {
        char *command = g_strdup_printf("?delete %s %s", request->id, purple_request_fields_get_bool(fields, WIPE_FIELD) ? "wipe" : "keep");
        purple_debug_info(GOWHATSAPP_NAME, "Deleting message %s.\n", request->id);
        gowhatsapp_go_send_message(purple_conversation_get_account(request->conv), (char *)chat_of(request->conv), command, purple_conversation_get_type(request->conv) == PURPLE_CONV_TYPE_CHAT);
        g_free(command);
    }
    edit_request_free_later(request);
}

static void deletion_cancelled(gpointer data, PurpleRequestFields *fields) {
    edit_request_free_later(data);
}

/*
 * Cancel the default of the dialog of fields just opened, the newest, as of Pidgin's question asked
 * with buttons: in a dialog of fields, OK is. Pidgin puts Cancel before OK. Not by its title,
 * which on Windows is Pidgin's own.
 */
static void default_to_cancel(void) {
    if (!cancel_by_default) {
        return;
    }
    GList *windows = p_gtk_window_list_toplevels();
    GtkWindow *dialog = NULL;
    for (GList *w = windows; w != NULL; w = w->next) {
        if (purple_strequal(p_gtk_window_get_role(w->data), "multifield")) {
            // the newest, listed last
            dialog = w->data;
        }
    }
    g_list_free(windows);
    GtkWidget *actions = dialog != NULL ? p_gtk_dialog_get_action_area((GtkDialog *)(dialog)) : NULL;
    GList *buttons = actions != NULL ? p_gtk_container_get_children((GtkContainer *)(actions)) : NULL;
    if (buttons != NULL) {
        p_gtk_widget_grab_default(buttons->data);
        p_gtk_widget_grab_focus(buttons->data);
    }
    g_list_free(buttons);
}

static void delete_chosen(GtkWidget *item, gpointer data) {
    edit_request *chosen = data;
    if (g_list_find(purple_get_conversations(), chosen->conv) == NULL) {
        return;
    }
    // the dialog outlives the menu: its own copy
    edit_request *request = g_new0(edit_request, 1);
    request->conv = chosen->conv;
    request->id = g_strdup(chosen->id);
    PurpleAccount *account = purple_conversation_get_account(chosen->conv);
    PurpleRequestFields *fields = purple_request_fields_new();
    PurpleRequestFieldGroup *group = purple_request_field_group_new(NULL);
    purple_request_fields_add_group(fields, group);
    // as set for the chat, the message being ours
    gboolean wipe = gowhatsapp_wipes_deleted(account, chat_of(chosen->conv), purple_conversation_get_type(chosen->conv) == PURPLE_CONV_TYPE_CHAT, TRUE);
    purple_request_field_group_add_field(group, purple_request_field_bool_new(WIPE_FIELD, "Wipe it from the log too", wipe));
    void *handle = purple_request_fields(chosen->conv, DELETE_TITLE, "Delete the message for everyone?",
        "It is taken out of the chat on every member's device.", fields,
        "_Delete", G_CALLBACK(deletion_confirmed), "_Cancel", G_CALLBACK(deletion_cancelled),
        account, NULL, chosen->conv, request);
    if (handle == NULL) {
        edit_request_free_later(request);
        return;
    }
    default_to_cancel();
}


static void forward_chosen_from_menu(GtkWidget *item, gpointer data) {
    edit_request *request = data;
    if (g_list_find(purple_get_conversations(), request->conv) != NULL) {
        gowhatsapp_ask_forward(purple_conversation_get_account(request->conv), chat_of(request->conv), request->id);
    }
}

static void edit_chosen(GtkWidget *item, gpointer data) {
    edit_request *request = data;
    if (g_list_find(purple_get_conversations(), request->conv) != NULL) {
        begin_entry_edit(request->conv, request->id, request->text);
    }
}

/*
 * Where a part of a message ends, FALSE if trimmed away. The one with the message's text ends where
 * the message does: that text written anew, as by an edit, has only the message's own end moved.
 */
static gboolean get_part_end(GtkTextBuffer *buffer, guint part, const char *id, GtkTextIter *end) {
    GtkTextMark *end_mark = get_part_mark(buffer, MARK_PART_END, part, id);
    if (end_mark == NULL) {
        return FALSE;
    }
    p_gtk_text_buffer_get_iter_at_mark(buffer, end, end_mark);
    GtkTextMark *part_body = get_part_mark(buffer, MARK_PART_BODY, part, id);
    GtkTextMark *body = get_mark(buffer, MARK_BODY, id);
    GtkTextMark *message_end = get_mark(buffer, MARK_END, id);
    if (part_body != NULL && body != NULL && message_end != NULL) {
        GtkTextIter part_text, text, last;
        p_gtk_text_buffer_get_iter_at_mark(buffer, &part_text, part_body);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &text, body);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &last, message_end);
        if (p_gtk_text_iter_compare(&part_text, &text) == 0 && p_gtk_text_iter_compare(end, &last) < 0) {
            *end = last;
        }
    }
    return TRUE;
}

// The ID of the message written where the iter is, if any
static char *find_message_at(GtkTextBuffer *buffer, const GtkTextIter *where) {
    GtkTextIter iter = *where;
    do {
        GSList *marks = p_gtk_text_iter_get_marks(&iter);
        for (GSList *mark = marks; mark != NULL; mark = mark->next) {
            const char *name = p_gtk_text_mark_get_name(mark->data);
            // its first part's start too: a picture's, before its caption, where MARK_START is
            if (name != NULL && g_str_has_prefix(name, MARK_PART_START)) {
                // within that part only: another message may stand between it and the next
                const char *rest = name + strlen(MARK_PART_START);
                const char *dash = strchr(rest, '-');
                GtkTextIter end;
                char *found = dash != NULL && get_part_end(buffer, atoi(rest), dash + 1, &end) && p_gtk_text_iter_compare(where, &end) < 0 ? g_strdup(dash + 1) : NULL;
                g_slist_free(marks);
                return found;
            }
            gboolean first = name != NULL && g_str_has_prefix(name, MARK_FIRST);
            if (name != NULL && (first || g_str_has_prefix(name, MARK_START))) {
                const char *id = name + strlen(first ? MARK_FIRST : MARK_START);
                GtkTextMark *end_mark = get_mark(buffer, MARK_END, id);
                GtkTextIter end;
                if (end_mark != NULL) {
                    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
                }
                char *found = end_mark != NULL && p_gtk_text_iter_compare(where, &end) < 0 ? g_strdup(id) : NULL;
                g_slist_free(marks);
                // the latest message starting before it is the only one it may be in
                return found;
            }
        }
        g_slist_free(marks);
    } while (p_gtk_text_iter_backward_char(&iter));
    return NULL;
}

/*
 * Reactions: the line under a message lists them, each with its count if more than one, ours in
 * bold, as tdlib-purple does; pointed at, a reaction says who gave it; clicked, it is given as
 * ours, or ours taken back. The line is in the conversation only, not in its log.
 */
#define REACTION_TAG "gowhatsapp-reaction "
#define REACTION_NAMES_KEY "gowhatsapp-reaction-names"
#define REACTION_TIPS_KEY "gowhatsapp-reaction-tips"
// the reactions offered by a message's menu, WhatsApp's own first six
static const char *const quick_reactions[] = {"\xf0\x9f\x91\x8d", "\xe2\x9d\xa4\xef\xb8\x8f", "\xf0\x9f\x98\x82", "\xf0\x9f\x98\xae", "\xf0\x9f\x98\xa2", "\xf0\x9f\x99\x8f"};

// Gives a reaction as ours, or takes ours back (an empty emoji), as ?react does
static void react(PurpleConversation *conv, const char *id, const char *emoji) {
    char *command = g_strdup_printf("?react %s %s", id, emoji);
    gowhatsapp_go_send_message(purple_conversation_get_account(conv), (char *)chat_of(conv), command, purple_conversation_get_type(conv) == PURPLE_CONV_TYPE_CHAT);
    g_free(command);
}

typedef struct {
    PurpleConversation *conv;
    char *id;
    char *emoji;
} reaction_request;

static void reaction_request_free(gpointer data, GClosure *closure) {
    reaction_request *request = data;
    g_free(request->id);
    g_free(request->emoji);
    g_free(request);
}

static void reaction_chosen(GtkWidget *item, gpointer data) {
    reaction_request *request = data;
    if (g_list_find(purple_get_conversations(), request->conv) != NULL) {
        purple_debug_info(GOWHATSAPP_NAME, "Reaction %s to message %s picked.\n", request->emoji[0] ? request->emoji : "taken back", request->id);
        react(request->conv, request->id, request->emoji);
    }
}

static GtkWidget *reaction_item(PurpleConversation *conv, const char *label, const char *id, const char *emoji, GCallback chosen) {
    reaction_request *request = g_new0(reaction_request, 1);
    request->conv = conv;
    request->id = g_strdup(id);
    request->emoji = g_strdup(emoji);
    GtkWidget *item = p_gtk_menu_item_new_with_mnemonic(label);
    g_signal_connect_data(item, "activate", chosen, request, reaction_request_free, 0);
    return item;
}

/*
 * Whether what was typed as a reaction can be one: WhatsApp takes any text, not only an emoji (a
 * flag, a skin tone, a family joined by zero-width joiners), letters and words too, as its server
 * passes them on; not too long, though.
 */
#define REACTION_LENGTH_MAX 64 // bytes

static gboolean reaction_acceptable(const char *text) {
    return text != NULL && *text != '\0' && strlen(text) <= REACTION_LENGTH_MAX && g_utf8_validate(text, -1, NULL);
}

static void other_reaction_typed(gpointer data, const char *typed) {
    reaction_request *request = data;
    char *emoji = g_strstrip(g_strdup(typed != NULL ? typed : ""));
    if (g_list_find(purple_get_conversations(), request->conv) == NULL) {
        // closed meanwhile
    } else if (reaction_acceptable(emoji)) {
        purple_debug_info(GOWHATSAPP_NAME, "Reaction %s to message %s typed.\n", emoji, request->id);
        react(request->conv, request->id, emoji);
    } else if (*emoji != '\0') {
        purple_conversation_write(request->conv, "", "Not sent as a reaction: too long for one.", PURPLE_MESSAGE_SYSTEM | PURPLE_MESSAGE_NO_LOG | PURPLE_MESSAGE_ERROR, time(NULL));
    }
    g_free(emoji);
    reaction_request_free(request, NULL);
}

static void other_reaction_cancelled(gpointer data, const char *typed) {
    reaction_request_free(data, NULL);
}

// Any emoji, as the phone app takes: typed, pasted or picked by the desktop's emoji input
// the emoji the picker offers, by its rows
typedef struct {
    reaction_request *request;
    char **emoji;
} reaction_picker;

static void reaction_picked(int index, const char *typed, gpointer data) {
    reaction_picker *picker = data;
    // the conversation may have closed meanwhile; that checks it
    if (index >= 0) {
        other_reaction_typed(picker->request, picker->emoji[index]);
    } else {
        other_reaction_typed(picker->request, typed);
    }
    picker->request = NULL; // freed there
}

static void reaction_picker_free(gpointer data) {
    reaction_picker *picker = data;
    if (picker->request != NULL) {
        reaction_request_free(picker->request, NULL);
    }
    g_strfreev(picker->emoji);
    g_free(picker);
}

/*
 * The emoji by their names (see emoji_names.go), searched by any word of them, in the user's
 * language or in English; what is typed taken as it is too, as WhatsApp takes any text. FALSE
 * without the picker (not Pidgin), or without names.
 */
static gboolean pick_reaction(reaction_request *request, const char *initial) {
    char *names = gowhatsapp_go_emoji_names();
    char **lines = g_strsplit(names != NULL ? names : "", "\n", -1);
    g_free(names);
    guint count = 0;
    GPtrArray *emoji = g_ptr_array_new();
    GPtrArray *labels = g_ptr_array_new_with_free_func(g_free);
    GPtrArray *details = g_ptr_array_new_with_free_func(g_free);
    GPtrArray *tooltips = g_ptr_array_new_with_free_func(g_free);
    for (char **line = lines; *line != NULL; line++) {
        char **fields = g_strsplit(*line, "\t", 3);
        if (g_strv_length(fields) == 3) {
            g_ptr_array_add(emoji, g_strdup(fields[0]));
            g_ptr_array_add(labels, g_strdup_printf("%s   %s", fields[0], fields[1]));
            g_ptr_array_add(details, g_strdup(fields[2]));
            // pointed at, the emoji as big as the font draws it, with its name
            char *emoji_markup = g_markup_escape_text(fields[0], -1);
            char *name_markup = g_markup_escape_text(fields[1], -1);
            g_ptr_array_add(tooltips, g_strdup_printf("<span size=\"72000\">%s</span>\n%s", emoji_markup, name_markup));
            g_free(name_markup);
            g_free(emoji_markup);
            count++;
        }
        g_strfreev(fields);
    }
    g_strfreev(lines);
    g_ptr_array_add(emoji, NULL);
    if (count == 0) {
        // no names to find any by: the field asks, as without the picker
        g_strfreev((char **)g_ptr_array_free(emoji, FALSE));
        g_ptr_array_free(labels, TRUE);
        g_ptr_array_free(details, TRUE);
        g_ptr_array_free(tooltips, TRUE);
        return FALSE;
    }
    reaction_picker *picker = g_new0(reaction_picker, 1);
    picker->request = request;
    picker->emoji = (char **)g_ptr_array_free(emoji, FALSE);
    gboolean asked = gowhatsapp_pidgin_choose_one("React", "Find an emoji by a word of it, or type what to react with, as WhatsApp takes any text:",
        (const char *const *)labels->pdata, (const char *const *)details->pdata, (const char *const *)tooltips->pdata, count,
        "React with \xc2\xab<b>%s</b>\xc2\xbb, as typed", initial, reaction_picked, picker, reaction_picker_free);
    if (!asked) {
        picker->request = NULL; // the caller's still
        reaction_picker_free(picker);
    }
    g_ptr_array_free(labels, TRUE);
    g_ptr_array_free(details, TRUE);
    g_ptr_array_free(tooltips, TRUE);
    return asked;
}

static void other_reaction_chosen(GtkWidget *item, gpointer data) {
    reaction_request *picked = data;
    if (g_list_find(purple_get_conversations(), picked->conv) == NULL) {
        return;
    }
    reaction_request *request = g_new0(reaction_request, 1);
    request->conv = picked->conv;
    request->id = g_strdup(picked->id);
    if (pick_reaction(request, picked->emoji)) {
        return;
    }
    purple_request_input(picked->conv, "React", "React with any emoji, or any text",
        "Type or paste what to react with: an emoji (a flag or a skin tone counts as one), or any text, as WhatsApp takes it.",
        picked->emoji, FALSE, FALSE, NULL,
        "_React", G_CALLBACK(other_reaction_typed), "_Cancel", G_CALLBACK(other_reaction_cancelled),
        purple_conversation_get_account(picked->conv), NULL, picked->conv, request);
}

/*
 * "React" with WhatsApp's quick reactions, then ours if it is none of them, ours marked, and
 * "Other Emoji..." for any; and "Take Back Reaction" if we gave one.
 */
static void add_reaction_items(PurpleConversation *conv, GtkWidget *menu, const char *id, const char *own) {
    GtkWidget *submenu = p_gtk_menu_new();
    gboolean own_listed = own[0] == '\0';
    for (gsize i = 0; i < G_N_ELEMENTS(quick_reactions); i++) {
        own_listed = own_listed || purple_strequal(own, quick_reactions[i]);
        char *label = purple_strequal(own, quick_reactions[i]) ? g_strdup_printf("%s \xe2\x9c\x93", quick_reactions[i]) : g_strdup(quick_reactions[i]);
        p_gtk_menu_shell_append((GtkMenuShell *)submenu, reaction_item(conv, label, id, quick_reactions[i], G_CALLBACK(reaction_chosen)));
        g_free(label);
    }
    if (!own_listed) {
        char *label = g_strdup_printf("%s \xe2\x9c\x93", own);
        p_gtk_menu_shell_append((GtkMenuShell *)submenu, reaction_item(conv, label, id, own, G_CALLBACK(reaction_chosen)));
        g_free(label);
    }
    GtkWidget *other = reaction_item(conv, "_Other Emoji\xe2\x80\xa6", id, own, G_CALLBACK(other_reaction_chosen));
    p_gtk_menu_shell_append((GtkMenuShell *)submenu, p_gtk_separator_menu_item_new());
    p_gtk_menu_shell_append((GtkMenuShell *)submenu, other);
    GtkWidget *item = p_gtk_menu_item_new_with_mnemonic("_React");
    p_gtk_menu_item_set_submenu((GtkMenuItem *)item, submenu);
    p_gtk_menu_shell_append((GtkMenuShell *)menu, p_gtk_separator_menu_item_new());
    p_gtk_menu_shell_append((GtkMenuShell *)menu, item);
    if (own[0]) {
        p_gtk_menu_shell_append((GtkMenuShell *)menu, reaction_item(conv, "_Take Back Reaction", id, "", G_CALLBACK(reaction_chosen)));
    }
    p_gtk_widget_show_all(menu);
}

// The message and the emoji a reaction's tag is for, from its name
static gboolean reaction_of_tag(GtkTextTag *tag, char **id, char **emoji) {
    char *name = NULL;
    g_object_get(G_OBJECT(tag), "name", &name, NULL);
    gboolean found = name != NULL && g_str_has_prefix(name, REACTION_TAG);
    if (found) {
        char **parts = g_strsplit(name + strlen(REACTION_TAG), "\t", 2);
        found = parts[0] != NULL && parts[1] != NULL;
        if (found) {
            *id = g_strdup(parts[0]);
            *emoji = g_strdup(parts[1]);
        }
        g_strfreev(parts);
    }
    g_free(name);
    return found;
}

static GtkTextTag *reaction_tag_at(const GtkTextIter *where) {
    GSList *tags = p_gtk_text_iter_get_tags(where);
    GtkTextTag *found = NULL;
    for (GSList *tag = tags; tag != NULL && found == NULL; tag = tag->next) {
        if (g_object_get_data(G_OBJECT(tag->data), REACTION_NAMES_KEY) != NULL) {
            found = tag->data;
        }
    }
    g_slist_free(tags);
    return found;
}

// Clicked: given as ours, or ours taken back if it is the one
static gboolean reaction_event(GtkTextTag *tag, GObject *view, GdkEvent *event, GtkTextIter *where, gpointer data) {
    PurpleConversation *conv = data;
    if (event->type != GDK_BUTTON_RELEASE || event->button.button != 1 || g_list_find(purple_get_conversations(), conv) == NULL) {
        return FALSE;
    }
    char *id = NULL, *emoji = NULL;
    if (reaction_of_tag(tag, &id, &emoji)) {
        char *own = gowhatsapp_go_own_reaction(purple_conversation_get_account(conv), (char *)chat_of(conv), id);
        if (own != NULL) {
            gboolean ours = purple_strequal(own, emoji);
            purple_debug_info(GOWHATSAPP_NAME, "Reaction %s to message %s clicked: %s.\n", emoji, id, ours ? "taking it back" : "giving it");
            react(conv, id, ours ? "" : emoji);
            g_free(own);
        }
    }
    g_free(id);
    g_free(emoji);
    // not taken for the start of a selection
    return TRUE;
}

// Pointed at: who gave it
static gboolean querying_tooltip(GtkWidget *view, gint x, gint y, gboolean keyboard, GtkTooltip *tooltip, gpointer data) {
    if (keyboard) {
        return FALSE;
    }
    gint buffer_x, buffer_y;
    GtkTextIter where;
    p_gtk_text_view_window_to_buffer_coords((GtkTextView *)view, GTK_TEXT_WINDOW_WIDGET, x, y, &buffer_x, &buffer_y);
    p_gtk_text_view_get_iter_at_location((GtkTextView *)view, &where, buffer_x, buffer_y);
    GtkTextTag *tag = reaction_tag_at(&where);
    const char *names = tag != NULL ? g_object_get_data(G_OBJECT(tag), REACTION_NAMES_KEY) : NULL;
    if (names == NULL) {
        return FALSE;
    }
    p_gtk_tooltip_set_text(tooltip, names);
    return TRUE;
}

// Writes the line of a message's reactions under it anew, the view left as it is
// moved to the end of the message's widgets, if they are after it
static void after_widgets(GtkTextBuffer *buffer, const char *id, GtkTextIter *where) {
    GtkTextMark *mark = get_mark(buffer, MARK_WIDGETS, id);
    GtkTextIter widgets_end;
    if (mark != NULL) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, &widgets_end, mark);
        if (p_gtk_text_iter_compare(where, &widgets_end) < 0) {
            *where = widgets_end;
        }
    }
}

// Takes out the message's widgets, as of a poll, with the line break before them
static void take_out_widgets(GtkIMHtml *imhtml, const char *id) {
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextMark *end_mark = get_mark(buffer, MARK_END, id);
    GtkTextMark *widgets_mark = get_mark(buffer, MARK_WIDGETS, id);
    if (end_mark == NULL || widgets_mark == NULL) {
        return;
    }
    GtkTextIter end, widgets_end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &widgets_end, widgets_mark);
    if (p_gtk_text_iter_compare(&end, &widgets_end) < 0) {
        p_gtk_imhtml_delete(imhtml, &end, &widgets_end);
    }
    p_gtk_text_buffer_delete_mark(buffer, widgets_mark);
}

gboolean gowhatsapp_pidgin_can_show_message_widgets(void) {
    return ui_available && widgets_available;
}

void gowhatsapp_pidgin_remove_message_widget(PurpleConversation *conv, const char *id) {
    GtkIMHtml *imhtml = gowhatsapp_pidgin_can_show_message_widgets() ? get_imhtml(conv) : NULL;
    if (imhtml != NULL && imhtml->text_buffer != NULL) {
        take_out_widgets(imhtml, id);
    }
}

/*
 * Puts the widget on a line of its own right after the message, before its reactions, in
 * place of what was there; into the conversation only, not the log. FALSE, letting go of the
 * widget, if the message is not shown.
 */
gboolean gowhatsapp_pidgin_show_message_widget(PurpleConversation *conv, const char *id, GtkWidget *widget) {
    GtkIMHtml *imhtml = gowhatsapp_pidgin_can_show_message_widgets() ? get_imhtml(conv) : NULL;
    GtkTextBuffer *buffer = imhtml != NULL ? imhtml->text_buffer : NULL;
    GtkTextMark *start_mark = buffer != NULL ? get_mark(buffer, MARK_START, id) : NULL;
    GtkTextMark *end_mark = buffer != NULL ? get_mark(buffer, MARK_END, id) : NULL;
    GtkTextIter start, end;
    if (start_mark != NULL && end_mark != NULL) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    }
    if (end_mark == NULL || start_mark == NULL || p_gtk_text_iter_compare(&start, &end) >= 0) {
        // nowhere to go, as trimmed away by Pidgin: let go of it
        g_object_ref_sink(widget);
        g_object_unref(widget);
        return FALSE;
    }
    GtkAdjustment *adjustment = ((GtkTextView *)imhtml)->vadjustment;
    gboolean at_bottom = adjustment != NULL && adjustment->value >= adjustment->upper - adjustment->page_size - 1;
    take_out_widgets(imhtml, id);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    // right gravity only while it goes in: after what is put in
    GtkTextMark *after = p_gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
    p_gtk_imhtml_insert_html_at_iter(imhtml, "<br>", GTK_IMHTML_NO_SCROLL, &end);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, after);
    GtkTextChildAnchor *anchor = p_gtk_text_buffer_create_child_anchor(buffer, &end);
    p_gtk_text_view_add_child_at_anchor((GtkTextView *)imhtml, widget, anchor);
    p_gtk_widget_show_all(widget);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, after);
    set_mark(buffer, MARK_WIDGETS, id, &end);
    p_gtk_text_buffer_delete_mark(buffer, after);
    // taken out and put back, they left the conversation short of its end, where it was
    if (at_bottom) {
        p_gtk_imhtml_scroll_to_end(imhtml, FALSE);
    }
    return TRUE;
}

static void place_reactions(PurpleConversation *conv, GtkIMHtml *imhtml, const char *id, const char *text) {
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextMark *start_mark = get_mark(buffer, MARK_START, id);
    GtkTextMark *end_mark = get_mark(buffer, MARK_END, id);
    if (start_mark == NULL || end_mark == NULL) {
        return;
    }
    GtkTextIter start;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
    // the line as it was goes
    GtkTextIter end, line_end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    if (p_gtk_text_iter_compare(&start, &end) >= 0) {
        // trimmed away by Pidgin, its marks left at the top: no line for it
        return;
    }
    // after the message's widgets, if it has any
    after_widgets(buffer, id, &end);
    GtkTextMark *line_mark = get_mark(buffer, MARK_REACTIONS, id);
    if (line_mark != NULL) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, &line_end, line_mark);
        if (p_gtk_text_iter_compare(&end, &line_end) < 0) {
            p_gtk_imhtml_delete(imhtml, &end, &line_end);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
            after_widgets(buffer, id, &end);
        }
        p_gtk_text_buffer_delete_mark(buffer, line_mark);
    }
    if (text == NULL || text[0] == '\0') {
        return;
    }
    // right gravity only while the line goes in: kept so at the end of the conversation, it would go past the next message too
    GtkTextMark *after = p_gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
    char **lines = g_strsplit(text, "\n", -1);
    for (int i = 0; lines[i] != NULL; i++) {
        char **fields = g_strsplit(lines[i], "\t", 4);
        if (g_strv_length(fields) == 4) {
            const char *emoji = fields[0], *count = fields[1], *names = fields[3];
            gboolean ours = purple_strequal(fields[2], "1");
            p_gtk_imhtml_insert_html_at_iter(imhtml, i > 0 ? "<font size=\"2\">&nbsp;&nbsp;&nbsp;</font>" : "<br>", GTK_IMHTML_NO_SCROLL, &end);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &end, after);
            gint start = p_gtk_text_iter_get_offset(&end);
            char *escaped = g_markup_escape_text(emoji, -1);
            // a number, as reactions_text writes it
            int how_many = atoi(count);
            char *counted = how_many > 1 ? g_strdup_printf(" %d", how_many) : g_strdup("");
            char *html = g_strdup_printf("<font size=\"2\">%s%s%s%s</font>", ours ? "<b>" : "", escaped, counted, ours ? "</b>" : "");
            g_free(counted);
            p_gtk_imhtml_insert_html_at_iter(imhtml, html, GTK_IMHTML_NO_SCROLL, &end);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &end, after);
            g_free(html);
            g_free(escaped);
            // tagged as this message's reaction, for the tooltip and the click
            char *tag_name = g_strdup_printf(REACTION_TAG "%s\t%s", id, emoji);
            GtkTextTag *tag = p_gtk_text_tag_table_lookup(p_gtk_text_buffer_get_tag_table(buffer), tag_name);
            if (tag == NULL) {
                tag = p_gtk_text_buffer_create_tag(buffer, tag_name, NULL);
                g_signal_connect(tag, "event", G_CALLBACK(reaction_event), conv);
            }
            g_free(tag_name);
            g_object_set_data_full(G_OBJECT(tag), REACTION_NAMES_KEY, g_strdup(names), g_free);
            GtkTextIter from;
            p_gtk_text_buffer_get_iter_at_offset(buffer, &from, start);
            p_gtk_text_buffer_apply_tag(buffer, tag, &from, &end);
        }
        g_strfreev(fields);
    }
    g_strfreev(lines);
    set_mark(buffer, MARK_REACTIONS, id, &end);
    p_gtk_text_buffer_delete_mark(buffer, after);
    if (g_object_get_data(G_OBJECT(imhtml), REACTION_TIPS_KEY) == NULL) {
        g_signal_connect(imhtml, "query-tooltip", G_CALLBACK(querying_tooltip), NULL);
        g_object_set_data(G_OBJECT(imhtml), REACTION_TIPS_KEY, GINT_TO_POINTER(1));
        p_gtk_widget_set_has_tooltip((GtkWidget *)imhtml, TRUE);
    }
}

void gowhatsapp_pidgin_show_reactions(PurpleConversation *conv, const char *id, const char *text) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    if (imhtml == NULL) {
        return;
    }
    // shown at the bottom, the conversation stays there with the line under its last message
    GtkAdjustment *adjustment = ((GtkTextView *)imhtml)->vadjustment;
    gboolean at_bottom = adjustment != NULL && adjustment->value >= adjustment->upper - adjustment->page_size - 1;
    place_reactions(conv, imhtml, id, text);
    if (at_bottom) {
        p_gtk_imhtml_scroll_to_end(imhtml, FALSE);
    }
}

/*
 * A message's sender, blocked or unblocked from its menu, as tdlib-purple has it: through purple's
 * list of those blocked, which tells WhatsApp (prpl add_deny and rem_deny), so that WhatsApp sends
 * nothing more of theirs. Only the one is added or removed: purple_privacy_deny(), in the privacy
 * mode "allow all", would empty the list first. Asking first is left out, as it can be undone.
 */
typedef struct {
    PurpleAccount *account;
    char *who;
    gboolean block;
} block_request;

static void block_request_free(gpointer data, GClosure *closure) {
    block_request *request = data;
    g_free(request->who);
    g_free(request);
}

static void block_chosen(GtkWidget *item, gpointer data) {
    block_request *request = data;
    if (g_list_find(purple_accounts_get_all(), request->account) == NULL) {
        return;
    }
    purple_debug_info(GOWHATSAPP_NAME, "%s %s from a message's menu.\n", request->block ? "Blocking" : "Unblocking", request->who);
    if (request->block) {
        purple_privacy_deny_add(request->account, request->who, FALSE);
    } else {
        purple_privacy_deny_remove(request->account, request->who, FALSE);
    }
}

static void add_block_item(PurpleConversation *conv, GtkWidget *menu, const char *sender) {
    PurpleAccount *account = purple_conversation_get_account(conv);
    gboolean blocked = g_slist_find_custom(account->deny, sender, (GCompareFunc)g_strcmp0) != NULL;
    PurpleBuddy *buddy = purple_find_buddy(account, sender);
    const char *name = buddy != NULL ? purple_buddy_get_contact_alias(buddy) : sender;
    char *label = g_strdup_printf(blocked ? "Unblock %s" : "Block %s", name);
    block_request *request = g_new0(block_request, 1);
    request->account = account;
    request->who = g_strdup(sender);
    request->block = !blocked;
    // with its label as it is: a name may have underscores, which a mnemonic would take
    GtkWidget *item = p_gtk_menu_item_new_with_label(label);
    g_signal_connect_data(item, "activate", G_CALLBACK(block_chosen), request, block_request_free, 0);
    p_gtk_menu_shell_append((GtkMenuShell *)menu, item);
    p_gtk_widget_show_all(menu);
    g_free(label);
}

/*
 * A message sent to disappear: how long it is to stay, in seconds, is kept on the input field
 * while Pidgin sends what the field holds, as its own "Send" does, and taken by the sending.
 */
static void send_expiring(GtkWidget *item, gpointer data) {
    PurpleConversation *conv = data;
    if (g_list_find(purple_get_conversations(), conv) == NULL || get_imhtml(conv) == NULL) {
        return;
    }
    GtkWidget *entry = PIDGIN_CONVERSATION(conv)->entry;
    guint seconds = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(item), ENTRY_EXPIRATION_KEY));
    g_object_set_data(G_OBJECT(entry), ENTRY_EXPIRATION_KEY, GUINT_TO_POINTER(seconds));
    g_signal_emit_by_name(entry, "message_send");
    // left by a field with nothing to send
    g_object_set_data(G_OBJECT(entry), ENTRY_EXPIRATION_KEY, NULL);
}

guint gowhatsapp_pidgin_take_expiration(PurpleConversation *conv) {
    if (!ui_available || conv == NULL || get_imhtml(conv) == NULL) {
        return 0;
    }
    GtkWidget *entry = PIDGIN_CONVERSATION(conv)->entry;
    guint seconds = GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(entry), ENTRY_EXPIRATION_KEY));
    g_object_set_data(G_OBJECT(entry), ENTRY_EXPIRATION_KEY, NULL);
    return seconds;
}

/*
 * The input field's menu gets "Send to Disappear", with the durations WhatsApp offers for its
 * disappearing messages. Not while a message is edited there: an edit keeps the message's own.
 */
static void add_expiring_send(PurpleConversation *conv, GtkWidget *entry, GtkWidget *menu) {
    static const struct {
        const char *label;
        guint seconds;
    } durations[] = {
        {"In _24 Hours", 24 * 60 * 60},
        {"In _7 Days", 7 * 24 * 60 * 60},
        {"In _90 Days", 90 * 24 * 60 * 60},
    };
    if (g_object_get_data(G_OBJECT(entry), ENTRY_EDIT_KEY) != NULL) {
        return;
    }
    GtkWidget *submenu = p_gtk_menu_new();
    for (size_t i = 0; i < G_N_ELEMENTS(durations); i++) {
        GtkWidget *item = p_gtk_menu_item_new_with_mnemonic(durations[i].label);
        g_object_set_data(G_OBJECT(item), ENTRY_EXPIRATION_KEY, GUINT_TO_POINTER(durations[i].seconds));
        g_signal_connect(item, "activate", G_CALLBACK(send_expiring), conv);
        p_gtk_menu_shell_append((GtkMenuShell *)(submenu), item);
    }
    GtkWidget *item = p_gtk_menu_item_new_with_mnemonic("Send to _Disappear");
    p_gtk_menu_item_set_submenu((GtkMenuItem *)(item), submenu);
    p_gtk_widget_set_sensitive(item, p_gtk_text_buffer_get_char_count(PIDGIN_CONVERSATION(conv)->entry_buffer) > 0);
    p_gtk_menu_shell_append((GtkMenuShell *)(menu), p_gtk_separator_menu_item_new());
    p_gtk_menu_shell_append((GtkMenuShell *)(menu), item);
    p_gtk_widget_show_all(menu);
}

/*
 * The menu of a conversation's text, as Pidgin opens it with the right button, gets "Edit
 * Message" on a message of ours that can still be edited; that of its input field gets "Send to
 * Disappear".
 */
static gboolean populating_popup(GSignalInvocationHint *hint, guint count, const GValue *params, gpointer data) {
    GtkWidget *view = count > 1 ? g_value_get_object(&params[0]) : NULL;
    GtkWidget *menu = view != NULL ? g_value_get_object(&params[1]) : NULL;
    PurpleConversation *conv = NULL;
    gboolean in_entry = FALSE;
    for (GList *c = purple_get_conversations(); view != NULL && c != NULL && conv == NULL; c = c->next) {
        GtkIMHtml *imhtml = get_imhtml(c->data);
        if (imhtml != NULL && (GtkWidget *)(imhtml) == view) {
            conv = c->data;
        } else if (imhtml != NULL && PIDGIN_CONVERSATION((PurpleConversation *)(c->data))->entry == view) {
            conv = c->data;
            in_entry = TRUE;
        }
    }
    // buddies merged into one tab share its text: the message is the one of the buddy shown
    if (conv != NULL && PIDGIN_CONVERSATION(conv)->active_conv != NULL) {
        conv = PIDGIN_CONVERSATION(conv)->active_conv;
    }
    if (conv == NULL || menu == NULL || chat_of(conv) == NULL) {
        return TRUE;
    }
    if (in_entry) {
        add_expiring_send(conv, view, menu);
        return TRUE;
    }
    gint x, y, buffer_x, buffer_y;
    GtkTextIter where;
    p_gtk_widget_get_pointer(view, &x, &y);
    p_gtk_text_view_window_to_buffer_coords((GtkTextView *)(view), GTK_TEXT_WINDOW_WIDGET, x, y, &buffer_x, &buffer_y);
    // the character under the pointer, or the last of its line, if past it: not the place after,
    // which for the last of a message is past its end
    gint trailing;
    p_gtk_text_view_get_iter_at_position((GtkTextView *)(view), &where, &trailing, buffer_x, buffer_y);
    char *id = find_message_at(((GtkIMHtml *)view)->text_buffer, &where);
    char *target = id != NULL ? gowhatsapp_go_reply_target(purple_conversation_get_account(conv), (char *)chat_of(conv), id) : NULL;
    if (target != NULL) {
        // "sender\ntext", the sender's name having no line break
        char *text_start = strchr(target, '\n');
        *text_start = '\0';
        pidgin_ui_reply_menu_item(conv, menu, id, target, text_start + 1);
        free(target);
    }
    char *text = id != NULL ? gowhatsapp_go_editable_text(purple_conversation_get_account(conv), (char *)chat_of(conv), id) : NULL;
    char *own = id != NULL ? gowhatsapp_go_own_reaction(purple_conversation_get_account(conv), (char *)chat_of(conv), id) : NULL;
    if (own != NULL) {
        add_reaction_items(conv, menu, id, own);
        g_free(own);
    }
    char *sender = id != NULL ? gowhatsapp_go_message_sender(purple_conversation_get_account(conv), (char *)chat_of(conv), id) : NULL;
    if (sender != NULL) {
        add_block_item(conv, menu, sender);
        g_free(sender);
    }
    if (id != NULL && gowhatsapp_go_forwardable(purple_conversation_get_account(conv), (char *)chat_of(conv), id)) {
        edit_request *request = g_new0(edit_request, 1);
        request->conv = conv;
        request->id = g_strdup(id);
        GtkWidget *item = p_gtk_menu_item_new_with_mnemonic("_Forward...");
        g_signal_connect_data(item, "activate", G_CALLBACK(forward_chosen_from_menu), request, edit_request_free, 0);
        p_gtk_menu_shell_append((GtkMenuShell *)(menu), item);
        p_gtk_widget_show_all(menu);
    }
    if (id != NULL && gowhatsapp_go_deletable(purple_conversation_get_account(conv), (char *)chat_of(conv), id)) {
        edit_request *request = g_new0(edit_request, 1);
        request->conv = conv;
        request->id = g_strdup(id);
        GtkWidget *item = p_gtk_menu_item_new_with_mnemonic("_Delete Message...");
        g_signal_connect_data(item, "activate", G_CALLBACK(delete_chosen), request, edit_request_free, 0);
        p_gtk_menu_shell_append((GtkMenuShell *)(menu), p_gtk_separator_menu_item_new());
        p_gtk_menu_shell_append((GtkMenuShell *)(menu), item);
        p_gtk_widget_show_all(menu);
    }
    if (text != NULL) {
        edit_request *request = g_new0(edit_request, 1);
        request->conv = conv;
        request->id = id;
        request->text = text;
        id = NULL;
        GtkWidget *item = p_gtk_menu_item_new_with_mnemonic("_Edit Message");
        g_signal_connect_data(item, "activate", G_CALLBACK(edit_chosen), request, edit_request_free, 0);
        p_gtk_menu_shell_append((GtkMenuShell *)(menu), p_gtk_separator_menu_item_new());
        p_gtk_menu_shell_append((GtkMenuShell *)(menu), item);
        p_gtk_widget_show_all(menu);
    }
    g_free(id);
    // kept for every menu
    return TRUE;
}

/*
 * A conversation opened is filled with its latest lines from its logs, as tdlib-purple fills one
 * from Telegram and its log: as logged, pictures and all, not logged again; a message the log
 * marks with its ID gets its marks, to be edited, reacted to and deleted as one shown since.
 * Only logs in HTML are read.
 */
#define HISTORY_LINES 50
#define LOG_HEADER_END "</b></span> "

// A log's lines of messages and notices, oldest first; its document's own lines left out, and
// libpurple's notice of each time the account disconnected, which would crowd out the messages.
// A message of several lines is logged over as many, the time on the first only and the message's
// marker at the end of the last: they are one line, as they were one message.
static GPtrArray *logged_lines(const char *content) {
    GPtrArray *lines = g_ptr_array_new_with_free_func(g_free);
    char *disconnected = g_markup_escape_text(g_dgettext("pidgin", "The account has disconnected and you are no longer in this chat. You will automatically rejoin the chat when the account reconnects."), -1);
    char **all = g_strsplit(content, "\n", -1);
    GString *entry = NULL;
    for (char **line = all; ; line++) {
        const char *time_start = *line != NULL ? strstr(*line, LOG_TIME_START) : NULL;
        const char *time_end = time_start != NULL ? strstr(time_start, LOG_TIME_END) : NULL;
        gboolean timed = time_start != NULL && time_start - *line <= 40 && time_end != NULL;
        // or nothing after the last line's end, in a log still written to
        gboolean document_end = *line == NULL || (**line == '\0' && line[1] == NULL) || g_str_has_prefix(*line, "</p>") || g_str_has_prefix(*line, "</body>") || g_str_has_prefix(*line, "</html>");
        if (entry != NULL && !timed && !document_end) {
            // the message's next line
            g_string_append_printf(entry, "<br>%s", *line);
            continue;
        }
        if (entry != NULL) {
            gsize length = entry->len;
            if (length >= 4 && g_ascii_strcasecmp(entry->str + length - 4, "<br>") == 0) {
                g_string_truncate(entry, length - 4);
            }
            g_ptr_array_add(lines, g_string_free(entry, FALSE));
            entry = NULL;
        }
        if (*line == NULL) {
            break;
        }
        if (!timed) {
            continue;
        }
        // as libpurple logs a notice: "(time)</span><b> notice</b>"
        const char *notice = time_end + strlen(LOG_TIME_END);
        if (time_start == *line && g_str_has_prefix(notice, "<b> ") && g_str_has_prefix(notice + strlen("<b> "), disconnected)) {
            continue;
        }
        entry = g_string_new(*line);
    }
    g_strfreev(all);
    g_free(disconnected);
    return lines;
}

// "<img src='name'>": the file beside the log, put into the image store, by its id; the ids to unreference once written
static char *load_logged_images(const char *html, const char *directory, GArray *image_ids) {
    GString *out = g_string_new(NULL);
    const char *p = html;
    const char *img;
    while ((img = strstr(p, "<img src=")) != NULL) {
        const char *name_start = img + strlen("<img src=");
        char quote = *name_start;
        const char *name_end = (quote == '\'' || quote == '"') ? strchr(name_start + 1, quote) : NULL;
        if (name_end == NULL) {
            break;
        }
        char *name = g_strndup(name_start + 1, name_end - name_start - 1);
        char *base = g_path_get_basename(name);
        char *path = g_build_filename(directory, base, NULL);
        gchar *data = NULL;
        gsize size = 0;
        g_string_append_len(out, p, img - p);
        if (purple_strequal(base, name) && g_file_get_contents(path, &data, &size, NULL)) {
            // the store takes the data
            int id = purple_imgstore_add_with_id(data, size, base);
            g_array_append_val(image_ids, id);
            g_string_append_printf(out, "<img id=\"%d\"", id);
        } else {
            g_string_append(out, "<img alt=\"\"");
        }
        g_free(path);
        g_free(base);
        g_free(name);
        p = name_end + 1;
    }
    g_string_append(out, p);
    char *shown = g_string_free(out, FALSE);
    // links in the message, as Pidgin makes them of one shown as it comes: logged as it came
    char *body = strstr(shown, LOG_HEADER_END);
    body = body != NULL ? body + strlen(LOG_HEADER_END) : strstr(shown, LOG_TIME_END);
    if (body != NULL) {
        char *linked = purple_markup_linkify(body);
        *body = '\0';
        char *joined = g_strconcat(shown, linked, NULL);
        g_free(linked);
        g_free(shown);
        shown = joined;
    }
    return shown;
}

// Whether a logged message's text is all blanks, as wiped, but for line breaks
static gboolean is_wiped(const char *text) {
    for (const char *at = text; *at != '\0';) {
        if (g_ascii_strncasecmp(at, "<br>", 4) == 0) {
            at += 4;
        } else if (g_ascii_strncasecmp(at, "<br/>", 5) == 0) {
            at += 5;
        } else if (is_space(*at)) {
            at++;
        } else {
            return FALSE;
        }
    }
    return TRUE;
}

// Inserts HTML at the mark, of right gravity, which stays after it
static void insert_at(GtkIMHtml *imhtml, GtkTextMark *at, const char *html) {
    GtkTextIter where;
    p_gtk_text_buffer_get_iter_at_mark(imhtml->text_buffer, &where, at);
    p_gtk_imhtml_insert_html_at_iter(imhtml, html, GTK_IMHTML_NO_SCROLL, &where);
}

/*
 * A conversation's text, as tdlib-purple keeps a tab: filled from its logs, and going back as it
 * is scrolled to its top; kept to half of the lines Pidgin keeps (its preference
 * "scrollback_lines"), trimmed by whole messages: the newest taken off as earlier ones come above,
 * written back from the logs as it is scrolled to its end, the earliest then taken off. While it
 * stops short of the newest, what comes is logged and not shown, until it is scrolled there, or a
 * message is sent.
 *
 * Each line read back has a mark where it starts, with its place in the logs: the log's path, and
 * the line's number among those logged_lines() gives of it.
 */
#define HISTORY_KEY "gowhatsapp-history"
#define SCROLLBACK_PREF "/pidgin/conversations/scrollback_lines"
#define LATER_LINES 50

typedef struct {
    char *path; // NULL: before all logs
    gint line;  // G_MAXINT: after the log's last line
} log_place;

typedef struct {
    GtkTextMark *mark;
    log_place place;
    gboolean taken_out; // its message deleted for us, as the store has it: not shown
} line_mark;

typedef struct {
    GtkTextBuffer *buffer;
    GPtrArray *lines;       // of line_mark
    log_place live;         // where what is shown as it comes starts in the logs
    GtkTextMark *live_mark; // and in the text; NULL while it stops short of the newest
    gboolean stops_short;
    log_place end;          // the first line not shown, where it stops short
    GtkTextMark *end_mark;  // and where it goes: before what is shown as it comes all the same
    char *end_id;           // the message ending there, if known: its end moves as its reactions change
    guint idle;
    gboolean cut;           // Pidgin's trim of its scrollback ended inside a line read back, the rest of it at the top
    gboolean reread;        // that line taken out: the logs read on from before where it was followed
    log_place after_cut;    // (see take_out_cut)
    gboolean asked_phone;   // past the oldest log, the phone was asked for what came before
    time_t awaiting_phone;  // since when its answer is awaited; 0 if answered
    guint64 phone_token;    // the request awaited, as the Go part counts them
    GHashTable *written;    // the IDs of the messages written from the logs, whichever batch
    gboolean unlogged;      // a message shown that came while not logged: the logs cannot give it back
} history_state;

typedef struct {
    char *html;
    char *directory;
    log_place place;
} taken_line;

static void line_mark_free(gpointer data) {
    line_mark *line = data;
    g_free(line->place.path);
    g_free(line);
}

static void taken_line_free(gpointer data) {
    taken_line *line = data;
    g_free(line->html);
    g_free(line->directory);
    g_free(line->place.path);
    g_free(line);
}

static void set_place(log_place *place, const char *path, gint line) {
    char *copy = g_strdup(path);
    g_free(place->path);
    place->path = copy;
    place->line = line;
}

// logs by their names, which start with the time they were opened
// When a log was begun, as libpurple reads its name (2026-11-01.011000-0500EST.html): the instant, its zone counted; 0 if not so named
static time_t log_begun(const char *base) {
    const char *rest = NULL;
    long zone = PURPLE_NO_TZ_OFF;
    time_t when = purple_str_to_time(base, FALSE, NULL, &zone, &rest);
    return rest != NULL && zone != PURPLE_NO_TZ_OFF ? when : 0;
}

// Logs in the order they were begun, their zones counted (a clock set back makes names of later ones sort first), then by name
static gint compare_paths(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return a == NULL ? (b == NULL ? 0 : -1) : 1;
    }
    char *x = g_path_get_basename(a);
    char *y = g_path_get_basename(b);
    time_t x_begun = log_begun(x), y_begun = log_begun(y);
    gint result = x_begun != 0 && y_begun != 0 && x_begun != y_begun ? (x_begun > y_begun) - (x_begun < y_begun) : strcmp(x, y);
    g_free(x);
    g_free(y);
    return result;
}

static gint compare_places(const log_place *a, const log_place *b) {
    gint by_path = compare_paths(a->path, b->path);
    return by_path != 0 ? by_path : (a->line > b->line) - (a->line < b->line);
}

static gint by_path(gconstpointer a, gconstpointer b) {
    return compare_paths(*(const char *const *)a, *(const char *const *)b);
}

// The conversation's logs in HTML, oldest first: by when they were begun, as places in them are compared
static GPtrArray *list_logs(PurpleConversation *conv) {
    PurpleLogType type = purple_conversation_get_type(conv) == PURPLE_CONV_TYPE_CHAT ? PURPLE_LOG_CHAT : PURPLE_LOG_IM;
    GList *logs = purple_log_get_logs(type, purple_conversation_get_name(conv), purple_conversation_get_account(conv));
    GPtrArray *paths = g_ptr_array_new_with_free_func(g_free);
    for (GList *l = logs; l != NULL; l = l->next) {
        PurpleLogCommonLoggerData *data = ((PurpleLog *)l->data)->logger_data;
        if (data != NULL && data->path != NULL && g_str_has_suffix(data->path, ".html")) {
            g_ptr_array_add(paths, g_strdup(data->path));
        }
    }
    g_list_foreach(logs, (GFunc)purple_log_free, NULL);
    g_list_free(logs);
    g_ptr_array_sort(paths, by_path);
    return paths;
}

// NULL: not read
static GPtrArray *read_log(const char *path) {
    gchar *content = NULL;
    GPtrArray *lines = g_file_get_contents(path, &content, NULL, NULL) ? logged_lines(content) : NULL;
    g_free(content);
    return lines;
}

static void take(GPtrArray *taken, GPtrArray *logged, const char *path, gint line) {
    taken_line *one = g_new0(taken_line, 1);
    one->html = g_strdup(g_ptr_array_index(logged, line));
    one->directory = g_path_get_dirname(path);
    set_place(&one->place, path, line);
    g_ptr_array_add(taken, one);
}

// Up to so many lines of the logs before the place, newest first
static GPtrArray *take_older(PurpleConversation *conv, const log_place *from, guint count) {
    GPtrArray *taken = g_ptr_array_new_with_free_func(taken_line_free);
    if (from->path == NULL) {
        return taken;
    }
    GPtrArray *paths = list_logs(conv);
    // the log it is in, or, gone, the last one before it
    gint file = -1;
    gint end = G_MAXINT;
    for (guint i = 0; i < paths->len; i++) {
        gint order = compare_paths(g_ptr_array_index(paths, i), from->path);
        if (order < 0) {
            file = i;
        } else {
            if (order == 0) {
                file = i;
                end = from->line;
            }
            break;
        }
    }
    gboolean cleared = FALSE;
    for (; file >= 0 && taken->len < count && !cleared; file--, end = G_MAXINT) {
        const char *path = g_ptr_array_index(paths, file);
        GPtrArray *logged = read_log(path);
        if (logged == NULL) {
            break;
        }
        // taken from a cleared chat's notice, the first line shown: nothing before it
        if (end != G_MAXINT && end < (gint)logged->len && strstr(g_ptr_array_index(logged, end), GOWHATSAPP_CLEARED_MARKER) != NULL) {
            g_ptr_array_free(logged, TRUE);
            break;
        }
        gint line = MIN(end, (gint)logged->len);
        while (line > 0 && taken->len < count && !cleared) {
            line--;
            take(taken, logged, path, line);
            // cleared on another device: what came before is not shown again
            cleared = strstr(g_ptr_array_index(logged, line), GOWHATSAPP_CLEARED_MARKER) != NULL;
        }
        g_ptr_array_free(logged, TRUE);
    }
    g_ptr_array_free(paths, TRUE);
    return taken;
}

// Up to so many lines of the logs from the place on, oldest first; where the next would be, and whether there are more
static GPtrArray *take_newer(PurpleConversation *conv, const log_place *from, guint count, log_place *next, gboolean *more) {
    GPtrArray *taken = g_ptr_array_new_with_free_func(taken_line_free);
    GPtrArray *paths = list_logs(conv);
    set_place(next, from->path, from->line);
    *more = FALSE;
    guint file = 0;
    gint start = 0;
    while (file < paths->len) {
        gint order = compare_paths(g_ptr_array_index(paths, file), from->path);
        if (order >= 0) {
            start = order == 0 ? from->line : 0;
            break;
        }
        file++;
    }
    for (; file < paths->len; file++, start = 0) {
        const char *path = g_ptr_array_index(paths, file);
        GPtrArray *logged = read_log(path);
        if (logged == NULL && file + 1 < paths->len) {
            // passed over: what comes is not shown until the newest is reached
            purple_debug_warning(GOWHATSAPP_NAME, "Cannot read the log %s: its lines are not shown.\n", path);
            continue;
        }
        if (logged == NULL) {
            set_place(next, path, start);
            *more = TRUE;
            break;
        }
        gint line = start;
        while (line < (gint)logged->len && taken->len < count) {
            take(taken, logged, path, line);
            line++;
        }
        // the log may grow: past its end is where its next line will be
        set_place(next, path, line);
        gboolean full = taken->len >= count;
        *more = line < (gint)logged->len || (full && file + 1 < paths->len);
        g_ptr_array_free(logged, TRUE);
        if (full) {
            break;
        }
    }
    g_ptr_array_free(paths, TRUE);
    return taken;
}

// The text of an edit's HTML, to tell edits apart by: a line break kept as one, other tags spaces
static char *edit_text(const char *html) {
    GString *text = g_string_sized_new(strlen(html));
    for (const char *p = html; *p;) {
        if (*p == '<') {
            gboolean line_break = g_ascii_strncasecmp(p + 1, "br", 2) == 0 && !g_ascii_isalnum(p[3]);
            const char *end = strchr(p, '>');
            p = end != NULL ? end + 1 : p + strlen(p);
            g_string_append_c(text, line_break ? '\n' : ' ');
        } else {
            g_string_append_c(text, *p++);
        }
    }
    char *plain = purple_unescape_html(text->str);
    g_string_free(text, TRUE);
    return plain;
}

/*
 * An edit's text by its shape: each run of white space as the line breaks in it, as many, or, with
 * none, as one space between words (none at either end)
 */
static char *text_shape(const char *text) {
    GString *shape = g_string_sized_new(strlen(text));
    while (*text != '\0') {
        if (!g_ascii_isspace(*text)) {
            g_string_append_c(shape, *text++);
            continue;
        }
        guint breaks = 0;
        while (g_ascii_isspace(*text)) {
            breaks += *text++ == '\n';
        }
        if (breaks > 0) {
            for (guint i = 0; i < breaks; i++) {
                g_string_append_c(shape, '\n');
            }
        } else if (shape->len > 0 && *text != '\0') {
            g_string_append_c(shape, ' ');
        }
    }
    return g_string_free(shape, FALSE);
}

// Whether two texts of edits are the same, words and line breaks (where and how many), however spaced
static gboolean same_text(const char *a, const char *b) {
    char *a_shape = text_shape(a);
    char *b_shape = text_shape(b);
    gboolean same = strcmp(a_shape, b_shape) == 0;
    g_free(a_shape);
    g_free(b_shape);
    return same;
}

/*
 * A line of the log written at the mark (of right gravity, so after what goes in), with a line
 * break before it or after it, its marks set where the log says which message it is, and its
 * place in the logs marked where it starts
 */
// Each part of a message written here (its "Forwarded" line, its body), in this batch of lines or
// another, is marked as a part of it; the latest part takes its marks, as when shown live
// Returns the ID of the message written, if it got its marks here, for its reactions; the caller frees it
static char *write_logged_line(PurpleConversation *conv, GtkIMHtml *imhtml, history_state *state, const taken_line *line, GtkTextMark *at, const char *before, const char *after, GArray *image_ids, GHashTable *edited, GHashTable *written) {
    GtkTextBuffer *buffer = imhtml->text_buffer;
    char *html = load_logged_images(line->html, line->directory, image_ids);
    char *id = NULL;
    char *marker = strstr(html, GOWHATSAPP_LOG_MARKER_START);
    char *marker_end = marker != NULL ? strstr(marker, GOWHATSAPP_LOG_MARKER_END) : NULL;
    if (marker_end != NULL) {
        id = g_strndup(marker + strlen(GOWHATSAPP_LOG_MARKER_START), marker_end - marker - strlen(GOWHATSAPP_LOG_MARKER_START));
        memmove(marker, marker_end + strlen(GOWHATSAPP_LOG_MARKER_END), strlen(marker_end + strlen(GOWHATSAPP_LOG_MARKER_END)) + 1);
    }
    /*
     * An edit's notice, with the new text (see edit.c): the edit made again where the message is,
     * if shown, the notice then saying only that it was edited, as it did when the edit came;
     * else the notice has the new text. Its marks are for the log only.
     */
    char *text = strstr(html, GOWHATSAPP_TEXT_MARKER);
    char *edit = text != NULL ? strstr(text, GOWHATSAPP_EDIT_MARKER_START) : NULL;
    char *edit_end = edit != NULL ? strstr(edit, GOWHATSAPP_LOG_MARKER_END) : NULL;
    if (edit_end != NULL) {
        char *edited_id = g_strndup(edit + strlen(GOWHATSAPP_EDIT_MARKER_START), edit_end - edit - strlen(GOWHATSAPP_EDIT_MARKER_START));
        char *new_text = g_strndup(text + strlen(GOWHATSAPP_TEXT_MARKER), edit - text - strlen(GOWHATSAPP_TEXT_MARKER));
        char *rest = edit_end + strlen(GOWHATSAPP_LOG_MARKER_END);
        // a message deleted since keeps no text in its edit's notice either
        gboolean deleted = gowhatsapp_go_message_deleted(purple_conversation_get_account(conv), edited_id) != 0;
        if (deleted || gowhatsapp_pidgin_write_edit(conv, edited_id, new_text)) {
            // a deleted one too (with no text), so that its edit is not made from the store below
            // either; else the text made, for a later edit to be made from there (see write_lines)
            g_hash_table_insert(edited, g_strdup(edited_id), deleted ? NULL : edit_text(new_text));
            // from the ": " before the new text
            char *from = text - html >= 2 && g_str_has_prefix(text - 2, ": ") ? text - 2 : text;
            memmove(from, rest, strlen(rest) + 1);
        } else {
            memmove(edit, rest, strlen(rest) + 1);
            memmove(text, text + strlen(GOWHATSAPP_TEXT_MARKER), strlen(text + strlen(GOWHATSAPP_TEXT_MARKER)) + 1);
        }
        g_free(new_text);
        g_free(edited_id);
    }
    strip_edit_markers(html);
    if (before != NULL) {
        insert_at(imhtml, at, before);
    }
    GtkTextIter where;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &where, at);
    line_mark *placed = g_new0(line_mark, 1);
    // left gravity: the line goes after it
    placed->mark = p_gtk_text_buffer_create_mark(buffer, NULL, &where, TRUE);
    set_place(&placed->place, line->place.path, line->place.line);
    g_object_set_data(G_OBJECT(placed->mark), HISTORY_KEY, placed);
    g_ptr_array_add(state->lines, placed);
    char *header_end = strstr(html, LOG_HEADER_END);
    gboolean marked = FALSE;
    GtkTextMark *start_mark = id != NULL ? get_mark(buffer, MARK_START, id) : NULL;
    gboolean later_part = start_mark != NULL && g_hash_table_lookup_extended(written, id, NULL, NULL);
    // a message shown already, as one come since, keeps its marks there
    if (id != NULL && header_end != NULL && (start_mark == NULL || later_part)) {
        GtkTextIter start;
        if (start_mark != NULL) {
            p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
        }
        // an earlier part, from an older batch of lines, stands before the part with the marks
        // (written at its start, as the older lines go before the newer)
        gboolean earlier_part = later_part && p_gtk_text_iter_compare(&where, &start) <= 0;
        marked = !later_part;
        // a later part takes the marks: the line of reactions under the part before goes, to be
        // written again under this one
        GtkTextMark *reactions_mark = later_part && !earlier_part ? get_mark(buffer, MARK_REACTIONS, id) : NULL;
        if (reactions_mark != NULL) {
            GtkTextIter old_end, line_end;
            p_gtk_text_buffer_get_iter_at_mark(buffer, &old_end, get_mark(buffer, MARK_END, id));
            p_gtk_text_buffer_get_iter_at_mark(buffer, &line_end, reactions_mark);
            if (p_gtk_text_iter_compare(&old_end, &line_end) < 0) {
                p_gtk_imhtml_delete(imhtml, &old_end, &line_end);
            }
            p_gtk_text_buffer_delete_mark(buffer, reactions_mark);
            p_gtk_text_buffer_get_iter_at_mark(buffer, &where, at);
            marked = TRUE;
        }
        if (earlier_part || (later_part && get_mark(buffer, MARK_FIRST, id) == NULL)) {
            if (later_part) {
                // found again, as the line of reactions taken out leaves no place in the text valid
                p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
            }
            set_mark(buffer, MARK_FIRST, id, earlier_part ? &where : &start);
        }
        g_hash_table_insert(written, g_strdup(id), NULL);
        GtkTextMark *part_start = p_gtk_text_buffer_create_mark(buffer, NULL, &where, TRUE);
        if (!earlier_part) {
            set_mark(buffer, MARK_START, id, &where);
        }
        // the body after the sender's name, or after a header of the message's own (a reply's quote),
        // which ends with the marker for it, as displaying_message takes it
        char *body = header_end + strlen(LOG_HEADER_END);
        char *marker = strstr(body, BODY_MARKER);
        char *header = g_strndup(html, (marker != NULL ? marker : body) - html);
        insert_at(imhtml, at, header);
        g_free(header);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &where, at);
        if (!earlier_part) {
            set_mark(buffer, MARK_BODY, id, &where);
        }
        GtkTextMark *part_body = p_gtk_text_buffer_create_mark(buffer, NULL, &where, TRUE);
        const char *text = marker != NULL ? marker + strlen(BODY_MARKER) : body;
        // wiped, but for its marks: shown as it was when wiped
        insert_at(imhtml, at, is_wiped(text) ? WIPED_HTML : text);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &where, at);
        if (!earlier_part) {
            set_mark(buffer, MARK_END, id, &where);
        }
        GtkTextIter from, text_start;
        p_gtk_text_buffer_get_iter_at_mark(buffer, &from, part_start);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &text_start, part_body);
        add_part(buffer, id, &from, &text_start, &where);
        p_gtk_text_buffer_delete_mark(buffer, part_start);
        p_gtk_text_buffer_delete_mark(buffer, part_body);
    } else {
        insert_at(imhtml, at, html);
    }
    if (after != NULL) {
        insert_at(imhtml, at, after);
    }
    g_free(html);
    if (!marked) {
        g_free(id);
        return NULL;
    }
    return id;
}

// Whether the message tells of a poll, as handle_message.go writes it: only such are looked up as polls
static gboolean is_poll(GtkTextBuffer *buffer, const char *id) {
    GtkTextMark *body_mark = get_mark(buffer, MARK_BODY, id);
    GtkTextMark *end_mark = get_mark(buffer, MARK_END, id);
    if (body_mark == NULL || end_mark == NULL) {
        return FALSE;
    }
    GtkTextIter body, end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &body, body_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    char *text = p_gtk_text_buffer_get_text(buffer, &body, &end, FALSE);
    gboolean found = strstr(text, "[POLL] ") != NULL;
    g_free(text);
    return found;
}

// The lines, newest first, written at the mark, oldest first, line breaks between
static void write_lines(PurpleConversation *conv, GtkIMHtml *imhtml, history_state *state, GPtrArray *lines, gboolean newest_first_order, GtkTextMark *at, gboolean break_before_first, gboolean break_after_last) {
    if (break_after_last && lines->len > 0) {
        // written first: a sender's name right before another in the same color would be one with
        // it, and the text that goes in between them would take the color too
        GtkTextIter where;
        insert_at(imhtml, at, "<br>");
        p_gtk_text_buffer_get_iter_at_mark(imhtml->text_buffer, &where, at);
        p_gtk_text_iter_backward_char(&where);
        p_gtk_text_buffer_move_mark(imhtml->text_buffer, at, &where);
        break_after_last = FALSE;
    }
    GArray *image_ids = g_array_new(FALSE, FALSE, sizeof(int));
    GPtrArray *ids = g_ptr_array_new_with_free_func(g_free);
    GPtrArray *placed = g_ptr_array_new(); // each one's line mark, the last one written
    GHashTable *edited = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    for (guint n = 0; n < lines->len; n++) {
        guint i = newest_first_order ? lines->len - 1 - n : n;
        gboolean first = n == 0;
        gboolean last = n == lines->len - 1;
        char *id = write_logged_line(conv, imhtml, state, g_ptr_array_index(lines, i), at, !first || break_before_first ? "<br>" : NULL, last && break_after_last ? "<br>" : NULL, image_ids, edited, state->written);
        if (id != NULL) {
            g_ptr_array_add(ids, id);
            g_ptr_array_add(placed, g_ptr_array_index(state->lines, state->lines->len - 1));
        }
    }
    /*
     * The messages edited since, whose latest edit's notice was not among these lines (it is newer,
     * and was written already, the message not yet; or none was logged): the edit made where the
     * message is, as the store of messages has it, unless that is the text made already
     */
    GPtrArray *reconciled = g_ptr_array_new();
    GHashTable *marked_here = g_hash_table_new(g_str_hash, g_str_equal);
    for (guint i = 0; i < ids->len; i++) {
        g_ptr_array_add(reconciled, g_ptr_array_index(ids, i));
        g_hash_table_add(marked_here, g_ptr_array_index(ids, i));
    }
    // and those shown before, which notices among them edited (to an older edit, it may be)
    GHashTableIter each;
    gpointer key, value;
    g_hash_table_iter_init(&each, edited);
    while (g_hash_table_iter_next(&each, &key, &value)) {
        if (value != NULL && !g_hash_table_contains(marked_here, key) && get_mark(imhtml->text_buffer, MARK_START, key) != NULL) {
            g_ptr_array_add(reconciled, key);
        }
    }
    for (guint i = 0; i < reconciled->len; i++) {
        const char *id = g_ptr_array_index(reconciled, i);
        gpointer made = NULL;
        gboolean found = g_hash_table_lookup_extended(edited, id, NULL, &made);
        if (found && made == NULL) {
            continue;
        }
        char *text = gowhatsapp_go_edited_text(purple_conversation_get_account(conv), (char *)id);
        if (text != NULL) {
            char *plain = edit_text(text);
            if (!found || !same_text(plain, made)) {
                gowhatsapp_pidgin_write_edit(conv, id, text);
            }
            g_free(plain);
            g_free(text);
        }
    }
    g_ptr_array_free(reconciled, TRUE);
    g_hash_table_destroy(marked_here);
    g_hash_table_destroy(edited);
    /*
     * The messages deleted since they were logged, as the store of messages has them: struck out
     * or taken out, as when the deletion came (the log has only a notice of it)
     */
    PurpleAccount *account = purple_conversation_get_account(conv);
    for (guint i = 0; i < ids->len; i++) {
        int deleted = gowhatsapp_go_message_deleted(account, g_ptr_array_index(ids, i));
        if (deleted != 0) {
            gboolean keep = deleted == 1 && gowhatsapp_keeps_deleted(account, chat_of(conv), purple_conversation_get_type(conv) == PURPLE_CONV_TYPE_CHAT);
            gowhatsapp_pidgin_delete_message(conv, g_ptr_array_index(ids, i), keep);
            if (!keep) {
                // gone, with nothing to put reactions under, nor to read the logs on from
                ((line_mark *)g_ptr_array_index(placed, i))->taken_out = TRUE;
                g_ptr_array_remove_index(placed, i);
                g_ptr_array_remove_index(ids, i--);
            }
        }
    }
    // the polls' answers, to vote by, as they stand now
    for (guint i = 0; i < ids->len; i++) {
        if (is_poll(imhtml->text_buffer, g_ptr_array_index(ids, i))) {
            char *poll = gowhatsapp_go_poll_text(purple_conversation_get_account(conv), g_ptr_array_index(ids, i));
            gowhatsapp_pidgin_show_poll(conv, g_ptr_array_index(ids, i), poll);
            g_free(poll);
        }
    }
    // the reactions the plug-in keeps, under the messages they are to: the logs have none
    for (guint i = 0; i < ids->len; i++) {
        char *reactions = gowhatsapp_go_reactions_text(account, g_ptr_array_index(ids, i));
        if (reactions != NULL) {
            place_reactions(conv, imhtml, g_ptr_array_index(ids, i), reactions);
            g_free(reactions);
        }
    }
    g_ptr_array_free(ids, TRUE);
    g_ptr_array_free(placed, TRUE);
    // GtkIMHtml holds its own references by now
    for (guint i = 0; i < image_ids->len; i++) {
        purple_imgstore_unref_by_id(g_array_index(image_ids, int, i));
    }
    g_array_free(image_ids, TRUE);
}

static line_mark *line_mark_of(GtkTextMark *mark) {
    return g_object_get_data(G_OBJECT(mark), HISTORY_KEY);
}

static gboolean is_message_start(history_state *state, const GtkTextIter *iter) {
    gboolean found = FALSE;
    GSList *marks = p_gtk_text_iter_get_marks(iter);
    for (GSList *m = marks; m != NULL && !found; m = m->next) {
        const char *name = p_gtk_text_mark_get_name(m->data);
        found = m->data == state->live_mark || line_mark_of(m->data) != NULL || (name != NULL && g_str_has_prefix(name, MARK_START));
    }
    g_slist_free(marks);
    return found;
}

// The first line from this one on that starts a message, or -1
static gint find_start_line(history_state *state, gint line) {
    gint lines = p_gtk_text_buffer_get_line_count(state->buffer);
    for (; line < lines; line++) {
        GtkTextIter iter;
        p_gtk_text_buffer_get_iter_at_line(state->buffer, &iter, line);
        if (line > 0 && is_message_start(state, &iter)) {
            return line;
        }
    }
    return -1;
}

static void delete_line_mark(history_state *state, line_mark *line) {
    p_gtk_text_buffer_delete_mark(state->buffer, line->mark);
    g_ptr_array_remove(state->lines, line);
}

// Text taken out, and the marks of ours in it with it, which would otherwise stay where it was
static void take_out(GtkIMHtml *imhtml, history_state *state, GtkTextIter *from, GtkTextIter *to) {
    GPtrArray *gone = g_ptr_array_new();
    GtkTextIter iter = *from, end;
    p_gtk_text_buffer_get_end_iter(state->buffer, &end);
    // those where the text kept starts are its own
    gboolean to_end = p_gtk_text_iter_compare(to, &end) >= 0;
    while (p_gtk_text_iter_compare(&iter, to) < 0 || (to_end && p_gtk_text_iter_compare(&iter, to) == 0)) {
        GSList *marks = p_gtk_text_iter_get_marks(&iter);
        gboolean at_cut = p_gtk_text_iter_compare(&iter, from) == 0 && p_gtk_text_iter_get_offset(from) > 0;
        for (GSList *m = marks; m != NULL; m = m->next) {
            const char *name = p_gtk_text_mark_get_name(m->data);
            // where the cut starts, the end of the message kept before it, and its reactions', are its own
            if (at_cut && name != NULL && (g_str_has_prefix(name, MARK_END) || g_str_has_prefix(name, MARK_PART_END) || g_str_has_prefix(name, MARK_REACTIONS))) {
                continue;
            }
            // so is its widgets' end
            if (at_cut && name != NULL && g_str_has_prefix(name, MARK_WIDGETS)) {
                continue;
            }
            if (line_mark_of(m->data) != NULL || m->data == state->live_mark || (name != NULL && g_str_has_prefix(name, "gowhatsapp-") && !g_str_has_prefix(name, EDIT_NOTICE))) {
                g_ptr_array_add(gone, m->data);
            }
        }
        g_slist_free(marks);
        if (p_gtk_text_iter_compare(&iter, &end) >= 0) {
            break;
        }
        p_gtk_text_iter_forward_char(&iter);
    }
    p_gtk_imhtml_delete(imhtml, from, to);
    for (guint i = 0; i < gone->len; i++) {
        GtkTextMark *mark = g_ptr_array_index(gone, i);
        line_mark *line = line_mark_of(mark);
        if (mark == state->live_mark) {
            state->live_mark = NULL;
            p_gtk_text_buffer_delete_mark(state->buffer, mark);
        } else if (line != NULL) {
            delete_line_mark(state, line);
        } else {
            const char *name = p_gtk_text_mark_get_name(mark);
            if (g_str_has_prefix(name, MARK_START)) {
                // read back, it is as logged first: the next edit is compared with that
                char *key = g_strconcat(EDITED_KEY, name + strlen(MARK_START), NULL);
                g_object_set_data(G_OBJECT(state->buffer), key, NULL);
                g_free(key);
            }
            p_gtk_text_buffer_delete_mark(state->buffer, mark);
        }
    }
    g_ptr_array_free(gone, TRUE);
}

// The lines a conversation is kept to; none if Pidgin keeps all
static gint window_lines(void) {
    gint lines = purple_prefs_exists(SCROLLBACK_PREF) ? purple_prefs_get_int(SCROLLBACK_PREF) : 0;
    return lines > 0 ? MAX(lines / 2, 2 * HISTORY_LINES) : 0;
}

// the window kept to, where what is taken out can be read back from the logs: none if not
static gboolean is_replayable(PurpleConversation *conv) {
    return purple_conversation_is_logging(conv) && purple_strequal(purple_prefs_get_string("/purple/logging/format"), "html");
}

static gint trim_window(history_state *state, PurpleConversation *conv) {
    return is_replayable(conv) && !state->unlogged ? window_lines() : 0;
}

// Of the marks at the offset, the latest before the place (of all, with none)
static line_mark *latest_at(history_state *state, gint offset, const log_place *before) {
    line_mark *latest = NULL;
    for (guint i = 0; i < state->lines->len; i++) {
        line_mark *line = g_ptr_array_index(state->lines, i);
        GtkTextIter iter;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &iter, line->mark);
        if (p_gtk_text_iter_get_offset(&iter) == offset && (before == NULL || compare_places(&line->place, before) < 0) &&
            (latest == NULL || compare_places(&line->place, &latest->place) > 0)) {
            latest = line;
        }
    }
    return latest;
}

// Where the first of the lines read back starts, by their marks: FALSE if none is marked
static gboolean top_offset(history_state *state, gint *top) {
    gboolean any = FALSE;
    for (guint i = 0; i < state->lines->len; i++) {
        line_mark *line = g_ptr_array_index(state->lines, i);
        GtkTextIter iter;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &iter, line->mark);
        gint offset = p_gtk_text_iter_get_offset(&iter);
        if (!any || offset < *top) {
            *top = offset;
            any = TRUE;
        }
    }
    return any;
}

/*
 * Pidgin trims its scrollback by lines of the buffer, which may cut into a message of several: once
 * it has (the marks of lines read back it took out left at the top), the line shown at the top,
 * read back, is taken out, to be read back whole with those before it; one it did not cut into
 * shows the same again. Up to where the next line starts, with the line break before that.
 */
static gboolean take_out_cut(PurpleConversation *conv, GtkIMHtml *imhtml, history_state *state) {
    // known cut so as Pidgin trimmed (see trimming), as when the line at the top was the only one it cut
    gboolean trimmed = state->cut;
    // known now, unless it cannot be read back yet
    state->cut = FALSE;
    gint top;
    if (!top_offset(state, &top)) {
        return TRUE;
    }
    gint live = G_MAXINT;
    if (state->live_mark != NULL) {
        GtkTextIter iter;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &iter, state->live_mark);
        live = p_gtk_text_iter_get_offset(&iter);
    }
    // what came as it did shown at the top: nothing of it to read back
    if (live <= top) {
        return TRUE;
    }
    line_mark *shown = latest_at(state, top, NULL);
    gint next = G_MAXINT;
    for (guint i = 0; i < state->lines->len; i++) {
        line_mark *line = g_ptr_array_index(state->lines, i);
        GtkTextIter iter;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &iter, line->mark);
        gint offset = p_gtk_text_iter_get_offset(&iter);
        if (offset == top && line != shown && !line->taken_out) {
            trimmed = TRUE;
        } else if (offset > top && offset < next) {
            next = offset;
        }
    }
    if (shown == NULL || shown->taken_out || !trimmed) {
        return TRUE;
    }
    /*
     * read back first, from the line after it in the logs: the rest of it is kept, should the log
     * fail to give it (the line after: the earliest marked after it, else what came as it did, or
     * where it stops short)
     */
    const log_place *after = NULL;
    for (guint i = 0; i < state->lines->len; i++) {
        line_mark *line = g_ptr_array_index(state->lines, i);
        if (compare_places(&line->place, &shown->place) > 0 && (after == NULL || compare_places(&line->place, after) < 0)) {
            after = &line->place;
        }
    }
    if (after == NULL) {
        after = state->live_mark != NULL ? &state->live : state->stops_short ? &state->end : NULL;
    }
    GPtrArray *again = after != NULL ? take_older(conv, after, 1) : NULL;
    gboolean readable = again != NULL && again->len == 1 && compare_places(&((const taken_line *)g_ptr_array_index(again, 0))->place, &shown->place) == 0;
    if (again != NULL) {
        g_ptr_array_free(again, TRUE);
    }
    if (!readable) {
        // tried again as it is scrolled up again, nothing read on meanwhile; given up with its log gone
        gboolean gone = shown->place.path == NULL || !g_file_test(shown->place.path, G_FILE_TEST_EXISTS);
        purple_debug_warning(GOWHATSAPP_NAME, "The line cut at the top of the conversation with %s is not read back: left as it is%s.\n", purple_conversation_get_name(conv), gone ? ", its log gone" : " for now");
        state->cut = !gone;
        return gone;
    }
    GtkTextIter from, to;
    p_gtk_text_buffer_get_iter_at_offset(state->buffer, &from, top);
    if (live <= next) {
        // what came as it did starts with a line break of its own, after the mark
        p_gtk_text_buffer_get_iter_at_offset(state->buffer, &to, live);
        if (p_gtk_text_iter_get_char(&to) == '\n') {
            p_gtk_text_iter_forward_char(&to);
        }
    } else if (next != G_MAXINT) {
        p_gtk_text_buffer_get_iter_at_offset(state->buffer, &to, next);
    } else {
        p_gtk_text_buffer_get_end_iter(state->buffer, &to);
    }
    // read on from the line after it, which reads it again: not from a line taken out above it (see first_line)
    state->reread = TRUE;
    set_place(&state->after_cut, after->path, after->line);
    delete_line_mark(state, shown);
    p_gtk_imhtml_delete(imhtml, &from, &to);
    return TRUE;
}

/*
 * The first line read back, by its mark. The marks of the lines Pidgin trims away (its own
 * scrollback) stay where the text starts now, as do those of the lines taken out (deleted for us).
 * Of the marks there, the latest is of the line shown there, unless what is shown there came as it
 * did (the mark of where that starts there too, the lines read back all trimmed away). The logs are
 * read on from before the line shown; or, those just before it having been taken out, from before
 * the earliest of them, which need no reading again (else a run of them as long as what is read at
 * once would be read again and again); a line trimmed away is never passed over so. NULL: read on
 * from before what came as it did (lines of it trimmed away have no marks to read them back by).
 */
static line_mark *first_line(history_state *state) {
    gint first_offset;
    if (!top_offset(state, &first_offset)) {
        return NULL;
    }
    line_mark *latest = latest_at(state, first_offset, NULL);
    gboolean came_there = FALSE;
    if (state->live_mark != NULL) {
        GtkTextIter live;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &live, state->live_mark);
        came_there = p_gtk_text_iter_get_offset(&live) <= first_offset;
    }
    // the line shown there keeps its mark too, as Pidgin may yet trim it away
    line_mark *shown = came_there ? NULL : latest;
    line_mark *first = shown;
    for (line_mark *next = came_there ? latest : latest_at(state, first_offset, &shown->place); next != NULL && next->taken_out;
         next = latest_at(state, first_offset, &next->place)) {
        first = next;
    }
    for (guint i = 0; i < state->lines->len;) {
        line_mark *line = g_ptr_array_index(state->lines, i);
        GtkTextIter iter;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &iter, line->mark);
        if (line != first && line != shown && p_gtk_text_iter_get_offset(&iter) == first_offset) {
            delete_line_mark(state, line);
        } else {
            i++;
        }
    }
    return first;
}

// the marks a message, with what is under it, ends at: the last of them
static const char *message_ends[] = {MARK_END, MARK_WIDGETS, MARK_REACTIONS, NULL};

static void drop_end_mark(history_state *state) {
    if (state->end_mark != NULL) {
        p_gtk_text_buffer_delete_mark(state->buffer, state->end_mark);
        state->end_mark = NULL;
    }
    g_free(state->end_id);
    state->end_id = NULL;
}

// It stops short there
static void set_end_mark(history_state *state, const GtkTextIter *where) {
    drop_end_mark(state);
    state->end_mark = p_gtk_text_buffer_create_mark(state->buffer, NULL, where, TRUE);
    GSList *marks = p_gtk_text_iter_get_marks(where);
    for (GSList *m = marks; m != NULL && state->end_id == NULL; m = m->next) {
        const char *name = p_gtk_text_mark_get_name(m->data);
        for (const char **kind = message_ends; name != NULL && state->end_id == NULL && *kind != NULL; kind++) {
            if (g_str_has_prefix(name, *kind)) {
                state->end_id = g_strdup(name + strlen(*kind));
            }
        }
    }
    g_slist_free(marks);
}

// Where it stops short now: the end of what is under the last message, too, put there since
static void get_end_mark(history_state *state, GtkTextIter *where) {
    p_gtk_text_buffer_get_iter_at_mark(state->buffer, where, state->end_mark);
    for (const char **kind = message_ends; state->end_id != NULL && *kind != NULL; kind++) {
        GtkTextMark *mark = get_mark(state->buffer, *kind, state->end_id);
        GtkTextIter at;
        if (mark != NULL) {
            p_gtk_text_buffer_get_iter_at_mark(state->buffer, &at, mark);
            if (p_gtk_text_iter_compare(where, &at) < 0) {
                *where = at;
            }
        }
    }
}

// The newest lines taken off, down to the window's size, by whole messages: what came since the logs were read all of it
static void trim_end(GtkIMHtml *imhtml, history_state *state, gint window) {
    if (window <= 0 || p_gtk_text_buffer_get_line_count(state->buffer) <= window) {
        return;
    }
    gint line = find_start_line(state, window);
    if (line < 0) {
        return;
    }
    GtkTextIter cut;
    p_gtk_text_buffer_get_iter_at_line(state->buffer, &cut, line);
    log_place end = {NULL, 0};
    if (state->live_mark != NULL) {
        GtkTextIter live;
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &live, state->live_mark);
        if (p_gtk_text_iter_compare(&cut, &live) >= 0) {
            cut = live;
            set_place(&end, state->live.path, state->live.line);
        }
    }
    if (end.path == NULL && !(state->live_mark != NULL && state->live.path == NULL)) {
        // the first line read back from the cut on
        line_mark *next = NULL;
        gint next_offset = 0;
        gint cut_offset = p_gtk_text_iter_get_offset(&cut);
        for (guint i = 0; i < state->lines->len; i++) {
            line_mark *one = g_ptr_array_index(state->lines, i);
            GtkTextIter iter;
            p_gtk_text_buffer_get_iter_at_mark(state->buffer, &iter, one->mark);
            gint offset = p_gtk_text_iter_get_offset(&iter);
            if (offset >= cut_offset && (next == NULL || offset < next_offset)) {
                next = one;
                next_offset = offset;
            }
        }
        if (next == NULL) {
            return;
        }
        set_place(&end, next->place.path, next->place.line);
    }
    GtkTextIter from = cut, to;
    // with the line break before it, not the last character of what stays
    if (p_gtk_text_iter_backward_char(&from) && p_gtk_text_iter_get_char(&from) != '\n') {
        p_gtk_text_iter_forward_char(&from);
    }
    p_gtk_text_buffer_get_end_iter(state->buffer, &to);
    purple_debug_info(GOWHATSAPP_NAME, "Taking the lines from %d of %d off the conversation's end.\n", line, p_gtk_text_buffer_get_line_count(state->buffer));
    take_out(imhtml, state, &from, &to);
    state->stops_short = TRUE;
    p_gtk_text_buffer_get_end_iter(state->buffer, &to);
    set_end_mark(state, &to);
    set_place(&state->end, end.path, end.line);
    g_free(end.path);
}

// The earliest lines taken off, down to the window's size, by whole messages; with only_read, of those read back only
static void trim_start(GtkIMHtml *imhtml, history_state *state, gint window, gboolean only_read) {
    gint lines = p_gtk_text_buffer_get_line_count(state->buffer);
    if (window <= 0 || lines <= window) {
        return;
    }
    gint line = find_start_line(state, lines - window);
    if (line < 0) {
        return;
    }
    GtkTextIter from, to;
    p_gtk_text_buffer_get_iter_at_offset(state->buffer, &from, 0);
    p_gtk_text_buffer_get_iter_at_line(state->buffer, &to, line);
    if (only_read) {
        // what came since, without places in the logs, is Pidgin's to trim: up to the line it starts on
        GtkTextIter live;
        if (state->live_mark == NULL) {
            return;
        }
        p_gtk_text_buffer_get_iter_at_mark(state->buffer, &live, state->live_mark);
        if (p_gtk_text_iter_compare(&live, &to) < 0) {
            if (p_gtk_text_iter_get_offset(&live) == 0 || p_gtk_text_iter_get_char(&live) != '\n') {
                return;
            }
            p_gtk_text_iter_forward_char(&live);
            to = live;
        }
    }
    purple_debug_info(GOWHATSAPP_NAME, "Taking the lines up to %d of %d off the conversation's start.\n", line, lines);
    take_out(imhtml, state, &from, &to);
}

static history_state *history_of(PurpleConversation *conv, GtkIMHtml **imhtml) {
    *imhtml = g_list_find(purple_get_conversations(), conv) != NULL ? get_imhtml(conv) : NULL;
    return *imhtml != NULL ? g_object_get_data(G_OBJECT(*imhtml), HISTORY_KEY) : NULL;
}

/*
 * Scrolled to the top, the conversation gets the next older lines of its logs above, the view
 * kept where it was; the newest go, beyond its window
 */
static gboolean load_later(gpointer data);
static gboolean load_earlier(gpointer data);

/*
 * Past the oldest of the logs, the phone is asked for what came before (when the account says how
 * much: fetch-history-on-open), the oldest message of the logs the anchor. Its answer is written to
 * a log of its own, dated by its first message, so that it takes its place among the logs, and the
 * scrolling back goes on into it, as into any other (gowhatsapp_pidgin_history_logged).
 */
#define LOG_OURS_COLOR "#16569E" // as libpurple's HTML logger writes what was sent

/*
 * The oldest message of the logs with an ID: the ID, whether ours, when; FALSE if there is none.
 * And when the logs start, with their oldest line, an ID or not (lines logged before IDs were):
 * what the phone tells from then on, the logs have already; of that very second, only the
 * messages with the IDs given, spaces between them (NULL if a line there has none).
 */
static gboolean oldest_logged(PurpleConversation *conv, char **id, gboolean *ours, time_t *when, time_t *start, char **start_ids) {
    GPtrArray *paths = list_logs(conv);
    GString *ids = g_string_new(NULL);
    gboolean found = FALSE, all_known = TRUE;
    // the second of the start, as a line of that time has it: the minute depends on the log's time zone
    char *second = NULL;
    *start = 0;
    // to the end: a file accepted later is logged late, with the time it was sent
    for (guint p = 0; p < paths->len; p++) {
        const char *path = g_ptr_array_index(paths, p);
        GPtrArray *lines = read_log(path);
        if (lines == NULL) {
            // of that second too, for all that is known
            all_known = FALSE;
        }
        for (guint i = 0; lines != NULL && i < lines->len; i++) {
            const char *line = g_ptr_array_index(lines, i);
            const char *marker = strstr(line, GOWHATSAPP_LOG_MARKER_START);
            const char *end = marker != NULL ? strstr(marker, GOWHATSAPP_LOG_MARKER_END) : NULL;
            // a message's line, its time in its header: not a notice's, which starts with its time
            const char *line_time = strstr(line, LOG_TIME_START);
            if (line_time != NULL && line_time != line) {
                if (*start == 0) {
                    *start = gowhatsapp_logged_time(path, line);
                    second = g_strdup(purple_utf8_strftime("%S", localtime(start)));
                }
                // the time read only where it can be that one, there being many lines
                const char *time_end = strstr(line_time, LOG_TIME_END);
                gssize length = time_end != NULL ? time_end - line_time : -1;
                if (g_strstr_len(line_time, length, second) == NULL || gowhatsapp_logged_time(path, line) != *start) {
                    // of another time
                } else if (end == NULL) {
                    all_known = FALSE;
                } else {
                    const char *logged = marker + strlen(GOWHATSAPP_LOG_MARKER_START);
                    g_string_append_len(ids, logged, end - logged);
                    g_string_append_c(ids, ' ');
                }
            }
            if (end == NULL || found) {
                continue;
            }
            *id = g_strndup(marker + strlen(GOWHATSAPP_LOG_MARKER_START), end - marker - strlen(GOWHATSAPP_LOG_MARKER_START));
            // ours as the logger colors the header, before the time; not the text's own colors
            const char *color = strstr(line, LOG_OURS_COLOR);
            const char *time_start = strstr(line, LOG_TIME_START);
            *ours = color != NULL && time_start != NULL && color < time_start;
            *when = gowhatsapp_logged_time(path, line);
            found = TRUE;
        }
        if (lines != NULL) {
            g_ptr_array_free(lines, TRUE);
        }
    }
    g_ptr_array_free(paths, TRUE);
    g_free(second);
    *start_ids = g_string_free(ids, !all_known);
    return found;
}

// whether the chat was cleared or deleted on another device, as its logs note: 1 if so, 0 if not, -1 if a log could not be read
static int logs_cleared(PurpleConversation *conv) {
    GPtrArray *paths = list_logs(conv);
    int cleared = 0;
    for (guint p = 0; p < paths->len && cleared == 0; p++) {
        gchar *content = NULL;
        if (g_file_get_contents(g_ptr_array_index(paths, p), &content, NULL, NULL)) {
            cleared = strstr(content, GOWHATSAPP_CLEARED_MARKER) != NULL ? 1 : 0;
        } else {
            cleared = -1;
        }
        g_free(content);
    }
    g_ptr_array_free(paths, TRUE);
    return cleared;
}

#define PHONE_ANSWER_WAIT 120 // seconds

// whether logs are written as HTML, the only ones read back (see list_logs)
static gboolean phone_log_readable(void) {
    return purple_strequal(purple_prefs_get_string("/purple/logging/format"), "html");
}

static void ask_phone(PurpleConversation *conv, history_state *state) {
    PurpleAccount *account = purple_conversation_get_account(conv);
    int count = purple_account_get_int(account, GOWHATSAPP_FETCH_HISTORY_OPTION, 0);
    // unanswered so long, the phone is asked again (it answers asynchronously or not at all)
    gboolean unanswered = state->awaiting_phone != 0 && time(NULL) - state->awaiting_phone >= PHONE_ANSWER_WAIT;
    if (count <= 0 || (state->asked_phone && !unanswered) || !purple_account_is_connected(account)) {
        return;
    }
    if (!purple_conversation_is_logging(conv) || !phone_log_readable()) {
        // the answer goes into the logs, which this conversation is not to have, or not as read back
        return;
    }
    int cleared = logs_cleared(conv);
    if (cleared < 0) {
        // where the logs start is not known: asked when they can be read
        return;
    }
    if (cleared > 0) {
        // what the phone was told to forget is not asked of it
        state->asked_phone = TRUE;
        return;
    }
    state->asked_phone = TRUE;
    state->awaiting_phone = time(NULL);
    char *id = NULL, *start_ids = NULL;
    gboolean ours = FALSE;
    time_t when = 0, start = 0;
    oldest_logged(conv, &id, &ours, &when, &start, &start_ids);
    purple_debug_info(GOWHATSAPP_NAME, "Asking the phone for %d messages of %s before %s.\n", count, purple_conversation_get_name(conv), id != NULL ? id : "the newest it knows");
    state->phone_token = gowhatsapp_go_request_history_before(account, (char *)purple_conversation_get_name(conv), id != NULL ? id : "", ours, (long)when, (long)start, start_ids, count);
    if (state->phone_token == 0) {
        // not asked at all: nothing will come, asked again as scrolled to the top again
        state->awaiting_phone = 0;
        state->asked_phone = FALSE;
    }
    g_free(start_ids);
    g_free(id);
}

/*
 * An answer of the phone being written to a log of its own, and where in it each message's line
 * ends: told to the store of messages, which may keep that instead of the message's text, only once
 * the answer is whole, as one cut off is taken back (see gowhatsapp_pidgin_history_forget)
 */
typedef struct {
    PurpleLog *log;
    GPtrArray *ids;
    GArray *ends; // of longs
} phone_answer;

static void phone_answer_free(phone_answer *answer) {
    purple_log_free(answer->log);
    g_ptr_array_free(answer->ids, TRUE);
    g_array_free(answer->ends, TRUE);
    g_free(answer);
}

static GHashTable *phone_logs = NULL; // the phone_answer being written, by account and chat
static GHashTable *phone_skipped = NULL; // the answers, by account and chat, of which messages were not written

// whether the chat is logged: as its conversation has it, else as libpurple logs those of its kind
static gboolean phone_log_wanted(gowhatsapp_message_t *gwamsg) {
    PurpleConversation *conv = purple_find_conversation_with_account(gwamsg->isGroup ? PURPLE_CONV_TYPE_CHAT : PURPLE_CONV_TYPE_IM, gwamsg->remoteJid, gwamsg->account);
    if (conv != NULL) {
        return purple_conversation_is_logging(conv);
    }
    return purple_prefs_get_bool(gwamsg->isGroup ? "/purple/logging/log_chats" : "/purple/logging/log_ims");
}

/*
 * When the log of an answer starting then is to say it began: before all the logs there are, as
 * the answer is, or it could be written into one of the same second, or read after it
 */
static time_t phone_log_time(PurpleLogType type, const char *name, PurpleAccount *account, time_t starts) {
    GList *logs = purple_log_get_logs(type, name, account);
    for (GList *l = logs; l != NULL; l = l->next) {
        starts = MIN(starts, ((PurpleLog *)l->data)->time - 1);
    }
    g_list_foreach(logs, (GFunc)purple_log_free, NULL);
    g_list_free(logs);
    return starts;
}

/*
 * The time of an answer's line, always with its date: libpurple leaves that out of a message of the
 * last minutes, and the log may be said to begin on an earlier day (see phone_log_time)
 */
static char *phone_line_time(PurpleLog *log, time_t when, gboolean show_date, gpointer data) {
    return log == data ? g_strdup(purple_date_format_long(localtime(&when))) : NULL;
}

// the file a log is written to, NULL if none could be opened
static const char *phone_log_path(PurpleLog *log) {
    PurpleLogCommonLoggerData *data = log != NULL ? log->logger_data : NULL;
    return data != NULL && data->file != NULL ? data->path : NULL;
}

/*
 * A message of the phone's answer, written to a log of its own; with no ID, the answer's end:
 * the log is closed, and the conversation, scrolled back to its top, goes on into it.
 */
void gowhatsapp_pidgin_history_logged(gowhatsapp_message_t *gwamsg) {
    if (phone_logs == NULL) {
        phone_logs = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, (GDestroyNotify)phone_answer_free);
        phone_skipped = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    }
    PurpleLogType type = gwamsg->isGroup ? PURPLE_LOG_CHAT : PURPLE_LOG_IM;
    char *key = g_strdup_printf("%s\t%s", purple_account_get_username(gwamsg->account), gwamsg->remoteJid);
    if (gwamsg->messageId != NULL && gwamsg->messageId[0] != '\0') {
        /*
         * Kept or not as a whole, as decided at its first message: logging turned off, or to other
         * than HTML, since the phone was asked, the answer is not kept, and may be asked for again,
         * with no gap left in what is kept
         */
        phone_answer *answer = g_hash_table_lookup(phone_logs, key);
        if (answer == NULL && g_hash_table_contains(phone_skipped, key)) {
            g_free(key);
            return;
        }
        if (answer == NULL && (!phone_log_wanted(gwamsg) || !phone_log_readable())) {
            g_hash_table_add(phone_skipped, key);
            return;
        }
        if (answer == NULL) {
            answer = g_new0(phone_answer, 1);
            answer->log = purple_log_new(type, gwamsg->remoteJid, gwamsg->account, NULL, phone_log_time(type, gwamsg->remoteJid, gwamsg->account, gwamsg->timestamp), NULL);
            answer->ids = g_ptr_array_new_with_free_func(g_free);
            answer->ends = g_array_new(FALSE, FALSE, sizeof(long));
            g_hash_table_insert(phone_logs, g_strdup(key), answer);
        }
        char *html = g_strdup_printf("%s" GOWHATSAPP_LOG_MARKER_START "%s" GOWHATSAPP_LOG_MARKER_END, gwamsg->text != NULL ? gwamsg->text : "", gwamsg->messageId);
        const char *from = gwamsg->name != NULL && gwamsg->name[0] != '\0' ? gwamsg->name : gwamsg->senderJid;
        if (gwamsg->isOutgoing) {
            // ours named as libpurple names them (purple_conversation_write): the account's alias, our buddy's, the connection's name
            const char *username = purple_account_get_username(gwamsg->account);
            PurpleBuddy *own_buddy = purple_find_buddy(gwamsg->account, username);
            PurpleConnection *pc = purple_account_get_connection(gwamsg->account);
            if (purple_account_get_alias(gwamsg->account) != NULL && purple_account_get_alias(gwamsg->account)[0] != '\0') {
                from = purple_account_get_alias(gwamsg->account);
            } else if (own_buddy != NULL && !purple_strequal(purple_buddy_get_name(own_buddy), purple_buddy_get_contact_alias(own_buddy))) {
                from = purple_buddy_get_contact_alias(own_buddy);
            } else if (pc != NULL && purple_connection_get_display_name(pc) != NULL) {
                from = purple_connection_get_display_name(pc);
            } else {
                from = username;
            }
        }
        static int handle; // for the signal, connected for this line only
        purple_signal_connect(purple_log_get_handle(), "log-timestamp", &handle, PURPLE_CALLBACK(phone_line_time), answer->log);
        purple_log_write(answer->log, gwamsg->isOutgoing ? PURPLE_MESSAGE_SEND : PURPLE_MESSAGE_RECV, from, gwamsg->timestamp, html);
        purple_signals_disconnect_by_handle(&handle);
        const char *path = NULL;
        long end = gowhatsapp_log_place(answer->log, &path);
        if (end > 0) {
            g_ptr_array_add(answer->ids, g_strdup(gwamsg->messageId));
            g_array_append_val(answer->ends, end);
        }
        g_free(html);
        g_free(key);
        return;
    }
    /*
     * The end of an answer not had (the phone could not be asked), or not kept (its log not
     * opened, or not to be written): asked for again when scrolled to the top again; an answer
     * with no messages is the end of what the phone has
     */
    gboolean send_failed = gwamsg->text != NULL && gwamsg->text[0] != '\0';
    char *path = NULL;
    gboolean opened = FALSE, skipped = FALSE;
    if (!send_failed) {
        // written to a file, or not (it could not be opened): its path, as the log closes; a
        // request not sent has no answer, and leaves that of one made since as it is
        phone_answer *answer = g_hash_table_lookup(phone_logs, key);
        path = answer != NULL ? g_strdup(phone_log_path(answer->log)) : NULL;
        for (guint i = 0; path != NULL && i < answer->ids->len; i++) {
            // whole, as each line is flushed: cgo does not support const
            gowhatsapp_go_message_logged(gwamsg->account, g_ptr_array_index(answer->ids, i), path, g_array_index(answer->ends, long, i), FALSE);
        }
        opened = g_hash_table_remove(phone_logs, key); // closes the log
        skipped = g_hash_table_remove(phone_skipped, key);
    }
    g_free(key);
    gboolean failed = send_failed || (opened && path == NULL) || skipped;
    PurpleConversation *conv = purple_find_conversation_with_account(gwamsg->isGroup ? PURPLE_CONV_TYPE_CHAT : PURPLE_CONV_TYPE_IM, gwamsg->remoteJid, gwamsg->account);
    GtkIMHtml *imhtml = NULL;
    history_state *state = conv != NULL ? history_of(conv, &imhtml) : NULL;
    purple_debug_info(GOWHATSAPP_NAME, "The phone's answer for %s %s.\n", gwamsg->remoteJid, failed ? "was not had" : path != NULL ? "is logged" : "has nothing more");
    if (state != NULL && send_failed && g_ascii_strtoull(gwamsg->senderJid != NULL ? gwamsg->senderJid : "", NULL, 10) != state->phone_token) {
        // a request given up on, failing after the conversation asked anew: that one is still awaited
        purple_debug_info(GOWHATSAPP_NAME, "An earlier request for %s failed; a later one is awaited.\n", gwamsg->remoteJid);
        g_free(path);
        return;
    }
    if (state != NULL) {
        state->awaiting_phone = 0;
    }
    if (state != NULL && failed) {
        // asked again when scrolled to the top again
        state->asked_phone = FALSE;
    }
    if (state != NULL && path != NULL) {
        // asked again when scrolled past this answer too
        state->asked_phone = FALSE;
        if (first_line(state) == NULL && (state->live_mark != NULL ? state->live.path : state->end.path) == NULL) {
            // a conversation with no logs read back starts before all logs: now after this one, older than what it shows
            set_place(state->live_mark != NULL ? &state->live : &state->end, path, G_MAXINT);
        }
        // at once, in place of a scroll's call queued, if any, which this does
        if (state->idle) {
            g_source_remove(state->idle);
            state->idle = 0;
        }
        load_earlier(conv);
    }
    g_free(path);
}

gboolean gowhatsapp_pidgin_history_available(void) {
    return ui_available;
}

/*
 * An answer's log taken back: deleted, or, where libpurple appended it to a log of the same name
 * (begun the same second), cut back to the documents before it, each begun with its own header.
 * Cut in place, which needs no room on the disk, nor the folder to be writable.
 */
static void take_back_log(const char *path) {
    char *content = NULL;
    gsize length = 0;
    if (!g_file_get_contents(path, &content, &length, NULL)) {
        purple_debug_warning(GOWHATSAPP_NAME, "Could not read %s to take a cut-off answer of the phone out of it.\n", path);
        return;
    }
    const char *first = strstr(content, "<html>");
    const char *last = first;
    for (const char *at = first; at != NULL; at = strstr(at + 1, "<html>")) {
        last = at;
    }
    if (first == NULL) {
        // not a log as libpurple writes one: left be
    } else if (last == first && g_unlink(path) == 0) {
        // nothing else in it
    } else if (truncate(path, last == first ? 0 : last - content) != 0) {
        purple_debug_warning(GOWHATSAPP_NAME, "Could not take a cut-off answer of the phone out of %s.\n", path);
    }
    g_free(content);
}

static gboolean of_account(gpointer key, gpointer value, gpointer prefix) {
    return g_str_has_prefix(key, prefix);
}

/*
 * The answers of the phone an account was getting as its connection closed: their ends will not
 * come (the bridge drops what comes for no connection), and an answer after connecting anew
 * decides for itself whether it is kept. An answer written in part is taken back from its log:
 * its oldest messages, kept, would be where the next request starts, and the rest of it, newer,
 * would never be asked for again.
 */
void gowhatsapp_pidgin_history_forget(PurpleAccount *account) {
    // its open conversations no longer wait for those answers: asked again when scrolled back
    for (GList *c = purple_get_conversations(); c != NULL; c = c->next) {
        PurpleConversation *conv = c->data;
        GtkIMHtml *imhtml = NULL;
        history_state *state = purple_conversation_get_account(conv) == account ? history_of(conv, &imhtml) : NULL;
        if (state != NULL && state->awaiting_phone != 0) {
            state->awaiting_phone = 0;
            state->asked_phone = FALSE;
        }
    }
    if (phone_logs == NULL) {
        return;
    }
    char *prefix = g_strdup_printf("%s\t", purple_account_get_username(account));
    GHashTableIter iter;
    gpointer key, answer;
    g_hash_table_iter_init(&iter, phone_logs);
    while (g_hash_table_iter_next(&iter, &key, &answer)) {
        if (g_str_has_prefix(key, prefix)) {
            char *path = g_strdup(phone_log_path(((phone_answer *)answer)->log));
            g_hash_table_iter_remove(&iter); // closes the log
            if (path != NULL) {
                purple_debug_info(GOWHATSAPP_NAME, "The phone's answer was cut off; it is taken out of %s, to be asked for again.\n", path);
                take_back_log(path);
            }
            g_free(path);
        }
    }
    g_hash_table_foreach_remove(phone_skipped, of_account, prefix);
    g_free(prefix);
}

/*
 * The marks of the messages Pidgin trimmed away (its own scrollback), left at the top with nothing
 * between the start and the end of each: taken out, with the text it was last edited to, so that
 * such a message read back is marked again, and made as the store of messages has it (see
 * write_lines), compared with the text read back
 */
static void forget_trimmed(GtkTextBuffer *buffer, const GtkTextIter *top) {
    GPtrArray *gone = g_ptr_array_new_with_free_func(g_free);
    GSList *marks = p_gtk_text_iter_get_marks(top);
    for (GSList *m = marks; m != NULL; m = m->next) {
        const char *name = p_gtk_text_mark_get_name(m->data);
        if (name != NULL && g_str_has_prefix(name, MARK_START)) {
            const char *id = name + strlen(MARK_START);
            GtkTextMark *end = get_mark(buffer, MARK_END, id);
            GtkTextIter at;
            if (end != NULL) {
                p_gtk_text_buffer_get_iter_at_mark(buffer, &at, end);
                if (p_gtk_text_iter_compare(&at, top) <= 0) {
                    g_ptr_array_add(gone, g_strdup(id));
                }
            }
        }
    }
    g_slist_free(marks);
    const char *kinds[] = {MARK_FIRST, MARK_START, MARK_BODY, MARK_END, MARK_REACTIONS, NULL};
    for (guint i = 0; i < gone->len; i++) {
        for (const char **kind = kinds; *kind != NULL; kind++) {
            GtkTextMark *mark = get_mark(buffer, *kind, g_ptr_array_index(gone, i));
            if (mark != NULL) {
                p_gtk_text_buffer_delete_mark(buffer, mark);
            }
        }
        char *key = g_strconcat(EDITED_KEY, (char *)g_ptr_array_index(gone, i), NULL);
        g_object_set_data(G_OBJECT(buffer), key, NULL);
        g_free(key);
    }
    g_ptr_array_free(gone, TRUE);
}

static gboolean load_earlier(gpointer data) {
    PurpleConversation *conv = data;
    GtkIMHtml *imhtml;
    history_state *state = history_of(conv, &imhtml);
    if (state == NULL) {
        return FALSE;
    }
    state->idle = 0;
    GtkAdjustment *adjustment = ((GtkTextView *)imhtml)->vadjustment;
    if (adjustment != NULL && adjustment->value > adjustment->lower) {
        // scrolled away from the top meanwhile: to the end, stopping short, the later lines asked for instead
        if (state->stops_short && adjustment->value + adjustment->page_size >= adjustment->upper) {
            state->idle = g_idle_add(load_later, conv);
        }
        return FALSE;
    }
    // logged out: not before it logs in again, which a scroll then asks for
    if (!gowhatsapp_go_store_ready(purple_conversation_get_account(conv))) {
        return FALSE;
    }
    if (!take_out_cut(conv, imhtml, state)) {
        return FALSE;
    }
    line_mark *first = first_line(state);
    const log_place *from = state->reread ? &state->after_cut : first != NULL ? &first->place : state->live_mark != NULL ? &state->live : &state->end;
    GPtrArray *lines = take_older(conv, from, HISTORY_LINES);
    // the line taken out read back, or read from there again as it is scrolled up again
    if (lines->len > 0) {
        state->reread = FALSE;
    }
    GtkTextIter had;
    p_gtk_text_buffer_get_end_iter(imhtml->text_buffer, &had);
    gint length = p_gtk_text_iter_get_offset(&had);
    gboolean none_shown = FALSE;
    if (lines->len > 0) {
        GtkTextBuffer *buffer = imhtml->text_buffer;
        GtkTextIter top;
        p_gtk_text_buffer_get_iter_at_offset(buffer, &top, 0);
        forget_trimmed(buffer, &top);
        // marks of left gravity at the top would stay before what goes in: moved after it
        GSList *at_top = p_gtk_text_iter_get_marks(&top);
        // where the view was: the line at the top, after what goes in above it
        GtkTextMark *kept = p_gtk_text_buffer_create_mark(buffer, NULL, &top, FALSE);
        GtkTextMark *at = p_gtk_text_buffer_create_mark(buffer, NULL, &top, FALSE);
        // a message's own marks there held at the end meanwhile, so that its parts in what goes in
        // are told by them as earlier ones, as they are
        GtkTextIter end;
        p_gtk_text_buffer_get_end_iter(buffer, &end);
        for (GSList *m = at_top; m != NULL; m = m->next) {
            const char *name = p_gtk_text_mark_get_name(m->data);
            if (name != NULL && g_str_has_prefix(name, "gowhatsapp-")) {
                p_gtk_text_buffer_move_mark(buffer, m->data, &end);
            }
        }
        write_lines(conv, imhtml, state, lines, TRUE, at, FALSE, TRUE);
        GtkTextIter old_top;
        p_gtk_text_buffer_get_iter_at_mark(buffer, &old_top, kept);
        p_gtk_text_buffer_get_end_iter(buffer, &end);
        for (GSList *m = at_top; m != NULL; m = m->next) {
            const char *name = p_gtk_text_mark_get_name(m->data);
            gboolean ours = name != NULL && g_str_has_prefix(name, "gowhatsapp-");
            GtkTextIter held;
            p_gtk_text_buffer_get_iter_at_mark(buffer, &held, m->data);
            // one of ours moved meanwhile, as a part's first mark, stays where it was moved to
            if (line_mark_of(m->data) != NULL || m->data == state->live_mark || m->data == state->end_mark || (ours && p_gtk_text_iter_compare(&held, &end) == 0)) {
                p_gtk_text_buffer_move_mark(buffer, m->data, &old_top);
            }
        }
        g_slist_free(at_top);
        /*
         * all of them taken out, as deleted for us: the line break after them too, which was put
         * there for the line before which they went (the lines to read on from are told by their
         * marks, see first_line)
         */
        GtkTextIter grown;
        p_gtk_text_buffer_get_end_iter(buffer, &grown);
        none_shown = p_gtk_text_iter_get_offset(&grown) - length <= 1;
        if (none_shown && p_gtk_text_iter_get_offset(&old_top) == 1) {
            p_gtk_text_buffer_get_iter_at_offset(buffer, &top, 0);
            p_gtk_imhtml_delete(imhtml, &top, &old_top);
        }
        trim_end(imhtml, state, trim_window(state, conv));
        p_gtk_text_view_scroll_to_mark((GtkTextView *)imhtml, kept, 0, TRUE, 0, 0);
        p_gtk_text_buffer_delete_mark(buffer, at);
        p_gtk_text_buffer_delete_mark(buffer, kept);
        purple_debug_info(GOWHATSAPP_NAME, "Filled the conversation with %s with %u earlier lines of its log.\n", purple_conversation_get_name(conv), lines->len);
    } else {
        // the logs have no more
        ask_phone(conv, state);
    }
    g_ptr_array_free(lines, TRUE);
    // nothing come to scroll by: the earlier ones at once
    if (none_shown && state->idle == 0) {
        state->idle = g_idle_add(load_earlier, conv);
    }
    return FALSE;
}

/*
 * The next lines of the logs written at the end, where it stops short of the newest, before what
 * was shown as it came meanwhile; the earliest go, beyond the window. Once at the newest, what
 * comes is shown again. The view is kept with the line that was at the bottom, unless told to go
 * to the end.
 */
static void write_later(GtkIMHtml *imhtml, history_state *state, PurpleConversation *conv, guint count, gboolean keep_view) {
    log_place next = {NULL, 0};
    gboolean more = FALSE;
    GPtrArray *lines = take_newer(conv, &state->end, count, &next, &more);
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextIter end, where;
    p_gtk_text_buffer_get_end_iter(buffer, &end);
    where = end;
    if (state->end_mark != NULL) {
        get_end_mark(state, &where);
    }
    gboolean at_top = p_gtk_text_iter_get_offset(&where) == 0;
    gboolean at_end = p_gtk_text_iter_compare(&where, &end) == 0;
    GtkTextMark *seen = p_gtk_text_buffer_create_mark(buffer, NULL, &where, TRUE);
    GtkTextMark *at = p_gtk_text_buffer_create_mark(buffer, NULL, &where, FALSE);
    // what came meanwhile has its own line break before it, unless there was nothing above it
    gboolean above = at_top && !at_end && lines->len > 0;
    // marks of left gravity at the top would stay before what goes in: moved after it
    GSList *at_start = above ? p_gtk_text_iter_get_marks(&where) : NULL;
    GtkTextMark *shown = p_gtk_text_buffer_create_mark(buffer, NULL, &where, FALSE);
    write_lines(conv, imhtml, state, lines, FALSE, at, !at_top, above);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &where, shown);
    for (GSList *m = at_start; m != NULL; m = m->next) {
        const char *name = p_gtk_text_mark_get_name(m->data);
        if (name != NULL && g_str_has_prefix(name, "gowhatsapp-")) {
            p_gtk_text_buffer_move_mark(buffer, m->data, &where);
        }
    }
    g_slist_free(at_start);
    p_gtk_text_buffer_delete_mark(buffer, shown);
    set_place(&state->end, next.path, next.line);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &where, at);
    if (!more) {
        state->stops_short = FALSE;
        set_place(&state->live, next.path, next.line);
        state->live_mark = p_gtk_text_buffer_create_mark(buffer, NULL, &where, TRUE);
        drop_end_mark(state);
    } else {
        set_end_mark(state, &where);
    }
    trim_start(imhtml, state, trim_window(state, conv), FALSE);
    if (keep_view) {
        p_gtk_text_view_scroll_to_mark((GtkTextView *)imhtml, seen, 0, TRUE, 0, 1.0);
    } else {
        p_gtk_text_buffer_get_end_iter(buffer, &end);
        p_gtk_text_buffer_move_mark(buffer, at, &end);
        p_gtk_text_view_scroll_to_mark((GtkTextView *)imhtml, at, 0, TRUE, 0, 1.0);
    }
    p_gtk_text_buffer_delete_mark(buffer, at);
    p_gtk_text_buffer_delete_mark(buffer, seen);
    purple_debug_info(GOWHATSAPP_NAME, "Filled the conversation with %s with %u later lines of its log%s.\n", purple_conversation_get_name(conv), lines->len, more ? "" : ", up to the newest");
    g_ptr_array_free(lines, TRUE);
    g_free(next.path);
}

static gboolean load_later(gpointer data) {
    PurpleConversation *conv = data;
    GtkIMHtml *imhtml;
    history_state *state = history_of(conv, &imhtml);
    if (state == NULL) {
        return FALSE;
    }
    state->idle = 0;
    GtkAdjustment *adjustment = ((GtkTextView *)imhtml)->vadjustment;
    if (adjustment != NULL && adjustment->value + adjustment->page_size < adjustment->upper) {
        // scrolled away from the end meanwhile: the view stays there; at the top, the earlier lines asked for instead
        if (adjustment->value <= adjustment->lower) {
            state->idle = g_idle_add(load_earlier, conv);
        }
        return FALSE;
    }
    if (state->stops_short && gowhatsapp_go_store_ready(purple_conversation_get_account(conv))) {
        write_later(imhtml, state, conv, LATER_LINES, TRUE);
    }
    return FALSE;
}

/*
 * While it stops short of the newest, a message is logged and not shown; one sent takes the
 * conversation to the newest, itself among them, as read from the log.
 */
static GPtrArray *take_newest(PurpleConversation *conv);
static void write_newest(GtkIMHtml *imhtml, history_state *state, PurpleConversation *conv, GPtrArray *lines);

// whether the newest log can be read back, the one a message just written is in
static gboolean newest_log_readable(PurpleConversation *conv) {
    // whether it can be opened, not read through: this is asked of each message while behind
    GPtrArray *paths = list_logs(conv);
    gboolean readable = paths->len > 0 && g_access(g_ptr_array_index(paths, paths->len - 1), R_OK) == 0;
    g_ptr_array_free(paths, TRUE);
    return readable;
}

static gboolean history_hides(PurpleConversation *conv, PurpleMessageFlags flags) {
    GtkIMHtml *imhtml;
    history_state *state = history_of(conv, &imhtml);
    if (state == NULL || !state->stops_short) {
        return FALSE;
    }
    if ((flags & PURPLE_MESSAGE_NO_LOG) || !is_replayable(conv) || !newest_log_readable(conv)) {
        // not to be read back (a notice not logged, or the newest log not to be read, say): shown as it comes, the view kept
        return FALSE;
    }
    // one sent from the phone leaves the tab where it is
    if ((flags & PURPLE_MESSAGE_SEND) && !(flags & PURPLE_MESSAGE_REMOTE_SEND)) {
        if (trim_window(state, conv) > 0) {
            // the newest only, as when the conversation opened, not all those in between: read
            // before what is shown goes, which stays if they cannot be
            GPtrArray *lines = take_newest(conv);
            if (lines->len == 0) {
                g_ptr_array_free(lines, TRUE);
                return FALSE;
            }
            GtkTextIter from, to;
            p_gtk_text_buffer_get_iter_at_offset(state->buffer, &from, 0);
            p_gtk_text_buffer_get_end_iter(state->buffer, &to);
            take_out(imhtml, state, &from, &to);
            write_newest(imhtml, state, conv, lines);
            p_gtk_text_buffer_get_end_iter(state->buffer, &to);
            GtkTextMark *end = p_gtk_text_buffer_create_mark(state->buffer, NULL, &to, FALSE);
            p_gtk_text_view_scroll_to_mark((GtkTextView *)imhtml, end, 0, TRUE, 0, 1.0);
            p_gtk_text_buffer_delete_mark(state->buffer, end);
        } else {
            write_later(imhtml, state, conv, G_MAXUINT, FALSE);
            if (state->stops_short) {
                // a log not to be read on the way: the message is shown as it comes
                return FALSE;
            }
        }
    }
    return TRUE;
}

/*
 * A message not shown marks its tab as unseen all the same, as Pidgin does after showing one: as
 * its gtkconv_set_unseen() does it, which it does not export.
 */
static void show_unseen(PurpleConversation *conv, PurpleMessageFlags flags) {
    PidginConversation *gtkconv = get_imhtml(conv) != NULL ? PIDGIN_CONVERSATION(conv) : NULL;
    if (gtkconv == NULL || (flags & PURPLE_MESSAGE_SEND)) {
        return;
    }
    gboolean focused = FALSE;
    g_object_get(G_OBJECT(gtkconv->win->window), "has-toplevel-focus", &focused, NULL);
    if (focused && p_pidgin_conv_window_get_active_conversation(gtkconv->win) == conv) {
        return;
    }
    PidginUnseenState unseen = (flags & PURPLE_MESSAGE_NICK) ? PIDGIN_UNSEEN_NICK : (flags & (PURPLE_MESSAGE_SYSTEM | PURPLE_MESSAGE_ERROR)) ? PIDGIN_UNSEEN_EVENT : PIDGIN_UNSEEN_TEXT;
    if (unseen >= PIDGIN_UNSEEN_TEXT) {
        gtkconv->unseen_count++;
    }
    gtkconv->unseen_state = MAX(gtkconv->unseen_state, unseen);
    purple_conversation_set_data(gtkconv->active_conv, "unseen-count", GINT_TO_POINTER(gtkconv->unseen_count));
    purple_conversation_set_data(gtkconv->active_conv, "unseen-state", GINT_TO_POINTER(gtkconv->unseen_state));
    purple_conversation_update(gtkconv->active_conv, PURPLE_CONV_UPDATE_UNSEEN);
}

// Caught up, the lines read back go as messages come, beyond the window
static void history_shown(PurpleConversation *conv, PurpleMessageFlags flags) {
    GtkIMHtml *imhtml;
    history_state *state = history_of(conv, &imhtml);
    if (state != NULL && !(flags & PURPLE_MESSAGE_NO_LOG) && !is_replayable(conv)) {
        // nothing shown is taken out from now on, also with logging turned on again
        state->unlogged = TRUE;
    }
    if (state != NULL && !state->stops_short) {
        trim_start(imhtml, state, trim_window(state, conv), TRUE);
    }
}

static void load_later_idle(PurpleConversation *conv, history_state *state, GSourceFunc load) {
    if (state->idle == 0) {
        state->idle = g_idle_add(load, conv);
    }
}

// the scrollbar at its top or its end
static void scrolled(GtkAdjustment *adjustment, gpointer data) {
    PurpleConversation *conv = data;
    schedule_seen_check(conv);
    GtkIMHtml *imhtml;
    history_state *state = history_of(conv, &imhtml);
    if (state == NULL || adjustment->upper <= adjustment->page_size) {
        return;
    }
    if (adjustment->value <= adjustment->lower) {
        load_later_idle(conv, state, load_earlier);
    } else if (state->stops_short && adjustment->value + adjustment->page_size >= adjustment->upper) {
        load_later_idle(conv, state, load_later);
    }
}

// the mouse wheel turned at the top or the end, where the scrollbar moves no further
static gboolean wheel_turned(GtkWidget *view, GdkEventScroll *event, gpointer data) {
    PurpleConversation *conv = data;
    GtkIMHtml *imhtml;
    history_state *state = history_of(conv, &imhtml);
    GtkAdjustment *adjustment = ((GtkTextView *)view)->vadjustment;
    if (state == NULL || adjustment == NULL) {
        return FALSE;
    }
    if (event->direction == GDK_SCROLL_UP && adjustment->value <= adjustment->lower) {
        load_later_idle(conv, state, load_earlier);
    } else if (event->direction == GDK_SCROLL_DOWN && state->stops_short && adjustment->value + adjustment->page_size >= adjustment->upper) {
        load_later_idle(conv, state, load_later);
    }
    return FALSE;
}

static void history_state_free(gpointer data) {
    history_state *state = data;
    if (state->idle) {
        g_source_remove(state->idle);
    }
    g_ptr_array_free(state->lines, TRUE);
    g_hash_table_destroy(state->written);
    g_free(state->live.path);
    g_free(state->end.path);
    g_free(state->after_cut.path);
    g_free(state->end_id);
    g_free(state);
}

// The newest lines of the logs, newest first; none if the newest log cannot be read
static GPtrArray *take_newest(PurpleConversation *conv) {
    log_place after = {NULL, 0};
    GPtrArray *paths = list_logs(conv);
    if (paths->len > 0) {
        set_place(&after, g_ptr_array_index(paths, paths->len - 1), G_MAXINT);
    }
    g_ptr_array_free(paths, TRUE);
    GPtrArray *lines = take_older(conv, &after, HISTORY_LINES);
    g_free(after.path);
    return lines;
}

// Those lines written at the end, what comes shown after them; frees them
static void write_newest(GtkIMHtml *imhtml, history_state *state, PurpleConversation *conv, GPtrArray *lines) {
    // filled anew (see history_hides): a cut and a place to read on from were of the lines gone
    state->cut = FALSE;
    state->reread = FALSE;
    // what comes from now on: after the newest line read, as the log it is in may grow
    if (lines->len > 0) {
        const taken_line *newest = g_ptr_array_index(lines, 0);
        set_place(&state->live, newest->place.path, newest->place.line + 1);
    } else {
        // nothing in it yet, or not to be read now: all that it will have
        GPtrArray *paths = list_logs(conv);
        set_place(&state->live, paths->len > 0 ? g_ptr_array_index(paths, paths->len - 1) : NULL, 0);
        g_ptr_array_free(paths, TRUE);
    }
    GtkTextIter end;
    p_gtk_text_buffer_get_end_iter(imhtml->text_buffer, &end);
    GtkTextMark *at = p_gtk_text_buffer_create_mark(imhtml->text_buffer, NULL, &end, FALSE);
    write_lines(conv, imhtml, state, lines, TRUE, at, p_gtk_text_iter_get_offset(&end) > 0, FALSE);
    p_gtk_text_buffer_delete_mark(imhtml->text_buffer, at);
    p_gtk_text_buffer_get_end_iter(imhtml->text_buffer, &end);
    state->live_mark = p_gtk_text_buffer_create_mark(imhtml->text_buffer, NULL, &end, TRUE);
    drop_end_mark(state);
    state->stops_short = FALSE;
    if (lines->len > 0) {
        purple_debug_info(GOWHATSAPP_NAME, "Filled the conversation with %s with %u lines of its log.\n", purple_conversation_get_name(conv), lines->len);
    }
    g_ptr_array_free(lines, TRUE);
}

static void fill_newest(GtkIMHtml *imhtml, history_state *state, PurpleConversation *conv) {
    write_newest(imhtml, state, conv, take_newest(conv));
}

// Whether the logs end with the marked notice of a chat cleared, after which they are taken
// while Pidgin writes into a conversation of ours: what it takes off the top then is its scrollback trimmed
static gboolean pidgin_writes = FALSE;

// Pidgin about to write into a conversation, none having stopped it (connected to be the last asked)
static gboolean pidgin_writing(PurpleAccount *account, const char *who, char **message, PurpleConversation *conv, PurpleMessageFlags flags) {
    pidgin_writes = is_ours(conv);
    return FALSE;
}

// Pidgin done writing (connected to be the first told, before the marks are set)
static void pidgin_wrote(PurpleAccount *account, const char *who, char *message, PurpleConversation *conv, PurpleMessageFlags flags) {
    pidgin_writes = FALSE;
}

/*
 * Pidgin trimming its scrollback as it writes, by lines of the buffer, from the top: whether it
 * ends inside a line read back (no line's mark where it ends), the rest of which is then shown at
 * the top (see take_out_cut). The data is the conversation's GtkIMHtml.
 */
static void trimming(GtkTextBuffer *buffer, GtkTextIter *start, GtkTextIter *end, gpointer data) {
    history_state *state = g_object_get_data(G_OBJECT(data), HISTORY_KEY);
    if (state == NULL || !pidgin_writes || p_gtk_text_iter_get_offset(start) != 0) {
        return;
    }
    gboolean at_line = FALSE;
    GSList *marks = p_gtk_text_iter_get_marks(end);
    for (GSList *m = marks; m != NULL; m = m->next) {
        at_line |= line_mark_of(m->data) != NULL || m->data == state->live_mark;
    }
    g_slist_free(marks);
    state->cut = !at_line;
}

#define TRIMS_KEY "gowhatsapp-trims"

// Pidgin's trims of the conversation watched, once: no more once the GtkIMHtml is gone
static void watch_trims(GtkIMHtml *imhtml) {
    if (g_object_get_data(G_OBJECT(imhtml), TRIMS_KEY) == NULL) {
        g_signal_connect_object(imhtml->text_buffer, "delete-range", G_CALLBACK(trimming), imhtml, 0);
        g_object_set_data(G_OBJECT(imhtml), TRIMS_KEY, GINT_TO_POINTER(TRUE));
    }
}

static gboolean cleared_logged(PurpleConversation *conv) {
    if (!purple_conversation_is_logging(conv) || !purple_strequal(purple_prefs_get_string("/purple/logging/format"), "html")) {
        return FALSE;
    }
    log_place after = {NULL, 0};
    GPtrArray *paths = list_logs(conv);
    if (paths->len > 0) {
        set_place(&after, g_ptr_array_index(paths, paths->len - 1), G_MAXINT);
    }
    g_ptr_array_free(paths, TRUE);
    GPtrArray *lines = take_older(conv, &after, 1);
    gboolean logged = lines->len > 0 && strstr(((const taken_line *)g_ptr_array_index(lines, 0))->html, GOWHATSAPP_CLEARED_MARKER) != NULL;
    g_ptr_array_free(lines, TRUE);
    g_free(after.path);
    return logged;
}

/*
 * The conversation emptied, as a chat cleared on another device: filled anew from the logs, which
 * by now end with the notice of it, marked, and so give that only; left empty where they do not
 * (not logged as HTML, or the log failed), as they would give all before it.
 */
void gowhatsapp_pidgin_history_cleared(PurpleConversation *conv) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    if (imhtml == NULL) {
        return;
    }
    // the earlier state's marks of lines taken out of the buffer first, as the state they point to goes
    history_state *old = g_object_get_data(G_OBJECT(imhtml), HISTORY_KEY);
    while (old != NULL && old->lines->len > 0) {
        delete_line_mark(old, g_ptr_array_index(old->lines, old->lines->len - 1));
    }
    if (old != NULL && old->live_mark != NULL) {
        p_gtk_text_buffer_delete_mark(old->buffer, old->live_mark);
        old->live_mark = NULL;
    }
    if (old != NULL) {
        drop_end_mark(old);
    }
    p_gtk_imhtml_delete(imhtml, NULL, NULL);
    history_state *state = g_new0(history_state, 1);
    state->buffer = imhtml->text_buffer;
    state->lines = g_ptr_array_new_with_free_func(line_mark_free);
    if (cleared_logged(conv)) {
        fill_newest(imhtml, state, conv);
    }
    // the earlier state goes with it
    g_object_set_data_full(G_OBJECT(imhtml), HISTORY_KEY, state, history_state_free);
    watch_trims(imhtml);
}

static void fill_history(PurpleConversation *conv) {
    GtkIMHtml *imhtml = get_imhtml(conv);
    if (imhtml == NULL) {
        return;
    }
    history_state *state = g_new0(history_state, 1);
    state->buffer = imhtml->text_buffer;
    state->lines = g_ptr_array_new_with_free_func(line_mark_free);
    state->written = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    fill_newest(imhtml, state, conv);
    g_object_set_data_full(G_OBJECT(imhtml), HISTORY_KEY, state, history_state_free);
    watch_trims(imhtml);
    /*
     * Opened at its newest: GtkIMHtml scrolls to what comes only from the bottom, which a window
     * still being laid out is not at, so that it showed the top of the lines written. Scrolled
     * from an idle callback, after the text is laid out.
     */
    p_gtk_imhtml_scroll_to_end(imhtml, FALSE);
    GtkAdjustment *adjustment = ((GtkTextView *)imhtml)->vadjustment;
    if (adjustment != NULL) {
        g_signal_connect(adjustment, "value-changed", G_CALLBACK(scrolled), conv);
    }
    g_signal_connect(imhtml, "scroll-event", G_CALLBACK(wheel_turned), conv);
    schedule_seen_check(conv);
}

/*
 * Seen: the messages of a conversation on screen before the user's eyes, as tdlib-purple has it:
 * its tab the one its window shows, the window neither hidden nor minimized and focused, the screen
 * neither locked nor blanked, the conversation not scrolling still, settled a second; then the
 * messages any part of which is in sight. They are marked read on our other devices (see
 * read_sync.go). Looked at again whenever that may have changed: a message written, the
 * conversation scrolled, a tab chosen, a window focused, minimized or restored.
 */
#define SEEN_SETTLE_MS 1000
#define SEEN_SOURCE_KEY "gowhatsapp-seen-source"

static PurpleConversation *(*p_pidgin_conv_window_get_active_conversation)(const PidginWindow *win);
static gboolean (*p_gtk_window_is_active)(GtkWindow *window);
static GdkWindowState (*p_gdk_window_get_state)(GdkWindow *window);
static void (*p_gtk_text_view_get_visible_rect)(GtkTextView *text_view, GdkRectangle *visible_rect);
static GType (*p_gtk_widget_get_type)(void);
static gboolean seen_available = FALSE;
static gulong focus_in_hook = 0, focus_out_hook = 0, window_state_hook = 0;
static guint focus_in_signal = 0, focus_out_signal = 0, window_state_signal = 0;
static guint seen_all_source = 0;

// The screen locked, by a locker telling it on the session's D-Bus, each desktop's under a name of its own
typedef struct {
    const char *name; // its interface too
    const char *path;
} screen_locker;
static const screen_locker screen_lockers[] = {
    {"org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver"}, // KDE's, xfce4-screensaver, light-locker
    {"org.gnome.ScreenSaver", "/org/gnome/ScreenSaver"},
    {"org.mate.ScreenSaver", "/org/mate/ScreenSaver"},
    {"org.cinnamon.ScreenSaver", "/org/cinnamon/ScreenSaver"},
    {"org.xfce.ScreenSaver", "/org/xfce/ScreenSaver"},
};
#define SCREEN_LOCKER_COUNT G_N_ELEMENTS(screen_lockers)
static GDBusConnection *session_bus = NULL;
static GCancellable *bus_cancellable = NULL;
static guint locker_subscriptions[SCREEN_LOCKER_COUNT];
static gboolean locker_active[SCREEN_LOCKER_COUNT];

static void set_locker_active(gsize index, GVariant *value) {
    if (value == NULL || !g_variant_is_of_type(value, G_VARIANT_TYPE("(b)"))) {
        return;
    }
    gboolean active = FALSE;
    g_variant_get(value, "(b)", &active);
    if (active != locker_active[index]) {
        purple_debug_info(GOWHATSAPP_NAME, "%s is %s.\n", screen_lockers[index].name, active ? "on" : "off");
    }
    locker_active[index] = active;
}

static void locker_changed(GDBusConnection *bus, const gchar *sender, const gchar *path, const gchar *interface, const gchar *signal, GVariant *parameters, gpointer data) {
    set_locker_active(GPOINTER_TO_SIZE(data), parameters);
}

static void locker_answered(GObject *source, GAsyncResult *result, gpointer data) {
    GError *error = NULL;
    GVariant *reply = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), result, &error);
    if (reply == NULL) {
        g_error_free(error);
        return;
    }
    if (session_bus != NULL) {
        set_locker_active(GPOINTER_TO_SIZE(data), reply);
    }
    g_variant_unref(reply);
}

static void session_bus_found(GObject *source, GAsyncResult *result, gpointer data) {
    GError *error = NULL;
    GDBusConnection *bus = g_bus_get_finish(result, &error);
    if (bus == NULL) {
        g_error_free(error);
        return;
    }
    session_bus = bus;
    for (gsize i = 0; i < SCREEN_LOCKER_COUNT; i++) {
        locker_subscriptions[i] = g_dbus_connection_signal_subscribe(bus, screen_lockers[i].name, screen_lockers[i].name, "ActiveChanged", NULL, NULL, G_DBUS_SIGNAL_FLAGS_NONE, locker_changed, GSIZE_TO_POINTER(i), NULL);
        g_dbus_connection_call(bus, screen_lockers[i].name, screen_lockers[i].path, screen_lockers[i].name, "GetActive", NULL, G_VARIANT_TYPE("(b)"), G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, bus_cancellable, locker_answered, GSIZE_TO_POINTER(i));
    }
}

static void connect_screen_lockers(void) {
    bus_cancellable = g_cancellable_new();
    g_bus_get(G_BUS_TYPE_SESSION, bus_cancellable, session_bus_found, NULL);
}

static void disconnect_screen_lockers(void) {
    if (bus_cancellable != NULL) {
        g_cancellable_cancel(bus_cancellable);
        g_object_unref(bus_cancellable);
        bus_cancellable = NULL;
    }
    if (session_bus != NULL) {
        for (gsize i = 0; i < SCREEN_LOCKER_COUNT; i++) {
            if (locker_subscriptions[i]) {
                g_dbus_connection_signal_unsubscribe(session_bus, locker_subscriptions[i]);
            }
            locker_subscriptions[i] = 0;
            locker_active[i] = FALSE;
        }
        g_object_unref(session_bus);
        session_bus = NULL;
    }
}

/*
 * The screen locked, as above; or blanked by the X server, or its monitor put to sleep, as asked of
 * its extensions, which Pidgin links against for its idle time: without them, or without X, it is
 * taken not to be. A screensaver program telling neither grabs the keyboard, taking the focus.
 */
typedef struct { // XScreenSaverInfo, as in X11/extensions/scrnsaver.h
    unsigned long window;
    int state;
    int kind;
    unsigned long til_or_since;
    unsigned long idle;
    unsigned long event_mask;
} screen_saver_info;
#define SCREEN_SAVER_ON 1
#define DPMS_MODE_ON 0

static gboolean screen_blanked(void) {
    for (gsize i = 0; i < SCREEN_LOCKER_COUNT; i++) {
        if (locker_active[i]) {
            return TRUE;
        }
    }
    static gboolean looked_up = FALSE;
    static void *display = NULL;
    static unsigned long root = 0;
    static int (*query_saver)(void *display, unsigned long drawable, screen_saver_info *info) = NULL;
    static int (*dpms_info)(void *display, unsigned short *power_level, unsigned char *state) = NULL;
    if (!looked_up) {
        looked_up = TRUE;
        GModule *self = g_module_open(NULL, 0);
        void *(*get_display)(void) = NULL;
        unsigned long (*get_root)(void) = NULL;
        int (*saver_extension)(void *display, int *event_base, int *error_base) = NULL;
        int (*dpms_extension)(void *display, int *event_base, int *error_base) = NULL;
        int (*dpms_capable)(void *display) = NULL;
        g_module_symbol(self, "gdk_x11_get_default_xdisplay", (gpointer *)&get_display);
        g_module_symbol(self, "gdk_x11_get_default_root_xwindow", (gpointer *)&get_root);
        g_module_symbol(self, "XScreenSaverQueryExtension", (gpointer *)&saver_extension);
        g_module_symbol(self, "DPMSQueryExtension", (gpointer *)&dpms_extension);
        g_module_symbol(self, "DPMSCapable", (gpointer *)&dpms_capable);
        display = get_display != NULL ? get_display() : NULL;
        root = display != NULL && get_root != NULL ? get_root() : 0;
        int event_base, error_base;
        if (root != 0 && saver_extension != NULL && saver_extension(display, &event_base, &error_base)) {
            g_module_symbol(self, "XScreenSaverQueryInfo", (gpointer *)&query_saver);
        }
        if (display != NULL && dpms_extension != NULL && dpms_capable != NULL && dpms_extension(display, &event_base, &error_base) && dpms_capable(display)) {
            g_module_symbol(self, "DPMSInfo", (gpointer *)&dpms_info);
        }
        g_module_close(self);
        purple_debug_info(GOWHATSAPP_NAME, "Screen blanking %s told by the X server's saver, %s by DPMS.\n", query_saver != NULL ? "is" : "is not", dpms_info != NULL ? "is" : "is not");
    }
    screen_saver_info info;
    if (query_saver != NULL && query_saver(display, root, &info) && info.state == SCREEN_SAVER_ON) {
        return TRUE;
    }
    unsigned short power_level;
    unsigned char enabled;
    return dpms_info != NULL && dpms_info(display, &power_level, &enabled) && enabled && power_level != DPMS_MODE_ON;
}

// the conversation's tab the one its window shows, the window on screen
static gboolean conversation_shown(PurpleConversation *conv) {
    PidginWindow *win = get_imhtml(conv) != NULL ? PIDGIN_CONVERSATION(conv)->win : NULL;
    GtkWidget *window = win != NULL ? win->window : NULL;
    // GTK_WIDGET_MAPPED() would check the type through gtk_object_get_type, not looked up
    return window != NULL && p_pidgin_conv_window_get_active_conversation(win) == conv &&
        (((GtkObject *)window)->flags & GTK_MAPPED) && window->window != NULL && !(p_gdk_window_get_state(window->window) & GDK_WINDOW_STATE_ICONIFIED);
}

static gboolean conversation_focused(PurpleConversation *conv) {
    return conversation_shown(conv) && p_gtk_window_is_active((GtkWindow *)(PIDGIN_CONVERSATION(conv)->win->window));
}

// the messages any part of which is between the top and the bottom of the conversation on screen
static GPtrArray *messages_in_sight(GtkIMHtml *imhtml) {
    GPtrArray *ids = g_ptr_array_new_with_free_func(g_free);
    GtkTextView *view = (GtkTextView *)imhtml;
    GdkRectangle rect;
    GtkTextIter iter, last;
    p_gtk_text_view_get_visible_rect(view, &rect);
    p_gtk_text_view_get_iter_at_location(view, &iter, rect.x, rect.y);
    p_gtk_text_view_get_iter_at_location(view, &last, rect.x + rect.width, rect.y + rect.height - 1);
    char *first = find_message_at(imhtml->text_buffer, &iter);
    if (first != NULL) {
        g_ptr_array_add(ids, first);
    }
    do {
        GSList *marks = p_gtk_text_iter_get_marks(&iter);
        for (GSList *mark = marks; mark != NULL; mark = mark->next) {
            const char *name = p_gtk_text_mark_get_name(mark->data);
            if (name != NULL && g_str_has_prefix(name, MARK_START)) {
                const char *id = name + strlen(MARK_START);
                if (ids->len == 0 || !purple_strequal(g_ptr_array_index(ids, ids->len - 1), id)) {
                    g_ptr_array_add(ids, g_strdup(id));
                }
            }
        }
        g_slist_free(marks);
    } while (p_gtk_text_iter_compare(&iter, &last) < 0 && p_gtk_text_iter_forward_char(&iter));
    return ids;
}

static gboolean check_seen(gpointer data) {
    PurpleConversation *conv = data;
    GtkIMHtml *imhtml = get_imhtml(conv);
    gboolean focused = imhtml != NULL && conversation_focused(conv);
    // still scrolling to its end; or nobody sees it until the screen wakes, which nothing tells: asked again
    if (imhtml != NULL && (imhtml->scroll_src || (focused && screen_blanked()))) {
        return G_SOURCE_CONTINUE;
    }
    purple_conversation_set_data(conv, SEEN_SOURCE_KEY, NULL);
    if (focused) {
        GPtrArray *ids = messages_in_sight(imhtml);
        if (ids->len > 0) {
            gowhatsapp_go_messages_seen(purple_conversation_get_account(conv), (char *)purple_conversation_get_name(conv), (char **)ids->pdata, (int)ids->len);
        }
        g_ptr_array_free(ids, TRUE);
    }
    return G_SOURCE_REMOVE;
}

static void stop_seen_check(PurpleConversation *conv) {
    guint source = GPOINTER_TO_UINT(purple_conversation_get_data(conv, SEEN_SOURCE_KEY));
    if (source) {
        g_source_remove(source);
        purple_conversation_set_data(conv, SEEN_SOURCE_KEY, NULL);
    }
}

// looked at once it has stood still a while: anew, if asked again meanwhile
static void schedule_seen_check(PurpleConversation *conv) {
    if (!seen_available || get_imhtml(conv) == NULL) {
        return;
    }
    stop_seen_check(conv);
    purple_conversation_set_data(conv, SEEN_SOURCE_KEY, GUINT_TO_POINTER(g_timeout_add(SEEN_SETTLE_MS, check_seen, conv)));
}

// every conversation of ours, as a window was focused, minimized or restored, or a tab chosen
static gboolean schedule_seen_all(gpointer data) {
    seen_all_source = 0;
    for (GList *c = purple_get_conversations(); c != NULL; c = c->next) {
        if (get_imhtml(c->data) != NULL && conversation_shown(c->data)) {
            schedule_seen_check(c->data);
        }
    }
    return G_SOURCE_REMOVE;
}

// once Pidgin is done: a window's chosen tab, and whether it is active, are told only after
static void schedule_seen_all_later(void) {
    if (seen_all_source == 0) {
        seen_all_source = g_idle_add(schedule_seen_all, NULL);
    }
}

static gboolean window_changed(GSignalInvocationHint *hint, guint count, const GValue *params, gpointer data) {
    schedule_seen_all_later();
    return TRUE;
}

static void conversation_switched(PurpleConversation *conv, gpointer data) {
    schedule_seen_all_later();
}

static void deleting_conversation(PurpleConversation *conv, gpointer data) {
    stop_seen_check(conv);
}

static void connect_seen(gpointer plugin) {
    if (!seen_available) {
        return;
    }
    focus_in_signal = g_signal_lookup("focus-in-event", p_gtk_widget_get_type());
    focus_out_signal = g_signal_lookup("focus-out-event", p_gtk_widget_get_type());
    window_state_signal = g_signal_lookup("window-state-event", p_gtk_widget_get_type());
    focus_in_hook = focus_in_signal ? g_signal_add_emission_hook(focus_in_signal, 0, window_changed, NULL, NULL) : 0;
    focus_out_hook = focus_out_signal ? g_signal_add_emission_hook(focus_out_signal, 0, window_changed, NULL, NULL) : 0;
    window_state_hook = window_state_signal ? g_signal_add_emission_hook(window_state_signal, 0, window_changed, NULL, NULL) : 0;
    purple_signal_connect(p_pidgin_conversations_get_handle(), "conversation-switched", plugin, PURPLE_CALLBACK(conversation_switched), NULL);
    purple_signal_connect(purple_conversations_get_handle(), "deleting-conversation", plugin, PURPLE_CALLBACK(deleting_conversation), NULL);
    connect_screen_lockers();
}

static void disconnect_seen(void) {
    if (focus_in_hook) {
        g_signal_remove_emission_hook(focus_in_signal, focus_in_hook);
    }
    if (focus_out_hook) {
        g_signal_remove_emission_hook(focus_out_signal, focus_out_hook);
    }
    if (window_state_hook) {
        g_signal_remove_emission_hook(window_state_signal, window_state_hook);
    }
    focus_in_hook = focus_out_hook = window_state_hook = 0;
    if (seen_all_source) {
        g_source_remove(seen_all_source);
        seen_all_source = 0;
    }
    for (GList *c = purple_get_conversations(); c != NULL; c = c->next) {
        stop_seen_check(c->data);
    }
    disconnect_screen_lockers();
}

/*
 * Read on another device: the conversation shows none of its messages as unseen, as Pidgin's
 * gtkconv_set_unseen() does it, which it does not export.
 */
void gowhatsapp_pidgin_read_elsewhere(PurpleConversation *conv) {
    PidginConversation *gtkconv = get_imhtml(conv) != NULL ? PIDGIN_CONVERSATION(conv) : NULL;
    if (gtkconv != NULL && gtkconv->active_conv != conv) {
        return;
    }
    if (gtkconv != NULL) {
        if (gtkconv->unseen_state == PIDGIN_UNSEEN_NONE) {
            return;
        }
        gtkconv->unseen_count = 0;
        gtkconv->unseen_state = PIDGIN_UNSEEN_NONE;
    }
    purple_conversation_set_data(conv, "unseen-count", GINT_TO_POINTER(0));
    purple_conversation_set_data(conv, "unseen-state", GINT_TO_POINTER(PIDGIN_UNSEEN_NONE));
    purple_conversation_update(conv, PURPLE_CONV_UPDATE_UNSEEN);
}

static void conversation_created(PurpleConversation *conv, gpointer data) {
    if (is_ours(conv)) {
        fill_history(conv);
    }
}

// whether the string is in the list, ended by NULL: g_strv_contains is GLib 2.44's
static gboolean listed(const char *const *list, const char *string) {
    for (; *list != NULL; list++) {
        if (purple_strequal(*list, string)) {
            return TRUE;
        }
    }
    return FALSE;
}

// Pidgin registers its conversation window's signals after protocol plug-ins are loaded
/*
 * A window of information about a person or group, as tdlib-purple has one, which Get Info opens:
 * what WhatsApp tells of them first (info.go), then their media, files and links, what this device
 * has seen of them, from Pidgin's logs of the conversation (WhatsApp keeps no messages to be
 * searched), newest first, a tab for each kind; each tab filled when first chosen. Its icon is
 * their picture, as the buddy list has it. One per conversation: opened again, it is brought up.
 */
static GtkWidget *(*p_gtk_window_new)(GtkWindowType type);
static GtkWidget *(*p_gtk_notebook_new)(void);
static gint (*p_gtk_notebook_append_page)(GtkNotebook *notebook, GtkWidget *child, GtkWidget *tab_label);
static GtkWidget *(*p_gtk_label_new)(const gchar *str);
static void (*p_gtk_container_add)(GtkContainer *container, GtkWidget *widget);
static void (*p_gtk_window_present)(GtkWindow *window);
static void (*p_gtk_window_set_title)(GtkWindow *window, const gchar *title);
static void (*p_gtk_window_set_default_size)(GtkWindow *window, gint width, gint height);
static GtkWidget *(*p_pidgin_create_imhtml)(gboolean editable, GtkWidget **imhtml_ret, GtkWidget **toolbar_ret, GtkWidget **sw_ret);
static void (*p_gtk_imhtml_set_format_functions)(GtkIMHtml *imhtml, GtkIMHtmlButtons buttons);
static void (*p_gtk_widget_destroy)(GtkWidget *widget);
static void (*p_gtk_notebook_set_current_page)(GtkNotebook *notebook, gint page_num);
static void (*p_gtk_window_set_icon)(GtkWindow *window, GdkPixbuf *icon);
static GdkPixbuf *(*p_gdk_pixbuf_new_from_file)(const char *filename, GError **error);
static GdkPixbufFormat *(*p_gdk_pixbuf_get_file_info)(const gchar *filename, gint *width, gint *height);
static gchar **(*p_gdk_pixbuf_format_get_mime_types)(GdkPixbufFormat *format);
static gboolean info_windows_available = FALSE;

enum { INFO_ABOUT, INFO_MEDIA, INFO_FILES, INFO_AUDIO, INFO_LINKS, INFO_TABS };
static const char *const info_tab_titles[INFO_TABS] = {"Information", "Photos and Videos", "Files", "Voice and Music", "Links"};
#define INFO_LINES_MAX 200 // the newest so many of a kind
#define INFO_MEDIA_LINK "href=\"whatsmeow://"

typedef struct {
    char *key;
    PurpleAccount *account;
    char *name;
    PurpleLogType type;
    GtkWidget *window;
    GtkWidget *notebook;
    GtkWidget *texts[INFO_TABS];
    gboolean filled[INFO_TABS];
    gboolean asking; // the first tab is filled with the question only
    struct info_reading *reading[INFO_TABS]; // the logs being read for a tab, if they are
} info_window;

static GHashTable *info_windows = NULL; // of info_window, by account and conversation

// whether a line has a link to the web, given as one or as it was typed: logged as it came
static gboolean has_links(const char *html) {
    if (purple_strcasestr(html, "http") == NULL && purple_strcasestr(html, "www.") == NULL) {
        return FALSE;
    }
    char *linked = purple_markup_linkify(html);
    gboolean found = purple_strcasestr(linked, "href=\"http://") != NULL || purple_strcasestr(linked, "href=\"https://") != NULL;
    g_free(linked);
    return found;
}

// the kinds a logged line is of, a bit for each: its media link's type, written first in the
// link's text ("image/jpeg, ..."), or after a document's name ("6D.pdf, application/pdf, ...")
static int line_kinds(const char *html) {
    int kinds = 0;
    for (const char *link = strstr(html, INFO_MEDIA_LINK); link != NULL; link = strstr(link + 1, INFO_MEDIA_LINK)) {
        const char *text = strchr(link, '>');
        if (text == NULL) {
            break;
        }
        text++;
        if (g_str_has_prefix(text, "image/") || g_str_has_prefix(text, "video/")) {
            kinds |= 1 << INFO_MEDIA;
        } else if (g_str_has_prefix(text, "audio/")) {
            kinds |= 1 << INFO_AUDIO;
        } else {
            kinds |= 1 << INFO_FILES;
        }
    }
    // as upstream logs them, without the media links: a picture shown inline, a file's link
    if (strstr(html, "<img ") != NULL || strstr(html, "<IMG ") != NULL) {
        kinds |= 1 << INFO_MEDIA;
    }
    // (as a link, or bare, as libpurple logs it before Pidgin makes it one)
    for (const char *link = strstr(html, "file:/"); link != NULL; link = strstr(link + 1, "file:/")) {
        const char *end = link + strcspn(link, "\"'<> \t\r\n");
        const char *dot = NULL;
        for (const char *c = link; c < end; c++) {
            if (*c == '.') {
                dot = c + 1;
            }
        }
        char *extension = dot != NULL ? g_ascii_strdown(dot, end - dot) : g_strdup("");
        static const char *const pictured[] = {"jpg", "jpeg", "png", "gif", "webp", "heic", "mp4", "webm", "mov", "3gp", "mkv", NULL};
        static const char *const heard[] = {"ogg", "oga", "opus", "m4a", "mp3", "aac", "wav", "flac", NULL};
        if (listed(pictured, extension)) {
            kinds |= 1 << INFO_MEDIA;
        } else if (listed(heard, extension)) {
            kinds |= 1 << INFO_AUDIO;
        } else {
            kinds |= 1 << INFO_FILES;
        }
        g_free(extension);
    }
    if (has_links(html)) {
        kinds |= 1 << INFO_LINKS;
    }
    return kinds;
}

/*
 * A tab's logs are read a few at a time, from the main loop, between which the window is drawn: so
 * many take a while. Meanwhile the tab says how far the reading is.
 */
struct info_reading {
    info_window *window;
    int tab;
    GPtrArray *paths; // the conversation's logs, oldest first
    guint next; // the logs not read yet are those before it
    GString *html;
    GArray *image_ids;
    guint found;
    gboolean more; // one more than shown found: the logs have more
    guint source;
};

#define INFO_READING_SLICE 0.05 // so many seconds at a time, for the window to keep answering

static void free_reading(struct info_reading *reading) {
    if (reading->source != 0) {
        g_source_remove(reading->source);
    }
    // the images loaded so far are not shown: given back
    for (guint i = 0; i < reading->image_ids->len; i++) {
        purple_imgstore_unref_by_id(g_array_index(reading->image_ids, int, i));
    }
    g_array_free(reading->image_ids, TRUE);
    if (reading->html != NULL) {
        g_string_free(reading->html, TRUE);
    }
    g_ptr_array_free(reading->paths, TRUE);
    reading->window->reading[reading->tab] = NULL;
    g_free(reading);
}

static void show_reading(struct info_reading *reading) {
    guint total = reading->paths->len;
    guint read = total - reading->next;
    char *text = g_strdup_printf("<i>Reading the logs\xe2\x80\xa6 %u of %u (%u%%)</i>", read, total, total > 0 ? read * 100 / total : 100);
    GtkIMHtml *imhtml = (GtkIMHtml *)reading->window->texts[reading->tab];
    p_gtk_imhtml_delete(imhtml, NULL, NULL);
    p_gtk_imhtml_append_text_with_images(imhtml, text, GTK_IMHTML_NO_SCROLL, NULL);
    g_free(text);
}

// a file's size, as the media links say it (format_size in media.go)
static char *format_file_size(goffset length) {
    if (length >= 1000 * 1000 * 1000) {
        return g_strdup_printf("%.1f GB", length / 1e9);
    } else if (length >= 1000 * 1000) {
        return g_strdup_printf("%.1f MB", length / 1e6);
    } else if (length >= 1000) {
        return g_strdup_printf("%.0f kB", length / 1e3);
    }
    return g_strdup_printf("%d bytes", (int)length);
}

/*
 * A picture logged as upstream logs them, before media had links, is a bare "<img>": given a link
 * to its file after it, saying what it is, as the links logged since do (its type, size and the
 * file's), found of the file itself.
 */
static char *describe_bare_pictures(const char *html, const char *directory) {
    if (strstr(html, INFO_MEDIA_LINK) != NULL) {
        return g_strdup(html);
    }
    GString *out = g_string_new(NULL);
    const char *p = html;
    const char *img;
    while ((img = strstr(p, "<img src=")) != NULL) {
        const char *name_start = img + strlen("<img src=");
        char quote = *name_start;
        const char *name_end = (quote == '\'' || quote == '"') ? strchr(name_start + 1, quote) : NULL;
        const char *tag_end = name_end != NULL ? strchr(name_end, '>') : NULL;
        if (tag_end == NULL) {
            break;
        }
        g_string_append_len(out, p, tag_end + 1 - p);
        p = tag_end + 1;
        char *name = g_strndup(name_start + 1, name_end - name_start - 1);
        char *base = g_path_get_basename(name);
        char *path = g_build_filename(directory, base, NULL);
        GStatBuf info;
        char *uri = purple_strequal(base, name) && g_stat(path, &info) == 0 ? g_filename_to_uri(path, NULL, NULL) : NULL;
        if (uri != NULL) {
            gint width = 0, height = 0;
            GdkPixbufFormat *format = p_gdk_pixbuf_get_file_info(path, &width, &height);
            char **types = format != NULL ? p_gdk_pixbuf_format_get_mime_types(format) : NULL;
            GString *what = g_string_new(types != NULL && types[0] != NULL ? types[0] : "");
            if (width > 0 && height > 0) {
                g_string_append_printf(what, "%s%d\xc3\x97%d", what->len > 0 ? ", " : "", width, height);
            }
            char *size = format_file_size(info.st_size);
            g_string_append_printf(what, "%s%s", what->len > 0 ? ", " : "", size);
            g_free(size);
            char *escaped = g_markup_escape_text(uri, -1);
            // on a line of its own, as the links are, the caption after it on its own too
            g_string_append_printf(out, "<br><a href=\"%s\">%s</a>%s", escaped, what->str, *p != '\0' ? "<br>" : "");
            g_free(escaped);
            g_string_free(what, TRUE);
            g_strfreev(types);
            g_free(uri);
        }
        g_free(path);
        g_free(base);
        g_free(name);
    }
    g_string_append(out, p);
    return g_string_free(out, FALSE);
}

// one log, its newest line first; one line more than shown looked for, to tell whether there are more
static void read_info_log(struct info_reading *reading, const char *path) {
    GPtrArray *lines = read_log(path);
    if (lines == NULL) {
        return;
    }
    char *directory = g_path_get_dirname(path);
    char *base = g_path_get_basename(path);
    if (strlen(base) > 10) {
        base[10] = '\0'; // the date the log's name starts with
    }
    for (guint i = lines->len; i > 0 && !reading->more; i--) {
        const char *line = g_ptr_array_index(lines, i - 1);
        if (!(line_kinds(line) & (1 << reading->tab))) {
            continue;
        }
        if (reading->found == INFO_LINES_MAX) {
            reading->more = TRUE;
        } else {
            char *described = describe_bare_pictures(line, directory);
            char *shown = load_logged_images(described, directory, reading->image_ids);
            g_free(described);
            g_string_append_printf(reading->html, "%s<font size=\"2\">%s</font> %s", reading->found > 0 ? "<br>" : "", base, shown);
            g_free(shown);
            reading->found++;
        }
    }
    g_free(base);
    g_free(directory);
    g_ptr_array_free(lines, TRUE);
}

/*
 * The view of a tab just filled back at its top, once laid out: GtkIMHtml, given its size, scrolls
 * to the end if the text before, that the logs are being read, was shown to its end.
 */
static gboolean show_top(gpointer data) {
    GtkAdjustment *adjustment = ((GtkTextView *)data)->vadjustment;
    if (adjustment != NULL) {
        // as gtk_adjustment_set_value() does it
        adjustment->value = adjustment->lower;
        g_signal_emit_by_name(adjustment, "value-changed");
    }
    g_object_unref(data);
    return FALSE;
}

static gboolean read_info_logs(gpointer data) {
    struct info_reading *reading = data;
    // GLib 2.24, as bundled for Windows, has no g_get_monotonic_time
    GTimer *timer = g_timer_new();
    while (reading->next > 0 && !reading->more && g_timer_elapsed(timer, NULL) < INFO_READING_SLICE) {
        reading->next--;
        read_info_log(reading, g_ptr_array_index(reading->paths, reading->next));
    }
    g_timer_destroy(timer);
    if (reading->next > 0 && !reading->more) {
        show_reading(reading);
        return TRUE;
    }
    reading->source = 0;
    GString *html = reading->html;
    if (reading->found == 0) {
        g_string_append(html, "<i>Nothing of this kind in the logs of this conversation.</i>");
    } else if (reading->more) {
        g_string_append_printf(html, "<br><i>The newest %d only; the logs have more.</i>", INFO_LINES_MAX);
    }
    GtkIMHtml *imhtml = (GtkIMHtml *)reading->window->texts[reading->tab];
    p_gtk_imhtml_delete(imhtml, NULL, NULL);
    // at its top, the newest (see show_top)
    // not with the comments, which have the messages' IDs for the logs, and which it would show
    p_gtk_imhtml_append_text_with_images(imhtml, html->str, GTK_IMHTML_NO_SCROLL | GTK_IMHTML_NO_COMMENTS, NULL);
    // after GTK's own layout and drawing, idle callbacks of higher priorities
    g_idle_add_full(G_PRIORITY_LOW, show_top, g_object_ref(imhtml), NULL);
    // GtkIMHtml holds its own references by now
    for (guint i = 0; i < reading->image_ids->len; i++) {
        purple_imgstore_unref_by_id(g_array_index(reading->image_ids, int, i));
    }
    g_array_set_size(reading->image_ids, 0);
    free_reading(reading);
    return FALSE;
}

// Said in the first tab, which asks again when chosen once connected
static void info_not_connected(info_window *window) {
    window->filled[INFO_ABOUT] = FALSE;
    window->asking = FALSE;
    GtkIMHtml *imhtml = (GtkIMHtml *)window->texts[INFO_ABOUT];
    p_gtk_imhtml_delete(imhtml, NULL, NULL);
    p_gtk_imhtml_append_text_with_images(imhtml, "<i>The account is not connected: chosen again once it is, this asks WhatsApp.</i>", GTK_IMHTML_NO_SCROLL, NULL);
}

static void fill_info_tab(info_window *window, int tab) {
    if (tab < 0 || tab >= INFO_TABS || window->filled[tab]) {
        return;
    }
    window->filled[tab] = TRUE;
    GtkIMHtml *imhtml = (GtkIMHtml *)window->texts[tab];
    if (tab == INFO_ABOUT && !purple_account_is_connected(window->account)) {
        // no answer would come
        info_not_connected(window);
        return;
    }
    if (tab == INFO_ABOUT) {
        // the answer comes later, see gowhatsapp_pidgin_info_answer
        p_gtk_imhtml_delete(imhtml, NULL, NULL);
        p_gtk_imhtml_append_text_with_images(imhtml, "<i>Asking WhatsApp\xe2\x80\xa6</i>", GTK_IMHTML_NO_SCROLL, NULL);
        window->asking = TRUE;
        gowhatsapp_go_get_info(window->account, window->name);
        return;
    }
    GList *logs = purple_log_get_logs(window->type, window->name, window->account);
    struct info_reading *reading = g_new0(struct info_reading, 1);
    reading->window = window;
    reading->tab = tab;
    reading->paths = g_ptr_array_new_with_free_func(g_free);
    for (GList *l = logs; l != NULL; l = l->next) {
        PurpleLogCommonLoggerData *data = ((PurpleLog *)l->data)->logger_data;
        if (data != NULL && data->path != NULL && g_str_has_suffix(data->path, ".html")) {
            g_ptr_array_add(reading->paths, g_strdup(data->path));
        }
    }
    g_list_foreach(logs, (GFunc)purple_log_free, NULL);
    g_list_free(logs);
    g_ptr_array_sort(reading->paths, by_path);
    // the newest log first
    reading->next = reading->paths->len;
    reading->html = g_string_new(NULL);
    reading->image_ids = g_array_new(FALSE, FALSE, sizeof(int));
    window->reading[tab] = reading;
    show_reading(reading);
    // after the tab is drawn, which is done before idle callbacks of this priority
    reading->source = g_idle_add(read_info_logs, reading);
}

static void info_tab_switched(GtkNotebook *notebook, gpointer page, guint page_num, gpointer data) {
    fill_info_tab(data, (int)page_num);
}

static void info_window_destroyed(GtkWidget *widget, gpointer data) {
    info_window *window = data;
    if (info_windows != NULL) {
        g_hash_table_remove(info_windows, window->key);
    }
    for (int tab = 0; tab < INFO_TABS; tab++) {
        if (window->reading[tab] != NULL) {
            free_reading(window->reading[tab]);
        }
    }
    g_free(window->key);
    g_free(window->name);
    g_free(window);
}

// the picture of a person or group, as the buddy list has it, or NULL
static GdkPixbuf *info_icon(PurpleAccount *account, const char *name, gboolean is_chat) {
    char *path = NULL;
    if (is_chat) {
        PurpleChat *chat = purple_blist_find_chat(account, name);
        PurpleStoredImage *image = chat != NULL ? purple_buddy_icons_node_find_custom_icon((PurpleBlistNode *)chat) : NULL;
        if (image != NULL) {
            if (purple_imgstore_get_filename(image) != NULL) {
                path = g_build_filename(purple_buddy_icons_get_cache_dir(), purple_imgstore_get_filename(image), NULL);
            }
            purple_imgstore_unref(image);
        }
    } else {
        PurpleBuddyIcon *icon = purple_buddy_icons_find(account, name);
        if (icon != NULL) {
            path = purple_buddy_icon_get_full_path(icon);
            purple_buddy_icon_unref(icon);
        }
    }
    GdkPixbuf *pixbuf = path != NULL ? p_gdk_pixbuf_new_from_file(path, NULL) : NULL;
    g_free(path);
    return pixbuf;
}

// opened, or brought up, at the tab given
static gboolean open_info_window(PurpleAccount *account, const char *name, gboolean is_chat, const char *title, int tab) {
    if (!info_windows_available || account == NULL || name == NULL) {
        return FALSE;
    }
    if (info_windows == NULL) {
        info_windows = g_hash_table_new(g_str_hash, g_str_equal);
    }
    char *key = g_strdup_printf("%s\t%s", purple_account_get_username(account), name);
    info_window *open = g_hash_table_lookup(info_windows, key);
    if (open != NULL) {
        p_gtk_notebook_set_current_page((GtkNotebook *)open->notebook, tab);
        // at that tab already, it is not switched to
        fill_info_tab(open, tab);
        p_gtk_window_present((GtkWindow *)open->window);
        g_free(key);
        return TRUE;
    }
    info_window *window = g_new0(info_window, 1);
    window->key = key;
    window->account = account;
    window->name = g_strdup(name);
    window->type = is_chat ? PURPLE_LOG_CHAT : PURPLE_LOG_IM;
    window->window = p_gtk_window_new(GTK_WINDOW_TOPLEVEL);
    p_gtk_window_set_title((GtkWindow *)window->window, title != NULL ? title : name);
    p_gtk_window_set_default_size((GtkWindow *)window->window, 600, 600);
    GdkPixbuf *icon = info_icon(account, name, is_chat);
    if (icon != NULL) {
        p_gtk_window_set_icon((GtkWindow *)window->window, icon);
        g_object_unref(icon);
    }
    GtkWidget *notebook = p_gtk_notebook_new();
    window->notebook = notebook;
    for (int tab = 0; tab < INFO_TABS; tab++) {
        GtkWidget *text = NULL, *toolbar = NULL, *scrolled = NULL;
        GtkWidget *page = p_pidgin_create_imhtml(FALSE, &text, &toolbar, &scrolled);
        // Pidgin's helper leaves pictures out, which the tabs have
        p_gtk_imhtml_set_format_functions((GtkIMHtml *)text, GTK_IMHTML_ALL);
        p_gtk_notebook_append_page((GtkNotebook *)notebook, page, p_gtk_label_new(info_tab_titles[tab]));
        window->texts[tab] = text;
    }
    p_gtk_container_add((GtkContainer *)window->window, notebook);
    g_hash_table_insert(info_windows, window->key, window);
    g_signal_connect(window->window, "destroy", G_CALLBACK(info_window_destroyed), window);
    p_gtk_widget_show_all(window->window);
    g_signal_connect(notebook, "switch-page", G_CALLBACK(info_tab_switched), window);
    if (tab == 0) {
        fill_info_tab(window, 0);
    } else {
        // filled as it is switched to
        p_gtk_notebook_set_current_page((GtkNotebook *)notebook, tab);
    }
    return TRUE;
}

// a name as the buddy list has it
static char *info_title(PurpleAccount *account, const char *name, gboolean is_chat) {
    if (is_chat) {
        PurpleChat *chat = purple_blist_find_chat(account, name);
        return g_strdup(chat != NULL ? purple_chat_get_name(chat) : name);
    }
    PurpleBuddy *buddy = purple_find_buddy(account, name);
    return g_strdup(buddy != NULL ? purple_buddy_get_contact_alias(buddy) : name);
}

gboolean gowhatsapp_pidgin_open_info(PurpleAccount *account, const char *name) {
    gboolean is_chat = g_str_has_suffix(name, "@g.us");
    char *title = info_title(account, name, is_chat);
    gboolean opened = open_info_window(account, name, is_chat, title, INFO_ABOUT);
    g_free(title);
    return opened;
}

gboolean gowhatsapp_pidgin_info_answer(PurpleAccount *account, const char *name, const char *html) {
    char *key = g_strdup_printf("%s\t%s", purple_account_get_username(account), name);
    info_window *window = info_windows != NULL ? g_hash_table_lookup(info_windows, key) : NULL;
    g_free(key);
    if (window == NULL || !window->filled[INFO_ABOUT]) {
        // asked for by a window closed since: not shown in another
        return info_windows_available;
    }
    window->asking = FALSE;
    GtkIMHtml *imhtml = (GtkIMHtml *)window->texts[INFO_ABOUT];
    p_gtk_imhtml_delete(imhtml, NULL, NULL);
    p_gtk_imhtml_append_text_with_images(imhtml, html, GTK_IMHTML_NO_SCROLL, NULL);
    return TRUE;
}

static void blist_media_chosen(PurpleBlistNode *node, gpointer data) {
    if (PURPLE_BLIST_NODE_IS_BUDDY(node)) {
        PurpleBuddy *buddy = PURPLE_BUDDY(node);
        open_info_window(purple_buddy_get_account(buddy), purple_buddy_get_name(buddy), FALSE, purple_buddy_get_contact_alias(buddy), INFO_MEDIA);
    } else if (PURPLE_BLIST_NODE_IS_CHAT(node)) {
        PurpleChat *chat = PURPLE_CHAT(node);
        open_info_window(purple_chat_get_account(chat), g_hash_table_lookup(purple_chat_get_components(chat), "name"), TRUE, purple_chat_get_name(chat), INFO_MEDIA);
    }
}

static void blist_media_menu(PurpleBlistNode *node, GList **menu, gpointer data) {
    PurpleAccount *account = NULL;
    if (PURPLE_BLIST_NODE_IS_BUDDY(node)) {
        account = purple_buddy_get_account(PURPLE_BUDDY(node));
    } else if (PURPLE_BLIST_NODE_IS_CHAT(node)) {
        account = purple_chat_get_account(PURPLE_CHAT(node));
    }
    if (account != NULL && purple_strequal(purple_account_get_protocol_id(account), GOWHATSAPP_PRPL_ID)) {
        *menu = g_list_append(*menu, purple_menu_action_new("Media, Files and Links...", PURPLE_CALLBACK(blist_media_chosen), NULL, NULL));
    }
}

static void conversation_media_chosen(PurpleConversation *conv, gpointer data) {
    open_info_window(purple_conversation_get_account(conv), purple_conversation_get_name(conv), purple_conversation_get_type(conv) == PURPLE_CONV_TYPE_CHAT, purple_conversation_get_title(conv), INFO_MEDIA);
}

static void conversation_media_menu(PurpleConversation *conv, GList **menu, gpointer data) {
    if (is_ours(conv)) {
        *menu = g_list_append(*menu, purple_menu_action_new("Media, Files and Links...", PURPLE_CALLBACK(conversation_media_chosen), NULL, NULL));
    }
}

// an account's windows closed as it is deleted, as they keep it
static void account_destroying(PurpleAccount *account, gpointer data) {
    if (info_windows == NULL) {
        return;
    }
    GList *windows = g_hash_table_get_values(info_windows);
    for (GList *w = windows; w != NULL; w = w->next) {
        info_window *window = w->data;
        if (window->account == account) {
            // its handler takes it out of the table and frees it
            p_gtk_widget_destroy(window->window);
        }
    }
    g_list_free(windows);
}

// what was asked when the account disconnects gets no answer
static void info_signed_off(PurpleConnection *pc, gpointer data) {
    if (info_windows == NULL) {
        return;
    }
    GList *windows = g_hash_table_get_values(info_windows);
    for (GList *w = windows; w != NULL; w = w->next) {
        info_window *window = w->data;
        if (window->asking && window->account == purple_connection_get_account(pc)) {
            info_not_connected(window);
        }
    }
    g_list_free(windows);
}

static void close_info_windows(void) {
    if (info_windows == NULL) {
        return;
    }
    GList *windows = g_hash_table_get_values(info_windows);
    for (GList *w = windows; w != NULL; w = w->next) {
        // its handler takes it out of the table and frees it
        p_gtk_widget_destroy(((info_window *)w->data)->window);
    }
    g_list_free(windows);
    g_hash_table_destroy(info_windows);
    info_windows = NULL;
}

/*
 * Pidgin quitting: the windows of information are closed while libpurple still has the pictures
 * they show, which it gives up (purple_imgstore_uninit) before it unloads plug-ins; closed only
 * then, each picture's release crashed Pidgin.
 */
/*
 * The versions of an edited message, from the log: opened by its "(edited)", in a window of their
 * own. The plug-in says which lines are of the message (find_version); message_versions.c the rest.
 */
static gboolean (*p_gtk_imhtml_class_register_protocol)(const char *name, gboolean (*activate)(GtkIMHtml *imhtml, GtkIMHtmlLink *link), gboolean (*context_menu)(GtkIMHtml *imhtml, GtkIMHtmlLink *link, GtkWidget *menu));
static const char *(*p_gtk_imhtml_link_get_url)(GtkIMHtmlLink *link);
static GHashTable *versions_windows = NULL; // of versions_window, by account, chat and message

typedef struct {
    char *key;
    GtkWidget *window;
    GtkWidget *text;
} versions_window;

typedef struct {
    char *message_marker; // <!--gowhatsapp-message ID-->
    char *edit_marker;    // <!--gowhatsapp-edit ID-->
    gboolean pictured;    // the message, as sent, shows pictures: its edits are of their caption
} versions_of;

static VersionPart find_version(const LoggedLine *line, gpointer data) {
    versions_of *of = data;
    VersionPart part = {VERSION_PART_NONE, 0, G_MAXSIZE};
    const char *edit = strstr(line->html, of->edit_marker);
    if (edit != NULL) {
        // "<!--gowhatsapp-text-->new text<!--gowhatsapp-edit ID-->"
        const char *text = NULL;
        for (const char *t = strstr(line->html, GOWHATSAPP_TEXT_MARKER); t != NULL && t < edit; t = strstr(t + 1, GOWHATSAPP_TEXT_MARKER)) {
            text = t;
        }
        if (text != NULL) {
            // the message is never logged again after the notice: an empty text is a caption taken out
            const char *start = text + strlen(GOWHATSAPP_TEXT_MARKER);
            part.kind = of->pictured ? VERSION_PART_CAPTION_EDIT : VERSION_PART_EDIT;
            part.start = start - line->html;
            part.end = edit - line->html;
        }
        return part;
    }
    const char *message = strstr(line->html, of->message_marker);
    if (message != NULL) {
        // the message's own text: after its header, as logged
        const char *body = strstr(line->html, LOG_HEADER_END);
        body = body != NULL && body < message ? body + strlen(LOG_HEADER_END) : line->html;
        // a reply's own text, after the quote (which links to the message quoted), from the word
        // joiner that starts it, as edits have it; not a joiner in a message's own text
        const char *joiner = strstr(body, "\xe2\x81\xa0");
        const char *quote = strstr(body, "href=\"gowhatsapp-message://");
        if (joiner != NULL && joiner < message && quote != NULL && quote < joiner) {
            body = joiner + strlen("\xe2\x81\xa0");
        }
        part.kind = VERSION_PART_MESSAGE;
        part.start = body - line->html;
        part.end = message - line->html;
        // any part of it: a picture's caption is logged apart from the picture
        const char *picture = strstr(body, "<img ");
        of->pictured = of->pictured || (picture != NULL && picture < message);
    }
    return part;
}

// The lines of the conversation's logs naming the message, oldest first, with their times and pictures
static GPtrArray *lines_of_message(PurpleAccount *account, const char *name, gboolean is_chat, const char *id) {
    GPtrArray *lines = g_ptr_array_new_with_free_func((GDestroyNotify)logged_line_free);
    GList *logs = purple_log_get_logs(is_chat ? PURPLE_LOG_CHAT : PURPLE_LOG_IM, name, account);
    GPtrArray *paths = g_ptr_array_new_with_free_func(g_free);
    for (GList *l = logs; l != NULL; l = l->next) {
        PurpleLogCommonLoggerData *data = ((PurpleLog *)l->data)->logger_data;
        if (data != NULL && data->path != NULL && g_str_has_suffix(data->path, ".html")) {
            g_ptr_array_add(paths, g_strdup(data->path));
        }
    }
    g_list_foreach(logs, (GFunc)purple_log_free, NULL);
    g_list_free(logs);
    g_ptr_array_sort(paths, by_path);
    for (guint p = 0; p < paths->len; p++) {
        const char *path = g_ptr_array_index(paths, p);
        GPtrArray *logged = read_log(path);
        char *directory = g_path_get_dirname(path);
        guint after_last = logged != NULL ? logged->len : 0;
        while (after_last > 0 && strstr(g_ptr_array_index(logged, after_last - 1), id) == NULL) {
            after_last--;
        }
        time_t latest = 0;
        for (guint i = 0; i < after_last; i++) {
            const char *html = g_ptr_array_index(logged, i);
            // of the lines between too, which tell the day
            time_t when = gowhatsapp_logged_time_in_turn(path, html, &latest);
            if (strstr(html, id) == NULL) {
                continue;
            }
            LoggedLine *line = g_new0(LoggedLine, 1);
            line->when = when;
            line->imageIds = g_array_new(FALSE, FALSE, sizeof(int));
            line->html = load_logged_images(html, directory, line->imageIds);
            g_ptr_array_add(lines, line);
        }
        g_free(directory);
        if (logged != NULL) {
            g_ptr_array_free(logged, TRUE);
        }
    }
    g_ptr_array_free(paths, TRUE);
    return lines;
}

static void versions_window_destroyed(GtkWidget *widget, gpointer data) {
    versions_window *window = data;
    if (versions_windows != NULL) {
        g_hash_table_remove(versions_windows, window->key);
    }
    g_free(window->key);
    g_free(window);
}

// By time, those of a time in the order logged (g_ptr_array_sort is stable)
static gint by_time(gconstpointer a, gconstpointer b) {
    time_t first = (*(LoggedLine *const *)a)->when, second = (*(LoggedLine *const *)b)->when;
    return first < second ? -1 : first > second;
}

static void open_versions_window(PurpleAccount *account, const char *name, const char *id) {
    gboolean is_chat = g_str_has_suffix(name, "@g.us");
    versions_of of = {
        g_strconcat(GOWHATSAPP_LOG_MARKER_START, id, GOWHATSAPP_LOG_MARKER_END, NULL),
        g_strconcat(GOWHATSAPP_EDIT_MARKER_START, id, GOWHATSAPP_LOG_MARKER_END, NULL),
    };
    GPtrArray *lines = lines_of_message(account, name, is_chat, id);
    // a picture accepted late is logged after its caption's edits, with the time it was sent
    g_ptr_array_sort(lines, by_time);
    GPtrArray *versions = pickMessageVersions(lines, find_version, &of);
    g_ptr_array_free(lines, TRUE);
    g_free(of.message_marker);
    g_free(of.edit_marker);
    // opened again: written anew, as the log has it now, and brought up
    if (versions_windows == NULL) {
        versions_windows = g_hash_table_new(g_str_hash, g_str_equal);
    }
    char *key = g_strdup_printf("%s\t%s\t%s", purple_account_get_username(account), name, id);
    versions_window *open = g_hash_table_lookup(versions_windows, key);
    if (open == NULL) {
        open = g_new0(versions_window, 1);
        open->key = key;
        open->window = p_gtk_window_new(GTK_WINDOW_TOPLEVEL);
        char *chat_title = info_title(account, name, is_chat);
        char *title = g_strdup_printf("Versions of a message in %s", chat_title);
        p_gtk_window_set_title((GtkWindow *)open->window, title);
        g_free(title);
        g_free(chat_title);
        p_gtk_window_set_default_size((GtkWindow *)open->window, 500, 400);
        GdkPixbuf *icon = info_icon(account, name, is_chat);
        if (icon != NULL) {
            p_gtk_window_set_icon((GtkWindow *)open->window, icon);
            g_object_unref(icon);
        }
        GtkWidget *toolbar = NULL, *scrolled = NULL;
        GtkWidget *page = p_pidgin_create_imhtml(FALSE, &open->text, &toolbar, &scrolled);
        p_gtk_imhtml_set_format_functions((GtkIMHtml *)open->text, GTK_IMHTML_ALL);
        p_gtk_container_add((GtkContainer *)open->window, page);
        g_hash_table_insert(versions_windows, open->key, open);
        g_signal_connect(open->window, "destroy", G_CALLBACK(versions_window_destroyed), open);
        p_gtk_widget_show_all(open->window);
    } else {
        g_free(key);
        p_gtk_imhtml_delete((GtkIMHtml *)open->text, NULL, NULL);
        p_gtk_window_present((GtkWindow *)open->window);
    }
    GtkWidget *text = open->text;
    // the changes marked as an edit in the conversation marks them
    char *removed_color = tint_background(text, 0xFFFF, 0, 0);
    char *added_color = tint_background(text, 0, 0xC0C0, 0);
    char *html = formatMessageVersions(versions, removed_color, added_color);
    p_gtk_imhtml_append_text_with_images((GtkIMHtml *)text, html, GTK_IMHTML_NO_SCROLL, NULL);
    // the pictures are the window's by now
    g_ptr_array_free(versions, TRUE);
    g_free(html);
    g_free(added_color);
    g_free(removed_color);
}

static gboolean versions_link_clicked(GtkIMHtml *imhtml, GtkIMHtmlLink *link) {
    const char *url = p_gtk_imhtml_link_get_url(link);
    if (url == NULL || !g_str_has_prefix(url, VERSIONS_LINK_SCHEME)) {
        return FALSE;
    }
    gchar **parts = g_strsplit(url + strlen(VERSIONS_LINK_SCHEME), "/", 3);
    if (g_strv_length(parts) == 3) {
        char *username = g_uri_unescape_string(parts[0], NULL);
        char *name = g_uri_unescape_string(parts[1], NULL);
        char *id = g_uri_unescape_string(parts[2], NULL);
        PurpleAccount *account = username != NULL ? purple_accounts_find(username, GOWHATSAPP_PRPL_ID) : NULL;
        if (account != NULL && name != NULL && id != NULL) {
            open_versions_window(account, name, id);
        }
        g_free(id);
        g_free(name);
        g_free(username);
    }
    g_strfreev(parts);
    return TRUE;
}

static void close_versions_windows(void) {
    if (versions_windows == NULL) {
        return;
    }
    GList *windows = g_hash_table_get_values(versions_windows);
    for (GList *w = windows; w != NULL; w = w->next) {
        // its handler takes it out of the table and frees it
        p_gtk_widget_destroy(((versions_window *)w->data)->window);
    }
    g_list_free(windows);
    g_hash_table_destroy(versions_windows);
    versions_windows = NULL;
}

static void core_quitting(gpointer data) {
    close_info_windows();
    close_versions_windows();
}

static gboolean connect_signals(gpointer plugin) {
    connect_source = 0;
    if (info_windows_available) {
        purple_signal_connect(purple_get_core(), "quitting", plugin, PURPLE_CALLBACK(core_quitting), NULL);
    }
    void *handle = p_pidgin_conversations_get_handle();
    purple_signal_connect(purple_conversations_get_handle(), "writing-im-msg", plugin, PURPLE_CALLBACK(writing_message), NULL);
    purple_signal_connect(purple_conversations_get_handle(), "writing-chat-msg", plugin, PURPLE_CALLBACK(writing_message), NULL);
    purple_signal_connect(handle, "displaying-im-msg", plugin, PURPLE_CALLBACK(displaying_message), NULL);
    purple_signal_connect(handle, "displaying-chat-msg", plugin, PURPLE_CALLBACK(displaying_message), NULL);
    purple_signal_connect(handle, "displayed-im-msg", plugin, PURPLE_CALLBACK(displayed_message), NULL);
    purple_signal_connect(handle, "displayed-chat-msg", plugin, PURPLE_CALLBACK(displayed_message), NULL);
    purple_signal_connect(purple_conversations_get_handle(), "conversation-created", plugin, PURPLE_CALLBACK(conversation_created), NULL);
    // around Pidgin's writing, its trims within (see trimming)
    purple_signal_connect_priority(handle, "displaying-im-msg", plugin, PURPLE_CALLBACK(pidgin_writing), NULL, PURPLE_SIGNAL_PRIORITY_HIGHEST);
    purple_signal_connect_priority(handle, "displaying-chat-msg", plugin, PURPLE_CALLBACK(pidgin_writing), NULL, PURPLE_SIGNAL_PRIORITY_HIGHEST);
    purple_signal_connect_priority(handle, "displayed-im-msg", plugin, PURPLE_CALLBACK(pidgin_wrote), NULL, PURPLE_SIGNAL_PRIORITY_LOWEST);
    purple_signal_connect_priority(handle, "displayed-chat-msg", plugin, PURPLE_CALLBACK(pidgin_wrote), NULL, PURPLE_SIGNAL_PRIORITY_LOWEST);
    if (info_windows_available) {
        purple_signal_connect(purple_blist_get_handle(), "blist-node-extended-menu", plugin, PURPLE_CALLBACK(blist_media_menu), NULL);
        // libpurple's, as it emits it (purple_conversation_get_extended_menu), not Pidgin's
        purple_signal_connect(purple_conversations_get_handle(), "conversation-extended-menu", plugin, PURPLE_CALLBACK(conversation_media_menu), NULL);
        purple_signal_connect(purple_accounts_get_handle(), "account-destroying", plugin, PURPLE_CALLBACK(account_destroying), NULL);
        purple_signal_connect(purple_connections_get_handle(), "signed-off", plugin, PURPLE_CALLBACK(info_signed_off), NULL);
    }
    popup_signal = g_signal_lookup("populate-popup", p_gtk_text_view_get_type());
    popup_hook = popup_signal ? g_signal_add_emission_hook(popup_signal, 0, populating_popup, NULL, NULL) : 0;
    connect_seen(plugin);
    return FALSE;
}

void gowhatsapp_pidgin_edit_init(PurplePlugin *plugin) {
    if (!purple_strequal(purple_core_get_ui(), "gtk-gaim")) {
        return;
    }
    GModule *self = g_module_open(NULL, 0);
    if (self == NULL) {
        return;
    }
    ui_available =
        LOOK_UP(self, pidgin_conversations_get_handle) &&
        LOOK_UP(self, pidgin_conv_window_get_active_conversation) &&
        LOOK_UP(self, gtk_text_view_get_type) &&
        LOOK_UP(self, gtk_text_buffer_get_mark) &&
        LOOK_UP(self, gtk_text_buffer_create_mark) &&
        LOOK_UP(self, gtk_text_buffer_move_mark) &&
        LOOK_UP(self, gtk_text_buffer_delete_mark) &&
        LOOK_UP(self, gtk_text_buffer_get_iter_at_mark) &&
        LOOK_UP(self, gtk_text_buffer_get_end_iter) &&
        LOOK_UP(self, gtk_text_buffer_get_text) &&
        LOOK_UP(self, gtk_text_buffer_set_text) &&
        LOOK_UP(self, gtk_text_iter_compare) &&
        LOOK_UP(self, gtk_text_iter_get_char) &&
        LOOK_UP(self, gtk_text_iter_forward_char) &&
        LOOK_UP(self, gtk_text_iter_backward_char) &&
        LOOK_UP(self, gtk_text_iter_get_marks) &&
        LOOK_UP(self, gtk_text_iter_forward_search) &&
        LOOK_UP(self, gtk_text_mark_get_name) &&
        LOOK_UP(self, gtk_text_view_window_to_buffer_coords) &&
        LOOK_UP(self, gtk_text_view_get_iter_at_location) &&
        LOOK_UP(self, gtk_text_view_get_iter_at_position) &&
        LOOK_UP(self, gtk_widget_get_pointer) &&
        LOOK_UP(self, gtk_widget_modify_base) &&
        LOOK_UP(self, gtk_widget_grab_focus) &&
        LOOK_UP(self, gtk_widget_show_all) &&
        LOOK_UP(self, gtk_separator_menu_item_new) &&
        LOOK_UP(self, gtk_menu_item_new_with_mnemonic) &&
        LOOK_UP(self, gtk_menu_item_new_with_label) &&
        LOOK_UP(self, gtk_menu_shell_append) &&
        LOOK_UP(self, gtk_menu_new) &&
        LOOK_UP(self, gtk_menu_item_set_submenu) &&
        LOOK_UP(self, gtk_widget_set_sensitive) &&
        LOOK_UP(self, gtk_text_buffer_get_char_count) &&
        LOOK_UP(self, gtk_imhtml_delete) &&
        LOOK_UP(self, gtk_imhtml_get_text) &&
        LOOK_UP(self, gtk_imhtml_insert_html_at_iter) &&
        LOOK_UP(self, gtk_imhtml_append_text_with_images) &&
        LOOK_UP(self, gtk_imhtml_get_markup) &&
        LOOK_UP(self, gtk_menu_new) &&
        LOOK_UP(self, gtk_menu_item_set_submenu) &&
        LOOK_UP(self, gtk_text_buffer_get_tag_table) &&
        LOOK_UP(self, gtk_text_tag_table_lookup) &&
        LOOK_UP(self, gtk_text_buffer_create_tag) &&
        LOOK_UP(self, gtk_text_buffer_apply_tag) &&
        LOOK_UP(self, gtk_text_buffer_get_iter_at_offset) &&
        LOOK_UP(self, gtk_text_iter_get_offset) &&
        LOOK_UP(self, gtk_text_iter_get_tags) &&
        LOOK_UP(self, gtk_widget_set_has_tooltip) &&
        LOOK_UP(self, gtk_imhtml_scroll_to_end) &&
        LOOK_UP(self, gtk_tooltip_set_text) &&
        LOOK_UP(self, gtk_text_buffer_apply_tag_by_name) &&
        LOOK_UP(self, gtk_text_buffer_get_line_count) &&
        LOOK_UP(self, gtk_text_buffer_get_iter_at_line) &&
        LOOK_UP(self, gtk_text_view_scroll_to_mark);
    cancel_by_default = ui_available &&
        LOOK_UP(self, gtk_window_list_toplevels) &&
        LOOK_UP(self, gtk_window_get_role) &&
        LOOK_UP(self, gtk_dialog_get_action_area) &&
        LOOK_UP(self, gtk_container_get_children) &&
        LOOK_UP(self, gtk_widget_grab_default);
    info_windows_available = ui_available &&
        LOOK_UP(self, gtk_window_new) &&
        LOOK_UP(self, gtk_notebook_new) &&
        LOOK_UP(self, gtk_notebook_append_page) &&
        LOOK_UP(self, gtk_label_new) &&
        LOOK_UP(self, gtk_container_add) &&
        LOOK_UP(self, gtk_window_present) &&
        LOOK_UP(self, gtk_window_set_title) &&
        LOOK_UP(self, gtk_window_set_default_size) &&
        LOOK_UP(self, pidgin_create_imhtml) &&
        LOOK_UP(self, gtk_imhtml_set_format_functions) &&
        LOOK_UP(self, gtk_widget_destroy) &&
        LOOK_UP(self, gtk_notebook_set_current_page) &&
        LOOK_UP(self, gtk_window_set_icon) &&
        LOOK_UP(self, gdk_pixbuf_new_from_file) &&
        LOOK_UP(self, gdk_pixbuf_get_file_info) &&
        LOOK_UP(self, gdk_pixbuf_format_get_mime_types);
    versions_links = info_windows_available &&
        LOOK_UP(self, gtk_imhtml_class_register_protocol) &&
        LOOK_UP(self, gtk_imhtml_link_get_url) &&
        p_gtk_imhtml_class_register_protocol(VERSIONS_LINK_SCHEME, versions_link_clicked, NULL);
    chooser_available = ui_available &&
        LOOK_UP(self, gtk_dialog_new_with_buttons) &&
        LOOK_UP(self, gtk_dialog_set_default_response) &&
        LOOK_UP(self, gtk_dialog_response) &&
        LOOK_UP(self, gtk_dialog_get_content_area) &&
        LOOK_UP(self, gtk_window_set_default_size) &&
        LOOK_UP(self, gtk_list_store_new) &&
        LOOK_UP(self, gtk_list_store_append) &&
        LOOK_UP(self, gtk_list_store_set) &&
        LOOK_UP(self, gtk_tree_model_filter_new) &&
        LOOK_UP(self, gtk_tree_model_filter_set_visible_func) &&
        LOOK_UP(self, gtk_tree_model_filter_refilter) &&
        LOOK_UP(self, gtk_tree_model_filter_convert_iter_to_child_iter) &&
        LOOK_UP(self, gtk_tree_model_get) &&
        LOOK_UP(self, gtk_tree_model_get_iter_first) &&
        LOOK_UP(self, gtk_tree_model_iter_next) &&
        LOOK_UP(self, gtk_tree_model_get_iter_from_string) &&
        LOOK_UP(self, gtk_tree_view_new_with_model) &&
        LOOK_UP(self, gtk_tree_view_set_headers_visible) &&
        LOOK_UP(self, gtk_tree_view_append_column) &&
        LOOK_UP(self, gtk_tree_view_column_new_with_attributes) &&
        LOOK_UP(self, gtk_tree_view_get_selection) &&
        LOOK_UP(self, gtk_tree_selection_select_iter) &&
        LOOK_UP(self, gtk_tree_selection_get_selected) &&
        LOOK_UP(self, gtk_cell_renderer_toggle_new) &&
        LOOK_UP(self, gtk_cell_renderer_text_new) &&
        LOOK_UP(self, gtk_entry_new) &&
        LOOK_UP(self, gtk_entry_set_activates_default) &&
        LOOK_UP(self, gtk_entry_get_text) &&
        LOOK_UP(self, gtk_scrolled_window_new) &&
        LOOK_UP(self, gtk_scrolled_window_set_policy) &&
        LOOK_UP(self, gtk_container_add) &&
        LOOK_UP(self, gtk_box_pack_start) &&
        LOOK_UP(self, gtk_label_new) &&
        LOOK_UP(self, gtk_widget_destroy);
    picker_available = chooser_available &&
        LOOK_UP(self, gtk_tree_model_get_path) &&
        LOOK_UP(self, gtk_tree_model_get_iter) &&
        LOOK_UP(self, gtk_tree_path_prev) &&
        LOOK_UP(self, gtk_tree_path_free) &&
        LOOK_UP(self, gtk_tree_view_scroll_to_cell) &&
        LOOK_UP(self, gtk_tree_view_set_model) &&
        LOOK_UP(self, gtk_list_store_clear) &&
        LOOK_UP(self, gtk_entry_set_text) &&
        LOOK_UP(self, gtk_editable_select_region);
    if (!LOOK_UP(self, gtk_label_set_line_wrap)) {
        p_gtk_label_set_line_wrap = NULL;
    }
    if (!LOOK_UP(self, gtk_tree_view_columns_autosize)) {
        p_gtk_tree_view_columns_autosize = NULL;
    }
    if (!LOOK_UP(self, gtk_tree_view_set_tooltip_column)) {
        p_gtk_tree_view_set_tooltip_column = NULL;
    }
    chooser_icons = chooser_available &&
        LOOK_UP(self, pidgin_create_prpl_icon) &&
        LOOK_UP(self, gdk_pixbuf_get_type) &&
        LOOK_UP(self, gtk_cell_renderer_pixbuf_new);
    if (!LOOK_UP(self, gtk_entry_im_context_filter_keypress)) {
        p_gtk_entry_im_context_filter_keypress = NULL;
    }
    seen_available = ui_available &&
        LOOK_UP(self, pidgin_conv_window_get_active_conversation) &&
        LOOK_UP(self, gtk_window_is_active) &&
        LOOK_UP(self, gdk_window_get_state) &&
        LOOK_UP(self, gtk_text_view_get_visible_rect) &&
        LOOK_UP(self, gtk_widget_get_type);
    // apart: without them, only polls are not shown as widgets
    widgets_available = LOOK_UP(self, gtk_text_buffer_create_child_anchor) && LOOK_UP(self, gtk_text_view_add_child_at_anchor);
    g_module_close(self);
    if (!ui_available) {
        purple_debug_warning(GOWHATSAPP_NAME, "Pidgin's functions not found, edits are shown as notices.\n");
        return;
    }
    connect_source = g_idle_add(connect_signals, plugin);
}

void gowhatsapp_pidgin_edit_uninit(void) {
    // the signals are disconnected with the plug-in's others
    if (connect_source) {
        g_source_remove(connect_source);
        connect_source = 0;
    }
    if (popup_hook) {
        g_signal_remove_emission_hook(popup_signal, popup_hook);
        popup_hook = 0;
    }
    gowhatsapp_pidgin_writing_message(NULL);
    if (info_windows_available) {
        close_info_windows();
        close_versions_windows();
    }
    if (versions_links) {
        p_gtk_imhtml_class_register_protocol(VERSIONS_LINK_SCHEME, NULL, NULL);
        versions_links = FALSE;
    }
    info_windows_available = FALSE;
    if (seen_available) {
        disconnect_seen();
    }
    seen_available = FALSE;
    ui_available = FALSE;
    cancel_by_default = FALSE;
}

// the label as shown is its markup, with any details on a line of their own, in grey
// and what the search looks in: the label and its details, shown or not
// and what the row's tooltip shows (markup), if anything
enum { COLUMN_LABEL, COLUMN_INDEX, COLUMN_TICKED, COLUMN_MARKUP, COLUMN_ICON, COLUMN_SEARCHED, COLUMN_TOOLTIP };

// the row of what was typed, picking one: its index
#define TYPED_INDEX -2
// the button taking what was typed as it is, whatever is picked in the list
#define RESPONSE_TYPED 1
// a row not matching what is searched (see list_rank)
#define RANK_NONE 7
// picking one, the most rows shown, and the row saying there are more
#define PICKER_ROWS_MAX 600
#define MORE_INDEX -3

typedef struct {
    GtkListStore *store;
    GtkTreeModel *filter;
    GtkTreeModel *shown;                   // what the view shows: the filter, or, picking one, it sorted (see list_rank)
    GtkWidget *dialog;
    GtkWidget *view;
    GtkWidget *entry;
    gchar *needle;
    guint count;
    char **searched;                       // each row's label and details, case-folded, by index
    int *ranks;                            // how well each row matches what is searched (see list_rank), by index
    char **labels;                         // picking one, each row's label, markup and tooltip, by index: the list
    char **markups;                        // shown is filled anew from them as the search changes (see list_fill)
    char **tooltips;
    gowhatsapp_chosen_func chosen;
    gowhatsapp_chosen_one_func chosen_one; // picking one: no ticks
    GtkCellRenderer *text;                 // of the labels, wrapped to the list's width
    int wrap_width;                        // as it is, or is to be
    guint wrap_source;                     // wrapping anew, once its size is settled
    char *typed_format;                    // picking one, the label of the row of what was typed ("%s"), if any
    gpointer data;
    GDestroyNotify destroy;
} list_chooser;

static gboolean list_item_visible(GtkTreeModel *model, GtkTreeIter *iter, gpointer data) {
    list_chooser *chooser = data;
    int index = -1;
    p_gtk_tree_model_get(model, iter, COLUMN_INDEX, &index, -1);
    if (index == TYPED_INDEX) {
        // there once something is typed
        return chooser->needle != NULL && *chooser->needle != '\0';
    }
    if (chooser->needle == NULL || *chooser->needle == '\0') {
        return TRUE;
    }
    // the details too: a group is found by a member's name, an emoji by its keywords
    return index >= 0 && (guint)index < chooser->count && chooser->ranks[index] < RANK_NONE;
}

/*
 * The labels wrapped to the list's width, as the window is sized: not as it is being sized, which
 * would size it again (GtkIMHtml's pictures did so endlessly), but once it is
 */
static gboolean list_wrap(gpointer data) {
    list_chooser *chooser = data;
    chooser->wrap_source = 0;
    g_object_set(chooser->text, "wrap-width", chooser->wrap_width, NULL);
    // the rows' heights measured anew
    p_gtk_tree_view_columns_autosize((GtkTreeView *)chooser->view);
    return FALSE;
}

static void list_resized(GtkWidget *scrolled, GtkAllocation *allocation, gpointer data) {
    list_chooser *chooser = data;
    // less the scroll bar and the other columns (ticks, icons), roughly
    int width = MAX(allocation->width - 64, 100);
    if (width != chooser->wrap_width) {
        chooser->wrap_width = width;
        if (chooser->wrap_source == 0) {
            chooser->wrap_source = g_idle_add(list_wrap, chooser);
        }
    }
}

/*
 * How well a row matches what is searched: a word of its label (an emoji's name) being it, then a
 * word of the label starting with it, then the label having it, then its details (keywords) the
 * same way; what was typed first of all
 */
// the character before at, not before the start of the text, is none of a word's
static gboolean word_starts(const char *text, const char *at) {
    const char *before = at > text ? g_utf8_find_prev_char(text, at) : NULL;
    return before == NULL || !g_unichar_isalnum(g_utf8_get_char(before));
}

static int list_rank(const char *searched, const char *needle) {
    if (searched == NULL || needle == NULL || *needle == '\0') {
        return 0;
    }
    int rank = RANK_NONE;
    const char *newline = strchr(searched, '\n');
    // the label past the emoji and the spaces after it, then the details
    const char *name = searched;
    while (*name != '\0' && *name != '\n' && !g_unichar_isalnum(g_utf8_get_char(name))) {
        name = g_utf8_next_char(name);
    }
    for (const char *at = strstr(searched, needle); at != NULL && rank > 0; at = strstr(at + 1, needle)) {
        gboolean in_details = newline != NULL && at > newline;
        if (!in_details && at < name) {
            // in the emoji itself, before its name: as good as it gets
            rank = 0;
            break;
        }
        const char *text = in_details ? newline + 1 : name;
        // a word of its own, a word's start, inside a word
        gboolean starts = at == text || word_starts(text, at);
        const char *after = at + strlen(needle);
        gboolean ends = *after == '\0' || !g_unichar_isalnum(g_utf8_get_char(after));
        int here = (in_details ? 3 : 0) + (starts && ends ? 0 : starts ? 1 : 2);
        rank = MIN(rank, here);
    }
    return rank;
}

// best first, else as listed
static gint list_compare_indices(gconstpointer a, gconstpointer b, gpointer data) {
    list_chooser *chooser = data;
    int index_a = *(const int *)a, index_b = *(const int *)b;
    int rank_a = chooser->ranks[index_a], rank_b = chooser->ranks[index_b];
    return rank_a != rank_b ? rank_a - rank_b : index_a - index_b;
}

/*
 * Picking one, the list shown filled anew: what was typed first, then what is found, best first,
 * PICKER_ROWS_MAX at most. Filled while the view does not show it, as a filter's and a sorting's
 * models, inserting and taking out thousands of rows one by one, lagged seconds behind the typing.
 */
static void list_fill(list_chooser *chooser, const char *typed) {
    GArray *found = g_array_sized_new(FALSE, FALSE, sizeof(int), chooser->count);
    for (guint i = 0; i < chooser->count; i++) {
        if (chooser->ranks[i] < RANK_NONE) {
            int index = (int)i;
            g_array_append_val(found, index);
        }
    }
    g_array_sort_with_data(found, list_compare_indices, chooser);
    GtkTreeModel *model = (GtkTreeModel *)chooser->store;
    g_object_ref(model);
    p_gtk_tree_view_set_model((GtkTreeView *)chooser->view, NULL);
    p_gtk_list_store_clear(chooser->store);
    GtkTreeIter iter;
    char *trimmed = g_strstrip(g_strdup(typed));
    if (chooser->typed_format != NULL && *trimmed != '\0') {
        // the first row says what was typed, to be picked as it is
        char *escaped = g_markup_escape_text(trimmed, -1);
        char *markup = g_strdup_printf(chooser->typed_format, escaped);
        p_gtk_list_store_append(chooser->store, &iter);
        p_gtk_list_store_set(chooser->store, &iter, COLUMN_LABEL, trimmed, COLUMN_INDEX, TYPED_INDEX, COLUMN_TICKED, FALSE, COLUMN_MARKUP, markup, -1);
        g_free(markup);
        g_free(escaped);
    }
    g_free(trimmed);
    for (guint n = 0; n < found->len && n < PICKER_ROWS_MAX; n++) {
        int index = g_array_index(found, int, n);
        p_gtk_list_store_append(chooser->store, &iter);
        p_gtk_list_store_set(chooser->store, &iter, COLUMN_LABEL, chooser->labels[index], COLUMN_INDEX, index, COLUMN_TICKED, FALSE,
            COLUMN_MARKUP, chooser->markups[index], COLUMN_TOOLTIP, chooser->tooltips[index], -1);
    }
    if (found->len > PICKER_ROWS_MAX) {
        char *more = g_strdup_printf("<i>\xe2\x80\xa6 and %u more: type to find them</i>", found->len - PICKER_ROWS_MAX);
        p_gtk_list_store_append(chooser->store, &iter);
        p_gtk_list_store_set(chooser->store, &iter, COLUMN_LABEL, "", COLUMN_INDEX, MORE_INDEX, COLUMN_TICKED, FALSE, COLUMN_MARKUP, more, -1);
        g_free(more);
    }
    p_gtk_tree_view_set_model((GtkTreeView *)chooser->view, model);
    g_object_unref(model);
    g_array_free(found, TRUE);
}

static void list_select(list_chooser *chooser, GtkTreeIter *shown) {
    p_gtk_tree_selection_select_iter(p_gtk_tree_view_get_selection((GtkTreeView *)chooser->view), shown);
    if (picker_available) {
        GtkTreePath *path = p_gtk_tree_model_get_path(chooser->shown, shown);
        p_gtk_tree_view_scroll_to_cell((GtkTreeView *)chooser->view, path, NULL, FALSE, 0, 0);
        p_gtk_tree_path_free(path);
    }
}

static void list_search_changed(GtkEditable *editable, gpointer data) {
    list_chooser *chooser = data;
    const char *typed = p_gtk_entry_get_text((GtkEntry *)chooser->entry);
    g_free(chooser->needle);
    chooser->needle = g_utf8_casefold(typed, -1);
    // each row's rank, once, for the filter and the sorting
    for (guint i = 0; i < chooser->count; i++) {
        chooser->ranks[i] = list_rank(chooser->searched[i], chooser->needle);
    }
    GtkTreeIter first;
    if (chooser->chosen_one != NULL) {
        list_fill(chooser, typed);
    } else {
        p_gtk_tree_model_filter_refilter((GtkTreeModelFilter *)chooser->filter);
    }
    // the first of what is left is what Enter takes: what was found, else what was typed
    if (p_gtk_tree_model_get_iter_first(chooser->shown, &first)) {
        GtkTreeIter found = first;
        int index = -1;
        p_gtk_tree_model_get(chooser->shown, &first, COLUMN_INDEX, &index, -1);
        if (index != TYPED_INDEX || !p_gtk_tree_model_iter_next(chooser->shown, &found)) {
            found = first;
        }
        if (picker_available) {
            /* from the top, the row of what was typed in sight above what was found, the second
             * row: selected only, as a tree view keeps one scroll asked for, the last */
            GtkTreePath *top = p_gtk_tree_model_get_path(chooser->shown, &first);
            p_gtk_tree_view_scroll_to_cell((GtkTreeView *)chooser->view, top, NULL, TRUE, 0, 0);
            p_gtk_tree_path_free(top);
            p_gtk_tree_selection_select_iter(p_gtk_tree_view_get_selection((GtkTreeView *)chooser->view), &found);
        } else {
            list_select(chooser, &found);
        }
    }
}

/*
 * Up and Down in the field of the search move in the list as narrowed down, what is typed staying
 * where it is, as Enter there takes what is picked; Ctrl+Enter takes what was typed.
 */
static gboolean list_search_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    list_chooser *chooser = data;
    if (chooser->typed_format != NULL && (event->keyval == GDK_Return || event->keyval == GDK_KP_Enter) && (event->state & GDK_CONTROL_MASK)) {
        p_gtk_dialog_response((GtkDialog *)chooser->dialog, RESPONSE_TYPED);
        return TRUE;
    }
    gboolean up = event->keyval == GDK_Up || event->keyval == GDK_KP_Up;
    gboolean down = event->keyval == GDK_Down || event->keyval == GDK_KP_Down;
    if (!picker_available || (!up && !down) || (event->state & (GDK_SHIFT_MASK | GDK_CONTROL_MASK | GDK_MOD1_MASK))) {
        return FALSE;
    }
    // an input method choosing among its candidates by them keeps them
    if (p_gtk_entry_im_context_filter_keypress != NULL && p_gtk_entry_im_context_filter_keypress((GtkEntry *)widget, event)) {
        return TRUE;
    }
    GtkTreeModel *model = NULL;
    GtkTreeIter shown;
    if (!p_gtk_tree_selection_get_selected(p_gtk_tree_view_get_selection((GtkTreeView *)chooser->view), &model, &shown)) {
        if (p_gtk_tree_model_get_iter_first(chooser->shown, &shown)) {
            list_select(chooser, &shown);
        }
        return TRUE;
    }
    if (down) {
        if (p_gtk_tree_model_iter_next(chooser->shown, &shown)) {
            list_select(chooser, &shown);
        }
    } else {
        GtkTreePath *path = p_gtk_tree_model_get_path(chooser->shown, &shown);
        if (p_gtk_tree_path_prev(path) && p_gtk_tree_model_get_iter(chooser->shown, &shown, path)) {
            list_select(chooser, &shown);
        }
        p_gtk_tree_path_free(path);
    }
    return TRUE;
}

static void list_item_activated(GtkTreeView *view, GtkTreePath *path, GtkTreeViewColumn *column, gpointer dialog) {
    p_gtk_dialog_response((GtkDialog *)dialog, GTK_RESPONSE_OK);
}

// the path is of the list as narrowed down; the tick goes into the whole one
static void list_item_toggled(GtkCellRendererToggle *cell, gchar *path, gpointer data) {
    list_chooser *chooser = data;
    GtkTreeIter shown, item;
    gboolean ticked = FALSE;
    if (!p_gtk_tree_model_get_iter_from_string(chooser->filter, &shown, path)) {
        return;
    }
    p_gtk_tree_model_filter_convert_iter_to_child_iter((GtkTreeModelFilter *)chooser->filter, &item, &shown);
    p_gtk_tree_model_get((GtkTreeModel *)chooser->store, &item, COLUMN_TICKED, &ticked, -1);
    p_gtk_list_store_set(chooser->store, &item, COLUMN_TICKED, !ticked, -1);
}

static void list_chooser_response(GtkDialog *dialog, gint response, gpointer data);

// picking one: what was picked, or typed, if anything
static void list_picker_response(GtkDialog *dialog, gint response, gpointer data) {
    list_chooser *chooser = data;
    int index = -1;
    char *label = NULL;
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    if (response == GTK_RESPONSE_OK &&
        p_gtk_tree_selection_get_selected(p_gtk_tree_view_get_selection((GtkTreeView *)chooser->view), &model, &iter)) {
        p_gtk_tree_model_get(model, &iter, COLUMN_INDEX, &index, COLUMN_LABEL, &label, -1);
    } else if (response == RESPONSE_TYPED) {
        // as typed, whatever is picked
        index = TYPED_INDEX;
        label = g_strstrip(g_strdup(p_gtk_entry_get_text((GtkEntry *)chooser->entry)));
    }
    gowhatsapp_chosen_one_func chosen = chooser->chosen_one;
    gpointer chosen_data = chooser->data;
    GDestroyNotify destroy = chooser->destroy;
    chooser->destroy = NULL;
    p_gtk_widget_destroy((GtkWidget *)dialog);
    if (index >= 0) {
        chosen(index, NULL, chosen_data);
    } else if (index == TYPED_INDEX && label != NULL && *label != '\0') {
        chosen(-1, label, chosen_data);
    }
    g_free(label);
    if (destroy != NULL) {
        destroy(chosen_data);
    }
}

static void list_chooser_response(GtkDialog *dialog, gint response, gpointer data) {
    list_chooser *chooser = data;
    GArray *indices = g_array_new(FALSE, FALSE, sizeof(int));
    GtkTreeModel *store = (GtkTreeModel *)chooser->store;
    GtkTreeIter iter;
    for (gboolean more = response == GTK_RESPONSE_OK && p_gtk_tree_model_get_iter_first(store, &iter); more; more = p_gtk_tree_model_iter_next(store, &iter)) {
        gboolean ticked = FALSE;
        int index = -1;
        p_gtk_tree_model_get(store, &iter, COLUMN_TICKED, &ticked, COLUMN_INDEX, &index, -1);
        if (ticked) {
            g_array_append_val(indices, index);
        }
    }
    // none ticked: the one picked
    GtkTreeModel *model = NULL;
    if (response == GTK_RESPONSE_OK && indices->len == 0 &&
        p_gtk_tree_selection_get_selected(p_gtk_tree_view_get_selection((GtkTreeView *)chooser->view), &model, &iter)) {
        int index = -1;
        p_gtk_tree_model_get(model, &iter, COLUMN_INDEX, &index, -1);
        if (index >= 0) {
            g_array_append_val(indices, index);
        }
    }
    gowhatsapp_chosen_func chosen = chooser->chosen;
    gpointer chosen_data = chooser->data;
    GDestroyNotify destroy = chooser->destroy;
    chooser->destroy = NULL;
    p_gtk_widget_destroy((GtkWidget *)dialog);
    if (indices->len > 0) {
        chosen(indices, chosen_data);
    }
    g_array_free(indices, TRUE);
    if (destroy != NULL) {
        destroy(chosen_data);
    }
}

static void list_chooser_free(gpointer data) {
    list_chooser *chooser = data;
    if (chooser->destroy != NULL) {
        // closed by its window: nothing chosen
        chooser->destroy(chooser->data);
    }
    if (chooser->store != NULL) {
        g_object_unref(chooser->store);
    }
    if (chooser->wrap_source != 0) {
        g_source_remove(chooser->wrap_source);
    }
    g_free(chooser->needle);
    g_free(chooser->typed_format);
    g_strfreev(chooser->searched);
    g_free(chooser->ranks);
    if (chooser->labels != NULL) {
        for (guint i = 0; i < chooser->count; i++) {
            g_free(chooser->labels[i]);
            g_free(chooser->markups[i]);
            g_free(chooser->tooltips[i]);
        }
        g_free(chooser->labels);
        g_free(chooser->markups);
        g_free(chooser->tooltips);
    }
    g_free(chooser);
}

static void open_chooser(list_chooser *chooser, const char *title, const char *prompt, const char *const *labels, const char *const *details, const char *const *tooltips, PurpleAccount *const *accounts, guint count);

gboolean gowhatsapp_pidgin_choose_from_list(const char *title, const char *prompt, const char *const *labels, const char *const *details, PurpleAccount *const *accounts, guint count, gowhatsapp_chosen_func chosen, gpointer data, GDestroyNotify destroy) {
    if (!chooser_available) {
        return FALSE;
    }
    list_chooser *chooser = g_new0(list_chooser, 1);
    chooser->chosen = chosen;
    chooser->data = data;
    chooser->destroy = destroy;
    open_chooser(chooser, title, prompt, labels, details, NULL, accounts, count);
    return TRUE;
}

gboolean gowhatsapp_pidgin_choose_one(const char *title, const char *prompt, const char *const *labels, const char *const *details, const char *const *tooltips, guint count, const char *typed_format, const char *typed, gowhatsapp_chosen_one_func chosen, gpointer data, GDestroyNotify destroy) {
    if (!picker_available) {
        return FALSE;
    }
    list_chooser *chooser = g_new0(list_chooser, 1);
    chooser->chosen_one = chosen;
    chooser->typed_format = g_strdup(typed_format);
    chooser->data = data;
    chooser->destroy = destroy;
    open_chooser(chooser, title, prompt, labels, details, tooltips, NULL, count);
    if (typed != NULL && *typed != '\0') {
        // to be changed, selected all: what is typed replaces it
        p_gtk_entry_set_text((GtkEntry *)chooser->entry, typed);
        p_gtk_editable_select_region((GtkEditable *)chooser->entry, 0, -1);
    }
    return TRUE;
}

static void open_chooser(list_chooser *chooser, const char *title, const char *prompt, const char *const *labels, const char *const *details, const char *const *tooltips, PurpleAccount *const *accounts, guint count) {
    GtkWidget *dialog = chooser->typed_format != NULL
        ? p_gtk_dialog_new_with_buttons(title, NULL, 0, GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, "As _Typed", RESPONSE_TYPED, GTK_STOCK_OK, GTK_RESPONSE_OK, NULL)
        : p_gtk_dialog_new_with_buttons(title, NULL, 0, GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_OK, GTK_RESPONSE_OK, NULL);
    chooser->dialog = dialog;
    p_gtk_dialog_set_default_response((GtkDialog *)dialog, GTK_RESPONSE_OK);
    p_gtk_window_set_default_size((GtkWindow *)dialog, 500, 500);
    // let go with the dialog
    g_object_set_data_full(G_OBJECT(dialog), "gowhatsapp-chooser", chooser, list_chooser_free);
    // kept with the chooser, for the ticks of the items not shown
    chooser->count = count;
    chooser->searched = g_new0(char *, count + 1);
    chooser->ranks = g_new0(int, count + 1);
    chooser->store = p_gtk_list_store_new(7, G_TYPE_STRING, G_TYPE_INT, G_TYPE_BOOLEAN, G_TYPE_STRING, chooser_icons ? p_gdk_pixbuf_get_type() : G_TYPE_OBJECT, G_TYPE_STRING, G_TYPE_STRING);
    if (chooser->chosen_one != NULL) {
        // the rows are kept apart, the list filled from them (see list_fill)
        chooser->labels = g_new0(char *, count + 1);
        chooser->markups = g_new0(char *, count + 1);
        chooser->tooltips = g_new0(char *, count + 1);
    }
    for (guint i = 0; i < count; i++) {
        GtkTreeIter iter;
        char *label = g_markup_escape_text(labels[i], -1);
        // picking one (an emoji), the details (its keywords) are searched only, not shown
        char *more = details != NULL && details[i] != NULL && chooser->chosen_one == NULL ? g_markup_escape_text(details[i], -1) : NULL;
        char *markup = more != NULL ? g_strdup_printf("%s\n<small><span foreground=\"#888888\">%s</span></small>", label, more) : g_strdup(label);
        char *both = g_strconcat(labels[i], "\n", details != NULL && details[i] != NULL ? details[i] : "", NULL);
        chooser->searched[i] = g_utf8_casefold(both, -1);
        g_free(both);
        if (chooser->chosen_one != NULL) {
            chooser->labels[i] = g_strdup(labels[i]);
            chooser->markups[i] = markup;
            chooser->tooltips[i] = g_strdup(tooltips != NULL ? tooltips[i] : NULL);
            g_free(more);
            g_free(label);
            continue;
        }
        p_gtk_list_store_append(chooser->store, &iter);
        GdkPixbuf *icon = chooser_icons && accounts != NULL && accounts[i] != NULL ? p_pidgin_create_prpl_icon(accounts[i], PIDGIN_PRPL_ICON_SMALL) : NULL;
        p_gtk_list_store_set(chooser->store, &iter, COLUMN_LABEL, labels[i], COLUMN_INDEX, (int)i, COLUMN_TICKED, FALSE, COLUMN_MARKUP, markup, COLUMN_ICON, icon, COLUMN_TOOLTIP, tooltips != NULL ? tooltips[i] : NULL, -1);
        if (icon != NULL) {
            g_object_unref(icon);
        }
        g_free(markup);
        g_free(more);
        g_free(label);
    }
    if (chooser->chosen_one != NULL) {
        // the list itself shown, filled as searched (see list_fill)
        chooser->shown = (GtkTreeModel *)chooser->store;
        chooser->view = p_gtk_tree_view_new_with_model(chooser->shown);
    } else {
        chooser->filter = p_gtk_tree_model_filter_new((GtkTreeModel *)chooser->store, NULL);
        p_gtk_tree_model_filter_set_visible_func((GtkTreeModelFilter *)chooser->filter, list_item_visible, chooser, NULL);
        chooser->shown = chooser->filter;
        chooser->view = p_gtk_tree_view_new_with_model(chooser->shown);
        g_object_unref(chooser->shown);
    }
    p_gtk_tree_view_set_headers_visible((GtkTreeView *)chooser->view, FALSE);
    if (chooser->chosen_one == NULL) {
        GtkCellRenderer *toggle = p_gtk_cell_renderer_toggle_new();
        g_signal_connect(toggle, "toggled", G_CALLBACK(list_item_toggled), chooser);
        p_gtk_tree_view_append_column((GtkTreeView *)chooser->view, p_gtk_tree_view_column_new_with_attributes("", toggle, "active", COLUMN_TICKED, NULL));
    }
    if (chooser_icons) {
        p_gtk_tree_view_append_column((GtkTreeView *)chooser->view, p_gtk_tree_view_column_new_with_attributes("", p_gtk_cell_renderer_pixbuf_new(), "pixbuf", COLUMN_ICON, NULL));
    }
    // long lines (an emoji's keywords) wrapped to the window, as wide as it is (see list_wrap)
    chooser->text = p_gtk_cell_renderer_text_new();
    g_object_set(chooser->text, "wrap-mode", PANGO_WRAP_WORD_CHAR, NULL);
    p_gtk_tree_view_append_column((GtkTreeView *)chooser->view, p_gtk_tree_view_column_new_with_attributes("", chooser->text, "markup", COLUMN_MARKUP, NULL));
    g_signal_connect(chooser->view, "row-activated", G_CALLBACK(list_item_activated), dialog);
    if (tooltips != NULL && p_gtk_tree_view_set_tooltip_column != NULL) {
        p_gtk_tree_view_set_tooltip_column((GtkTreeView *)chooser->view, COLUMN_TOOLTIP);
    }
    chooser->entry = p_gtk_entry_new();
    p_gtk_entry_set_activates_default((GtkEntry *)chooser->entry, TRUE);
    g_signal_connect(chooser->entry, "changed", G_CALLBACK(list_search_changed), chooser);
    g_signal_connect(chooser->entry, "key-press-event", G_CALLBACK(list_search_key), chooser);
    GtkWidget *scrolled = p_gtk_scrolled_window_new(NULL, NULL);
    // narrower than its lines, for a moment: they are wrapped to it then
    p_gtk_scrolled_window_set_policy((GtkScrolledWindow *)scrolled, p_gtk_tree_view_columns_autosize != NULL ? GTK_POLICY_AUTOMATIC : GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    if (p_gtk_tree_view_columns_autosize != NULL) {
        g_signal_connect(scrolled, "size-allocate", G_CALLBACK(list_resized), chooser);
    }
    p_gtk_container_add((GtkContainer *)scrolled, chooser->view);
    GtkWidget *content = p_gtk_dialog_get_content_area((GtkDialog *)dialog);
    GtkWidget *label = p_gtk_label_new(prompt);
    if (p_gtk_label_set_line_wrap != NULL) {
        // wrapped to the window, not widening it
        p_gtk_label_set_line_wrap((GtkLabel *)label, TRUE);
    }
    p_gtk_box_pack_start((GtkBox *)content, label, FALSE, FALSE, 4);
    p_gtk_box_pack_start((GtkBox *)content, chooser->entry, FALSE, FALSE, 4);
    p_gtk_box_pack_start((GtkBox *)content, scrolled, TRUE, TRUE, 4);
    g_signal_connect(dialog, "response", G_CALLBACK(chooser->chosen_one != NULL ? list_picker_response : list_chooser_response), chooser);
    list_search_changed(NULL, chooser);
    p_gtk_widget_show_all(dialog);
}

#else
// built without Pidgin's headers

char *gowhatsapp_mark_changes(const char *previous_html, const char *html, const char *removed_color, const char *added_color) {
    return g_strdup(html);
}

char *gowhatsapp_versions_note(PurpleAccount *account, const char *chat, const char *id) {
    return NULL;
}

void gowhatsapp_pidgin_edit_init(PurplePlugin *plugin) {
}
void gowhatsapp_pidgin_history_logged(gowhatsapp_message_t *gwamsg) {
}
void gowhatsapp_pidgin_history_forget(PurpleAccount *account) {
}
gboolean gowhatsapp_pidgin_history_available(void) {
    return FALSE;
}
void gowhatsapp_pidgin_history_cleared(PurpleConversation *conv) {
}

void gowhatsapp_pidgin_edit_uninit(void) {
}

// read on another device: the conversation shows nothing as unseen, as far as purple tells
void gowhatsapp_pidgin_read_elsewhere(PurpleConversation *conv) {
    purple_conversation_set_data(conv, "unseen-count", GINT_TO_POINTER(0));
    purple_conversation_update(conv, PURPLE_CONV_UPDATE_UNSEEN);
}

void gowhatsapp_pidgin_writing_message(const char *id) {
}

void gowhatsapp_pidgin_log_only(gboolean log_only) {
}

void gowhatsapp_pidgin_echo_message(const char *id) {
}

gboolean gowhatsapp_pidgin_write_edit(PurpleConversation *conv, const char *id, const char *html) {
    return FALSE;
}

char *gowhatsapp_pidgin_take_edit(PurpleConversation *conv) {
    return NULL;
}

void gowhatsapp_pidgin_show_reactions(PurpleConversation *conv, const char *id, const char *text) {
}

gboolean gowhatsapp_pidgin_can_show_message_widgets(void) {
    return FALSE;
}

void gowhatsapp_pidgin_remove_message_widget(PurpleConversation *conv, const char *id) {
}

gboolean gowhatsapp_pidgin_show_message_widget(PurpleConversation *conv, const char *id, struct _GtkWidget *widget) {
    return FALSE;
}

void gowhatsapp_pidgin_delete_message(PurpleConversation *conv, const char *id, gboolean keep) {
}

void gowhatsapp_pidgin_blank_message(PurpleConversation *conv, const char *id) {
}

gboolean gowhatsapp_pidgin_open_info(PurpleAccount *account, const char *name) {
    return FALSE;
}

gboolean gowhatsapp_pidgin_info_answer(PurpleAccount *account, const char *name, const char *html) {
    return FALSE;
}

gboolean gowhatsapp_pidgin_choose_from_list(const char *title, const char *prompt, const char *const *labels, const char *const *details, PurpleAccount *const *accounts, guint count, gowhatsapp_chosen_func chosen, gpointer data, GDestroyNotify destroy) {
    return FALSE;
}

gboolean gowhatsapp_pidgin_choose_one(const char *title, const char *prompt, const char *const *labels, const char *const *details, const char *const *tooltips, guint count, const char *typed_format, const char *typed, gowhatsapp_chosen_one_func chosen, gpointer data, GDestroyNotify destroy) {
    return FALSE;
}

guint gowhatsapp_pidgin_take_expiration(PurpleConversation *conv) {
    return 0;
}

void gowhatsapp_pidgin_message_ends_at(PurpleConversation *conv, const char *id, const char *mark_name) {
}

#endif
