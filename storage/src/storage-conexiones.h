#ifndef STORAGE_CONEXIONES_H_
#define STORAGE_CONEXIONES_H_

//Biblioteca Static Utils
#include <conexiones/conexiones.h>
#include <serializacion/buffer.h>
#include <serializacion/stream.h>
#include <utils/common-utils.h>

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

int esperar_cliente(int socket_servidor, t_log *logger);

void* manejar_cliente(void* socket_cliente_ptr,t_log *logger);
#endif