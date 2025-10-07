#ifndef STORAGE_H_
#define STORAGE_H_

// Defines logging
#define STORAGE_LOG_PATH "./logs/storage-minimum.log"
#define STORAGE_LOG_PATH_DEBUGGING "./logs/storage-debugging.log"

// Bibliotecas static utils
#include "../../utils/include/commons_all.h"
#include "../../utils/include/utils.h"
#include "../../utils/include/connections.h"
#include "../../utils/include/protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/socket.h>
// Defines connections
#define BACKLOG SOMAXCONN

// Variables globales
extern t_log *storageDebugger_logger;
extern t_log *storage_logger;
extern t_config *config;
extern t_config* superblock_config;

// =========================================================================================================================================

// Prototipos

// storage_conexiones.c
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

// Iniciar servidor de storage
int iniciar_servidor_storage(char *puerto_escucha);

// Esperar a que se conecte un worker
int esperar_worker(int socket_servidor);

// Manejar conexion con worker
void* manejar_worker(void* socket_cliente_ptr);

// -----------------------------------------------------------------------------------------------------------------------------------------

// storage_estructuras.c

// Inicializa las estructuras de almacenamiento
void inicializar_estructuras(char *directorio_raiz);

// Crea el archivo superblock.config
int crear_superblock(char* ruta_superblock);

// Crea el archivo bitmap.bin
int crear_bitmap(char* ruta_bitmap);

// Crea el archivo blocks_hash_index.config
int crear_block_hash(char* ruta_blocks_hash);

// Crea el directorio physical_blocks
int crear_physical_blocks(char* ruta_physical_blocks);

// Crea el directorio files
int crear_files(char* ruta_files);

// Concatenar dos strings
char* concatenate(const char* str1, const char* str2);

// Borra las estructuras de almacenamiento
void borrar_estructuras(char *directorio_raiz);

// -----------------------------------------------------------------------------------------------------------------------------------------

// main.c

// Libera memoria y cierra loggers
void storage_destroy(t_config* config, t_log* storage_logger, t_log* storageDebugger_logger);

// =========================================================================================================================================

#endif