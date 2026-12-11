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
#include <unistd.h>

#include "headers/url.h"
#include "headers/getip.h"
#include "headers/clientTCP.h"
#include "headers/ftp.h"

#define BUF_SIZE 4096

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

static int fail(const char *phase, int code) {
    fflush(stdout);                 /* mantém a ordem stdout/stderr */
    fprintf(stderr, "\nERRO: falhou na fase '%s'\n", phase);
    return code;
}

int main(int argc, char *argv[]) {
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
    if (ctrl == NULL) {
        perror("fdopen()");
        close(ctrl_fd);
        return fail("ligação de controlo", ERR_CONNECT);
    }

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

    /* 6 + 7. Modo passivo, ligação de dados e pedido do ficheiro */
    int data_fd = -1;
    code = pasv_and_retr(ctrl_fd, ctrl, u.path, &data_fd, reply, sizeof(reply));
    if (code == 550 && u.path[0] != '/') {
        /*
         * O caminho do URL é relativo à diretoria inicial do utilizador.
         * Com login (ex.: rcom:rcom no servidor da NetLab) essa diretoria é a
         * "home" e não "/", por isso tenta-se também o caminho absoluto.
         */
        char abs_path[sizeof(u.path) + 1];
        snprintf(abs_path, sizeof(abs_path), "/%s", u.path);
        printf("   550 com caminho relativo, a tentar o caminho absoluto %s\n", abs_path);
        code = pasv_and_retr(ctrl_fd, ctrl, abs_path, &data_fd, reply, sizeof(reply));
    }
    if (code == -2) {
        fclose(ctrl);
        return fail("modo passivo (PASV)", ERR_PASV);
    }
    if (code == -3) {
        fclose(ctrl);
        return fail("ligação de dados", ERR_PASV);
    }
    if (code != 150 && code != 125) {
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