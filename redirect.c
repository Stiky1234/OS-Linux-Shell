#include "shell.h"

/* Apply explicit redirections after pipe setup, so they can override a pipe.
   Called only from a child. */
int apply_redirection(const command_t *cmd) {
    if (cmd->infile != NULL) {
        int fd = open(cmd->infile, O_RDONLY);
        if (fd < 0) {
            perror("myshell: open input");
            return -1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) {
            perror("myshell: dup2 input");
            close(fd);
            return -1;
        }
        close(fd);
    }

    if (cmd->outfile != NULL) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->outfile, flags, 0644);
        if (fd < 0) {
            perror("myshell: open output");
            return -1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            perror("myshell: dup2 output");
            close(fd);
            return -1;
        }
        close(fd);
    }
    return 0;
}
