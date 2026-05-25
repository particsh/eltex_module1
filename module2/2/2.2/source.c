#include "header.h"

// В этой версии список команд задан напрямую в коде.
static void print_commands(void) {
  printf("Доступные команды: add, sub, mul, div, sin, cos, end\n");
}

// Главное меню: сначала выбирается операция, затем вводятся нужные аргументы.
void menu(void) {
  char action[25] = {0};

  print_commands();
  while (1) {
    safe_read_string(action, sizeof(action), "\nВведите действие: ");

    if (strcmp(action, "end") == 0) {
      break;
    }

    if (strcmp(action, "add") == 0 || strcmp(action, "sub") == 0 ||
        strcmp(action, "mul") == 0 || strcmp(action, "div") == 0) {
      double a = safe_read_double("Введите аргумент a: ");
      double b = safe_read_double("Введите аргумент b: ");

      if (strcmp(action, "add") == 0) {
        printf("Результат: %.10g\n", add(a, b));
      } else if (strcmp(action, "sub") == 0) {
        printf("Результат: %.10g\n", sub(a, b));
      } else if (strcmp(action, "mul") == 0) {
        printf("Результат: %.10g\n", mul(a, b));
      } else if (b == 0.0) {
        printf("Ошибка: деление на ноль.\n");
      } else {
        printf("Результат: %.10g\n", divide(a, b));
      }
    } else if (strcmp(action, "sin") == 0 || strcmp(action, "cos") == 0) {
      double a = safe_read_double("Введите аргумент: ");
      if (strcmp(action, "sin") == 0) {
        printf("Результат: %.10g\n", sin(a));
      } else {
        printf("Результат: %.10g\n", cos(a));
      }
    } else {
      printf("Неизвестная команда: %s\n", action);
      print_commands();
    }
  }
}

// Защищенный ввод числа с повтором при ошибке.
double safe_read_double(const char *prompt) {
  double value;

  while (1) {
    printf("%s", prompt);
    if (scanf("%lf", &value) == 1) {
      while (getchar() != '\n') {
      }
      return value;
    }

    printf("Ошибка ввода. Введите действительное число.\n");
    while (getchar() != '\n') {
    }
  }
}

// Ввод строки с удалением завершающего '\n'.
void safe_read_string(char *buffer, int max_len, const char *prompt) {
  printf("%s", prompt);
  if (fgets(buffer, max_len, stdin) == NULL) {
    buffer[0] = '\0';
    return;
  }

  size_t len = strlen(buffer);
  if (len > 0 && buffer[len - 1] == '\n') {
    buffer[len - 1] = '\0';
  } else {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
  }
}

// Арифметические операции вынесены в отдельные функции по условию задания.
double add(double a, double b) { return a + b; }

double sub(double a, double b) { return a - b; }

double mul(double a, double b) { return a * b; }

double divide(double a, double b) { return a / b; }
