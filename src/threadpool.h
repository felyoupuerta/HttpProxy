#ifndef THREADPOOL_H
#define THREADPOOL_H

#define POOL_HILOS 16
#define POOL_COLA 256

void threadpool_iniciar(void);
void threadpool_encolar(int client_fd);

#endif /* THREADPOOL_H */
