#include "header.h"

// безопасное чтение строки + сообщение
void safe_read_string(char *buffer, int max_len, const char *prompt) {
  printf("%s", prompt);
  if (fgets(buffer, max_len, stdin) == NULL) {
    buffer[0] = '\0'; // вставка нуль символа в случае ошибки
    return;
  }
  size_t len = strlen(buffer);
  if (len > 0 && buffer[len - 1] == '\n') // проверка на пустоту
    buffer[len - 1] = '\0'; // вставка нуль символа в конец
  else {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
      ; // очистка буффера
  }
}

// основной цикл
void cycle(const char *local_ip,const char *local_port, const char *peer_ip, const char *peer_port) {
  pthread_t tid[THREADS_COUNT];
  int socket_fd;
  chat_context ctx;
  struct sockaddr_in local_addr, peer_addr;

  // создаем UDP-сокет IPv4
  if ((socket_fd = socket(PF_INET, SOCK_DGRAM, 0)) < 0) {
    perror(NULL);
    exit(EXIT_FAILURE);
  }
  // заполняем локальный адрес, к которому будет привязан сокет
  memset(&local_addr, 0, sizeof(local_addr));
  local_addr.sin_family = AF_INET;
  local_addr.sin_port = htons(atoi(local_port));
  // преобразуем локальный IP-адрес из строки в сетевой формат
  if (inet_pton(AF_INET, local_ip, &local_addr.sin_addr) <= 0) {
    perror("inet_pton local_ip");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }

  // привязываем сокет к локальному IP и порту
  if (bind(socket_fd, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0) {
    perror(NULL);
    close(socket_fd);
    exit(EXIT_FAILURE);
  }
  // задаем таймаут для recvfrom, чтобы поток приема
  // периодически просыпался и проверял флаг ctx.running
  struct timeval tv;
  tv.tv_sec = 1;
  tv.tv_usec = 0;

  if (setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
    perror("setsockopt");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }
  // заполняем адрес собеседника, которому будем отправлять сообщения
  memset(&peer_addr, 0, sizeof(peer_addr));
  peer_addr.sin_family = AF_INET;
  peer_addr.sin_port = htons(atoi(peer_port));

  // преобразуем IP-адрес собеседника из строки в сетевой формат
  if (inet_pton(AF_INET, peer_ip, &peer_addr.sin_addr) <= 0) {
    perror("inet_pton peer_ip");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }

  // сохраняем общие данные чата в контекст,
  // который будет передан обоим потокам
  ctx.socket_fd = socket_fd;
  ctx.peer_addr = peer_addr;
  ctx.peer_addr_len = sizeof(peer_addr);
  ctx.running = 1;

  // запускаем поток приема сообщений
  if (pthread_create(&tid[0], NULL, receive_messages, &ctx) != 0) {
    perror("pthread_create receive");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }

  // запускаем поток отправки сообщений
  if (pthread_create(&tid[1], NULL, send_messages, &ctx) != 0) {
    perror("pthread_create send");
    ctx.running = 0;
    close(socket_fd);
    pthread_join(tid[0], NULL);
    exit(EXIT_FAILURE);
  }

  // ждем завершения потока отправки
  pthread_join(tid[1], NULL);
  // останавливаем поток приема
  ctx.running = 0;
  // закрываем сокет
  close(socket_fd);
  // ждем завершения потока приема
  pthread_join(tid[0], NULL);
}

// принимаем сообщения
void *receive_messages(void *arg) {
  // получаем общий контекст чата
  chat_context *ctx = (chat_context *)arg;
  struct sockaddr_in sender_addr;
  char buffer[BUFFER_SIZE];
  while (ctx->running) {
     socklen_t sender_len = sizeof(sender_addr);
    // принимаем UDP-сообщение от любого отправителя
    ssize_t bytes = recvfrom(ctx->socket_fd, buffer, sizeof(buffer) - 1, 0,
                             (struct sockaddr *)&sender_addr, &sender_len);
    if (bytes < 0) {

      // если завершился recvfrom по таймауту то продолжаем просто
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        continue;
      }
      if (ctx->running) {
        perror("recvfrom");
      }
      break;
    }
    buffer[bytes] = '\0';
    printf("\nСобеседник: %s\n", buffer);
  }
  return NULL;
}

// отправка сообщений
void *send_messages(void *arg) {
  chat_context *ctx = (chat_context *)arg;
  char buffer[BUFFER_SIZE];
  while (ctx->running) {
    safe_read_string(buffer, BUFFER_SIZE, "Ваше сообщение: ");
    // команда exit завершает работу чата
    if (strcmp(buffer, "exit") == 0) {
      ctx->running = 0;
      break;
    }
    // отправляем UDP-сообщение на адрес собеседника
    if (sendto(ctx->socket_fd, buffer, strlen(buffer) + 1, 0,
               (struct sockaddr *)&ctx->peer_addr, ctx->peer_addr_len) < 0) {
      perror("sendto");
    }
  }
  return NULL;
}
