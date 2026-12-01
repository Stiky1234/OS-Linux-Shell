#include "shell.h"

/* TODO: full job control (fg, bg) is not implemented yet. */

int main(void) {
    char input[MAX_CMD_LEN];
    token_t tokens[MAX_ARGS];
    command_t cmds[MAX_CMDS];
    pipeline_t pipelines[MAX_CMDS];

    setup_signals();

    for (;;) {
        jobs_reap();

        printf("n-shell> ");
        fflush(stdout);

        errno = 0;
        if (fgets(input, sizeof(input), stdin) == NULL) {
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            printf("\n");
            break;
        }
        input[strcspn(input, "\n")] = '\0';

        int ntokens = tokenize(input, tokens);
        if (ntokens < 0) {
            fprintf(stderr, "n-shell: too many tokens\n");
            continue;
        }
        if (ntokens == 0) {
            continue;
        }

        int npipelines = parse_tokens(tokens, ntokens, cmds, pipelines);
        if (npipelines < 0) {
            continue; /* parse_tokens already reported the error */
        }

        int last_status = 0;
        for (int p = 0; p < npipelines; p++) {
            pipeline_t *pipeline = &pipelines[p];
            command_t *cmd = &cmds[pipeline->start];

            if (pipeline->run_if_success && last_status != 0) {
                continue;
            }

            /* Standalone built-ins affect the shell itself. Inside a
               pipeline, each built-in runs in its own child instead. */
            if (pipeline->count == 1 && is_builtin(cmd->argv[0])) {
                if (pipeline->background) {
                    fprintf(stderr,
                            "n-shell: %s: built-in commands cannot run in background\n",
                            cmd->argv[0]);
                    last_status = 1;
                } else {
                    last_status = handle_builtin(cmd->argv);
                }
                continue;
            }

            last_status = execute_pipeline(pipeline, cmds);
        }
    }

    return 0;
}
