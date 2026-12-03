#include "gowhatsapp.h"
#include "constants.h"
#include "libwhatsmeow.h"
#include "pidgin_edit.h"
#include <glib/gstdio.h>

/*
 * Forwarding a message, as tdlib-purple does: where to, asked in a list of the buddy list's
 * buddies and chats of every connected account, and the chats open, several to be ticked. To a
 * chat of this account, WhatsApp forwards it (forward.go); elsewhere, its text is sent said to be
 * forwarded from its sender, and its file after it, where the account takes files from a buddy.
 */

typedef struct {
    char *account_name;
    char *protocol_id;
    gboolean is_chat;
    char *name;
    char *label;
    char *details; // a group's members, NULL if not known
} destination;

typedef struct {
    PurpleAccount *account;
    char *chat;
    char *id;
    GPtrArray *destinations;
} forward_request;

static void destination_free(gpointer data) {
    destination *to = data;
    g_free(to->account_name);
    g_free(to->protocol_id);
    g_free(to->name);
    g_free(to->label);
    g_free(to->details);
    g_free(to);
}

static void forward_request_free(forward_request *request) {
    g_free(request->chat);
    g_free(request->id);
    g_ptr_array_free(request->destinations, TRUE);
    g_free(request);
}

static gboolean is_ours(PurpleAccount *account) {
    return purple_strequal(purple_account_get_protocol_id(account), GOWHATSAPP_PRPL_ID);
}

static void add_destination(GPtrArray *list, PurpleAccount *account, gboolean is_chat, const char *name, const char *alias) {
    if (account == NULL || !purple_account_is_connected(account) || name == NULL || *name == '\0') {
        return;
    }
    for (guint i = 0; i < list->len; i++) {
        destination *to = g_ptr_array_index(list, i);
        if (to->is_chat == is_chat && purple_strequal(to->name, name) && purple_strequal(to->account_name, purple_account_get_username(account)) &&
            purple_strequal(to->protocol_id, purple_account_get_protocol_id(account))) {
            return;
        }
    }
    int kind = is_chat && is_ours(account) ? gowhatsapp_go_group_kind(account, (char *)name) : 0;
    if (kind == 1) {
        // a community's own group takes no messages: its announcements group, or its groups, do
        return;
    }
    destination *to = g_new0(destination, 1);
    to->account_name = g_strdup(purple_account_get_username(account));
    to->protocol_id = g_strdup(purple_account_get_protocol_id(account));
    to->is_chat = is_chat;
    to->name = g_strdup(name);
    // a community's announcements group has the community's name
    // another account's is named after, in destinations()
    to->label = g_strdup_printf("%s%s", alias != NULL && *alias != '\0' ? alias : name, kind == 2 ? " \xe2\x80\x94 announcements" : "");
    if (is_chat && is_ours(account)) {
        // told apart by their members, as the phone app does: groups are often called alike
        char *members = gowhatsapp_go_group_members(account, (char *)name);
        to->details = g_strdup(members);
        free(members);
    }
    g_ptr_array_add(list, to);
}

// Labels alike, as two buddies of one alias, told apart by the names, then by the protocols: purple's list tells its items by their labels
static void make_labels_unique(GPtrArray *list, gboolean by_name) {
    // all those alike first, then each told apart: told apart at once, the first would no longer be like the others
    gboolean *alike = g_new0(gboolean, list->len);
    for (guint i = 0; i < list->len; i++) {
        destination *to = g_ptr_array_index(list, i);
        for (guint j = 0; j < list->len && !alike[i]; j++) {
            alike[i] = j != i && purple_strequal(((destination *)g_ptr_array_index(list, j))->label, to->label);
        }
    }
    for (guint i = 0; i < list->len; i++) {
        destination *to = g_ptr_array_index(list, i);
        if (alike[i]) {
            char *label = g_strdup_printf("%s [%s]", to->label, by_name ? to->name : to->protocol_id);
            g_free(to->label);
            to->label = label;
        }
    }
    g_free(alike);
}

static gint by_label(gconstpointer a, gconstpointer b) {
    const destination *x = *(destination **)a, *y = *(destination **)b;
    return g_utf8_collate(x->label, y->label);
}

// Those of the buddy list, and the chats open; a closed chat of the buddy list only of the source account, which can enter it
static GPtrArray *destinations(PurpleAccount *source) {
    GPtrArray *list = g_ptr_array_new_with_free_func(destination_free);
    for (PurpleBlistNode *group = purple_blist_get_root(); group != NULL; group = purple_blist_node_get_sibling_next(group)) {
        for (PurpleBlistNode *node = purple_blist_node_get_first_child(group); node != NULL; node = purple_blist_node_get_sibling_next(node)) {
            if (PURPLE_BLIST_NODE_IS_CHAT(node)) {
                PurpleChat *chat = PURPLE_CHAT(node);
                PurpleAccount *account = purple_chat_get_account(chat);
                PurpleConnection *gc = purple_account_get_connection(account);
                PurplePlugin *prpl = gc != NULL ? purple_connection_get_prpl(gc) : NULL;
                PurplePluginProtocolInfo *info = prpl != NULL ? PURPLE_PLUGIN_PROTOCOL_INFO(prpl) : NULL;
                // another account's chat only while it is open: it is reachable then
                if (account == source && is_ours(account) && info != NULL && info->get_chat_name != NULL) {
                    char *name = info->get_chat_name(purple_chat_get_components(chat));
                    add_destination(list, account, TRUE, name, purple_chat_get_name(chat));
                    g_free(name);
                }
            } else if (PURPLE_BLIST_NODE_IS_CONTACT(node)) {
                for (PurpleBlistNode *child = purple_blist_node_get_first_child(node); child != NULL; child = purple_blist_node_get_sibling_next(child)) {
                    if (PURPLE_BLIST_NODE_IS_BUDDY(child)) {
                        PurpleBuddy *buddy = PURPLE_BUDDY(child);
                        add_destination(list, purple_buddy_get_account(buddy), FALSE, purple_buddy_get_name(buddy), purple_buddy_get_alias(buddy));
                    }
                }
            }
        }
    }
    for (GList *c = purple_get_chats(); c != NULL; c = c->next) {
        PurpleConversation *conv = c->data;
        add_destination(list, purple_conversation_get_account(conv), TRUE, purple_conversation_get_name(conv), purple_conversation_get_title(conv));
    }
    // the source account's are its own, others' are named after their accounts
    for (guint i = 0; i < list->len; i++) {
        destination *to = g_ptr_array_index(list, i);
        if (!purple_strequal(to->account_name, purple_account_get_username(source)) || !purple_strequal(to->protocol_id, purple_account_get_protocol_id(source))) {
            char *label = g_strdup_printf("%s (%s)", to->label, to->account_name);
            g_free(to->label);
            to->label = label;
        }
    }
    make_labels_unique(list, TRUE);
    make_labels_unique(list, FALSE);
    g_ptr_array_sort(list, by_label);
    return list;
}

static PurpleConversation *find_chat(PurpleAccount *account, const char *chat) {
    PurpleConversation *conv = purple_find_conversation_with_account(PURPLE_CONV_TYPE_CHAT, chat, account);
    return conv != NULL ? conv : purple_find_conversation_with_account(PURPLE_CONV_TYPE_IM, chat, account);
}

// Said in the conversation the message is in, if open; in the debug log either way
static void forward_failed(PurpleAccount *account, const char *chat, const char *text) {
    purple_debug_warning(GOWHATSAPP_NAME, "%s\n", text);
    PurpleConversation *conv = find_chat(account, chat);
    if (conv != NULL) {
        char *html = g_markup_escape_text(text, -1);
        purple_conversation_write(conv, NULL, html, PURPLE_MESSAGE_ERROR | PURPLE_MESSAGE_NO_LOG, time(NULL));
        g_free(html);
    }
}

// Whether the account's protocol can send the buddy a file
static gboolean can_send_file(PurpleAccount *account, const char *who) {
    PurpleConnection *gc = purple_account_get_connection(account);
    PurplePlugin *prpl = gc != NULL ? purple_connection_get_prpl(gc) : NULL;
    PurplePluginProtocolInfo *info = prpl != NULL ? PURPLE_PLUGIN_PROTOCOL_INFO(prpl) : NULL;
    return info != NULL && info->send_file != NULL && (info->can_receive_file == NULL || info->can_receive_file(gc, who));
}

static void forward_elsewhere(forward_request *request, const destination *to) {
    char *reason = NULL;
    int has_file = 0;
    PurpleAccount *account = purple_accounts_find(to->account_name, to->protocol_id);
    char *html = gowhatsapp_go_forward_text(request->account, request->chat, request->id, &has_file);
    PurpleConversation *conv = NULL;
    if (account == NULL || !purple_account_is_connected(account)) {
        reason = "the account is not connected";
    } else if (html == NULL) {
        reason = "it has neither text nor a file";
    } else {
        conv = purple_find_conversation_with_account(to->is_chat ? PURPLE_CONV_TYPE_CHAT : PURPLE_CONV_TYPE_IM, to->name, account);
        if (conv == NULL && !to->is_chat) {
            conv = purple_conversation_new(PURPLE_CONV_TYPE_IM, account, to->name);
        }
        if (conv == NULL) {
            reason = "the chat is no longer open";
        }
    }
    if (reason != NULL) {
        char *text = g_strdup_printf("The message was not forwarded to %s: %s", to->label, reason);
        forward_failed(request->account, request->chat, text);
        g_free(text);
        g_free(html);
        return;
    }
    purple_debug_info(GOWHATSAPP_NAME, "Forwarding message %s to %s of %s.\n", request->id, to->name, to->account_name);
    if (to->is_chat) {
        purple_conv_chat_send(PURPLE_CONV_CHAT(conv), html);
    } else {
        purple_conv_im_send(PURPLE_CONV_IM(conv), html);
    }
    g_free(html);
    if (!has_file) {
        return;
    }
    if (to->is_chat || !can_send_file(account, to->name)) {
        char *text = g_strdup_printf("The file of the message was not forwarded to %s: files cannot be sent there.", to->label);
        forward_failed(request->account, request->chat, text);
        g_free(text);
        return;
    }
    gowhatsapp_go_forward_file(request->account, request->chat, request->id, (char *)purple_user_dir(), account, to->name, to->label);
}

static void forward_to(forward_request *request, const destination *to);

static void forward_chosen(void *data, PurpleRequestFields *fields) {
    forward_request *request = data;
    PurpleRequestField *field = purple_request_fields_get_field(fields, "to");
    if (g_list_find(purple_accounts_get_all(), request->account) != NULL && purple_account_is_connected(request->account) && field != NULL) {
        for (GList *selected = purple_request_field_list_get_selected(field); selected != NULL; selected = selected->next) {
            const destination *to = purple_request_field_list_get_data(field, selected->data);
            if (to == NULL) {
                continue;
            }
            forward_to(request, to);
        }
    }
    forward_request_free(request);
}

static void forward_cancelled(void *data, PurpleRequestFields *fields) {
    forward_request_free(data);
}

static void forward_to(forward_request *request, const destination *to) {
    if (g_ascii_strcasecmp(to->account_name, purple_account_get_username(request->account)) == 0 && purple_strequal(to->protocol_id, GOWHATSAPP_PRPL_ID)) {
        gowhatsapp_go_forward(request->account, request->chat, request->id, to->name, to->label);
    } else {
        forward_elsewhere(request, to);
    }
}

static void forward_picked(GArray *indices, gpointer data) {
    forward_request *request = data;
    if (g_list_find(purple_accounts_get_all(), request->account) == NULL || !purple_account_is_connected(request->account)) {
        return;
    }
    for (guint i = 0; i < indices->len; i++) {
        int index = g_array_index(indices, int, i);
        if (index >= 0 && (guint)index < request->destinations->len) {
            forward_to(request, g_ptr_array_index(request->destinations, index));
        }
    }
}

static void forward_request_destroy(gpointer data) {
    forward_request_free(data);
}

void gowhatsapp_ask_forward(PurpleAccount *account, const char *chat, const char *id) {
    GPtrArray *list = destinations(account);
    if (list->len == 0) {
        g_ptr_array_free(list, TRUE);
        forward_failed(account, chat, "Nowhere to forward the message to: the buddy list is empty.");
        return;
    }
    forward_request *request = g_new0(forward_request, 1);
    request->account = account;
    request->chat = g_strdup(chat);
    request->id = g_strdup(id);
    request->destinations = list;
    // Pidgin's dialog searches the list; elsewhere, the list is as libpurple shows it
    const char **labels = g_new0(const char *, list->len + 1);
    const char **details = g_new0(const char *, list->len + 1);
    for (guint i = 0; i < list->len; i++) {
        labels[i] = ((destination *)g_ptr_array_index(list, i))->label;
        details[i] = ((destination *)g_ptr_array_index(list, i))->details;
    }
    gboolean asked = gowhatsapp_pidgin_choose_from_list("Forward the message", "To whom, or to which chats? Tick several to forward it to each.",
        labels, details, list->len, forward_picked, request, forward_request_destroy);
    g_free(labels);
    g_free(details);
    if (asked) {
        return;
    }
    PurpleRequestFields *fields = purple_request_fields_new();
    PurpleRequestFieldGroup *group = purple_request_field_group_new(NULL);
    PurpleRequestField *field = purple_request_field_list_new("to", "To");
    purple_request_field_list_set_multi_select(field, TRUE);
    for (guint i = 0; i < list->len; i++) {
        destination *to = g_ptr_array_index(list, i);
        // one line each: the members after the label
        char *label = to->details != NULL ? g_strdup_printf("%s: %s", to->label, to->details) : g_strdup(to->label);
        purple_request_field_list_add(field, label, to);
        g_free(label);
    }
    purple_request_field_group_add_field(group, field);
    purple_request_fields_add_group(fields, group);
    purple_request_fields(purple_connections_get_handle(), "Forward the message", "To whom, or to which chats?",
        "Pick several with Ctrl to forward it to each.", fields,
        "_Forward", G_CALLBACK(forward_chosen), "_Cancel", G_CALLBACK(forward_cancelled),
        account, NULL, find_chat(account, chat), request);
}

/*
 * A file downloaded to be forwarded, by its path, until its transfer ends: then it goes, with its
 * directory, and a transfer cancelled or failed is told where the forward was asked for.
 */
typedef struct {
    PurpleAccount *account;
    char *chat;
    char *label;
} staged_file;

static GHashTable *staged = NULL;

static void staged_file_free(gpointer data) {
    staged_file *file = data;
    g_free(file->chat);
    g_free(file->label);
    g_free(file);
}

static void remove_staged(const char *path) {
    g_unlink(path);
    char *directory = g_path_get_dirname(path);
    g_rmdir(directory);
    g_free(directory);
}

static void staged_transfer_ended(PurpleXfer *xfer, gpointer data) {
    const char *path = purple_xfer_get_local_filename(xfer);
    staged_file *file = path != NULL && staged != NULL ? g_hash_table_lookup(staged, path) : NULL;
    if (file == NULL) {
        return;
    }
    if (!GPOINTER_TO_INT(data) && g_list_find(purple_accounts_get_all(), file->account) != NULL) {
        char *text = g_strdup_printf("The file of the message was not forwarded to %s: its transfer was cancelled or failed.", file->label);
        forward_failed(file->account, file->chat, text);
        g_free(text);
    }
    remove_staged(path);
    g_hash_table_remove(staged, path);
}

void gowhatsapp_forward_init(PurplePlugin *plugin) {
    void *handle = purple_xfers_get_handle();
    purple_signal_connect(handle, "file-send-complete", plugin, PURPLE_CALLBACK(staged_transfer_ended), GINT_TO_POINTER(TRUE));
    purple_signal_connect(handle, "file-send-cancel", plugin, PURPLE_CALLBACK(staged_transfer_ended), GINT_TO_POINTER(FALSE));
}

// the message's strings are freed by the caller
void gowhatsapp_forward_file(gowhatsapp_message_t *gwamsg) {
    PurpleAccount *to_account = gwamsg->blob;
    if (g_list_find(purple_accounts_get_all(), to_account) != NULL && purple_account_is_connected(to_account)) {
        purple_debug_info(GOWHATSAPP_NAME, "Sending %s to %s.\n", gwamsg->text, gwamsg->senderJid);
        if (staged == NULL) {
            staged = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, staged_file_free);
        }
        staged_file *file = g_new0(staged_file, 1);
        file->account = gwamsg->account;
        file->chat = g_strdup(gwamsg->remoteJid);
        file->label = g_strdup(gwamsg->name);
        g_hash_table_replace(staged, g_strdup(gwamsg->text), file);
        serv_send_file(purple_account_get_connection(to_account), gwamsg->senderJid, gwamsg->text);
    } else {
        char *text = g_strdup_printf("The file of the message was not forwarded to %s: the account is not connected", gwamsg->name);
        forward_failed(gwamsg->account, gwamsg->remoteJid, text);
        g_free(text);
        remove_staged(gwamsg->text);
    }
}
