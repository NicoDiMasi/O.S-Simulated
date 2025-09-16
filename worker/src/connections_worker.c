#include "connections_worker.h"


void conectar_a_master(char *ip, int puerto){

    socket_master = conectar_a_servidor(ip,puerto,logger);
    if(socket_master == -1)
        log_error(logger,"No se logro realizar la conexion con el servidor Master.");  
    else
        log_info(logger, "Worker (ID: %d) logro conectarse al servidor Master.", Worker_ID);
    size_t bytes;

    // int32_t handshake = HANDSHAKE_WORKER;
    // bytes = send(socket_master, &handshake, sizeof(int32_t), 0);
    // if (bytes <= 0) 
    //     log_error(logger, "Fallo el envío del handshake.");

    // handshake = HANDSHAKE_MASTER;
    // bytes = recv(socket_master, &handshake, sizeof(int32_t), 0);
    // if (bytes > 0) 
    //     log_info(logger, "Se recibio el saludo de Master.");
    
    enviar_handshake(socket_master,HANDSHAKE_WORKER);
    
    if(recibir_handshake(socket_master) == HANDSHAKE_MASTER){
        log_info(logger,"Se recibio el saludo del servidor Master");
    }

    while (1) {
    }
    
    
}

void conectar_a_storage(char *ip, int puerto){

    int socket_storage;


    socket_storage = conectar_a_servidor(ip,puerto,logger);
    if(socket_storage == -1)
        log_error(logger,"No se logro realizar la conexion con el servidor Storage.");
    else
        log_info(logger, "Worker (ID: %d) logro conectarse al servidor Master.", Worker_ID);
    size_t bytes;

    int32_t handshake = HANDSHAKE_WORKER;
    bytes = send(socket_storage, &handshake, sizeof(int32_t), 0);
    if (bytes <= 0) 
        log_error(logger, "Fallo el envío del handshake");

    handshake = HANDSHAKE_STORAGE;
    bytes = recv(socket_storage, &handshake, sizeof(int32_t), 0);
    if (bytes > 0) 
        log_info(logger, "Se recibio el saludo de Storage.");
    
    while (1) {
    }
    close(socket_storage);
    
}
