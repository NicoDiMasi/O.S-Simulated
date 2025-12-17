#include "../include/query.h"


//variables
t_log *query_logger;
t_log *queryDebugger_logger;
t_config *config;

t_paquete* paquete;

//variables q podrian ir en el .h

char* ip;
int puerto;
char* log_level;


int main(int argc, char* argv[]) {

    query_logger = iniciar_logger();

    if(argc != 4){
        log_error(query_logger, "Parametros insuficientes. Debe ingresar [archivo_config] [archivo_query] [prioridad]");
        return 0; 
    }
  
    char* path_config = argv[1];    
    char* query_path = argv[2];
    uint32_t prioridad = (uint32_t)(atoi(argv[3]));

    config = config_create(path_config);
    if (config == NULL) {
        perror("No se pudo crear el config");
        abort();
    }

    ip = config_get_string_value(config, "IP_MASTER");
    puerto = config_get_int_value(config, "PUERTO_MASTER");
    log_level = config_get_string_value(config, "LOG_LEVEL");
    
    int conexion_master =  conectar_master(ip,puerto,query_path,prioridad);
    esperar_master(conexion_master);
    
    // log_info(query_logger,"[QUERY] CERRADO CORRECTAMENTE");
    terminar_programa(conexion_master, query_logger, config); 
    printf("\n[QUERY] CERRADO CORRECTAMENTE\n");
    //podria hacer la funcion sin el parametro conexion, ese socket se destruye dentro de conexion a master
    
    return 0;
}


int conectar_master(char* ip,int puerto,char* query_path,int prioridad){

    t_paquete* paquete;
    int conexion_master = conectar_a_servidor(ip,puerto,query_logger);
    if(conexion_master == -1){
        log_error(query_logger,"No se logro realizar la conexion con el servidor Master.");
        abort();
    }
    enviar_handshake(conexion_master,HANDSHAKE_QUERYMASTER);
    if(recibir_handshake(conexion_master)==HANDSHAKE_MASTER){
         uint32_t size = strlen(query_path) + 1;
         log_info(query_logger, "## Conexión al Master exitosa. IP: %s Puerto: %i", ip, puerto);
         paquete = crear_paquete(CREAR_QUERY_A_MASTER);
         agregar_a_paquete(paquete, query_path, size);
         agregar_uint32_a_paquete(paquete, prioridad);
         enviar_paquete(paquete, conexion_master);
         log_info(query_logger,"## Solicitud de ejecución de Query: <%s> (Prioridad: <%i>)",query_path,prioridad);
         eliminar_paquete(paquete);
         return conexion_master;
    }
    else{
         log_error(query_logger,"Master no responde.");
         return -1;
    }
    
}

void esperar_master(int socket_master){
    while(1) {
        uint32_t op_code = recibir_operacion(socket_master);
        
        switch (op_code) {
            // Acordar codigos de operacion con master para saber si es una lectura o fin de query
            
            case MENSAJE:{ //  Lectura realizada
                uint32_t size;
                void* stream = recibir_buffer(&size, socket_master);

                t_buffer buffer;
                buffer.size = size;
                buffer.stream = stream;

                t_mensaje* mensaje = mensaje_deserializar(&buffer);

                log_info(query_logger, "## Lectura realizada: File <%s>, contenido: <%.*s>", mensaje->file_tag, mensaje->contenido_length, mensaje->contenido);

                free(mensaje->file_tag);
                free(mensaje->contenido);
                free(mensaje);
                free(buffer.stream);
                break;
            }
            case EXIT_QUERY:{  // Fin de query
                
                uint32_t buffer_size;
                recv(socket_master, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
            
                // Reservamos memoria para el stream y lo recibimos
                void* stream = malloc(buffer_size);
                recv(socket_master, stream, buffer_size, MSG_WAITALL);
                
                uint32_t desplazamiento = 0;
                uint32_t mensaje_size;
                

                memcpy(&(mensaje_size), stream + desplazamiento, sizeof(uint32_t));
                desplazamiento += sizeof(uint32_t);

                char* mensaje = malloc(mensaje_size); //hacerle free dsp
                memcpy(mensaje, stream + desplazamiento, mensaje_size);
                log_info(query_logger, "## Query Finalizada - %s", mensaje);
                //enviar_handshake(socket_master,QUERY_END);
                free(stream);
                free(mensaje);
                return; // Salta al final para terminar
            }
            case EXIT_ERROR_QUERY:{
                 log_info(query_logger, "## Query Finalizada - WORKER FINALIZO CON ERROR");
                 return;
                break;
            }
            case -1:
            log_error(query_logger, "El Master se desconectó. Terminando programa.");
			abort();

            default:
                log_warning(query_logger, "Operación desconocida (%d) recibida.", op_code);
                abort();
                break;
        }
    }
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
    uint32_t offset = 0;

    memcpy(&mensaje->file_tag_length, buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    mensaje->file_tag = malloc(mensaje->file_tag_length);
    memcpy(mensaje->file_tag, buffer->stream + offset, mensaje->file_tag_length);
    offset += mensaje->file_tag_length;

    memcpy(&mensaje->contenido_length, buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    mensaje->contenido = malloc(mensaje->contenido_length);
    memcpy(mensaje->contenido, buffer->stream + offset, mensaje->contenido_length);

    return mensaje;
}


void terminar_programa(int conexion, t_log* logger, t_config* config)
{
    log_destroy(logger);
    config_destroy(config);
    terminar_conexion(conexion);
}