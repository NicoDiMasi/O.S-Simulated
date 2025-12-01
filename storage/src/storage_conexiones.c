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
    int worker_id;
    int socket_cliente = *(int*)socket_cliente_ptr;
    send(socket_cliente,&tam_bloque,sizeof(uint32_t),0);
    recv(socket_cliente,&worker_id,sizeof(uint32_t),0);
    log_debug(storage_logger,"Recibo la query con ID %d",worker_id);
    t_paquete* paquete_de_worker = malloc(sizeof(t_paquete));
    paquete_de_worker->buffer = malloc(sizeof(t_buffer));
    free(socket_cliente_ptr);

    char buffer[1024];
    int bytes_recibidos;

    (void)buffer;
    (void)bytes_recibidos;

    
    //while ((bytes_recibidos = recv(socket_cliente, buffer, sizeof(buffer) - 1, 0)) > 0) {
     while(1){

        recv(socket_cliente, &(paquete_de_worker->codigo_operacion), sizeof(uint32_t), 0);
        recv(socket_cliente, &(paquete_de_worker->buffer->size), sizeof(uint32_t), 0);
        paquete_de_worker->buffer->stream = malloc(paquete_de_worker->buffer->size);
        recv(socket_cliente, paquete_de_worker->buffer->stream, paquete_de_worker->buffer->size, 0);

        int op_code_storage = paquete_de_worker->codigo_operacion;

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
                
                enviar_handshake(socket_cliente,NO_FILE);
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
            //log_error(storage_logger,"No se reconoce el codigo de operacion");
            break;
        }
    }
    free(paquete_de_worker);
    log_info(storage_logger, "Cliente desconectado.");
    close(socket_cliente);
    return NULL;
}
