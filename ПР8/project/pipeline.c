#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <fcntl.h>

int main(int argc, char **argv) {
    int fd[2];
    pipe(fd);
    if (fork() == 0) {
        dup2(fd[1], 1);
        close(fd[0]); close(fd[1]);
        if (!strcmp(argv[1], "sort")) {
            int file = open(argv[2], O_RDONLY);
            dup2(file, 0); close(file);
            execlp("sort", "sort", (char *)0);
        } else execlp(argv[1], argv[1], (char *)0);
        _exit(1);
    }
    if (fork() == 0) {
        dup2(fd[0], 0);
        close(fd[0]); close(fd[1]);
        if (!strcmp(argv[1], "sort")) execlp("uniq", "uniq", (char *)0);
        else execlp("wc", "wc", "-l", (char *)0);
        _exit(1);
    }
    close(fd[0]); close(fd[1]);
    wait(NULL); wait(NULL);
    return 0;
}
