#include "intern_memory.h"
int puntero = 0;




int LRU_reemplazar(entrada_pagina_t** marcos_ocupados){

    uint32_t tiempo_entrada_menor = 99999999;
    int pagina_mas_antigua = 0;

    for(int i=0;i<cant_marcos;i++){
        entrada_pagina_t* pagina = marcos_ocupados[i];
        uint32_t tiempo_entrada = pagina->ultimo_acceso_timestamp;
        
        if(tiempo_entrada < tiempo_entrada_menor){
            tiempo_entrada_menor = tiempo_entrada;
            pagina_mas_antigua = i;
        }
    }
    return pagina_mas_antigua;
}

//Devuelve la posicion de la pagina a reemplazar.
int clock_modificado_reemplazar(entrada_pagina_t** marcos_ocupados){
    int candidatoClase1 = -1;
    int inicio = puntero;

    // PRIMERA VUELTA — Buscar clase 0 y 1
    do {
        entrada_pagina_t* f = marcos_ocupados[puntero];

        if (!f->bit_uso && !f->modificado) {
            int victima = puntero;
            puntero = (victima + 1) % cant_marcos;
            return victima;
        }

        if (!f->bit_uso && f->modificado && candidatoClase1 == -1) {
            candidatoClase1 = puntero;
        }

        puntero = (puntero + 1) % cant_marcos;

    } while (puntero != inicio);
    // No encontre Clase 0
    // Si encontre Clase 1 → La devuelvo
    if (candidatoClase1 != -1) {
        puntero = (candidatoClase1 + 1) % cant_marcos;
        return candidatoClase1;
    }
    //No hubo Clase 0 ni 1 → Modifico bit_uso
    for (int i = 0; i < cant_marcos; i++)
        marcos_ocupados[i]->bit_uso = 0;

    candidatoClase1 = -1;
    inicio = puntero;

    //SEGUNDA VUELTA — Ahora deben aparecer clase 0 o 1
    do {
        entrada_pagina_t* f = marcos_ocupados[puntero];

        // Clase 0
        if (!f->bit_uso && !f->modificado) {
            int victima = puntero;

            puntero = (victima + 1) % cant_marcos;
            return victima;
        }

        // Clase 1
        if (!f->bit_uso && f->modificado && candidatoClase1 == -1) {
            candidatoClase1 = puntero;
        }

        puntero = (puntero + 1) % cant_marcos;

    } while (puntero != inicio);

    // CLASE 1 COMO ÚLTIMA OPCIÓN
    if (candidatoClase1 != -1) {
        puntero = (candidatoClase1 + 1) % cant_marcos;
        return candidatoClase1;
    }

    log_error(logger,"No se encontró víctima.\n");
    return -1;
}
