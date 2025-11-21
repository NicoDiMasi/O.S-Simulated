#include "intern_memory.h"


// void iniciar_memoria(uint32_t tamanio_bloque_storage){ 
//    int espacio_memoria = malloc(config_global->tam_memoria);

//    uint32_t tamanio_pagina = tamanio_bloque_storage;


// }



// void lista_agregar_final(lista_entradas_t* lista, int valor) {

   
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

//     free(lista); // si secreo con malloc
// }
