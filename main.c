#include "shell.h"

/* TODO: pipelines (|) and background jobs (&) are not implemented yet. */

int main(void) {
    char input[MAX_CMD_LEN];
    char *args[MAX_ARGS];
    int status;

    setup_signals();

    for (;;) {
        printf("myshell> ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\n");
            break;
        }
        input[strcspn(input, "\n")] = '\0';

        if (tokenize(input, args) == 0) {
            continue;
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

        while (waitpid(pid, &status, 0) > 0) {
            /* reap foreground child (SIGCHLD handler may win the race) */
        }
    }

    return 0;
}
