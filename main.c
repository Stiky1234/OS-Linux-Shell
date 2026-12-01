#include "shell.h"

/* TODO: pipelines (|) and full job control (fg, bg) are not implemented yet. */

int main(void) {
    char input[MAX_CMD_LEN];
    token_t tokens[MAX_ARGS];
    command_t cmds[MAX_CMDS];
    pipeline_t pipelines[MAX_CMDS];
    int status;

    setup_signals();

    for (;;) {
        jobs_reap();

        printf("myshell> ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\n");
            break;
        }
        input[strcspn(input, "\n")] = '\0';

        int ntokens = tokenize(input, tokens);
        if (ntokens < 0) {
            fprintf(stderr, "myshell: too many tokens\n");
            continue;
        }
        if (ntokens == 0) {
            continue;
        }

        int npipelines = parse_tokens(tokens, ntokens, cmds, pipelines);
        if (npipelines < 0) {
            continue; /* parse_tokens already reported the error */
        }

        for (int p = 0; p < npipelines; p++) {
            pipeline_t *pipeline = &pipelines[p];
            command_t *cmd = &cmds[pipeline->start];

            /* Execution of multiple stages is added in the next step. */
            if (pipeline->count != 1) {
                fprintf(stderr, "myshell: pipelines are not supported yet\n");
                continue;
            }

            /* Builtins always run in the foreground shell; backgrounded
               ones are rejected instead of being silently mis-executed. */
            if (is_builtin(cmd->argv[0])) {
                if (pipeline->background) {
                    fprintf(stderr,
                            "myshell: %s: built-in commands cannot run in background\n",
                            cmd->argv[0]);
                } else {
                    handle_builtin(cmd->argv);
                }
                continue;
            }

            pid_t pid = fork();
            if (pid < 0) {
                perror("fork");
                continue;
            }

            if (pid == 0) {
                reset_child_signals();
                apply_redirection(cmd);
                execvp(cmd->argv[0], cmd->argv);
                perror("exec");
                exit(127);
            }

            if (pipeline->background) {
                int job_number = jobs_add(pid, cmd->argv);
                if (job_number > 0) {
                    printf("[%d] %d\n", job_number, (int)pid);
                } else {
                    fprintf(stderr, "myshell: too many background jobs\n");
                    waitpid(pid, &status, 0); /* run it in the foreground instead */
                }
            } else {
                waitpid(pid, &status, 0);
            }
        }
    }

    return 0;
}
