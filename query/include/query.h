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

typedef struct{
    uint32_t file_tag_length;
    char* file_tag;
    uint32_t contenido_length;
    char* contenido;
} t_mensaje;

typedef struct{
    uint32_t tamanio_mensaje;
    char* mensaje;
}t_finalizar;

void conectar_master(char* ip,int puerto,char* archivo_query,int prioridad,t_log* query_logger);
void esperar_master(int socket_master);
// int crear_conexion(char *ip, char* puerto);
void terminar_programa(int conexion, t_log* logger, t_config* config);

















#endif // QUERY_H