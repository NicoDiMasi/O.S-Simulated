#ifndef MASTER_H
#define MASTER_H

/* Requisito para que hints no tire error */
#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <semaphore.h>
#include <sys/socket.h>
#include <netdb.h>

#include <commons/config.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>

#include <utils.h>
#include <connections.h>
#include <errno.h>



#define BACKLOG SOMAXCONN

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
    bool cancelada_por_qc;
} t_query;

typedef enum{
    ENCOLAR,
    DESENCOLAR
}alg_accion;

typedef struct{
    uint32_t file_tag_length;
    char* file_tag;
    uint32_t contenido_length;
    char* contenido;
} t_mensaje;

extern pthread_mutex_t mutex_aging;
extern pthread_cond_t  cv_aging;

/* Logger global */
extern char *alg_planificacion;
extern int puerto_escucha;
extern int64_t tiempo_aging;
extern char *log_level_;
extern t_log *logger;

// Path actual recibido desde el módulo Query

// Listas y diccionarios globales
extern t_list *READY ; //mutex
extern t_list *EXEC ; //mutex
extern t_list *EXIT ; //mutex

extern t_dictionary* socketWorker_por_query;
extern t_dictionary* socketQuery_por_query;
extern t_dictionary* workerID_por_socketWorker;
 
// Datos del Worker y planificador
extern int cantidad_workers;
extern pthread_mutex_t mutex_workers;
// Semáforo contador: cuántas queries hay en READY
extern sem_t sem_hay_queries_ready;
extern sem_t sem_hay_desalojo;

// MUTEX para proteger estructuras compartidas (usar pthread_mutex_t)
extern pthread_mutex_t mutex_ready;         // protege lista READY (lista_ready / cola_ready / READY según algoritmo)
extern pthread_mutex_t mutex_exec;          // protege lista EXEC
extern pthread_mutex_t mutex_exit;          // protege lista EXIT
extern pthread_mutex_t mutex_auxiliar;
// Si usás colas/listas separadas para FIFO/prioridades
extern pthread_mutex_t mutex_colaready;     // protege cola_ready
extern pthread_mutex_t mutex_listaready;    // protege lista_ready
extern pthread_mutex_t mutex_send_worker; 
extern pthread_mutex_t mutex_send_query;
// Diccionarios
extern pthread_mutex_t mutex_dict_socketWorker_por_query;
extern pthread_mutex_t mutex_dict_socketQuery_por_query;
extern pthread_mutex_t mutex_dict_workerID_por_socketWorker;



//paquetes
t_paquete* recibir_paquete(int socket_cliente);

// Algoritmos de planificacion
t_query* algoritmo_FIFO(t_list* ready);
t_query* algoritmo_prioridades(t_list* ready);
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
void mensaje_serializado_lectura(t_buffer* buffer ,t_mensaje* mensaje);

/* Gestión de PID */
void asignar_pid_unico(t_query *query);
void set_estado(t_query *query, int dato );
int obtener_index_mutex_por_socket(int socket);
/* Creación y liberación de query */
t_query *crear_query(const char *path, const char *estado, uint32_t prioridad);
void liberar_query(t_query* query);
t_query *buscar_query_por_pid(t_list *lista,uint32_t pid);
int obtener_socket_por_queryid(t_dictionary *dict, uint32_t query_id);
void inicializar_estructuras_master(void);
bool verifica_query_lista(uint32_t pid, t_list *lista);

//Desalojo
bool ejecuta_desalojo(t_query* query_que_recien_entra);
t_query* busco_victima_desalojo(t_query* query);
void solicito_desalojo( t_query* query_que_se_desaloja);

t_query* obtener_query_por_socket(t_dictionary* diccionario, int socketWorker);
//destruccion
void destruir_entry(char *key, void *value);
void destruir_mensaje(t_mensaje* m);

bool comparar_prioridad(void* a, void* b);
void replanificar_ready(void);

static t_query* ready_pop_blocking();
static void ready_push();

void* hilo_aging(void* _);

t_query* query_en_EXEC_menor_prioridad();
void evaluar_desalojo_por_ready(void);
void* hilo_aging_new(void* _);
static void timespec_add_ms(struct timespec* ts, long ms);

#endif /* MASTER_H */