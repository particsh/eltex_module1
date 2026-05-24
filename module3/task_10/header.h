#ifndef HEADER_H_
#define HEADER_H_

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_NUM 150 // максимальное число для рандома
#define MAX_LEN_OF_NUMS 50 // максимальная количество чисел
#define MAX_LINE_SIZE 512 // максимальная длина строки

#define DATA_READY 0   // данные готовы
#define RESULT_READY 1 // готов результат

// общая информация
typedef struct SharedData {
  char line[MAX_LINE_SIZE]; // строка
  int max;                  // макс число
  int min;                  // мин число
  int stop_flag;            // флаг остановки
} SharedData;

// служебная объединение которую надо объявлять самому
union semun {
  int val;
  struct semid_ds *buf;
  unsigned short *array;
};

// обработка строки
void processing_line(const char *line, int *max, int *min);

// ожидание семафора
void sem_wait(int semid, int sem_num);

// поднятие семафора
void sem_signal(int semid, int sem_num);

// функция обработки сигнала
void handle_signal(int sig);

// удаление семафоров
void remove_semaphores(int semid);

// генерация рандомный строк
int generate_random_line(char *line, size_t size);

// основной цикл программы
void cycle();

#endif