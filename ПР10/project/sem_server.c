#include <stdio.h>
#include <sys/shm.h>
#include <sys/sem.h>

int main(int argc, char **argv) {
    int mem = shmget(ftok(argv[1], 'D'), 256, IPC_CREAT | 0600);
    int sem = semget(ftok(argv[1], 'E'), 2, IPC_CREAT | 0600);
    unsigned short values[] = {0, 0};
    union { unsigned short *array; } arg = {values};
    semctl(sem, 0, SETALL, arg);
    char *p = shmat(mem, NULL, 0);
    puts("Server ready"); fflush(stdout);
    fgets(p, 256, stdin);
    struct sembuf ready = {0, 1, 0}, ack = {1, -1, 0};
    semop(sem, &ready, 1); semop(sem, &ack, 1);
    shmdt(p); shmctl(mem, IPC_RMID, NULL); semctl(sem, 0, IPC_RMID);
    return 0;
}
