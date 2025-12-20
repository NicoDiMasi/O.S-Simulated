#pragma once

//otras libs

// Bibliotecas static utils
#include "utils.h"
#include "intern_memory.h"


typedef struct {
    char* ip_master;
    int puerto_master;
    char* ip_storage;
    int puerto_storage;
    int tam_memoria;
    int retardo_memoria;
    char* algoritmo_reemplazo;
    char* path_queries;
    char* log_level;
} worker_config; 



//globales
extern t_log* logger;
extern uint32_t Worker_ID;
extern worker_config *config_global;
extern int socket_master;
extern int socket_storage;
extern int query_id;

extern uint8_t* espacio_memoria;

extern uint32_t tam_pagina;
extern uint32_t cant_marcos;
extern uint32_t tam_bloque;
extern t_dictionary* map_tabla_paginas;

void inicializar_worker();
void cargar_configuracion_worker(char*);
void destruir_config();
char* concatenate(const char* , const char* );
static void drenar_interrupciones(void);
