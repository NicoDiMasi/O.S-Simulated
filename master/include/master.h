#ifndef MASTER_H
#define MASTER_H

// requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include <utils.h>
#include <connections.h>

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <commons/config.h>
#include <commons/log.h>
#include <commons/collections/list.h>

#define BACKLOG SOMAXCONN

char *alg_planificacion;
int puerto_escucha;
int tiempo_aging;
char *log_level_;
t_log *logger;
 
typedef struct{
     uint32_t id;
     uint32_t estado_length;
     uint32_t path_length;
     char* estado;
     char* path;
 } t_query;

#endif // CONNECTIONS_H