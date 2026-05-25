#include "header.h"

// inet_pton проверяет корректность IPv4-строки, ntohl переводит в порядок CPU.
int parse_ipv4(const char *text, uint32_t *address) {
  struct in_addr addr;

  if (inet_pton(AF_INET, text, &addr) != 1) {
    return 0;
  }

  *address = ntohl(addr.s_addr);
  return 1;
}

// Обратное преобразование числа в привычный dotted decimal формат.
void ipv4_to_string(uint32_t address, char *buffer, size_t size) {
  struct in_addr addr;

  addr.s_addr = htonl(address);
  if (inet_ntop(AF_INET, &addr, buffer, size) == NULL) {
    snprintf(buffer, size, "0.0.0.0");
  }
}

// Генерация 32-битного адреса из двух частей, чтобы не зависеть от RAND_MAX.
uint32_t random_ipv4(void) {
  uint32_t part1 = (uint32_t)(rand() & 0xFFFF);
  uint32_t part2 = (uint32_t)(rand() & 0xFFFF);

  return (part1 << 16) | part2;
}

// Для каждого пакета сравнивается сеть назначения с сетью шлюза.
int simulate_packets(uint32_t gateway, uint32_t mask, int count) {
  uint32_t local_network = gateway & mask;
  int local_count = 0;
  int other_count = 0;

  for (int i = 0; i < count; i++) {
    uint32_t destination = random_ipv4();
    uint32_t destination_network = destination & mask;
    char destination_text[INET_ADDRSTRLEN];

    ipv4_to_string(destination, destination_text, sizeof(destination_text));
    if (destination_network == local_network) {
      local_count++;
      printf("Пакет %d: %s -> своя подсеть\n", i + 1, destination_text);
    } else {
      other_count++;
      printf("Пакет %d: %s -> другая сеть\n", i + 1, destination_text);
    }
  }

  printf("\nСтатистика:\n");
  printf("Своя подсеть: %d шт. (%.2f%%)\n", local_count,
         (double)local_count * 100.0 / count);
  printf("Другие сети: %d шт. (%.2f%%)\n", other_count,
         (double)other_count * 100.0 / count);

  return 0;
}
