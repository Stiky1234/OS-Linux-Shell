#include "shell.h"

/* Splits a token stream into '&'-separated commands. Returns the number of
   commands written to cmds, or -1 after reporting a syntax error. */
int parse_tokens(token_t *tokens, int count, command_t *cmds) {
    int ncmds = 1;
    command_t *cur = &cmds[0];

    memset(cur, 0, sizeof(*cur));

    for (int i = 0; i < count; i++) {
        token_t *t = &tokens[i];

        if (t->type == TOKEN_WORD) {
            if (cur->argc >= MAX_ARGS - 1) {
                fprintf(stderr, "myshell: too many arguments\n");
                return -1;
            }
            cur->argv[cur->argc++] = t->text;
            cur->argv[cur->argc] = NULL;
            continue;
        }

        if (t->type != TOKEN_AMP) {
            /* redirection: the filename must follow immediately */
            if (i + 1 >= count || tokens[i + 1].type != TOKEN_WORD) {
                fprintf(stderr, "myshell: syntax error: expected filename after redirection\n");
                return -1;
            }
            if (t->type == TOKEN_RED_IN) {
                cur->infile = tokens[++i].text;
            } else {
                cur->outfile = tokens[++i].text;
                cur->append = (t->type == TOKEN_RED_APPEND);
            }
            continue;
        }

        /* TOKEN_AMP: close the current command as a background job */
        if (cur->argc == 0 && cur->infile == NULL && cur->outfile == NULL) {
            fprintf(stderr, "myshell: syntax error near `&'\n");
            return -1;
        }
        cur->background = 1;

        if (ncmds >= MAX_CMDS) {
            fprintf(stderr, "myshell: too many commands\n");
            return -1;
        }
        cur = &cmds[ncmds++];
        memset(cur, 0, sizeof(*cur));
    }

    /* A final '&' leaves an empty command behind; drop it. */
    if (cur->argc == 0 && cur->infile == NULL && cur->outfile == NULL) {
        ncmds--;
    }

    /* What remains must still be a command, e.g. "> f" is not one. */
    if (cmds[ncmds - 1].argc == 0) {
        fprintf(stderr, "myshell: syntax error: missing command\n");
        return -1;
    }

    return ncmds;
}
