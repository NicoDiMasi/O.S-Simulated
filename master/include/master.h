#ifndef MASTER_H
#define MASTER_H

/* requisito para que hints no tire error */
#define _POSIX_C_SOURCE 200112L

#include <stdint.h>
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

#include <utils.h>
#include <connections.h>

#define BACKLOG SOMAXCONN
extern t_log *logger;
/* Estructuras */
typedef struct {
    uint32_t path_length;
    char* path;
} t_query;

typedef struct t_pcb {
    uint32_t pid;
    uint32_t estado_length;
    char* estado;
    t_query* query;
} t_pcb;

/* Declaración adelantada para Nodo */
typedef struct Nodo {
    t_pcb* pcb;
    struct Nodo* siguiente;
} Nodo;
  

/* Prototipos (asegurate que coincidan con las definiciones en el .c) */
void* manejar_cliente_worker(void* socket_cliente_ptr);
void* manejar_cliente_query(void* socket_cliente_ptr);

t_query* crear_query(const char* path);
/* Si generar PID internamente, no pasar pid como parámetro */
t_pcb* crear_pcb(const char* estado, const char* path);

/* Funciones de cola (si son usadas desde otros .c) */
Nodo* crearNodo(t_pcb* pcb);
void encolar(Nodo** frente, Nodo** final, t_pcb* pcb);
t_pcb* desencolar(Nodo** frente, Nodo** final);
void cola_ready(t_pcb* pcb);

/* Otros prototipos relacionados con comunicaciones (mantener si existen) */
void cargo_buffer(void);
void armar_paquete(t_buffer* buffer, op_code codigo, int socket_fd);
void deserializamiento(int socket);
t_query* query_serializar(t_buffer* buffer);

#endif /* CONNECTIONS_H */