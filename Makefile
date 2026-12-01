CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L

OBJ     = main.o tokenizer.o signals.o builtin.o redirect.o jobs.o parser.o execute.o
TARGET  = n-shell

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c shell.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) tokenizer_test parser_test

tokenizer_test: tests/tokenizer_test.c tokenizer.c shell.h
	$(CC) $(CFLAGS) -o $@ tests/tokenizer_test.c tokenizer.c

parser_test: tests/parser_test.c tokenizer.c parser.c shell.h
	$(CC) $(CFLAGS) -o $@ tests/parser_test.c tokenizer.c parser.c

test: tokenizer_test parser_test $(TARGET)
	./tokenizer_test
	./parser_test
	python3 tests/shell_test.py
	python3 tests/signal_test.py

.PHONY: all clean test
