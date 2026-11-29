#include "shared.h"

int main(int argc, char **argv) {
    int mem = shmget(ftok(argv[1], 'M'), 1024, 0600);
    int sem = semget(ftok(argv[1], 'S'), 2, 0600);
    char *p = shmat(mem, NULL, SHM_RDONLY);
    for (int i = 0; i < 5; i++) {
        change(sem, 1, -1);
        printf("Read block %d: %c, %zu bytes\n", i + 1, p[0], strlen(p));
        change(sem, 0, 1);
    }
    shmdt(p);
    return 0;
}
