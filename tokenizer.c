#include "shell.h"

/* Operator tokens cannot point into the input buffer: a word followed by
   an operator ends with '\0' written over the operator's own byte, and
   ">>" needs two characters. Shared storage solves both. */
static char op_amp[] = "&";
static char op_and[] = "&&";
static char op_pipe[] = "|";
static char op_in[] = "<";
static char op_out[] = ">";
static char op_append[] = ">>";

static int is_delim(char c) {
    return c == ' ' || c == '\t' || c == '&' || c == '|' || c == '<' || c == '>';
}

static int add_token(token_t *tokens, int count, char *text, token_type_t type) {
    if (count >= MAX_ARGS - 1) {
        return -1;
    }
    tokens[count].text = text;
    tokens[count].type = type;
    return count + 1;
}

/* Emit the operator starting at cursor and advance past it. Used when the
   operator begins a token position, so its bytes are still intact. */
static int emit_operator(token_t *tokens, int count, char **cursorp) {
    char *cursor = *cursorp;

    if (*cursor == '&') {
        if (cursor[1] == '&') {
            *cursorp = cursor + 2;
            return add_token(tokens, count, op_and, TOKEN_AND);
        }
        *cursorp = cursor + 1;
        return add_token(tokens, count, op_amp, TOKEN_AMP);
    }
    if (*cursor == '|') {
        *cursorp = cursor + 1;
        return add_token(tokens, count, op_pipe, TOKEN_PIPE);
    }
    if (*cursor == '<') {
        *cursorp = cursor + 1;
        return add_token(tokens, count, op_in, TOKEN_RED_IN);
    }
    if (cursor[1] == '>') {
        *cursorp = cursor + 2;
        return add_token(tokens, count, op_append, TOKEN_RED_APPEND);
    }
    *cursorp = cursor + 1;
    return add_token(tokens, count, op_out, TOKEN_RED_OUT);
}

int tokenize(char *input, token_t *tokens) {
    int count = 0;
    char *cursor = input;

    while (*cursor != '\0') {
        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }

        if (*cursor == '"' || *cursor == '\'') {
            char quote = *cursor++;

            int next = add_token(tokens, count, cursor, TOKEN_WORD);
            if (next < 0) {
                return -1;
            }
            count = next;

            while (*cursor != '\0' && *cursor != quote) {
                cursor++;
            }
            if (*cursor == quote) {
                *cursor++ = '\0';
            }
            continue;
        }

        if (*cursor == '&' || *cursor == '|' || *cursor == '<' || *cursor == '>') {
            int next = emit_operator(tokens, count, &cursor);
            if (next < 0) {
                return -1;
            }
            count = next;
            continue;
        }

        int next = add_token(tokens, count, cursor, TOKEN_WORD);
        if (next < 0) {
            return -1;
        }
        count = next;

        while (*cursor != '\0' && !is_delim(*cursor)) {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }

        /* The word ends at whitespace or at an operator. Whitespace just
           terminates it; if it ends at an operator, the '\0' terminator is
           written over the operator's own byte, so the operator cannot be
           picked up on the next pass and is re-emitted here instead. */
        char op = *cursor;
        *cursor++ = '\0';

        if (op == ' ' || op == '\t') {
            continue;
        }

        if (op == '&') {
            if (*cursor == '&') {
                *cursor++ = '\0';
                next = add_token(tokens, count, op_and, TOKEN_AND);
            } else {
                next = add_token(tokens, count, op_amp, TOKEN_AMP);
            }
        } else if (op == '|') {
            next = add_token(tokens, count, op_pipe, TOKEN_PIPE);
        } else if (op == '<') {
            next = add_token(tokens, count, op_in, TOKEN_RED_IN);
        } else if (*cursor == '>') {
            *cursor++ = '\0';
            next = add_token(tokens, count, op_append, TOKEN_RED_APPEND);
        } else {
            next = add_token(tokens, count, op_out, TOKEN_RED_OUT);
        }
        if (next < 0) {
            return -1;
        }
        count = next;
    }

    tokens[count].text = NULL;
    return count;
}
