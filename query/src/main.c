#include "../include/query.h"


//variables
t_log *query_logger;
t_log *queryDebugger_logger;
t_config *config;

t_paquete* paquete;

//variables q podrian ir en el .h
int conexion; //puede no ir

char* ip;
int puerto;
char* log_level;


int main(int argc, char* argv[]) {

    //inicializar y verificacion
    query_logger = iniciar_logger();

    if(argc != 4){
        // los parametros deben ser [archivo_config] [archivo_query] [prioridad]
        log_error(query_logger, "Parametros insuficientes. Debe ingresar [archivo_config] [archivo_query] [prioridad]");
        return 0; //return exit?
    }
  
    char* path_config = argv[1];    //despues este config por parametro es el que voy a usar
    char* archivo_query = argv[2];
    uint32_t prioridad = (uint32_t)(atoi(argv[3]));

    config = config_create(path_config);
    if (config == NULL) {
        perror("No se pudo crear el config");
        abort();
    }

    ip = config_get_string_value(config, "IP_MASTER");
    puerto = config_get_int_value(config, "PUERTO_MASTER");
    log_level = config_get_string_value(config, "LOG_LEVEL");

    log_info(query_logger, "Query levantado correctamente. IP: %s - Puerto: %d", ip, puerto);
    
    // //conexion a master --------------------------
    conectar_master(ip,puerto,archivo_query,prioridad,query_logger);
    //hacer que conectar con master retorne un valor y si conecta hago algo y sino hago otra cosa
    
    // log_info(query_logger,"[QUERY] CERRADO CORRECTAMENTE");
    terminar_programa(conexion, query_logger, config); 
    printf("\n[QUERY] CERRADO CORRECTAMENTE\n");
    //podria hacer la funcion sin el parametro conexion, ese socket se destruye dentro de conexion a master
    
    return 0;
}


t_log* iniciar_logger(void){
    t_log* nuevo_logger = log_create("query.log", "QUERY_LOGGER", 1, LOG_LEVEL_INFO);

    if (nuevo_logger == NULL) {
        perror("No se pudo crear el logger");
        abort();
    }
    return nuevo_logger;
}

t_config* iniciar_config(void){
    t_config* nuevo_config = config_create("query.config");

    if (nuevo_config == NULL) {
        perror("No se pudo crear el config");
        abort();
    }
    return nuevo_config;
}

t_mensaje* mensaje_deserializar(t_buffer* buffer){
    t_mensaje* mensaje = malloc(sizeof(t_mensaje));

    void* stream = buffer -> stream;

    memcpy(&(mensaje->file_tag_length), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    mensaje->file_tag = malloc(mensaje->file_tag_length);
    memcpy(mensaje->file_tag, stream, mensaje->file_tag_length);
    
    memcpy(&(mensaje->contenido_length), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    mensaje->contenido = malloc(mensaje->contenido_length);
    memcpy(mensaje->contenido, stream, mensaje->contenido_length);

    return mensaje;
}

void conectar_master(char* ip,int puerto,char* archivo_query,int prioridad,t_log* query_logger){
    int socket_master;
    t_paquete* paquete;
    socket_master = conectar_a_servidor(ip,puerto,query_logger);
    if(socket_master == -1){
        log_error(query_logger,"No se logro realizar la conexion con el servidor Master.");
        abort();
    }
    enviar_handshake(socket_master,HANDSHAKE_QUERYMASTER);
    if(recibir_handshake(socket_master)==HANDSHAKE_MASTER){
         uint32_t size = strlen(archivo_query) + 1;
         log_info(query_logger, "## Conexión al Master exitosa. IP: %s Puerto: %i", ip, puerto);
         paquete = crear_paquete(RECIBIR_PATH);
         agregar_a_paquete(paquete,&size,sizeof(uint32_t));
         agregar_a_paquete(paquete,archivo_query, strlen(archivo_query) + 1);
         agregar_uint32_a_paquete(paquete,prioridad);
         enviar_paquete(paquete,socket_master);
         log_info(query_logger,"## Solicitud de ejecución de Query: <%s>, prioridad: <%i>",archivo_query,prioridad);
         eliminar_paquete(paquete);
         esperar_master(socket_master);
         return;
    }
    else{
         log_error(query_logger,"Master no responde.");
    }
    
}

void esperar_master(int socket_master){
    int size;
    while(1) {
        int op_code = recibir_operacion(socket_master);
        
        switch (op_code) {
            // Acordar codigos de operacion con master para saber si es una lectura o fin de query
            
            case MENSAJE: //  Lectura realizada
                t_buffer* buffer = recibir_buffer(&size, socket_master);
                t_mensaje* mensaje = mensaje_deserializar(buffer);
                char* File_tag = mensaje->file_tag;
                char* contenido = mensaje->contenido;
                log_info(query_logger, "## Lectura realizada: File <%s>, contenido: <%s>",File_tag,contenido);
                free(buffer);
                break;

            case EXIT_QUERY:  // Fin de query
                
                char* motivo = recibir_buffer(&size, socket_master);
                log_info(query_logger, "## Query Finalizada - %s", motivo);
                free(motivo);
                return; // Salta al final para terminar

            case -1:
            log_error(query_logger, "El Master se desconectó. Terminando programa.");
			abort();

            default:
                log_warning(query_logger, "Operación desconocida (%d) recibida.", op_code);
                break;
        }
    }
}


void terminar_programa(int conexion, t_log* logger, t_config* config)
{
    log_destroy(logger);
    config_destroy(config);
    terminar_conexion(conexion);
}