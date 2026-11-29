/* Shibanov P. G., PVBO-01-24. Listing 10.2: intentionally undefined C.
 * Run only as an isolated experiment. An actual trap is platform-dependent. */
#include <stdio.h>
int main(void)
{
    volatile int numerator, denominator;
    int result;
    numerator = 121;
    denominator = 0;
    puts("Intentional integer division by zero (undefined behavior in C).");
    fflush(stdout);
    result = numerator / denominator;
    printf("result=%d\n", result);
    return 0;
}
