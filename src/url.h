#ifndef URL_H
#define URL_H

#include <netinet/in.h>     /* INET_ADDRSTRLEN */

#define FTP_PORT 21

/* Partes de ftp://[<user>:<password>@]<host>[:<port>]/<url-path> (RFC 1738) */
struct url {
    char user[256];
    char pass[256];
    char host[256];
    int  port;
    char path[1024];
    char filename[1024];
    char ip[INET_ADDRSTRLEN];   /* preenchido por resolve_host() */
};

/*
 * Preenche 'u' a partir do URL. Sem credenciais usa anonymous / anonymous@.
 * Devolve 0 em caso de sucesso ou -1 se o URL for inválido.
 */
int parse_url(const char *input, struct url *u);

#endif
