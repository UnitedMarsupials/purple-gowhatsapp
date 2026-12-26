#include "pidgin_progress.h"

#ifdef GOWHATSAPP_PIDGIN_UI

#include <gmodule.h>
#include "gowhatsapp.h"
#include "pidgin_ui.h"
// Pidgin 2 is built on GTK 2, whose headers use what GLib has deprecated since
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
#include <gtkconv.h>
#include <gtkimhtml.h>
G_GNUC_END_IGNORE_DEPRECATIONS

#define FRONT_END_FUNCTION(name) static __typeof__(&name) p_##name
#define LOOK_UP(module, name) g_module_symbol(module, #name, (gpointer *)&p_##name)

FRONT_END_FUNCTION(gtk_imhtml_delete);
FRONT_END_FUNCTION(gtk_imhtml_insert_html_at_iter);
FRONT_END_FUNCTION(gtk_text_buffer_create_mark);
FRONT_END_FUNCTION(gtk_text_buffer_delete_mark);
FRONT_END_FUNCTION(gtk_text_buffer_get_end_iter);
FRONT_END_FUNCTION(gtk_text_buffer_get_iter_at_mark);
FRONT_END_FUNCTION(gtk_text_buffer_get_iter_at_offset);
FRONT_END_FUNCTION(gtk_text_buffer_get_mark);
FRONT_END_FUNCTION(gtk_text_iter_backward_to_tag_toggle);
FRONT_END_FUNCTION(gtk_text_iter_compare);
FRONT_END_FUNCTION(gtk_text_iter_forward_to_tag_toggle);
FRONT_END_FUNCTION(gtk_text_iter_get_offset);
FRONT_END_FUNCTION(gtk_text_iter_get_toggled_tags);
FRONT_END_FUNCTION(gtk_text_iter_get_tags);
FRONT_END_FUNCTION(gtk_text_view_get_iter_at_location);
FRONT_END_FUNCTION(gtk_text_view_scroll_to_mark);
FRONT_END_FUNCTION(gtk_text_view_window_to_buffer_coords);
FRONT_END_FUNCTION(gtk_widget_get_pointer);

// the spinner of tdlib-purple, back and forth through its frames
static const char *const frames[] = {"\u00b7", "\u2722", "\u2733", "\u2736", "\u273b", "\u273d"};
#define TURN_MS 120
// what is over sooner is not said to have begun: it could not be read
#define TURNS_BEFORE_SHOWN 2
// the last word stays so long, counted from when it is first said, whether or not there is a place for it all the while
#define TURNS_OF_LAST_WORD (3000 / TURN_MS)

typedef struct {
    gpointer imhtml; // a weak pointer: NULL once the window is closed
    GtkTextTag *link; // the one clicked, among others to the same URL
    char *url;
    char *mark_name; // of the message
    char *own_name; // of the marks around what is said here
    unsigned number; // of the click it is said for
    char *text; // NULL if nothing is said (any more)
    gboolean spins;
    int turns_left; // until it is taken off, once over
    unsigned step;
} progress;

static GHashTable *all = NULL; // of progress, by key
static guint timer = 0;
// the link being acted on
static GtkIMHtml *link_imhtml = NULL;
static GtkTextTag *link_tag = NULL;

static gboolean look_up(void) {
    static gboolean looked = FALSE, found = FALSE;
    if (!looked) {
        looked = TRUE;
        GModule *self = g_module_open(NULL, 0);
        if (self != NULL) {
            found = LOOK_UP(self, gtk_imhtml_delete) && LOOK_UP(self, gtk_imhtml_insert_html_at_iter) &&
                LOOK_UP(self, gtk_text_buffer_create_mark) && LOOK_UP(self, gtk_text_buffer_delete_mark) &&
                LOOK_UP(self, gtk_text_buffer_get_end_iter) && LOOK_UP(self, gtk_text_buffer_get_iter_at_mark) &&
                LOOK_UP(self, gtk_text_buffer_get_iter_at_offset) && LOOK_UP(self, gtk_text_buffer_get_mark) &&
                LOOK_UP(self, gtk_text_iter_backward_to_tag_toggle) && LOOK_UP(self, gtk_text_iter_compare) &&
                LOOK_UP(self, gtk_text_iter_forward_to_tag_toggle) && LOOK_UP(self, gtk_text_iter_get_offset) &&
                LOOK_UP(self, gtk_text_iter_get_toggled_tags) && LOOK_UP(self, gtk_text_view_scroll_to_mark) &&
                LOOK_UP(self, gtk_text_iter_get_tags) && LOOK_UP(self, gtk_text_view_get_iter_at_location) &&
                LOOK_UP(self, gtk_text_view_window_to_buffer_coords) && LOOK_UP(self, gtk_widget_get_pointer);
            g_module_close(self);
        }
    }
    return found;
}

static GtkIMHtml *get_imhtml(PurpleConversation *conv) {
    if (!gowhatsapp_pidgin_ui_available() || conv == NULL) {
        return NULL;
    }
    PidginConversation *gtkconv = PIDGIN_CONVERSATION(conv);
    return gtkconv != NULL ? (GtkIMHtml *)gtkconv->imhtml : NULL;
}

static GtkTextMark *get_mark(GtkTextBuffer *buffer, const char *name, const char *suffix) {
    char *full = g_strconcat(name, suffix, NULL);
    GtkTextMark *mark = p_gtk_text_buffer_get_mark(buffer, full);
    g_free(full);
    return mark;
}

static void delete_mark(GtkTextBuffer *buffer, const char *name, const char *suffix) {
    GtkTextMark *mark = get_mark(buffer, name, suffix);
    if (mark != NULL) {
        p_gtk_text_buffer_delete_mark(buffer, mark);
    }
}

static GtkTextMark *put_mark(GtkTextBuffer *buffer, const char *name, const char *suffix, int offset, gboolean left_gravity) {
    GtkTextIter where;
    delete_mark(buffer, name, suffix);
    p_gtk_text_buffer_get_iter_at_offset(buffer, &where, offset);
    char *full = g_strconcat(name, suffix, NULL);
    GtkTextMark *mark = p_gtk_text_buffer_create_mark(buffer, full, &where, left_gravity);
    g_free(full);
    return mark;
}

/*
 * Where the link clicked ends. Its message written anew since, that is the last one to the same URL
 * in the message, or, the message not being marked, the only one in the window: of several, any may
 * be another message's.
 */
static gboolean find_link_end(progress *p, GtkTextBuffer *buffer, GtkTextIter *where) {
    GtkTextIter iter, start, end;
    GtkTextTag *link = NULL;
    int found = 0;
    GtkTextMark *start_mark = p->mark_name != NULL ? get_mark(buffer, p->mark_name, "-start") : NULL;
    GtkTextMark *end_mark = p->mark_name != NULL ? get_mark(buffer, p->mark_name, "-end") : NULL;
    gboolean marked = start_mark != NULL && end_mark != NULL;
    if (marked) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
        p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    }
    p_gtk_text_buffer_get_end_iter(buffer, &iter);
    while ((link == NULL || link != p->link) && p_gtk_text_iter_backward_to_tag_toggle(&iter, NULL)) {
        gboolean within = !marked || (p_gtk_text_iter_compare(&iter, &start) >= 0 && p_gtk_text_iter_compare(&iter, &end) < 0);
        GSList *tags = p_gtk_text_iter_get_toggled_tags(&iter, TRUE);
        for (GSList *tag = tags; tag != NULL; tag = tag->next) {
            if (tag->data == p->link) {
                link = tag->data;
                *where = iter;
                found = 1;
                break;
            }
            if (within && purple_strequal(g_object_get_data(G_OBJECT(tag->data), "link_url"), p->url) && found++ == 0) {
                link = tag->data;
                *where = iter;
            }
        }
        g_slist_free(tags);
    }
    return link != NULL && (marked || found == 1) && p_gtk_text_iter_forward_to_tag_toggle(where, link);
}

static gboolean find_place(progress *p, GtkTextBuffer *buffer, GtkTextIter *where) {
    if (p->url != NULL && find_link_end(p, buffer, where)) {
        return TRUE;
    }
    GtkTextMark *end = p->mark_name != NULL ? get_mark(buffer, p->mark_name, "-end") : NULL;
    if (end != NULL) {
        p_gtk_text_buffer_get_iter_at_mark(buffer, where, end);
    }
    return end != NULL;
}

// Whether it is said: not yet, or gone with its message, written anew meanwhile, or taken off for now
static gboolean is_said(progress *p, GtkTextBuffer *buffer) {
    GtkTextMark *start_mark = get_mark(buffer, p->own_name, "-start");
    GtkTextMark *end_mark = get_mark(buffer, p->own_name, "-end");
    if (start_mark == NULL || end_mark == NULL) {
        return FALSE;
    }
    GtkTextIter start, end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, &start, start_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    return p_gtk_text_iter_compare(&start, &end) < 0;
}

/*
 * Takes off what is said, leaving where it was. FALSE if there was nothing: not said yet, or gone
 * with its message, written anew meanwhile.
 */
static gboolean take_off(progress *p, GtkIMHtml *imhtml, GtkTextIter *where) {
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextMark *start_mark = get_mark(buffer, p->own_name, "-start");
    GtkTextMark *end_mark = get_mark(buffer, p->own_name, "-end");
    if (start_mark == NULL || end_mark == NULL) {
        return FALSE;
    }
    GtkTextIter end;
    p_gtk_text_buffer_get_iter_at_mark(buffer, where, start_mark);
    p_gtk_text_buffer_get_iter_at_mark(buffer, &end, end_mark);
    gboolean there = p_gtk_text_iter_compare(where, &end) < 0;
    if (there) {
        p_gtk_imhtml_delete(imhtml, where, &end);
        p_gtk_text_buffer_get_iter_at_mark(buffer, where, end_mark);
    }
    delete_mark(buffer, p->own_name, "-start");
    delete_mark(buffer, p->own_name, "-end");
    return there;
}

static gboolean at_bottom(GtkIMHtml *imhtml) {
    GtkAdjustment *scroll = ((GtkTextView *)imhtml)->vadjustment;
    return scroll != NULL && scroll->value + scroll->page_size >= scroll->upper - 1;
}

// Says it anew, as it is now, unless there is no place for it, as while the conversation is being filled anew
static void say(progress *p) {
    GtkIMHtml *imhtml = p->imhtml;
    if (imhtml == NULL) {
        return;
    }
    GtkTextBuffer *buffer = imhtml->text_buffer;
    GtkTextIter where;
    gboolean follow = at_bottom(imhtml);
    if ((!take_off(p, imhtml, &where) && p->text != NULL && !find_place(p, buffer, &where)) || p->text == NULL) {
        return;
    }
    const int last = G_N_ELEMENTS(frames) - 1;
    int frame = p->step % (2 * last);
    // the spinner keeps to the last word, where the line is broken
    char *html = g_strdup_printf("<font color=\"#777777\"> %s%s%s</font>", p->text, p->spins ? "\u00a0" : "",
        p->spins ? frames[frame <= last ? frame : 2 * last - frame] : "");
    int start = p_gtk_text_iter_get_offset(&where);
    p_gtk_imhtml_insert_html_at_iter(imhtml, html, GTK_IMHTML_NO_SCROLL, &where);
    g_free(html);
    // what others insert at either end stays out, so that it is not taken off with this
    int end = p_gtk_text_iter_get_offset(&where);
    put_mark(buffer, p->own_name, "-start", start, FALSE);
    put_mark(buffer, p->own_name, "-end", end, TRUE);
    if (follow) {
        // it may have taken another line; the link itself may be far above
        p_gtk_text_buffer_get_end_iter(buffer, &where);
        GtkTextMark *bottom = put_mark(buffer, p->own_name, "-bottom", p_gtk_text_iter_get_offset(&where), FALSE);
        p_gtk_text_view_scroll_to_mark((GtkTextView *)imhtml, bottom, 0.0, FALSE, 0.0, 0.0);
        p_gtk_text_buffer_delete_mark(buffer, bottom);
    }
}

static void progress_free(gpointer data) {
    progress *p = data;
    GtkTextIter where;
    if (p->imhtml != NULL) {
        take_off(p, p->imhtml, &where);
        g_object_remove_weak_pointer(p->imhtml, &p->imhtml);
    }
    if (p->link != NULL) {
        g_object_unref(p->link);
    }
    g_free(p->url);
    g_free(p->mark_name);
    g_free(p->own_name);
    g_free(p->text);
    g_free(p);
}

static gboolean turn(gpointer key, gpointer value, gpointer data) {
    progress *p = value;
    if (!p->spins) {
        if (--p->turns_left <= 0) {
            return TRUE;
        }
        if (p->imhtml != NULL && !is_said(p, ((GtkIMHtml *)p->imhtml)->text_buffer)) {
            say(p);
        }
        return FALSE;
    }
    if (++p->step >= TURNS_BEFORE_SHOWN) {
        say(p);
    }
    return p->imhtml == NULL;
}

static gboolean turn_all(gpointer data) {
    g_hash_table_foreach_remove(all, turn, NULL);
    if (g_hash_table_size(all) > 0) {
        return TRUE;
    }
    timer = 0;
    return FALSE;
}

// The link under the pointer
static GtkTextTag *pointed_link(GtkIMHtml *imhtml) {
    int x, y;
    GtkTextIter where;
    GtkTextTag *link = NULL;
    p_gtk_widget_get_pointer((GtkWidget *)imhtml, &x, &y);
    p_gtk_text_view_window_to_buffer_coords((GtkTextView *)imhtml, GTK_TEXT_WINDOW_WIDGET, x, y, &x, &y);
    p_gtk_text_view_get_iter_at_location((GtkTextView *)imhtml, &where, x, y);
    GSList *tags = p_gtk_text_iter_get_tags(&where);
    for (GSList *tag = tags; tag != NULL && link == NULL; tag = tag->next) {
        if (g_object_get_data(G_OBJECT(tag->data), "link_url") != NULL) {
            link = tag->data;
        }
    }
    g_slist_free(tags);
    return link;
}

void gowhatsapp_pidgin_progress_link(GtkIMHtml *imhtml, GtkTextTag *link) {
    link_imhtml = imhtml;
    // Pidgin tells which one it is from the link's menu only, not on a click
    link_tag = link != NULL || imhtml == NULL || !look_up() ? link : pointed_link(imhtml);
}

void gowhatsapp_pidgin_progress_start(PurpleConversation *conv, const char *key, const char *url, const char *mark_name, const char *text) {
    GtkIMHtml *imhtml = link_imhtml != NULL ? link_imhtml : get_imhtml(conv);
    if (key == NULL || !look_up() || imhtml == NULL) {
        return;
    }
    if (all == NULL) {
        all = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, progress_free);
    }
    static unsigned count = 0;
    progress *p = g_new0(progress, 1);
    p->imhtml = imhtml;
    g_object_add_weak_pointer(G_OBJECT(imhtml), &p->imhtml);
    p->link = link_tag != NULL && purple_strequal(g_object_get_data(G_OBJECT(link_tag), "link_url"), url) ? g_object_ref(link_tag) : NULL;
    p->url = g_strdup(url);
    p->mark_name = g_strdup(mark_name);
    p->number = ++count;
    p->own_name = g_strdup_printf("gowhatsapp-progress-%u", p->number);
    p->text = g_strdup(text);
    p->spins = TRUE;
    // one begun before, as by another click, is taken off
    g_hash_table_replace(all, g_strdup(key), p);
    if (timer == 0) {
        timer = g_timeout_add(TURN_MS, turn_all, NULL);
    }
}

// the number of the click it was changed for, 0 if none was
static unsigned change(const char *key, unsigned number, const char *text, gboolean spins) {
    progress *p = all != NULL && key != NULL ? g_hash_table_lookup(all, key) : NULL;
    if (p == NULL || (number != 0 && number != p->number)) {
        return 0;
    }
    g_free(p->text);
    p->text = g_strdup(text);
    p->spins = spins;
    p->turns_left = text != NULL ? TURNS_OF_LAST_WORD : 0;
    p->step = MAX(p->step, TURNS_BEFORE_SHOWN);
    say(p);
    return p->number;
}

unsigned gowhatsapp_pidgin_progress_say(const char *key, const char *text) {
    return change(key, 0, text, TRUE);
}

void gowhatsapp_pidgin_progress_end(const char *key, unsigned number, const char *text) {
    change(key, number, text, FALSE);
}

void gowhatsapp_pidgin_progress_uninit(void) {
    if (timer != 0) {
        g_source_remove(timer);
        timer = 0;
    }
    if (all != NULL) {
        g_hash_table_destroy(all);
        all = NULL;
    }
}

#else

void gowhatsapp_pidgin_progress_link(struct _GtkIMHtml *imhtml, struct _GtkTextTag *link) {
}

void gowhatsapp_pidgin_progress_start(PurpleConversation *conv, const char *key, const char *url, const char *mark_name, const char *text) {
}

unsigned gowhatsapp_pidgin_progress_say(const char *key, const char *text) {
    return 0;
}

void gowhatsapp_pidgin_progress_end(const char *key, unsigned number, const char *text) {
}

void gowhatsapp_pidgin_progress_uninit(void) {
}

#endif
