CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L
LDLIBS = -pthread -lrt
PROGRAMS = counter sem_server sem_client mutex_counter
all: $(PROGRAMS)
%: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)
clean:
	rm -f $(PROGRAMS)
.PHONY: all clean
