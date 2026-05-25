#ifndef HEADER_H_
#define HEADER_H_

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef double (*operation_func)(double a, double b);

typedef struct command {
  char *name;
  int argc;
  operation_func func;
} command;

typedef struct command_registry {
  command *entries;
  size_t count;
  size_t capacity;
} command_registry;

void menu(void);
void safe_read_string(char *buffer, int max_len, const char *prompt);
double safe_read_double(const char *prompt);

double add(double a, double b);
double sub(double a, double b);
double mul(double a, double b);
double divide(double a, double b);
double sin_wrapper(double a, double b);
double cos_wrapper(double a, double b);

command_registry *create_registry(void);
int register_command(command_registry *target, const char *name, int argc,
                     operation_func func);
operation_func find_command(command_registry *target, const char *name,
                            int *argc);
void print_commands(command_registry *target);
void destroy_registry(command_registry *reg);

#endif
