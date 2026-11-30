#include "shell.h"

static job_t jobs[MAX_JOBS];
static int next_job_number = 1;

/* Rebuild a clean display string from the token list, e.g. {"sleep", "5"}
   becomes "sleep 5". snprintf keeps the append truncation-safe. */
static void format_cmdline(char *dest, size_t size, char **args) {
    size_t used = 0;
    dest[0] = '\0';

    for (int i = 0; args[i] != NULL; i++) {
        int written = snprintf(dest + used, size - used, "%s%s",
                               (i > 0) ? " " : "", args[i]);
        if (written < 0 || (size_t)written >= size - used) {
            break;
        }
        used += (size_t)written;
    }
}

int jobs_add(pid_t pid, char **args) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (!jobs[i].active) {
            jobs[i].pid = pid;
            jobs[i].number = next_job_number++;
            jobs[i].active = 1;
            format_cmdline(jobs[i].cmdline, sizeof(jobs[i].cmdline), args);
            return jobs[i].number;
        }
    }
    return -1;
}

/* Reap every finished background child and report it as "[n] Done".
   Called from the main loop, never from a signal handler, so printf
   is safe here. */
void jobs_reap(void) {
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (int i = 0; i < MAX_JOBS; i++) {
            if (jobs[i].active && jobs[i].pid == pid) {
                printf("[%d] Done\t\t%s\n",
                       jobs[i].number, jobs[i].cmdline);
                jobs[i].active = 0;
                break;
            }
        }
    }
}

void jobs_list(void) {
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].active) {
            printf("[%d]\t%d\t\t%s\n",
                   jobs[i].number, (int)jobs[i].pid, jobs[i].cmdline);
        }
    }
}
