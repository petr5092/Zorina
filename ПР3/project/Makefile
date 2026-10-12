CC = gcc
CFLAGS = -std=c89 -Wall -pedantic -D_POSIX_C_SOURCE=200809L

all: prog1 process welcome format_io

prog1: prog1.c
	$(CC) $(CFLAGS) prog1.c -o prog1

process: process.c
	$(CC) $(CFLAGS) process.c -o process

welcome: welcome.c
	$(CC) $(CFLAGS) welcome.c -o welcome

format_io: format_io.c
	$(CC) $(CFLAGS) format_io.c -o format_io

clean:
	rm -f prog1 process welcome format_io *.o
