//requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include "include/storage.h"

int iniciar_servidor_storage(char *puerto_escucha) {
   int socket_servidor = iniciar_servidor(atoi(puerto_escucha), storage_logger);
    if (socket_servidor != -1){
        log_info(storage_logger,"Servidor escuchando en puerto %d", atoi(puerto_escucha));
        return socket_servidor;
    }
    else{
        log_error(storage_logger,"No se pudo levantar el servidor");
    }

    return EXIT_SUCCESS;
}

int esperar_worker(int socket_servidor) {
    int socket_cliente = esperar_cliente(socket_servidor,storage_logger);
    log_info(storage_logger,"Cliente conectado");
    return socket_cliente;
}

void* manejar_worker(void* socket_cliente_ptr) {
    int socket_cliente = *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);

    char buffer[1024];
    int bytes_recibidos;

    if(recibir_handshake(socket_cliente) == HANDSHAKE_WORKER){
        log_info(storage_logger,"Se recibio el saludo del cliente WORKER");
        }
        enviar_handshake(socket_cliente,HANDSHAKE_STORAGE);

    while ((bytes_recibidos = recv(socket_cliente, buffer, sizeof(buffer) - 1, 0)) > 0) {
        
        int op_code_storage = recibir_handshake(socket_cliente);

        switch (op_code_storage)
        {
        case CREATE_FILE:
                enviar_handshake(socket_cliente,ALL_OK);
            break;
        case TRUNCATE_FILE:
                
                enviar_handshake(socket_cliente,ALL_OK);
            break;
        case TAG_FILE:
                
                enviar_handshake(socket_cliente,ALL_OK);
            break;
        case COMMIT_TAG:
                
                enviar_handshake(socket_cliente,ALL_OK);
            break;
        case WRITE_BLOCK:
                
                enviar_handshake(socket_cliente,ALL_OK);
            break;
        case READ_BLOCK:
                
                enviar_handshake(socket_cliente,ALL_OK);
            break;
        case DELETE_TAG:
                
                enviar_handshake(socket_cliente,ALL_OK);
            break;    
        default:
            log_error(storage_logger,"No se reconoce el codigo de operacion");
            break;
        }
    }

    log_info(storage_logger, "Cliente desconectado.");
    close(socket_cliente);
    return NULL;
}
