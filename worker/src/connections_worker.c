#include "connections_worker.h"


void conectar_a_master(char *ip, int puerto){

    int socket_master;


    socket_master = conectar_a_servidor(ip,puerto,logger);
    if(socket_master == -1)
        log_error(logger,"No se logro realizar la conexion con el servidor Master.");
    else
        log_info(logger, "Worker tanto logro conectarse a Master");
    
    size_t bytes;
    int handshake = HANDSHAKE_WORKER;

    bytes = send(socket_master, &handshake, sizeof(int32_t), 0);
    if (bytes <= 0) 
        log_error(logger, "Fallo el envío del handshake");
    handshake = HANDSHAKE_MASTER;
    bytes = recv(socket_master, &handshake, sizeof(int32_t), 0);
    if (bytes > 0) 
        log_info(logger, "Se recibio el saludo de Master");
    
    while (1) {
    }
    close(socket_master);
    
}

void conectar_a_storage(char *ip, int puerto){

    int socket_storage;


    socket_storage = conectar_a_servidor(ip,puerto,logger);
    if(socket_storage == -1)
        log_error(logger,"No se logro realizar la conexion con el servidor Storage.");
    else
        log_info(logger, "Worker tanto logro conectarse a Storage");
    
    size_t bytes;
    int handshake = HANDSHAKE_WORKER;

    bytes = send(socket_storage, &handshake, sizeof(int32_t), 0);
    if (bytes <= 0) 
        log_error(logger, "Fallo el envío del handshake");
    handshake = HANDSHAKE_STORAGE;
    bytes = recv(socket_storage, &handshake, sizeof(int32_t), 0);
    if (bytes > 0) 
        log_info(logger, "Se recibio el saludo de Storage");
    
    while (1) {
    }
    close(socket_storage);
    
}
