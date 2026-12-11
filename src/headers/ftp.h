#ifndef FTP_H
#define FTP_H
#include <stdio.h>
#include <stddef.h>
#define LINE_MAX_ 1024

/*
 * Lê uma resposta completa do servidor
 * Devolve o código e copia a última linha para 'last', ou -1 se a ligação fechar
 */
int read_reply(FILE *ctrl, char *last, size_t last_size);

/* Envia "<cmd> [arg]\r\n" pela ligação de controlo. Devolve 0 ou -1 */
int send_cmd(int fd, const char *cmd, const char *arg);

/* Envia um comando e devolve o código da resposta ou -1 */
int command(int fd, FILE *ctrl, const char *cmd, const char *arg, char *reply, size_t reply_size);

/* "227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)." -> ip e porta. Devolve 0 ou -1 */
int parse_pasv(const char *reply, char *ip, int *port);

#endif
