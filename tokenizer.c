#include "shell.h"

int tokenize(char *input, char **tokens) {
    int count = 0;
    char *p = input;

    while (*p != '\0' && count < MAX_ARGS - 1) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') break;

        if (*p == '"' || *p == '\'') {
            char quote = *p++;
            tokens[count++] = p;
            while (*p != '\0' && *p != quote) p++;
            if (*p == quote) *p++ = '\0';
        } else {
            tokens[count++] = p;
            while (*p != '\0' && *p != ' ' && *p != '\t') p++;
            if (*p != '\0') *p++ = '\0';
        }
    }
    tokens[count] = NULL;
    return count;
}
