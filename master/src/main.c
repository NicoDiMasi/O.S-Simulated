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

// typedef enum
// {
//     // Handshake con modulos
//     HANDSHAKE_query_CONTROL,
//     HANDSHAKE_WORKER,

//     // PATH
//     PATH_MASTER
// } op_code;

// typedef struct
// {
//     int size;
//     uint32_t offset;
//     void *stream;
// } t_buffer;

// typedef struct
// {
//     op_code codigo_operacion;
//     t_buffer *buffer;

// } t_paquete;

// typedef struct
// {
//     uint32_t id;
//     uint32_t estado_length;
//     uint32_t path_length;
//     char* estado;
//     char* path;
// } t_query;

// void *memcpy(void *dest, const void *src, size_t n);
// // Declaración de funciones
// //int iniciar_servidor(int puerto_escucha);
// //int esperar_cliente(int socket_servidor);
// void *manejar_cliente(void *socket_cliente_ptr);
// void cargo_buffer();
// void armar_paquete(t_buffer *buffer, op_code codigo, int socket_fd);
// void deserializamiento(int socket);
// //t_query* query_serializar(t_buffer* buffer);

int main(int argc, char *argv[])
{
    // Crear log
    logger = log_create("master.log", "MASTER_LOGGER", 1, LOG_LEVEL_INFO);
    log_info(logger, "Hola, soy un log!");

    // Cargar config
    t_config *config = config_create("master.config");

    alg_planificacion = config_get_string_value(config, "ALGORITMO_PLANIFICACION");
    puerto_escucha = config_get_int_value(config, "PUERTO_ESCUCHA");
    tiempo_aging = config_get_int_value(config, "TIEMPO_AGING");
    log_level_ = config_get_string_value(config, "LOG_LEVEL");


    int server_fd = iniciar_servidor(puerto_escucha,logger);
    log_info(logger, "Servidor escuchando en puerto %d", puerto_escucha);
    while (1)
    {
        int cliente_fd = esperar_cliente(server_fd,logger);
        int *fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        // if (cliente_fd == 5 || cliente_fd == 6)
        // {
        //     log_info(logger, "Se conecto Worker");
        //     pthread_t thread_master;
        //     pthread_create(&thread_master, NULL, manejar_cliente, fd_ptr);
        //     pthread_detach(thread_master);
        // }
        if (recibir_operacion(cliente_fd))
        {
            log_info(logger, "Se conecto Worker");
            pthread_t thread_master;
            pthread_create(&thread_master, NULL, manejar_cliente, fd_ptr);
            pthread_detach(thread_master);
        }
    }

    return 0;
}

// int iniciar_servidor(int puerto_escucha)
// {
//     int socket_servidor;
//     struct addrinfo hints, *servinfo;

//     memset(&hints, 0, sizeof(hints));
//     hints.ai_family = AF_INET;
//     hints.ai_socktype = SOCK_STREAM;
//     hints.ai_flags = AI_PASSIVE;

//     char puerto_str[6];
//     sprintf(puerto_str, "%d", puerto_escucha);

//     getaddrinfo(NULL, puerto_str, &hints, &servinfo);

//     socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
//     bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
//     listen(socket_servidor, BACKLOG);

//     freeaddrinfo(servinfo);
//     log_trace(logger, "Listo para escuchar a mi cliente");

//     return socket_servidor;
// }

// int esperar_cliente(int socket_servidor)
// {
//     int socket_cliente = accept(socket_servidor, NULL, NULL);
//     log_info(logger, socket_cliente);
//     log_info(logger, "Se conectó un cliente!");
//     return socket_cliente;
// }

// void *manejar_cliente(void *socket_cliente_ptr)
// {
//     int socket_cliente = *(int *)socket_cliente_ptr;
//     free(socket_cliente_ptr);

//     char buffer[1024];
//     int bytes_recibidos;

//     while ((bytes_recibidos = recv(socket_cliente, buffer, sizeof(buffer) - 1, 0)) > 0)
//     {
//         buffer[bytes_recibidos] = '\0';
//         log_info(logger, "Mensaje recibido: %s", buffer);

//         char *respuesta = "Hola, cliente!";
//         send(socket_cliente, respuesta, strlen(respuesta), 0);
//     }
    recibir_op
//     log_info(logger, "Cliente desconectado.");
//     close(socket_cliente);
//     return NULL;
// }



// //Serializamos la informacion y enviamos
// void cargo_buffer(){
//   t_query query;
//   t_buffer* buffer = malloc(sizeof(t_buffer));

//   buffer->size = sizeof(uint32_t) *3 // id y longitud de path, estado.
//              + query.estado_length;
//              + query.path_length; // La longitud del string nombre.
//                                       // Le habíamos sumado 1 para enviar tambien el caracter centinela '\0'.
//                                       // Esto se podría obviar, pero entonces deberíamos agregar el centinela en el receptor.

//  int offset = 0;
//  buffer->stream = malloc(buffer->size);
//  void* stream = buffer->stream;
//     memcpy(stream + offset, &query.id, sizeof(uint32_t));
//     buffer->offset += sizeof(uint32_t);
// // Para el nombre del path primero mandamos el tamaño y luego el texto en sí, para el estado es lo mismo:
//    memcpy(stream + offset, &query.estado_length, sizeof(uint32_t));
//    buffer->offset += sizeof(uint32_t);
//    memcpy(stream + offset, query.estado, query.estado_length);

//    memcpy(stream + offset, &query.path_length, sizeof(uint32_t));
//    buffer->offset += sizeof(uint32_t);
//    memcpy(stream + offset, query.path, query.path_length);

// // No tiene sentido seguir calculando el desplazamiento, ya ocupamos el buffer completo

//    buffer->stream = stream;

// // Si usamos memoria dinámica para el nombre, y no la precisamos más, ya podemos liberarla:
//    free(query.estado);
//    free(query.path);
// }

// void armar_paquete(t_buffer *buffer, op_code codigo, int socket_fd) {
//     t_paquete* paquete = malloc(sizeof(t_paquete));
//     paquete->codigo_operacion = codigo;
//     paquete->buffer = buffer;

//     // Total a enviar: código de operación (1 byte) + tamaño del buffer (4 bytes) + datos del buffer
//     int size_total = sizeof(uint8_t) + sizeof(uint32_t) + buffer->size;
//     void* puntero_enviar = malloc(size_total);
    
//     int offset = 0;

//     // Copiamos el código de operación
//     memcpy(puntero_enviar + offset, &(paquete->codigo_operacion), sizeof(uint8_t));
//     offset += sizeof(uint8_t);

//     // Copiamos el tamaño del buffer
//     memcpy(puntero_enviar + offset, &(buffer->size), sizeof(uint32_t));
//     offset += sizeof(uint32_t);

//     // Copiamos el stream serializado
//     memcpy(puntero_enviar + offset, buffer->stream, buffer->size);

//     // Enviamos por el socket
//     send(socket_fd, puntero_enviar, size_total, 0);

//     // Liberamos memoria
//     free(puntero_enviar);
//     free(buffer->stream);
//     free(buffer);
//     free(paquete);
// }

// // Deserializamos las informacion cuando la recibimos

// void deserializamiento(int socket){
//     t_paquete* paquete = malloc(sizeof(t_paquete));
//     paquete->buffer = malloc(sizeof(t_buffer));

//    // Primero recibimos el codigo de operacion
//    recv(socket, &(paquete->codigo_operacion), sizeof(uint8_t), 0);

//    // Después ya podemos recibir el buffer. Primero su tamaño seguido del contenido
//    recv(socket, &(paquete->buffer->size), sizeof(uint32_t), 0);
//    paquete->buffer->stream = malloc(paquete->buffer->size);
//    recv(socket, paquete->buffer->stream, paquete->buffer->size, 0);

//    // Ahora en función del código recibido procedemos a deserializar el resto
//    switch(paquete->codigo_operacion) {
//     case HANDSHAKE_query_CONTROL:
//         t_query* query = query_serializar(paquete->buffer);
//         //...
//         // Hacemos lo que necesitemos con esta info
//         // Y eventualmente liberamos memoria
//         free(query);
//         //...
//         break;
//     //... // Evaluamos los demás casos según corresponda
// }

// // Liberamos memoria
// free(paquete->buffer->stream);
// free(paquete->buffer);
// free(paquete);
// }

// t_query* query_serializar(t_buffer* buffer) {
//     t_query* query = malloc(sizeof(t_query));
//     void* stream = buffer->stream;

//     // Deserializamos los campos en el mismo orden en que fueron serializados
//     memcpy(&(query->id), stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     memcpy(&(query->estado_length), stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     query->estado = malloc(query->estado_length);
//     memcpy(query->estado, stream, query->estado_length);
//     stream += query->estado_length;

//     memcpy(&(query->path_length), stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     query->path = malloc(query->path_length);
//     memcpy(query->path, stream, query->path_length);
//     stream += query->path_length;

//     return query;
// }
