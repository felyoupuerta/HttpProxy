#define _POSIX_C_SOURCE 200112L

#include    "http_parser.h"
#include    <string.h>
#include    <strings.h>
#include    <stdio.h>
#include    <unistd.h>
#include    <stdlib.h>

/*
Estructura que recibim,os en el server:
EJEMPLO....

GET / HTTP/1.1
Host: localhost:8181
User-Agent: curl/8.15.0
Accept:
*/

int parse_http_request(const char *buffer,struct Request *req)
{
    

    if (sscanf(buffer, "%15s %511s", req->metodo, req->path) < 2)
    {
        return -1;
    }

    req->port = 80;
    req->keep_alive = 0;

    char *p = strstr(buffer, "Host:");
    if(p)
    {
        char host_port_tmp[300];
        if (sscanf(p, "Host: %299[^\r\n]", host_port_tmp) == 1)
        {
            char *fangeriz = strchr(host_port_tmp, ':');
            if(fangeriz)
            {
                *fangeriz = '\0';
                req->port = atoi(fangeriz + 1);
            }
        }
        strncpy(req->host,host_port_tmp,sizeof(req->host) - 1);
    }

    char *cx = strstr(buffer, "Connection:");
    if(cx)
    {
        char conn_tmp[32];
        if (sscanf(cx, "Connection: %31[^\r\n]", conn_tmp) == 1)
        {
            req->keep_alive = (strcasecmp(conn_tmp, "keep-alive") == 0);
        }
    }

    return 0;
}