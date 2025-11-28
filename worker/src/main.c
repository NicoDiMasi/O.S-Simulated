#include "worker.h"
#include "utils.h"
#include "query_interpreter.h"

t_log* logger;
uint32_t Worker_ID;
worker_config *config_global;
query_t *query = NULL;
int socket_master;
int socket_storage;
uint32_t tam_bloque;

uint8_t* espacio_memoria;
uint32_t tam_pagina;
uint32_t cant_marcos;
t_dictionary* map_tabla_paginas;

//array dinamico ya que el tam_pagina y tam_memoria puede cambiar
bool* marcos_ocupados; 

int main(int argc, char* argv[]) {
    //t_query_path* query_path = malloc(sizeof(t_query_path));
    logger = log_create("worker_log.log", "LOGGER", 1, LOG_LEVEL_DEBUG);

    if(argc != 2){
        log_error(logger, "Parametros insuficientes. (Uso: ./bin/worker <ID>)");
        return 0;
    }
    
    config_global = malloc(sizeof(worker_config));
    char* endptr;

    Worker_ID = (uint32_t) strtol(argv[1], &endptr, 10);
    log_info(logger, "Worker iniciado (ID: %d)", Worker_ID);
    

    //inicializar_worker(argv[1]);
    inicializar_worker("worker.config");

    query_interpreter();

    log_destroy(logger);
    destruir_config(config_global);
    free(espacio_memoria);
    free(marcos_ocupados);

    close(socket_master);
    close(socket_storage);



    //entorno de preuba de memoria
    // cargar_configuracion_worker("worker.config");
    // iniciar_memoria(1024);
    // acceso_memoria("file", "tag", 1, ESCRITURA, 0, "H");
    // acceso_memoria("file", "tag", 1, LECTURA, 6, "");
    // acceso_memoria("file", "tag", 2, ESCRITURA, 0, "A");
    // acceso_memoria("file", "tag", 1, LECTURA, 6, "");
    // destruir_memoria();


    return 0;
}

