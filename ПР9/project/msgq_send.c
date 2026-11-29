#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>

int main(int argc, char **argv) {
    int id = msgget(ftok(argv[1], 'Q'), IPC_CREAT | 0600);
    struct { long type; char text[200]; } m = {1, ""};
    puts("Sender ready"); fflush(stdout);
    while (fgets(m.text, sizeof(m.text), stdin)) {
        m.text[strcspn(m.text, "\n")] = 0;
        msgsnd(id, &m, strlen(m.text) + 1, 0);
        printf("Sent: %s\n", m.text);
    }
    strcpy(m.text, "end");
    msgsnd(id, &m, 4, 0);
    return 0;
}
