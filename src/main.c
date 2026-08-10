#include "csocket.h"
#include "threadpool.h"

#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <netinet/tcp.h>

//MAIN.C
int main(void)
{
    int socknum = crea_socket();
    threadpool_iniciar();

    //ESTRUCTURA DEL CLIENTE Y SU TAMAÑO 
    struct sockaddr_in cliente;
    socklen_t tam = sizeof(cliente);
    

    while (1)
    {
        tam = sizeof(cliente);
        int cli_fd = accept(socknum,(struct sockaddr *)&cliente,&tam);
        if(cli_fd < 0)
        {
            fprintf(stderr, "Error: %s\n", strerror(errno));
            continue;
        }

        //DESACTIVAMOS NAGLE PARA NO RETRASAR PAQUETES CHICOS
        int nodelay = 1;
        setsockopt(cli_fd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));

        threadpool_encolar(cli_fd);
    }
    
    close(socknum);
    return 0;
}