/*
 * clientTCP.c - Adaptado do clientTCP.c dado pelos professores.
 * Abre uma ligação TCP a um servidor (IP + porta). É usada duas vezes:
 * para a ligação de controlo (porta 21) e para a ligação de dados (porta do PASV).
 */

#include "headers/clientTCP.h"
#include <stdio.h>
#include <strings.h>          /* bzero */
#include <unistd.h>           /* close */
#include <sys/socket.h>       /* socket, connect */
#include <netinet/in.h>       /* struct sockaddr_in, htons */
#include <arpa/inet.h>        /* inet_addr */

int connect_to(const char *server_addr_str, int server_port) {
    int sockfd;
    struct sockaddr_in server_addr;           /* endereço IPv4 do servidor (IP + porta) */

    /* Preencher o endereço do servidor */
    bzero((char *) &server_addr, sizeof(server_addr));          /* tudo a zeros */
    server_addr.sin_family = AF_INET;                           /* família IPv4 */
    server_addr.sin_addr.s_addr = inet_addr(server_addr_str);   /* IP de texto para 32 bits, em network byte order */
    server_addr.sin_port = htons(server_port);                  /* porta em network byte order (big-endian) */

    /* Criar o socket TCP (SOCK_STREAM = TCP) */
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        return -1;
    }

    /* Ligar ao servidor. Aqui é que acontece o 3-way handshake (SYN, SYN-ACK, ACK) */
    if (connect(sockfd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
        perror("connect()");
        close(sockfd);                        /* não deixar o socket aberto se falhou */
        return -1;
    }

    return sockfd;                            /* descritor pronto para read()/write() */
}
