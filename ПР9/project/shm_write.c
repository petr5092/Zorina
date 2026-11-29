#include "shared.h"

int main(int argc, char **argv) {
    int mem = shmget(ftok(argv[1], 'M'), 1024, IPC_CREAT | 0600);
    int sem = semget(ftok(argv[1], 'S'), 2, IPC_CREAT | 0600);
    unsigned short values[] = {1, 0};
    union { int val; unsigned short *array; } arg = {.array = values};
    semctl(sem, 0, SETALL, arg);
    char *p = shmat(mem, NULL, 0);
    puts("Writer ready"); fflush(stdout);
    for (int i = 0; i < 5; i++) {
        change(sem, 0, -1);
        memset(p, 'A' + i, 1023); p[1023] = 0;
        printf("Write block %d: %c, 1023 bytes\n", i + 1, p[0]);
        change(sem, 1, 1);
    }
    change(sem, 0, -1);
    shmdt(p); shmctl(mem, IPC_RMID, NULL); semctl(sem, 0, IPC_RMID);
    return 0;
}
