/* Shibanov P. G., PVBO-01-24. PR7 task 2: interruptible file viewer. */
#include <stdio.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include "common.h"
static volatile sig_atomic_t interrupted = 0;

/* Only signal registration and a flag are changed asynchronously. */
static void on_int(int sig) { signal(sig, on_int); interrupted = 1; }

/* Ask outside the handler. Read a complete answer line, including its newline. */
static char ask(void)
{
    char ch, answer;
    ssize_t result;
    answer = '\0';
    if (!write_all(STDERR_FILENO, "\nПродолжать? [y/n/r] ",
                   strlen("\nПродолжать? [y/n/r] "))) return 'n';
    for (;;) {
        result = read(STDIN_FILENO, &ch, 1);
        if (result < 0 && errno == EINTR) continue;
        if (result <= 0) return 'n';
        if (ch == '\n') return answer;
        if (answer == '\0' && (ch == 'y' || ch == 'n' || ch == 'r')) answer = ch;
    }
}

/* Default /etc/termcap; a clearly reported terminfo-derived fallback is bundled. */
int main(int argc, char **argv)
{
    const char *path;
    int fd, ok;
    char ch, answer;
    ssize_t got;
    struct timespec request;
    if (argc > 2) return 1;
    path = argc == 2 ? argv[1] : "/etc/termcap";
    fd = open(path, O_RDONLY);
    if (fd < 0 && argc == 1 && errno == ENOENT) {
        path = "fixtures/termcap";
        fprintf(stderr, "/etc/termcap is absent; using %s (infocmp -Cr xterm).\n", path);
        fd = open(path, O_RDONLY);
    }
    if (fd < 0) { perror(path); return 1; }
    if (signal(SIGINT, on_int) == SIG_ERR) { close(fd); return 1; }
    fprintf(stderr, "FILE=%s; press Ctrl+C for y/n/r.\n", path);
    ok = 1;
    for (;;) {
        if (interrupted) {
            answer = ask();
            interrupted = 0;
            if (answer == 'n') break;
            if (answer == 'r') {
                if (lseek(fd, 0L, SEEK_SET) < 0) { perror("lseek"); ok = 0; break; }
                fputs("RESTART offset=0\n", stderr);
            } else if (answer != 'y') { interrupted = 1; continue; }
        }
        got = read(fd, &ch, 1);
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) { perror("read"); ok = 0; break; }
        if (!got) break;
        if (!write_all(STDOUT_FILENO, &ch, 1)) { ok = 0; break; }
        if (ch == '\n') {
            request.tv_sec = 0;
            request.tv_nsec = 100000000L;
            /* Do not restart: SIGINT should open the menu immediately. */
            nanosleep(&request, NULL);
        }
    }
    if (close(fd) < 0) ok = 0;
    return ok ? 0 : 1;
}
