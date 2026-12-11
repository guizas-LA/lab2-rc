#ifndef URL_H
#define URL_H

#include <netinet/in.h>    

/* Partes de ftp://[<user>:<password>@]<host>/<url-path> */
struct url {
    char user[256]; char pass[256]; char host[256]; char path[1024]; char filename[1024]; char ip[INET_ADDRSTRLEN];   
};

/*
 * Preenche 'u' a partir do URL
 * Devolve 0 em caso de sucesso ou -1 se o URL for inválido
 */
int parse_url(const char *input, struct url *u);

#endif
