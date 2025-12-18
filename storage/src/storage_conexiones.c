//requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include "include/storage.h"
uint32_t query_id;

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

void* manejar_worker(int socket_cliente) {
    

    log_debug(storage_logger, "socket = %d", socket_cliente);

    send(socket_cliente, &tam_bloque, sizeof(uint32_t), 0);

    while(socket_cliente != -1){
        escuchar_operacion(socket_cliente);
        log_debug(storage_logger, "ENTRE");
    }

    log_warning(storage_logger, "Cliente desconectado.");
    close(socket_cliente);
    return NULL;
}

void escuchar_operacion(int socket_cliente){
    int query_id;
    recv(socket_cliente, &query_id, sizeof(uint32_t), MSG_WAITALL);
    log_debug(storage_logger, "Recibo la query con ID %d", query_id);

    int retardo_operacion = config_get_int_value(config,"RETARDO_OPERACION")*1000;
    
     while(1){
        t_paquete* paquete_de_worker = malloc(sizeof(t_paquete));
        paquete_de_worker->buffer = malloc(sizeof(t_buffer));
        char buffer[1024];
        int bytes_recibidos;

        (void)buffer;
        (void)bytes_recibidos;
        t_operaciones* operacion = malloc(sizeof(t_operaciones));
        paquete_de_worker->codigo_operacion = recibir_operacion(socket_cliente);
        log_debug(storage_logger, "opcode = %s", opcode_to_string(paquete_de_worker->codigo_operacion));
        recv(socket_cliente, &(paquete_de_worker->buffer->size), sizeof(uint32_t), MSG_WAITALL);
        paquete_de_worker->buffer->stream = malloc(paquete_de_worker->buffer->size);
        recv(socket_cliente, paquete_de_worker->buffer->stream, paquete_de_worker->buffer->size, MSG_WAITALL);

        uint32_t op_code_storage = paquete_de_worker->codigo_operacion;

        switch (op_code_storage)
        {
        case CREATE_FILE:{ 
                void *stream = paquete_de_worker->buffer->stream;

                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file);
                memcpy(operacion->name_file, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag);
                memcpy(operacion->tag, stream, operacion->size_tag);
             
                dormir_microsegundos(retardo_operacion);
                int op_code = crear_file(operacion->name_file,operacion->tag);
                log_debug(storage_logger, "op code crear = %d", op_code);
                enviar_handshake(socket_cliente, op_code);

                if(strcmp(operacion->name_file, "initial_file")){
                    log_info(storage_logger,"##%d - File Creado %s:%s", query_id, operacion->name_file,operacion->tag);
                }

            break;
        }
        case TRUNCATE_FILE:{
                void *stream = paquete_de_worker->buffer->stream;
                
                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file);
                memcpy(operacion->name_file, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag);
                memcpy(operacion->tag, stream, operacion->size_tag);
                stream += operacion->size_tag;

                memcpy(&(operacion->tamanio), stream, sizeof(uint32_t));
                
                dormir_microsegundos(retardo_operacion);
                enviar_handshake(socket_cliente,truncado_file(operacion->name_file,operacion->tag,operacion->tamanio, query_id));
            break;
        }
        case TAG_FILE:{
                void *stream = paquete_de_worker->buffer->stream;
                
                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file);
                memcpy(operacion->name_file, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag);
                memcpy(operacion->tag, stream, operacion->size_tag);
                stream += operacion->size_tag;

                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->file_destino = malloc(operacion->size_file);
                memcpy(operacion->file_destino, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag_destino = malloc(operacion->size_tag);
                memcpy(operacion->tag_destino, stream, operacion->size_tag);
                            
                dormir_microsegundos(retardo_operacion);
                enviar_handshake(socket_cliente,tag_de_file(operacion->name_file,operacion->tag,operacion->file_destino,operacion->tag_destino));

                log_info(storage_logger, "##%d - Tag creado %s:%s", query_id, operacion->file_destino, operacion->tag_destino);

            break;
        }
        case COMMIT_TAG:{
                void *stream = paquete_de_worker->buffer->stream;

                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file);
                memcpy(operacion->name_file, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag);
                memcpy(operacion->tag, stream, operacion->size_tag);
                
                //hay que crear la funcion commit :/
                dormir_microsegundos(retardo_operacion);
                enviar_handshake(socket_cliente,commit_tag(operacion->name_file,operacion->tag, query_id));
            break;
        }
        case WRITE_BLOCK:{
                int retardo_accesso_bloque = (config_get_int_value(config,"RETARDO_ACCESO_BLOQUE"))*1000;

                void *stream = paquete_de_worker->buffer->stream;
                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file + 1);
                memcpy(operacion->name_file, stream, operacion->size_file);
                operacion->name_file[operacion->size_file] = '\0';
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag + 1);
                memcpy(operacion->tag, stream, operacion->size_tag);
                operacion->tag[operacion->size_tag] = '\0';
                stream += operacion->size_tag;

                memcpy(&(operacion->bloque_logico), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                memcpy(&(operacion->size_contenido), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->contenido = malloc(operacion->size_contenido);
                memcpy(operacion->contenido, stream, operacion->size_contenido);
                stream += operacion->size_contenido;

                dormir_microsegundos(retardo_operacion);
                dormir_microsegundos(retardo_accesso_bloque);
                

                enviar_handshake(socket_cliente,escritura_bloque(operacion->name_file,operacion->tag,operacion->bloque_logico,operacion->contenido, query_id));
            break;
        }
        case READ_BLOCK:{
                int retardo_accesso_bloque = (config_get_int_value(config,"RETARDO_ACCESO_BLOQUE")) * 1000;
                void *stream = paquete_de_worker->buffer->stream;

                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file);
                memcpy(operacion->name_file, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag);
                memcpy(operacion->tag, stream, operacion->size_tag);
                stream += operacion->size_tag;

                memcpy(&(operacion->bloque_logico), stream, sizeof(uint32_t));

                dormir_microsegundos(retardo_operacion);
                dormir_microsegundos(retardo_accesso_bloque);

                u_int32_t opcode = lectura_bloque(operacion->name_file, operacion->tag, operacion->bloque_logico, &(operacion->contenido));

                if(opcode == ALL_OK){
                    t_paquete* paquete_lectura = crear_paquete(opcode);
                    agregar_a_paquete(paquete_lectura,operacion->contenido, (uint32_t) config_get_int_value(superblock_config, "BLOCK_SIZE"));
                    log_debug(storage_logger, "CONTENIDO = %s", operacion->contenido);
                    enviar_paquete(paquete_lectura, socket_cliente);
                    eliminar_paquete(paquete_lectura);
                } else{
                    enviar_handshake(socket_cliente, opcode);
                }

                log_info(storage_logger,"##%d - Bloque Lógico Leído %s:%s - Número de Bloque: %06d", query_id, operacion->name_file, operacion->tag, operacion->bloque_logico);
            break;
        }
        case DELETE_TAG:{
                void *stream = paquete_de_worker->buffer->stream;

                memcpy(&(operacion->size_file), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->name_file = malloc(operacion->size_file);
                memcpy(operacion->name_file, stream, operacion->size_file);
                stream += operacion->size_file;

                memcpy(&(operacion->size_tag), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->tag = malloc(operacion->size_tag);
                memcpy(operacion->tag, stream, operacion->size_tag);

                dormir_microsegundos(retardo_operacion);
                //corregir operacion DELTE TAG
                enviar_handshake(socket_cliente, eliminar_tag(operacion->name_file,operacion->tag, query_id));
            break; 
        }
        case TERMINAR_QUERY_STORAGE:{
            log_debug(storage_logger,"se termino la query en ejecucion");
            free(operacion);
            free(paquete_de_worker->buffer->stream);
            free(paquete_de_worker->buffer);
            free(paquete_de_worker);
            enviar_handshake(socket_cliente, ALL_OK);
            return;
            break;
        } 
        default:
            log_error(storage_logger,"No se reconoce el codigo de operacion");
            abort();
            break;
        }
        free(operacion);
    }
}