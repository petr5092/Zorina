#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>

struct shared { sem_t ready; char text[128]; };

int main(void) {
    int fd = shm_open("/vsrv_pr9", O_CREAT | O_RDWR, 0600);
    ftruncate(fd, sizeof(struct shared));
    struct shared *p = mmap(NULL, sizeof(*p), PROT_READ | PROT_WRITE,
                           MAP_SHARED, fd, 0);
    close(fd);
    sem_init(&p->ready, 1, 0);
    if (fork() == 0) {
        sem_wait(&p->ready);
        printf("Child read: %s\n", p->text);
        munmap(p, sizeof(*p));
        return 0;
    }
    strcpy(p->text, "Hello from parent!");
    sem_post(&p->ready); wait(NULL);
    sem_destroy(&p->ready);
    munmap(p, sizeof(*p)); shm_unlink("/vsrv_pr9");
    return 0;
}
