CC = gcc
CFLAGS = -Wall -Wextra -std=c11

all: cg-shell

main: cg-shell.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f cg-shell
