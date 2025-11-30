#include "intern_memory.h"

int puntero = 0;

void iniciar_memoria(uint32_t tam_bloque_storage){ 
    espacio_memoria = calloc(config_global->tam_memoria, sizeof(uint8_t));

    uint32_t tam_memoria = config_global->tam_memoria;  

    map_tabla_paginas = dictionary_create();    
    tam_pagina = tam_bloque_storage;
    cant_marcos = tam_memoria / tam_pagina;
    marcos_ocupados = calloc(cant_marcos, sizeof(bool)); 

    log_info(logger,"Memoria Interna creada: Tamanio = %d Bytes - Marcos = %d", tam_memoria, cant_marcos);

}

//pensar donde se hace el list_destroy_and_destroy_elements(lista, free); para la tabla de paginas con cada proceso. ELIMINAR ESTE COMENTARIO UNA VEZ SOLUCIONADO
void acceso_memoria(char* file, char* tag, uint32_t direccion_base, op_code op, uint32_t tamanio_lectura, char* contenido_escritura){

    time_t current_time;
    current_time = time(NULL);

    char clave[70] = "";
    strcat(clave,file);
    strcat(clave,":");  
    strcat(clave,tag);
    //log_debug(logger,"%s",clave);   

    tabla_paginas_t* tabla_paginas = dictionary_get(map_tabla_paginas, clave);  

    //si NO hay tabla de paginas asociada -> la creo.
    if(tabla_paginas == NULL){
        tabla_paginas = malloc(sizeof(tabla_paginas_t));
        tabla_paginas->entradas_paginas = list_create();
        tabla_paginas->paginas_presentes = 0;
        dictionary_put(map_tabla_paginas, clave, tabla_paginas);
    }


    uint32_t marco = 0; 
    uint32_t direccion_logica = direccion_base;
    uint32_t numero_pagina = direccion_logica / tam_pagina;
    uint32_t desplazamiento = direccion_logica % tam_pagina; 

    uint32_t bytes_en_esta_pagina, bytes_restantes;
    uint32_t bytes_procesados_en_total = 0;

    uint8_t* buffer_bytes;

    if(op == LECTURA){
        bytes_restantes = tamanio_lectura;
        buffer_bytes = calloc(tamanio_lectura, sizeof(uint8_t));
    }
    else{ // ESCRITURA
        bytes_restantes = strlen(contenido_escritura);
    }

    while(bytes_restantes > 0 ){

        entrada_pagina_t* pagina = buscar_entrada(tabla_paginas, numero_pagina);    

        //Si no esta es porque es el primer acceso de pagina -> creo la pagina
        if(pagina == NULL){
            pagina = malloc(sizeof(entrada_pagina_t));
            pagina->nro_pagina = numero_pagina;
            pagina->marco = 0;
            pagina->presente = false;
            pagina->bit_uso = 0;
            pagina->modificado = 0;
            list_add(tabla_paginas->entradas_paginas,pagina);
        }   
        pagina->bit_uso = 1;
        pagina->ultimo_acceso_timestamp = current_time;
        
        //Busco el marco para meter en ram

        if(pagina->presente){
            marco = pagina->marco;
            tabla_paginas->paginas_presentes++
        }
        //Page Fault
        else{
            if(hay_marco_libre(&marco)){
                pagina->marco = marco;
            }
            //No hay lugar en ram -> Algoritmo de reemplazo
            else{
                //1.algoritmo de reemplazo, saco una pagina de la RAM.
                //2.si fue modificada mandar la pagina a storage, y ponerle el presente en false
                //3.marco = pagina->marco;
            }
            tabla_paginas->paginas_presentes++;
        }   

        uint32_t direccion_fisica = (marco * tam_pagina) + desplazamiento;

        bytes_en_esta_pagina = tam_pagina - desplazamiento;

        //Si bytes_restantes > bytes_en_esta_pagina -> necesitare traer otra pagina adicional.
        if(bytes_restantes > bytes_en_esta_pagina){
            bytes_restantes = bytes_restantes - bytes_en_esta_pagina;
            desplazamiento = 0;
            numero_pagina++;
        }
        else{
            bytes_en_esta_pagina = bytes_restantes;
            bytes_restantes = 0; // Para salir del while
        }

        switch(op){
            case LECTURA:
                memcpy(buffer_bytes + bytes_procesados_en_total, espacio_memoria + direccion_fisica, bytes_en_esta_pagina);   
                bytes_procesados_en_total += bytes_en_esta_pagina;
                //test lectura (de a partes lo muestra)
                for (int i = 0; i < bytes_procesados_en_total; i++){
                    printf("%d - ",buffer_bytes[i]);
                }
                printf("\n");

                break;
            case ESCRITURA:
                memcpy(espacio_memoria + direccion_fisica, contenido_escritura + bytes_procesados_en_total, bytes_en_esta_pagina);
                bytes_procesados_en_total += bytes_en_esta_pagina;
                pagina->modificado = 1;

                break;
            default:
                break;
            }

    }

    if(op == LECTURA){
        t_paquete* paquete;
        paquete = crear_paquete(LECTURA);
        agregar_a_paquete(paquete, buffer_bytes, tamanio_lectura);
        enviar_paquete(paquete, socket_master);

        free(buffer_bytes);
        eliminar_paquete(paquete);
    }


    //pendientes
    
    //Traer desde Storage cuando hay page fault. 
    //
    //Actualizar metadatos (bit_uso, timestamp, modificado). check
    //
    //Multi-página (while por páginas). check
    //
    //Contador paginas_presentes. NECESITO TENER REFERENCIA DE LA TABLA DUENIA EN LAS PAGINAS, Y DE LAS PAGINAS Y TABLAS EN LOS MARCOS, VER MANIANA
    //
    //Destructor (list_destroy_and_destroy_elements).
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

    for(int i=0;i<cant_marcos;i++){
        if(marcos_ocupados[i] == 0){
            marcos_ocupados[i] = 1;
            *posicion = i;
            printf("Marcos: ");
            for(int j=0;j<cant_marcos;j++){
                printf("%d",marcos_ocupados[j]);

            }
            printf("\n");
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