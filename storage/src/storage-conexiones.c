//requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include <storage-conexiones.h>



int iniciar_servidor_storage(char *puerto_escucha,t_log *logger) {
   int socket_servidor = iniciar_servidor(puerto_escucha,logger);
    if (socket_servidor != -1){
        log_info(logger,"Servidor escuchando en puerto %d", puerto_escucha);
        return socket_servidor;
    }
    else{
        log_error(logger,"No se pudo levantar el servido");
    }
}

int esperar_worker(int socket_servidor, t_log *logger) {
    int socket_cliente = esperar_cliente(socket_servidor,logger);
    log_info(logger,"Cliente conectado");
    return socket_cliente;
}

void* manejar_worker(void* socket_cliente_ptr,t_log *logger) {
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
