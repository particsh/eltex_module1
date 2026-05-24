/* Пример простого TCP сервера
   Порт является аргументом, для запуска сервера неободимо ввести:
   # ./[имя_скомпилированного_файла] [номер порта]
   # ./server 57123
*/
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h> 
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>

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

// глобальная переменная – количество
// активных пользователей 
int nclients = 0;

double myfunc(char op, double a, double b);

void printusers(void);

size_t min(size_t a, size_t b);

typedef enum ClientState{
    WAIT_COMMAND,
    WAIT_OPERATION,
    WAIT_FIRST_NUMBER,
    WAIT_SECOND_NUMBER,
    WAIT_FILENAME,
    WAIT_FILESIZE,
    WAIT_FILEDATA
} ClientState;

typedef struct Client{
    ClientState state;
    char op;
    double a;
    double b;
    char filename[BUFF_SIZE];
    size_t filesize;
    size_t received;
    FILE *file;
} Client;

// Функция обработки ошибок
void error(const char *msg)
{
    perror(msg);
    exit(1);
}

void remove_client(struct pollfd fds[], Client clients[], int *nfds, int index)
{
    close(fds[index].fd);
    if (clients[index].file != NULL){
        fclose(clients[index].file);
    }
    fds[index] = fds[*nfds - 1];
    clients[index] = clients[*nfds - 1];

    (*nfds)--;
    nclients--;
    printusers();

}
void handle_client(struct pollfd fds[], Client clients[], int *nfds, int index)
{
    char buff[BUFF_SIZE];
    int bytes_recv = 0;
    Client *client = &clients[index];
    if (client->state == WAIT_FILEDATA){
        bytes_recv = read(fds[index].fd, buff, min(sizeof(buff), client->filesize - client->received));
    } else{
        bytes_recv = read(fds[index].fd, buff, sizeof(buff) - 1);
    }

    if (bytes_recv <= 0){
        printf("Client disconnected\n");
        remove_client(fds, clients, nfds, index);
        return;
    }


    if (client->state != WAIT_FILEDATA){
        buff[bytes_recv] = '\0';
    }

    if (client->state == WAIT_COMMAND){
        if (strcmp(buff, "CALC\n") == 0){
            write(fds[index].fd, str1, sizeof(str1));
            client->state = WAIT_OPERATION;
        } else if (strcmp(buff, "FILE\n") == 0){
            write(fds[index].fd, str4, sizeof(str4));
            client->state = WAIT_FILENAME;
        } else{
            write(fds[index].fd, str8, sizeof(str8));
            remove_client(fds, clients, nfds, index);
            return;
        }
    } else if (client->state == WAIT_OPERATION){
        client->op = buff[0];

        if (client->op != '+' && client->op != '-' && client->op != '/' && client->op != '*'){
            write(fds[index].fd, str9, sizeof(str9));
            remove_client(fds, clients, nfds, index);
            return;
        }
        
        write(fds[index].fd, str2, sizeof(str2));
        client->state = WAIT_FIRST_NUMBER;
    } else if (client->state == WAIT_FIRST_NUMBER){
        client->a = atof(buff);

        write(fds[index].fd, str3, sizeof(str3));
        client->state = WAIT_SECOND_NUMBER;
    } else if (client->state == WAIT_SECOND_NUMBER){
        client->b = atof(buff);
        if (client->b == 0 && client->op == '/'){
            write(fds[index].fd, str10, sizeof(str10));
            remove_client(fds, clients, nfds, index);
            return;
        }
        double result = myfunc(client->op, client->a, client->b);
        snprintf(buff, sizeof(buff), "%f\r\n", result);
        write(fds[index].fd, buff, strlen(buff));
        remove_client(fds, clients, nfds, index);
        return;

    } else if (client->state == WAIT_FILENAME){
        strcpy(client->filename, buff);
        client->filename[strcspn(client->filename, "\r\n")] = '\0';

        client->file = fopen(client->filename, "wb");

        if (client->file == NULL){
            write(fds[index].fd, str11, sizeof(str11));
            remove_client(fds, clients, nfds, index);
            return;
        }
        write(fds[index].fd, str5, sizeof(str5));
        client->state = WAIT_FILESIZE;
    } else if (client->state == WAIT_FILESIZE){
        client->filesize = atoi(buff);
        if (client->filesize == 0){
            write(fds[index].fd, str7, sizeof(str7));
            remove_client(fds, clients, nfds, index);
            return;
        }
        write(fds[index].fd, str6, sizeof(str6));
        client->state = WAIT_FILEDATA;
    } else if (client->state == WAIT_FILEDATA){
        size_t actual_amount_bytes = fwrite(buff, 1, bytes_recv, client->file);
        if ((size_t)bytes_recv != actual_amount_bytes){
            write(fds[index].fd, str12, sizeof(str12));
            remove_client(fds, clients, nfds, index);
            return;
        }
        client->received += bytes_recv;
        if (client->received >= client->filesize){
            write(fds[index].fd, str7, sizeof(str7));
            remove_client(fds, clients, nfds, index);
            return;
        }
    }
}


// макрос для печати количества активных
// пользователей 
void printusers()
{ 
	if(nclients)
	{printf("%d user on-line\n",nclients);}
	else {printf("No User on line\n");}
}

// функция по варианту
double myfunc(char op, double a, double b)
{
	switch (op)
    {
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

size_t min(size_t a, size_t b){
    return a < b ? a : b;
}



int main(int argc, char *argv[])
{
    //char buff[1024];    // Буфер для различных нужд
	printf("TCP POLL SERVER DEMO\n");
	
	int sockfd; // дескрипторы сокетов
	int portno; // номер порта
    struct sockaddr_in serv_addr; // структура сокета сервера и клиента
	
	// ошибка в случае если мы не указали порт
    if (argc < 2) 
	{
        fprintf(stderr,"ERROR, no port provided\n");
        exit(1);
    }
    // Шаг 1 - создание сокета
	// AF_INET     - сокет Интернета
    // SOCK_STREAM  - потоковый сокет (с
    //      установкой соединения)
    // 0 - по умолчанию выбирается TCP протокол
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
    // ошибка при создании сокета
	if (sockfd < 0) 
       error("ERROR opening socket");
	 
	// Шаг 2 - связывание сокета с локальным адресом
    bzero((char *) &serv_addr, sizeof(serv_addr));
    portno = atoi(argv[1]);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY; // сервер принимает подключения на все IP-адреса
    serv_addr.sin_port = htons(portno);
    // вызываем bind для связывания
	if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) 
              error("ERROR on binding");
    // Шаг 3 - ожидание подключений, размер очереди - 5
	listen(sockfd,5);

    struct pollfd fds[MAX_CLIENTS + 1];
    Client clients[MAX_CLIENTS + 1];

    int nfds = 1;

    fds[0].fd = sockfd;
    fds[0].events = POLLIN;

    while(1){
        int poll_count = poll(fds, nfds, -1);

        if (poll_count < 0) {
            error("ERROR on poll");
        }

        if(fds[0].revents & POLLIN){
            int newsockfd = accept(sockfd, NULL, NULL);

            if (newsockfd < 0 ){
                error("ERROR on accept");
            }

            if (nfds >= MAX_CLIENTS + 1){
                printf("Too many clients\n");
                close(newsockfd);
                continue;
            }

            fds[nfds].fd = newsockfd;
            fds[nfds].events = POLLIN;
            memset(&clients[nfds], 0, sizeof(Client));
            clients[nfds].state = WAIT_COMMAND;
            nclients++;
            nfds++;
            printusers();

            write(newsockfd, str0, sizeof(str0));
            
        }
        
        for (int i = 1; i < nfds; i++){
            if (fds[i].revents & POLLIN){
                handle_client(fds, clients, &nfds, i);
                i--;
            } else if (fds[i].revents & (POLLHUP | POLLERR)){
                remove_client(fds, clients, &nfds, i);
                i--;
            }
        }

    }
     close(sockfd);
     return 0; /* we never get here */
}