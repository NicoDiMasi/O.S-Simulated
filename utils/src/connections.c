// requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <commons/log.h>
#include <netdb.h>

#include "connections.h"

void *manejar_cliente(void *arg)
{
    int socket = *(int *)arg;
    free(arg);
    op_code handshake = recibir_handshake(socket);
    printf("Recibido handshake del módulo: %d\n", handshake);

    close(socket);
    return NULL;
}

int iniciar_servidor(int puerto, t_log *logger)
{
    int socket_servidor;
    struct addrinfo hints, *servinfo;
    char puerto_str[6]; //

    snprintf(puerto_str, sizeof(puerto_str), "%d", puerto);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, puerto_str, &hints, &servinfo) != 0)
    {
        log_error(logger, "Error en getaddrinfo");
        return -1;
    }

    socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (socket_servidor == -1)
    {
        log_error(logger, "Error al crear el socket");
        return -1;
    }

    int activado = 1;
    if (setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &activado, sizeof(activado)) == -1)
    {
        log_error(logger, "Error al configurar la reutilización del puerto");
        close(socket_servidor);
        freeaddrinfo(servinfo);
        return -1;
    }

    if (bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen) != 0)
    {
        log_error(logger, "Error en el bind del puerto");
        return -1;
    }
    listen(socket_servidor, SOMAXCONN);

    // log_info(logger, "Servidor escuchando en %s:%d", ip ? ip : "0.0.0.0", puerto); lo comento ya que molesta
    freeaddrinfo(servinfo);
    return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log *logger)
{
    struct sockaddr_in dir_cliente;
    socklen_t tam_direccion = sizeof(struct sockaddr_in);
    int socket_cliente = accept(socket_servidor, (void *)&dir_cliente, &tam_direccion);
    if (socket_cliente == -1)
    {
        log_error(logger, "Error en accept()");
        return -1;
    }
    // log_info(logger, "Cliente conectado");
    return socket_cliente;
}

int conectar_a_servidor(const char *ip, int puerto, t_log *logger)
{
    struct addrinfo hints, *server_info;
    int err = 0;
    char puerto_str[6];

    snprintf(puerto_str, sizeof(puerto_str), "%d", puerto);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    err = getaddrinfo(ip, puerto_str, &hints, &server_info);
    if (err != 0)
    {
        log_error(logger, "Error en getaddrinfo para conectar");
        return -1;
    }

    int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);
    err = connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);
    if (err == -1)
    {
        log_error(logger, "No se pudo conectar a %s:%d", ip, puerto);
        freeaddrinfo(server_info);
        close(socket_cliente);
        return -1;
    }

    // log_info(logger, "Conectado a %s:%d", ip, puerto);
    freeaddrinfo(server_info);
    return socket_cliente;
}

void enviar_handshake(int socket, op_code codigo)
{
    uint32_t hand = codigo;
    int bytes = send(socket, &hand, sizeof(uint32_t), 0);
    if (bytes != sizeof(uint32_t))
    {
        printf("Fallo al enviar handshake, r=%d", bytes);
    }
}

uint32_t recibir_handshake(int socket)
{
    uint32_t codigo;

    int bytes = recv(socket, &codigo, sizeof(uint32_t), MSG_WAITALL);
    if (bytes != sizeof(uint32_t))
        printf("Fallo al recibir handshake, r=%d\n", bytes);
    return codigo;
}

void terminar_conexion(int socket_cliente)
{
    close(socket_cliente);
}

// Manejo de paquetes

void crear_buffer(t_paquete *paquete)
{
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = 0;
    paquete->buffer->stream = NULL;
}

t_paquete *crear_paquete(op_code codigo_op)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = codigo_op;
    crear_buffer(paquete);
    return paquete;
}

void agregar_a_paquete(t_paquete *paquete, void *valor, uint32_t tamanio)
{
    paquete->buffer->stream = realloc(paquete->buffer->stream,
                                      paquete->buffer->size + tamanio + sizeof(uint32_t));

    memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t),
           valor, tamanio);

    paquete->buffer->size += tamanio + sizeof(uint32_t);
}
void agregar_entero_a_paquete(t_paquete *paquete, int x)
{
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(int));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &x, sizeof(int));
    paquete->buffer->size += sizeof(int);
}

void agregar_uint32_a_paquete(t_paquete *paquete, uint32_t x)
{
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &x, sizeof(uint32_t));
    paquete->buffer->size += sizeof(uint32_t);
}

void agregar_uintptr_a_paquete(t_paquete *paquete, uintptr_t x)
{
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uintptr_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &x, sizeof(uintptr_t));
    paquete->buffer->size += sizeof(uintptr_t);
}

void enviar_paquete(t_paquete *paquete, int socket_cliente)
{
    size_t bytes = paquete->buffer->size + 2 * sizeof(uint32_t);
    void *a_enviar = serializar_paquete(paquete, bytes);
    send(socket_cliente, a_enviar, bytes, 0);
    free(a_enviar);
}

void enviar_paquete_debugg(t_paquete *paquete, int socket_cliente)
{
    // calcula el tamanio a enviar, el size del buffer + sizeuint32 * 2 (size op code + size buff)
    size_t bytes = paquete->buffer->size + 2 * sizeof(uint32_t);

    // Crea un bloque contiguo de memoria con malloc {cod op | size buffer | buffer} que contenga todos los datos listos para enviar :
    void *a_enviar = serializar_paquete(paquete, bytes);

    // Sirve para debug visual: te deja ver la estructura exacta que estás mandando por red (byte a byte).
    // acordate que lo que logea de bytes es el lo que tiene el stream + 12 bytes (3 uint)
    printf("[PAQUETE_DEBUGG] op_code = %u (%s), size = %u\n", paquete->codigo_operacion, opcode_to_string(paquete->codigo_operacion), paquete->buffer->size);
    uint8_t *raw = (uint8_t *)a_enviar;
    printf("[PAQUETE_DEBUGG] Bytes enviados (%zu): ", bytes);
    for (size_t i = 0; i < bytes; i++)
        printf("%02X ", raw[i]);
    printf("\n");

    int enviados = send(socket_cliente, a_enviar, bytes, 0);
    printf("[PAQUETE_DEBUGG] Enviar_paquete -> bytes esperados: %zu, enviados: %d\n", bytes, enviados);

    free(a_enviar);
}

void eliminar_paquete(t_paquete *paquete)
{
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

uint32_t recibir_operacion(int socket_cliente)
{
    uint32_t op_code;
    int bytes = recv(socket_cliente, &op_code, sizeof(uint32_t), MSG_WAITALL);
    if (bytes == sizeof(uint32_t))
    {
        return op_code;
    }
    else
    {
        printf("Fallo al recibir operacion, r=%d\n", bytes);
        close(socket_cliente);
        return 0;
    }
}

void *recibir_buffer(uint32_t *size, int socket_cliente)
{
    void *buffer;

    recv(socket_cliente, size, sizeof(uint32_t), MSG_WAITALL);
    buffer = malloc(*size);
    recv(socket_cliente, buffer, *size, MSG_WAITALL);

    return buffer;
}

void *serializar_paquete(t_paquete *paquete, size_t bytes)
{
    void *magic = malloc(bytes);
    size_t desplazamiento = 0;

    memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
    return magic;
}

char *recibir_mensaje(int socket_cliente)
{
    uint32_t size;
    char *buffer = recibir_buffer(&size, socket_cliente);
    return buffer;
}

void recibir_exactamente(int socket, void *destino, size_t tamanio)
{
    size_t total_recibido = 0;
    while (total_recibido < tamanio)
    {
        ssize_t recibido = recv(socket, destino + total_recibido, tamanio - total_recibido, 0);
        if (recibido <= 0)
        {
            // manejar error o desconexión
            break;
        }
        total_recibido += recibido;
    }
}

const char *opcode_to_string(op_code code)
{
    switch (code)
    {
    // HANDSHAKES
    case HANDSHAKE_MASTER:
        return "HANDSHAKE_MASTER";
    case HANDSHAKE_WORKER:
        return "HANDSHAKE_WORKER";
    case HANDSHAKE_QUERYMASTER:
        return "HANDSHAKE_QUERYMASTER";
    case HANDSHAKE_STORAGE:
        return "HANDSHAKE_STORAGE";

    // Query & Master
    case QUERY_END:
        return "QUERY_END";
    case CREAR_QUERY_A_MASTER:
        return "CREAR_QUERY_A_MASTER";
    case OK:
        return "OK";
    case MENSAJE:
        return "MENSAJE";
    case EXIT_QUERY:
        return "EXIT_QUERY";

    // Master -> Worker
    case ENVIO_QUERY_A_WORKER:
        return "ENVIO_QUERY_A_WORKER";
    case RECIBIR_QUERY:
        return "RECIBIR_QUERY";
    case DESALOJAR_QUERY:
        return "DESALOJAR_QUERY";
    case QUERY_DESCONECTADA:
        return "QUERY_DESCONECTADA";
    case RECIBIR_CONTEXTO:
        return "RECIBIR_CONTEXTO";
    case WORKER_DESCONECTADO:
        return "WORKER_DESCONECTADO";
    case INTERRUPCION_DESDE_MASTER:
        return "INTERRUPCION_DESDE_MASTER";
    case NO_HAY_QUERY:
        return "NO_HAY_QUERY";
    case ENVIO_QUERY_A_WORKER_POR_DESALOJO:
        return "ENVIO_QUERY_A_WORKER_POR_DESALOJO";
    // Worker -> Master
    case INTERRUPCION_DESDE_WORKER:
        return "INTERRUPCION_DESDE_WORKER";

    case PIDO_QUERY_A_MASTER:
        return "PIDO_QUERY_A_MASTER";
    case PIDO_QUERY_A_MASTER2:
        return "PIDO_QUERY_A_MASTER2";
    case DEVOLVER_QUERY_A_MASTER:
        return "DEVOLVER_QUERY_A_MASTER";
    case FINALIZAR_QUERY_A_MASTER:
        return "FINALIZAR_QUERY_A_MASTER";
    case LECTURA_A_MASTER:
        return "LECTURA_A_MASTER";

    // Worker (instrucciones hacia Master/Storage)
    case LECTURA:
        return "LECTURA";
    case ESCRITURA:
        return "ESCRITURA";

    // Worker & Storage (órdenes)
    case CREATE_FILE:
        return "CREATE_FILE";
    case TRUNCATE_FILE:
        return "TRUNCATE_FILE";
    case TAG_FILE:
        return "TAG_FILE";
    case COMMIT_TAG:
        return "COMMIT_TAG";
    case WRITE_BLOCK:
        return "WRITE_BLOCK";
    case READ_BLOCK:
        return "READ_BLOCK";
    case ENVIO_BYTES_BLOQUE:
        return "ENVIO_BYTES_BLOQUE";
    case DELETE_TAG:
        return "DELETE_TAG";

    // Worker & Storage (respuestas/errores)
    case NO_FILE:
        return "NO_FILE";
    case FILE_EXIST:
        return "FILE_EXIST";
    case NO_STORAGE:
        return "NO_STORAGE";
    case BLOCKED_WRITE:
        return "BLOCKED_WRITE";
    case NO_TAG_STORAGE:
        return "NO_TAG_STORAGE";
    case ALL_OK:
        return "ALL_OK";
    case TERMINAR_QUERY_STORAGE:
        return "TERMINAR_QUERY_STORAGE";

    // Test / default
    case TEST:
        return "TEST";
    default:
        return "UNKNOWN_OP_CODE";
    }
}