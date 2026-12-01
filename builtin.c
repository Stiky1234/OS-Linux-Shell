#include "shell.h"

int is_builtin(const char *name) {
    static const char *builtin_names[] = {
        "exit", "cd", "pwd", "jobs", "help"
    };

    for (size_t i = 0; i < sizeof(builtin_names) / sizeof(builtin_names[0]); i++) {
        if (strcmp(name, builtin_names[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int handle_builtin(char **args) {
    if (args[0] == NULL) return 1;

    if (strcmp(args[0], "exit") == 0) {
        int status = (args[1] != NULL) ? atoi(args[1]) : 0;
        exit(status);
    }

    if (strcmp(args[0], "cd") == 0) {
        const char *target = (args[1] != NULL) ? args[1] : getenv("HOME");
        if (target == NULL || chdir(target) != 0) {
            perror("cd");
            return 1;
        }
        return 0;
    }

    if (strcmp(args[0], "pwd") == 0) {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s\n", cwd);
        } else {
            perror("pwd");
            return 1;
        }
        return 0;
    }

    if (strcmp(args[0], "jobs") == 0) {
        jobs_list();
        return 0;
    }

    if (strcmp(args[0], "help") == 0) {
        printf("myshell - Custom UNIX Command-Line Interpreter\n");
        printf("Built-in commands:\n");
        printf("  cd [path]     Change working directory (defaults to $HOME)\n");
        printf("  pwd           Print current working directory\n");
        printf("  jobs          List background jobs\n");
        printf("  help          Display this help message\n");
        printf("  exit [status] Exit myshell with optional status code\n");
        printf("Features: I/O redirection (<, >, >>), pipelines (|), background jobs (&), conditional execution (&&)\n");
        return 0;
    }

    return 1;
}
