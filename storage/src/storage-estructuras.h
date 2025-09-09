#ifndef STORAGE_ESTRUCTURAS_H_
#define STORAGE_ESTRUCTURAS_H_

//Bibliotecas commons
#include <commons/log.h>
//Estructuras
struct storage_config{
   u_int32_t PUERTO_ESCUCHA;
   bool FRESH_START;
   char* PUNTO_MONTAJE;
   u_int32_t RETARDO_OPERACION;
   u_int32_t RETARDO_ACCESO_BLOQUE;
   char* LOG_LEVEL;
};
typedef struct storage_config t_storage_config;

extern t_log *storageDebuggingLogger; 
extern t_log *storageLogger;
extern t_storage_config *storageConfig; 

#endif