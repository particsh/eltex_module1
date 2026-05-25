#include "header.h"

int main(int argc, char *argv[]) {
  const char *directory = argc > 1 ? argv[1] : "libs";
  OperationRegistry registry;
  int loaded;

  registry_init(&registry);
  loaded = load_operations(&registry, directory);
  if (loaded <= 0) {
    printf("Не загружено ни одной операции из каталога: %s\n", directory);
    registry_destroy(&registry);
    return 1;
  }

  printf("Загружено операций: %d\n", loaded);
  menu(&registry);
  registry_destroy(&registry);

  return 0;
}
