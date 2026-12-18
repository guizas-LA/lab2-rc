#ifndef URL_H                 /* proteção contra inclusões repetidas do mesmo header */
#define URL_H

#include <netinet/in.h>       /* para a constante INET_ADDRSTRLEN (16 = tamanho de "255.255.255.255\0") */

/*
 * Estrutura com as partes do URL, no formato do RFC 1738:
 *     ftp://[<user>:<password>@]<host>/<url-path>
 * Exemplo: ftp://rcom:rcom@ftp.netlab.fe.up.pt/pub/teste.txt
 */
struct url {
    char user[256];               /* utilizador ("rcom", ou "anonymous" se não vier no URL) */
    char pass[256];               /* password   ("rcom", ou "anonymous@" se não vier no URL) */
    char host[256];               /* nome do servidor ("ftp.netlab.fe.up.pt") */
    char path[1024];              /* caminho no servidor, com a '/' inicial ("/pub/teste.txt") */
    char filename[1024];          /* só o nome do ficheiro ("teste.txt"), usado para gravar localmente */
    char ip[INET_ADDRSTRLEN];     /* IP do host em texto ("172.16.1.10"), preenchido pelo DNS */
};

/*
 * Divide o URL nas suas partes e preenche a estrutura 'u'.
 * Devolve 0 em caso de sucesso ou -1 se o URL for inválido.
 */
int parse_url(const char *input, struct url *u);

#endif
