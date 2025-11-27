#ifndef intern_memory_H_
#define intern_memory_H_

// Bibliotecas static utils

#include "protocol.h"
#include "connections.h"
#include "worker.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <time.h>



typedef struct {
    uint32_t nro_pagina;   // para bloque logico
    uint32_t marco;        // índice de marco en memoria_interna
    bool presente;         // esta presnete?
    int  modificado;       // hay que escribir en Storage si la saco
    int  bit_uso;          // para CLOCK-M
    uint64_t ultimo_acceso_timestamp;  // para LRU
}entrada_pagina_t;



typedef struct{
    t_list* entradas_paginas;
    uint32_t paginas_presentes;
}tabla_paginas_t;


void iniciar_memoria(uint32_t );
void acceso_memoria(char*, char*,uint32_t );
entrada_pagina_t* buscar_entrada(tabla_paginas_t*, uint32_t );
bool hay_marco_libre(uint32_t*);
void clock_modificado_reemplazar(int cant_marcos, int nuevaPagina, int bit_modificado,entrada_pagina_t* memoria[]);


#endif //connections_worker_H_


