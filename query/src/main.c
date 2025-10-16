#include "../include/query.h"


//variables
t_log *query_logger;
t_log *queryDebugger_logger;
t_config *config;

//variables q podrian ir en el .h
int conexion;

char* ip;
int puerto;
char* log_level;


int main(int argc, char* argv[]) {

    //inicializar y verificacion
    query_logger = iniciar_logger();
    config = iniciar_config();
    if(argc != 2){
        log_error(query_logger, "Parametros insuficientes.([nombre archivo query],[Prioridad])");
        return 0;
    }
    char* archivo_query = argv[0];
    int prioridad = atoi(argv[1]);
    ip = config_get_string_value(config, "IP_MASTER");
    puerto = config_get_int_value(config, "PUERTO_MASTER");
    log_level = config_get_string_value(config, "LOG_LEVEL");

    log_info(query_logger, "Query levantado correctamente ip");
    
    
    // //conexion
    conectar_master(ip,puerto,archivo_query,prioridad,query_logger);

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


void conectar_master(char* ip,int puerto,char* archivo_query,int prioridad,t_log* query_logger){
    int socket_master;
    t_paquete* paquete;
    socket_master = conectar_a_servidor(ip,puerto,query_logger);
    if(socket_master == -1){
         log_error(query_logger,"No se logro realizar la conexion con el servidor Master.");
    }
    enviar_handshake(socket_master,HANDSHAKE_QUERYMASTER);
    if(recibir_handshake(socket_master)==HANDSHAKE_MASTER){
         log_info(query_logger, "## Conexión al Master exitosa. IP: %s Puerto: %i", ip, puerto);
         paquete = crear_paquete(RECIBIR_PATH);
         agregar_a_paquete(paquete,archivo_query,sizeof(archivo_query));
         agregar_entero_a_paquete(paquete,prioridad);
         enviar_paquete(paquete,socket_master);
         log_info(query_logger,"## Solicitud de ejecución de Query: <%s>, prioridad: <%i>",archivo_query,prioridad);
         eliminar_paquete(paquete);
         return;
    }
    else{
         log_error(query_logger,"Master no responde.");
    }
    
}


void terminar_programa(int conexion, t_log* logger, t_config* config)
{
    log_destroy(logger);
    config_destroy(config);
    terminar_conexion(conexion);
}