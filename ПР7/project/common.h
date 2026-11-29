#ifndef PR7_COMMON_H
#define PR7_COMMON_H
#include <sys/types.h>
#include <stddef.h>
int parse_seconds(const char *text, unsigned int *value);
int write_all(int fd, const char *data, size_t count);
int collect(pid_t pid, int options, int *status);
void delay_ms(unsigned int milliseconds);
#endif
