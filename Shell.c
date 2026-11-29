#include "shell.h"

void apply_redirection(char **args) {
    char *clean_args[MAX_ARGS];
    int j = 0;

    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], "<") == 0 && args[i + 1] != NULL) {
            int fd = open(args[++i], O_RDONLY);
            if (fd < 0) {
                perror("open input");
                exit(1);
            }
            dup2(fd, STDIN_FILENO);
            close(fd);
        } else if (strcmp(args[i], ">") == 0 && args[i + 1] != NULL) {
            int fd = open(args[++i], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) {
                perror("open output");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        } else if (strcmp(args[i], ">>") == 0 && args[i + 1] != NULL) {
            int fd = open(args[++i], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) {
                perror("open append");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        } else {
            clean_args[j++] = args[i];
        }
    }
    clean_args[j] = NULL;

    for (int i = 0; i <= j; i++) {
        args[i] = clean_args[i];
    }
}

/* si no estoy mal de momneto tiene  la parte del signal handelin, lo del built in comand y el  redirection, creo que esta bien 
faltaria el execution, pipas y background, se puede jajajaja igualmente mi nigga cualquier cosa escribame sin pena*/