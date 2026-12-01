#include "shell.h"

static job_t jobs[MAX_JOBS];
static int next_job_number = 1;

static void append_word(char *dest, size_t size, const char *word) {
    size_t used = strlen(dest);
    if (used < size) {
        snprintf(dest + used, size - used, "%s%s", used ? " " : "", word);
    }
}

static void format_cmdline(char *dest, size_t size,
                           const pipeline_t *pipeline, const command_t *cmds) {
    dest[0] = '\0';
    for (int i = 0; i < pipeline->count; i++) {
        const command_t *cmd = &cmds[pipeline->start + i];
        if (i > 0) {
            append_word(dest, size, "|");
        }
        for (int arg = 0; arg < cmd->argc; arg++) {
            append_word(dest, size, cmd->argv[arg]);
        }
        if (cmd->infile != NULL) {
            append_word(dest, size, "<");
            append_word(dest, size, cmd->infile);
        }
        if (cmd->outfile != NULL) {
            append_word(dest, size, cmd->append ? ">>" : ">");
            append_word(dest, size, cmd->outfile);
        }
    }
}

int jobs_add(const pid_t *pids, const pipeline_t *pipeline, const command_t *cmds) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (!jobs[i].active) {
            job_t *job = &jobs[i];
            memset(job->pids, 0, sizeof(job->pids));
            for (int stage = 0; stage < pipeline->count; stage++) {
                job->pids[stage] = pids[stage];
            }
            job->leader = pids[0];
            job->remaining = pipeline->count;
            job->number = next_job_number++;
            job->active = 1;
            format_cmdline(job->cmdline, sizeof(job->cmdline), pipeline, cmds);
            return job->number;
        }
    }
    return -1;
}

/* Reap background children between commands, not from a SIGCHLD handler.
   Report completion only once every stage of the pipeline has exited. */
void jobs_reap(void) {
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (int i = 0; i < MAX_JOBS; i++) {
            job_t *job = &jobs[i];
            if (!job->active) {
                continue;
            }
            for (int stage = 0; stage < MAX_CMDS; stage++) {
                if (job->pids[stage] == pid) {
                    job->pids[stage] = 0;
                    if (--job->remaining == 0) {
                        printf("[%d] Done\t\t%s\n", job->number, job->cmdline);
                        job->active = 0;
                    }
                    break;
                }
            }
        }
    }
}

void jobs_list(void) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].active) {
            printf("[%d]\t%d\t\t%s\n",
                   jobs[i].number, (int)jobs[i].leader, jobs[i].cmdline);
        }
    }
}
