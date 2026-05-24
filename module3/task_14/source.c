#include "header.h"

void cycle(char *interface_name, char *port){
    int socket_fd;
    struct sockaddr_ll listen_interface;
    if((socket_fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL))) < 0){
        perror("socket");
        exit(EXIT_FAILURE);
    }
    unsigned int if_index = if_nametoindex(interface_name);
    if (if_index == 0) {
        perror("if_nametoindex");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }
    memset(&listen_interface, 0, sizeof(listen_interface));
    listen_interface.sll_family = AF_PACKET;
    listen_interface.sll_protocol = htons(ETH_P_ALL);
    listen_interface.sll_ifindex = if_index;
    if (bind(socket_fd, (struct sockaddr *)&listen_interface, sizeof(listen_interface)) < 0){
        perror("bind");
        close(socket_fd);
        exit(EXIT_FAILURE);
    }
    
    unsigned char buffer[BUFFER_SIZE];
    int target_port = atoi(port);
    while(1){
    ssize_t packet_size = recvfrom(
        socket_fd,
        buffer,
        sizeof(buffer),
        0,
        NULL,
        NULL
    );

    if (packet_size < 0) {
        perror("recvfrom");
        break;
    }

    size_t packet_len = (size_t)packet_size;

    if (packet_len < sizeof(struct ethhdr)) {
        continue;
    }

    struct ethhdr *eth_header = (struct ethhdr *)buffer;

    if (ntohs(eth_header->h_proto) != ETH_P_IP) {
        continue;
    }

    if (packet_len < sizeof(struct ethhdr) + sizeof(struct iphdr)) {
        continue;
    }

    struct iphdr *ip_header =
        (struct iphdr *)(buffer + sizeof(struct ethhdr));

    if (ip_header->protocol != IPPROTO_UDP) {
        continue;
    }

    size_t ip_header_len = (size_t)ip_header->ihl * 4;

    if (packet_len <
        sizeof(struct ethhdr) + ip_header_len + sizeof(struct udphdr)) {
        continue;
    }

    struct udphdr *udp_header =
        (struct udphdr *)(buffer + sizeof(struct ethhdr) + ip_header_len);

    if (ntohs(udp_header->dest) != target_port) {
        continue;
    }

    unsigned char *payload =
        buffer + sizeof(struct ethhdr) + ip_header_len + sizeof(struct udphdr);

    size_t payload_len =
        packet_len - sizeof(struct ethhdr) - ip_header_len - sizeof(struct udphdr);

    if (payload_len == 0) {
        continue;
    }

    struct in_addr src_addr;
    struct in_addr dst_addr;

    src_addr.s_addr = ip_header->saddr;
    dst_addr.s_addr = ip_header->daddr;

    printf("UDP packet: %s:%d -> ",
           inet_ntoa(src_addr),
           ntohs(udp_header->source));

    printf("%s:%d\n",
           inet_ntoa(dst_addr),
           ntohs(udp_header->dest));

    printf("Payload: ");
    fwrite(payload, 1, payload_len, stdout);
    printf("\n\n");

    }

}