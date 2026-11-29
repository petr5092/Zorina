CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L
LDLIBS = -pthread -lrt
PROGRAMS = shared_posix shm_write shm_read msgq_send msgq_recv
all: $(PROGRAMS)
%: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)
clean:
	rm -f $(PROGRAMS)
.PHONY: all clean
