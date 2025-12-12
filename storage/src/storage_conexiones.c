//requisito para que hints no tire error
#define _POSIX_C_SOURCE 200112L

#include "include/storage.h"
int query_id;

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
    send(socket_cliente,&tam_bloque,sizeof(uint32_t),0);
    recv(socket_cliente,&query_id,sizeof(uint32_t),0);
    log_debug(storage_logger,"Recibo la query con ID %d",query_id);
    t_paquete* paquete_de_worker = malloc(sizeof(t_paquete));
    paquete_de_worker->buffer = malloc(sizeof(t_buffer));
    free(socket_cliente_ptr);

    char buffer[1024];
    int bytes_recibidos;

    (void)buffer;
    (void)bytes_recibidos;

    
    //while ((bytes_recibidos = recv(socket_cliente, buffer, sizeof(buffer) - 1, 0)) > 0) {
     while(1){
        t_operaciones* operacion = malloc(sizeof(t_operaciones));
        recv(socket_cliente, &(paquete_de_worker->codigo_operacion), sizeof(uint32_t), 0);
        recv(socket_cliente, &(paquete_de_worker->buffer->size), sizeof(uint32_t), 0);
        paquete_de_worker->buffer->stream = malloc(paquete_de_worker->buffer->size);
        recv(socket_cliente, paquete_de_worker->buffer->stream, paquete_de_worker->buffer->size, 0);
        
        int retardo_operacion = config_get_int_value(config,"RETARDO_OPERACION")*1000;
        int op_code_storage = paquete_de_worker->codigo_operacion;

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
             
                usleep(retardo_operacion);
                enviar_handshake(socket_cliente,crear_file(operacion->name_file,operacion->tag));
                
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
                
                usleep(retardo_operacion);
                enviar_handshake(socket_cliente,truncado_file(operacion->name_file,operacion->tag,operacion->tamanio));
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
                            
                usleep(retardo_operacion);
                enviar_handshake(socket_cliente,tag_de_file(operacion->name_file,operacion->tag,operacion->file_destino,operacion->tag_destino));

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
                usleep(retardo_operacion);
                enviar_handshake(socket_cliente,commit_tag(operacion->name_file,operacion->tag));
            break;
        }
        case WRITE_BLOCK:{
                int retardo_accesso_bloque = config_get_int_value(config,"RETARDO_ACCESO_BLOQUE");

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
                stream += sizeof operacion->size_tag;

                memcpy(&(operacion->bloque_logico), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                memcpy(&(operacion->size_contenido), stream, sizeof(uint32_t));
                stream += sizeof(uint32_t);

                operacion->contenido = malloc(operacion->contenido);
                memcpy(operacion->contenido, stream, operacion->contenido);

                usleep(retardo_operacion);
                usleep(retardo_accesso_bloque);
                enviar_handshake(socket_cliente,escritura_bloque(operacion->name_file,operacion->tag,operacion->bloque_logico,operacion->contenido));
            break;
        }
        case READ_BLOCK:{
                int retardo_accesso_bloque = config_get_int_value(config,"RETARDO_ACCESO_BLOQUE");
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
                stream += sizeof operacion->size_tag;

                memcpy(&(operacion->bloque_logico), stream, sizeof(uint32_t));

                usleep(retardo_operacion);
                usleep(retardo_accesso_bloque);
                t_paquete* paquete_lectura = crear_paquete(lectura_bloque(operacion->name_file,operacion->tag,operacion->bloque_logico,&(operacion->contenido)));
                log_debug(storage_logger,"%s",operacion->contenido);
                if (operacion->contenido != NULL) {
                    agregar_a_paquete(paquete_lectura,operacion->contenido,strlen(operacion->contenido));
                } else {
                // decidir qué hacer si no hay contenido
                    char* vacio = "";
                    agregar_a_paquete(paquete_lectura, vacio, 1); // solo el '\0'
                }
                enviar_paquete(paquete_lectura,socket_cliente);
                eliminar_paquete(paquete_lectura);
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

                usleep(retardo_operacion);
                //corregir operacion DELTE TAG
                enviar_handshake(socket_cliente,eliminar_tag(operacion->name_file,operacion->tag));
            break; 
        }   
        default:
            log_error(storage_logger,"No se reconoce el codigo de operacion");
            abort();
            break;
        }
        free(operacion);
    }
    free(paquete_de_worker);
    log_info(storage_logger, "Cliente desconectado.");
    close(socket_cliente);
    return NULL;
}
