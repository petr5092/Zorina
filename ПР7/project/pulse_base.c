/* Shibanov P. G., PVBO-01-24. Listing 10.1, original signal sequence. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include "common.h"

/* Preserve the tutorial's two infinite workers and 3+3+3 second sequence.
 * Add checked fork/kill and reap children so the experiment leaves no zombies. */
int main(void)
{
    pid_t first, second;
    int status, ok;
    setvbuf(stdout, NULL, _IONBF, 0);
    first = fork();
    if (first < 0) { perror("fork"); return 1; }
    if (first == 0) {
        signal(SIGINT, SIG_DFL);
        for (;;) { puts("Pid1 is alive"); sleep(1); }
    }
    second = fork();
    if (second < 0) {
        perror("fork"); kill(first, SIGINT); collect(first, 0, &status); return 1;
    }
    if (second == 0) {
        signal(SIGINT, SIG_DFL);
        for (;;) { puts("Pid2 is alive"); sleep(1); }
    }
    sleep(3);
    ok = kill(first, SIGSTOP) == 0 && collect(first, WUNTRACED, &status);
    if (ok) puts("Parent: first child stopped");
    sleep(3);
    if (kill(first, SIGCONT) < 0) ok = 0;
    puts("Parent: first child continued");
    sleep(3);
    if (kill(first, SIGINT) < 0 || kill(second, SIGINT) < 0) ok = 0;
    if (!collect(first, 0, &status)) ok = 0;
    if (!collect(second, 0, &status)) ok = 0;
    puts("Parent: both children collected");
    return ok ? 0 : 1;
}
