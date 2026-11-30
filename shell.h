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
#define MAX_JOBS 16

typedef struct {
    pid_t pid;
    int number;                 /* monotonically increasing job number */
    int active;                 /* 1 while the child has not been reaped */
    char cmdline[MAX_CMD_LEN];  /* display form of the command */
} job_t;

/* tokenizer.c */
int tokenize(char *input, char **tokens);

/* jobs.c */
int jobs_add(pid_t pid, char **args);
void jobs_reap(void);
void jobs_list(void);

/* signals.c */
void setup_signals(void);
void reset_child_signals(void);

/* builtin.c */
int handle_builtin(char **args);

/* redirect.c */
void apply_redirection(char **args);

#endif /* SHELL_H */
