//CLIENTE_REMOTO.C
#include "cliente_remoto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>       
#include <sys/socket.h>  
#include <arpa/inet.h>
#include <errno.h>



int conectar_servidor_remoto(const struct Request *req)
{
    struct hostent *he = gethostbyname(req->host);
    if(he == NULL)
    {
        fprintf(stderr, "Error: %s\n", strerror(errno));
        return -1;
    }

    //char *ip = inet_ntoa(*(struct in_addr *)he->h_addr_list[0]);

    struct sockaddr_in remote_addr;
    memset(&remote_addr,0,sizeof(remote_addr));
    remote_addr.sin_family = AF_INET;
    remote_addr.sin_port = htons(req->port);
    memcpy(&remote_addr.sin_addr, he->h_addr_list[0], he->h_length);

    int remote_fd = socket(AF_INET,SOCK_STREAM,0);
    if(remote_fd < 0)
    {
        fprintf(stderr, "Error: %s\n", strerror(errno));
        return -1;
    }

    int con = connect(remote_fd, (struct sockaddr *)&remote_addr,sizeof(remote_addr));
    if(con < 0)
    {
        fprintf(stderr, "Error: %s\n",strerror(errno));
        close(remote_fd);
        return -1;

    }
    return remote_fd;
}
