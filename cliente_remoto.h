#ifndef CLIENTE_REMOTO_H
#define CLIENTE_REMOTO_H

#include "http_parser.h"

int conectar_servidor_remoto(const struct Request *req);

#endif /* CLIENTE_REMOTO_H */