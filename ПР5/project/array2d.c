/* Shibanov P. G., PVBO-01-24. PR5: R*C integers in a contiguous block. */
#include <stdio.h>
#include <stdlib.h>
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

/* Build row pointers over one zero-initialized data allocation. */
int main(int argc, char **argv)
{
    size_t rows, cols, i, j;
    int *data, **matrix;
    rows = 3;
    cols = 4;
    if (argc != 1 && (argc != 3 || !dimension(argv[1], &rows) ||
                     !dimension(argv[2], &cols))) {
        fprintf(stderr, "Usage: %s [rows cols], dimensions 1..10000\n", argv[0]);
        return 1;
    }
    if (rows > 10000 / cols) {
        fputs("At most 10000 elements are permitted.\n", stderr);
        return 1;
    }
    data = calloc(rows * cols, sizeof *data);
    matrix = malloc(rows * sizeof *matrix);
    if (data == NULL || matrix == NULL) {
        perror("allocate matrix"); free(data); free(matrix); return 1;
    }
    printf("rows=%lu cols=%lu N=%lu sizeof(int)=%lu initial=%d\n",
           (unsigned long)rows, (unsigned long)cols,
           (unsigned long)(rows * cols), (unsigned long)sizeof *data, data[0]);
    for (i = 0; i < rows; ++i) {
        matrix[i] = data + i * cols;
        for (j = 0; j < cols; ++j) {
            matrix[i][j] = (int)(i * cols + j + 1);
            printf("a[%lu][%lu]=%d address=%p offset=%ld bytes\n",
                   (unsigned long)i, (unsigned long)j, matrix[i][j],
                   (void *)&matrix[i][j],
                   (long)((char *)&matrix[i][j] - (char *)data));
        }
    }
    printf("row_stride=%lu bytes; row pointers occupy %lu bytes\n",
           (unsigned long)(cols * sizeof *data),
           (unsigned long)(rows * sizeof *matrix));
    free(matrix);
    free(data);
    puts("Both allocations released.");
    return 0;
}
