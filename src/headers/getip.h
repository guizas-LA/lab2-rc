#ifndef GETIP_H
#define GETIP_H

#include "url.h"              /* precisa de conhecer a struct url */

/*
 * Resolve o nome u->host (DNS) com gethostbyname() e guarda o IP em texto em u->ip.
 * Devolve 0 em caso de sucesso ou -1 se o nome não existir / o DNS falhar.
 */
int resolve_host(struct url *u);

#endif
