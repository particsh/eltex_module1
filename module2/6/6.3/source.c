#include "header.h"

#include <dirent.h>
#include <dlfcn.h>

// strdup не входит в стандарт C11, поэтому используем свой вариант.
static char *copy_string(const char *source) {
  char *copy = malloc(strlen(source) + 1);
  if (copy != NULL) {
    strcpy(copy, source);
  }
  return copy;
}

// Загрузчик рассматривает только файлы с расширением .so.
static int has_so_suffix(const char *name) {
  size_t len = strlen(name);
  return len > 3 && strcmp(name + len - 3, ".so") == 0;
}

// Собирает полный путь к библиотеке из каталога и имени файла.
static char *build_path(const char *directory, const char *name) {
  size_t directory_len = strlen(directory);
  size_t name_len = strlen(name);
  int need_slash = directory_len > 0 && directory[directory_len - 1] != '/';
  char *path = malloc(directory_len + (size_t)need_slash + name_len + 1);

  if (path == NULL) {
    return NULL;
  }

  strcpy(path, directory);
  if (need_slash) {
    strcat(path, "/");
  }
  strcat(path, name);

  return path;
}

// Загружает одну библиотеку и ищет в ней обязательные символы операции.
static int load_one_library(OperationRegistry *registry, const char *path) {
  void *handle = dlopen(path, RTLD_NOW);
  operation_name_func operation_name;
  operation_arity_func operation_arity;
  operation_calculate_func operation_calculate;
  const char *name;
  int argc;

  if (handle == NULL) {
    printf("Пропуск %s: %s\n", path, dlerror());
    return 0;
  }

  operation_name = (operation_name_func)dlsym(handle, "operation_name");
  operation_arity = (operation_arity_func)dlsym(handle, "operation_arity");
  operation_calculate =
      (operation_calculate_func)dlsym(handle, "operation_calculate");

  if (operation_name == NULL || operation_arity == NULL ||
      operation_calculate == NULL) {
    printf("Пропуск %s: нет нужных символов.\n", path);
    dlclose(handle);
    return 0;
  }

  name = operation_name();
  argc = operation_arity();
  if (name == NULL || (argc != 1 && argc != 2)) {
    printf("Пропуск %s: некорректное описание операции.\n", path);
    dlclose(handle);
    return 0;
  }

  if (!registry_add(registry, name, argc, operation_calculate, handle)) {
    printf("Пропуск %s: операция %s уже есть или нет памяти.\n", path, name);
    dlclose(handle);
    return 0;
  }

  return 1;
}

// Инициализация пустого реестра операций.
void registry_init(OperationRegistry *registry) {
  registry->items = NULL;
  registry->count = 0;
  registry->capacity = 0;
}

// Закрывает все dlopen handle и освобождает память реестра.
void registry_destroy(OperationRegistry *registry) {
  for (size_t i = 0; i < registry->count; i++) {
    free(registry->items[i].name);
    if (registry->items[i].handle != NULL) {
      dlclose(registry->items[i].handle);
    }
  }
  free(registry->items);
  registry_init(registry);
}

// Добавляет загруженную операцию в динамический массив.
int registry_add(OperationRegistry *registry, const char *name, int argc,
                 operation_calculate_func calculate, void *handle) {
  if (registry_find(registry, name) != NULL) {
    return 0;
  }

  if (registry->count == registry->capacity) {
    size_t new_capacity = registry->capacity == 0 ? 8 : registry->capacity * 2;
    Operation *new_items =
        realloc(registry->items, new_capacity * sizeof(Operation));
    if (new_items == NULL) {
      return 0;
    }
    registry->items = new_items;
    registry->capacity = new_capacity;
  }

  registry->items[registry->count].name = copy_string(name);
  if (registry->items[registry->count].name == NULL) {
    return 0;
  }
  registry->items[registry->count].argc = argc;
  registry->items[registry->count].calculate = calculate;
  registry->items[registry->count].handle = handle;
  registry->count++;

  return 1;
}

// Ищет операцию по имени команды.
Operation *registry_find(OperationRegistry *registry, const char *name) {
  for (size_t i = 0; i < registry->count; i++) {
    if (strcmp(registry->items[i].name, name) == 0) {
      return &registry->items[i];
    }
  }

  return NULL;
}

// Сканирует каталог и загружает все найденные динамические библиотеки.
int load_operations(OperationRegistry *registry, const char *directory) {
  DIR *dir = opendir(directory);
  struct dirent *entry;
  int loaded = 0;

  if (dir == NULL) {
    perror("opendir");
    return 0;
  }

  while ((entry = readdir(dir)) != NULL) {
    char *path;

    if (!has_so_suffix(entry->d_name)) {
      continue;
    }

    path = build_path(directory, entry->d_name);
    if (path == NULL) {
      continue;
    }

    loaded += load_one_library(registry, path);
    free(path);
  }

  closedir(dir);
  return loaded;
}

// Показывает пользователю команды, которые реально удалось загрузить.
void print_commands(const OperationRegistry *registry) {
  printf("Доступные команды: ");
  for (size_t i = 0; i < registry->count; i++) {
    printf("%s%s", registry->items[i].name,
           i + 1 == registry->count ? "" : ", ");
  }
  printf(", end\n");
}

// Основное меню калькулятора использует только загруженные операции.
void menu(OperationRegistry *registry) {
  char action[64];

  print_commands(registry);
  while (1) {
    Operation *operation;
    double a;
    double b = 0.0;

    safe_read_string(action, sizeof(action), "\nВведите действие: ");
    if (strcmp(action, "end") == 0) {
      break;
    }

    operation = registry_find(registry, action);
    if (operation == NULL) {
      printf("Неизвестная команда: %s\n", action);
      print_commands(registry);
      continue;
    }

    a = safe_read_double("Введите аргумент a: ");
    if (operation->argc == 2) {
      b = safe_read_double("Введите аргумент b: ");
    }

    if (strcmp(operation->name, "div") == 0 && b == 0.0) {
      printf("Ошибка: деление на ноль.\n");
      continue;
    }

    printf("Результат: %.10g\n", operation->calculate(a, b));
  }
}

// Защищенный ввод числа.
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

// Защищенный ввод строки.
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
