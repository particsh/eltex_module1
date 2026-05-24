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

// прототип функции, обслуживающей
// подключившихся пользователей
void dostuff(int);

// Функция обработки ошибок
void error(const char *msg)
{
    perror(msg);
    exit(1);
}

// глобальная переменная – количество
// активных пользователей 
int nclients = 0;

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



int main(int argc, char *argv[])
{
    //char buff[1024];    // Буфер для различных нужд
	printf("TCP SERVER DEMO\n");
	
	int sockfd, newsockfd; // дескрипторы сокетов
	int portno; // номер порта
	int pid; // id номер потока
    socklen_t clilen; // размер адреса клиента типа socklen_t
    struct sockaddr_in serv_addr, cli_addr; // структура сокета сервера и клиента
	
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
    clilen = sizeof(cli_addr);
	
	// Шаг 4 - извлекаем сообщение из очереди
	// цикл извлечения запросов на подключение из очереди    
	while (1) 
	{
         newsockfd = accept(sockfd,(struct sockaddr *) &cli_addr, &clilen);
         if (newsockfd < 0) 
             error("ERROR on accept");
	nclients++; // увеличиваем счетчик
              // подключившихся клиентов
		/*
		// вывод сведений о клиенте
		struct hostent *hst;
		hst = gethostbyaddr((char *)&cli_addr.sin_addr, 4, AF_INET);
		printf("+%s [%s] new connect!\n",
		(hst) ? hst->h_name : "Unknown host",
		(char*)inet_ntoa(cli_addr.sin_addr));*/
	printusers();
		
         pid = fork();
         if (pid < 0)
             error("ERROR on fork");
         if (pid == 0)  
		 {
             close(sockfd);
             dostuff(newsockfd);
             exit(0);
         }
         else close(newsockfd);
     } /* end of while */
     close(sockfd);
     return 0; /* we never get here */
}

void dostuff (int sock)
{
	//int n,a,b;
	int bytes_recv; // размер принятого сообщения
    char op;
	double a,b; // переменные для myfunc
	char buff[20 * 1024];
    #define str0 "Enter operation\r\n"
	#define str1 "Enter 1 parametr\r\n"
	#define str2 "Enter 2 parametr\r\n" 
    #define str3 "Enter coomand: FILE or CALC\r\n"
    #define str4 "Enter filename\r\n"
    #define str5 "Enter filesize\r\n"
    #define str6 "Enter file data\r\n"
    #define str7 "File received\r\n"

    write(sock, str3, sizeof(str3));
    bytes_recv = read(sock,&buff[0],sizeof(buff));
    if (bytes_recv < 0) error("ERROR reading from socket");
    buff[bytes_recv] = '\0';
    if (strcmp(buff, "FILE\n") == 0){
        write(sock, str4, sizeof(str4));
        bytes_recv = read(sock,&buff[0],sizeof(buff));
        if (bytes_recv < 0) error("ERROR reading from socket");
        buff[bytes_recv - 1] = '\0';

        FILE *file_fd = fopen(buff, "wb");

        if (file_fd == NULL){
            error("file open error");
        }

        write(sock, str5, sizeof(str5));
        bytes_recv = read(sock,&buff[0],sizeof(buff));
        if (bytes_recv < 0) error("ERROR reading from socket");
        size_t file_size = atoi(buff);
        size_t bytes_recv_total = 0;
        write(sock, str6, sizeof(str6));
        while(bytes_recv_total < file_size){
            size_t bytes_left = file_size - bytes_recv_total;
            size_t bytes_to_read = bytes_left < sizeof(buff) ? bytes_left : sizeof(buff);
            bytes_recv = read(sock, buff, bytes_to_read);
            if (bytes_recv < 0) error("ERROR reading from socket");
            int actual_amount_bytes = fwrite(buff, 1, bytes_recv, file_fd);
            if (bytes_recv != actual_amount_bytes){
                error("ERROR write in file");
            }
            bytes_recv_total += bytes_recv;
        }
        fclose(file_fd);
        write(sock, str7, sizeof(str7));


    } else if(strcmp(buff, "CALC\n") == 0){
        write(sock, str0, sizeof(str0));
        bytes_recv = read(sock,&buff[0],sizeof(buff));
        if (bytes_recv < 0) error("ERROR reading from socket");
        buff[bytes_recv] = '\0';
        op = buff[0];

            
        // отправляем клиенту сообщение
        write(sock, str1, sizeof(str1));
    
        // обработка первого параметра
        bytes_recv = read(sock,&buff[0],sizeof(buff));
        if (bytes_recv < 0) error("ERROR reading from socket");
        buff[bytes_recv] = '\0';
        a = atof(buff); // преобразование первого параметра в float
        
        // отправляем клиенту сообщение
        write(sock,str2,sizeof(str2));
        
        bytes_recv = read(sock,&buff[0],sizeof(buff));
        if (bytes_recv < 0) error("ERROR reading from socket");
        buff[bytes_recv] = '\0';
        
        b = atof(buff); // преобразование второго параметра в float
        if (op != '+' && op != '-' && op != '/' && op != '*'){
            write(sock,"There is no such operation\n", strlen("There is no such operation\n"));
        } else if (b == 0 && op == '/'){
            write(sock,"You can't divide by zero\n", strlen("You can't divide by zero\n") );
        } else{
            a = myfunc(op, a, b); // вызов пользовательской функции
            snprintf(buff, strlen(buff), "%f", a); // преобразование результата выполнения в строку
            buff[strlen(buff)] = '\n'; // добавление к сообщению символа конца строки
            
            // отправляем клиенту результат
            write(sock,&buff[0],sizeof(buff));
        }
    } else{
        write(sock,"There is no such function\n", strlen("There is no such function\n"));
    }
	
	nclients--; // уменьшаем счетчик активных клиентов
    	printf("-disconnect\n"); 
	printusers();
	return;
}