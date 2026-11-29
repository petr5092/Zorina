#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

int main(int argc, char **argv) {
    char buf[256];
    int two = argc == 3;
    mkfifo(argv[1], 0600);
    if (two) mkfifo(argv[2], 0600);
    puts("Server ready"); fflush(stdout);
    FILE *in = fopen(argv[1], "r");
    FILE *out = two ? fopen(argv[2], "w") : NULL;
    while (fgets(buf, sizeof(buf), in)) {
        printf("Server received: %s", buf);
        if (!strcmp(buf, "end\n")) break;
        if (two) {
            int n = strlen(buf) - 1;
            for (int i = 0; i < n / 2; i++) {
                char t = buf[i]; buf[i] = buf[n-i-1]; buf[n-i-1] = t;
            }
            fputs(buf, out); fflush(out);
        }
    }
    fclose(in); unlink(argv[1]);
    if (two) { fclose(out); unlink(argv[2]); }
    return 0;
}
