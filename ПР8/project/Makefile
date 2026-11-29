CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L
LDLIBS = -pthread -lrt
PROGRAMS = pipeline pipe_demo fifo_demo fifo_server fifo_client
all: $(PROGRAMS)
%: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)
clean:
	rm -f $(PROGRAMS)
.PHONY: all clean
