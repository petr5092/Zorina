/* Shibanov P. G., PVBO-01-24. PR7 task 4: alarm-based sleep.
 * Single-threaded demonstration; owns SIGALRM during the call.
 * An existing earlier alarm is delivered to its original handler on time;
 * a later alarm is restored with its remaining whole-second duration. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include "common.h"
static volatile sig_atomic_t expired = 0, usr_seen = 0, old_seen = 0;
static void on_alarm(int sig) { (void)sig; expired = 1; }
static void on_usr(int sig) { (void)sig; usr_seen = 1; }
static void on_old_alarm(int sig) { (void)sig; old_seen = 1; }

/* sigsuspend is the atomic mask-change-plus-pause operation. Other caught
 * signals wake it, but do not finish the current alarm interval. */
int sleep_with_alarm(unsigned int seconds)
{
    struct sigaction action, original;
    sigset_t alarmset, oldmask, waitmask;
    unsigned int previous, remaining, interval;
    int ok;
    if (!seconds) return 1;
    sigemptyset(&alarmset);
    sigaddset(&alarmset, SIGALRM);
    if (sigprocmask(SIG_BLOCK, &alarmset, &oldmask) < 0) return 0;
    if (sigismember(&oldmask, SIGALRM)) {
        sigprocmask(SIG_SETMASK, &oldmask, NULL); errno = EINVAL; return 0;
    }
    action.sa_handler = on_alarm;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    if (sigaction(SIGALRM, &action, &original) < 0) {
        sigprocmask(SIG_SETMASK, &oldmask, NULL); return 0;
    }
    previous = alarm(0);
    remaining = seconds;
    waitmask = oldmask;
    sigdelset(&waitmask, SIGALRM);
    ok = 1;
    while (remaining) {
        interval = remaining;
        if (previous && previous < interval) interval = previous;
        expired = 0;
        alarm(interval);
        while (!expired) sigsuspend(&waitmask);
        alarm(0);
        remaining -= interval;
        if (previous) {
            previous -= interval;
            if (!previous) {
                /* Deliver, do not call a handler as an ordinary C function:
                 * SIG_IGN and SIG_DFL must retain their normal semantics. */
                if (sigaction(SIGALRM, &original, NULL) < 0 ||
                    raise(SIGALRM) != 0 ||
                    sigprocmask(SIG_SETMASK, &waitmask, NULL) < 0 ||
                    sigprocmask(SIG_BLOCK, &alarmset, NULL) < 0 ||
                    sigaction(SIGALRM, &action, NULL) < 0) { ok = 0; break; }
            }
        }
    }
    alarm(0);
    if (sigaction(SIGALRM, &original, NULL) < 0) ok = 0;
    if (previous) alarm(previous);
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0) ok = 0;
    return ok;
}

/* Optional old alarm and SIGUSR1 allow checking restoration and restart. */
int main(int argc, char **argv)
{
    struct sigaction action;
    struct timespec start, finish;
    unsigned int seconds, previous, left;
    int ok;
    seconds = 2;
    previous = 0;
    if (argc > 3 || (argc >= 2 && !parse_seconds(argv[1], &seconds)) ||
        (argc == 3 && !parse_seconds(argv[2], &previous))) return 1;
    action.sa_handler = on_usr;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    if (sigaction(SIGUSR1, &action, NULL) < 0) return 1;
    action.sa_handler = on_old_alarm;
    if (sigaction(SIGALRM, &action, NULL) < 0) return 1;
    if (previous) alarm(previous);
    printf("READY pid=%ld sleep=%u previous_alarm=%u\n",
           (long)getpid(), seconds, previous);
    fflush(stdout);
    if (clock_gettime(CLOCK_MONOTONIC, &start) < 0) return 1;
    ok = sleep_with_alarm(seconds);
    if (clock_gettime(CLOCK_MONOTONIC, &finish) < 0) return 1;
    left = alarm(0);
    printf("elapsed=%.3f usr1=%d old_alarm_delivered=%d previous_remaining=%u\n",
           (double)(finish.tv_sec - start.tv_sec) +
           (finish.tv_nsec - start.tv_nsec) / 1000000000.0,
           (int)usr_seen, (int)old_seen, left);
    return ok ? 0 : 1;
}
