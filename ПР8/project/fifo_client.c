#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    char buf[256];
    FILE *out = fopen(argv[1], "w");
    FILE *in = argc == 3 ? fopen(argv[2], "r") : NULL;
    while (fgets(buf, sizeof(buf), stdin)) {
        fputs(buf, out); fflush(out);
        if (!strcmp(buf, "end\n")) break;
        if (in) {
            fgets(buf, sizeof(buf), in);
            printf("Client received: %s", buf);
        }
    }
    fclose(out);
    if (in) fclose(in);
    return 0;
}
