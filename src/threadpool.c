#include "threadpool.h"
#include "csocket.h"

#include <pthread.h>
#include <unistd.h>

static int cola[POOL_COLA];
static int cabeza = 0, cola_fin = 0, cuenta = 0;
static pthread_mutex_t candado = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t no_vacio = PTHREAD_COND_INITIALIZER;
static pthread_cond_t no_lleno = PTHREAD_COND_INITIALIZER;

static void *trabajador(void *arg)
{
    (void)arg;

    while (1)
    {
        pthread_mutex_lock(&candado);
        while (cuenta == 0)
        {
            pthread_cond_wait(&no_vacio, &candado);
        }

        int client_fd = cola[cabeza];
        cabeza = (cabeza + 1) % POOL_COLA;
        cuenta--;
        pthread_cond_signal(&no_lleno);
        pthread_mutex_unlock(&candado);

        atender_cliente(client_fd);
        close(client_fd);
    }

    return NULL;
}

void threadpool_iniciar(void)
{
    pthread_t tid;
    for (int i = 0; i < POOL_HILOS; i++)
    {
        pthread_create(&tid, NULL, trabajador, NULL);
        pthread_detach(tid);
    }
}

void threadpool_encolar(int client_fd)
{
    pthread_mutex_lock(&candado);
    while (cuenta == POOL_COLA)
    {
        pthread_cond_wait(&no_lleno, &candado);
    }

    cola[cola_fin] = client_fd;
    cola_fin = (cola_fin + 1) % POOL_COLA;
    cuenta++;
    pthread_cond_signal(&no_vacio);
    pthread_mutex_unlock(&candado);
}
