#include "gowhatsapp.h"
#include "libwhatsmeow.h"

/*
 * libpurple's "Block" and "Unblock" of a contact: done on WhatsApp, purple's list of those
 * blocked changed by libpurple itself.
 */
void gowhatsapp_add_deny(PurpleConnection *pc, const char *who) {
    gowhatsapp_go_block(purple_connection_get_account(pc), (char *)who, 1);
}

void gowhatsapp_rem_deny(PurpleConnection *pc, const char *who) {
    gowhatsapp_go_block(purple_connection_get_account(pc), (char *)who, 0);
}

/*
 * WhatsApp's list of those blocked, as it is or as it changed: purple's follows it, locally only,
 * as it is WhatsApp's already.
 */
void gowhatsapp_handle_blocked(gowhatsapp_message_t *gwamsg) {
    PurpleAccount *account = gwamsg->account;
    if (gwamsg->subtype == 2) {
        // the whole list: those no longer in it unblocked, those in it blocked
        GSList *unblocked = NULL;
        for (GSList *denied = account->deny; denied != NULL; denied = denied->next) {
            gboolean listed = FALSE;
            for (char **jid = gwamsg->participants; jid != NULL && *jid != NULL && !listed; jid++) {
                listed = purple_strequal(*jid, denied->data);
            }
            if (!listed) {
                unblocked = g_slist_prepend(unblocked, g_strdup(denied->data));
            }
        }
        for (GSList *jid = unblocked; jid != NULL; jid = jid->next) {
            purple_privacy_deny_remove(account, jid->data, TRUE);
        }
        g_slist_free_full(unblocked, g_free);
        for (char **jid = gwamsg->participants; jid != NULL && *jid != NULL; jid++) {
            purple_privacy_deny_add(account, *jid, TRUE);
        }
    } else if (gwamsg->subtype == 1) {
        purple_privacy_deny_add(account, gwamsg->remoteJid, TRUE);
    } else {
        purple_privacy_deny_remove(account, gwamsg->remoteJid, TRUE);
    }
}
