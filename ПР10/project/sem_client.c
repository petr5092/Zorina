#include <stdio.h>
#include <sys/shm.h>
#include <sys/sem.h>

int main(int argc, char **argv) {
    int mem = shmget(ftok(argv[1], 'D'), 256, 0600);
    int sem = semget(ftok(argv[1], 'E'), 2, 0600);
    char *p = shmat(mem, NULL, SHM_RDONLY);
    struct sembuf ready = {0, -1, 0}, ack = {1, 1, 0};
    semop(sem, &ready, 1);
    printf("Client read: %s", p);
    shmdt(p); semop(sem, &ack, 1);
    return 0;
}
