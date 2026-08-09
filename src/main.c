#include "csocket.h"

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

//MAIN.C
int main(void)
{
    int socknum = crea_socket();
    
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

        int *pclient = malloc(sizeof(int));
        if(pclient == NULL)
        {
            close(cli_fd);
            continue;
        }
        
        *pclient = cli_fd;

        pthread_t tid;
        if(pthread_create(&tid,NULL,felipe_hilos,pclient) != 0)
        {
            fprintf(stderr,"Error creando el Hilo: %s\n",strerror(errno));
            close(cli_fd);
            free(pclient);
            continue;
        }
        pthread_detach(tid);
    }
    
    close(socknum);
    return 0;
}