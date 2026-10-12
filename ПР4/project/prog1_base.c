/* ---------------------------------------------------- */
/* ИМЯ: Студент РТУ МИРЭА     ID пользователя: petr5092 */
/* СРОК: 12/10/2026                                     */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ #5 (Задание 2.7 - базовый)      */
/* ИМЯ ФАЙЛА: prog1_base.c                              */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ:                                */
/* Порождение родительского и дочернего процессов с     */
/* помощью fork() и выполнение итерационных циклов до   */
/* MAX_COUNT (200) в функциях ChildProcess/ParentProcess*/
/* ---------------------------------------------------- */

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>

#define MAX_COUNT 200

void ChildProcess(void);  /* child process prototype  */
void ParentProcess(void); /* parent process prototype */

/* ---------------------------------------------------- */
/* ФУНКЦИЯ ChildProcess : цикл дочернего процесса       */
/* Печатает значения счетчика от 1 до MAX_COUNT         */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - без параметров                                */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid(), getppid()                        */
/* ---------------------------------------------------- */
void ChildProcess(void)
{
    int i;
    for (i = 1; i <= MAX_COUNT; i++) {
        printf("   This line is from child (PID=%d, PPID=%d), value = %d\n",
               (int)getpid(), (int)getppid(), i);
    }
    printf("   *** Child process is done ***\n");
}

/* ---------------------------------------------------- */
/* ФУНКЦИЯ ParentProcess : цикл родительского процесса  */
/* Печатает значения счетчика от 1 до MAX_COUNT         */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - без параметров                                */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid(), getppid()                        */
/* ---------------------------------------------------- */
void ParentProcess(void)
{
    int i;
    for (i = 1; i <= MAX_COUNT; i++) {
        printf("This line is from parent (PID=%d, PPID=%d), value = %d\n",
               (int)getpid(), (int)getppid(), i);
    }
    printf("*** Parent is done ***\n");
}

/* ---------------------------------------------------- */
/* ФУНКЦИЯ main : точка входа в программу               */
/* Создает дочерний процесс и вызывает функции циклов   */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - без параметров                                */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* fork(), ChildProcess(), ParentProcess(), perror()    */
/* ---------------------------------------------------- */
int main(void)
{
    pid_t pid;

    pid = fork();
    if (pid < 0) {
        perror("fork failed");
        return 1;
    } else if (pid == 0) {
        ChildProcess();
    } else {
        ParentProcess();
    }
    return 0;
}
