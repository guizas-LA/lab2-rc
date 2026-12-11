/*
 * Parsing do URL (RFC 1738) - ftp://[<user>:<password>@]<host>/<url-path>
 */

#include "headers/url.h"
#include <stdio.h>
#include <string.h>

static void copy_range(char *dst, size_t dst_size, const char *start, const char *end) {
    size_t len = (size_t)(end - start);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, start, len);
    dst[len] = '\0';
}

int parse_url(const char *input, struct url *u) {
    const char *prefix = "ftp://";
    memset(u, 0, sizeof(*u));

    if (strncmp(input, prefix, strlen(prefix)) != 0) return -1;
    
    /* início de [user:pass@]host */
    const char *auth = input + strlen(prefix);      
    const char *slash = strchr(auth, '/');
    /* falta o caminho */
    if (slash == NULL) return -1;                    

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

    copy_range(u->host, sizeof(u->host), host_start, slash);
    if (u->host[0] == '\0') return -1;

    /* caminho e nome do ficheiro */
    strncpy(u->path, slash, sizeof(u->path) - 1);

    snprintf(u->filename, sizeof(u->filename), "%s", strrchr(u->path, '/') + 1);
    /*caso caminho seja um diretório */
    if (u->filename[0] == '\0') return -1;          

    return 0;
}
