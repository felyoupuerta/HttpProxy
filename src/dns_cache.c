#include "dns_cache.h"

#include <string.h>
#include <time.h>
#include <pthread.h>

struct EntradaDNS
{
    char host[256];
    struct sockaddr_in addr;
    time_t expira;
    int usado;
};

static struct EntradaDNS cache[DNS_CACHE_TAM];
static pthread_mutex_t candado = PTHREAD_MUTEX_INITIALIZER;

int dns_cache_buscar(const char *host, struct sockaddr_in *out)
{
    pthread_mutex_lock(&candado);

    for (int i = 0; i < DNS_CACHE_TAM; i++)
    {
        if (cache[i].usado && strcmp(cache[i].host, host) == 0)
        {
            if (time(NULL) >= cache[i].expira)
            {
                cache[i].usado = 0;
                break;
            }

            *out = cache[i].addr;
            pthread_mutex_unlock(&candado);
            return 1;
        }
    }

    pthread_mutex_unlock(&candado);
    return 0;
}

void dns_cache_guardar(const char *host, const struct sockaddr_in *addr)
{
    pthread_mutex_lock(&candado);

    int libre = 0;
    for (int i = 0; i < DNS_CACHE_TAM; i++)
    {
        if (!cache[i].usado)
        {
            libre = i;
            break;
        }
        libre = i; // si esta lleno, se pisa la ultima entrada
    }

    strncpy(cache[libre].host, host, sizeof(cache[libre].host) - 1);
    cache[libre].host[sizeof(cache[libre].host) - 1] = '\0';
    cache[libre].addr = *addr;
    cache[libre].expira = time(NULL) + DNS_CACHE_TTL;
    cache[libre].usado = 1;

    pthread_mutex_unlock(&candado);
}
