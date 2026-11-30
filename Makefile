CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L

OBJ     = main.o tokenizer.o signals.o builtin.o redirect.o jobs.o
TARGET  = myshell

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c shell.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) tokenizer_test

tokenizer_test: tests/tokenizer_test.c tokenizer.c shell.h
	$(CC) $(CFLAGS) -o $@ tests/tokenizer_test.c tokenizer.c

test: tokenizer_test
	./tokenizer_test

.PHONY: all clean test
