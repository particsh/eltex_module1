#include "header.h"

int main(int argc, char *argv[]) {
  // серверу нужны только адрес и порт, на которые он будет фильтровать пакеты
  if (argc != 3) {
    printf("Использование: %s *server_ip* *server_port*\n", argv[0]);
    return 1;
  }

  // запускаем основной цикл raw echo-server
  cycle_server(argv[1], argv[2]);
  return 0;
}
