#include "shell.h"

/* TODO: pipelines (|) and full job control (fg, bg) are not implemented yet. */

int main(void) {
    char input[MAX_CMD_LEN];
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

        int count = tokenize(input, args);
        if (count == 0) {
            continue;
        }

        /* A trailing '&' moves the command into the background.
           Note: the tokenizer cannot tell a quoted "&" from the operator,
           so "echo &" is indistinguishable from "echo \"&\"". */
        int background = 0;
        if (strcmp(args[count - 1], "&") == 0) {
            args[--count] = NULL;
            background = 1;
            if (count == 0) {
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
