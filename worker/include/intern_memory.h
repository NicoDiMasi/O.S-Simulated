#ifndef intern_memory_H_
#define intern_memory_H_

// Bibliotecas static utils

#include "protocol.h"
#include "connections.h"
#include "worker.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include "query_interpreter.h"

extern op_code respuesta_storage;

typedef struct{
    char* file;
    char* tag;
    t_list* entradas_paginas;
}tabla_paginas_t;

typedef struct {
    uint32_t nro_pagina;   // para bloque logico
    uint32_t marco;        // índice de marco en memoria_interna
    bool presente;         // esta presnete?
    bool modificado;       // para reemplazo (CLOCK-M)
    bool bit_uso;          // para reemplazo (CLOCK-M)
    uint32_t ultimo_acceso_timestamp;  // para reemplazo (LRU)
    tabla_paginas_t* tabla_de_paginas; // referencia a su tabla
    char* file;
    char* tag;
}entrada_pagina_t;

typedef struct {
    uint32_t file_tag_length;
    char* file_tag;
    uint32_t contenido_length;
    char* contenido;
} t_mensaje;

extern entrada_pagina_t** marcos_ocupados;


void iniciar_memoria(uint32_t );
op_code acceso_memoria(char*, char*,uint32_t, op_code, uint32_t , char* );
op_code enviar_paginas_modificadas(char*file,char*tag);
op_code enviar_paginas_modificadas_end();


entrada_pagina_t* buscar_entrada(tabla_paginas_t*, uint32_t );
bool hay_marco_libre(uint32_t*);
int clock_modificado_reemplazar(entrada_pagina_t** );
int LRU_reemplazar(entrada_pagina_t** );
void* pedir_pagina_a_storage(char* , char* , uint32_t );
void enviar_pagina_a_storage(entrada_pagina_t* );
void serializar_mensaje(t_buffer* buffer, t_mensaje* mensaje);
#endif //connections_worker_H_


