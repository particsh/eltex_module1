#include "header.h"

// безопасное чтение строки + сообщение
void safe_read_string(char *buffer, int max_len, char *prompt) {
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
    while ((ch = getchar()) != '\n' && ch != EOF); // очистка буффера
  }
}

void cycle(char* local_ip, char* local_port, char* peer_ip, char* peer_port){
    pthread_t tid[THREADS_COUNT];
    int socket_fd;
    chat_context ctx;
    struct sockaddr_in local_addr, peer_addr;

    if((socket_fd = socket(PF_INET, SOCK_DGRAM, 0)) < 0){
        perror(NULL);
        exit(EXIT_FAILURE);
    }

    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(atoi(local_port));
    if (inet_pton(AF_INET, local_ip, &local_addr.sin_addr) <= 0){
        perror("inet_pton local_ip");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }

    if(bind(socket_fd, (struct sockaddr *) &local_addr, sizeof(local_addr)) < 0){
        perror(NULL);
        close(socket_fd);
        exit(EXIT_FAILURE);
    } 

    struct timeval tv;
    tv.tv_sec = 1;
    tv.tv_usec = 0;

    if (setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("setsockopt");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }

    memset(&peer_addr, 0, sizeof(peer_addr));
    peer_addr.sin_family = AF_INET;
    peer_addr.sin_port = htons(atoi(peer_port));
    if (inet_pton(AF_INET, peer_ip, &peer_addr.sin_addr) <= 0){
        perror("inet_pton peer_ip");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }

    ctx.socket_fd = socket_fd;
    ctx.peer_addr = peer_addr;
    ctx.peer_addr_len = sizeof(peer_addr);
    ctx.running = 1;


    if (pthread_create(&tid[0], NULL, receive_messages, &ctx) != 0){
        perror("pthread_create receive");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }

    if (pthread_create(&tid[1], NULL, send_messages, &ctx) != 0){
        perror("pthread_create send");
        ctx.running = 0;
        close(socket_fd);
        pthread_join(tid[0], NULL);
        exit(EXIT_FAILURE);
    }


    pthread_join(tid[1], NULL);
    ctx.running = 0;
    close(socket_fd);
    pthread_join(tid[0], NULL);
}

void *receive_messages(void *arg){
    chat_context *ctx = (chat_context *)arg;
    struct sockaddr_in sender_addr;
    socklen_t sender_len = sizeof(sender_addr);
    char buffer[BUFFER_SIZE];
    while(ctx->running){
        sender_len = sizeof(sender_addr);
        ssize_t bytes = recvfrom(ctx->socket_fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&sender_addr, &sender_len);
        if (bytes < 0){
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

void *send_messages(void *arg){
    chat_context *ctx = (chat_context *)arg;
    char buffer[BUFFER_SIZE];
    while(ctx->running){
        safe_read_string(buffer, BUFFER_SIZE, "Ваше сообщение: ");
        if (strcmp(buffer, "exit") == 0){
            ctx->running = 0;
            break;
        }
        if (sendto(ctx->socket_fd, buffer, strlen(buffer) + 1, 0, (struct sockaddr *)&ctx->peer_addr, ctx->peer_addr_len) < 0){
            perror("sendto");
        }
    }
    return NULL;
}
