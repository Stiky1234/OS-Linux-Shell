#include "shell.h"

/* TODO: pipelines (|) and full job control (fg, bg) are not implemented yet. */

/* Bridges the typed tokens to the char* argv the rest of the shell still
   consumes. The parser work will replace this pass-through. */
static int tokens_to_args(token_t *tokens, int ntokens, char **args) {
    int argc = 0;

    for (int i = 0; i < ntokens; i++) {
        if (argc >= MAX_ARGS - 1) {
            return -1;
        }
        args[argc++] = tokens[i].text;
    }
    args[argc] = NULL;
    return argc;
}

int main(void) {
    char input[MAX_CMD_LEN];
    token_t tokens[MAX_ARGS];
    char *args[MAX_ARGS];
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

        int argc = tokens_to_args(tokens, ntokens, args);
        if (argc < 0) {
            fprintf(stderr, "myshell: too many arguments\n");
            continue;
        }

        /* A trailing '&' moves the command into the background.
           Note: this string comparison cannot tell a quoted "&" from the
           operator; the parser work will remove the ambiguity. */
        int background = 0;
        if (strcmp(args[argc - 1], "&") == 0) {
            args[--argc] = NULL;
            background = 1;
            if (argc == 0) {
                continue;
            }
        }

        if (handle_builtin(args)) {
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            continue;
        }

        if (pid == 0) {
            reset_child_signals();
            apply_redirection(args);
            execvp(args[0], args);
            perror("exec");
            exit(127);
        }

        if (background) {
            int job_number = jobs_add(pid, args);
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

    return 0;
}
