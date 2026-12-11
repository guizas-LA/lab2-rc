/*
 * Ligação de controlo FTP - envio de comandos, leitura de respostas.
 */

#include "headers/ftp.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

/*
 *   linha única - "230 Login successful.\r\n"
 *   várias - "220-texto\r\n" ... "220 texto\r\n"
 */
int read_reply(FILE *ctrl, char *last, size_t last_size) {
    char line[LINE_MAX_];
    int code = -1;

    while (fgets(line, sizeof(line), ctrl) != NULL) {
        printf("< %s", line);

        int starts_with_code = strlen(line) >= 4 && isdigit((unsigned char)line[0]) && isdigit((unsigned char)line[1]) && isdigit((unsigned char)line[2]); 
        if (!starts_with_code) continue;             

        int this_code = (line[0] - '0') * 100 + (line[1] - '0') * 10 + (line[2] - '0');
        if (code == -1) code = this_code;
        /* última linha da resposta */
        if (this_code == code && line[3] == ' ') {   
            if (last) {
                strncpy(last, line, last_size - 1);
                last[last_size - 1] = '\0';
            }
            return code;
        }
    }
    return -1;                                       
}

int send_cmd(int fd, const char *cmd, const char *arg) {
    char buf[LINE_MAX_ + 16];
    int n;
    
    if (arg) 
        n = snprintf(buf, sizeof(buf), "%s %s\r\n", cmd, arg);
    
    else 
        n = snprintf(buf, sizeof(buf), "%s\r\n", cmd);

    if (strcmp(cmd, "PASS") == 0) printf("> PASS ****\n");
    else printf("> %s", buf);

    return write(fd, buf, n) == n ? 0 : -1;
}

int command(int fd, FILE *ctrl, const char *cmd, const char *arg, char *reply, size_t reply_size) {
    if (send_cmd(fd, cmd, arg) < 0) return -1;
    return read_reply(ctrl, reply, reply_size);
}

int parse_pasv(const char *reply, char *ip, int *port) {
    int h1, h2, h3, h4, p1, p2;
    const char *p = strchr(reply, '(');
    if (p == NULL) return -1;
    if (sscanf(p, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6) return -1;

    sprintf(ip, "%d.%d.%d.%d", h1, h2, h3, h4);
    *port = p1 * 256 + p2;
    return 0;
}
