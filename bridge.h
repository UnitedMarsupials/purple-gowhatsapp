#pragma once

#include <purple.h> // for PurpleAccount, PurpleXfer
#include <time.h> // for time_t
#include <stdint.h> // for uint64_t and uintptr_t

// no real reason to do this, I just think it is cool
// https://stackoverflow.com/questions/9907160/how-to-convert-enum-names-to-string-in-c
#define GENERATE_STRING(STRING) #STRING,

#define FOREACH_MESSAGE_TYPE(MESSAGE_TYPE) \
    MESSAGE_TYPE(none) \
    MESSAGE_TYPE(error) \
    MESSAGE_TYPE(log) \
    MESSAGE_TYPE(login) \
    MESSAGE_TYPE(pairing_succeeded) \
    MESSAGE_TYPE(credentials) \
    MESSAGE_TYPE(connected) \
    MESSAGE_TYPE(disconnected) \
    MESSAGE_TYPE(system) \
    MESSAGE_TYPE(name) \
    MESSAGE_TYPE(presence) \
    MESSAGE_TYPE(typing) \
    MESSAGE_TYPE(typing_stopped) \
    MESSAGE_TYPE(text) \
    MESSAGE_TYPE(attachment) \
    MESSAGE_TYPE(profile_picture) \
    MESSAGE_TYPE(group) \
    MESSAGE_TYPE(media) \
    MESSAGE_TYPE(media_variant) \
    MESSAGE_TYPE(media_verdict) \
    MESSAGE_TYPE(edit) \
    MESSAGE_TYPE(reactions) \
    MESSAGE_TYPE(poll) \
    MESSAGE_TYPE(deletion) \
    MESSAGE_TYPE(history_log) \
    MESSAGE_TYPE(chat_action) \
    MESSAGE_TYPE(info) \
    MESSAGE_TYPE(blocked) \
    MESSAGE_TYPE(forward_file) \
    MESSAGE_TYPE(group_update) \
    MESSAGE_TYPE(invite) \
    MESSAGE_TYPE(read_elsewhere) \
    MESSAGE_TYPE(max) \

#define GENERATE_MESSAGE_ENUM(ENUM) gowhatsapp_message_type_##ENUM,

enum gowhatsapp_message_type {
    FOREACH_MESSAGE_TYPE(GENERATE_MESSAGE_ENUM)
};

// done on another device to a chat (gowhatsapp_message_type_chat_action, the subtype)
enum gowhatsapp_chat_action {
    gowhatsapp_chat_action_delete_for_me = 0, // a message, messageId, deleted for us
    gowhatsapp_chat_action_clear,             // the chat emptied
    gowhatsapp_chat_action_delete,            // the chat deleted
};

#define FOREACH_ATTACHMENT_TYPE(ATTACHMENT_TYPE) \
    ATTACHMENT_TYPE(none) \
    ATTACHMENT_TYPE(image) \
    ATTACHMENT_TYPE(video) \
    ATTACHMENT_TYPE(audio) \
    ATTACHMENT_TYPE(document) \
    ATTACHMENT_TYPE(sticker) \
    ATTACHMENT_TYPE(preview) \
    ATTACHMENT_TYPE(max) \

#define GENERATE_ATTACHMENT_ENUM(ENUM) gowhatsapp_attachment_type_##ENUM,

enum gowhatsapp_attachment_type {
    FOREACH_ATTACHMENT_TYPE(GENERATE_ATTACHMENT_ENUM)
};

// what was found in a medium's file
#define GOWHATSAPP_VERDICT_WITHHOLD 1 // not opened as it is downloaded
#define GOWHATSAPP_VERDICT_UNCLICKABLE 2 // not linked: its path is given instead
// Subtypes of a text message: a live message just arrived, a history message
// is an old one replayed from the primary device and is displayed as such.
enum gowhatsapp_text_subtype {
    gowhatsapp_text_subtype_live = 0,
    gowhatsapp_text_subtype_history,
};

// Structure to communicate go → purple.
// This holds all data for incoming messages, error messages, login data, etc.
// NOTE: If the cgo and gcc compilers disagree on padding or alignment, chaos will ensue.
struct gowhatsapp_message {
    PurpleAccount *account; /// pointer identifying the account
    char *remoteJid; /// conversation identifier (may be a single contact or a group)
    char *senderJid; /// message author's identifier (useful in group chats)
    char *messageId; /// message ID
    char *text; /// the message payload (interpretation depends on type)
    char *pairing_code; /// 6-character pairing code
    char *pairing_qrdata; /// the pairing QR-code raw data
    char *pairing_qrterminal; /// graphical QR for printing on a terminal
    char *name; /// remote user's name (chosen by them)
    void *blob; /// binary payload (used for image of pairing QR code PNG and profile pictures)
    size_t blobsize; /// size of binary payload in bytes
    time_t timestamp; /// timestamp the message was sent(?)
    time_t original_timestamp; /// of an edit: when the message edited was sent (0 if not known)
    char **participants; /// list of participants (for group chats)
    char msgtype; /// message type – see above
    char subtype; /// loglevel, error severity, attachment type, online-state, or a system message only for an open conversation (1)
    char isGroup; /// this is a group chat message
    char isOutgoing; /// this is an outgoing message (echo sent from this instance, indicating success on sending – this is *not* ifFromMe)
    // everything related to attachments:
    char *filename;
    char *extension; /// including the dot
    char *mimetype;
    char *hash_hex;
    uint64_t filesize;
    uintptr_t download_handle; // a reference to the structure needed for the actual download
    uint32_t width; /// of a picture or video, as sent
    uint32_t height;
    char hasCover; /// a video or document has a cover to download, bigger than the thumbnail in blob
    uint32_t thumbnailWidth; /// the thumbnail in blob, decoded into RGBA pixels
    uint32_t thumbnailHeight;
    char **variants; /// the forms a medium can be downloaded in, each "key<TAB>description<TAB>sha256<TAB>MIME type<TAB>addition to the file name<TAB>note"
    char verdict; /// what was found in a medium's file, GOWHATSAPP_VERDICT_... bits; its note is in name
    char *local_path; /// a picture's file, downloaded before
    int submission; /// of a poll drawn anew: which vote of ours was refused, as numbered in the window (0 for none)
};
typedef struct gowhatsapp_message gowhatsapp_message_t;

// for feeding messages from go into purple
extern void gowhatsapp_process_message_bridge(gowhatsapp_message_t gwamsg);

// for processing the messages in purple
extern gboolean process_message_bridge(gpointer data);

// for looking up all of an account's aliases at once
extern char ** gowhatsapp_blist_aliases(PurpleAccount *account);

// for checking if the account exists before trying to read settings from it
extern int gowhatsapp_account_exists(PurpleAccount *account);
extern const char *gowhatsapp_icons_setting(PurpleAccount *account);

// whether Pidgin's conversation window shows media, other forms of them included (see glue/pidgin_ui.c)
extern gboolean gowhatsapp_pidgin_ui_available(void);

// for releasing the memory of a message struct
void gowhatsapp_free_message(gowhatsapp_message_t *gwamsg);

// for ending the transfer of a file sent, once its message is sent or not (an empty error)
extern void gowhatsapp_send_file_done(uintptr_t xfer, char *error);

// for looking up alias locally
extern const char * gowhatsapp_blist_get_alias(PurpleAccount *account, const char *who);

// whether a message deleted for everyone, one's own or another's, is wiped from the logs, as set for the chat
extern gboolean gowhatsapp_wipes_deleted(PurpleAccount *account, const char *chat, gboolean isGroup, gboolean own);

// the note leading to an edited message's versions, for its deletion's notice; NULL where none open
extern char *gowhatsapp_versions_note(PurpleAccount *account, const char *chat, const char *id);