#include "shell.h"

//Equivalent to char input[] and char tokens[][] (an array of chars and an array of arrays of chars)
int tokenize(char *input, char **tokens) {
    int count = 0;
    char *cursor = input;

    while (*cursor != '\0' && count < MAX_ARGS - 1) {

        while (*cursor == ' ' || *cursor == '\t') cursor++;

        if (*cursor == '\0') break;

        if (*cursor == '"' || *cursor == '\'') {
            char quote = *cursor;
            cursor++;

            tokens[count] = cursor;
            count++;

            while (*cursor != '\0' && *cursor != quote) cursor++;
            if (*cursor == quote) *cursor = '\0';
            cursor++;
        } else {

            tokens[count] = cursor;

            count++;
            while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') cursor++;

            if (*cursor != '\0') *cursor = '\0';
            cursor++;
        }
    }
    tokens[count] = NULL;
    return count;
}
