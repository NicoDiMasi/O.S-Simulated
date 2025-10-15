#include "../include/query.h"


//variables
t_log *query_logger;
t_log *queryDebugger_logger;
t_config *config;

//variables q podrian ir en el .h
int conexion;

char* ip;
char* puerto;
char* log_level;


int main(int argc, char* argv[]) {

    //inicializar y verificacion
    
    query_logger = iniciar_logger();
    config = iniciar_config();

    ip = config_get_string_value(config, "IP_MASTER");
    puerto = config_get_string_value(config, "PUERTO_MASTER");
    log_level = config_get_string_value(config, "LOG_LEVEL");

    log_info(query_logger, "Query levantado correctamente");
    log_info(query_logger, "IP: %s - Puerto: %s", ip, puerto);
    
    
    // //conexion

    conexion = crear_conexion(ip, puerto);
    log_info(query_logger, "## Conexión al Master exitosa. IP: %s Puerto: %s", ip, puerto);

    // // envio de msj

    // enviar_mensaje(mensaje_inicial, conexion);
    // log_info(logger, "Se envió mensaje inicial: %s", mensaje_inicial);

    // //envio de paquete

    // paquete(conexion);

    // //finalizar

    terminar_programa(conexion, query_logger, config);

    // printf("\n[QUERY] CERRADO CORRECTAMENTE\n");
    // return 0;
//}
    
    
    
    
    //saludar("query_control");





    
    return 0;
}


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

// void paquete(int conexion)
// {
//     char* leido;
//     t_paquete* paquete = crear_paquete();

//     log_info(NULL, "Ingrese las líneas que quiera agregar al paquete (ENTER vacío para terminar)");

//     leido = readline("> ");
//     while (strcmp(leido, "") != 0) {
//         agregar_a_paquete(paquete, leido, strlen(leido) + 1);
//         free(leido);
//         leido = readline("> ");
//     }

//     enviar_paquete(paquete, conexion);

//     free(leido);
//     eliminar_paquete(paquete);
// }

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