#ifndef DNS_CACHE_H
#define DNS_CACHE_H

#include <netinet/in.h>

#define DNS_CACHE_TAM 128
#define DNS_CACHE_TTL 60

int dns_cache_buscar(const char *host, struct sockaddr_in *out);
void dns_cache_guardar(const char *host, const struct sockaddr_in *addr);

#endif /* DNS_CACHE_H */
