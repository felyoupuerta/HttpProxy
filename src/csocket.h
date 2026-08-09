#ifndef CSOCKET_H
#define CSOCKET_H

#define BACKLOG 50
#define PORT 8181
#define BUFFER 65536

int crea_socket();

void atender_cliente(int client_fd);

void *felipe_hilos(void *arg);

#endif /* CSOCKET_H */