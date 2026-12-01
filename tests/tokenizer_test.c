#include "../shell.h"

#include <assert.h>

static void expect_tokens(const char *command, const char *expected[], int expected_count) {
    char input[MAX_CMD_LEN];
    token_t tokens[MAX_ARGS];

    assert(strlen(command) < sizeof(input));
    strcpy(input, command);

    int count = tokenize(input, tokens);
    assert(count == expected_count);
    for (int i = 0; i < count; i++) {
        assert(strcmp(tokens[i].text, expected[i]) == 0);
    }
    assert(tokens[count].text == NULL);
}

static void expect_types(const char *command, const token_type_t expected[], int expected_count) {
    char input[MAX_CMD_LEN];
    token_t tokens[MAX_ARGS];

    assert(strlen(command) < sizeof(input));
    strcpy(input, command);

    int count = tokenize(input, tokens);
    assert(count == expected_count);
    for (int i = 0; i < count; i++) {
        assert(tokens[i].type == expected[i]);
    }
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

    /* operator typing, including operators attached to words and quotes */
    expect_types("sleep 5&", (const token_type_t[]){TOKEN_WORD, TOKEN_WORD, TOKEN_AMP}, 3);
    expect_types("sleep 5 > out&", (const token_type_t[]){TOKEN_WORD, TOKEN_WORD, TOKEN_RED_OUT, TOKEN_WORD, TOKEN_AMP}, 5);
    expect_types("cat<in", (const token_type_t[]){TOKEN_WORD, TOKEN_RED_IN, TOKEN_WORD}, 3);
    expect_types("out>>f", (const token_type_t[]){TOKEN_WORD, TOKEN_RED_APPEND, TOKEN_WORD}, 3);
    expect_types("echo \">\" hi", (const token_type_t[]){TOKEN_WORD, TOKEN_WORD, TOKEN_WORD}, 3);
    expect_tokens("echo hi|wc -c", (const char *[]){"echo", "hi", "|", "wc", "-c"}, 5);
    expect_types("echo hi|wc -c",
                 (const token_type_t[]){TOKEN_WORD, TOKEN_WORD, TOKEN_PIPE, TOKEN_WORD, TOKEN_WORD}, 5);
    expect_types("|echo 'a|b' \"|\"|cat",
                 (const token_type_t[]){TOKEN_PIPE, TOKEN_WORD, TOKEN_WORD, TOKEN_WORD, TOKEN_PIPE, TOKEN_WORD}, 6);
    expect_tokens("true&&echo yes", (const char *[]){"true", "&&", "echo", "yes"}, 4);
    expect_types("true&&echo yes",
                 (const token_type_t[]){TOKEN_WORD, TOKEN_AND, TOKEN_WORD, TOKEN_WORD}, 4);
    expect_types("&&echo '&&' \"&&\" &",
                 (const token_type_t[]){TOKEN_AND, TOKEN_WORD, TOKEN_WORD, TOKEN_WORD, TOKEN_AMP}, 5);
    expect_types("echo &&& echo",
                 (const token_type_t[]){TOKEN_WORD, TOKEN_AND, TOKEN_AMP, TOKEN_WORD}, 4);

    return 0;
}
