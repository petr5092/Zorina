#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

static inline void change(int id, int num, int value) {
    struct sembuf op = {num, value, 0};
    semop(id, &op, 1);
}
