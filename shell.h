#ifndef SHELL_H
#define SHELL_H

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>

#define MAX_CMD_LEN 1024
#define MAX_ARGS 128
#define MAX_CMDS 32

/* tokenizer.c */
int tokenize(char *input, char **tokens);

/* signals.c */
void handle_sigchld(int sig);
void setup_signals(void);
void reset_child_signals(void);

/* builtin.c */
int handle_builtin(char **args);

/* redirect.c */
void apply_redirection(char **args);

#endif /* SHELL_H */
