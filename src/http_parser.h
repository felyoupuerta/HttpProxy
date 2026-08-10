#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H


struct Request
{
    char metodo[16];
    char host[256];
    int port;
    char path[512];
    int keep_alive;
};


int parse_http_request(const char *buffer,struct Request *req);

#endif /*  HTTP_PARSER_H  */