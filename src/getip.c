/*
 * getip.c - Adaptado do getip.c dado pelos professores.
 * Obtém o endereço IP a partir do nome do servidor (resolução DNS).
 */

#include "headers/getip.h"
#include <stdio.h>
#include <string.h>
#include <netdb.h>            /
#include <netinet/in.h>       
#include <arpa/inet.h>        

int resolve_host(struct url *u) {
    struct hostent *h;

    /* gethostbyname() pergunta ao servidor DNS configurado em /etc/resolv.conf
     * (no lab: nameserver 10.227.20.3) qual o IP do nome. Devolve NULL se falhar. */
    if ((h = gethostbyname(u->host)) == NULL) {
        herror("gethostbyname()");            /* mostra o erro do resolver (ex. "Unknown host") */
        return -1;
    }

    /* h->h_addr é o primeiro endereço da lista, em binário (4 bytes).
     * inet_ntoa() converte-o para texto, ex. "172.16.1.10". */
    printf("Host name  : %s\n", h->h_name);
    printf("IP Address : %s\n", inet_ntoa(*((struct in_addr *) h->h_addr)));

    /* Guarda o IP em texto na estrutura, para depois ligar ao servidor */
    strncpy(u->ip, inet_ntoa(*((struct in_addr *) h->h_addr)), sizeof(u->ip) - 1);
    return 0;
}
