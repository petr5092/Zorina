/* Shibanov P. G., PVBO-01-24. PR7: checked POSIX helpers. */
#include "common.h"
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/wait.h>

/* Parse a bounded duration; zero is accepted for nonblocking demos. */
int parse_seconds(const char *text, unsigned int *value)
{
    char *end;
    long number;
    errno = 0;
    number = strtol(text, &end, 10);
    if (errno || end == text || *end || number < 0 || number > 60) return 0;
    *value = (unsigned int)number;
    return 1;
}
/* Retry interrupted and partial writes; callers handle the failure. */
int write_all(int fd, const char *data, size_t count)
{
    ssize_t written;
    while (count) {
        written = write(fd, data, count);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return 0;
        data += written;
        count -= (size_t)written;
    }
    return 1;
}
/* Always collect the requested child, including after a signal. */
int collect(pid_t pid, int options, int *status)
{
    pid_t result;
    do { result = waitpid(pid, status, options); } while (result < 0 && errno == EINTR);
    return result == pid;
}
/* Complete a relative delay after unrelated signal delivery. */
void delay_ms(unsigned int milliseconds)
{
    struct timespec request, rest;
    request.tv_sec = milliseconds / 1000;
    request.tv_nsec = (long)(milliseconds % 1000) * 1000000L;
    while (nanosleep(&request, &rest) < 0 && errno == EINTR) request = rest;
}
