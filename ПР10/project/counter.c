#include <stdio.h>
#include <unistd.h>
#include <sched.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    int locked = argc > 1;
    int mem = shmget(IPC_PRIVATE, sizeof(int), 0600);
    volatile int *count = shmat(mem, NULL, 0);
    int sem = semget(IPC_PRIVATE, 1, 0600);
    union { int val; } arg = {1};
    semctl(sem, 0, SETVAL, arg);
    struct sembuf lock = {0, -1, 0}, unlock = {0, 1, 0};
    *count = 0;
    int pid = fork();
    for (int i = 0; i < 10000; i++) {
        if (locked) semop(sem, &lock, 1);
        int value = *count;
        sched_yield();
        *count = value + 1;
        if (locked) semop(sem, &unlock, 1);
    }
    if (pid == 0) { shmdt((void *)count); return 0; }
    wait(NULL);
    printf("%s: expected=20000 actual=%d\n", locked ? "semaphore" : "unsafe", *count);
    shmdt((void *)count); shmctl(mem, IPC_RMID, NULL); semctl(sem, 0, IPC_RMID);
    return 0;
}
