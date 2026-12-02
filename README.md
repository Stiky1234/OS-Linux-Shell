# n-shell — A Minimal UNIX Shell for Learning Operating Systems

`n-shell` is a small command-line interpreter written in C, built as a
**didactical project** for an Operating Systems course. It is not meant to
replace `bash` or `zsh`; its goal is to show, in a few hundred readable lines,
how a real shell works under the hood:

- how a shell **reads, splits, and parses** a command line,
- how it **creates processes** with `fork()` and runs programs with `execvp()`,
- how **pipes, redirection, and background jobs** are built on those primitives,
- how the shell and its children **share (and take turns on) a terminal**,
  which is what makes Ctrl-C do the right thing.

Every feature is implemented with plain POSIX system calls. If you can read
`fork()`, `execvp()`, `waitpid()`, `pipe()`, `dup2()`, and `sigaction()`, you
can read this entire codebase.

---

## Table of Contents

1. [Features](#features)
2. [Building and Running](#building-and-running)
3. [Using the Shell](#using-the-shell)
4. [Architecture](#architecture)
5. [How Each Feature Works](#how-each-feature-works)
6. [Testing](#testing)
7. [Limitations](#limitations)
8. [Suggested Exercises](#suggested-exercises)

---

## Features

| Feature | Syntax | Status |
|---|---|---|
| External commands | `ls -l` | ✅ |
| I/O redirection | `<`, `>`, `>>` | ✅ |
| Pipelines | `a \| b \| c` | ✅ |
| Background jobs | `sleep 10 &` | ✅ |
| Job listing | `jobs` | ✅ |
| Conditional execution | `a && b` | ✅ |
| Built-in commands | `cd`, `pwd`, `jobs`, `help`, `exit` | ✅ |
| Ctrl-C handling | `<Ctrl-C>` | ✅ |
| Quoting | `"a b"`, `'c d'` | ✅ |
| Job control (`fg`, `bg`, Ctrl-Z) | — | ❌ planned |

## Building and Running

You only need `gcc` (or any C11 compiler) and GNU `make`:

```bash
make            # builds the ./n-shell executable
make test       # builds and runs the test suite
make clean      # removes binaries and object files
```

Then start the shell:

```bash
./n-shell
```

You will see the prompt:

```
n-shell>
```

## Using the Shell

```console
$ ./n-shell
n-shell> echo hello world
hello world
n-shell> ls -l | wc -l
14
n-shell> sort < names.txt > sorted.txt
n-shell> echo done > log.txt
n-shell> cat log.txt >> archive.txt
n-shell> sleep 10 &
[1] 4321
n-shell> jobs
[1]	4321		sleep 10
[1] Done		sleep 10
n-shell> mkdir build && cd build
n-shell> pwd
/home/student/build
n-shell> <Ctrl-C>            # cancels a long-running command
n-shell> <Ctrl-C>            # at the prompt: discards input, redraws prompt
n-shell> exit
```

### Built-in commands

| Command | Description |
|---|---|
| `cd [path]` | Change directory (defaults to `$HOME`). It must be a built-in: a child process cannot change the shell's own directory. |
| `pwd` | Print the current working directory. |
| `jobs` | List running background jobs. |
| `help` | Show the built-in list and supported syntax. |
| `exit [n]` | Exit the shell with status `n` (default 0). |

### Operators

| Operator | Meaning |
|---|---|
| `< file` | Take stdin from `file` (must exist). |
| `> file` | Write stdout to `file` (created/truncated). |
| `>> file` | Append stdout to `file`. |
| `|` | Connect stdout of one command to stdin of the next. |
| `&` | Run the command (or the whole pipeline before it) in the background. |
| `&&` | Run the next command only if the previous one succeeded (exit status 0). |

Operators work with or without surrounding spaces: `sleep 5&` and
`sleep 5 &` are both accepted. Quoted text is never treated as an operator,
so `echo "&&"` just prints `&&`.

---

## Architecture

The shell follows the classic **read → parse → execute** loop, split into one
module per phase so each can be studied (and tested) in isolation:

```
            ┌──────────── main.c ────────────┐
            │  REPL: prompt, read line, loop │
            └───────┬───────────────┬────────┘
                    │               │
             tokenize()        parse_tokens()        (pure functions,
                    │               │                unit-testable)
                    ▼               ▼
        ┌─────────────────────────────────┐
        │ token_t[]  →  cmds[]/pipelines[]│
        └───────────────┬─────────────────┘
                        │
              for each pipeline
                        │
        ┌───────────────┴────────────────┐
        │  built-in? → handle_builtin()  │   builtin.c (runs in-process)
        │  otherwise → execute_pipeline()│   execute.c  (fork/exec dance)
        └───────────────┬────────────────┘
                        │
        jobs.c (background table + reaping)
        signals.c (terminal control, SIGINT)
        redirect.c (child-side < > >>)
```

### Files

| File | Responsibility |
|---|---|
| `shell.h` | Shared types (`token_t`, `command_t`, `pipeline_t`, `job_t`) and module interfaces. |
| `main.c` | The read–eval–print loop. Owns the buffers and the `&&` status chain. |
| `tokenizer.c` | Splits raw input into typed tokens; handles quoting and attached operators. |
| `parser.c` | Builds `command_t` (argv + redirections) and `pipeline_t` slices; reports syntax errors. |
| `execute.c` | Forks children, wires pipes, hands over the terminal, waits for foreground pipelines. |
| `redirect.c` | Opens/dups redirection files — runs **in the child** only. |
| `jobs.c` | Fixed-size job table, background reaping, `jobs` listing. |
| `signals.c` | Interactive terminal setup, foreground process group management, SIGINT forwarding. |
| `builtin.c` | The built-in commands (executed by the shell itself, no `fork`). |
| `tests/` | Unit tests for tokenizer/parser + end-to-end tests, including a real-PTY Ctrl-C test. |

### The data model

Three small structs carry one line of input through the pipeline:

```c
token_t     { text, type }              // one token: WORD, AMP, AND, PIPE, RED_IN, ...
command_t   { argv[], infile, outfile } // one command + its redirections
pipeline_t  { start, count, background, run_if_success }
                                        // one slice of cmds[] joined by '|'
```

A line like `echo hi | tr a-z A-Z & echo done && pwd` becomes:

```text
cmds:      [0] echo hi      [1] tr a-z A-Z      [2] echo done      [3] pwd
pipelines: [0] start=0 count=2 background=1    [1] start=2 count=1    [2] start=3 count=1 run_if_success=1
```

---

## How Each Feature Works

These are the concepts the project is meant to teach. Read the matching
source file alongside each section.

### 1. Tokenizing (tokenizer.c)

The tokenizer is a single pass over the input buffer. Instead of copying
tokens into new memory, it **writes `'\0'` terminators into the original
buffer** and returns pointers into it — a common and efficient C idiom.

Two details worth studying:

- **Typing, not just splitting.** Tokens are tagged (`TOKEN_WORD`,
  `TOKEN_AMP`, `TOKEN_AND`, `TOKEN_PIPE`, ...). A quoted `"&"` becomes
  `TOKEN_WORD`, so `echo "&"` prints an ampersand instead of starting a
  background job.
- **Attached operators.** `sleep 5&` must behave like `sleep 5 &`. When a
  word ends right before an operator, the `'\0'` terminator overwrites the
  operator's own byte, so the tokenizer re-emits it explicitly. `&&` is
  recognized as one token.

### 2. Parsing (parser.c)

`parse_tokens()` walks the token array and groups tokens into
`command_t` records and `pipeline_t` slices. It also enforces the grammar:
`& echo hi`, `echo |`, `echo &&`, or `echo >` (missing filename) are all
rejected with a syntax error before anything is executed.

Redirection targets (`< in > out`) are stored in the `command_t`, not
applied here — applying them is the child's job.

### 3. Executing a pipeline (execute.c)

This is the heart of the shell and the classic pattern taught in OS courses:

```
parent                          child (after fork)
──────                          ──────────────────
pipe()      ─┐
fork()      ─┤                 setpgid()        → join its process group
waitpid()   ─┘                 dup2() pipes onto fd 0/1
                               apply_redirection()  (< > >>)
                               execvp(cmd, argv)    → becomes the program
```

- **One process per stage.** A pipeline of `n` commands forks `n` children.
  The shell creates a `pipe()` for each adjacent pair, and each child dups
  the pipe ends onto its stdin/stdout, then `execvp()`s.
- **Both sides of `pipefd` are closed in both processes** after the dup. A
  leaked write-end is the classic cause of a `cat` that never sees EOF.
- **Errors never take down the shell.** If `execvp()` fails (e.g. a typo),
  the child prints the error and `_exit(127)` — mirroring real shells.

### 4. Background jobs (jobs.c)

A trailing `&` marks a pipeline as background. The parent does **not** call
`waitpid()` on it; instead it records the PID(s) in a fixed-size job table
and prints `[1] 4321`.

Reaping happens in `jobs_reap()`, called at the top of every loop
iteration, using `waitpid(-1, ..., WNOHANG)`. When every stage of a job has
been collected, the shell prints `[1] Done sleep 10`.

> **Why no SIGCHLD handler?** A handler that calls `waitpid(-1, ...)` can
> reap a **foreground** child before the main loop's `waitpid(pid)` does,
> making the shell think the command already finished. Keeping all reaping
> in one place (`jobs_reap()` between commands) removes that race entirely.
> You can see the comment at the top of `jobs.c`.

Background children get `/dev/null` on stdin (so they cannot steal the
shell's input) unless they redirect `< file` themselves.

### 5. Signals and terminal control (signals.c)

This is the subtlest part, and a great demonstration of *process groups*
and the *controlling terminal*:

- On startup (if stdin is a tty) the shell creates its own process group
  and becomes the **foreground process group** of the terminal with
  `tcsetpgrp()`.
- Before running a foreground pipeline, the shell gives the terminal to
  the job's process group (`shell_set_foreground()`), and takes it back
  (`shell_restore_foreground()`) when the job finishes. This is exactly
  what bash does.
- **Ctrl-C then "just works"**: the terminal delivers SIGINT to the
  *foreground process group only* — the command — and never to the shell.
  That is why a background `sleep 10 &` survives Ctrl-C: it sits in its own
  background process group.
- **Ctrl-C at the prompt**: the shell installs its own SIGINT handler
  (without `SA_RESTART`), so a pending `fgets()` returns `EINTR`, the loop
  discards the partial line and redraws the prompt.
- If SIGINT reaches the shell process directly (e.g. `kill -INT` on the
  shell), the handler forwards it to the current foreground job's group,
  so behavior is consistent.

The fork is bracketed by blocking SIGINT (`sigprocmask`) so a Ctrl-C during
the fork/terminal-handoff window cannot be lost between parent and child.

### 6. Conditional execution `&&` (main.c)

The parser attaches a `run_if_success` flag to each pipeline. The REPL
tracks `last_status` — the exit status of the previous pipeline — and skips
any pipeline whose `run_if_success` is set while `last_status != 0`.
Built-ins return their status from `handle_builtin()`, and `execute_pipeline()`
returns the last stage's exit status, so `false | true && echo ok` prints
`ok` (a pipeline's status is its **last** stage, like real shells).

---

## Testing

```bash
make test
```

| Test | What it covers |
|---|---|
| `tests/tokenizer_test.c` | Token splitting, quoting, attached operators, token typing. |
| `tests/parser_test.c` | Command/pipeline grouping, redirections, syntax errors. |
| `tests/shell_test.py` | End-to-end runs: pipelines, redirection, jobs, `&&`, built-ins. |
| `tests/signal_test.py` | Opens a **real pseudo-terminal (PTY)** and sends actual Ctrl-C bytes: verifies prompt redraw, foreground-pipeline interruption, and that background jobs survive. |

The tokenizer/parser tests are plain C programs using `assert`, so they can
be run under `gdb` or `valgrind`:

```bash
make tokenizer_test && ./tokenizer_test
valgrind ./n-shell        # useful during development
```

The tokenizer and parser are **pure functions** (input → structs, no global
state), which is what makes them unit-testable. That separation is
deliberate and worth imitating in your own projects.

---

## Limitations

Being a teaching artifact, `n-shell` omits many conveniences:

- No line editing (no arrow keys / history) — input is raw `fgets()`.
- No job control commands: `fg`, `bg`, and Ctrl-Z suspension are not
  implemented (`SIGTSTP` is ignored in the shell; see the `TODO` in `main.c`).
- No environment/variable expansion: `$VAR`, `~`, globs (`*.c`) are literal.
- No scripting constructs: `if`, `for`, `;` sequencing, subshells `( )`.
- Fixed-size buffers (`MAX_CMD_LEN 1024`, `MAX_ARGS 128`, `MAX_JOBS 16`).
- No quoting inside words (`echo a"b"c`), no escapes (`\&`).
- `&&` only — there is no `||`.

---

## Suggested Exercises

The codebase is small on purpose, so it can be extended. Some natural next
steps, roughly in order of difficulty:

1. **Environment expansion** — replace `$HOME`/`$USER` with `getenv()` in
   `tokenize()` or in a new pre-pass.
2. **The `||` operator** — you already have `run_if_success`; add the
   negation. Touches `tokenizer.c`, `parser.c`, `main.c`.
3. **Ctrl-Z and `fg`/`bg`** — stop ignoring `SIGTSTP`, mark jobs as
   stopped with `WUNTRACED`, and resume with `killpg(SIGCONT)`. This is the
   classic "full job control" milestone.
4. **Globbing** — expand `*.c` with `glob(3)` before parsing.
5. **History & line editing** — swap `fgets()` for GNU `readline()`.
6. **Remove the fixed limits** — grow `argv`/`cmds` dynamically.

---

## Project Layout

```
.
├── Makefile
├── shell.h            # shared types + module interfaces
├── main.c             # REPL
├── tokenizer.c        # lexer
├── parser.c           # parser
├── execute.c          # fork/exec/pipe orchestration
├── redirect.c         # child-side I/O redirection
├── jobs.c             # background job table
├── signals.c          # terminal + signal management
├── builtin.c          # built-in commands
└── tests/
    ├── tokenizer_test.c
    ├── parser_test.c
    ├── shell_test.py
    └── signal_test.py
```
