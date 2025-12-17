#include "worker.h"
#include "connections_worker.h"
#include <commons/config.h>
#include <commons/log.h>
#include<stdlib.h>





void inicializar_worker(char* archivo_config){

    cargar_configuracion_worker(archivo_config);
    
    conectar_a_storage(config_global->ip_storage,config_global->puerto_storage);
    conectar_a_master(config_global->ip_master,config_global->puerto_master);


}


void cargar_configuracion_worker(char* archivo_config){
    
    char config_path[300];

    snprintf(config_path, 300, "configs/%s", archivo_config);
    t_config *config_temp;

	config_temp = config_create(config_path);

    if(config_temp == NULL){
        log_error(logger,"El archivo de configuracion no fue creado exitosamente.");
        exit(EXIT_FAILURE);
    }

    //cargo config en mi variable global
    config_global->ip_master           = strdup(config_get_string_value(config_temp, "IP_MASTER"));
	config_global->puerto_master       = config_get_int_value(config_temp, "PUERTO_MASTER"); 
    config_global->ip_storage          = strdup(config_get_string_value(config_temp, "IP_STORAGE"));
	config_global->puerto_storage      = config_get_int_value(config_temp, "PUERTO_STORAGE"); 
    config_global->tam_memoria         = config_get_int_value(config_temp, "TAM_MEMORIA");
    config_global->retardo_memoria     = config_get_int_value(config_temp, "RETARDO_MEMORIA");
    config_global->algoritmo_reemplazo = strdup(config_get_string_value(config_temp, "ALGORITMO_REEMPLAZO"));
    config_global->path_queries        = strdup(config_get_string_value(config_temp, "PATH_QUERIES"));
    config_global->log_level           = strdup(config_get_string_value(config_temp, "LOG_LEVEL"));


    config_destroy(config_temp);
}


void destruir_config() {
    if (!config_global) return;
    free(config_global->ip_master);
    free(config_global->ip_storage);
    free(config_global->algoritmo_reemplazo);
    free(config_global->path_queries);
    free(config_global->log_level);
    // liberar todos los strup
    free(config_global);
    config_global = NULL;
}