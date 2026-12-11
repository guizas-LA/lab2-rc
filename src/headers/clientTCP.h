#ifndef CLIENT_TCP_H
#define CLIENT_TCP_H

/*
 * Abre um socket TCP e liga-o a server_addr_str:server_port.
 * Devolve o descritor do socket ligado ou -1 em caso de erro.
 */
int connect_to(const char *server_addr_str, int server_port);

#endif
