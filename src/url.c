/*
 * url.c - Parsing do URL (RFC 1738)
 *     ftp://[<user>:<password>@]<host>/<url-path>
 *
 * Exemplos:
 *     ftp://ftp.netlab.fe.up.pt/pub/teste.txt            -> anónimo
 *     ftp://rcom:rcom@ftp.netlab.fe.up.pt/pub/teste.txt  -> user rcom, pass rcom
 */

#include "headers/url.h"
#include <stdio.h>
#include <string.h>

/*
 * Copia para 'dst' os caracteres entre 'start' (incluído) e 'end' (excluído)
 * e termina a string com '\0'. Se não couber, corta para não sair do buffer.
 * É "static" porque só é usada dentro deste ficheiro.
 */
static void copy_range(char *dst, size_t dst_size, const char *start, const char *end) {
    /* nº de caracteres a copiar */
    size_t len = (size_t)(end - start);   
    /* deixa sempre espaço para o '\0' */    
    if (len >= dst_size) len = dst_size - 1;  
    memcpy(dst, start, len);
    dst[len] = '\0';
}

int parse_url(const char *input, struct url *u) {
    const char *prefix = "ftp://";
    /*inicia a estrutura*/
    memset(u, 0, sizeof(*u));                 

    /* 1. O URL tem de começar por "ftp://" */
    if (strncmp(input, prefix, strlen(prefix)) != 0) return -1;

    /* 2. 'auth' aponta para o que vem a seguir a "ftp://", ou seja "[user:pass@]host/caminho" */
    const char *auth = input + strlen(prefix);

    /* 3. A primeira '/' depois do host marca o início do caminho. Sem ela o URL é inválido */
    const char *slash = strchr(auth, '/');
    if (slash == NULL) return -1;

    /* 4. Procura o ÚLTIMO '@' antes dessa '/'. Se existir, antes dele estão as credenciais. */
    const char *at = NULL;
    for (const char *p = auth; p < slash; p++)
        if (*p == '@') at = p;

    const char *host_start = auth;            /* por omissão, o host começa logo a seguir a "ftp://" */
    if (at != NULL) {
        /* Há credenciais: "user:pass@" ou "user@" */
        const char *colon = memchr(auth, ':', (size_t)(at - auth));   /* ':' entre user e pass */
        if (colon != NULL) {
            copy_range(u->user, sizeof(u->user), auth, colon);       /* user = antes do ':'   */
            copy_range(u->pass, sizeof(u->pass), colon + 1, at);     /* pass = entre ':' e '@' */
        }
        else {
            copy_range(u->user, sizeof(u->user), auth, at);          /* só user, pass vazia */
            u->pass[0] = '\0';
        }
        host_start = at + 1;                  /* o host começa depois do '@' */
    }
    else {
        /* Sem credenciais: modo anónimo (convenção do FTP) */
        strcpy(u->user, "anonymous");
        strcpy(u->pass, "anonymous@");
    }

    /* 5. Host = do início do host até à '/' */
    copy_range(u->host, sizeof(u->host), host_start, slash);
    if (u->host[0] == '\0') return -1;        /* host vazio, ex. "ftp:///x" */

    /* 6. Caminho = tudo a partir da '/' (inclusive), ex. "/pub/teste.txt" */
    strncpy(u->path, slash, sizeof(u->path) - 1);

    /* 7. Nome do ficheiro = o que vem depois da última '/', ex. "teste.txt" */
    snprintf(u->filename, sizeof(u->filename), "%s", strrchr(u->path, '/') + 1);

    /* Se o caminho acabar em '/' é uma diretoria, não um ficheiro: erro */
    if (u->filename[0] == '\0') return -1;

    return 0;
}
