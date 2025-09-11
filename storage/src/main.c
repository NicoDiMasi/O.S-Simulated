#include <storage.h>

t_log *storageDebugger_logger;
t_log *storage_logger;
t_storage_config *config;

int main(int argc, char* argv[]) {
    saludar("storage");
    //inicializo los loggers
    storage_logger = log_create("storage.log", "STORAGE_LOGGER", true, LOG_LEVEL_INFO);
    storageDebugger_logger = log_create("storage_debug.log", "STORAGE_LOGGER", false, LOG_LEVEL_DEBUG);
    //inicializo el config
    config = storage_config_create("/home/utnso/tp-2025-2c-Kernelitos/storage/storage.config",storageDebugger_logger);
    char *puertoEscucha = storage_config_get_puerto_escucha(config);

   //pongo a escuchar al servidor
    int socket_servidor = iniciar_servidor_storage(puertoEscucha,storage_logger);
    log_info(storage_logger,"Servidor escuchando en puerto %d", puertoEscucha);
    //espero a que lleguen mensajes de worker
     while (1) {
        int cliente_fd = esperar_cliente(socket_servidor,storage_logger);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;

        pthread_t thread;
        pthread_create(&thread, NULL, manejar_cliente, fd_ptr);
        pthread_detach(thread);
    }

    //libero todo cuando termino
    free(puertoEscucha);
    storage_destroy(config,storage_logger,storage_logger);
    return 0;
}

static void __config_destroyer(void *moduleConfig)
{
    t_storage_config *storageConfigTemp = (t_storage_config *) moduleConfig;
    storage_config_destroy(storageConfigTemp);

    return;
}

void storage_destroy(t_storage_config *storageConfig, t_log *storageLogger, t_log *storageDebugging_Logger)
{
    module_destroy((void *) storageConfig, __config_destroyer, storageLogger, storageDebugging_Logger);

    return;
}