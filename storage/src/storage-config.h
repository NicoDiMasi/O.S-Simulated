#ifndef STORAGE_CONFIG_H_
#define STORAGE_CONFIG_H_

//Bibliotecas estandar
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
//Bibliotecas commons
#include <commons/log.h>
//Bibliotecas static-utils
#include <utils/config-modulo.h>
//Bibliotecas internas modulo storage
#include <storage-estructuras.h>

// Prototipos

/**
 * @brief Crea una instancia de t_storage_config y la instancia segun el archivo de configuración pasado por path
 * 
 * @param storageConfigPath: Ruta desde el punto de ejecucion hacia el archivo de config 
 * @param storageLogger: Logger del storage
 * @return t_storage_config*: instancia creada e inicializada de la estructura de configuración
 * 
 * @example t_storage_config *storageconfig = storage_config_create("./config/config-inicial.h", cpuLogger);
 */
t_storage_config *storage_config_create(char *storageConfigPath, t_log *storageLogger);

/**
 * @brief Destruye (libera memoria) de la estructura de configuracion
 * 
 * @param self: Estructura de configuracion del storage
 * 
 * @example storage_config_destroy(storageConfig); 
 */
void storage_config_destroy(t_storage_config *self);

/**
 * @brief Toma el valor del retardo de la instrucción guardada en configuracion
 * 
 * @param self: Estructura de configuracion del storage
 * @return int: Ip guardada en la configuracion
 * 
 * @example 
 */
uint32_t storage_config_get_retardo_operacion(t_storage_config *self);

bool storage_config_get_fresh_start(t_storage_config *self);

uint32_t storage_config_get_puerto_escucha(t_storage_config *self);

char *storage_config_get_punto_montaje(t_storage_config *self);

char *storage_config_get_log_level(t_storage_config *self);

uint32_t storage_config_get_retraso_acceso_bloque(t_storage_config *self);


#endif