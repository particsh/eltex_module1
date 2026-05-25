#include <math.h>

// Каждая библиотека экспортирует имя, количество аргументов и саму операцию.
const char *operation_name(void) { return "sin"; }

int operation_arity(void) { return 1; }

double operation_calculate(double a, double b) {
  (void)b;
  return sin(a);
}
