#ifndef HEADER_H_
#define HEADER_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <pthread.h>
#include <errno.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024

#define THREADS_COUNT 2

typedef struct chat_context {
    int socket_fd;
    struct sockaddr_in peer_addr;
    socklen_t peer_addr_len;
    volatile int running;
}chat_context;

void cycle(char* local_ip, char* local_port, char* peer_ip, char* peer_port);

void *receive_messages(void *arg);

void *send_messages(void *arg);

void safe_read_string(char *buffer, int max_len, char *prompt);

#endif