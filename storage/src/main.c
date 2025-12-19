#include <include/storage.h>

t_log *storage_logger;
t_config *config;
t_config* superblock_config;
char* directorio_raiz;
int contador_workers = 0;

// Semaforos
t_dictionary* diccionario_mutex_tags;
pthread_mutex_t mutex_diccionario;
pthread_mutex_t mutex_bitmap;
pthread_mutex_t mutex_blocks_hash;
pthread_mutex_t mutex_contador_workers;

int main(int argc, char* argv[]) {
    //Loggers
    storage_logger = log_create("storage.log", "STORAGE_LOGGER", true, LOG_LEVEL_DEBUG);

     if(argc != 2)
        log_error(storage_logger,"parametros erroneos.ingresar unicamente .CONFIG");
    
        // Inicializo los semaforos
    diccionario_mutex_tags = dictionary_create();
    pthread_mutex_init(&mutex_diccionario, NULL);
    pthread_mutex_init(&mutex_bitmap, NULL);
    pthread_mutex_init(&mutex_blocks_hash, NULL);
    pthread_mutex_init(&mutex_contador_workers, NULL);

    //Config
    char *config_name = argv[1];
    char config_path[MAX_PATH];

    snprintf(config_path, MAX_PATH, "configs/%s", config_name);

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
        inicializar_estructuras(directorio_raiz);
        crear_initial_file();
    } else{
        inicializar_estructuras(directorio_raiz);
        cargar_diccionario();
        cargar_blocks_hash();
        char* path_tag = obtener_path_tag("initial_file", "BASE");
        if(!existe_directorio(path_tag)){
            crear_initial_file();
        }    
        free(path_tag);
    }

    char* puertoEscucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    
    int socket_servidor = iniciar_servidor_storage(puertoEscucha);
    log_info(storage_logger,"Servidor escuchando en puerto %s", puertoEscucha);

    while (1) {
        int cliente_fd = esperar_worker(socket_servidor);
        int* fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
        if(recibir_handshake(cliente_fd) == HANDSHAKE_WORKER){
            log_info(storage_logger,"Se recibio el saludo del cliente WORKER");
        }

        uint32_t id_worker;

        recv(cliente_fd, &id_worker, sizeof(uint32_t), MSG_WAITALL);
    
        log_debug(storage_logger, "socket = %d", cliente_fd);

        enviar_handshake(cliente_fd,HANDSHAKE_STORAGE);

        pthread_t thread;
        pthread_mutex_lock(&mutex_contador_workers);
        contador_workers++;
        pthread_mutex_unlock(&mutex_contador_workers);
          
        log_info(storage_logger, "##Se conecta el Worker %d - Cantidad de Workers: %d", id_worker, contador_workers);

        t_thread_args* args = malloc(sizeof(t_thread_args));
        args->id_worker = id_worker;
        args->socket_cliente = cliente_fd;
 
        pthread_create(&thread, NULL, manejar_worker, args);
        pthread_detach(thread);

        log_info(storage_logger, "##Se desconecta el Worker %d - Cantidad de Workers: %d", id_worker,contador_workers);
    }

    //libero todo cuando termino
    storage_destroy(config,storage_logger,storage_logger);
    return 0;
}

void crear_initial_file(void){
    crear_file("initial_file", "BASE");
    truncado_initial_file();
    cargar_blocks_hash();
}