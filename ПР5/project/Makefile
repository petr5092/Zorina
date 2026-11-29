CC = gcc
CPPFLAGS = -D_POSIX_C_SOURCE=200809L
CFLAGS = -std=c89 -Wall -Wextra -pedantic -Werror -g
PROGRAMS = array1d array2d stats26
all: $(PROGRAMS)
%: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $< -o $@
run: all
	./array1d 5
	./array2d 3 4
	printf '8\n1 2 2 3 4 4 4 8\n' | ./stats26
sanitize:
	$(MAKE) CFLAGS='$(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer' -B all
clean:
	rm -f $(PROGRAMS)
