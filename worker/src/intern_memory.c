#include "intern_memory.h"

<<<<<<< HEAD
int puntero = 0;
void iniciar_memoria(uint32_t tamanio_bloque_storage){ 
   int espacio_memoria = malloc(config_global->tam_memoria);
=======

// void iniciar_memoria(uint32_t tamanio_bloque_storage){ 
//    int espacio_memoria = malloc(config_global->tam_memoria);
>>>>>>> 415b20a (fix estructuras)

//    uint32_t tamanio_pagina = tamanio_bloque_storage;


// }


<<<<<<< HEAD
void lista_agregar_final(lista_t* lista, int valor) {
=======

// void lista_agregar_final(lista_entradas_t* lista, int valor) {
>>>>>>> 415b20a (fix estructuras)

   
//    nodo_t* nodo_nuevo = malloc(sizeof(nodo_t));

//    nodo_nuevo->valor = valor;
//    nodo_nuevo->siguiente = NULL;


//    if(lista->primero_en_lista == NULL){  //lista vacia
//       lista->primero_en_lista = nodo_nuevo;
//    }
  
//    //lista no vacia

//    nodo_t* actual = malloc(sizeof(nodo_t));
//    lista->primero_en_lista = actual;
   

//    while(actual->siguiente != NULL){

//       actual = actual->siguiente;

//    }
//    //ultimo valor
//    actual = nodo_nuevo;

// }


// bool lista_sacar_ultimo(lista_entradas_t* lista, int* valor_sacado) {


//    //caso 1 = lista vacia

//    if(lista->primero_en_lista == NULL){  //lista vacia
//       return false;
//    }

//    //caso 2 = un solo nodo

//    if(lista->primero_en_lista->siguiente == NULL){
//       valor_sacado = lista->primero_en_lista->valor;
//       return true;
//    }

//    //caso 3 = varios nodos

//    nodo_t* ultimo = malloc(sizeof(nodo_t));
//    lista->primero_en_lista = ultimo;

//    while(ultimo->siguiente != NULL){

//       ultimo = ultimo->siguiente;

//    }
//    valor_sacado = ultimo->valor;
//    free(ultimo);
//    return true;
   
// }

// void lista_destruir(lista_entradas_t* lista) {
//     nodo_t* actual = lista->primero_en_lista;
//     while (actual != NULL) {
//         nodo_t* siguiente = actual->siguiente;

//         // si el nodo tiene algo dinamico adentro, se libera aca antes del nodo
//         // free(actual->lo_que_sea);

//         free(actual);
//         actual = siguiente;
//     }

<<<<<<< HEAD
    free(lista); // si secreo con malloc
}
void clock_modificado_reemplazar(int cant_marcos, int nuevaPagina, int bit_modificado,entrada_pagina_t* memoria[]){
    int candidatoClase1 = -1;
    int inicio = puntero;

    // 1️⃣ PRIMERA VUELTA — Buscar clase 0 y 1
    do {
        entrada_pagina_t* f = memoria[puntero];

        if (!f->bit_uso && !f->modificado) {
            int victima = puntero;

            f->nro_pagina = nuevaPagina;
            f->bit_uso = 1;
            f->modificado = bit_modificado;

            puntero = (victima + 1) % cant_marcos;
            return;
        }

        if (!f->bit_uso && f->modificado && candidatoClase1 == -1) {
            candidatoClase1 = puntero;
        }

        puntero = (puntero + 1) % cant_marcos;

    } while (puntero != inicio);

    // 2️⃣ SI ENCONTRÉ CLASE 1 → REEMPLAZO
    if (candidatoClase1 != -1) {
        entrada_pagina_t* f = memoria[candidatoClase1];

        f->nro_pagina = nuevaPagina;
        f->bit_uso = 1;
        f->modificado = bit_modificado;

        puntero = (candidatoClase1 + 1) % cant_marcos;
        return;
    }
    //NO HUBO CLASE 0 NI 1 → LIMPIO R
    for (int i = 0; i < cant_marcos; i++)
        memoria[i]->bit_uso = 0;

    candidatoClase1 = -1;
    inicio = puntero;

    //SEGUNDA VUELTA — Ahora deben aparecer clase 0 o 1
    do {
        entrada_pagina_t* f = memoria[puntero];

        // Clase 0
        if (!f->bit_uso && !f->modificado) {
            int victima = puntero;

            f->nro_pagina = nuevaPagina;
            f->bit_uso = 1;
            f->modificado = bit_modificado;

            puntero = (victima + 1) % cant_marcos;
            return;
        }

        // Clase 1
        if (!f->bit_uso && f->modificado && candidatoClase1 == -1) {
            candidatoClase1 = puntero;
        }

        puntero = (puntero + 1) % cant_marcos;

    } while (puntero != inicio);

    // 5️⃣ CLASE 1 COMO ÚLTIMA OPCIÓN
    if (candidatoClase1 != -1) {
        entrada_pagina_t* f = memoria[candidatoClase1];

        f->nro_pagina = nuevaPagina;
        f->bit_uso = 1;
        f->modificado = bit_modificado;

        puntero = (candidatoClase1 + 1) % cant_marcos;
        return;
    }

    printf("ERROR: no se encontró víctima.\n");
}
=======
//     free(lista); // si secreo con malloc
// }
>>>>>>> 415b20a (fix estructuras)
