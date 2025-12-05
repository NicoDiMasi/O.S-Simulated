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



t_log* iniciar_logger(void);
t_config* iniciar_config(void);
int conectar_master(char* ip,int puerto,char* archivo_query,int prioridad);
void esperar_master(int socket_master);
// int crear_conexion(char *ip, char* puerto);
void terminar_programa(int conexion, t_log* logger, t_config* config);
t_mensaje* mensaje_deserializar(t_buffer* buffer);

















#endif // QUERY_H