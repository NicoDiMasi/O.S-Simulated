#include "connections_worker.h"


void conectar_a_master(char *ip, int puerto){

    socket_master = conectar_a_servidor(ip,puerto,logger);
    if(socket_master == -1){
        log_error(logger,"No se logro realizar la conexion con el servidor Master.");
        exit(EXIT_FAILURE);
    }  
    else
        log_info(logger, "Worker (ID: %d) logro conectarse al servidor Master.", Worker_ID);
    
    
    enviar_handshake(socket_master,HANDSHAKE_WORKER);
    

    if(recibir_handshake(socket_master) == HANDSHAKE_MASTER){
        log_info(logger,"Se recibio el saludo del servidor Master");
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
    if(recibir_handshake(socket_storage)==HANDSHAKE_STORAGE){
        log_info(logger, "Worker (ID: %d) logro conectarse al servidor Storage.", Worker_ID);
    }   
    
}


// void obtener_query(t_query_path* query_path){
//     int size;
//     enviar_handshake(socket_master,ENVIAR_PATH);
//     if(recibir_handshake(socket_master)== RECIBIR_PATH){
//         t_buffer* buffer = recibir_buffer(&size, socket_master);
//         query_path = query_path_deserializar(buffer);
//     }
//     return;
// }

void obtener_query(t_query_path **query_path){
    t_paquete* paquete_del_query = malloc(sizeof(t_paquete));
    paquete_del_query->buffer = malloc(sizeof(t_buffer));
    
    enviar_handshake(socket_master, ENVIAR_PATH);
   
    recibir_exactamente(socket_master, &(paquete_del_query->codigo_operacion), sizeof(uint8_t));
    recibir_exactamente(socket_master, &(paquete_del_query->buffer->size), sizeof(uint32_t));
    paquete_del_query->buffer->stream = malloc(paquete_del_query->buffer->size);
    recibir_exactamente(socket_master, paquete_del_query->buffer->stream, paquete_del_query->buffer->size);

    if(paquete_del_query->codigo_operacion == RECIBIR_PATH){
        //importante despues liberar query y paquete_del_query
        *query_path = query_path_deserializar(paquete_del_query->buffer); 
        log_info(logger, "## Query %u: Se recibe la Query. El path de operaciones es: %s",(*query_path)->query_id,(*query_path)->query);
    }
}


t_query_path* query_path_deserializar(t_buffer* buffer){
    t_query_path* query_path = malloc(sizeof(t_query_path));

    void* stream = buffer -> stream;
    memcpy(&(query_path->query_length), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    query_path->query = malloc(query_path->query_length);
    memcpy(query_path->query, stream, query_path->query_length);
    stream += (query_path->query_length);
    memcpy(&(query_path->query_id),stream,sizeof(uint32_t));
    return query_path;
}
