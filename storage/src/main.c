#include <storage.h>

t_log *storageDebugger_logger;
t_log *storage_logger;
t_config *config;

int main(int argc, char* argv[]) {
    
    //inicializo los loggers
    storage_logger = log_create("storage.log", "STORAGE_LOGGER", true, LOG_LEVEL_INFO);
    storageDebugger_logger = log_create("storage_debug.log", "STORAGE_LOGGER", false, LOG_LEVEL_DEBUG);
    //inicializo el config
    config = config_create("storage.config");
    if(config == NULL){
        log_error(storage_logger,"El archivo de configuracion no fue creado exitosamente.");
        exit(EXIT_FAILURE);
    }
    //Inicializo estructuras
    char* directorio_raiz = config_get_string_value(config,"PUNTO_MONTAJE");
    inicializar_estructuras(directorio_raiz,storage_logger);


     char* puertoEscucha = config_get_string_value(config, "PUERTO_ESCUCHA");
   //pongo a escuchar al servidor
    int socket_servidor = iniciar_servidor_storage(puertoEscucha,storage_logger);
    log_info(storage_logger,"Servidor escuchando en puerto %d", puertoEscucha);
    //espero a que lleguen mensajes de worker
     while (1) {
        int cliente_fd = esperar_worker(socket_servidor,storage_logger);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;

        pthread_t thread;
        pthread_create(&thread, NULL, manejar_worker, fd_ptr);
        pthread_detach(thread);
    }

    //libero todo cuando termino
    free(puertoEscucha);
    storage_destroy(config,storage_logger,storage_logger);
    return 0;
}



