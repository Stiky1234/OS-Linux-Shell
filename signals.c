#include "shell.h"

/* There is no SIGCHLD handler on purpose: a handler reaping with
   waitpid(-1, ...) can race with the foreground waitpid(pid) in main.c.
   Background children are reaped by jobs_reap() in the main loop instead,
   so child reaping lives in exactly one place. */

void setup_signals(void) {
    struct sigaction sa_ign;

    sa_ign.sa_handler = SIG_IGN;
    sigemptyset(&sa_ign.sa_mask);
    sa_ign.sa_flags = 0;
    sigaction(SIGINT, &sa_ign, NULL);
    sigaction(SIGTSTP, &sa_ign, NULL);
}

void reset_child_signals(void) {
    struct sigaction sa_dfl;
    sa_dfl.sa_handler = SIG_DFL;
    sigemptyset(&sa_dfl.sa_mask);
    sa_dfl.sa_flags = 0;
    sigaction(SIGINT, &sa_dfl, NULL);
    sigaction(SIGTSTP, &sa_dfl, NULL);
}
