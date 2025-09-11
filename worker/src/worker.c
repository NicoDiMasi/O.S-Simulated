#include "connections_worker.h"
#include "worker.h"





void inicializar_worker(){
    logger = log_create("worker_log.log", "LOGGER", 1, LOG_LEVEL_INFO);
    log_info(logger,"holee");
    cargar_configuracion_worker(logger);
    

    log_destroy(logger);

}


void cargar_configuracion_worker(){
    t_config *config;
    char* ipStorage, *ipMaster;
    char* puertoStoragestr, *puertoMasterstr;
    int puertoStorage, puertoMaster;
    
    int socket_storage, socket_master;

	config = config_create("worker_conf.config");
    if(config == NULL){
        log_error(logger,"El archivo de configuracion no fue creado exitosamente.");
        exit(EXIT_FAILURE);
    }

    ipMaster = config_get_string_value(config, "IP_MASTER");

	puertoMasterstr = config_get_string_value(config, "PUERTO_MASTER"); // no toma el int ni idea
    
    puertoMaster = atoi(puertoMasterstr);
    log_info(logger, ipMaster);
    log_info(logger, puertoMasterstr);


    //conexiones
    conectar_a_master(ipMaster,puertoMasterstr);



    config_destroy(config);
}