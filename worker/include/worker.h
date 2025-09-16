#pragma once

//otras libs
#include<stdio.h>
#include<stdlib.h>
#include <stdint.h>
#include<signal.h>
#include<unistd.h>
#include<sys/socket.h>
#include<netdb.h>
#include<string.h>
#include<commons/log.h>

#include <connections_worker.h>


// Bibliotecas static utils
#include <utils.h>

//globales
extern t_log* logger;

void inicializar_worker();

void cargar_configuracion_worker();
