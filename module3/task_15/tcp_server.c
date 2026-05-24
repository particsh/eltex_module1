/* Пример простого TCP сервера.
   Порт является аргументом, для запуска сервера необходимо ввести:
   # ./[имя_скомпилированного_файла] [номер порта]
   # ./server 57123

   Сервер работает с несколькими клиентами через poll().
   Клиент может выбрать одну из двух команд:
   CALC — выполнить арифметическую операцию;
   FILE — отправить файл на сервер.
*/

#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_CLIENTS 100
#define BUFF_SIZE (1024 * 20)

#define str0 "Enter coomand: FILE or CALC\r\n"
#define str1 "Enter operation\r\n"
#define str2 "Enter 1 parametr\r\n"
#define str3 "Enter 2 parametr\r\n"
#define str4 "Enter filename\r\n"
#define str5 "Enter filesize\r\n"
#define str6 "Enter file data\r\n"
#define str7 "File received\r\n"
#define str8 "Unknown command\r\n"
#define str9 "Unknown operation\r\n"
#define str10 "You can't divide by zero\r\n"
#define str11 "File open error on server\r\n"
#define str12 "File receive error on server\r\n"

// количество активных клиентов
int nclients = 0;

double myfunc(char op, double a, double b);
void printusers(void);
size_t min(size_t a, size_t b);

// состояния клиента.
// По состоянию сервер понимает, что именно он сейчас ожидает от клиента.
typedef enum ClientState {
  WAIT_COMMAND, // ожидаем команду: FILE или CALC
  WAIT_OPERATION, // ожидаем арифметическую операцию: +, -, *, /
  WAIT_FIRST_NUMBER,  // ожидаем первый операнд
  WAIT_SECOND_NUMBER, // ожидаем второй операнд
  WAIT_FILENAME,      // ожидаем имя файла
  WAIT_FILESIZE,      // ожидаем размер файла
  WAIT_FILEDATA       // ожидаем содержимое файла
} ClientState;

// информация о конкретном подключенном клиенте
typedef struct Client {
  ClientState state; // текущее состояние клиента
  char op;  // арифметическая операция для CALC
  double a; // первый операнд
  double b; // второй операнд
  char filename[BUFF_SIZE]; // имя файла при команде FILE
  size_t filesize;          // ожидаемый размер файла
  size_t received; // сколько байт файла уже принято
  FILE *file; // файл на сервере, куда записываются данные
} Client;

// функция обработки критических ошибок
void error(const char *msg) {
  perror(msg);
  exit(1);
}

// удаляет клиента из массива pollfd и массива Client
void remove_client(struct pollfd fds[], Client clients[], int *nfds,
                   int index) {
  // закрываем сокет клиента
  close(fds[index].fd);

  // если клиент отправлял файл, закрываем файл
  if (clients[index].file != NULL) {
    fclose(clients[index].file);
  }

  // чтобы не сдвигать весь массив, переносим последнего клиента
  // на место удаляемого
  fds[index] = fds[*nfds - 1];
  clients[index] = clients[*nfds - 1];

  // уменьшаем количество отслеживаемых дескрипторов и активных клиентов
  (*nfds)--;
  nclients--;

  printusers();
}

// обрабатывает данные, пришедшие от одного клиента
void handle_client(struct pollfd fds[], Client clients[], int *nfds,
                   int index) {
  char buff[BUFF_SIZE];
  int bytes_recv = 0;

  // получаем структуру текущего клиента
  Client *client = &clients[index];

  // если сейчас принимаем файл, читаем не больше оставшегося размера файла
  if (client->state == WAIT_FILEDATA) {
    bytes_recv = read(fds[index].fd, buff,
                      min(sizeof(buff), client->filesize - client->received));
  } else {
    // в остальных состояниях читаем текстовую команду или параметр
    bytes_recv = read(fds[index].fd, buff, sizeof(buff) - 1);
  }

  // bytes_recv <= 0 означает ошибку чтения или отключение клиента
  if (bytes_recv <= 0) {
    printf("Client disconnected\n");
    remove_client(fds, clients, nfds, index);
    return;
  }

  // для текстовых команд добавляем завершающий ноль,
  // чтобы работать с buff как со строкой
  if (client->state != WAIT_FILEDATA) {
    buff[bytes_recv] = '\0';
  }

  // ожидаем первую команду клиента: CALC или FILE
  if (client->state == WAIT_COMMAND) {
    if (strcmp(buff, "CALC\n") == 0) {
      // клиент выбрал режим калькулятора
      write(fds[index].fd, str1, sizeof(str1));
      client->state = WAIT_OPERATION;

    } else if (strcmp(buff, "FILE\n") == 0) {
      // клиент выбрал режим передачи файла
      write(fds[index].fd, str4, sizeof(str4));
      client->state = WAIT_FILENAME;

    } else {
      // неизвестная команда — сообщаем об ошибке и отключаем клиента
      write(fds[index].fd, str8, sizeof(str8));
      remove_client(fds, clients, nfds, index);
      return;
    }

  } else if (client->state == WAIT_OPERATION) {
    // сохраняем арифметическую операцию
    client->op = buff[0];

    // проверяем, что операция поддерживается
    if (client->op != '+' && client->op != '-' && client->op != '/' &&
        client->op != '*') {
      write(fds[index].fd, str9, sizeof(str9));
      remove_client(fds, clients, nfds, index);
      return;
    }

    // просим клиента прислать первый операнд
    write(fds[index].fd, str2, sizeof(str2));
    client->state = WAIT_FIRST_NUMBER;

  } else if (client->state == WAIT_FIRST_NUMBER) {
    // преобразуем первый операнд из строки в double
    client->a = atof(buff);

    // просим второй операнд
    write(fds[index].fd, str3, sizeof(str3));
    client->state = WAIT_SECOND_NUMBER;

  } else if (client->state == WAIT_SECOND_NUMBER) {
    // преобразуем второй операнд из строки в double
    client->b = atof(buff);

    // проверяем деление на ноль
    if (client->b == 0 && client->op == '/') {
      write(fds[index].fd, str10, sizeof(str10));
      remove_client(fds, clients, nfds, index);
      return;
    }

    // считаем результат и отправляем его клиенту
    double result = myfunc(client->op, client->a, client->b);
    snprintf(buff, sizeof(buff), "%f\r\n", result);
    write(fds[index].fd, buff, strlen(buff));

    // после завершения операции отключаем клиента
    remove_client(fds, clients, nfds, index);
    return;

  } else if (client->state == WAIT_FILENAME) {
    // сохраняем имя файла
    strcpy(client->filename, buff);

    // убираем символы конца строки из имени файла
    client->filename[strcspn(client->filename, "\r\n")] = '\0';

    // открываем файл на сервере для бинарной записи
    client->file = fopen(client->filename, "wb");

    if (client->file == NULL) {
      write(fds[index].fd, str11, sizeof(str11));
      remove_client(fds, clients, nfds, index);
      return;
    }

    // просим клиента прислать размер файла
    write(fds[index].fd, str5, sizeof(str5));
    client->state = WAIT_FILESIZE;

  } else if (client->state == WAIT_FILESIZE) {
    // получаем ожидаемый размер файла
    client->filesize = atoi(buff);

    // если размер 0, файл считается уже принятым
    if (client->filesize == 0) {
      write(fds[index].fd, str7, sizeof(str7));
      remove_client(fds, clients, nfds, index);
      return;
    }

    // просим клиента отправить содержимое файла
    write(fds[index].fd, str6, sizeof(str6));
    client->state = WAIT_FILEDATA;

  } else if (client->state == WAIT_FILEDATA) {
    // записываем полученный кусок файла на диск
    size_t actual_amount_bytes = fwrite(buff, 1, bytes_recv, client->file);

    // проверяем, что fwrite записал все полученные байты
    if ((size_t)bytes_recv != actual_amount_bytes) {
      write(fds[index].fd, str12, sizeof(str12));
      remove_client(fds, clients, nfds, index);
      return;
    }

    // обновляем количество уже принятых байт
    client->received += bytes_recv;

    // если файл принят полностью, сообщаем клиенту и отключаем его
    if (client->received >= client->filesize) {
      write(fds[index].fd, str7, sizeof(str7));
      remove_client(fds, clients, nfds, index);
      return;
    }
  }
}

// печатает количество активных клиентов
void printusers() {
  if (nclients) {
    printf("%d user on-line\n", nclients);
  } else {
    printf("No User on line\n");
  }
}

// выполняет арифметическую операцию
double myfunc(char op, double a, double b) {
  switch (op) {
  case '+':
    return a + b;
  case '-':
    return a - b;
  case '/':
    return a / b;
  case '*':
    return a * b;
  default:
    return 0;
  }
}

// возвращает меньшее из двух size_t
size_t min(size_t a, size_t b) { return a < b ? a : b; }

int main(int argc, const char *argv[]) {
  printf("TCP POLL SERVER DEMO\n");

  int sockfd;                   // слушающий сокет сервера
  int portno;                   // номер порта
  struct sockaddr_in serv_addr; // адрес сервера

  // проверяем, что пользователь передал номер порта
  if (argc < 2) {
    fprintf(stderr, "ERROR, no port provided\n");
    exit(1);
  }

  // создаем TCP-сокет IPv4
  // AF_INET — IPv4
  // SOCK_STREAM — потоковый сокет, то есть TCP
  // 0 — протокол выбирается автоматически
  sockfd = socket(AF_INET, SOCK_STREAM, 0);

  if (sockfd < 0) {
    error("ERROR opening socket");
  }

  // очищаем структуру адреса сервера
  bzero((char *)&serv_addr, sizeof(serv_addr));

  // получаем номер порта из аргументов командной строки
  portno = atoi(argv[1]);

  // заполняем адрес сервера
  serv_addr.sin_family = AF_INET;

  // INADDR_ANY означает, что сервер принимает подключения
  // на всех сетевых интерфейсах машины
  serv_addr.sin_addr.s_addr = INADDR_ANY;

  // переводим номер порта в сетевой порядок байт
  serv_addr.sin_port = htons(portno);

  // привязываем сокет к адресу и порту
  if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    error("ERROR on binding");
  }

  // переводим сокет в режим ожидания подключений
  // 5 — размер очереди ожидающих клиентов
  listen(sockfd, 5);

  // массив дескрипторов, за которыми следит poll
  // элемент 0 — серверный сокет, остальные — клиенты
  struct pollfd fds[MAX_CLIENTS + 1];

  // параллельный массив состояний клиентов
  // clients[i] соответствует fds[i]
  Client clients[MAX_CLIENTS + 1];

  // сейчас отслеживается только серверный сокет
  int nfds = 1;

  // добавляем серверный сокет в poll
  fds[0].fd = sockfd;
  fds[0].events = POLLIN;

  while (1) {
    // ждем события на одном из сокетов:
    // новое подключение или данные от клиента
    int poll_count = poll(fds, nfds, -1);

    if (poll_count < 0) {
      error("ERROR on poll");
    }

    // если событие произошло на серверном сокете,
    // значит пришло новое подключение
    if (fds[0].revents & POLLIN) {
      int newsockfd = accept(sockfd, NULL, NULL);

      if (newsockfd < 0) {
        error("ERROR on accept");
      }

      // проверяем лимит клиентов
      if (nfds >= MAX_CLIENTS + 1) {
        printf("Too many clients\n");
        close(newsockfd);
        continue;
      }

      // добавляем нового клиента в массив pollfd
      fds[nfds].fd = newsockfd;
      fds[nfds].events = POLLIN;

      // очищаем состояние клиента и переводим его в начальное состояние
      memset(&clients[nfds], 0, sizeof(Client));
      clients[nfds].state = WAIT_COMMAND;

      nclients++;
      nfds++;

      printusers();

      // отправляем клиенту первое приглашение выбрать команду
      write(newsockfd, str0, sizeof(str0));
    }

    // обрабатываем события на клиентских сокетах
    for (int i = 1; i < nfds; i++) {
      // если от клиента пришли данные, обрабатываем их
      if (fds[i].revents & POLLIN) {
        handle_client(fds, clients, &nfds, i);

        // handle_client может удалить клиента и заменить его последним,
        // поэтому уменьшаем i, чтобы не пропустить перенесенного клиента
        i--;

      } else if (fds[i].revents & (POLLHUP | POLLERR)) {
        // клиент отключился или произошла ошибка на сокете
        remove_client(fds, clients, &nfds, i);

        // по той же причине проверяем текущий индекс заново
        i--;
      }
    }
  }

  close(sockfd);
  return 0; // сюда программа обычно не доходит из-за бесконечного цикла
}