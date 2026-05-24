#ifndef HEADER_H_
#define HEADER_H_

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <sys/socket.h>

#include <linux/if_ether.h>
#include <linux/if_packet.h>

#include <net/if.h>
#include <netinet/ip.h>
#include <netinet/udp.h>

#define BUFFER_SIZE 1024

// основной цикл
void cycle(char *interface_name, char *port);

#endif