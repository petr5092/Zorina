/* Shibanov P. G., PVBO-01-24. Literal alarm/pause teaching baseline.
 * There is a race between testing expired and pause. Use sleep_alarm in practice. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
static volatile sig_atomic_t expired = 0;
static void on_alarm(int sig) { (void)sig; expired = 1; }
int main(void)
{
    if (signal(SIGALRM, on_alarm) == SIG_ERR) return 1;
    alarm(1);
    while (!expired) pause();
    puts("alarm/pause baseline finished");
    return 0;
}
