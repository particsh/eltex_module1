#include "header.h"

// общий флаг работы программы
// меняется в обработчике сигнала, чтобы циклы смогли завершиться штатно
volatile sig_atomic_t running = 1;

// обработчик сигналов
// сложную логику тут не делаем, только меняем флаг
static void signal_handler(int signo) {
  (void)signo;
  running = 0;
}

// подсчет checksum для IPv4 заголовка
// raw socket с IP_HDRINCL требует заполнить IP заголовок самостоятельно
static uint16_t checksum(const void *data, size_t len) {
  const uint16_t *words = data; // идем по буферу 16-битными словами
  uint32_t sum = 0;             // сумма шире 16 бит, т.к. будут переносы

  // складываем все полные 16-битные слова
  while (len > 1) {
    sum += *words++;
    len -= 2;
  }

  // если остался 1 байт, тоже добавляем его в сумму
  if (len == 1) {
    sum += *(const uint8_t *)words;
  }

  // переносы из старших бит складываем обратно в младшие 16 бит
  while (sum >> 16) {
    sum = (sum & 0xFFFF) + (sum >> 16);
  }

  // инверсия суммы - это и есть checksum
  return (uint16_t)(~sum);
}

// перевод ip из сетевого порядка байт в строку для красивого вывода
static void ip_to_string(uint32_t ip, char *buffer, size_t size) {
  struct in_addr addr;

  addr.s_addr = ip;
  if (inet_ntop(AF_INET, &addr, buffer, size) == NULL) {
    snprintf(buffer, size, "0.0.0.0");
  }
}

// Сигналы SIGINT/SIGTERM переводят программу к штатному завершению.
void install_signal_handlers(void) {
  struct sigaction action;

  // заполняем структуру нулями, чтобы не оставить мусор в полях
  memset(&action, 0, sizeof(action));
  action.sa_handler = signal_handler; // функция, которая вызовется по сигналу
  sigemptyset(&action.sa_mask);       // дополнительных блокировок сигналов нет

  // выставляем один обработчик на Ctrl+C и обычное завершение процесса
  sigaction(SIGINT, &action, NULL);
  sigaction(SIGTERM, &action, NULL);
}

// IP хранится в сетевом порядке байт, чтобы сразу записывать его в заголовок.
int parse_ip(const char *text, uint32_t *ip) {
  struct in_addr addr;

  // inet_pton возвращает 1 только если строка является корректным IPv4
  if (inet_pton(AF_INET, text, &addr) != 1) {
    return 0;
  }

  // addr.s_addr уже находится в сетевом порядке байт
  *ip = addr.s_addr;
  return 1;
}

// перевод строки с портом в число от 1 до 65535
int parse_port(const char *text, uint16_t *port) {
  char *end = NULL;
  long value = strtol(text, &end, 10);

  // проверяем, что вся строка была числом и порт входит в допустимый диапазон
  if (end == text || *end != '\0' || value < 1 || value > 65535) {
    return 0;
  }

  *port = (uint16_t)value;
  return 1;
}

// создание raw socket
// для запуска обычно нужны root права или CAP_NET_RAW
int create_raw_udp_socket(void) {
  int socket_fd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP);
  int opt = 1;

  // создаем raw socket, который принимает и отправляет UDP пакеты
  if (socket_fd < 0) {
    perror("socket");
    return -1;
  }

  // IP_HDRINCL говорит ядру, что IP заголовок мы кладем в пакет сами
  if (setsockopt(socket_fd, IPPROTO_IP, IP_HDRINCL, &opt, sizeof(opt)) < 0) {
    perror("setsockopt");
    close(socket_fd);
    return -1;
  }

  return socket_fd;
}

// Формирует IPv4 + UDP заголовки вручную и отправляет текстовую нагрузку.
int send_udp_packet(int socket_fd, uint32_t src_ip, uint16_t src_port,
                    uint32_t dst_ip, uint16_t dst_port, const char *message) {
  unsigned char packet[MAX_BUFF]; // общий буфер под IP + UDP + данные
  struct iphdr *ip = (struct iphdr *)packet; // IP заголовок в начале буфера
  struct udphdr *udp = (struct udphdr *)(packet + sizeof(struct iphdr));
  // данные идут сразу после IP и UDP заголовков
  char *payload = (char *)(packet + sizeof(struct iphdr) + sizeof(struct udphdr));
  size_t payload_len = strlen(message);
  size_t packet_len = sizeof(struct iphdr) + sizeof(struct udphdr) + payload_len;
  struct sockaddr_in dst_addr;
  static uint16_t packet_id = 1;

  // защита от переполнения буфера
  if (payload_len > MAX_PAYLOAD || packet_len > sizeof(packet)) {
    printf("Сообщение слишком длинное.\n");
    return -1;
  }

  // зануляем пакет и копируем туда полезную нагрузку
  memset(packet, 0, packet_len);
  memcpy(payload, message, payload_len);

  // заполняем IPv4 заголовок
  ip->ihl = 5;
  ip->version = 4;
  ip->tos = 0;
  ip->tot_len = htons((uint16_t)packet_len);
  ip->id = htons(packet_id++);
  ip->frag_off = 0;
  ip->ttl = DEFAULT_TTL;
  ip->protocol = IPPROTO_UDP;
  ip->saddr = src_ip;
  ip->daddr = dst_ip;
  ip->check = checksum(ip, sizeof(struct iphdr));

  // заполняем UDP заголовок
  // checksum UDP равен 0, потому что для IPv4 он необязательный
  udp->source = htons(src_port);
  udp->dest = htons(dst_port);
  udp->len = htons((uint16_t)(sizeof(struct udphdr) + payload_len));
  udp->check = 0;

  // адрес нужен sendto, хотя IP заголовок уже лежит в packet
  memset(&dst_addr, 0, sizeof(dst_addr));
  dst_addr.sin_family = AF_INET;
  dst_addr.sin_addr.s_addr = dst_ip;
  dst_addr.sin_port = htons(dst_port);

  // отправка готового пакета в сеть
  if (sendto(socket_fd, packet, packet_len, 0, (struct sockaddr *)&dst_addr,
             sizeof(dst_addr)) < 0) {
    perror("sendto");
    return -1;
  }

  return 0;
}

// При expected_src_ip/port равных 0 проверка отправителя не выполняется.
int recv_udp_payload(int socket_fd, uint32_t expected_dst_ip,
                     uint16_t expected_dst_port, uint32_t expected_src_ip,
                     uint16_t expected_src_port, uint32_t *src_ip,
                     uint16_t *src_port, char *payload, size_t payload_size) {
  unsigned char packet[MAX_BUFF];
  ssize_t bytes_recv;
  struct iphdr *ip;   // указатель на IP заголовок принятого пакета
  struct udphdr *udp; // указатель на UDP заголовок принятого пакета
  size_t ip_len;      // длина IP заголовка, т.к. она может быть не 20 байт
  size_t udp_len;     // длина UDP части
  size_t data_len;    // длина полезной нагрузки

  while (running) {
    // raw socket получает много UDP пакетов, поэтому дальше идет фильтрация
    bytes_recv = recv(socket_fd, packet, sizeof(packet), 0);
    if (bytes_recv < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("recv");
      return -1;
    }

    // пакет меньше IP заголовка не интересует
    if ((size_t)bytes_recv < sizeof(struct iphdr)) {
      continue;
    }

    ip = (struct iphdr *)packet;
    ip_len = (size_t)ip->ihl * 4;
    // пропускаем все, что не UDP или не содержит полного UDP заголовка
    if (ip->protocol != IPPROTO_UDP ||
        (size_t)bytes_recv < ip_len + sizeof(struct udphdr)) {
      continue;
    }

    udp = (struct udphdr *)(packet + ip_len);
    udp_len = ntohs(udp->len);
    // проверяем, что UDP длина корректна и не выходит за принятый буфер
    if (udp_len < sizeof(struct udphdr) ||
        ip_len + udp_len > (size_t)bytes_recv) {
      continue;
    }

    // фильтруем по адресу и порту назначения
    if (ip->daddr != expected_dst_ip ||
        ntohs(udp->dest) != expected_dst_port) {
      continue;
    }

    // если указан конкретный отправитель, фильтруем и его
    if (expected_src_ip != 0 && ip->saddr != expected_src_ip) {
      continue;
    }

    if (expected_src_port != 0 && ntohs(udp->source) != expected_src_port) {
      continue;
    }

    // копируем только payload, без IP/UDP заголовков
    data_len = udp_len - sizeof(struct udphdr);
    if (data_len >= payload_size) {
      data_len = payload_size - 1;
    }

    memcpy(payload, packet + ip_len + sizeof(struct udphdr), data_len);
    payload[data_len] = '\0';

    // если вызывающему коду нужен адрес отправителя, возвращаем его
    if (src_ip != NULL) {
      *src_ip = ip->saddr;
    }
    if (src_port != NULL) {
      *src_port = ntohs(udp->source);
    }

    return (int)data_len;
  }

  return -1;
}

// Связный список хранит счетчик отдельно для каждой пары ip:port клиента.
ClientNode *find_or_create_client(ClientNode **head, uint32_t ip,
                                  uint16_t port) {
  ClientNode *current = *head; // начинаем поиск с головы списка
  ClientNode *node;

  // сначала проверяем, может такой клиент уже есть
  while (current != NULL) {
    if (current->ip == ip && current->port == port) {
      return current;
    }
    current = current->next;
  }

  node = malloc(sizeof(ClientNode));
  if (node == NULL) {
    return NULL;
  }

  // нового клиента добавляем в начало списка
  node->ip = ip;
  node->port = port;
  node->counter = 0;
  node->next = *head;
  *head = node;

  return node;
}

// удаление клиента из списка
// вызывается при получении служебного сообщения закрытия от клиента
void remove_client(ClientNode **head, uint32_t ip, uint16_t port) {
  ClientNode *current = *head;
  ClientNode *previous = NULL;

  while (current != NULL) {
    if (current->ip == ip && current->port == port) {
      // если удаляем голову списка
      if (previous == NULL) {
        *head = current->next;
      } else {
        // если удаляем элемент из середины или конца
        previous->next = current->next;
      }
      free(current);
      return;
    }

    previous = current;
    current = current->next;
  }
}

// очистка всего списка клиентов при завершении сервера
void clear_clients(ClientNode *head) {
  while (head != NULL) {
    ClientNode *next = head->next;
    free(head);
    head = next;
  }
}

// основной цикл сервера
void cycle_server(const char *server_ip_text, const char *server_port_text) {
  int socket_fd;              // файловый дескриптор raw socket
  uint32_t server_ip;         // адрес сервера в сетевом порядке байт
  uint16_t server_port;       // UDP порт сервера
  ClientNode *clients = NULL; // список клиентов и их счетчиков

  // проверяем аргументы запуска
  if (!parse_ip(server_ip_text, &server_ip) ||
      !parse_port(server_port_text, &server_port)) {
    printf("Использование: server <server_ip> <server_port>\n");
    return;
  }

  // ставим обработчики сигналов и создаем raw socket
  install_signal_handlers();
  socket_fd = create_raw_udp_socket();
  if (socket_fd < 0) {
    return;
  }

  printf("Raw UDP echo-server запущен на %s:%u\n", server_ip_text,
         (unsigned int)server_port);

  while (running) {
    char message[MAX_PAYLOAD + 1]; // сообщение от клиента
    char response[MAX_PAYLOAD + 32]; // ответ: сообщение + номер
    char client_ip_text[INET_ADDRSTRLEN]; // строка для печати ip клиента
    uint32_t client_ip;
    uint16_t client_port;
    // принимаем только пакеты, которые пришли на ip/port сервера
    int bytes = recv_udp_payload(socket_fd, server_ip, server_port, 0, 0,
                                 &client_ip, &client_port, message,
                                 sizeof(message));

    // если чтение прервалось или пакет не подходит - продолжаем цикл
    if (bytes < 0) {
      continue;
    }

    ip_to_string(client_ip, client_ip_text, sizeof(client_ip_text));
    // служебное сообщение закрытия: счетчик клиента нужно сбросить
    if (strcmp(message, CLOSE_MESSAGE) == 0) {
      remove_client(&clients, client_ip, client_port);
      printf("Клиент %s:%u отключился, счетчик сброшен.\n", client_ip_text,
             (unsigned int)client_port);
      continue;
    }

    // находим клиента или создаем новую запись со счетчиком 0
    ClientNode *client = find_or_create_client(&clients, client_ip, client_port);
    if (client == NULL) {
      printf("Ошибка выделения памяти для клиента.\n");
      continue;
    }

    // увеличиваем счетчик именно этого клиента и формируем ответ
    client->counter++;
    snprintf(response, sizeof(response), "%s %d", message, client->counter);
    send_udp_packet(socket_fd, server_ip, server_port, client_ip, client_port,
                    response);
    printf("%s:%u -> \"%s\", ответ \"%s\"\n", client_ip_text,
           (unsigned int)client_port, message, response);
  }

  // освобождаем ресурсы при штатном завершении
  clear_clients(clients);
  close(socket_fd);
  printf("Сервер остановлен.\n");
}

// основной цикл клиента
void cycle_client(const char *client_ip_text, const char *client_port_text,
                  const char *server_ip_text, const char *server_port_text) {
  int socket_fd;        // файловый дескриптор raw socket
  uint32_t client_ip;   // ip клиента в сетевом порядке байт
  uint32_t server_ip;   // ip сервера в сетевом порядке байт
  uint16_t client_port; // порт клиента
  uint16_t server_port; // порт сервера
  char message[MAX_PAYLOAD + 1]; // буфер под ввод пользователя

  // проверяем все параметры запуска клиента
  if (!parse_ip(client_ip_text, &client_ip) ||
      !parse_ip(server_ip_text, &server_ip) ||
      !parse_port(client_port_text, &client_port) ||
      !parse_port(server_port_text, &server_port)) {
    printf("Использование: client <client_ip> <client_port> <server_ip> "
           "<server_port>\n");
    return;
  }

  // ставим обработчики сигналов и создаем raw socket
  install_signal_handlers();
  socket_fd = create_raw_udp_socket();
  if (socket_fd < 0) {
    return;
  }

  printf("Raw UDP echo-client %s:%u -> %s:%u\n", client_ip_text,
         (unsigned int)client_port, server_ip_text, (unsigned int)server_port);
  printf("Введите сообщение или Ctrl+D/Ctrl+C для выхода.\n");

  while (running) {
    char response[MAX_PAYLOAD + 1]; // ответ сервера

    printf("> ");
    fflush(stdout);
    // читаем строку от пользователя; Ctrl+D завершает цикл
    if (fgets(message, sizeof(message), stdin) == NULL) {
      break;
    }

    // убираем символ новой строки после fgets
    message[strcspn(message, "\n")] = '\0';
    if (message[0] == '\0') {
      continue;
    }

    // отправляем пакет на сервер
    if (send_udp_packet(socket_fd, client_ip, client_port, server_ip,
                        server_port, message) < 0) {
      continue;
    }

    // ждем ответ только от нужного сервера и только на свой порт
    if (recv_udp_payload(socket_fd, client_ip, client_port, server_ip,
                         server_port, NULL, NULL, response,
                         sizeof(response)) >= 0) {
      printf("Ответ сервера: %s\n", response);
    }
  }

  // при выходе уведомляем сервер, чтобы он сбросил счетчик этого ip:port
  send_udp_packet(socket_fd, client_ip, client_port, server_ip, server_port,
                  CLOSE_MESSAGE);
  // закрываем socket
  close(socket_fd);
  printf("\nКлиент остановлен.\n");
}
