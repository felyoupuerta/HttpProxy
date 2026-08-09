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
        atender_cliente(cli_fd);
        close(cli_fd);
    }
    close(socknum);
    return 0;
}