#include "header.h"

int main(int argc, char *argv[]) {
  uint32_t gateway = 0;
  uint32_t mask = 0;
  char gateway_text[INET_ADDRSTRLEN];
  char mask_text[INET_ADDRSTRLEN];
  int packets = 0;

  if (argc != 4) {
    printf("Использование: %s <IP шлюза> <маска подсети> <количество пакетов>\n",
           argv[0]);
    printf("Пример: %s 192.168.1.1 255.255.255.0 10\n", argv[0]);
    return 1;
  }

  if (!parse_ipv4(argv[1], &gateway)) {
    printf("Некорректный IP адрес шлюза: %s\n", argv[1]);
    return 1;
  }

  if (!parse_ipv4(argv[2], &mask)) {
    printf("Некорректная маска подсети: %s\n", argv[2]);
    return 1;
  }

  packets = atoi(argv[3]);
  if (packets <= 0) {
    printf("Количество пакетов должно быть положительным числом.\n");
    return 1;
  }

  ipv4_to_string(gateway, gateway_text, sizeof(gateway_text));
  ipv4_to_string(mask, mask_text, sizeof(mask_text));
  printf("Шлюз: %s\n", gateway_text);
  printf("Маска: %s\n", mask_text);
  printf("Количество пакетов: %d\n\n", packets);

  srand((unsigned int)time(NULL));
  return simulate_packets(gateway, mask, packets);
}
