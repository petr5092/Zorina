/* Shibanov P. G., PVBO-01-24. PR5 variant 26, ANSI C89. */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

/* Read an integer with a checked conversion in this standalone program. */
static int read_integer(int *value)
{
    char token[128], *end;
    long number;
    if (scanf("%127s", token) != 1) return 0;
    errno = 0;
    number = strtol(token, &end, 10);
    if (errno || end == token || *end || number < INT_MIN || number > INT_MAX)
        return 0;
    *value = (int)number;
    return 1;
}

/* Compare integers without subtraction, which might overflow. */
static int compare_ints(const void *left, const void *right)
{
    int a, b;
    a = *(const int *)left;
    b = *(const int *)right;
    return (a > b) - (a < b);
}

/* Return status; output pointers carry mean, median and every tied mode.
 * The caller owns *modes and must free it. No repetitions => mode_count=0.
 * Input is unchanged; all outputs are committed only on success. */
int statistics26(const int *input, size_t n, double *mean, double *median,
                 int **modes, size_t *mode_count, size_t *frequency)
{
    int *sorted, *result;
    size_t i, j, best, count;
    long double sum;
    if (!input || !n || n > 10000 || !mean || !median || !modes ||
        !mode_count || !frequency) return 0;
    sorted = malloc(n * sizeof *sorted);
    result = malloc(n * sizeof *result);
    if (!sorted || !result) { free(sorted); free(result); return 0; }
    sum = 0.0L;
    for (i = 0; i < n; ++i) { sorted[i] = input[i]; sum += input[i]; }
    qsort(sorted, n, sizeof *sorted, compare_ints);
    best = 0;
    count = 0;
    for (i = 0; i < n; i = j) {
        j = i + 1;
        while (j < n && sorted[j] == sorted[i]) ++j;
        if (j - i > best) { best = j - i; count = 0; }
        if (j - i == best) result[count++] = sorted[i];
    }
    *mean = (double)(sum / n);
    if (n % 2) *median = sorted[n / 2];
    else *median = sorted[n / 2 - 1] / 2.0 + sorted[n / 2] / 2.0;
    if (best == 1) count = 0;
    *modes = result;
    *mode_count = count;
    *frequency = best;
    free(sorted);
    return 1;
}

/* Read N integers and call the analysis function through a function pointer. */
int main(void)
{
    int length, *array, *modes;
    size_t n, i, count, frequency;
    double mean, median;
    int (*function)(const int *, size_t, double *, double *, int **,
                    size_t *, size_t *);
    puts("Enter N (1..10000), then N integer values:");
    if (!read_integer(&length) || length <= 0 || length > 10000) {
        fputs("Invalid N.\n", stderr); return 1;
    }
    n = (size_t)length;
    array = malloc(n * sizeof *array);
    if (!array) { perror("malloc"); return 1; }
    for (i = 0; i < n; ++i) {
        if (!read_integer(&array[i])) {
            fputs("Invalid or missing integer.\n", stderr); free(array); return 1;
        }
    }
    function = statistics26;
    if (!function(array, n, &mean, &median, &modes, &count, &frequency)) {
        fputs("Statistics failed.\n", stderr); free(array); return 1;
    }
    printf("mean=%.10g\nmedian=%.10g\n", mean, median);
    if (!count) puts("modes=none (no repeated values)");
    else {
        printf("modes=");
        for (i = 0; i < count; ++i) printf("%s%d", i ? "," : "", modes[i]);
        printf(" frequency=%lu\n", (unsigned long)frequency);
    }
    free(modes);
    free(array);
    return 0;
}
