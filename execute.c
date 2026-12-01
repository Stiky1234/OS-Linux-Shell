#include "shell.h"

static void wait_for_children(const pid_t *pids, int count) {
    for (int i = 0; i < count; i++) {
        int status;
        while (waitpid(pids[i], &status, 0) < 0 && errno == EINTR) {
            /* An interrupted wait must not leave a child uncollected. */
        }
    }
}

static void run_child(const pipeline_t *pipeline, command_t *cmds,
                      int stage, int previous_read, const int pipefd[2],
                      pid_t leader) {
    command_t *cmd = &cmds[pipeline->start + stage];
    reset_child_signals();

    if (pipeline->background) {
        /* Keep terminal-generated Ctrl-C/Z on the foreground process group. */
        if (setpgid(0, leader) < 0) {
            perror("setpgid");
            _exit(1);
        }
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
        handle_builtin(cmd->argv);
        fflush(stdout);
        _exit(0);
    }
    execvp(cmd->argv[0], cmd->argv);
    perror("exec");
    _exit(127);
}

void execute_pipeline(const pipeline_t *pipeline, command_t *cmds) {
    pid_t pids[MAX_CMDS];
    int launched = 0;
    int previous_read = -1;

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
                      stage == 0 ? 0 : pids[0]);
        }

        pids[launched++] = pid;
        if (pipeline->background) {
            /* Both parent and child set the group to avoid a scheduling race. */
            setpgid(pid, pids[0]);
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
            return;
        }
        fprintf(stderr, "myshell: too many background jobs\n");
    }
    wait_for_children(pids, launched);
    return;

failed:
    if (previous_read >= 0) close(previous_read);
    for (int i = 0; i < launched; i++) {
        kill(pids[i], SIGTERM);
    }
    wait_for_children(pids, launched);
}
