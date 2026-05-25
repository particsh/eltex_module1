#include <math.h>

// Каждая библиотека экспортирует имя, количество аргументов и саму операцию.
const char *operation_name(void) { return "div"; }

int operation_arity(void) { return 2; }

double operation_calculate(double a, double b) {
  if (b == 0.0) {
    return NAN;
  }
  return a / b;
}
