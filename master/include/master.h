#ifndef MASTER_H
#define MASTER_H

/* Requisito para que hints no tire error */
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
#include <commons/collections/queue.h>

#include <utils.h>
#include <connections.h>

#define BACKLOG SOMAXCONN

/* Logger global */
extern char *alg_planificacion;
extern int puerto_escucha;
extern int64_t tiempo_aging;
extern char *log_level_;
extern t_log *logger;
extern char *path_recibido;

/* =========================
   ESTRUCTURAS
   ========================= */

/* query de un proceso/query */
typedef struct{
    uint32_t query_size;
    char*query_path;
    uint32_t prioridad;
}t_query_path;
typedef struct {
    uint32_t pid;                   // Identificador único
    char* path;                     // Ruta del archivo/query a ejecutar
    uint32_t path_length;           // Longitud del path
    char* estado;                   // Estado del proceso
    uint32_t estado_length;         // Longitud del estado
    uint32_t pc;                    // Program Counter
    uint32_t prioridad;             // Prioridad actual
    uint32_t prioridad_inicial;     // Prioridad inicial (para aging)
    double estimacion;              // Estimación de ráfaga (para SJF, HRRN, etc.)
    uint64_t timestamp_llegada;     // Tiempo de llegada al sistema
    t_temporal *tiempo_ready;       // Tiempo que se encuentra la query en Ready
} t_query;

/* Nodo de lista para colas */
typedef struct Nodo {
    t_query* query;
    struct Nodo* siguiente;
} Nodo;


// Algoritmos de planificacion
t_query* algoritmo_FIFO(int op, char *path_recibido);
t_query* algoritmo_prioridades(int op, char *path_recibido, int prioridad_recibida);
/* Manejo de clientes */
void* manejar_cliente_worker(void* socket_cliente_ptr);
void* manejar_cliente_query(void* socket_cliente_ptr);

/* Envío/recepción de query por socket */
void enviar_query(int socket_fd, t_query* query);
t_query* recibir_query(int socket_fd);
t_query* gestiona_envios(char *alg_planificacion);
/* Serialización */
void* serializar_query(t_query* query, uint32_t *size_out);
t_query* deserializar_query(void* buffer);

/* Gestión de PID */
void asignar_pid_unico(t_query *query);

/* Timestamp */
uint64_t obtener_timestamp();

/* Creación y liberación de query */
t_query* crear_query(const char *path, const char *estado, uint32_t prioridad, double estimacion_inicial);
void liberar_query(t_query* query);

/* Funciones de cola */
Nodo* crearNodo(t_query* query);
void encolar(Nodo** frente, Nodo** final, t_query* query);
t_query* desencolar(Nodo** frente, Nodo** final);
void cola_ready(t_query* query);

#endif /* MASTER_H */
