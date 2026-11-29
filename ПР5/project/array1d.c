/* Shibanov P. G., PVBO-01-24. PR5: dynamic array and address analysis. */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <errno.h>

/* Keep dimension validation in this standalone program. */
static int dimension(const char *text, size_t *value)
{
    char *end;
    unsigned long number;
    if (text == NULL || *text == '-' || *text == '+') return 0;
    errno = 0;
    number = strtoul(text, &end, 10);
    if (errno || end == text || *end || number == 0 || number > 10000UL)
        return 0;
    *value = (size_t)number;
    return 1;
}

/* Allocate, inspect, resize and release a contiguous array. */
int main(int argc, char **argv)
{
    size_t n, i;
    int *array, *resized;
    n = 5;
    if (argc > 2 || (argc == 2 && !dimension(argv[1], &n))) {
        fprintf(stderr, "Usage: %s [N:1..10000]\n", argv[0]);
        return 1;
    }
    array = malloc(n * sizeof *array);
    if (array == NULL) { perror("malloc"); return 1; }
    printf("N=%lu sizeof(int)=%lu sizeof(int*)=%lu\n",
           (unsigned long)n, (unsigned long)sizeof *array,
           (unsigned long)sizeof array);
    for (i = 0; i < n; ++i) {
        array[i] = (int)(10 * (i + 1));
        printf("a[%lu]=%d address=%p offset=%ld bytes\n",
               (unsigned long)i, array[i], (void *)&array[i],
               (long)((char *)&array[i] - (char *)array));
    }
    /* Use a temporary pointer: failure must not lose the original block. */
    resized = realloc(array, (n + 2) * sizeof *array);
    if (resized == NULL) { perror("realloc"); free(array); return 1; }
    array = resized;
    array[n] = 0;
    array[n + 1] = 0;
    printf("realloc: N=%lu first=%d last_old=%d new_values=%d,%d\n",
           (unsigned long)(n + 2), array[0], array[n - 1],
           array[n], array[n + 1]);
    free(array);
    array = NULL;
    puts("Memory released; pointer reset to NULL.");
    return 0;
}
