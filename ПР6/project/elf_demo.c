/* Shibanov P. G., PVBO-01-24. PR6: identifiable ELF sections. */
#include <stdio.h>
int initialized_value = 42;       /* .data */
int zero_values[1024];            /* .bss */
const char message[] = "ELF demo"; /* .rodata */

/* main is stored in .text. */
int main(void)
{
    printf("%s: initialized=%d zero=%d\n", message, initialized_value, zero_values[0]);
    return 0;
}
