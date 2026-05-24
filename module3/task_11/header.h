#ifndef HEADER_H_
#define HEADER_H_

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_NUM 150 // максимальное число для рандома
#define MAX_LEN_OF_NUMS 50 // максимальная количество чисел
#define MAX_LINE_SIZE 512 // максимальная длина строки

#define NAME_SHM "/shared_memory" // название области общей памяти

// общая информация
typedef struct SharedData {
  char line[MAX_LINE_SIZE]; // строка
  int max;                  // макс число
  int min;                  // мин число
  int stop_flag;            // флаг остановки

  sem_t data_ready;   // готовность строки
  sem_t result_ready; // готовность результата
} SharedData;

// обработка строки
void processing_line(const char *line, int *max, int *min);

// генерация рандомный строк
int generate_random_line(char *line, size_t size);

// функция обработки сигнала
void handle_signal(int sig);

// основной цикл программы
void cycle();

#endif