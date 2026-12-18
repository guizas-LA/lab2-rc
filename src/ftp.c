/*
 * ftp.c - Ligação de controlo FTP (RFC 959): envio de comandos e leitura de respostas.
 *
 * Cada resposta do servidor começa por um código de 3 dígitos:
 *   linha única:  "230 Login successful.\r\n"
 *   multilinha:   "220-texto\r\n" ... "220 texto\r\n"
 * Numa resposta multilinha, as linhas intermédias têm '-' depois do código e
 * a última tem ' ' (espaço). É assim que se sabe que a resposta acabou.
 */

#include "headers/ftp.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>           
#include <unistd.h>          

int read_reply(FILE *ctrl, char *last, size_t last_size) {
    char line[LINE_MAX_];
    int code = -1;                            /* código da resposta (ainda desconhecido) */

    /* fgets lê uma linha de cada vez da ligação de controlo (até ao '\n') */
    while (fgets(line, sizeof(line), ctrl) != NULL) {
        printf("< %s", line);                 /* mostra a resposta do servidor no ecrã */

        /* A linha começa por 3 dígitos? (linhas de texto no meio de uma resposta multilinha podem não começar) */
        int starts_with_code = strlen(line) >= 4 && isdigit((unsigned char)line[0])
                               && isdigit((unsigned char)line[1]) && isdigit((unsigned char)line[2]);
        if (!starts_with_code) continue;      /* ignora e lê a próxima linha */

        /* Converte os 3 caracteres no número, ex. "227" -> 227 */
        int this_code = (line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0');
        if (code == -1) code = this_code;     /* o primeiro código encontrado é o da resposta */

        /* Última linha da resposta: mesmo código seguido de espaço ("227 ...") */
        if (this_code == code && line[3] == ' ') {
            if (last) {                       /* guarda esta linha para quem chamou (ex. para ler o 227) */
                strncpy(last, line, last_size - 1);
                last[last_size - 1] = '\0';
            }
            return code;
        }
        /* se for "220-..." (com hífen) ainda não acabou: continua a ler */
    }
    return -1;                                /* a ligação fechou antes do fim da resposta */
}

int send_cmd(int fd, const char *cmd, const char *arg) {
    char buf[LINE_MAX_ + 16];
    int n;

    /* Monta o comando. Em FTP cada comando termina em "\r\n" (CRLF) */
    if (arg)
        n = snprintf(buf, sizeof(buf), "%s %s\r\n", cmd, arg);   /* ex. "USER anonymous\r\n" */
    else
        n = snprintf(buf, sizeof(buf), "%s\r\n", cmd);           /* ex. "PASV\r\n" */

    /* Mostra no ecrã o que se envia, mas esconde a password */
    if (strcmp(cmd, "PASS") == 0) printf("> PASS ****\n");
    else printf("> %s", buf);

    /* Escreve no socket. Só é sucesso se foram escritos os n bytes todos */
    return write(fd, buf, n) == n ? 0 : -1;
}

int command(int fd, FILE *ctrl, const char *cmd, const char *arg, char *reply, size_t reply_size) {
    if (send_cmd(fd, cmd, arg) < 0) return -1;   /* 1. envia o comando */
    return read_reply(ctrl, reply, reply_size);  /* 2. espera e devolve o código da resposta */
}

int parse_pasv(const char *reply, char *ip, int *port) {
    int h1, h2, h3, h4, p1, p2;

    /* Procura o '(' onde começam os 6 números */
    const char *p = strchr(reply, '(');
    if (p == NULL) return -1;

    /* Lê os 6 números separados por vírgulas. Têm de ser exatamente 6 */
    if (sscanf(p, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6) return -1;

    /* Os 4 primeiros formam o IP, ex. (172,16,1,10,...) -> "172.16.1.10" */
    sprintf(ip, "%d.%d.%d.%d", h1, h2, h3, h4);

    /* Os 2 últimos formam a porta: byte alto * 256 + byte baixo, ex. (...,195,80) -> 195*256+80 = 50000 */
    *port = p1 * 256 + p2;
    return 0;
}
