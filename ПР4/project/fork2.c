/* ---------------------------------------------------- */
/* ИМЯ: Студент РТУ МИРЭА     ID пользователя: petr5092 */
/* СРОК: 12/10/2026                                     */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ #2 (Листинг 2.2)                */
/* ИМЯ ФАЙЛА: fork2.c                                   */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ:                                */
/* Порождение дочернего процесса с задержкой sleep(5),  */
/* демонстрирующее переход осиротевшего процесса к init */
/* ---------------------------------------------------- */

#include <stdio.h>
#include <unistd.h>

/* ---------------------------------------------------- */
/* ФУНКЦИЯ main : точка входа в программу fork2         */
/* Приостанавливает дочерний процесс через sleep(5)     */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - параметры не требуются                        */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid(), getppid(), fork(), sleep()       */
/* ---------------------------------------------------- */
int main(void)
{
    int pid;
    printf("I'm the original process with pid %d and ppid %d\n",
           (int)getpid(), (int)getppid());
    pid = fork();
    if (pid != 0) {
        printf("I'm the parent process with pid %d and ppid %d\n",
               (int)getpid(), (int)getppid());
        printf("My child's pid is %d\n", pid);
    } else { /* esli pid==0, this is child process */
        sleep(5);
        printf("I'm the child process with pid %d and ppid %d\n",
               (int)getpid(), (int)getppid());
        printf("Was deserted\n");
    }
    printf("pid %d terminates.\n", (int)getpid());
    return 0;
}
