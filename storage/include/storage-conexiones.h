#ifndef STORAGE_CONEXIONES_H_
#define STORAGE_CONEXIONES_H_


// Bibliotecas estandar
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

// Bibliotecas commons
#include <commons/string.h>
#include <commons/config.h>
#include <commons/log.h>

//Biblioteca Static Utils
#include <utils.h>
#include <connections.h>
#define BACKLOG SOMAXCONN
// Prototipos

/**
 * @brief Crea la conexion con la memoria
 * 
 * @param memoriaIP: Ip de la memoria 
 * @param memoriaPort: Puerto de la memoria
 * @param cpuConfig: Estructura de configuracion del cpu 
 * @param cpuLogger: Logger del cpu
 * @param cpuDebuggingLogger: Logger de debugging del cpu
 * @return int: Descriptor del socket creado con memoria
 * 
 * @example const int socketMemoria = conectar_a_memoria("192.168.1.1", "8000", cpuConfig, cpuLogger, cpuDebuggingLogger);
 */
int iniciar_servidor_storage(char *puerto_escucha,t_log *logger);

int esperar_worker(int socket_servidor, t_log *logger);

void* manejar_worker(void* socket_cliente_ptr,t_log *logger);
#endif