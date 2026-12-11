#ifndef GETIP_H
#define GETIP_H

#include "url.h"

/*
 * Resolve u->host com gethostbyname() e guarda o IP em u->ip.
 * Devolve 0 em caso de sucesso ou -1 se o nome não for resolvido.
 */
int resolve_host(struct url *u);

#endif
