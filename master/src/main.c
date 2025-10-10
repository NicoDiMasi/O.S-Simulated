#include <master.h>
char *alg_planificacion;
int puerto_escucha;
int tiempo_aging;
char *log_level_;
t_log *logger;

int main(int argc, char *argv[])
{   // Verificar que se haya pasado el archivo de configuración
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <ruta_config>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *path_config = argv[1];
    // Crear log
    logger = log_create("master.log", "MASTER_LOGGER", 1, LOG_LEVEL_INFO);
    log_info(logger, "Hola, soy un log!");

    // Cargar config
    t_config *config = config_create(path_config);

    alg_planificacion = config_get_string_value(config, "ALGORITMO_PLANIFICACION");
    puerto_escucha = config_get_int_value(config, "PUERTO_ESCUCHA");
    tiempo_aging = config_get_int_value(config, "TIEMPO_AGING");
    log_level_ = config_get_string_value(config, "LOG_LEVEL");


    int server_fd = iniciar_servidor(puerto_escucha,logger);
    log_info(logger, "Servidor escuchando en puerto %d", puerto_escucha);
    while (1)
    {
        int cliente_fd = esperar_cliente(server_fd,logger);
        int *fd_ptr = malloc(sizeof(int));
        *fd_ptr = cliente_fd;
<<<<<<< HEAD
        // if (cliente_fd == 5 || cliente_fd == 6)
        // {
        //     log_info(logger, "Se conecto Worker");
        //     pthread_t thread_master;
        //     pthread_create(&thread_master, NULL, manejar_cliente, fd_ptr);
        //     pthread_detach(thread_master);
        // }
        
       if (recibir_handshake(cliente_fd) == HANDSHAKE_WORKER)
=======
       if (recibir_operacion(cliente_fd) == HANDSHAKE_WORKER)
>>>>>>> test-master
        {
            log_info(logger, "Se conecto Worker");
            pthread_t thread_master;
            pthread_create(&thread_master, NULL, manejar_cliente_worker, fd_ptr);
            pthread_detach(thread_master);
        }
        if (recibir_operacion(cliente_fd) == HANDSHAKE_QUERYMASTER)
        {
            log_info(logger, "Se conecto Query");
            pthread_t thread_query;
            pthread_create(&thread_query, NULL, manejar_cliente_query, fd_ptr);
            pthread_detach(thread_query);
        }

    }

    return 0;
}

