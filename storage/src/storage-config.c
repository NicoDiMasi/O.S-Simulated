#include <storage-config.h>

// Función utilizada para la instanciación de la configuración de la consola
static void __storage_config_initializer(void *moduleConfig,t_config *tempCfg){
   
    t_storage_config *storageConfig = (t_storage_config *) moduleConfig;

    storageConfig->PUERTO_ESCUCHA = (uint32_t) config_get_int_value(tempCfg, "PUERTO_ESCUCHA");
    storageConfig->FRESH_START = config_get_long_value(tempCfg, "FRESH_START");
    storageConfig->PUNTO_MONTAJE = strdup(config_get_string_value(tempCfg, "PUNTO_MONTAJE"));
    storageConfig->RETARDO_OPERACION = (uint32_t) config_get_int_value(tempCfg, "RETARDO_OPERACION");
    storageConfig->RETARDO_ACCESO_BLOQUE = (uint32_t) config_get_int_value(tempCfg, "RETARDO_ACCESO_BLOQUE");
    storageConfig->LOG_LEVEL = strdup(config_get_string_value(tempCfg, "LOG_LEVEL"));

    return;
}

// Funciones públicas
t_storage_config *storage_config_create(char *storageConfigPath, t_log *storageLogger){
    t_storage_config *self = malloc(sizeof(*self));

    int inicializacionCorrecta = config_init(self, storageConfigPath, storageLogger, __storage_config_initializer);
    if (inicializacionCorrecta == -1) {
        exit(EXIT_FAILURE);
    }

    return self;

}

void storage_config_destroy(t_storage_config *self){   
    free(self->PUERTO_ESCUCHA);
    free(self->PUNTO_MONTAJE);
    free(self->RETARDO_OPERACION);
    free(self->RETARDO_ACCESO_BLOQUE);
    free(self->LOG_LEVEL);

    free(self);

    return;
}

uint32_t storage_config_get_retardo_operacion(t_storage_config *self){
    return self->RETARDO_OPERACION;
}

bool storage_config_get_fresh_start(t_storage_config *self){
    return self->FRESH_START;
}

uint32_t storage_config_get_puerto_escucha(t_storage_config *self){
    return self->PUERTO_ESCUCHA;
}

char *storage_config_get_punto_montaje(t_storage_config *self){
    return self->PUNTO_MONTAJE;
}

char *storage_config_get_log_level(t_storage_config *self){
    return self->LOG_LEVEL;
}

uint32_t storage_config_get_retraso_acceso_bloque(t_storage_config *self){
    return self->RETARDO_ACCESO_BLOQUE;
}


