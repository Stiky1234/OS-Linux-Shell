#include "shell.h"

/* Returns the number of pipelines, or -1 after reporting a syntax error.
   cmds holds all stages in input order; each pipeline refers to a slice. */
int parse_tokens(token_t *tokens, int count, command_t *cmds, pipeline_t *pipelines) {
    if (count == 0) {
        return 0;
    }

    int ncmds = 1;
    int npipelines = 1;
    command_t *cmd = &cmds[0];
    pipeline_t *pipeline = &pipelines[0];
    memset(cmd, 0, sizeof(*cmd));
    *pipeline = (pipeline_t){.start = 0, .count = 1};

    for (int i = 0; i < count; i++) {
        token_t *token = &tokens[i];

        if (token->type == TOKEN_WORD) {
            if (cmd->argc >= MAX_ARGS - 1) {
                fprintf(stderr, "myshell: too many arguments\n");
                return -1;
            }
            cmd->argv[cmd->argc++] = token->text;
            cmd->argv[cmd->argc] = NULL;
            continue;
        }

        if (token->type == TOKEN_RED_IN || token->type == TOKEN_RED_OUT ||
            token->type == TOKEN_RED_APPEND) {
            if (i + 1 >= count || tokens[i + 1].type != TOKEN_WORD) {
                fprintf(stderr, "myshell: syntax error: expected filename after redirection\n");
                return -1;
            }
            if (token->type == TOKEN_RED_IN) {
                cmd->infile = tokens[++i].text;
            } else {
                cmd->outfile = tokens[++i].text;
                cmd->append = (token->type == TOKEN_RED_APPEND);
            }
            continue;
        }

        /* Both separators need a complete command on their left. */
        if (cmd->argc == 0) {
            fprintf(stderr, "myshell: syntax error near `%s'\n", token->text);
            return -1;
        }

        if (token->type == TOKEN_AMP || token->type == TOKEN_AND) {
            pipeline->background = (token->type == TOKEN_AMP);
            if (token->type == TOKEN_AMP && i == count - 1) {
                return npipelines;
            }
            if (i == count - 1) {
                fprintf(stderr, "myshell: syntax error: missing command after `&&'\n");
                return -1;
            }
            if (npipelines >= MAX_CMDS) {
                fprintf(stderr, "myshell: too many pipelines\n");
                return -1;
            }
            pipeline = &pipelines[npipelines++];
            *pipeline = (pipeline_t){.start = ncmds, .count = 1};
            pipeline->run_if_success = (token->type == TOKEN_AND);
        } else if (token->type == TOKEN_PIPE) {
            if (i == count - 1) {
                fprintf(stderr, "myshell: syntax error: missing command after `|'\n");
                return -1;
            }
            pipeline->count++;
        }

        if (ncmds >= MAX_CMDS) {
            fprintf(stderr, "myshell: too many commands\n");
            return -1;
        }
        cmd = &cmds[ncmds++];
        memset(cmd, 0, sizeof(*cmd));
    }

    if (cmd->argc == 0) {
        fprintf(stderr, "myshell: syntax error: missing command\n");
        return -1;
    }
    return npipelines;
}
