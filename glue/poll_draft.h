#pragma once

#include <glib.h>

/*
 * A poll as the user makes it, before it is sent: of no protocol, as tdlib-purple's PollDraft
 * (poll-draft.h), of which WhatsApp takes the question, the answers, and whether several may be chosen.
 */
typedef struct {
    char *question;
    GPtrArray *options; // of char *, empty ones left out
    gboolean multiple_answers;
} gowhatsapp_poll_draft;

// What the protocol allows; a limit of 0 is not known, and not checked.
typedef struct {
    unsigned question_length;
    unsigned option_length;
    unsigned max_options;
} gowhatsapp_poll_limits;

gowhatsapp_poll_draft *gowhatsapp_poll_draft_new(void);
void gowhatsapp_poll_draft_free(gowhatsapp_poll_draft *draft);

/*
 * What is wrong with the draft, for the user to put right, or NULL: the protocol's own checks
 * may still refuse it, but not for anything said here. The caller frees it.
 */
char *gowhatsapp_check_poll_draft(const gowhatsapp_poll_draft *draft, const gowhatsapp_poll_limits *limits);
