#include "gowhatsapp.h"
#include "libwhatsmeow.h"

/*
 * Sent in the background (send_file_async.go): the transfer started, at its full size while the
 * file is uploaded and its message sent, and ended once the message is sent, or not. A
 * reference is held until then, the transfer cancelled by the user meanwhile or not.
 */
typedef struct {
    PurpleXfer *xfer;
    char *error;
} send_file_outcome;

static gboolean
gowhatsapp_send_file_ended(gpointer data)
{
    send_file_outcome *outcome = data;
    PurpleXfer *xfer = outcome->xfer;
    gowhatsapp_go_send_file_forget((uintptr_t)xfer);
    if (purple_xfer_is_canceled(xfer)) {
        // by the user: the message not sent, or deleted
    } else if (outcome->error != NULL && outcome->error[0] != '\0') {
        purple_xfer_error(purple_xfer_get_type(xfer), purple_xfer_get_account(xfer), purple_xfer_get_remote_user(xfer), outcome->error);
        purple_xfer_cancel_remote(xfer);
    } else {
        purple_xfer_set_completed(xfer, TRUE);
        purple_xfer_end(xfer);
    }
    purple_xfer_unref(xfer);
    free(outcome->error); // from Go's C.CString
    g_free(outcome);
    return G_SOURCE_REMOVE;
}

// from the goroutine sending the file: taken on in the main loop
void
gowhatsapp_send_file_done(uintptr_t xfer, char *error)
{
    send_file_outcome *outcome = g_new0(send_file_outcome, 1);
    outcome->xfer = (PurpleXfer *)xfer;
    outcome->error = error;
    g_idle_add(gowhatsapp_send_file_ended, outcome);
}

static void
gowhatsapp_xfer_send_cancel(PurpleXfer *xfer)
{
    gowhatsapp_go_send_file_cancel((uintptr_t)xfer);
}

static void
gowhatsapp_xfer_send_init(PurpleXfer *xfer)
{
    PurpleAccount *account = purple_xfer_get_account(xfer);
    const char *who = purple_xfer_get_remote_user(xfer);
    const char *filename = purple_xfer_get_local_filename(xfer);
    purple_xfer_ref(xfer);
    purple_xfer_start(xfer, -1, NULL, 0);
    purple_xfer_set_bytes_sent(xfer, purple_xfer_get_size(xfer));
    purple_xfer_update_progress(xfer);
    char *error = gowhatsapp_go_send_file_start(account, (char *)who, (char *)filename, (uintptr_t)xfer);
    if (error != NULL) {
        purple_xfer_error(purple_xfer_get_type(xfer), account, who, error);
        purple_xfer_cancel_local(xfer);
        purple_xfer_unref(xfer);
        free(error); // from Go's C.CString
    }
}

PurpleXfer *
gowhatsapp_new_xfer(PurpleConnection *pc, const char *who)
{
    PurpleAccount *account = purple_connection_get_account(pc);
    PurpleXfer *xfer = purple_xfer_new(account, PURPLE_XFER_TYPE_SEND, who);
    purple_xfer_set_init_fnc(xfer, gowhatsapp_xfer_send_init);
    purple_xfer_set_cancel_send_fnc(xfer, gowhatsapp_xfer_send_cancel);
    return xfer;
}

void
gowhatsapp_send_file(PurpleConnection *pc, const gchar *who, const gchar *filename)
{
    PurpleXfer *xfer = gowhatsapp_new_xfer(pc, who);

    if (filename && *filename) {
        purple_xfer_request_accepted(xfer, filename);
    } else {
        purple_xfer_request(xfer);
    }
}

void
gowhatsapp_chat_send_file(PurpleConnection *pc, int id, const char *filename)
{
    PurpleConversation *conv = purple_find_chat(pc, id);
    if (conv != NULL) {
        const gchar *who = purple_conversation_get_data(conv, "name");
        if (who != NULL) {
            gowhatsapp_send_file(pc, who, (gchar *)filename); // TODO: there should be a group flag here somewhere
        }
    }
    // TODO: display error if conv or who are NULL
}
