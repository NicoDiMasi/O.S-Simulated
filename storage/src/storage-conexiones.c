//requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include <storage-conexiones.h>


// Envia el handshake inicial e imprime los loggers
static void __handshake_iniciales(char* modulo, int clienteAceptado)
{
    stream_send_empty_buffer(clienteAceptado, HANDSHAKE_ok_continue);
}

int iniciar_servidor_storage(char *puerto_escucha,t_log *logger) {
    int socket_servidor;
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    char puerto_str[6];
    sprintf(puerto_str, "%s", puerto_escucha);

    getaddrinfo(NULL, puerto_str, &hints, &servinfo);

    socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    listen(socket_servidor, BACKLOG);

    freeaddrinfo(servinfo);
    log_trace(logger, "Listo para escuchar a mi cliente");

    return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log *logger) {
    int socket_cliente = accept(socket_servidor, NULL, NULL);
    log_info(logger, "Se conectó un cliente!");
    return socket_cliente;
}

void* manejar_cliente(void* socket_cliente_ptr,t_log *logger) {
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
