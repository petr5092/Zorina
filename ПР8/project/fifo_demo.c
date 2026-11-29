#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    char buf[128];
    mkfifo(argv[1], 0600);
    if (fork() == 0) {
        FILE *in = fopen(argv[1], "r");
        fgets(buf, sizeof(buf), in);
        printf("FIFO child received: %s", buf);
        fclose(in);
        return 0;
    }
    FILE *out = fopen(argv[1], "w");
    fputs("Hello from parent through FIFO!\n", out);
    fclose(out); wait(NULL); unlink(argv[1]);
    return 0;
}
