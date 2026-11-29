CC = gcc
CPPFLAGS = -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
CFLAGS = -std=c89 -Wall -Wextra -pedantic -Werror -g -O0
PROGRAMS = pulse_base pulse dividebyzero1 dividebyzero2 signal_shell termcap_view input_timeout fgets_interrupt sleep_alarm_base sleep_alarm
.PHONY: all clean
all: $(PROGRAMS)
%: %.c common.c common.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $< common.c -o $@
clean:
	rm -f $(PROGRAMS)
