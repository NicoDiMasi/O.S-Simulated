#ifndef QUERY_H
#define QUERY_H

#include <utils.h>
#include <connections.h>

#include<pthread.h>
#include<stdio.h>
#include<string.h>
#include<stdlib.h>

#include <sys/socket.h>
#include <netdb.h>

#include<commons/log.h>
#include<commons/string.h>
#include<commons/config.h>
#include<readline/readline.h>


t_log* iniciar_logger(void);
t_config* iniciar_config(void);

int crear_conexion(char *ip, char* puerto);
void terminar_programa(int conexion, t_log* logger, t_config* config);

//void paquete(int conexion);
void terminar_programa(int conexion, t_log* logger, t_config* config);















#endif // QUERY_H