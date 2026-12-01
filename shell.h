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
#include <termios.h>

#define MAX_CMD_LEN 1024
#define MAX_ARGS 128
#define MAX_CMDS 32
#define MAX_JOBS 16

typedef enum {
    TOKEN_WORD,         /* bare or quoted text, never an operator */
    TOKEN_AMP,          /* bare & */
    TOKEN_AND,          /* bare && */
    TOKEN_PIPE,         /* bare | */
    TOKEN_RED_IN,       /* bare < */
    TOKEN_RED_OUT,      /* bare > */
    TOKEN_RED_APPEND    /* bare >> */
} token_type_t;

typedef struct {
    char *text;         /* points into the input buffer */
    token_type_t type;
} token_t;

typedef struct {
    char *argv[MAX_ARGS];   /* NULL-terminated argument list */
    int argc;
    char *infile;           /* "< file" or NULL */
    char *outfile;          /* "> / >> file" or NULL */
    int append;             /* 1 when outfile was ">>" */
} command_t;

typedef struct {
    int start;              /* first command's index in cmds */
    int count;              /* number of pipe-connected commands */
    int background;         /* '&' applies to the entire pipeline */
    int run_if_success;     /* '&&' requires the previous pipeline to succeed */
} pipeline_t;

typedef struct {
    pid_t pids[MAX_CMDS];       /* one process per pipeline stage */
    pid_t leader;               /* PID shown by jobs even if it exits first */
    int remaining;              /* number of children not yet reaped */
    int number;                 /* monotonically increasing job number */
    int active;                 /* 1 while any stage remains */
    char cmdline[MAX_CMD_LEN];  /* display form of the command */
} job_t;

/* tokenizer.c */
int tokenize(char *input, token_t *tokens);

/* parser.c */
int parse_tokens(token_t *tokens, int count, command_t *cmds, pipeline_t *pipelines);

/* jobs.c */
int jobs_add(const pid_t *pids, const pipeline_t *pipeline, const command_t *cmds);
void jobs_reap(void);
void jobs_list(void);

/* execute.c */
int execute_pipeline(const pipeline_t *pipeline, command_t *cmds);

/* signals.c */
void setup_signals(void);
void reset_child_signals(void);
void shell_set_foreground(pid_t pgid);
void shell_restore_foreground(void);

/* builtin.c */
int is_builtin(const char *name);
int handle_builtin(char **args);

/* redirect.c */
int apply_redirection(const command_t *cmd);

#endif /* SHELL_H */
