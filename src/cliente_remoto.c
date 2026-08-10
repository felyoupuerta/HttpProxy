#define _POSIX_C_SOURCE 200112L

#include "cliente_remoto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <errno.h>

int conectar_servidor_remoto(const struct Request *req)
{
    struct addrinfo hints, *res, *p;
    char port_str[6];
    snprintf(port_str, sizeof(port_str), "%d", req->port);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(req->host, port_str, &hints, &res);
    if (status != 0) 
    {
        fprintf(stderr, "Error DNS en getaddrinfo (%s): %s\n", req->host, gai_strerror(status));
        return -1;
    }

    int remote_fd = -1;
    for (p = res; p != NULL; p = p->ai_next) 
    {
        remote_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (remote_fd < 0) continue;

        // Intentar conexión directa (bloqueante normal)
        if (connect(remote_fd, p->ai_addr, p->ai_addrlen) == 0) 
        {
            break; // Conectado correctamente
        }

        close(remote_fd);
        remote_fd = -1;
    }

    freeaddrinfo(res);

    if (remote_fd < 0) 
    {
        fprintf(stderr, "Error conectando a %s:%d - %s\n", req->host, req->port, strerror(errno));
    }

    return remote_fd;
}
