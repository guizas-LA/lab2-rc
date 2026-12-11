#ifndef GETIP_H
#define GETIP_H

#include "url.h"

/*
 * Resolve u->host com gethostbyname() e guarda o IP em u->ip.
 */
int resolve_host(struct url *u);

#endif
