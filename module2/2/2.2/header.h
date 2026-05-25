#ifndef HEADER_H_
#define HEADER_H_

#include <math.h>
#include <stdio.h>
#include <string.h>

void menu(void);
void safe_read_string(char *buffer, int max_len, const char *prompt);
double safe_read_double(const char *prompt);

double add(double a, double b);
double sub(double a, double b);
double mul(double a, double b);
double divide(double a, double b);

#endif
