CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

all: parent_proccess child_proccess

parent_proccess: parent_proccess.c
	$(CC) $(CFLAGS) $< -o $@

child_proccess: child_proccess.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f parent_proccess child_proccess

.PHONY: all clean
