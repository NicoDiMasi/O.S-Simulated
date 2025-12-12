#include <include/storage.h>

t_log *storageDebugger_logger;
t_log *storage_logger;
t_config *config;
t_config* superblock_config;
char* directorio_raiz;

// Semaforos
t_dictionary* diccionario_mutex_tags;

int main(int argc, char* argv[]) {
    

    //Loggers
    storage_logger = log_create("storage.log", "STORAGE_LOGGER", true, LOG_LEVEL_DEBUG);
    storageDebugger_logger = log_create("storage_debug.log", "STORAGE_LOGGER", true, LOG_LEVEL_DEBUG);

     if(argc != 2)
        log_error(storage_logger,"parametros erroneos.ingresar unicamente .CONFIG");
    // Inicializo los semaforos
    diccionario_mutex_tags = dictionary_create();

    //Config
    char *config_name = argv[1];
    char config_path[PATH_MAX];

    snprintf(config_path,PATH_MAX,"configs/%s",config_name);

    config = config_create(config_path);
    if(config == NULL){
        log_error(storage_logger,"El archivo de configuracion no fue creado exitosamente.");
        exit(EXIT_FAILURE);
    }
    directorio_raiz = config_get_string_value(config,"PUNTO_MONTAJE");


    //Estructuras
    char* fresh_start = config_get_string_value(config, "FRESH_START");
    superblock_config = config_create(concatenate(directorio_raiz, "/superblock.config"));
    if(strcmp(fresh_start, "TRUE") == 0){
        borrar_estructuras(directorio_raiz);
        log_debug(storage_logger,"FRESH_START = TRUE, se borran las estructuras anteriores");
        inicializar_estructuras(directorio_raiz);
        crear_initial_file();
    } else{
        inicializar_estructuras(directorio_raiz);
    }



    char* puertoEscucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    
    int socket_servidor = iniciar_servidor_storage(puertoEscucha);
    log_info(storage_logger,"Servidor escuchando en puerto %s", puertoEscucha);
    // espero a que lleguen mensajes de worker
    // crear_file("prueba", "tag_1_0_0");
    // truncado_file("prueba", "tag_1_0_0", 129);
    // escritura_bloque("prueba", "tag_1_0_0", "000001", "HOLA MUNDO");
    // escritura_bloque("prueba", "tag_1_0_0", "000001", "CHAO");
    // tag_de_file("prueba","tag_1_0_0","felipe","tag_2_0_0");
    // escritura_bloque("prueba", "tag_1_0_0", "000001", "1024");
    while (1) {
        int cliente_fd = esperar_worker(socket_servidor);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        if(recibir_handshake(cliente_fd) == HANDSHAKE_WORKER){
        log_info(storage_logger,"Se recibio el saludo del cliente WORKER");
        }
        enviar_handshake(cliente_fd,HANDSHAKE_STORAGE);

        pthread_t thread;
        pthread_create(&thread, NULL, manejar_worker, fd_ptr);
        pthread_detach(thread);
    }

    //libero todo cuando termino
    storage_destroy(config,storage_logger,storage_logger);
    return 0;
}

void crear_initial_file(void){
    crear_file("initial_file", "BASE");
    truncado_initial_file();
}