/*
 * Parsing do URL (RFC 1738):
 *     ftp://[<user>:<password>@]<host>[:<port>]/<url-path>
 */

#include "headers/url.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* RFC 1738: caracteres reservados vêm codificados como %XX (ex.: "%40" = '@') */
static void url_decode(char *s) {
    char *r = s, *w = s;
    while (*r) {
        if (r[0] == '%' && isxdigit((unsigned char)r[1]) && isxdigit((unsigned char)r[2])) {
            char hex[3] = { r[1], r[2], '\0' };
            *w++ = (char)strtol(hex, NULL, 16);
            r += 3;
        } 
        
        else {
            *w++ = *r++;
        }
    }
    *w = '\0';
}

static void copy_range(char *dst, size_t dst_size, const char *start, const char *end) {
    size_t len = (size_t)(end - start);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, start, len);
    dst[len] = '\0';
}

int parse_url(const char *input, struct url *u) {
    const char *prefix = "ftp://";
    memset(u, 0, sizeof(*u));
    u->port = FTP_PORT;

    if (strncmp(input, prefix, strlen(prefix)) != 0) return -1;

    const char *auth = input + strlen(prefix);      /* início de [user:pass@]host[:port] */
    const char *slash = strchr(auth, '/');
    if (slash == NULL) return -1;                    /* falta o caminho */

    /* último '@' antes da '/' separa credenciais do host */
    const char *at = NULL;
    for (const char *p = auth; p < slash; p++)
        if (*p == '@') at = p;

    const char *host_start = auth;
    if (at != NULL) {
        const char *colon = memchr(auth, ':', (size_t)(at - auth));
        if (colon != NULL) {
            copy_range(u->user, sizeof(u->user), auth, colon);
            copy_range(u->pass, sizeof(u->pass), colon + 1, at);
        } 
        
        else {
            copy_range(u->user, sizeof(u->user), auth, at);
            u->pass[0] = '\0';
        }
        host_start = at + 1;
    } 
    
    else {
        strcpy(u->user, "anonymous");
        strcpy(u->pass, "anonymous@");
    }

    /* host[:port] */
    const char *colon = memchr(host_start, ':', (size_t)(slash - host_start));
    if (colon != NULL) {
        copy_range(u->host, sizeof(u->host), host_start, colon);
        u->port = atoi(colon + 1);
        if (u->port <= 0 || u->port > 65535) return -1;
    } 
    
    else {
        copy_range(u->host, sizeof(u->host), host_start, slash);
    }
    
    if (u->host[0] == '\0') return -1;

    /* caminho e nome do ficheiro */
    strncpy(u->path, slash + 1, sizeof(u->path) - 1);
    url_decode(u->user);
    url_decode(u->pass);
    url_decode(u->path);
    if (u->path[0] == '\0') return -1;

    const char *last = strrchr(u->path, '/');
    snprintf(u->filename, sizeof(u->filename), "%s", last ? last + 1 : u->path);
    if (u->filename[0] == '\0') return -1;          /* o caminho é uma diretoria */

    return 0;
}
