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

    char* file;
    char* tag;
    t_list* entradas_paginas;
}tabla_paginas_t;
<<<<<<< HEAD
void lista_agregar_final(lista_t*, int);
void clock_modificado_reemplazar(int cant_marcos, int nuevaPagina, int bit_modificado,entrada_pagina_t* memoria[]);
=======


<<<<<<< HEAD

void lista_agregar_final(lista_entradas_t*, int);

>>>>>>> 415b20a (fix estructuras)
void iniciar_memoria(uint32_t );
bool lista_sacar_ultimo(lista_entradas_t*, int*);
void lista_destruir(lista_entradas_t*);
=======
void acceso_memoria(t_list*, uint32_t );
entrada_pagina_t* buscar_entrada(t_list*, uint32_t );
>>>>>>> df9a018 (avanzo con memoria interna)

#endif //connections_worker_H_


