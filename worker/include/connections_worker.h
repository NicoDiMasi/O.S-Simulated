#ifndef connections_worker_H_
#define connections_worker_H_


// Bibliotecas static utils

#include "protocol.h"
#include "connections.h"
#include "worker.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>

void conectar_a_master(char *ip, int puerto);
void conectar_a_storage(char *ip, int puerto);


#endif //connections_worker_H_