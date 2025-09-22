#include "worker.h"
#include "connections_worker.h"
#include <commons/config.h>
#include <commons/log.h>
#include<stdlib.h>





void inicializar_worker(){
    logger = log_create("worker_log.log", "LOGGER", 1, LOG_LEVEL_INFO);
    log_info(logger,"holee");
    cargar_configuracion_worker(logger);
    

    log_destroy(logger);

}


void cargar_configuracion_worker(){
    t_config *config;
    char* ipStorage, *ipMaster;
    int puertoStorage, puertoMaster;
    
    int socket_storage, socket_master;

	config = config_create("worker_conf.config");
    if(config == NULL){
        log_error(logger,"El archivo de configuracion no fue creado exitosamente.");
        exit(EXIT_FAILURE);
    }

    ipMaster = config_get_string_value(config, "IP_MASTER");
	puertoMaster = config_get_int_value(config, "PUERTO_MASTER"); 

    ipStorage = config_get_string_value(config, "IP_STORAGE");
	puertoStorage = config_get_int_value(config, "PUERTO_STORAGE"); 


    


    //conexiones
    conectar_a_master(ipMaster,puertoMaster);
    conectar_a_storage(ipStorage,puertoStorage);



    config_destroy(config);
}