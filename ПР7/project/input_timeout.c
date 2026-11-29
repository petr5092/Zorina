/* Shibanov P. G., PVBO-01-24. PR7 task 3: a ten-second input deadline. */
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include "common.h"
static volatile sig_atomic_t expired = 0;
static void on_alarm(int sig) { (void)sig; expired = 1; }

/* Atomically unblock SIGALRM while waiting for input. A one-character fgets
 * demonstrates stdio input without waiting for an entire unterminated pipe line.
 * The separate fgets_interrupt experiment studies EINTR inside fgets itself. */
int main(int argc, char **argv)
{
    struct sigaction action, oldaction;
    sigset_t block, oldmask, waitmask, pending;
    fd_set readers;
    unsigned int seconds;
    int ready, got, ok, use_stdio, pending_signal;
    char buffer[2];
    seconds = 10;
    use_stdio = argc >= 2 && strcmp(argv[1], "fgets") == 0;
    if (argc > 3 || (argc >= 2 && !use_stdio && strcmp(argv[1], "read") != 0) ||
        (argc == 3 && (!parse_seconds(argv[2], &seconds) || !seconds))) return 1;
    action.sa_handler = on_alarm;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigemptyset(&block);
    sigaddset(&block, SIGALRM);
    if (sigprocmask(SIG_BLOCK, &block, &oldmask) < 0) return 1;
    if (sigaction(SIGALRM, &action, &oldaction) < 0) {
        sigprocmask(SIG_SETMASK, &oldmask, NULL); return 1;
    }
    waitmask = oldmask;
    sigdelset(&waitmask, SIGALRM);
    setvbuf(stdin, NULL, _IONBF, 0);
    printf("Waiting up to %u seconds (%s).\n", seconds, use_stdio ? "fgets" : "read");
    fflush(stdout);
    alarm(seconds);
    ok = 1;
    for (;;) {
        FD_ZERO(&readers);
        FD_SET(STDIN_FILENO, &readers);
        ready = pselect(STDIN_FILENO + 1, &readers, NULL, NULL, NULL, &waitmask);
        if (ready < 0 && errno != EINTR) { perror("pselect"); ok = 0; break; }
        if (expired) { puts("Нет ввода"); break; }
        if (ready <= 0) continue;
        if (use_stdio) got = fgets(buffer, sizeof buffer, stdin) != NULL;
        else got = (int)read(STDIN_FILENO, buffer, 1);
        if (got < 0 && errno == EINTR) continue;
        if (got < 0 || (use_stdio && ferror(stdin))) {
            perror("input"); ok = 0; break;
        }
        puts(got ? "Спасибо" : "Нет ввода (EOF)");
        break;
    }
    alarm(0);
    /* Input and the deadline may become ready together. Remove our pending
     * alarm before restoring SIG_DFL, or cleanup could terminate the process. */
    if (sigpending(&pending) == 0 && sigismember(&pending, SIGALRM)) {
        if (sigwait(&block, &pending_signal) != 0) ok = 0;
    }
    sigaction(SIGALRM, &oldaction, NULL);
    sigprocmask(SIG_SETMASK, &oldmask, NULL);
    return ok ? 0 : 1;
}
