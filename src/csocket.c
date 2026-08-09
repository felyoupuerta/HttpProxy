#include "csocket.h"
#include "http_parser.h"
#include "cliente_remoto.h"

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>


int crea_socket()
{
    struct sockaddr_in st;
    int opt = 1;

    //RELLENAMOS EL STRUCT A 0
    memset(&st,0,sizeof(st));

    //DASIGNAMOS LOS VALORES A LOS CAMPOS DE EL STRUCT
    st.sin_family = AF_INET;
    st.sin_addr.s_addr = INADDR_ANY;
    st.sin_port = htons(PORT);

    //CREAMOS SOCKET
    int sockfd = socket(AF_INET,SOCK_STREAM,0);
    if(sockfd < 0)
    {
        fprintf(stderr, "Error: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    //evitamos errores si el prigrama se cerro abruptamente y el pueto queda en TIME_WAIT
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    //ASOCIAMOS EL PUERTO
    int asc = bind(sockfd, (struct sockaddr *)&st,sizeof(st));
    if(asc == -1)
    {
        fprintf(stderr, "Error: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    //COMENZAMOS A ESCUCHAR
    int escuchar = listen(sockfd,BACKLOG);
    if(escuchar == -1)
    {
        fprintf(stderr, "Error: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    return sockfd;
}

void atender_cliente(int client_fd)
{
    struct Request req;
    char buffer[BUFFER];
    memset(buffer, 0, sizeof(buffer));

    int recibir = recv(client_fd,buffer,sizeof(buffer) -1, 0);
    if(recibir <= 0)
    {
        fprintf(stderr,"Error: %s\n",strerror(errno));
        return;
    }

    printf("Mensaje recibido\n\n");
    int parseo = parse_http_request(buffer,&req);
    if(parseo < 0)
    {
        fprintf(stderr, "Error al parsear la peticion\n");
        return;   
    }
    if (strncmp(req.path, "http://", 7) == 0)
    {
        char *real_path = strchr(req.path + 7, '/');
        if (real_path)
        {
            memmove(req.path,real_path,strlen(real_path) + 1);
        }
        else
        {
            strcpy(req.path,"/");
        }
    }


    int remote_fd = conectar_servidor_remoto(&req);
    if (remote_fd < 0) 
    {
        return;
    }


    char peticion_remota[BUFFER];
    snprintf(peticion_remota, sizeof(peticion_remota),"%s %s HTTP/1.1\r\n"
                                                       "Host: %s\r\n"
                                                       "User-Agent: curl/8.15.0\r\n"
                                                       "Connection: close\r\n"
                                                       "\r\n",
                                                       req.metodo, req.path, req.host);

    int env = send(remote_fd, peticion_remota, strlen(peticion_remota), 0);
        if (env < 0)
        {
            fprintf(stderr, "Error enviando al servidor remoto: %s\n", strerror(errno));
            close(remote_fd);
            return;
        }

        //Bucle de respuesta
        while (1)
        {
            int bytes_remotos = recv(remote_fd, buffer, sizeof(buffer), 0);
            if (bytes_remotos <= 0) break;

            send(client_fd, buffer, bytes_remotos, 0);
        }

        //Cierro el socket remoto
        close(remote_fd);
}
void *felipe_hilos(void *arg)
{
    int client_fd = *(int *)arg;

    free(arg);
    
    atender_cliente(client_fd);

    close(client_fd);

    return NULL;
}