#include "worker.h"
#include "utils.h"
#include "query_interpreter.h"


//globales
t_log* logger;
int Worker_ID;
worker_config *config_global;
int socket_master;
int socket_storage;
int query_id;


int main(int argc, char* argv[]) {
    t_query_path* query_path;
    logger = log_create("worker_log.log", "LOGGER", 1, LOG_LEVEL_INFO);

    if(argc != 2){
        log_error(logger, "Parametros insuficientes.");
        return 0;
    }
    
    config_global = malloc(sizeof(worker_config));
    char* endptr;
    Worker_ID = (int) strtol(argv[1], &endptr, 10);
    log_info(logger, "Worker iniciado (ID: %d)", Worker_ID);

    //Inicializo config y conexiones
    inicializar_worker();

    obtener_query(query_path);
    query_id = query_path->query_id;
    query_interpreter(query_path->query);



    log_destroy(logger);
    destruir_config(config_global);
    close(socket_master);
    close(socket_storage);

    return 0;
}
