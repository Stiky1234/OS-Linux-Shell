#include "shell.h"

int tokenize(char *input, char **tokens) {
    /* An attached '&' replaces its character in input with '\0', so it
       needs separate storage to remain available as a token. */
    static char background_operator[] = "&";
    int count = 0;
    char *cursor = input;

    while (*cursor != '\0' && count < MAX_ARGS - 1) {
        while (*cursor == ' ' || *cursor == '\t') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }

        if (*cursor == '"' || *cursor == '\'') {
            char quote = *cursor++;
            tokens[count++] = cursor;

            while (*cursor != '\0' && *cursor != quote) {
                cursor++;
            }
            if (*cursor == quote) {
                *cursor++ = '\0';
            }
            continue;
        }

        if (*cursor == '&') {
            tokens[count++] = background_operator;
            cursor++;
            continue;
        }

        tokens[count++] = cursor;
        while (*cursor != '\0' && *cursor != ' ' &&
               *cursor != '\t' && *cursor != '&') {
            cursor++;
        }

        if (*cursor == '&') {
            *cursor++ = '\0';
            if (count < MAX_ARGS - 1) {
                tokens[count++] = background_operator;
            }
        } else if (*cursor != '\0') {
            *cursor++ = '\0';
        }
    }
    tokens[count] = NULL;
    return count;
}
