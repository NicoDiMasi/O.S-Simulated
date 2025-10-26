#include "worker.h"
#include "utils.h"
#include "query_interpreter.h"


//globales
t_log* logger;
uint32_t Worker_ID;
worker_config *config_global;
int socket_master;
int socket_storage;
int query_id = 0;
void* espacio_memoria;

int main(int argc, char* argv[]) {
    t_query_path* query_path = malloc(sizeof(t_query_path));
    logger = log_create("worker_log.log", "LOGGER", 1, LOG_LEVEL_INFO);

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

    //espero a que master mande un query (con su path y id)
    //obtener_query(&query_path);
    //query_id = query_path->query_id;

    //armo la ruta absoluta con el directorio de queries y el path recibido
    
    //char* ruta_absoluta = concatenate(config_global->path_queries,"/");
    //ruta_absoluta = concatenate(ruta_absoluta,query_path->query);

    //linea para probar la funcion sacar cuando funcione comunicacion master_worker

    
    char* ruta_absoluta = "query_mock.txt";
    printf("%s",ruta_absoluta);

    //query_interpreter(ruta_absoluta,0);


    //free(ruta_absoluta);
    log_destroy(logger);
    destruir_config(config_global);
    close(socket_master);
    close(socket_storage);

    return 0;
}


char* concatenate(const char* str1, const char* str2) {
    char* result = malloc(strlen(str1) + strlen(str2) + 1);
    if (result == NULL) {
        log_error(logger,"Error al crear la cadena concatenada");
        return NULL;
    }
    strcpy(result, str1);
    strcat(result, str2);
    return result;
}
