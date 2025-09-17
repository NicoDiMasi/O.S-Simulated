#include "query_interpreter.h"






void query_interpreter(){


    int erratas;

    instrucciones inst;

    // if(EJECUTAR_QUERY == recibir_operacion(socket_master)){

    //     erratas = recv(socket_master, &inst.query_number, sizeof(int), MSG_WAITALL);
    //     if(erratas <= 0)
    //         log_error(logger,"Error en el recibimiento de query");
    // }

    //log_info(logger,"Abrir archivo con path: %s/%d.query", pathQuerys, inst.query_number);

    log_info(logger,"abrir archivo con path: /home/utnso/TPS/tp-2025-2c-Kernelitos/worker/query_mock.txt");
    leer_archivo(&inst/*, path*/);

}


void leer_archivo(instrucciones *inst){

    switch (inst->tipo_inst) {
    case CREATE:


        break;
    case TRUNCATE:
        break;
    case WRITE:
        break;
    case READ:
        break;
    case TAG:
        break;
    case COMMIT:
        break;
    case FLUSH:
        break;
    case DELETE:
        break;
    case END:
        break;
    default:
        break;
}
}