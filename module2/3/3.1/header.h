#ifndef HEADER_H_
#define HEADER_H_

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define MODE_MASK 0777

void menu(void);
int parse_permissions(const char *input, mode_t *mode);
int apply_modifier(mode_t *mode, const char *input);
void print_permissions(mode_t mode);
int load_file_permissions(const char *path, mode_t *mode);

int safe_read_int(const char *prompt);
void safe_read_string(char *buffer, int max_len, const char *prompt);

#endif
