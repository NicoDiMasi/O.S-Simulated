#include <master.h>
#include <semaphore.h>

char *alg_planificacion;
int puerto_escucha;
int64_t tiempo_aging;
char *log_level_;
t_log *logger; 


sem_t hay_queries_ready;   // contador de queries en READY
sem_t mutex_ready;         // "candado" para la lista READY
sem_t mutex_exec;
sem_t mutex_exit;
sem_t mutex_colaready;   // para FIFO
sem_t mutex_listaready;  // para prioridades

sem_t mutex_dict_socketWorker_por_query;
sem_t mutex_dict_socketQuery_por_query;
sem_t mutex_dict_workerID_por_socketWorker;


int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <ruta_config>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *path_config = argv[1];
    logger = log_create("master.log", "MASTER_LOGGER", 1, LOG_LEVEL_DEBUG);
    log_info(logger, "Archivo de configuración: %s", path_config);

    t_config *config = config_create(path_config);
    alg_planificacion = config_get_string_value(config, "ALGORITMO_PLANIFICACION");
    puerto_escucha = config_get_int_value(config, "PUERTO_ESCUCHA");
    tiempo_aging = config_get_int_value(config, "TIEMPO_AGING");
    log_level_ = config_get_string_value(config, "LOG_LEVEL");

    int server_fd = iniciar_servidor(puerto_escucha, logger);

    inicializar_estructuras();
    while (1)
    {
        int *conexion_puntero = malloc(sizeof(int));
        *conexion_puntero = esperar_cliente(server_fd, logger);

        int op_code = recibir_handshake(*conexion_puntero); // <- cambio importante

        switch (op_code)
        {
        case HANDSHAKE_WORKER:
            pthread_t thread_master;
            
            pthread_create(&thread_master, NULL, manejar_cliente_worker, conexion_puntero);
            pthread_detach(thread_master);
            break;
        case HANDSHAKE_QUERYMASTER:
            pthread_t thread_query;
            pthread_create(&thread_query, NULL, manejar_cliente_query, conexion_puntero);
            pthread_detach(thread_query);

            break;
        default:
            
            break;
        }
    }

    return 0;
}
