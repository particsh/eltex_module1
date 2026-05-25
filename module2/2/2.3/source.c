#include "header.h"

// strdup не входит в стандарт C11, поэтому используем свой маленький аналог.
static char *copy_string(const char *source) {
  char *copy = malloc(strlen(source) + 1);
  if (copy != NULL) {
    strcpy(copy, source);
  }
  return copy;
}

// Команды выбираются из реестра, а не через цепочку if/else.
void menu(void) {
  char action[25] = {0};
  command_registry *commands = create_registry();

  if (commands == NULL) {
    printf("Ошибка: не удалось создать реестр команд.\n");
    return;
  }

  register_command(commands, "add", 2, add);
  register_command(commands, "sub", 2, sub);
  register_command(commands, "mul", 2, mul);
  register_command(commands, "div", 2, divide);
  register_command(commands, "sin", 1, sin_wrapper);
  register_command(commands, "cos", 1, cos_wrapper);

  print_commands(commands);
  while (1) {
    int argc = 0;
    safe_read_string(action, sizeof(action), "\nВведите действие: ");

    if (strcmp(action, "end") == 0) {
      break;
    }

    operation_func operation = find_command(commands, action, &argc);
    if (operation == NULL) {
      printf("Неизвестная команда: %s\n", action);
      print_commands(commands);
      continue;
    }

    double a = safe_read_double("Введите аргумент a: ");
    double b = 0.0;
    if (argc == 2) {
      b = safe_read_double("Введите аргумент b: ");
    }

    if (strcmp(action, "div") == 0 && b == 0.0) {
      printf("Ошибка: деление на ноль.\n");
      continue;
    }

    printf("Результат: %.10g\n", operation(a, b));
  }

  destroy_registry(commands);
}

// Защищенный ввод числа с повтором при некорректном вводе.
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

// Защищенный ввод команды.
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

// Бинарные операции имеют одинаковую сигнатуру.
double add(double a, double b) { return a + b; }

double sub(double a, double b) { return a - b; }

double mul(double a, double b) { return a * b; }

double divide(double a, double b) { return a / b; }

// Унарные функции оборачиваются в бинарную сигнатуру реестра команд.
double sin_wrapper(double a, double b) {
  (void)b;
  return sin(a);
}

double cos_wrapper(double a, double b) {
  (void)b;
  return cos(a);
}

// Создает динамический массив команд.
command_registry *create_registry(void) {
  command_registry *target = malloc(sizeof(command_registry));
  if (target == NULL) {
    return NULL;
  }

  target->capacity = 6;
  target->count = 0;
  target->entries = malloc(target->capacity * sizeof(command));
  if (target->entries == NULL) {
    free(target);
    return NULL;
  }

  return target;
}

// Добавляет команду в реестр и расширяет массив при необходимости.
int register_command(command_registry *target, const char *name, int argc,
                     operation_func func) {
  if (target == NULL || name == NULL || func == NULL || argc < 1 || argc > 2) {
    return -1;
  }

  for (size_t i = 0; i < target->count; i++) {
    if (strcmp(target->entries[i].name, name) == 0) {
      return -1;
    }
  }

  if (target->count == target->capacity) {
    size_t new_capacity = target->capacity * 2;
    command *new_entries =
        realloc(target->entries, new_capacity * sizeof(command));
    if (new_entries == NULL) {
      return -1;
    }
    target->entries = new_entries;
    target->capacity = new_capacity;
  }

  target->entries[target->count].name = copy_string(name);
  if (target->entries[target->count].name == NULL) {
    return -1;
  }
  target->entries[target->count].argc = argc;
  target->entries[target->count].func = func;
  target->count++;

  return 0;
}

// Ищет команду по имени и возвращает ее функцию вместе с количеством аргументов.
operation_func find_command(command_registry *target, const char *name,
                            int *argc) {
  if (target == NULL || name == NULL) {
    return NULL;
  }

  for (size_t i = 0; i < target->count; i++) {
    if (strcmp(target->entries[i].name, name) == 0) {
      if (argc != NULL) {
        *argc = target->entries[i].argc;
      }
      return target->entries[i].func;
    }
  }

  return NULL;
}

// Печатает команды, которые реально зарегистрированы в реестре.
void print_commands(command_registry *target) {
  if (target == NULL) {
    return;
  }

  printf("Доступные команды: ");
  for (size_t i = 0; i < target->count; i++) {
    printf("%s%s", target->entries[i].name,
           i + 1 == target->count ? "" : ", ");
  }
  printf(", end\n");
}

// Освобождает имена команд и сам реестр.
void destroy_registry(command_registry *reg) {
  if (reg == NULL) {
    return;
  }

  for (size_t i = 0; i < reg->count; i++) {
    free(reg->entries[i].name);
  }
  free(reg->entries);
  free(reg);
}
