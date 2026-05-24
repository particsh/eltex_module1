#ifndef HEADER_H_
#define HEADER_H_

#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_MSG 10
#define MAX_MSG_SIZE 256
#define EXIT_PRIORITY 255

void safe_read_string(char *buffer, int max_len,
                      const char *prompt); // безопасное чтение строки + сообщение
void cycle(char *name_sender, char *name_receive,
           int flag); // основной цикл программы

#endif