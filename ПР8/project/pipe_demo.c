#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    int p[2], q[2], two = argc > 1;
    char buf[128] = {0};
    pipe(p); pipe(q);
    if (fork() == 0) {
        close(p[1]); close(q[0]);
        read(p[0], buf, sizeof(buf));
        printf("Child received: %s\n", buf);
        if (two) write(q[1], "ACK", 4);
        close(p[0]); close(q[1]);
        return 0;
    }
    close(p[0]); close(q[1]);
    write(p[1], "Hello from parent!", 19);
    close(p[1]);
    if (two) {
        read(q[0], buf, sizeof(buf));
        printf("Parent received: %s\n", buf);
    }
    close(q[0]); wait(NULL);
    return 0;
}
