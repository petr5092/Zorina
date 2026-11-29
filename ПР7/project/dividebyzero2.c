/* Shibanov P. G., PVBO-01-24. Listing 10.3 with async-safe termination. */
#include <stdio.h>
#include <signal.h>
#include <unistd.h>

/* A hardware SIGFPE must not return to the faulting instruction. */
static void on_fpe(int sig)
{
    static const char message[] = "Received SIGFPE; terminating safely.\n";
    (void)sig;
    (void)write(STDERR_FILENO, message, sizeof message - 1);
    _exit(2);
}
int main(void)
{
    volatile int numerator, denominator;
    int result;
    if (signal(SIGFPE, on_fpe) == SIG_ERR) { perror("signal"); return 1; }
    numerator = 121;
    denominator = 0;
    puts("Intentional integer division by zero on this Linux/x86-64 host.");
    fflush(stdout);
    result = numerator / denominator;
    printf("result=%d\n", result);
    return 0;
}
