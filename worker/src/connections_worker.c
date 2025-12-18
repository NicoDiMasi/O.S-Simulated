#include "connections_worker.h"


void conectar_a_master(char *ip, int puerto){

    socket_master = conectar_a_servidor(ip,puerto,logger);
    if(socket_master == -1){
        log_error(logger,"No se logro realizar la conexion con el servidor Master.");
        exit(EXIT_FAILURE);
    } 
    
    
    enviar_handshake(socket_master,HANDSHAKE_WORKER);
    

    if(recibir_handshake(socket_master) == HANDSHAKE_MASTER){
        log_info(logger, "Worker (ID: %d) logro conectarse al servidor Master.", Worker_ID);
        int bytes;
        bytes = send(socket_master, &Worker_ID, sizeof(uint32_t), 0);
        if(bytes <=0){
            log_error(logger,"No se envio el Worker-ID correctamente");
        }
    }

    return;
    
}

void conectar_a_storage(char *ip, int puerto){

    socket_storage = conectar_a_servidor(ip,puerto,logger);
    if(socket_storage == -1){
        log_error(logger,"No se logro realizar la conexion con el servidor Storage.");
        exit(EXIT_FAILURE);
    }

    enviar_handshake(socket_storage,HANDSHAKE_WORKER);
    log_debug(logger, "id = %d", Worker_ID);
    send(socket_storage, &Worker_ID, sizeof(uint32_t), 0);

    op_code op_code = recibir_handshake(socket_storage);
    if(op_code == HANDSHAKE_STORAGE){
        log_info(logger, "Worker (ID: %d) logro conectarse al servidor Storage.", Worker_ID);
        recv(socket_storage,&tam_bloque,sizeof(uint32_t),MSG_WAITALL);
        log_info(logger,"Se recibe el tamanio del bloque a utilizar: %d",tam_bloque);
    }   
    
}



// void obtener_query(query_t **query_path){
//     t_paquete* paquete_del_query = malloc(sizeof(t_paquete));
//     paquete_del_query->buffer = malloc(sizeof(t_buffer));
    
//     enviar_handshake(socket_master, ENVIAR_PATH);
   
//     recibir_exactamente(socket_master, &(paquete_del_query->codigo_operacion), sizeof(uint8_t));
//     recibir_exactamente(socket_master, &(paquete_del_query->buffer->size), sizeof(uint32_t));
//     paquete_del_query->buffer->stream = malloc(paquete_del_query->buffer->size);
//     recibir_exactamente(socket_master, paquete_del_query->buffer->stream, paquete_del_query->buffer->size);

//     if(paquete_del_query->codigo_operacion == RECIBIR_PATH){
//         //importante despues liberar query y paquete_del_query
//         *query_path = query_path_deserializar(paquete_del_query->buffer); 
//     }
// }


// query_t* query_path_deserializar(t_buffer* buffer){
//     query_t* query_path = malloc(sizeof(query_t));

//     void* stream = buffer -> stream;
//     memcpy(&(query_path->query_length), stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);
//     query_path->query = malloc(query_path->query_length);
//     memcpy(query_path->query, stream, query_path->query_length);
//     stream += (query_path->query_length);
//     memcpy(&(query_path->query_id),stream,sizeof(uint32_t));
//     return query_path;
// }
