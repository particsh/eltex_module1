#include "header.h"


void cycle_server(char *server_ip, char* server_port){
    int socket_fd;
    int bytes_recv = 0;
    int running_server = 1;
    char buff[MAX_BUFF];
    client clients[MAX_CLIENTS];

    if((socket_fd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP)) < 0){
        perror("socket");
        exit(EXIT_FAILURE);
    }

    while(running_server){

        bytes_recv = read(socket_fd, buff, sizeof(buff));

        struct iphdr *ip = (struct iphdr *)buff;

        if (ip->protocol != IPPROTO_UDP)
            continue;

        struct udphdr *udp = (struct udphdr *)(buff + ip->ihl * 4);

        if (ip->daddr != inet_addr(server_ip))
            continue;

        if (ntohs(udp->dest) != atoi(server_port))
            continue;
        
        z

        
    }
    
}

void cycle_client(char *client_ip, char* client_port, char* server_ip, char* server_port){

}