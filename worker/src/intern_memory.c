#include "intern_memory.h"

int puntero = 0;

void iniciar_memoria(uint32_t tam_bloque_storage){ 
   int espacio_memoria = malloc(config_global->tam_memoria);

   uint32_t tam_memoria = config_global->tam_memoria;

   map_tabla_paginas = dictionary_create();

   tam_pagina = tam_bloque_storage;
   cant_marcos = tam_memoria / tam_pagina;
   marcos_ocupados = calloc(cant_marcos, sizeof(bool)); 


}

//pensar donde se hace el list_destroy_and_destroy_elements(lista, free); para la tabla de paginas con cada proceso. ELIMINAR ESTE COMENTARIO UNA VEZ SOLUCIONADO
void acceso_memoria(char* file, char* tag, uint32_t direccion_base){

    time_t current_time;
    current_time = time(NULL);

    char clave[70] = "";
    strcat(clave,file);
    strcat(clave,":");  
    strcat(clave,tag);
    log_debug(logger,"%s",clave);   

    tabla_paginas_t* tabla_paginas = dictionary_get(map_tabla_paginas, clave);  

    //si NO hay tabla de paginas asociada -> la creo.
    if(tabla_paginas == NULL){
        tabla_paginas = malloc(sizeof(tabla_paginas_t));
        tabla_paginas->entradas_paginas = list_create();
        tabla_paginas->paginas_presentes = 0;
        dictionary_put(map_tabla_paginas, clave, tabla_paginas);
    }   

    
    uint32_t marco = 0; //ver dsp
    uint32_t desplazamiento = 0; //ver dsp
    uint32_t direccion_logica = direccion_base + desplazamiento;
    uint32_t numero_pagina = direccion_logica / tam_pagina;
    desplazamiento = direccion_logica % tam_pagina; 

    entrada_pagina_t* pagina = buscar_entrada(tabla_paginas, numero_pagina);    

    //Si no esta es porque es el primer acceso de pagina -> creo la pagina
    if(pagina == NULL){
        pagina = malloc(sizeof(entrada_pagina_t));
        pagina->nro_pagina = numero_pagina;
        pagina->marco = 0;
        pagina->presente = false;
        pagina->bit_uso = false;
        pagina->modificado = false;
        pagina->ultimo_acceso_timestamp = current_time;
    }   

    
    //Busco el marco para meter en ram
    if(pagina->presente){
        marco = pagina->marco;
    }
    //Page Fault
    else{
        if(hay_marco_libre(&marco)){
            marco = pagina->marco;
            //paginas presentes conseguirlo del largo de la lista de la tabla de paginas una vez que temrina el flujo.
        }
        //No hay lugar en ram -> Algoritmo de reemplazo
        else{

        }
        
    }   

    uint32_t direccion_fisica = (marco * tam_pagina) + desplazamiento;

    if(1){// marco correctamente asignado

        list_add(tabla_paginas->entradas_paginas,pagina);
    }



    //bifurcar por read o write

}

entrada_pagina_t* buscar_entrada(tabla_paginas_t* tabla_paginas, uint32_t n_pagina) {
    int size = list_size(tabla_paginas->entradas_paginas);

    for (int i = 0; i < size; i++) {
        entrada_pagina_t* pagina = (entrada_pagina_t*) list_get(tabla_paginas->entradas_paginas, i);
        if (pagina->nro_pagina == n_pagina) {
            return pagina;   
        }
    }

    return NULL; 
}


bool hay_marco_libre(uint32_t* posicion){

    //hay en RAM -> devuelvo marco disp
    int tamanio = sizeof(marcos_ocupados);

    for(int i=0;i<tamanio;i++){
        if(marcos_ocupados[i] == 0){
            marcos_ocupados[i] = 1;
            posicion = i;
            return true;
        }
    }

    return false;
}

void clock_modificado_reemplazar(int cant_marcos, int nuevaPagina, int bit_modificado,entrada_pagina_t* memoria[]){
    int candidatoClase1 = -1;
    int inicio = puntero;

    // PRIMERA VUELTA — Buscar clase 0 y 1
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

    // SI ENCONTRÉ CLASE 1 → REEMPLAZO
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

    // CLASE 1 COMO ÚLTIMA OPCIÓN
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


void destruir_memoria(){
    free(marcos_ocupados);
    free(espacio_memoria);
    //ver de destruir la tabla de paginas, la lista, y sus paginas.
}