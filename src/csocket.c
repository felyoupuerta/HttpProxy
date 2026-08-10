#include "csocket.h"
#include "http_parser.h"
#include "cliente_remoto.h"

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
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

    printf("[DEBUG] Proxy escuchando en puerto %d\n", PORT);
    return sockfd;
}



void atender_cliente(int client_fd)
{
    char buffer[BUFFER];

    //SI EL CLIENTE QUEDA INACTIVO EN KEEP-ALIVE, LO CERRAMOS
    struct timeval tv_cliente;
    tv_cliente.tv_sec = 10;
    tv_cliente.tv_usec = 0;
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv_cliente, sizeof(tv_cliente));

    int seguir = 1;
    while (seguir)
    {
        struct Request req;
        memset(buffer, 0, sizeof(buffer));

        int total_recibido = 0;
        while (total_recibido < BUFFER - 1)
        {
            int bytes = recv(client_fd, buffer + total_recibido, BUFFER - 1 - total_recibido, 0);
            if (bytes <= 0)
            {
                break;
            }
            total_recibido += bytes;
            buffer[total_recibido] = '\0';

            if (strstr(buffer, "\r\n\r\n") != NULL)
            {
                break;
            }
        }

        if (total_recibido <= 0)
        {
            return;
        }

        printf("[DEBUG] Datos recibidos desde el cliente: %d bytes\n", total_recibido);

        int parseo = parse_http_request(buffer, &req);
        if (parseo < 0)
        {
            return;
        }

        // Normalizar URI
        if (strncmp(req.path, "http://", 7) == 0)
        {
            char *real_path = strchr(req.path + 7, '/');
            if (real_path)
            {
                memmove(req.path, real_path, strlen(real_path) + 1);
            }
            else
            {
                strcpy(req.path, "/");
            }
        }

        // --- MANEJO DE PETICIONES CONNECT (HTTPS) ---
        if (strcmp(req.metodo, "CONNECT") == 0)
        {
            int remote_fd = conectar_servidor_remoto(&req);
            if (remote_fd < 0)
            {
                char *resp_502 = "HTTP/1.1 502 Bad Gateway\r\n\r\n";
                send(client_fd, resp_502, strlen(resp_502), 0);
                return;
            }

            char *resp_200 = "HTTP/1.1 200 Connection Established\r\n\r\n";
            if (send(client_fd, resp_200, strlen(resp_200), 0) < 0)
            {
                close(remote_fd);
                return;
            }

            fd_set fds;
            int max_fd = (client_fd > remote_fd) ? client_fd : remote_fd;

            while (1)
            {
                FD_ZERO(&fds);
                FD_SET(client_fd, &fds);
                FD_SET(remote_fd, &fds);

                struct timeval tv;
                tv.tv_sec = 10;
                tv.tv_usec = 0;

                int res = select(max_fd + 1, &fds, NULL, NULL, &tv);
                if (res <= 0)
                {
                    break;
                }

                if (FD_ISSET(client_fd, &fds))
                {
                    int bytes = recv(client_fd, buffer, sizeof(buffer), 0);
                    if (bytes <= 0) break;
                    if (send(remote_fd, buffer, bytes, 0) <= 0) break;
                }

                if (FD_ISSET(remote_fd, &fds))
                {
                    int bytes = recv(remote_fd, buffer, sizeof(buffer), 0);
                    if (bytes <= 0) break;
                    if (send(client_fd, buffer, bytes, 0) <= 0) break;
                }
            }

            close(remote_fd);
            return; // Terminamos la atención al cliente CONNECT
        }

        // --- MANEJO DE PETICIONES HTTP ESTÁNDAR (GET, POST, etc.) ---
        int remote_fd = conectar_servidor_remoto(&req);
        if (remote_fd < 0)
        {
            char *resp_502 = "HTTP/1.1 502 Bad Gateway\r\nConnection: close\r\n\r\n";
            send(client_fd, resp_502, strlen(resp_502), 0);
            return;
        }

        printf("[DEBUG] Petición parseada -> método: %s, host: %s, puerto: %d, path: %s\n",
               req.metodo, req.host, req.port, req.path);

        char peticion_remota[BUFFER];
        snprintf(peticion_remota, sizeof(peticion_remota),
                 "%s %s HTTP/1.1\r\n"
                 "Host: %s\r\n"
                 "User-Agent: Mozilla/5.0 (X11; Linux x86_64)\r\n"
                 "Accept: */*\r\n"
                 "Connection: %s\r\n"
                 "\r\n",
                 req.metodo, req.path, req.host, req.keep_alive ? "keep-alive" : "close");

        if (send(remote_fd, peticion_remota, strlen(peticion_remota), 0) < 0)
        {
            close(remote_fd);
            return;
        }

        struct timeval tv_remoto;
        tv_remoto.tv_sec = 0;
        tv_remoto.tv_usec = 300000; // 300 ms
        setsockopt(remote_fd, SOL_SOCKET, SO_RCVTIMEO, &tv_remoto, sizeof(tv_remoto));

        // Bucle de respuesta
        while (1)
        {
            int bytes_remotos = recv(remote_fd, buffer, sizeof(buffer), 0);
            if (bytes_remotos <= 0) break;
            send(client_fd, buffer, bytes_remotos, 0);
        }

        close(remote_fd);

        seguir = req.keep_alive;
    }
}
