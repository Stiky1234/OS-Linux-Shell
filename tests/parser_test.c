#include "../shell.h"

#include <assert.h>

static char input[MAX_CMD_LEN];     /* token texts point here */
static token_t tokens[MAX_ARGS];
static command_t cmds[MAX_CMDS];

static int parse(const char *command) {
    assert(strlen(command) < sizeof(input));
    strcpy(input, command);

    int ntokens = tokenize(input, tokens);
    assert(ntokens >= 0);

    return parse_tokens(tokens, ntokens, cmds);
}

int main(void) {
    /* trailing '&' backgrounds the command */
    assert(parse("sleep 5 &") == 1);
    assert(cmds[0].background == 1);
    assert(cmds[0].argc == 2);
    assert(strcmp(cmds[0].argv[0], "sleep") == 0);
    assert(strcmp(cmds[0].argv[1], "5") == 0);
    assert(cmds[0].argv[2] == NULL);

    /* attached and mid-line '&' split into sequential commands */
    assert(parse("echo a&b") == 2);
    assert(cmds[0].background == 1);
    assert(cmds[0].argc == 2);
    assert(cmds[1].background == 0);
    assert(strcmp(cmds[1].argv[0], "b") == 0);
    assert(parse("sleep 1 & sleep 2") == 2);

    /* redirections land in the command struct */
    assert(parse("cat < in > out") == 1);
    assert(strcmp(cmds[0].infile, "in") == 0);
    assert(strcmp(cmds[0].outfile, "out") == 0);
    assert(cmds[0].append == 0);
    assert(parse("echo x >> out") == 1);
    assert(cmds[0].append == 1);
    assert(parse("sleep 5 > out&") == 1);
    assert(cmds[0].background == 1);
    assert(strcmp(cmds[0].outfile, "out") == 0);

    /* a quoted '&' is plain text, not an operator */
    assert(parse("echo \"&\"") == 1);
    assert(cmds[0].argc == 2);
    assert(strcmp(cmds[0].argv[1], "&") == 0);
    assert(cmds[0].background == 0);

    /* backgrounded builtins reach main with background set */
    assert(parse("cd &") == 1);
    assert(cmds[0].background == 1);

    /* syntax errors */
    assert(parse("& echo hi") == -1);
    assert(parse("echo >") == -1);
    assert(parse("echo & &") == -1);
    assert(parse("> f") == -1);

    return 0;
}
