/*
 * In Pidgin, a poll's answers under its message, as GTK widgets: a radio button or a check box
 * each, its votes as a bar, and what may be done with the poll under them, as tdlib-purple has
 * them (pidgin-poll.cpp). A radio button votes at once; check boxes are voted by a button, whose
 * label says what the vote ticked would be. Not logged, nor shown elsewhere: the message's own
 * text is for that. GTK's functions are looked up at run time; without them, nothing is shown.
 */

#include "gowhatsapp.h"
#include "libwhatsmeow.h"
#include "pidgin_edit.h"

#ifdef GOWHATSAPP_PIDGIN_UI

#include <gmodule.h>
#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

#define FRONT_END_FUNCTION(name) static __typeof__(&name) p_##name
#define LOOK_UP(module, name) g_module_symbol(module, #name, (gpointer *)&p_##name)

FRONT_END_FUNCTION(gtk_vbox_new);
FRONT_END_FUNCTION(gtk_hbox_new);
FRONT_END_FUNCTION(gtk_box_pack_start);
FRONT_END_FUNCTION(gtk_radio_button_new_with_label);
FRONT_END_FUNCTION(gtk_radio_button_new_with_label_from_widget);
FRONT_END_FUNCTION(gtk_check_button_new_with_label);
FRONT_END_FUNCTION(gtk_toggle_button_get_active);
FRONT_END_FUNCTION(gtk_toggle_button_set_active);
FRONT_END_FUNCTION(gtk_progress_bar_new);
FRONT_END_FUNCTION(gtk_progress_bar_set_fraction);
FRONT_END_FUNCTION(gtk_progress_bar_set_text);
FRONT_END_FUNCTION(gtk_label_new);
FRONT_END_FUNCTION(gtk_button_new_with_label);
FRONT_END_FUNCTION(gtk_button_set_label);
FRONT_END_FUNCTION(gtk_widget_set_sensitive);
FRONT_END_FUNCTION(gtk_widget_set_size_request);
FRONT_END_FUNCTION(gtk_widget_set_no_show_all);

static gboolean found = FALSE;
static gboolean looked_up = FALSE;

// looked up when first wanted: Pidgin's part hooks up later than the plug-in loads
static gboolean can_show_polls(void) {
    if (!looked_up && purple_strequal(purple_core_get_ui(), "gtk-gaim")) {
        looked_up = TRUE;
        GModule *self = g_module_open(NULL, 0);
        if (self != NULL) {
            found = LOOK_UP(self, gtk_vbox_new) && LOOK_UP(self, gtk_hbox_new) && LOOK_UP(self, gtk_box_pack_start) &&
                LOOK_UP(self, gtk_radio_button_new_with_label) && LOOK_UP(self, gtk_radio_button_new_with_label_from_widget) &&
                LOOK_UP(self, gtk_check_button_new_with_label) && LOOK_UP(self, gtk_toggle_button_get_active) &&
                LOOK_UP(self, gtk_toggle_button_set_active) && LOOK_UP(self, gtk_progress_bar_new) &&
                LOOK_UP(self, gtk_progress_bar_set_fraction) && LOOK_UP(self, gtk_progress_bar_set_text) &&
                LOOK_UP(self, gtk_label_new) && LOOK_UP(self, gtk_button_new_with_label) &&
                LOOK_UP(self, gtk_button_set_label) && LOOK_UP(self, gtk_widget_set_sensitive) &&
                LOOK_UP(self, gtk_widget_set_size_request) && LOOK_UP(self, gtk_widget_set_no_show_all);
            g_module_close(self);
        }
        if (!found) {
            purple_debug_warning(GOWHATSAPP_NAME, "Cannot show polls' answers: some of GTK is not found\n");
        }
    }
    return found && gowhatsapp_pidgin_can_show_message_widgets();
}

// kept with the poll's widgets, and let go of with them
typedef struct {
    PurpleConversation *conv;
    char *id;
    char *key; // in shown_polls
    GPtrArray *checks; // a check box's for each answer, for a vote for several
    GArray *numbers; // of int: their answers', 1 for the first, which find them again when drawn anew
    GArray *chosen; // of gboolean: whether each is in our vote
    GArray *submitted; // of gboolean: whether each is in the vote being sent, NULL if none is
    int submission; // that vote's number, for a refusal of an earlier one not to be taken for its own
    gboolean voted;
    GtkWidget *vote;
    GtkWidget *choice; // of radio buttons: the one of our vote, or the hidden one
    gboolean putting_back; // the choice, after a vote not sent
} poll_widgets;

// which answer a radio button is for
typedef struct {
    poll_widgets *poll;
    int number;
} option_widget;

// each conversation's polls as shown, for what is ticked in one to outlive its being shown anew
static GHashTable *shown_polls = NULL;

static char *poll_key(PurpleConversation *conv, const char *id) {
    return g_strdup_printf("%p\t%s", (void *)conv, id);
}

// Whether a vote can be sent; if not, says so: by a window of its own, as what is written in a chat not joined yet, while connecting, is dropped
static gboolean can_vote(poll_widgets *poll) {
    if (purple_account_is_connected(purple_conversation_get_account(poll->conv))) {
        return TRUE;
    }
    purple_notify_error(poll->conv, "Vote", "Unable to vote: the account is not connected.", NULL);
    return FALSE;
}

// submission: 0 for a vote which needs no telling from others, being refused
static void vote(poll_widgets *poll, const int *numbers, int count, int submission) {
    PurpleAccount *account = purple_conversation_get_account(poll->conv);
    gboolean is_group = purple_conversation_get_type(poll->conv) == PURPLE_CONV_TYPE_CHAT;
    gowhatsapp_go_poll_vote(account, (char *)purple_conversation_get_name(poll->conv), is_group, poll->id, (int *)numbers, count, submission);
}

static void radio_toggled(GtkToggleButton *button, gpointer data) {
    option_widget *option = data;
    poll_widgets *poll = option->poll;
    if (poll->putting_back || !p_gtk_toggle_button_get_active(button)) {
        return;
    }
    if (can_vote(poll)) {
        vote(poll, &option->number, 1, 0);
    } else {
        // as it was, to be chosen again once connected
        poll->putting_back = TRUE;
        p_gtk_toggle_button_set_active((GtkToggleButton *)poll->choice, TRUE);
        poll->putting_back = FALSE;
    }
}

static gboolean is_ticked(poll_widgets *poll, guint i) {
    return p_gtk_toggle_button_get_active(g_ptr_array_index(poll->checks, i));
}

// WhatsApp takes a vote as a whole: the one button makes it what the boxes show, its label saying what that is
static void vote_clicked(GtkWidget *button, gpointer data) {
    static int submissions = 0;
    poll_widgets *poll = data;
    if (!can_vote(poll)) {
        return;
    }
    GArray *numbers = g_array_new(FALSE, FALSE, sizeof(int));
    if (poll->submitted == NULL) {
        poll->submitted = g_array_new(FALSE, FALSE, sizeof(gboolean));
    }
    g_array_set_size(poll->submitted, 0);
    for (guint i = 0; i < poll->checks->len; i++) {
        gboolean ticked = is_ticked(poll, i);
        g_array_append_val(poll->submitted, ticked);
        if (ticked) {
            g_array_append_val(numbers, g_array_index(poll->numbers, int, i));
        }
    }
    poll->submission = ++submissions;
    // none ticked takes ours back
    vote(poll, (int *)numbers->data, numbers->len, poll->submission);
    g_array_free(numbers, TRUE);
}

static void update_vote_button(poll_widgets *poll) {
    if (poll->vote == NULL) {
        return;
    }
    gboolean any_ticked = FALSE, changed = FALSE;
    for (guint i = 0; i < poll->checks->len; i++) {
        gboolean ticked = is_ticked(poll, i);
        any_ticked = any_ticked || ticked;
        changed = changed || ticked != g_array_index(poll->chosen, gboolean, i);
    }
    const char *label = !poll->voted ? "Vote" : any_ticked || !changed ? "Change vote" : "Retract vote";
    p_gtk_button_set_label((GtkButton *)poll->vote, label);
    p_gtk_widget_set_sensitive(poll->vote, changed && (any_ticked || poll->voted));
}

static void check_toggled(GtkToggleButton *button, gpointer data) {
    update_vote_button(data);
}

static void retract_clicked(GtkWidget *button, gpointer data) {
    if (can_vote(data)) {
        vote(data, NULL, 0, 0);
    }
}

static void forget_submitted(poll_widgets *poll) {
    if (poll != NULL && poll->submitted != NULL) {
        g_array_free(poll->submitted, TRUE);
        poll->submitted = NULL;
    }
}

static void free_option_widget(gpointer data, GClosure *closure) {
    g_free(data);
}

static void free_poll_widgets(gpointer data) {
    poll_widgets *poll = data;
    if (shown_polls != NULL && g_hash_table_lookup(shown_polls, poll->key) == poll) {
        g_hash_table_remove(shown_polls, poll->key);
    }
    g_free(poll->id);
    g_free(poll->key);
    g_ptr_array_free(poll->checks, TRUE);
    g_array_free(poll->numbers, TRUE);
    g_array_free(poll->chosen, TRUE);
    forget_submitted(poll);
    g_free(poll);
}

// what was ticked (2) or unticked (1) and not yet voted in the poll as shown, by the answers' numbers: two may read alike.
// While a vote is being sent, also what was changed since: it is not in that vote.
static GHashTable *pending_ticks(const char *key) {
    GHashTable *pending = g_hash_table_new(g_direct_hash, g_direct_equal);
    poll_widgets *old = shown_polls != NULL ? g_hash_table_lookup(shown_polls, key) : NULL;
    for (guint i = 0; old != NULL && i < old->checks->len; i++) {
        gboolean ticked = is_ticked(old, i);
        if (ticked != g_array_index(old->chosen, gboolean, i) || (old->submitted != NULL && ticked != g_array_index(old->submitted, gboolean, i))) {
            g_hash_table_insert(pending, GINT_TO_POINTER(g_array_index(old->numbers, int, i)), GINT_TO_POINTER(ticked ? 2 : 1));
        }
    }
    return pending;
}

/*
 * The vote being sent stays known in the poll drawn anew before it is counted, as for another's
 * vote: until it is the one shown, or is refused (see gowhatsapp_show_poll)
 */
static void keep_submitted(poll_widgets *old, poll_widgets *poll) {
    if (old == NULL || old->submitted == NULL || old->submitted->len != poll->chosen->len) {
        return;
    }
    if (memcmp(old->submitted->data, poll->chosen->data, poll->chosen->len * sizeof(gboolean)) != 0) {
        poll->submitted = old->submitted;
        poll->submission = old->submission;
        old->submitted = NULL;
    }
}

static void pack(GtkWidget *box, GtkWidget *widget) {
    p_gtk_box_pack_start((GtkBox *)box, widget, FALSE, FALSE, 0);
}

/*
 * Shows the poll under its message, as poll_text in poll_votes.go writes it, in place of any
 * shown before. Nothing where it cannot be.
 */
void gowhatsapp_pidgin_show_poll(PurpleConversation *conv, const char *id, const char *text) {
    if (!can_show_polls() || text == NULL) {
        return;
    }
    char **lines = g_strsplit(text, "\n", -1);
    char **head = lines[0] != NULL ? g_strsplit(lines[0], "\t", 3) : NULL;
    if (head == NULL || g_strv_length(head) < 3) {
        g_strfreev(head);
        g_strfreev(lines);
        return;
    }
    gboolean multiple = purple_strequal(head[0], "1");
    if (shown_polls == NULL) {
        shown_polls = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
    }
    char *key = poll_key(conv, id);
    GHashTable *pending = pending_ticks(key);

    GtkWidget *box = p_gtk_vbox_new(FALSE, 2);
    poll_widgets *poll = g_new0(poll_widgets, 1);
    poll->conv = conv;
    poll->id = g_strdup(id);
    poll->key = g_strdup(key);
    poll->checks = g_ptr_array_new();
    poll->numbers = g_array_new(FALSE, FALSE, sizeof(int));
    poll->chosen = g_array_new(FALSE, FALSE, sizeof(gboolean));
    poll->voted = purple_strequal(head[1], "1");
    g_object_set_data_full((GObject *)box, "gowhatsapp-poll", poll, free_poll_widgets);

    GtkWidget *group = NULL;
    for (int i = 1; lines[i] != NULL; i++) {
        char **fields = g_strsplit(lines[i], "\t", 5);
        if (g_strv_length(fields) == 5) {
            int number = atoi(fields[0]), votes = atoi(fields[1]), percent = atoi(fields[2]);
            gboolean chosen = purple_strequal(fields[3], "1");
            const char *name = fields[4];
            GtkWidget *row = p_gtk_hbox_new(FALSE, 6);
            GtkWidget *choice;
            if (multiple) {
                choice = p_gtk_check_button_new_with_label(name);
                p_gtk_toggle_button_set_active((GtkToggleButton *)choice, chosen);
                g_ptr_array_add(poll->checks, choice);
                g_array_append_val(poll->numbers, number);
                g_array_append_val(poll->chosen, chosen);
                g_signal_connect(choice, "toggled", G_CALLBACK(check_toggled), poll);
            } else {
                // the first of the group, hidden, holds the choice while none is made
                if (group == NULL) {
                    group = p_gtk_radio_button_new_with_label(NULL, "");
                    p_gtk_widget_set_no_show_all(group, TRUE);
                    p_gtk_toggle_button_set_active((GtkToggleButton *)group, TRUE);
                    poll->choice = group;
                    pack(row, group);
                }
                choice = p_gtk_radio_button_new_with_label_from_widget((GtkRadioButton *)group, name);
                p_gtk_toggle_button_set_active((GtkToggleButton *)choice, chosen);
                if (chosen) {
                    poll->choice = choice;
                }
                // voted by choosing it, as it is chosen, not as it was set chosen just now
                option_widget *option = g_new0(option_widget, 1);
                option->poll = poll;
                option->number = number;
                g_signal_connect_data(choice, "toggled", G_CALLBACK(radio_toggled), option, free_option_widget, 0);
            }
            pack(row, choice);
            GtkWidget *bar = p_gtk_progress_bar_new();
            p_gtk_progress_bar_set_fraction((GtkProgressBar *)bar, percent / 100.0);
            char *shown = g_strdup_printf("%d \xc2\xb7 %d%%", votes, percent);
            p_gtk_progress_bar_set_text((GtkProgressBar *)bar, shown);
            g_free(shown);
            p_gtk_widget_set_size_request(bar, 160, -1);
            pack(row, bar);
            pack(box, row);
        }
        g_strfreev(fields);
    }

    GtkWidget *row = p_gtk_hbox_new(FALSE, 6);
    if (multiple) {
        poll->vote = p_gtk_button_new_with_label("");
        g_signal_connect(poll->vote, "clicked", G_CALLBACK(vote_clicked), poll);
        pack(row, poll->vote);
    } else if (poll->voted) {
        // an empty vote, as WhatsApp takes one back
        GtkWidget *retract = p_gtk_button_new_with_label("Retract vote");
        g_signal_connect(retract, "clicked", G_CALLBACK(retract_clicked), poll);
        pack(row, retract);
    }
    pack(row, p_gtk_label_new(head[2]));
    pack(box, row);

    // ticked as the user left it, whatever the vote is now
    for (guint i = 0; i < poll->checks->len; i++) {
        int was = GPOINTER_TO_INT(g_hash_table_lookup(pending, GINT_TO_POINTER(g_array_index(poll->numbers, int, i))));
        if (was) {
            p_gtk_toggle_button_set_active(g_ptr_array_index(poll->checks, i), was == 2);
        }
    }
    update_vote_button(poll);
    g_hash_table_destroy(pending);
    keep_submitted(g_hash_table_lookup(shown_polls, key), poll);
    g_hash_table_replace(shown_polls, key, poll);
    gowhatsapp_pidgin_show_message_widget(conv, id, box);
    g_strfreev(head);
    g_strfreev(lines);
}

static void vote_refused(PurpleConversation *conv, const char *id, int submission) {
    char *key = poll_key(conv, id);
    poll_widgets *poll = shown_polls != NULL ? g_hash_table_lookup(shown_polls, key) : NULL;
    if (poll != NULL && poll->submission == submission) {
        forget_submitted(poll);
    }
    g_free(key);
}

#else

static void vote_refused(PurpleConversation *conv, const char *id, int submission) {
}

void gowhatsapp_pidgin_show_poll(PurpleConversation *conv, const char *id, const char *text) {
}

#endif

/*
 * A poll drawn anew: in a conversation open already only, as a poll opens none. Elsewhere,
 * polls and votes are told as messages only. Without a text, it is a poll not known any more: it
 * cannot be voted in. If a vote of ours was refused, the submission says which.
 */
void gowhatsapp_show_poll(gowhatsapp_message_t *gwamsg) {
    PurpleConversation *conv = purple_find_conversation_with_account(gwamsg->isGroup ? PURPLE_CONV_TYPE_CHAT : PURPLE_CONV_TYPE_IM, gwamsg->remoteJid, gwamsg->account);
    if (conv == NULL) {
        return;
    }
    if (gwamsg->submission) {
        vote_refused(conv, gwamsg->messageId, gwamsg->submission);
    }
    if (gwamsg->text == NULL || *gwamsg->text == '\0') {
        gowhatsapp_pidgin_remove_message_widget(conv, gwamsg->messageId);
    } else {
        gowhatsapp_pidgin_show_poll(conv, gwamsg->messageId, gwamsg->text);
    }
}

// A message deleted, if a poll, is voted in no more, however the deletion is shown
void gowhatsapp_hide_poll(gowhatsapp_message_t *gwamsg) {
    PurpleConversation *conv = purple_find_conversation_with_account(gwamsg->isGroup ? PURPLE_CONV_TYPE_CHAT : PURPLE_CONV_TYPE_IM, gwamsg->remoteJid, gwamsg->account);
    if (conv != NULL) {
        gowhatsapp_pidgin_remove_message_widget(conv, gwamsg->messageId);
    }
}
