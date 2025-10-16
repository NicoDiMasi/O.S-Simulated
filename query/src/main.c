#include "../include/query.h"


//variables
t_log *query_logger;
t_log *queryDebugger_logger;
t_config *config;

t_paquete* paquete;

//variables q podrian ir en el .h
int conexion;

char* ip;
char* puerto;
char* log_level;


int main(int argc, char* argv[]) {
    
    // Creo Log
    query_logger = log_create("query.log", "LOGGER", 1, LOG_LEVEL_INFO);
    log_info(query_logger, "Hola, soy un log de query!");

    // Verificacion de argumentos----------------------------------------------------
    if (argc != 4) {
        // los parametros deben ser [archivo_config] [archivo_query] [prioridad]
        log_error(query_logger, "Parametros insuficientes.");
        return EXIT_FAILURE;
    }
    
    char* path_config = argv[1];    //despues este config por parametro es el que voy a usar
    char* archivo_query = argv[2];
    int prioridad = atoi(argv[3]);


    //Inicializacion---------------------------------------------------------------
    
    config = config_create(path_config); 
    // antes estaba "query.config"

    ip = config_get_string_value(config, "IP_MASTER");
    puerto = config_get_string_value(config, "PUERTO_MASTER");
    log_level = config_get_string_value(config, "LOG_LEVEL");

    log_info(query_logger, "Query levantado correctamente");
    log_info(query_logger, "IP: %s - Puerto: %s", ip, puerto);

    
    
    // Creo el socket de Conexion y verifico--------------------------------------------

    conexion = crear_conexion(ip, puerto); //fijarme la de utils conectar_a_servidor( const char* ip, int puerto, t_log* logger)
    if (conexion < 0) {
        log_error(query_logger, "No se pudo conectar al Master.");
        terminar_programa(-1, query_logger, config);
        return EXIT_FAILURE;
    }
    log_info(query_logger, "## Conexión al Master exitosa. IP: %s Puerto: %s", ip, puerto);


    // Envio de msj y paquete a master---------------------------------------------------

     // Creo el paquete con el codigo de operacion que va a entender Master
    paquete = crear_paquete(EJECUTAR_QUERY);
    // Agrego el archivo query
    agregar_a_paquete(paquete, archivo_query, strlen(archivo_query) + 1);
    // Agrego la prioridad
    agregar_entero_a_paquete(paquete, prioridad);

    enviar_paquete(paquete, conexion);
    log_info(query_logger, "## Solicitud de ejecución de Query: %s, prioridad: %d", archivo_query, prioridad);
    
    eliminar_paquete(paquete);


    // Espero la respuesta de Master y actuo -------------------------------------
    int size;
    while(1) {
        int op_code = recibir_operacion(conexion);
        
        switch (op_code) {
            // Acordar codigos de operacion con master para saber si es una lectura o fin de query
            
            case 1: //  Lectura realizada
                //int size;
                void* buffer = recibir_buffer(&size, conexion);
                // TODO: Deserializar el buffer para obtener File:Tag y contenido
                log_info(query_logger, "## Lectura realizada: File <File:Tag>, contenido: <CONTENIDO>");
                free(buffer);
                break;

            case 2:  // Fin de query
                //int size;
                char* motivo = recibir_buffer(&size, conexion);
                log_info(query_logger, "## Query Finalizada - %s", motivo);
                free(motivo);
                goto end_program; // Salta al final para terminar

            case -1:
            log_error(query_logger, "El Master se desconectó. Terminando programa.");
			return EXIT_FAILURE;

            default:
                log_warning(query_logger, "Operación desconocida (%d) recibida.", op_code);
                break;
        }
    }


    // Finalizar programa---------------------------------------------------------
    end_program:
    terminar_programa(conexion, query_logger, config);
    printf("\n[QUERY] CERRADO CORRECTAMENTE\n");
    return 0;
}


    
    //saludar("query_control");




//---------------------------------------------------------------------------
// FUNCIONES 

t_log* iniciar_logger(void)
{
    t_log* nuevo_logger = log_create("query.log", "QUERY_LOGGER", 1, LOG_LEVEL_INFO);

    if (nuevo_logger == NULL) {
        perror("No se pudo crear el logger");
        abort();
    }
    return nuevo_logger;
}

t_config* iniciar_config(void)
{
    t_config* nuevo_config = config_create("query.config");

    if (nuevo_config == NULL) {
        perror("No se pudo crear el config");
        abort();
    }
    return nuevo_config;
}


int crear_conexion(char *ip, char* puerto)
{
	int socket_cliente;
	int err;
	
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;
	

	err = getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	socket_cliente = socket(server_info->ai_family,
                            server_info->ai_socktype,
                            server_info->ai_protocol);
 
	// Ahora que tenemos el socket, vamos a conectarlo
	err = connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}

void terminar_programa(int conexion, t_log* logger, t_config* config)
{
    log_destroy(logger);
    config_destroy(config);
    terminar_conexion(conexion);
}