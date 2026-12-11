/*
 * Aplicação de download FTP (RFC 959) com URLs no formato do RFC 1738
 * ./download ftp://[<user>:<password>@]<host>/<url-path>
 * ligar -> autenticar -> modo passivo -> RETR -> guardar no CWD.
 * Em caso de erro indica a fase em que falhou e termina com código 1.
 */

#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>
#include "headers/url.h"
#include "headers/getip.h"
#include "headers/clientTCP.h"
#include "headers/ftp.h"
#define FTP_PORT 21
#define BUF_SIZE 4096

static int fail(const char *phase) {
    fflush(stdout);                 
    fprintf(stderr, "\nERRO:'%s'\n", phase);
    return 1;
}

int main(int argc, char *argv[]) {
    struct url u;
    char reply[LINE_MAX_];
    int code;

    if (argc != 2) {
        fprintf(stderr, "Uso: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        return 1;
    }

    /* 1. URL */
    if (parse_url(argv[1], &u) < 0) return fail("parsing do URL");

    /* 2. DNS */
    if (resolve_host(&u) < 0) return fail("resolução DNS");

    printf("user: %s\nhost: %s (%s)\npath: %s\nfile: %s\n\n",
           u.user, u.host, u.ip, u.path, u.filename);

    /* 3. Ligação de controlo */
    int ctrl_fd = connect_to(u.ip, FTP_PORT);
    if (ctrl_fd < 0) return fail("ligação de controlo");
    FILE *ctrl = fdopen(ctrl_fd, "r");
    if (ctrl == NULL) {
        perror("fdopen()");
        close(ctrl_fd);
        return fail("ligação de controlo");
    }

    if (read_reply(ctrl, reply, sizeof(reply)) != 220) {
        fclose(ctrl);
        return fail("boas-vindas do servidor");
    }

    /* 4. Autenticação */
    code = command(ctrl_fd, ctrl, "USER", u.user, reply, sizeof(reply));
    if (code == 331)                                    
        code = command(ctrl_fd, ctrl, "PASS", u.pass, reply, sizeof(reply));
    
    if (code != 230) {
        fclose(ctrl);
        return fail("autenticação");
    }

    /* 5. Modo binário */
    if (command(ctrl_fd, ctrl, "TYPE", "I", reply, sizeof(reply)) != 200) {
        fclose(ctrl);
        return fail("modo binário");
    }

    /* 6. Modo passivo e ligação de dados */
    char data_ip[INET_ADDRSTRLEN + 4];
    int data_port;
    if (command(ctrl_fd, ctrl, "PASV", NULL, reply, sizeof(reply)) != 227 ||
        parse_pasv(reply, data_ip, &data_port) < 0) {
        fclose(ctrl);
        return fail("PASV");
    }
    printf("   ligação de dados: %s:%d\n", data_ip, data_port);

    int data_fd = connect_to(data_ip, data_port);
    if (data_fd < 0) {
        fclose(ctrl);
        return fail("ligação de dados");
    }

    /* 7. Pedido do ficheiro */
    code = command(ctrl_fd, ctrl, "RETR", u.path, reply, sizeof(reply));
    if (code != 150 && code != 125) {
        close(data_fd);
        fclose(ctrl);
        return fail("RETR");
    }

    /* 8. Receção do ficheiro */
    FILE *out = fopen(u.filename, "wb");
    if (out == NULL) {
        perror("fopen");
        close(data_fd);
        fclose(ctrl);
        return fail("criação do ficheiro");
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
        return fail("receção do ficheiro");
    }

    /* 9. Confirmação do fim da transferência */
    code = read_reply(ctrl, reply, sizeof(reply));
    if (code != 226 && code != 250) {
        fclose(ctrl);
        return fail("fim da transferência");
    }

    /* 10. Terminar sessão */
    command(ctrl_fd, ctrl, "QUIT", NULL, reply, sizeof(reply));
    fclose(ctrl);

    printf("\nOK: '%s' guardado (%ld bytes)\n", u.filename, total);
    return 0;
}