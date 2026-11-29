/* Shibanov P. G., PVBO-01-24. PR7: measure an interrupted fgets call. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
static volatile sig_atomic_t seen = 0;
static void on_alarm(int sig) { (void)sig; seen = 1; }

/* This isolated experiment intentionally blocks directly inside fgets.
 * Without SA_RESTART observe NULL, ferror!=0 and errno=EINTR on this host.
 * With SA_RESTART the call waits for input or EOF after the handler returns. */
int main(int argc, char **argv)
{
    struct sigaction action;
    char buffer[64], *result;
    int error;
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "restart") != 0)) return 1;
    action.sa_handler = on_alarm;
    sigemptyset(&action.sa_mask);
    action.sa_flags = argc == 2 ? SA_RESTART : 0;
    if (sigaction(SIGALRM, &action, NULL) < 0) return 1;
    puts("READY: fgets, alarm=1 second");
    fflush(stdout);
    alarm(1);
    errno = 0;
    result = fgets(buffer, sizeof buffer, stdin);
    error = errno;
    alarm(0);
    printf("result=%s signal=%d ferror=%d feof=%d errno=%d EINTR=%d\n",
           result ? "DATA" : "NULL", (int)seen, ferror(stdin) != 0,
           feof(stdin) != 0, error, error == EINTR);
    return 0;
}
