/*
 * RCOM - Lab 2, Parte 1
 * Aplicação de download FTP (RFC 959) com URLs no formato do RFC 1738:
 *
 *     ./download ftp://[<user>:<password>@]<host>[:<port>]/<url-path>
 *
 * Caso de uso: ligar -> autenticar -> modo passivo -> RETR -> guardar no CWD.
 * Em caso de erro indica a fase em que falhou (e o código de saída diz qual).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define FTP_PORT   21
#define LINE_MAX_  1024
#define BUF_SIZE   4096

/* Códigos de saída = fase onde falhou */
enum {
    OK = 0,
    ERR_ARGS,       /* 1 - argumentos / URL inválido */
    ERR_DNS,        /* 2 - resolução do nome */
    ERR_CONNECT,    /* 3 - ligação de controlo */
    ERR_AUTH,       /* 4 - USER / PASS */
    ERR_TYPE,       /* 5 - TYPE I */
    ERR_PASV,       /* 6 - PASV / ligação de dados */
    ERR_RETR,       /* 7 - RETR (ficheiro não existe, sem permissões...) */
    ERR_TRANSFER,   /* 8 - receção / escrita do ficheiro */
};

struct url {
    char user[256];
    char pass[256];
    char host[256];
    int  port;
    char path[1024];
    char filename[1024];
    char ip[INET_ADDRSTRLEN];
};

/* ------------------------------------------------------------------ */
/* Parsing do URL                                                      */
/* ------------------------------------------------------------------ */

static void copy_range(char *dst, size_t dst_size, const char *start, const char *end)
{
    size_t len = (size_t)(end - start);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, start, len);
    dst[len] = '\0';
}

int parse_url(const char *input, struct url *u)
{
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
        } else {
            copy_range(u->user, sizeof(u->user), auth, at);
            u->pass[0] = '\0';
        }
        host_start = at + 1;
    } else {
        strcpy(u->user, "anonymous");
        strcpy(u->pass, "anonymous@");
    }

    /* host[:port] */
    const char *colon = memchr(host_start, ':', (size_t)(slash - host_start));
    if (colon != NULL) {
        copy_range(u->host, sizeof(u->host), host_start, colon);
        u->port = atoi(colon + 1);
        if (u->port <= 0 || u->port > 65535) return -1;
    } else {
        copy_range(u->host, sizeof(u->host), host_start, slash);
    }
    if (u->host[0] == '\0') return -1;

    /* caminho e nome do ficheiro */
    strncpy(u->path, slash + 1, sizeof(u->path) - 1);
    if (u->path[0] == '\0') return -1;

    const char *last = strrchr(u->path, '/');
    snprintf(u->filename, sizeof(u->filename), "%s", last ? last + 1 : u->path);
    if (u->filename[0] == '\0') return -1;          /* o caminho é uma diretoria */

    return 0;
}

/* ------------------------------------------------------------------ */
/* DNS e sockets (baseado em getIP.c e clientTCP.c)                    */
/* ------------------------------------------------------------------ */

/*
 * Adaptado de getip.c (FEUP).
 * Diferença: o nome vem do URL (e não de argv[1]) e o IP é guardado em u->ip
 * em vez de ser só impresso; em caso de erro devolve -1 em vez de exit(-1).
 */
int resolve_host(struct url *u)
{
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

/*
 * Adaptado de clientTCP.c (FEUP).
 * Diferenças: o IP e a porta são parâmetros (em vez de SERVER_ADDR/SERVER_PORT
 * fixos) e o socket é devolvido aberto, para ser usado na conversa FTP.
 * É chamada duas vezes: ligação de controlo (porta 21) e ligação de dados (PASV).
 */
int connect_to(const char *server_addr_str, int server_port)
{
    int sockfd;
    struct sockaddr_in server_addr;

    /*server address handling*/
    bzero((char *) &server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(server_addr_str);  /*32 bit Internet address network byte ordered*/
    server_addr.sin_port = htons(server_port);                 /*server TCP port must be network byte ordered */

    /*open a TCP socket*/
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        return -1;
    }
    /*connect to the server*/
    if (connect(sockfd,
                (struct sockaddr *) &server_addr,
                sizeof(server_addr)) < 0) {
        perror("connect()");
        close(sockfd);
        return -1;
    }
    return sockfd;
}

/* ------------------------------------------------------------------ */
/* Ligação de controlo FTP                                             */
/* ------------------------------------------------------------------ */

/*
 * Lê uma resposta completa do servidor (pode ter várias linhas):
 *   linha única:  "230 Login successful.\r\n"
 *   multi-linha:  "220-texto\r\n" ... "220 texto\r\n"
 * Devolve o código (ex.: 230) e copia a última linha para 'last'.
 */
int read_reply(FILE *ctrl, char *last, size_t last_size)
{
    char line[LINE_MAX_];
    int code = -1;

    while (fgets(line, sizeof(line), ctrl) != NULL) {
        printf("< %s", line);

        int starts_with_code = strlen(line) >= 4 &&
                               isdigit((unsigned char)line[0]) &&
                               isdigit((unsigned char)line[1]) &&
                               isdigit((unsigned char)line[2]);
        if (!starts_with_code) continue;             /* linha intermédia */

        int this_code = (line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0');
        if (code == -1) code = this_code;

        if (this_code == code && line[3] == ' ') {   /* última linha da resposta */
            if (last) {
                strncpy(last, line, last_size - 1);
                last[last_size - 1] = '\0';
            }
            return code;
        }
    }
    return -1;                                       /* ligação fechada / erro */
}

int send_cmd(int fd, const char *cmd, const char *arg)
{
    char buf[LINE_MAX_ + 16];
    int n;
    if (arg) n = snprintf(buf, sizeof(buf), "%s %s\r\n", cmd, arg);
    else     n = snprintf(buf, sizeof(buf), "%s\r\n", cmd);

    if (strcmp(cmd, "PASS") == 0) printf("> PASS ****\n");
    else                          printf("> %s", buf);

    return write(fd, buf, n) == n ? 0 : -1;
}

/* Envia comando e devolve o código da resposta */
int command(int fd, FILE *ctrl, const char *cmd, const char *arg, char *reply, size_t reply_size)
{
    if (send_cmd(fd, cmd, arg) < 0) return -1;
    return read_reply(ctrl, reply, reply_size);
}

/* "227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)." -> ip e porta */
int parse_pasv(const char *reply, char *ip, int *port)
{
    int h1, h2, h3, h4, p1, p2;
    const char *p = strchr(reply, '(');
    if (p == NULL) return -1;
    if (sscanf(p, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6) return -1;

    sprintf(ip, "%d.%d.%d.%d", h1, h2, h3, h4);
    *port = p1 * 256 + p2;
    return 0;
}

/* ------------------------------------------------------------------ */

static int fail(const char *phase, int code)
{
    fprintf(stderr, "\nERRO: falhou na fase '%s'\n", phase);
    return code;
}

int main(int argc, char *argv[])
{
    struct url u;
    char reply[LINE_MAX_];
    int code;

    if (argc != 2) {
        fprintf(stderr, "Uso: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        return ERR_ARGS;
    }

    /* 1. URL */
    if (parse_url(argv[1], &u) < 0) return fail("parsing do URL", ERR_ARGS);

    /* 2. DNS */
    if (resolve_host(&u) < 0) return fail("resolução DNS", ERR_DNS);

    printf("user: %s\nhost: %s (%s:%d)\npath: %s\nfile: %s\n\n",
           u.user, u.host, u.ip, u.port, u.path, u.filename);

    /* 3. Ligação de controlo */
    int ctrl_fd = connect_to(u.ip, u.port);
    if (ctrl_fd < 0) return fail("ligação de controlo", ERR_CONNECT);
    FILE *ctrl = fdopen(ctrl_fd, "r");

    if (read_reply(ctrl, reply, sizeof(reply)) != 220) {
        fclose(ctrl);
        return fail("boas-vindas do servidor (220)", ERR_CONNECT);
    }

    /* 4. Autenticação */
    code = command(ctrl_fd, ctrl, "USER", u.user, reply, sizeof(reply));
    if (code == 331)                                    /* precisa de password */
        code = command(ctrl_fd, ctrl, "PASS", u.pass, reply, sizeof(reply));
    if (code != 230) {
        fclose(ctrl);
        return fail("autenticação (USER/PASS)", ERR_AUTH);
    }

    /* 5. Modo binário */
    if (command(ctrl_fd, ctrl, "TYPE", "I", reply, sizeof(reply)) != 200) {
        fclose(ctrl);
        return fail("modo binário (TYPE I)", ERR_TYPE);
    }

    /* 6. Modo passivo + ligação de dados */
    char data_ip[INET_ADDRSTRLEN + 4];
    int data_port;
    if (command(ctrl_fd, ctrl, "PASV", NULL, reply, sizeof(reply)) != 227 ||
        parse_pasv(reply, data_ip, &data_port) < 0) {
        fclose(ctrl);
        return fail("modo passivo (PASV)", ERR_PASV);
    }
    printf("   ligação de dados: %s:%d\n", data_ip, data_port);

    int data_fd = connect_to(data_ip, data_port);
    if (data_fd < 0) {
        fclose(ctrl);
        return fail("ligação de dados", ERR_PASV);
    }

    /* 7. Pedido do ficheiro */
    code = command(ctrl_fd, ctrl, "RETR", u.path, reply, sizeof(reply));
    if (code != 150 && code != 125) {
        close(data_fd);
        fclose(ctrl);
        return fail("pedido do ficheiro (RETR)", ERR_RETR);
    }

    /* 8. Receção do ficheiro */
    FILE *out = fopen(u.filename, "wb");
    if (out == NULL) {
        perror("fopen");
        close(data_fd);
        fclose(ctrl);
        return fail("criação do ficheiro local", ERR_TRANSFER);
    }

    char buf[BUF_SIZE];
    ssize_t n;
    long total = 0;
    while ((n = read(data_fd, buf, sizeof(buf))) > 0) {
        if (fwrite(buf, 1, (size_t)n, out) != (size_t)n) { n = -1; break; }
        total += n;
    }
    fclose(out);
    close(data_fd);
    if (n < 0) {
        fclose(ctrl);
        return fail("receção do ficheiro", ERR_TRANSFER);
    }

    /* 9. Confirmação do fim da transferência */
    code = read_reply(ctrl, reply, sizeof(reply));
    if (code != 226 && code != 250) {
        fclose(ctrl);
        return fail("fim da transferência (226)", ERR_TRANSFER);
    }

    /* 10. Terminar sessão */
    command(ctrl_fd, ctrl, "QUIT", NULL, reply, sizeof(reply));
    fclose(ctrl);

    printf("\nOK: '%s' guardado (%ld bytes)\n", u.filename, total);
    return OK;
}