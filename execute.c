#include "shell.h"

static int wait_for_children(const pid_t *pids, int count) {
    int result = 1;
    for (int i = 0; i < count; i++) {
        int status;
        pid_t waited;
        do {
            waited = waitpid(pids[i], &status, 0);
        } while (waited < 0 && errno == EINTR);
        if (i == count - 1 && waited > 0) {
            result = WIFEXITED(status) ? WEXITSTATUS(status) :
                     WIFSIGNALED(status) ? 128 + WTERMSIG(status) : 1;
        }
    }
    return result;
}

static void run_child(const pipeline_t *pipeline, command_t *cmds,
                      int stage, int previous_read, const int pipefd[2],
                      pid_t leader, const sigset_t *old_mask) {
    command_t *cmd = &cmds[pipeline->start + stage];
    reset_child_signals();

    /* Every pipeline has a process group, whether foreground or background. */
    if (setpgid(0, leader) < 0) {
        perror("setpgid");
        _exit(1);
    }
    if (old_mask && sigprocmask(SIG_SETMASK, old_mask, NULL) < 0) {
        perror("sigprocmask");
        _exit(1);
    }

    if (previous_read >= 0) {
        if (dup2(previous_read, STDIN_FILENO) < 0) {
            perror("dup2 input pipe");
            _exit(1);
        }
    } else if (pipeline->background && cmd->infile == NULL) {
        /* A background job must not consume the shell's command input. */
        int devnull = open("/dev/null", O_RDONLY);
        if (devnull < 0 || dup2(devnull, STDIN_FILENO) < 0) {
            perror("/dev/null");
            _exit(1);
        }
        close(devnull);
    }
    if (pipefd[1] >= 0 && dup2(pipefd[1], STDOUT_FILENO) < 0) {
        perror("dup2 output pipe");
        _exit(1);
    }

    if (previous_read >= 0) {
        close(previous_read);
    }
    if (pipefd[0] >= 0) {
        close(pipefd[0]);
    }
    if (pipefd[1] >= 0) {
        close(pipefd[1]);
    }

    if (apply_redirection(cmd) < 0) {
        _exit(1);
    }
    if (is_builtin(cmd->argv[0])) {
        int status = handle_builtin(cmd->argv);
        fflush(stdout);
        _exit(status);
    }
    execvp(cmd->argv[0], cmd->argv);
    perror("exec");
    _exit(127);
}

int execute_pipeline(const pipeline_t *pipeline, command_t *cmds) {
    pid_t pids[MAX_CMDS];
    int launched = 0;
    int previous_read = -1;
    sigset_t sigint_mask, old_mask;

    sigemptyset(&sigint_mask);
    sigaddset(&sigint_mask, SIGINT);
    /* Prevent a Ctrl-C during fork/terminal handoff from being lost. */
    if (!pipeline->background &&
        sigprocmask(SIG_BLOCK, &sigint_mask, &old_mask) < 0) {
        perror("sigprocmask");
        return 1;
    }

    /* Flush parent output before forking: otherwise a child running a
       built-in may flush a second copy of the parent's buffered text. */
    fflush(NULL);

    for (int stage = 0; stage < pipeline->count; stage++) {
        int pipefd[2] = {-1, -1};
        if (stage + 1 < pipeline->count && pipe(pipefd) < 0) {
            perror("pipe");
            goto failed;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            if (pipefd[0] >= 0) close(pipefd[0]);
            if (pipefd[1] >= 0) close(pipefd[1]);
            goto failed;
        }
        if (pid == 0) {
            run_child(pipeline, cmds, stage, previous_read, pipefd,
                      stage == 0 ? 0 : pids[0],
                      pipeline->background ? NULL : &old_mask);
        }

        pids[launched++] = pid;
        /* Both parent and child set the group to avoid a scheduling race. */
        if (setpgid(pid, pids[0]) < 0 && errno != EACCES && errno != ESRCH) {
            perror("setpgid");
        }
        if (previous_read >= 0) close(previous_read);
        if (pipefd[1] >= 0) close(pipefd[1]);
        previous_read = pipefd[0];
    }
    if (previous_read >= 0) close(previous_read);

    if (pipeline->background) {
        int job_number = jobs_add(pids, pipeline, cmds);
        if (job_number > 0) {
            printf("[%d] %d\n", job_number, (int)pids[0]);
            return 0;
        }
        fprintf(stderr, "myshell: too many background jobs\n");
    }
    if (!pipeline->background) {
        shell_set_foreground(pids[0]);
        sigprocmask(SIG_SETMASK, &old_mask, NULL);
    }
    int result = wait_for_children(pids, launched);
    if (!pipeline->background) {
        shell_restore_foreground();
    }
    return pipeline->background ? 1 : result;

failed:
    if (previous_read >= 0) close(previous_read);
    for (int i = 0; i < launched; i++) {
        kill(pids[i], SIGTERM);
    }
    wait_for_children(pids, launched);
    if (!pipeline->background) {
        sigprocmask(SIG_SETMASK, &old_mask, NULL);
    }
    return 1;
}
