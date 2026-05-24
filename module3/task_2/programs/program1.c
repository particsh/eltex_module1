#include <stdio.h>
#include <stdlib.h>

// сумма целых чисел
int main(int argc, const char *argv[]) {
  int sum = 0;
  for (int i = 1; i < argc; i++) {
    sum += atoi(argv[i]);
  }
  printf("Sum: %d\n", sum);
  return 1;
}