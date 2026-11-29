#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>

int main(int argc, char **argv) {
    int id = msgget(ftok(argv[1], 'Q'), 0600);
    struct { long type; char text[200]; } m;
    do {
        msgrcv(id, &m, sizeof(m.text), 1, 0);
        printf("Received: %s\n", m.text);
    } while (strcmp(m.text, "end"));
    msgctl(id, IPC_RMID, NULL);
    return 0;
}
