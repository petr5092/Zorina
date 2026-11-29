/* Shibanov P. G., PVBO-01-24. PR7 task 1: small signal-controlled shell.
 * signal() is used as explicitly required by the assignment. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include "common.h"
#define MAX_JOBS 4
static volatile sig_atomic_t interrupted = 0, expired = 0;

/* Reinstall for systems with reset-on-delivery signal semantics. */
static void on_int(int sig) { signal(sig, on_int); interrupted = 1; }
static void on_alarm(int sig) { signal(sig, on_alarm); expired = 1; }

/* A child is in its own process group; terminal Ctrl+C goes to the shell. */
static void job(int number)
{
    unsigned long tick;
    if (setpgid(0, 0) < 0) _exit(1);
    signal(SIGINT, SIG_DFL);
    signal(SIGALRM, SIG_DFL);
    raise(SIGSTOP);
    tick = 0;
    for (;;) {
        printf("job=%d pid=%ld tick=%lu\n", number, (long)getpid(), ++tick);
        delay_ms(200);
    }
}

/* Stop and confirm the exact worker before the shell reads commands. */
static int stop_job(pid_t pid)
{
    int status;
    if (kill(pid, SIGSTOP) < 0 || !collect(pid, WUNTRACED, &status)) return 0;
    return WIFSTOPPED(status);
}

/* Round robin. Managed signals are blocked while testing the flags;
 * sigsuspend atomically unblocks them during the wait, avoiding lost wakeups. */
static int schedule(pid_t *jobs, int count, unsigned int quantum)
{
    sigset_t managed, oldmask;
    int next, ok;
    sigemptyset(&managed);
    sigaddset(&managed, SIGINT);
    sigaddset(&managed, SIGALRM);
    if (sigprocmask(SIG_BLOCK, &managed, &oldmask) < 0) return 0;
    interrupted = 0;
    next = 0;
    ok = 1;
    while (!interrupted) {
        expired = 0;
        printf("RUN job=%d quantum=%u\n", next + 1, quantum);
        if (kill(jobs[next], SIGCONT) < 0) { ok = 0; break; }
        alarm(quantum);
        while (!interrupted && !expired) sigsuspend(&oldmask);
        alarm(0);
        if (!stop_job(jobs[next])) { ok = 0; break; }
        printf("STOP job=%d\n", next + 1);
        next = (next + 1) % count;
    }
    alarm(0);
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0) ok = 0;
    puts("SHELL: all jobs stopped; Ctrl+C returned control.");
    return ok;
}

/* Commands: start N, run, list, quit. At every prompt every job is stopped. */
int main(int argc, char **argv)
{
    pid_t jobs[MAX_JOBS];
    unsigned int quantum, requested;
    int count, i, status, ok;
    char line[128];
    quantum = 2;
    if (argc > 2 || (argc == 2 && (!parse_seconds(argv[1], &quantum) || !quantum)))
        return 1;
    setvbuf(stdout, NULL, _IONBF, 0);
    if (signal(SIGINT, on_int) == SIG_ERR || signal(SIGALRM, on_alarm) == SIG_ERR)
        return 1;
    count = 0;
    ok = 1;
    puts("Commands: start N (1..4), run, list, quit. Ctrl+C stops scheduling.");
    for (;;) {
        printf("pr7> ");
        if (!fgets(line, sizeof line, stdin)) {
            if (ferror(stdin) && errno == EINTR) { clearerr(stdin); continue; }
            break;
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "start ", 6) == 0 && count == 0 &&
            parse_seconds(line + 6, &requested) && requested >= 1 &&
            requested <= MAX_JOBS) {
            for (i = 0; i < (int)requested; ++i) {
                jobs[count] = fork();
                if (jobs[count] == 0) job(count + 1);
                if (jobs[count] < 0) { perror("fork"); ok = 0; break; }
                ++count;
                if (!collect(jobs[count - 1], WUNTRACED, &status) ||
                    !WIFSTOPPED(status)) { ok = 0; break; }
                printf("CREATED job=%d pid=%ld state=STOPPED\n",
                       count, (long)jobs[count - 1]);
            }
            if (!ok) break;
        } else if (strcmp(line, "run") == 0 && count) {
            if (!schedule(jobs, count, quantum)) { ok = 0; break; }
        } else if (strcmp(line, "list") == 0) {
            for (i = 0; i < count; ++i)
                printf("job=%d pid=%ld state=STOPPED\n", i + 1, (long)jobs[i]);
        } else if (strcmp(line, "quit") == 0) break;
        else puts("Use start N once, then run, list or quit.");
    }
    alarm(0);
    for (i = 0; i < count; ++i) {
        if (kill(jobs[i], SIGTERM) < 0 && errno != ESRCH) ok = 0;
        kill(jobs[i], SIGCONT);
        if (!collect(jobs[i], 0, &status)) ok = 0;
    }
    puts("All jobs collected. Goodbye.");
    return ok ? 0 : 1;
}
