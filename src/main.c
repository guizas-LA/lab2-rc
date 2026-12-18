/*
 * main.c - Aplicação de download FTP (RFC 959) com URLs no formato do RFC 1738
 *
 *     ./download ftp://[<user>:<password>@]<host>/<url-path>
 *
 * Passos: URL -> DNS -> ligação de controlo -> autenticação -> modo binário
 *         -> modo passivo + ligação de dados -> RETR -> receber o ficheiro
 *         -> confirmar (226) -> QUIT.
 * O ficheiro é gravado na diretoria atual. Em caso de erro, indica em que
 * fase falhou e termina com código 1.
 */

#include <stdio.h>
#include <unistd.h>                   
#include <netinet/in.h>              
#include "headers/url.h"
#include "headers/getip.h"
#include "headers/clientTCP.h"
#include "headers/ftp.h"

#define FTP_PORT 21                   /* porta da ligação de controlo do FTP */
#define BUF_SIZE 4096                 /* tamanho do bloco lido de cada vez da ligação de dados */

/* Mostra em que fase deu erro e devolve 1 (código de saída de erro do programa) */
static int fail(const char *phase) {
    fflush(stdout);                   /* despeja primeiro o que estava no stdout, para a ordem ficar certa */
    fprintf(stderr, "\nERRO:'%s'\n", phase);
    return 1;
}

int main(int argc, char *argv[]) {
    struct url u;                     /* partes do URL */
    char reply[LINE_MAX_];            /* última linha da última resposta do servidor */
    int code;                         /* código da última resposta */

    /* O programa recebe exatamente 1 argumento: o URL */
    if (argc != 2) {
        fprintf(stderr, "Uso: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        return 1;
    }

    /* 1. Separar o URL em user, pass, host, caminho e nome do ficheiro */
    if (parse_url(argv[1], &u) < 0) return fail("parsing do URL");

    /* 2. DNS: nome do host -> IP (ex. ftp.netlab.fe.up.pt -> 172.16.1.10) */
    if (resolve_host(&u) < 0) return fail("resolução DNS");

    printf("user: %s\nhost: %s (%s)\npath: %s\nfile: %s\n\n",
           u.user, u.host, u.ip, u.path, u.filename);

    /* 3. Abrir a ligação de controlo (TCP para a porta 21 do servidor) com ip do url */
    int ctrl_fd = connect_to(u.ip, FTP_PORT);
    if (ctrl_fd < 0) return fail("ligação de controlo");

    /* fdopen "embrulha" o socket num FILE*, para se poder ler linha a linha com fgets() */
    FILE *ctrl = fdopen(ctrl_fd, "r");
    if (ctrl == NULL) {
        perror("fdopen()");
        close(ctrl_fd);
        return fail("ligação de controlo");
    }

    /* Mensagem de boas vindas caso 220 */
    if (read_reply(ctrl, reply, sizeof(reply)) != 220) {
        fclose(ctrl);                 
        return fail("boas-vindas do servidor");
    }

    /* 4. Autenticação: USER -> 331 ("precisa de password") -> PASS -> 230 ("login feito").
     *    Se o servidor responder 230 logo ao USER, não é preciso PASS. */
    code = command(ctrl_fd, ctrl, "USER", u.user, reply, sizeof(reply));
    if (code == 331)
        code = command(ctrl_fd, ctrl, "PASS", u.pass, reply, sizeof(reply));

    if (code != 230) {
        fclose(ctrl);
        return fail("autenticação");
    }

    /* 5. TYPE I = modo binário (imagem): o ficheiro vem byte a byte, sem conversões de fim de linha */
    if (command(ctrl_fd, ctrl, "TYPE", "I", reply, sizeof(reply)) != 200) {
        fclose(ctrl);
        return fail("modo binário");
    }

    /* 6. PASV = modo passivo: o servidor abre uma porta e diz qual é na resposta 227.
     *    É o CLIENTE que abre a ligação de dados (funciona através de NAT). */
    char data_ip[INET_ADDRSTRLEN + 4];
    int data_port;
    if (command(ctrl_fd, ctrl, "PASV", NULL, reply, sizeof(reply)) != 227 ||
        parse_pasv(reply, data_ip, &data_port) < 0) {
        fclose(ctrl);
        return fail("PASV");
    }
    printf("   ligação de dados: %s:%d\n", data_ip, data_port);

    /* Abre a 2.ª ligação TCP, a de dados, para o IP/porta do 227 */
    int data_fd = connect_to(data_ip, data_port);
    if (data_fd < 0) {
        fclose(ctrl);
        return fail("ligação de dados");
    }

    /* 7. RETR <caminho> pede o ficheiro. Resposta 150 (ou 125) = "vou começar a enviar" */
    code = command(ctrl_fd, ctrl, "RETR", u.path, reply, sizeof(reply));
    if (code != 150 && code != 125) {     
        close(data_fd);
        fclose(ctrl);
        return fail("RETR");
    }

    /* 8. Criar o ficheiro local ("wb" = escrita em binário) */
    FILE *out = fopen(u.filename, "wb");
    if (out == NULL) {
        perror("fopen");
        close(data_fd);
        fclose(ctrl);
        return fail("criação do ficheiro");
    }

    /* Ler da ligação de dados em blocos de 4096 bytes e escrever no ficheiro.
     * read() devolve: >0 bytes lidos, 0 quando o servidor fecha a ligação (fim do ficheiro), <0 erro. */
    char buf[BUF_SIZE];
    ssize_t n;
    long total = 0;                       /* nº total de bytes recebidos */
    while ((n = read(data_fd, buf, sizeof(buf))) > 0) {
        if (fwrite(buf, 1, (size_t)n, out) != (size_t)n) { n = -1; break; }   /* erro de escrita no disco */
        total += n;
    }
    fclose(out);
    close(data_fd);                       /* fecha a ligação de dados */
    if (n < 0) {
        fclose(ctrl);
        return fail("receção do ficheiro");
    }

    /* 9. Depois de os dados acabarem, o servidor confirma na ligação de controlo:
     *    226 "Transfer complete" (ou 250) */
    code = read_reply(ctrl, reply, sizeof(reply));
    if (code != 226 && code != 250) {
        fclose(ctrl);
        return fail("fim da transferência");
    }

    /* 10. QUIT termina a sessão (resposta 221) e fecha-se a ligação de controlo */
    command(ctrl_fd, ctrl, "QUIT", NULL, reply, sizeof(reply));
    fclose(ctrl);

    printf("\nOK: '%s' guardado (%ld bytes)\n", u.filename, total);
    return 0;                             /* sucesso */
}