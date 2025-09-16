#pragma once

//otras libs

// Bibliotecas static utils
#include "utils.h"



//globales
extern t_log* logger;
extern int Worker_ID;
extern t_config *config;
extern int socket_master;
extern int socket_storage;

void inicializar_worker();
void cargar_configuracion_worker();
