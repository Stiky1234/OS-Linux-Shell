#include "../shell.h"

#include <assert.h>

static void expect_tokens(const char *command, const char *expected[], int expected_count) {
    char input[MAX_CMD_LEN];
    char *tokens[MAX_ARGS];

    assert(strlen(command) < sizeof(input));
    strcpy(input, command);

    int count = tokenize(input, tokens);
    assert(count == expected_count);
    for (int i = 0; i < count; i++) {
        assert(strcmp(tokens[i], expected[i]) == 0);
    }
    assert(tokens[count] == NULL);
}

int main(void) {
    expect_tokens("sleep 5&", (const char *[]){"sleep", "5", "&"}, 3);
    expect_tokens("sleep 5 &", (const char *[]){"sleep", "5", "&"}, 3);
    expect_tokens("echo hi&bye", (const char *[]){"echo", "hi", "&", "bye"}, 4);
    expect_tokens("echo \"a&b\" '&'", (const char *[]){"echo", "a&b", "&"}, 3);
    expect_tokens("echo \"hello\"&", (const char *[]){"echo", "hello", "&"}, 3);
    expect_tokens("echo 5$", (const char *[]){"echo", "5$"}, 2);
    expect_tokens("echo \"unfinished", (const char *[]){"echo", "unfinished"}, 2);
    expect_tokens(" \t ", NULL, 0);

    return 0;
}
