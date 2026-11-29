/* Shibanov P. G., PVBO-01-24. Modified pulse with orderly SIGTERM shutdown. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include "common.h"
static volatile sig_atomic_t stopping = 0;

/* Async handler only sets a flag; printing is done in the worker loop. */
static void on_term(int sig) { (void)sig; stopping = 1; }

/* Each child acknowledges readiness by stopping before the experiment starts. */
static void worker(int number)
{
    struct sigaction action;
    action.sa_handler = on_term;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    if (sigaction(SIGTERM, &action, NULL) < 0) _exit(1);
    raise(SIGSTOP);
    while (!stopping) {
        printf("worker=%d pid=%ld alive\n", number, (long)getpid());
        delay_ms(250);
    }
    printf("worker=%d graceful exit\n", number);
    _exit(0);
}

/* Show state changes with waitpid confirmations, then collect exact PIDs. */
int main(int argc, char **argv)
{
    pid_t children[2];
    unsigned int seconds;
    int i, status, ok;
    seconds = 1;
    if (argc > 2 || (argc == 2 && (!parse_seconds(argv[1], &seconds) || !seconds)))
        return 1;
    setvbuf(stdout, NULL, _IONBF, 0);
    children[0] = children[1] = -1;
    ok = 1;
    for (i = 0; i < 2; ++i) {
        children[i] = fork();
        if (children[i] == 0) worker(i + 1);
        if (children[i] < 0 || !collect(children[i], WUNTRACED, &status) ||
            !WIFSTOPPED(status)) { ok = 0; break; }
    }
    if (ok) {
        puts("READY: both children stopped");
        for (i = 0; i < 2; ++i) if (kill(children[i], SIGCONT) < 0) ok = 0;
        delay_ms(seconds * 1000);
        if (kill(children[0], SIGSTOP) < 0 ||
            !collect(children[0], WUNTRACED, &status)) ok = 0;
        puts("STOP: child 1, child 2 continues");
        delay_ms(seconds * 1000);
        if (kill(children[0], SIGCONT) < 0) ok = 0;
        puts("CONT: child 1");
        delay_ms(seconds * 1000);
    }
    for (i = 0; i < 2; ++i) if (children[i] > 0) {
        if (kill(children[i], SIGTERM) < 0) ok = 0;
        kill(children[i], SIGCONT);
        if (!collect(children[i], 0, &status) || !WIFEXITED(status) ||
            WEXITSTATUS(status) != 0) ok = 0;
        else printf("REAP: pid=%ld exit=0\n", (long)children[i]);
    }
    return ok ? 0 : 1;
}
