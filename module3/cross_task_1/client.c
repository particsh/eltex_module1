#include "header.h"

int main(int argc, char *argv[]) {
  // клиенту нужны 4 аргумента: свой ip/port и ip/port сервера
  if (argc != 5) {
    printf("Использование: %s <client_ip> <client_port> <server_ip> "
           "<server_port>\n",
           argv[0]);
    return 1;
  }

  // запускаем основной цикл клиента
  cycle_client(argv[1], argv[2], argv[3], argv[4]);
  return 0;
}
