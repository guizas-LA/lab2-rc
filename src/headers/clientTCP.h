#ifndef CLIENT_TCP_H
#define CLIENT_TCP_H

/*
 * Cria um socket TCP e liga-o (3-way handshake) a server_addr_str:server_port.
 * server_addr_str é um IP em texto, ex. "172.16.1.10".
 * Devolve o descritor do socket já ligado, ou -1 em caso de erro.
 */
int connect_to(const char *server_addr_str, int server_port);

#endif
