#ifndef STORAGE_H_
#define STORAGE_H_

// Defines logging
#define STORAGE_LOG_PATH "./logs/storage-minimum.log"
#define STORAGE_LOG_PATH_DEBUGGING "./logs/storage-debugging.log"

// Bibliotecas estandar
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

// Bibliotecas commons
#include <commons/string.h>

// Bibliotecas static utils
#include <utils/logging.h>
#include <utils/common-utils.h>

// Bibliotecas internas
#include <storage-estructuras.h>
#include <storage-config.h>
#include <storage-conexiones.h>

void storage_destroy(t_storage_config *storageConfig, t_log *storageLogger, t_log *storageDebuggingLogger);

#endif