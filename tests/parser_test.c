#include "../shell.h"

#include <assert.h>

static char input[MAX_CMD_LEN];     /* token texts point here */
static token_t tokens[MAX_ARGS];
static command_t cmds[MAX_CMDS];
static pipeline_t pipelines[MAX_CMDS];

static int parse(const char *command) {
    assert(strlen(command) < sizeof(input));
    strcpy(input, command);

    int ntokens = tokenize(input, tokens);
    assert(ntokens >= 0);

    return parse_tokens(tokens, ntokens, cmds, pipelines);
}

int main(void) {
    /* trailing '&' backgrounds the command */
    assert(parse("sleep 5 &") == 1);
    assert(pipelines[0].background == 1);
    assert(pipelines[0].count == 1);
    assert(cmds[0].argc == 2);
    assert(strcmp(cmds[0].argv[0], "sleep") == 0);
    assert(strcmp(cmds[0].argv[1], "5") == 0);
    assert(cmds[0].argv[2] == NULL);

    /* attached and mid-line '&' split into sequential commands */
    assert(parse("echo a&b") == 2);
    assert(pipelines[0].background == 1);
    assert(pipelines[1].background == 0);
    assert(pipelines[1].start == 1);
    assert(cmds[0].argc == 2);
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
    assert(pipelines[0].background == 1);
    assert(strcmp(cmds[0].outfile, "out") == 0);

    /* a quoted '&' is plain text, not an operator */
    assert(parse("echo \"&\"") == 1);
    assert(cmds[0].argc == 2);
    assert(strcmp(cmds[0].argv[1], "&") == 0);
    assert(pipelines[0].background == 0);

    /* backgrounded builtins reach main with background set */
    assert(parse("cd &") == 1);
    assert(pipelines[0].background == 1);

    /* pipe stages belong to one foreground or background pipeline */
    assert(parse("echo hello|tr a-z A-Z|wc -c") == 1);
    assert(pipelines[0].start == 0);
    assert(pipelines[0].count == 3);
    assert(pipelines[0].background == 0);
    assert(strcmp(cmds[1].argv[0], "tr") == 0);
    assert(strcmp(cmds[2].argv[0], "wc") == 0);
    assert(parse("echo a|cat&echo b") == 2);
    assert(pipelines[0].count == 2);
    assert(pipelines[0].background == 1);
    assert(pipelines[1].start == 2);
    assert(pipelines[1].count == 1);
    assert(pipelines[1].background == 0);
    assert(parse("echo \"|\"|cat") == 1);
    assert(strcmp(cmds[0].argv[1], "|") == 0);
    assert(parse("echo x | cat > out") == 1);
    assert(strcmp(cmds[1].outfile, "out") == 0);

    /* && gates the following pipeline, not an individual pipe stage. */
    assert(parse("true&&echo ok|cat&&pwd") == 3);
    assert(pipelines[0].run_if_success == 0);
    assert(pipelines[1].run_if_success == 1);
    assert(pipelines[1].count == 2);
    assert(pipelines[2].run_if_success == 1);
    assert(parse("echo '&&' & echo yes && echo done") == 3);
    assert(pipelines[0].background == 1);
    assert(pipelines[1].run_if_success == 0);
    assert(pipelines[2].run_if_success == 1);

    /* syntax errors */
    assert(parse("& echo hi") == -1);
    assert(parse("echo >") == -1);
    assert(parse("echo & &") == -1);
    assert(parse("> f") == -1);
    assert(parse("| cat") == -1);
    assert(parse("echo |") == -1);
    assert(parse("echo || cat") == -1);
    assert(parse("echo | &") == -1);
    assert(parse("echo > | cat") == -1);
    assert(parse("&& echo") == -1);
    assert(parse("echo &&") == -1);
    assert(parse("echo && && echo") == -1);
    assert(parse("echo && | cat") == -1);

    return 0;
}
