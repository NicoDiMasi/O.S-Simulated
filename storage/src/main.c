#include <include/storage.h>

t_log *storageDebugger_logger;
t_log *storage_logger;
t_config *config;
t_config* superblock_config;

int main(int argc, char* argv[]) {
    
    //inicializo los loggers
    storage_logger = log_create("storage.log", "STORAGE_LOGGER", true, LOG_LEVEL_DEBUG);
    storageDebugger_logger = log_create("storage_debug.log", "STORAGE_LOGGER", true, LOG_LEVEL_DEBUG);
    //inicializo el config
    config = config_create("storage.config");
    char* directorio_raiz = config_get_string_value(config,"PUNTO_MONTAJE");
    char* ruta_superblock = concatenate(directorio_raiz, "/superblock.config");
    superblock_config = config_create(ruta_superblock);
    free(ruta_superblock);
    if(config == NULL){
        log_error(storage_logger,"El archivo de configuracion no fue creado exitosamente.");
        exit(EXIT_FAILURE);
    }
    // Inicializo estructuras
    // char* fresh_start = config_get_string_value(config, "FRESH_START");
    // if(strcmp(fresh_start, "TRUE") == 0){
    //     borrar_estructuras(directorio_raiz);
    //     log_debug(storage_logger,"FRESH_START = TRUE, se borran las estructuras anteriores");
    // }
    // inicializar_estructuras(directorio_raiz);

    // free(fresh_start);

     char* puertoEscucha = config_get_string_value(config, "PUERTO_ESCUCHA");
   //pongo a escuchar al servidor
    int socket_servidor = iniciar_servidor_storage(puertoEscucha);
    log_info(storage_logger,"Servidor escuchando en puerto %s", puertoEscucha);
    //espero a que lleguen mensajes de worker
     while (1) {
        int cliente_fd = esperar_worker(socket_servidor);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        if(recibir_handshake(cliente_fd) == HANDSHAKE_WORKER){
        log_info(storage_logger,"Se recibio el saludo del cliente WORKER");
        }
        enviar_handshake(cliente_fd,HANDSHAKE_STORAGE);

         while (1) {
        }
    
        pthread_t thread;
        pthread_create(&thread, NULL, manejar_worker, fd_ptr);
        pthread_detach(thread);
    }

    //libero todo cuando termino
    free(puertoEscucha);
    storage_destroy(config,storage_logger,storage_logger);
    return 0;
}



