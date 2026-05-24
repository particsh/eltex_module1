#ifndef HEADER_H_
#define HEADER_H_

#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define MAX_NUM 150 // максимальное число для рандома
#define MAX_LEN_OF_NUMS 50 // максимальная количество чисел
#define MAX_LINE_SIZE 512 // максимальная длина строки
#define NAME_SEM "/file_semaphore" // имя для файла семафора

// обработка строки
void processing_line(const char *line, int *max, int *min);

// генерация рандомной строки
void generate_random_line(char **line);

// возвращает количество цифр в неотрицательном числе
int num_of_tens(int num);

// основной цикл программы
void cycle(const char *filename);

#endif