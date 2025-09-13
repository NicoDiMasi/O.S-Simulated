//requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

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
t_log* logger;

typedef enum{
    //Handshake con modulos
    HANDSHAKE_QUERY_CONTROL,
    HANDSHAKE_WORKER,

    //PATH
    PATH_MASTER
}op_code;

typedef struct
{
	int size;
    uint32_t offset;
	void* stream;
} t_buffer;

typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
    
} t_paquete;

typedef struct
{  
   uint32_t identificador;
   char *estado;
   char *path;
}t_query;

void *memcpy(void *dest, const void *src, size_t n);
// Declaración de funciones
int iniciar_servidor(int puerto_escucha);
int esperar_cliente(int socket_servidor);
void* manejar_cliente(void* socket_cliente_ptr);

int main(int argc, char* argv[]) {
    // Crear log
    logger = log_create("master.log", "MASTER_LOGGER", 1, LOG_LEVEL_INFO);
    log_info(logger, "Hola, soy un log!");

    // Cargar config
    t_config* config = config_create("master.config");

    alg_planificacion = config_get_string_value(config, "ALGORITMO_PLANIFICACION");
    puerto_escucha = config_get_int_value(config, "PUERTO_ESCUCHA");
    tiempo_aging = config_get_int_value(config, "TIEMPO_AGING");
    log_level_ = config_get_string_value(config, "LOG_LEVEL");
    
    int server_fd = iniciar_servidor(puerto_escucha);
    log_info(logger, "Servidor escuchando en puerto %d", puerto_escucha);
    while (1) {
        int cliente_fd = esperar_cliente(server_fd);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        if(cliente_fd == 5 || cliente_fd == 6){
        log_info(logger, "Se conecto Worker");
        pthread_t thread;
        pthread_create(&thread, NULL, manejar_cliente, fd_ptr);
        pthread_detach(thread);
        }
    }

    return 0;
}

int iniciar_servidor(int puerto_escucha) {
    int socket_servidor;
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    char puerto_str[6];
    sprintf(puerto_str, "%d", puerto_escucha);

    getaddrinfo(NULL, puerto_str, &hints, &servinfo);

    socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    listen(socket_servidor, BACKLOG);

    freeaddrinfo(servinfo);
    log_trace(logger, "Listo para escuchar a mi cliente");

    return socket_servidor;
}

int esperar_cliente(int socket_servidor) {
    int socket_cliente = accept(socket_servidor, NULL, NULL);
    log_info(logger, socket_cliente);
    log_info(logger, "Se conectó un cliente!");
    return socket_cliente;
}

void* manejar_cliente(void* socket_cliente_ptr) {
    int socket_cliente = *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);

    char buffer[1024];
    int bytes_recibidos;

    while ((bytes_recibidos = recv(socket_cliente, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_recibidos] = '\0';
        log_info(logger, "Mensaje recibido: %s", buffer);

        char* respuesta = "Hola, cliente!";
        send(socket_cliente, respuesta, strlen(respuesta), 0);
    }

    log_info(logger, "Cliente desconectado.");
    close(socket_cliente);
    return NULL;
}
