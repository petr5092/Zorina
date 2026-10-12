CC = gcc
CFLAGS = -std=c89 -Wall -pedantic -D_POSIX_C_SOURCE=200809L

all: prog1 process prog1_base fork1 fork2 myexec redirect

prog1: prog1.c
	$(CC) $(CFLAGS) prog1.c -o prog1

process: process.c
	$(CC) $(CFLAGS) process.c -o process

prog1_base: prog1_base.c
	$(CC) $(CFLAGS) prog1_base.c -o prog1_base

fork1: fork1.c
	$(CC) $(CFLAGS) fork1.c -o fork1

fork2: fork2.c
	$(CC) $(CFLAGS) fork2.c -o fork2

myexec: myexec.c
	$(CC) $(CFLAGS) myexec.c -o myexec

redirect: redirect.c
	$(CC) $(CFLAGS) redirect.c -o redirect

clean:
	rm -f prog1 process prog1_base fork1 fork2 myexec redirect *.o
