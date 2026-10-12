/* ---------------------------------------------------- */
/* ИМЯ: Студент РТУ МИРЭА     ID пользователя: petr5092 */
/* СРОК: 12/10/2026                                     */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ #1 (Листинг 2.1)                */
/* ИМЯ ФАЙЛА: fork1.c                                   */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ:                                */
/* Демонстрация порождения дочернего процесса с помощью */
/* системного вызова fork() и вывода PID / PPID.        */
/* ---------------------------------------------------- */

#include <stdio.h>
#include <unistd.h>

/* ---------------------------------------------------- */
/* ФУНКЦИЯ main : точка входа в программу fork1         */
/* Создает дочерний процесс и выводит PID/PPID обоих    */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - параметры не требуются                        */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid(), getppid(), fork()                */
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
        printf("my child's pid is %d\n", pid);
    } else { /* esli pid==0, this is child process */
        printf("I'm the child process with pid %d and ppid %d\n",
               (int)getpid(), (int)getppid());
    }
    printf("pid %d terminates.\n", (int)getpid());
    return 0;
}
