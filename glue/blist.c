#include "gowhatsapp.h"
#include "constants.h"
#include "libwhatsmeow.h" // for gowhatsapp_go_subscribe_presence

/*
 * The group of those who wrote, but are not in the phone's address book, as tdlib-purple has one
 * for strangers: they go there until they are, and then into the account's group.
 */
#define STRANGERS_GROUP "Whatsapp: not in contacts"

static PurpleGroup *get_strangers_group(void) {
    PurpleGroup *group = purple_blist_find_group(STRANGERS_GROUP);
    if (!group) {
        group = purple_group_new(STRANGERS_GROUP); // MEMCHECK: caller takes ownership
        purple_blist_add_group(group, NULL);
    }
    return group;
}

/*
 * A buddy in the strangers' group, now in the phone's address book, goes into the account's
 * group; one the user put elsewhere stays there.
 */
void gowhatsapp_buddy_in_contacts(PurpleAccount *account, const char *identifier) {
    PurpleBuddy *buddy = purple_blist_find_buddy(account, identifier);
    PurpleGroup *group = buddy != NULL ? purple_buddy_get_group(buddy) : NULL;
    if (group != NULL && purple_strequal(purple_group_get_name(group), STRANGERS_GROUP)) {
        purple_blist_add_buddy(buddy, NULL, gowhatsapp_get_purple_group(), NULL);
    }
}

PurpleGroup * gowhatsapp_get_purple_group() {
    PurpleGroup *group = purple_blist_find_group("Whatsapp");
    if (!group) {
        group = purple_group_new("Whatsapp"); // MEMCHECK: caller takes ownership
        purple_blist_add_group(group, NULL);
    }
    return group;
}

void gowhatsapp_assume_buddy_away(PurpleAccount *account, PurpleBuddy *buddy) {
    g_return_if_fail(buddy != NULL);

    if (purple_account_get_bool(account, GOWHATSAPP_FAKE_ONLINE_OPTION, TRUE)) {
        purple_prpl_got_user_status(account, buddy->name, GOWHATSAPP_STATUS_STR_AWAY, NULL);
        purple_prpl_got_user_status(account, buddy->name, GOWHATSAPP_STATUS_STR_MOBILE, NULL);
    }
}

/*
 * All buddies are displayed as "away" after connecting. The front-end updates its list at each change
 * of a buddy it shows. Pidgin also puts the buddy in its place again, going through the group from the
 * top, which takes some milliseconds each in a group of some hundred: together that kept it from
 * answering for several seconds. Therefore it is done in turns of ASSUME_AWAY_TURN_MS, with a pause
 * after each, in which the front-end goes on.
 */
#define ASSUME_AWAY_TURN_MS 20
#define ASSUME_AWAY_PAUSE_MS 40

static gboolean assume_some_away(gpointer data) {
    PurpleAccount *account = data;
    WhatsappProtocolData *wpd = purple_connection_get_protocol_data(purple_account_get_connection(account));
    // GLib 2.24, as bundled for Windows, has no g_get_monotonic_time, nor g_slist_free_full
    GTimer *timer = g_timer_new();
    while (wpd->assume_away != NULL && g_timer_elapsed(timer, NULL) * 1000 < ASSUME_AWAY_TURN_MS) {
        char *name = wpd->assume_away->data;
        wpd->assume_away = g_slist_delete_link(wpd->assume_away, wpd->assume_away);
        PurpleBuddy *buddy = purple_blist_find_buddy(account, name); // may be removed by now
        // one WhatsApp told about in the meantime has a real status
        if (buddy != NULL && !PURPLE_BUDDY_IS_ONLINE(buddy)) {
            purple_prpl_got_user_status(account, name, GOWHATSAPP_STATUS_STR_AWAY, NULL);
        }
        g_free(name);
    }
    g_timer_destroy(timer);
    if (wpd->assume_away != NULL) {
        return TRUE;
    }
    wpd->assume_away_timer = 0;
    return FALSE;
}

/*
 * To be called before the connection is regarded as connected: the front-end does not show
 * the account's buddies yet, and the change costs next to nothing.
 */
void gowhatsapp_assume_all_mobile(PurpleAccount *account) {
    if (!purple_account_get_bool(account, GOWHATSAPP_FAKE_ONLINE_OPTION, TRUE)) {
        return;
    }
    for (GSList *buddies = purple_find_buddies(account, NULL); buddies != NULL; buddies = g_slist_delete_link(buddies, buddies)) {
        purple_prpl_got_user_status(account, purple_buddy_get_name(buddies->data), GOWHATSAPP_STATUS_STR_MOBILE, NULL);
    }
}

void gowhatsapp_assume_all_away(PurpleAccount *account) {
    WhatsappProtocolData *wpd = purple_connection_get_protocol_data(purple_account_get_connection(account));
    if (wpd == NULL || !purple_account_get_bool(account, GOWHATSAPP_FAKE_ONLINE_OPTION, TRUE)) {
        return;
    }
    gowhatsapp_assume_all_stop(wpd);
    wpd->assume_away = purple_find_buddies(account, NULL);
    for (GSList *buddy = wpd->assume_away; buddy != NULL; buddy = buddy->next) {
        buddy->data = g_strdup(purple_buddy_get_name(buddy->data)); // MEMCHECK: released in assume_some_away or gowhatsapp_assume_all_stop
    }
    if (wpd->assume_away != NULL) {
        wpd->assume_away_timer = purple_timeout_add(ASSUME_AWAY_PAUSE_MS, assume_some_away, account);
    }
}

void gowhatsapp_assume_all_stop(WhatsappProtocolData *wpd) {
    if (wpd->assume_away_timer != 0) {
        purple_timeout_remove(wpd->assume_away_timer);
        wpd->assume_away_timer = 0;
    }
    g_slist_foreach(wpd->assume_away, (GFunc)g_free, NULL);
    g_slist_free(wpd->assume_away);
    wpd->assume_away = NULL;
}

/*
 * Ensure buddy in the buddy list.
 * Updates alias non-destructively.
 * 
 * identifier is the username (purple who)
 * name is the human readable name (purple alias).
 */
PurpleBuddy * gowhatsapp_ensure_buddy_in_blist(PurpleAccount *account, const char *identifier, const char *name) {
    if (purple_str_has_suffix(identifier, "@lid")) {
        // TODO: combine into existing non-hidden buddy
        return NULL;
    }

    PurpleBuddy *buddy = purple_blist_find_buddy(account, identifier);

    if (!buddy) {
        // a stranger who writes goes with the others not in the phone's address book
        PurpleGroup *group = gowhatsapp_go_in_contacts(account, (char *)identifier) ? gowhatsapp_get_purple_group() : get_strangers_group();
        buddy = purple_buddy_new(account, identifier, name); // MEMCHECK: blist takes ownership
        purple_blist_add_buddy(buddy, NULL, group, NULL);
        gowhatsapp_subscribe_presence_updates(account, buddy);
    }

    // update name after checking against local alias and persisted name
    if (name != NULL && *name) {
        const char *local_alias = purple_buddy_get_alias(buddy);
        const char *server_alias = purple_blist_node_get_string(&buddy->node, "server_alias");
        if (local_alias == NULL) {
            // if no local alias exists, use the provided one
            purple_blist_alias_buddy(buddy, name);
        }
        if (!purple_strequal(local_alias, name) && !purple_strequal(server_alias, name)) {
            purple_serv_got_alias(purple_account_get_connection(account), identifier, name); // this sets buddy->server_alias, but it is not persisted
            purple_blist_node_set_string(&buddy->node, "server_alias", name); // explicitly persist the new name so there is no name-change reported after a restart
        }
    }

    return buddy;
}

/*
 * This is called after a buddy has been added to the buddy list 
 * (i.e. by manual user interaction).
 */
void gowhatsapp_add_buddy(PurpleConnection *pc, PurpleBuddy *buddy, PurpleGroup *group) {
    PurpleAccount *account = purple_connection_get_account(pc);
    gowhatsapp_assume_buddy_away(account, buddy);
    gowhatsapp_subscribe_presence_updates(account, buddy);
}

/*
 * Calls a function once on each buddy.
 */
void gowhatsapp_for_all_buddies(PurpleAccount *account, void(*func)(PurpleAccount *, PurpleBuddy *)) {
    g_return_if_fail(account != NULL);
    GSList *buddies = purple_find_buddies(account, NULL);
    while (buddies != NULL) {
        func(account, buddies->data);
        buddies = g_slist_delete_link(buddies, buddies);
    }
}

// Group chat related functions

/*
 * Add group chat to blist. Updates existing group chat if found. 
 * Only changes blist if fetch contacts is set.
 */
PurpleChat * gowhatsapp_ensure_group_chat_in_blist(PurpleAccount *account, const char *remoteJid, const char *topic) {
    PurpleChat *chat = purple_blist_find_chat(account, remoteJid);

    if (chat == NULL) {
        GHashTable *comp = g_hash_table_new_full(g_str_hash, g_str_equal, NULL, g_free); // MEMCHECK: purple_chat_new takes ownership
        g_hash_table_insert(comp, "name", g_strdup(remoteJid)); // MEMCHECK: g_strdup'ed string released by GHashTable's value_destroy_func g_free (see above)
        chat = purple_blist_chat_new(account, remoteJid, comp); // MEMCHECK: blist takes ownership // TODO: double check if the middle parameter should be the topic instead
        PurpleGroup *group = gowhatsapp_get_purple_group();
        purple_blist_add_chat(chat, group, NULL);
    }

    if (topic != NULL) {
        purple_blist_alias_chat(chat, topic);
    }

    return chat;
}

/*
 * Find group chat in blist.
 * 
 * This reimplements the default behaviour of purple_blist_find_chat 
 * in libpurple/blist.c and could be removed from here.
 * Difference: purple_blist_find_chat returns NULL when account is not connected.
 * 
 * Largely borrowed from:
 * https://github.com/EionRobb/purple-discord/blob/master/libdiscord.c
 */
PurpleChat * 
gowhatsapp_find_blist_chat(PurpleAccount *account, const char *jid) 
{
    PurpleBlistNode *node;

    for (node = purple_blist_get_root();
        node != NULL;
        node = purple_blist_node_next(node, TRUE)) {
        if (PURPLE_IS_CHAT(node)) {
            PurpleChat *chat = PURPLE_CHAT(node);

            if (purple_chat_get_account(chat) != account) {
                continue;
            }

            GHashTable *components = purple_chat_get_components(chat);
            const gchar *chat_jid = g_hash_table_lookup(components, "name");

            if (purple_strequal(chat_jid, jid)) {
                return chat;
            }
        }
    }

    return NULL;
}

/*
 * Returns the alias of the contact or NULL.
 *
 * The alias is owned by the blist and must not be released.
 */
const char * gowhatsapp_blist_get_alias(PurpleAccount *account, const char *who) {
    PurpleBuddy *buddy = purple_blist_find_buddy(account, who);
    if (buddy == NULL) {
        return NULL;
    } else {
        return purple_buddy_get_alias(buddy);
    }
}