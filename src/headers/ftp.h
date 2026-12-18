#ifndef FTP_H
#define FTP_H

#include <stdio.h>            /* FILE */
#include <stddef.h>           /* size_t */

#define LINE_MAX_ 1024        /* tamanho máximo de uma linha de resposta do servidor */

/*
 * Lê uma resposta COMPLETA do servidor (pode ter uma ou várias linhas).
 * Devolve o código de 3 dígitos (ex. 220, 230, 227) e copia a última linha para 'last'.
 * Devolve -1 se a ligação fechar antes de chegar a resposta.
 */
int read_reply(FILE *ctrl, char *last, size_t last_size);

/* Envia "<cmd> [arg]\r\n" pela ligação de controlo. Devolve 0 se correu bem, -1 se falhou. */
int send_cmd(int fd, const char *cmd, const char *arg);

/* Envia um comando e espera pela resposta. Devolve o código da resposta, ou -1. */
int command(int fd, FILE *ctrl, const char *cmd, const char *arg, char *reply, size_t reply_size);

/*
 * Interpreta a resposta ao PASV:
 *   "227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)."  ->  ip = "h1.h2.h3.h4", porta = p1*256 + p2
 * Devolve 0 em caso de sucesso ou -1 se o formato estiver errado.
 */
int parse_pasv(const char *reply, char *ip, int *port);

#endif
