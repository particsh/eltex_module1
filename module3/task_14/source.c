#include "header.h"

// основной цикл
void cycle(char *interface_name, const char *port) {
  int socket_fd;
  struct sockaddr_ll listen_interface;
  // создаем raw-сокет канального уровня для приема всех ethernet-кадров
  if ((socket_fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL))) < 0) {
    perror("socket");
    exit(EXIT_FAILURE);
  }
  // получаем индекс сетевого интерфейса по его имени, например "eth0" или "lo"
  unsigned int if_index = if_nametoindex(interface_name);
  if (if_index == 0) {
    perror("if_nametoindex");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }
  // заполняем структуру адреса интерфейса, на котором будем слушать пакеты
  memset(&listen_interface, 0, sizeof(listen_interface));
  listen_interface.sll_family = AF_PACKET;
  listen_interface.sll_protocol = htons(ETH_P_ALL);
  listen_interface.sll_ifindex = if_index;

  // привязываем raw-сокет к выбранному сетевому интерфейсу
  if (bind(socket_fd, (struct sockaddr *)&listen_interface,
           sizeof(listen_interface)) < 0) {
    perror("bind");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }

  // буфер для принятых ethernet-кадров
  unsigned char buffer[BUFFER_SIZE];

  // порт, UDP-пакеты на который нужно отфильтровать
  int target_port = atoi(port);

  while (1) {
    // принимаем ethernet-кадр
    ssize_t packet_size =
        recvfrom(socket_fd, buffer, sizeof(buffer), 0, NULL, NULL);

    if (packet_size < 0) {
      perror("recvfrom");
      break;
    }

    size_t packet_len = (size_t)packet_size;

    // если пакет меньше ethernet-заголовка, он некорректен
    if (packet_len < sizeof(struct ethhdr)) {
      continue;
    }

    // ethernet-заголовок находится в начале принятого кадра
    struct ethhdr *eth_header = (struct ethhdr *)buffer;

    // обрабатываем только IPv4-пакеты
    if (ntohs(eth_header->h_proto) != ETH_P_IP) {
      continue;
    }

    // проверяем, что в пакете достаточно данных для минимального IP-заголовка
    if (packet_len < sizeof(struct ethhdr) + sizeof(struct iphdr)) {
      continue;
    }

    // IP-заголовок расположен сразу после ethernet-заголовка
    struct iphdr *ip_header = (struct iphdr *)(buffer + sizeof(struct ethhdr));

    // обрабатываем только UDP-пакеты
    if (ip_header->protocol != IPPROTO_UDP) {
      continue;
    }

    // длина IP-заголовка задается в 32-битных словах, поэтому умножаем на 4
    size_t ip_header_len = (size_t)ip_header->ihl * 4;

    // проверяем, что в пакете хватает места для ethernet + IP + UDP заголовков
    if (packet_len <
        sizeof(struct ethhdr) + ip_header_len + sizeof(struct udphdr)) {
      continue;
    }

    // UDP-заголовок расположен после Ethernet-заголовка и IP-заголовка
    struct udphdr *udp_header =
        (struct udphdr *)(buffer + sizeof(struct ethhdr) + ip_header_len);

    // пропускаем UDP-пакеты, отправленные не на нужный порт
    if (ntohs(udp_header->dest) != target_port) {
      continue;
    }

    // полезная нагрузка начинается сразу после UDP-заголовка
    const unsigned char *payload =
        buffer + sizeof(struct ethhdr) + ip_header_len + sizeof(struct udphdr);

    // считаем размер полезной нагрузки UDP-пакета
    size_t payload_len = packet_len - sizeof(struct ethhdr) - ip_header_len -
                         sizeof(struct udphdr);

    if (payload_len == 0) {
      continue;
    }

    struct in_addr src_addr;
    struct in_addr dst_addr;

    // сохраняем IP-адреса отправителя и получателя для вывода
    src_addr.s_addr = ip_header->saddr;
    dst_addr.s_addr = ip_header->daddr;

    printf("UDP packet: %s:%d -> ", inet_ntoa(src_addr),
           ntohs(udp_header->source));

    printf("%s:%d\n", inet_ntoa(dst_addr), ntohs(udp_header->dest));

    printf("Payload: ");
    fwrite(payload, 1, payload_len, stdout);
    printf("\n\n");
  }
}