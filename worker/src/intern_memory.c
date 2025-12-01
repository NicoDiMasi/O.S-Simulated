#include "intern_memory.h"

int puntero = 0;
uint32_t acceso_tick = 0;

//array dinamico ya que el tam_pagina y tam_memoria puede cambiar
entrada_pagina_t** marcos_ocupados = NULL;

void iniciar_memoria(uint32_t tam_bloque_storage){ 
    espacio_memoria = calloc(config_global->tam_memoria, sizeof(uint8_t));

    uint32_t tam_memoria = config_global->tam_memoria;  

    map_tabla_paginas = dictionary_create();    
    tam_pagina = tam_bloque_storage;
    cant_marcos = tam_memoria / tam_pagina;
    marcos_ocupados = calloc(cant_marcos, sizeof(entrada_pagina_t*)); 

    log_info(logger,"Memoria Interna creada: Tamanio = %d Bytes - Marcos = %d", tam_memoria, cant_marcos);

}

//pensar donde se hace el list_destroy_and_destroy_elements(lista, free); para la tabla de paginas con cada proceso. ELIMINAR ESTE COMENTARIO UNA VEZ SOLUCIONADO
void acceso_memoria(char* file, char* tag, uint32_t direccion_base, op_code op, uint32_t tamanio_lectura, char* contenido_escritura){

    char clave[70] = "";
    strcat(clave,file);
    strcat(clave,":");  
    strcat(clave,tag);
    //log_debug(logger,"%s",clave);   

    tabla_paginas_t* tabla_paginas = dictionary_get(map_tabla_paginas, clave); //destruir clave mas adelante

    //si NO hay tabla de paginas asociada -> la creo.
    if(tabla_paginas == NULL){
        tabla_paginas = malloc(sizeof(tabla_paginas_t));
        tabla_paginas->entradas_paginas = list_create();
        tabla_paginas->file = strdup(file); // free necesario
        tabla_paginas->tag = strdup(tag);  // free necesario
         char* clave_heap = strdup(clave);  // free a clave_heap necesario
        dictionary_put(map_tabla_paginas, clave_heap, tabla_paginas);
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
            pagina->tabla_de_paginas = tabla_paginas;
        }   
        pagina->bit_uso = 1;
        pagina->ultimo_acceso_timestamp = acceso_tick++;

        //Busco el marco para meter en ram

        if(pagina->presente){
            marco = pagina->marco;
        }
        //Page Fault
        else{
            if(hay_marco_libre(&marco)){
                marcos_ocupados[marco] = pagina;
                pagina->marco = marco;
                pagina->presente = true;
            }
            //No hay lugar en ram -> Algoritmo de reemplazo
            else{
                if(strcmp(config_global->algoritmo_reemplazo, "LRU") == 0){
                    marco = LRU_reemplazar(marcos_ocupados);
                }

                if(strcmp(config_global->algoritmo_reemplazo, "CLOCK-M") == 0){
                    marco = clock_modificado_reemplazar(marcos_ocupados);
                }

                entrada_pagina_t* victima = marcos_ocupados[marco];
                victima->presente = false;
                if(victima->modificado){
                    enviar_pagina_a_storage(victima);
                    victima->modificado = 0;
                }
                pagina->marco = marco;
                pagina->presente = true;
                marcos_ocupados[marco] = pagina;
            }
            //Al haber pagefault, necesito pedirle los bytes de la pagina en cuestion a Storage.
            void* pagina_bytes = pedir_pagina_a_storage(file, tag, numero_pagina); 
            if (pagina_bytes == NULL) {
                log_error(logger, "No se pudo obtener pagina %u de %s:%s", numero_pagina, file, tag);
                return; // o ver que hacer si llega el caso.
            }
            memcpy(espacio_memoria + (marco * tam_pagina), pagina_bytes, tam_pagina);
            free(pagina_bytes);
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
    //le mando a master
    if(op == LECTURA){
        t_paquete* paquete;
        paquete = crear_paquete(LECTURA);
        agregar_a_paquete(paquete, buffer_bytes, tamanio_lectura);
        enviar_paquete(paquete, socket_master);

        free(buffer_bytes);
        eliminar_paquete(paquete);
    }


    //pendientes
    
    //Traer desde Storage cuando hay page fault. check
    //
    //Actualizar metadatos (bit_uso, timestamp, modificado). check
    //
    //Multi-página (while por páginas). check
    //
    //NECESITO TENER REFERENCIA DE LA TABLA DUENIA EN LAS PAGINAS, Y DE LAS PAGINAS Y TABLAS EN LOS MARCOS. check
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

void* pedir_pagina_a_storage(char* file, char* tag, uint32_t numero_pagina){
    t_paquete* paquete = crear_paquete(READ_BLOCK);
    agregar_a_paquete(paquete, file, strlen(file) + 1);
    agregar_a_paquete(paquete, tag, strlen(tag) + 1);
    agregar_uint32_a_paquete(paquete, numero_pagina);
    enviar_paquete(paquete, socket_storage);
    eliminar_paquete(paquete);

    void* pagina = malloc(tam_pagina);

    if (recibir_operacion(socket_storage) == ENVIO_BYTES_BLOQUE) {
        uint32_t buffer_size;
        recv(socket_storage, &buffer_size, sizeof(uint32_t), MSG_WAITALL);

        if (buffer_size != tam_pagina) {
            log_error(logger, "Storage devolvió %u bytes y esperaba %u", buffer_size, tam_pagina);
            free(pagina);
            return NULL;
        }

        recv(socket_storage, pagina, buffer_size, MSG_WAITALL);

        return pagina;
    }
    else {
        log_error(logger, "Fallo el pedido de pagina a Storage (Op equivocada)");
        free(pagina);
        return NULL;
    }
}

void enviar_pagina_a_storage(entrada_pagina_t* victima) {
    char* file = victima->tabla_de_paginas->file;
    char* tag  = victima->tabla_de_paginas->tag;
    uint32_t nro_pagina = victima->nro_pagina;
    void* origen = espacio_memoria + victima->marco * tam_pagina;

    t_paquete* paquete = crear_paquete(WRITE_BLOCK);
    agregar_a_paquete(paquete, file, strlen(file) + 1);
    agregar_a_paquete(paquete, tag,  strlen(tag)  + 1);
    agregar_uint32_a_paquete(paquete, nro_pagina);
    agregar_a_paquete(paquete, origen, tam_pagina);
    enviar_paquete(paquete, socket_storage);
    eliminar_paquete(paquete);

}


bool hay_marco_libre(uint32_t* posicion){

    //hay en RAM -> devuelvo marco disp

    for(int i=0;i<cant_marcos;i++){
        if(marcos_ocupados[i] == NULL){
            *posicion = i;
            printf("Marcos Libres: ");
            for(int j=0;j<cant_marcos;j++){
                printf("%d - ",j);

            }
            printf("\n");
            return true;
        }
    }

    return false;
}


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



void destruir_memoria(){
    free(marcos_ocupados);
    free(espacio_memoria);
    //ver de destruir la tabla de paginas, la lista, y sus paginas.
}