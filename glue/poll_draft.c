#include "poll_draft.h"
#include <string.h>

gowhatsapp_poll_draft *gowhatsapp_poll_draft_new(void) {
    gowhatsapp_poll_draft *draft = g_new0(gowhatsapp_poll_draft, 1);
    draft->options = g_ptr_array_new_with_free_func(g_free);
    return draft;
}

void gowhatsapp_poll_draft_free(gowhatsapp_poll_draft *draft) {
    if (draft == NULL) {
        return;
    }
    g_free(draft->question);
    g_ptr_array_free(draft->options, TRUE);
    g_free(draft);
}

static gboolean is_blank(const char *text) {
    return text == NULL || text[strspn(text, " \t\r\n")] == '\0';
}

static unsigned length(const char *text) {
    return text != NULL ? g_utf8_strlen(text, -1) : 0;
}

char *gowhatsapp_check_poll_draft(const gowhatsapp_poll_draft *draft, const gowhatsapp_poll_limits *limits) {
    if (is_blank(draft->question)) {
        return g_strdup("Ask a question.");
    }
    if (limits->question_length && length(draft->question) > limits->question_length) {
        return g_strdup_printf("The question is too long: at most %u characters.", limits->question_length);
    }
    if (draft->options->len < 2) {
        return g_strdup("Give at least two answers to choose from.");
    }
    if (limits->max_options && draft->options->len > limits->max_options) {
        return g_strdup_printf("Too many answers: at most %u.", limits->max_options);
    }
    for (guint i = 0; i < draft->options->len; i++) {
        const char *option = g_ptr_array_index(draft->options, i);
        if (is_blank(option)) {
            return g_strdup_printf("Answer %u is empty.", i + 1);
        }
        if (limits->option_length && length(option) > limits->option_length) {
            return g_strdup_printf("Answer %u is too long: at most %u characters.", i + 1, limits->option_length);
        }
        for (guint j = 0; j < i; j++) {
            if (strcmp(option, g_ptr_array_index(draft->options, j)) == 0) {
                return g_strdup_printf("Answer %u is given twice.", i + 1);
            }
        }
    }
    return NULL;
}
