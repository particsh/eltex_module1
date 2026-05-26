#ifndef HEADER_H_
#define HEADER_H_

#define _POSIX_C_SOURCE 200809Las

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_BUFF 65536
#define MAX_PAYLOAD 1024
#define CLOSE_MESSAGE "__client_close__"
#define DEFAULT_TTL 64

// узел связного списка клиентов
// ip + port образуют уникальный "адрес" клиента
// counter хранит номер следующего сообщения именно для этого клиента
typedef struct client_node {
  uint32_t ip;
  uint16_t port;
  int counter;
  struct client_node *next;
} ClientNode;

extern volatile sig_atomic_t running;

// настройка обработчиков сигналов для штатного завершения
void install_signal_handlers(void);
// безопасный разбор IPv4 строки
int parse_ip(const char *text, uint32_t *ip);
// безопасный разбор номера UDP порта
int parse_port(const char *text, uint16_t *port);
// создание raw socket для протокола UDP
int create_raw_udp_socket(void);
// ручная отправка UDP пакета с заполнением IP/UDP заголовков
int send_udp_packet(int socket_fd, uint32_t src_ip, uint16_t src_port,
                    uint32_t dst_ip, uint16_t dst_port, const char *message);
// чтение UDP payload из raw socket с фильтрацией по адресам и портам
int recv_udp_payload(int socket_fd, uint32_t expected_dst_ip,
                     uint16_t expected_dst_port, uint32_t expected_src_ip,
                     uint16_t expected_src_port, uint32_t *src_ip,
                     uint16_t *src_port, char *payload, size_t payload_size);

// функции для работы со связным списком клиентов сервера
ClientNode *find_or_create_client(ClientNode **head, uint32_t ip,
                                  uint16_t port);
void remove_client(ClientNode **head, uint32_t ip, uint16_t port);
void clear_clients(ClientNode *head);

// основные циклы сервера и клиента
void cycle_server(const char *server_ip, const char *server_port);
void cycle_client(const char *client_ip, const char *client_port,
                  const char *server_ip, const char *server_port);

#endif
