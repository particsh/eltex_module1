#ifndef HEADER_H_
#define HEADER_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <errno.h>
#include <pthread.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>

#define BUFFER_SIZE 1024 // размер буффера

#define THREADS_COUNT 2 // количество потоков

// информация для чата
typedef struct chat_context {
  int socket_fd; // дескриптор сокета
  struct sockaddr_in
      peer_addr; // ip + port в бинарном виде для отправки сообщений
  socklen_t peer_addr_len; // размер предедущего параметра в байтах
  volatile int running; // флаг остановки
} chat_context;

// основной цикл
void cycle(const char *local_ip, const char *local_port, const char *peer_ip, const char *peer_port);

// принимаем сообщения
void *receive_messages(void *arg);

// отправка сообщений
void *send_messages(void *arg);

// безопасное чтение строки + сообщение
void safe_read_string(char *buffer, int max_len, const char *prompt);

#endif