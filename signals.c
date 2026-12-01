#include "shell.h"

/* Child reaping stays in the main loop, not in a SIGCHLD handler. */
static int interactive;
static pid_t shell_pgid;
static volatile sig_atomic_t foreground_pgid;

static void handle_sigint(int sig) {
    (void)sig;
    int saved_errno = errno;
    if (foreground_pgid > 0) {
        /* Also handle SIGINT sent directly to the shell (e.g. without a tty). */
        kill(-(pid_t)foreground_pgid, SIGINT);
    } else if (interactive) {
        const char newline = '\n';
        (void)write(STDOUT_FILENO, &newline, 1);
    }
    errno = saved_errno;
}

void shell_set_foreground(pid_t pgid) {
    foreground_pgid = pgid;
    if (interactive && tcsetpgrp(STDIN_FILENO, pgid) < 0) {
        perror("n-shell: tcsetpgrp");
    }
}

void shell_restore_foreground(void) {
    if (interactive && tcsetpgrp(STDIN_FILENO, shell_pgid) < 0) {
        perror("n-shell: tcsetpgrp");
    }
    foreground_pgid = 0;
}

void setup_signals(void) {
    struct sigaction sa_ign = {0}, sa_int = {0}, sa_dfl = {0};

    interactive = isatty(STDIN_FILENO);
    if (interactive) {
        sa_dfl.sa_handler = SIG_DFL;
        sigemptyset(&sa_dfl.sa_mask);
        sigaction(SIGTTIN, &sa_dfl, NULL);
        pid_t terminal_pgid = tcgetpgrp(STDIN_FILENO);
        if (terminal_pgid < 0) {
            interactive = 0;  /* A tty without a controlling terminal. */
        } else {
            /* If launched in the background, wait until the parent shell
               puts us in the terminal foreground before taking control. */
            while (terminal_pgid != getpgrp()) {
                kill(-getpgrp(), SIGTTIN);
                terminal_pgid = tcgetpgrp(STDIN_FILENO);
                if (terminal_pgid < 0) {
                    perror("n-shell: tcgetpgrp");
                    exit(1);
                }
            }
        }
    }
    sa_ign.sa_handler = SIG_IGN;
    sigemptyset(&sa_ign.sa_mask);
    sa_ign.sa_flags = 0;
    sigaction(SIGTSTP, &sa_ign, NULL);
    sigaction(SIGTTIN, &sa_ign, NULL);
    sigaction(SIGTTOU, &sa_ign, NULL);

    if (interactive) {
        /* The shell keeps the terminal while reading; children receive it
           only while their foreground pipeline is running. */
        if (setpgid(0, 0) < 0 && getpgrp() != getpid()) {
            perror("n-shell: setpgid");
            exit(1);
        }
        shell_pgid = getpgrp();
        if (tcsetpgrp(STDIN_FILENO, shell_pgid) < 0) {
            perror("n-shell: tcsetpgrp");
            exit(1);
        }
    }

    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;  /* fgets must return EINTR at the prompt. */
    sigaction(SIGINT, &sa_int, NULL);
}

void reset_child_signals(void) {
    struct sigaction sa_dfl = {0};
    sa_dfl.sa_handler = SIG_DFL;
    sigemptyset(&sa_dfl.sa_mask);
    sa_dfl.sa_flags = 0;
    sigaction(SIGINT, &sa_dfl, NULL);
    sigaction(SIGTSTP, &sa_dfl, NULL);
    sigaction(SIGTTIN, &sa_dfl, NULL);
    sigaction(SIGTTOU, &sa_dfl, NULL);
}
