/*
 * WhatsApp's polls, as Pidgin makes them: a chat's "New poll..." opens the poll window
 * (pidgin_poll_window.c), and what is made there is sent by send_poll.go.
 */

#include "gowhatsapp.h"
#include "constants.h"
#include "libwhatsmeow.h"
#include "pidgin_poll_window.h"
#include "poll.h"

// as WhatsApp's apps allow
static const gowhatsapp_poll_limits whatsapp_poll_limits = {
    .question_length = 255,
    .option_length = 100,
    .max_options = 12,
};

typedef struct {
    char *username; // the account's, found again on sending, as it may be gone meanwhile
    char *chat;
} poll_target;

static void free_poll_target(gpointer data) {
    poll_target *target = data;
    g_free(target->username);
    g_free(target->chat);
    g_free(target);
}

static char *send_poll(const gowhatsapp_poll_draft *draft, gpointer data) {
    poll_target *target = data;
    PurpleAccount *account = purple_accounts_find(target->username, GOWHATSAPP_PRPL_ID);
    if (account == NULL || !purple_account_is_connected(account)) {
        return g_strdup_printf("Account %s is not connected.", target->username);
    }
    char *error = gowhatsapp_go_send_poll(account, target->chat, draft->question, (char **)draft->options->pdata, draft->options->len, draft->multiple_answers);
    // freed with Go's allocator, which is C's
    char *reason = error != NULL ? g_strdup(error) : NULL;
    free(error);
    return reason;
}

static void new_poll(PurpleBlistNode *node, gpointer data) {
    PurpleAccount *account = NULL;
    const char *chat = NULL;
    const char *alias = NULL;
    if (PURPLE_BLIST_NODE_IS_BUDDY(node)) {
        account = purple_buddy_get_account((PurpleBuddy *)node);
        chat = purple_buddy_get_name((PurpleBuddy *)node);
        alias = purple_buddy_get_contact_alias((PurpleBuddy *)node);
    } else if (PURPLE_BLIST_NODE_IS_CHAT(node)) {
        account = purple_chat_get_account((PurpleChat *)node);
        chat = g_hash_table_lookup(purple_chat_get_components((PurpleChat *)node), "name");
        alias = purple_chat_get_name((PurpleChat *)node);
    }
    if (account == NULL || chat == NULL) {
        return;
    }
    poll_target *target = g_new0(poll_target, 1);
    target->username = g_strdup(purple_account_get_username(account));
    target->chat = g_strdup(chat);
    char *title = g_strdup_printf("New Poll in %s", alias != NULL ? alias : chat);
    if (!gowhatsapp_open_poll_window(title, &whatsapp_poll_limits, send_poll, target, free_poll_target)) {
        free_poll_target(target);
    }
    g_free(title);
}

PurpleMenuAction *gowhatsapp_poll_menu_action(PurpleBlistNode *node) {
    // looked up when first wanted: Pidgin's GTK is there by then
    gowhatsapp_pidgin_poll_window_load();
    if (!gowhatsapp_can_show_poll_window()) {
        return NULL;
    }
    return purple_menu_action_new("New Poll...", PURPLE_CALLBACK(new_poll), NULL, NULL);
}
