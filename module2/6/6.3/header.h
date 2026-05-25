#ifndef HEADER_H_
#define HEADER_H_

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef const char *(*operation_name_func)(void);
typedef int (*operation_arity_func)(void);
typedef double (*operation_calculate_func)(double a, double b);

typedef struct operation {
  char *name;
  int argc;
  operation_calculate_func calculate;
  void *handle;
} Operation;

typedef struct operation_registry {
  Operation *items;
  size_t count;
  size_t capacity;
} OperationRegistry;

void registry_init(OperationRegistry *registry);
void registry_destroy(OperationRegistry *registry);
int registry_add(OperationRegistry *registry, const char *name, int argc,
                 operation_calculate_func calculate, void *handle);
Operation *registry_find(OperationRegistry *registry, const char *name);
int load_operations(OperationRegistry *registry, const char *directory);
void print_commands(const OperationRegistry *registry);
void menu(OperationRegistry *registry);

double safe_read_double(const char *prompt);
void safe_read_string(char *buffer, int max_len, const char *prompt);

#endif
