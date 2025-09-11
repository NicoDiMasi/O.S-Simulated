#include <connections_worker.h>



void conectar_a_master(char *ip, char *puerto){

    int socket_master;


    socket_master = conectar_a_servidor(ip,puerto);
    if(socket_master == -1)
        log_error(logger,"No se logro realizar la conexion con el servidor Master.");
}

int conectar_a_storage(char *ip, char *puerto);
