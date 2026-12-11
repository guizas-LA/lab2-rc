/**
 * Adaptado de getip.c (FEUP), exemplo de obtenção do IP a partir do nome.
 */

#include "headers/getip.h"

#include <stdio.h>
#include <string.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int resolve_host(struct url *u) {
    struct hostent *h;

    if ((h = gethostbyname(u->host)) == NULL) {
        herror("gethostbyname()");
        return -1;
    }

    printf("Host name  : %s\n", h->h_name);
    printf("IP Address : %s\n", inet_ntoa(*((struct in_addr *) h->h_addr)));

    strncpy(u->ip, inet_ntoa(*((struct in_addr *) h->h_addr)), sizeof(u->ip) - 1);
    return 0;
}
