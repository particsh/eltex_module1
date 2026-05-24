#ifndef HEADER_H_
#define HEADER_H_

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <signal.h>

#include <sys/types.h>
#include <sys/socket.h>

#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

#include <arpa/inet.h>

#define MAX_BUFF (1024*20)
#define MAX_CLIENTS 100

typedef struct client{
    uint32_t ip;
    uint16_t port;
    int counter;
    client *next;
}client;



void cycle_server(char *server_ip, char* server_port);

void cycle_client(char *client_ip, char* client_port, char* server_ip, char* server_port);





#endif