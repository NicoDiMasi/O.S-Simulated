#pragma once

//otras libs

#include <commons/config.h>
#include <commons/log.h>
// Bibliotecas static utils

//globales
extern t_log* logger;

void inicializar_worker();

void cargar_configuracion_worker();
