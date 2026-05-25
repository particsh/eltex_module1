#ifndef HEADER_H_
#define HEADER_H_

#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int parse_ipv4(const char *text, uint32_t *address);
void ipv4_to_string(uint32_t address, char *buffer, size_t size);
uint32_t random_ipv4(void);
int simulate_packets(uint32_t gateway, uint32_t mask, int count);

#endif
