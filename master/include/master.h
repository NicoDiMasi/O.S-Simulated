#ifndef MASTER_H
#define MASTER_H

/* Requisito para que hints no tire error */
#define _POSIX_C_SOURCE 200112L
#include <string.h>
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

/* =========================
   ESTRUCTURAS
   ========================= */

/* query de un proceso/query */
typedef struct
{  uint32_t query_size;
   uint32_t worker_ID;
}t_worker_id;
typedef struct{
    uint32_t file_tag_length;
    char* file_tag;
    uint32_t contenido_length;
    char* contenido;
} t_mensaje;
typedef struct {
    uint32_t pid;                   // Identificador único
    char* path;                     // Ruta del archivo/query a ejecutar
    uint32_t path_length;           // Longitud del path
    char* estado;                   // Estado del proceso
    uint32_t estado_length;         // Longitud del estado
    uint32_t pc;                    // Program Counter
    uint32_t prioridad;             // Prioridad actual
    uint32_t prioridad_inicial;     // Prioridad inicial (para aging)
    t_temporal *tiempo_ready;       // Tiempo que se encuentra la query en Ready

    int socket_query;
    int workerID;
} t_query;

/* Nodo de lista para colas */

typedef enum{
    ENCOLAR,
    DESENCOLAR
}alg_accion;


/* Logger global */
extern char *alg_planificacion;
extern int puerto_escucha;
extern int64_t tiempo_aging;
extern char *log_level_;
extern t_log *logger;

// Path actual recibido desde el módulo Query

// Listas y colas globales
extern t_list *lista_ready;
extern t_queue *cola_ready ;
extern t_list *READY ;
extern t_list *EXEC ;
extern t_list *EXIT ;
extern t_query *query_mayor_prioridad;
extern t_list *query_conectadas ;
extern t_dictionary *socketWorker_por_query ;
extern t_dictionary *socketQuery_por_query ;
 
extern t_dictionary* workerID_por_socketWorker;
 
    // Sockets y datos auxiliares
extern int socket_auxiliar;
extern int socket_auxiliar1 ;
extern char *mensaje_lectura ;
 
 // Datos del Worker y planificador
extern uint32_t worker_actual ;
extern uint32_t cantidad_workers ;

 // Contadores auxiliares
extern uint32_t pc_auxiliar;
extern uint32_t pc_base;


//paquetes
t_paquete* recibir_paquete(int socket_cliente);

// Algoritmos de planificacion
t_query* algoritmo_FIFO(alg_accion accion, t_query* query);
t_query* algoritmo_prioridades(alg_accion accion, t_query *query);

/* Manejo de clientes */
void* manejar_cliente_worker(void* socket_cliente_ptr);
void* manejar_cliente_query(void* socket_cliente_ptr);

/* Envío/recepción de query por socket */
void enviar_query(int socket_fd, t_query* query);
t_query* recibir_query(int socket_fd);
t_query* gestiona_envios(char *alg_planificacion);

/* Serialización */
void serializar_query(t_paquete* paquete, t_query* query);
t_query* deserializar_query(t_buffer* buffer);
void armar_query(uint32_t worker_id);
t_mensaje* mensaje_lectura_deserializar(t_buffer* buffer);
t_buffer* mensaje_serializado(t_mensaje* mensaje);
int enviar_buffer(void* buffer, int socket_cliente);
/* Gestión de PID */
void asignar_pid_unico(t_query *query);
void set_estado(t_query *query, int dato );

/* Creación y liberación de query */
t_query *crear_query(const char *path, const char *estado, uint32_t prioridad);
void liberar_query(t_query* query);
t_query *buscar_query_por_pid(t_list *lista,uint32_t pid);
int obtener_socket_por_queryid(t_dictionary *dict, uint32_t query_id);
int obtener_socket_por_queryid(t_dictionary *dict, uint32_t query_id);
void inicializar_estructuras(void);

/* Timestamp */
uint64_t obtener_timestamp();
bool verifica_query_lista(uint32_t pid, t_list *lista);

//destruccion
void destruir_entry(char *key, void *value);

#endif /* MASTER_H */
