#include "shell.h"

/* Applies the redirections recorded in cmd. Runs in the forked child only,
   so exit() here terminates just that child. */
void apply_redirection(const command_t *cmd) {
    if (cmd->infile != NULL) {
        int fd = open(cmd->infile, O_RDONLY);
        if (fd < 0) {
            perror("myshell: open input");
            exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }

    if (cmd->outfile != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->outfile, flags, 0644);
        if (fd < 0) {
            perror("myshell: open output");
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
}
