/* ---------------------------------------------------- */
/* ИМЯ: Студент РТУ МИРЭА     ID пользователя: petr5092 */
/* СРОК: 12/10/2026                                     */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ #6 (Задание 2.7 - модиф.)       */
/* ИМЯ ФАЙЛА: prog1.c                                   */
/* НАЗНАЧЕНИЕ ПРОГРАММЫ:                                */
/* Модифицированная программа управления процессами:    */
/* создание процессов через fork(), выполнение циклов   */
/* ChildProcess() и ParentProcess() до MAX_COUNT (200), */
/* синхронизация через wait(), обработка сигнала SIGALRM*/
/* и запуск внешнего дочернего модуля ./process.        */
/* ---------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_COUNT 200

void ChildProcess(void);         /* child process prototype  */
void ParentProcess(void);        /* parent process prototype */
void alarm_handler(int signum);  /* обработчик сигнала таймера */

/* ---------------------------------------------------- */
/* ФУНКЦИЯ alarm_handler : обработчик сигнала SIGALRM   */
/* Выводит диагностическое уведомление о срабатывании   */
/* таймера alarm() в процессе                           */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* signum - номер полученного сигнала (SIGALRM)         */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid()                                   */
/* ---------------------------------------------------- */
void alarm_handler(int signum)
{
    printf("[SIGNAL] Процесс PID=%d получил сигнал %d (SIGALRM)\n",
           (int)getpid(), signum);
}

/* ---------------------------------------------------- */
/* ФУНКЦИЯ ChildProcess : функция дочернего процесса    */
/* Выполняет цикл от 1 до MAX_COUNT с выводом счетчика  */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - без параметров                                */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid(), getppid(), sleep()               */
/* ---------------------------------------------------- */
void ChildProcess(void)
{
    int i;
    printf("   [Child] Старт дочернего процесса: PID=%d, PPID=%d\n",
           (int)getpid(), (int)getppid());
    for (i = 1; i <= MAX_COUNT; i++) {
        printf("   This line is from child, value = %d\n", i);
        if (i == 100) {
            /* Пауза 1 сек на середине цикла для демонстрации планировщика */
            sleep(1);
        }
    }
    printf("   *** Child process (PID=%d) is done ***\n", (int)getpid());
}

/* ---------------------------------------------------- */
/* ФУНКЦИЯ ParentProcess : функция родителя             */
/* Выполняет цикл от 1 до MAX_COUNT с выводом счетчика  */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* void - без параметров                                */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* printf(), getpid(), getppid()                        */
/* ---------------------------------------------------- */
void ParentProcess(void)
{
    int i;
    printf("[Parent] Старт родительского процесса: PID=%d, PPID=%d\n",
           (int)getpid(), (int)getppid());
    for (i = 1; i <= MAX_COUNT; i++) {
        printf("This line is from parent, value = %d\n", i);
    }
    printf("*** Parent process (PID=%d) is done ***\n", (int)getpid());
}

/* ---------------------------------------------------- */
/* ФУНКЦИЯ main : главная управляющая функция           */
/* Порождает дочерние процессы, синхронизирует их через */
/* wait() и запускает модуль ./process через execl()    */
/* ИСПОЛЬЗОВАНИЕ ПАРАМЕТРА:                             */
/* argc - количество аргументов командной строки        */
/* argv - массив аргументов командной строки            */
/* ВЫЗЫВАЕМАЯ ФУНКЦИЯ:                                  */
/* signal(), alarm(), fork(), ChildProcess(),           */
/* ParentProcess(), wait(), execl()                     */
/* ---------------------------------------------------- */
int main(int argc, char **argv)
{
    pid_t pid1, pid2;
    int status;

    (void)argc;
    (void)argv;

    signal(SIGALRM, alarm_handler);
    alarm(1);

    printf("=== Запуск prog1 (PID=%d, PPID=%d, MAX_COUNT=%d) ===\n",
           (int)getpid(), (int)getppid(), MAX_COUNT);

    pid1 = fork();
    if (pid1 < 0) {
        perror("Ошибка вызова fork()");
        return 1;
    } else if (pid1 == 0) {
        ChildProcess();
        return 0;
    } else {
        ParentProcess();
        /* Ожидание завершения первого дочернего процесса */
        wait(&status);
        printf("[Parent] Дочерний процесс PID=%d завершился (код %d).\n",
               (int)pid1, WEXITSTATUS(status));

        /* Порождение второго дочернего процесса для запуска ./process */
        pid2 = fork();
        if (pid2 == 0) {
            execl("./process", "process", "200", (char *)NULL);
            perror("execl ./process failed");
            _exit(1);
        } else if (pid2 > 0) {
            wait(&status);
            printf("[Parent] Внешний процесс ./process (PID=%d) завершен.\n",
                   (int)pid2);
        }
    }

    return 0;
}
