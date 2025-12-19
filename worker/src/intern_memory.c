#include "intern_memory.h"


uint32_t acceso_tick = 0;
op_code respuesta_storage = ALL_OK;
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
op_code acceso_memoria(char* file, char* tag, uint32_t direccion_base, op_code op, uint32_t tamanio_lectura, char* contenido_escritura){

    
    char clave[140];
    snprintf(clave, sizeof(clave), "%s:%s", file, tag);
    //log_debug(logger,"%s",clave);   

    tabla_paginas_t* tabla_paginas = dictionary_get(map_tabla_paginas, clave); //destruir clave mas adelante;

    //si NO hay tabla de paginas asociada -> la creo.
    if(tabla_paginas == NULL){
        tabla_paginas = malloc(sizeof(tabla_paginas_t));
        tabla_paginas->entradas_paginas = list_create();
        tabla_paginas->file = strdup(file); // free necesario
        tabla_paginas->tag = strdup(tag);  // free necesario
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
            pagina->tabla_de_paginas = tabla_paginas;
            pagina->file = tabla_paginas->file;
            pagina->tag = tabla_paginas->tag;
        }   
        pagina->bit_uso = 1;
        pagina->ultimo_acceso_timestamp = acceso_tick++;

        //Busco el marco para meter en ram
        if(pagina->presente){
            marco = pagina->marco;
        }
        //Page Fault
        else{
            log_info(logger, "## Query %d: - Memoria Miss - File: %s - Tag: %s - Pagina: %u",query->id, file, tag, numero_pagina);

            if(hay_marco_libre(&marco)){
                marcos_ocupados[marco] = pagina;
                pagina->marco = marco;
                pagina->presente = true;
            }
            else{  //No hay lugar en ram -> Algoritmo de reemplazo
                if(strcmp(config_global->algoritmo_reemplazo, "LRU") == 0){
                    marco = LRU_reemplazar(marcos_ocupados);
                }

                if(strcmp(config_global->algoritmo_reemplazo, "CLOCK-M") == 0){
                    marco = clock_modificado_reemplazar(marcos_ocupados);
                }
                
                entrada_pagina_t* victima = marcos_ocupados[marco];
                victima->presente = false;

                log_info(logger, "## Query %d: Se reemplaza la página %s:%s/%d por la %s:%s/%d", query->id, victima->file, victima->tag, victima->nro_pagina, pagina->file,pagina->tag,pagina->nro_pagina);

                if(victima->modificado){
                    enviar_pagina_a_storage(victima);
                    respuesta_storage = recibir_operacion(socket_storage);
                    victima->modificado = 0;
                }
                if(respuesta_storage != ALL_OK)
                    return respuesta_storage;
                
                pagina->marco = marco;
                pagina->presente = true;
                marcos_ocupados[marco] = pagina;
                log_info(logger, "## Query %d: Se libera el Marco: %d perteneciente al - File: %s - Tag: %s", query->id, marco, victima->file, victima->tag);
            }
            //Al haber pagefault, necesito pedirle los bytes de la pagina en cuestion a Storage.
            //log_debug(logger,"%d",numero_pagina);
            void* pagina_bytes = pedir_pagina_a_storage(file, tag, numero_pagina); 
            if (pagina_bytes == NULL) 
                return respuesta_storage;
                
            memcpy(espacio_memoria + (marco * tam_pagina), pagina_bytes, tam_pagina);
            free(pagina_bytes);

            log_info(logger,"## Query %d: - Memoria Add - File: %s - Tag: %s - Pagina: %u - Marco: %u",query->id, file, tag, numero_pagina, marco);
        }

        log_info(logger, "## Query %d: Se asigna el Marco: %d a la Página: %d perteneciente al - File: %s - Tag: %s.", query->id, marco, numero_pagina, file, tag);


        uint32_t direccion_fisica = (marco * tam_pagina) + desplazamiento;

        bytes_en_esta_pagina = tam_pagina - desplazamiento;

            //Si bytes_restantes > bytes_en_esta_pagina -> necesitare traer otra pagina adicional.
        if(bytes_restantes > bytes_en_esta_pagina){
            bytes_restantes = bytes_restantes - bytes_en_esta_pagina;
            log_debug(logger, "Bytes restantes = %d", bytes_restantes);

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
                usleep(300*config_global->retardo_memoria);   
                bytes_procesados_en_total += bytes_en_esta_pagina;

                //test lectura (de a partes lo muestra)
                // // for (int i = 0; i < bytes_procesados_en_total; i++){
                // //     printf("%d - ",buffer_bytes[i]);
                // // }
                // // printf("\n");

                break;
            //luego de traer la pagina a RAM, la piso con el contenido nuevo.
            case ESCRITURA:
                memcpy(espacio_memoria + direccion_fisica, contenido_escritura + bytes_procesados_en_total, bytes_en_esta_pagina);
                usleep(300*config_global->retardo_memoria);   
                bytes_procesados_en_total += bytes_en_esta_pagina;
                pagina->modificado = 1;
                break;
            default:
                break;
            }

        
    }
    //le mando a master
    if(op == LECTURA){
        t_mensaje mensaje = {
        .file_tag_length = strlen(clave) + 1,
        .file_tag = clave,
        .contenido_length = tamanio_lectura,
        .contenido = (char*)buffer_bytes
    };

    t_buffer* buffer = malloc(sizeof(t_buffer));
    serializar_mensaje(buffer, &mensaje);

    t_paquete* paquete = crear_paquete(LECTURA_A_MASTER);
    paquete->buffer->size = buffer->size;
    paquete->buffer->stream = malloc(paquete->buffer->size);
    memcpy(paquete->buffer->stream, buffer->stream, buffer->size);
    enviar_paquete(paquete, socket_master);

    free(buffer_bytes);          // 👈 solo esto
    free(buffer->stream);
    free(buffer);
    eliminar_paquete(paquete);  // 👈 libera buffer, stream y paquete

    }
    return respuesta_storage;
}
    //Traer desde Storage cuando hay page fault. check
    //
    //Actualizar metadatos (bit_uso, timestamp, modificado). check
    //
    //Multi-página (while por páginas). check
    //
    //NECESITO TENER REFERENCIA DE LA TABLA DUENIA EN LAS PAGINAS, Y DE LAS PAGINAS Y TABLAS EN LOS MARCOS. check
    //
    //Destructor (list_destroy_and_destroy_elements).

op_code enviar_paginas_modificadas(char*file,char*tag){
    char clave[140];
    snprintf(clave, sizeof(clave), "%s:%s", file, tag);
    tabla_paginas_t* tabla_paginas = dictionary_get(map_tabla_paginas, clave);
    if(tabla_paginas == NULL){
        return respuesta_storage;
    }
    int size = list_size(tabla_paginas->entradas_paginas);
    for (int i = 0; i < size ; i++) {
       entrada_pagina_t* pagina_a_enviar = list_get(tabla_paginas->entradas_paginas, i);
       
       if (pagina_a_enviar == NULL)
        continue;
       if (pagina_a_enviar->presente && pagina_a_enviar->modificado) {
          log_info(logger, "SE ENVIO LA PAGINA %d del file:%s y el tag:%s", pagina_a_enviar->nro_pagina,pagina_a_enviar->file,pagina_a_enviar->tag);
          enviar_pagina_a_storage(pagina_a_enviar);
          pagina_a_enviar->modificado = 0;
          respuesta_storage = recibir_operacion(socket_storage);
          if(respuesta_storage != ALL_OK)
            break;
          
       }
    }
    return respuesta_storage;
}
op_code enviar_paginas_modificadas_end(){

    for (int i = 0; i < cant_marcos ; i++) {
       entrada_pagina_t* pagina_a_enviar = marcos_ocupados[i];
       
       if (pagina_a_enviar == NULL)
        continue;
       if (pagina_a_enviar->presente && pagina_a_enviar->modificado) {
          log_info(logger, "SE ENVIO LA PAGINA %d del file:%s y el tag:%s", pagina_a_enviar->nro_pagina,pagina_a_enviar->file,pagina_a_enviar->tag);
          enviar_pagina_a_storage(pagina_a_enviar);
          pagina_a_enviar->modificado = 0;
          respuesta_storage = recibir_operacion(socket_storage);
          if(respuesta_storage != ALL_OK)
            break;
          
       }
    }
    return respuesta_storage;
}

entrada_pagina_t* buscar_entrada(tabla_paginas_t* tabla_paginas, uint32_t n_pagina) {
    int size = list_size(tabla_paginas->entradas_paginas);

        for  (int i = 0; i < size; i++) {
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
        if(marcos_ocupados[i] == NULL){
            *posicion = i;
            // printf("Marcos Libres: ");
            // for(int j=0;j<cant_marcos;j++){
            //     printf("%d - ",j);

            // }
            // printf("\n");
            return true;
        }
    }

    return false;
}

void serializar_mensaje(t_buffer* buffer, t_mensaje* mensaje) {

    buffer->size = sizeof(uint32_t) + mensaje->file_tag_length + sizeof(uint32_t) + mensaje->contenido_length;

    buffer->stream = malloc(buffer->size);
    uint32_t offset = 0;

    memcpy(buffer->stream + offset, &mensaje->file_tag_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer->stream + offset, mensaje->file_tag, mensaje->file_tag_length);
    offset += mensaje->file_tag_length;

    memcpy(buffer->stream + offset, &mensaje->contenido_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer->stream + offset, mensaje->contenido, mensaje->contenido_length);
}

static void destruir_tabla_paginas(void* tabla_void) {
    if (!tabla_void) return;

    tabla_paginas_t* tabla = (tabla_paginas_t*) tabla_void;

    if (tabla->entradas_paginas) {
        list_destroy_and_destroy_elements(tabla->entradas_paginas, free);
        tabla->entradas_paginas = NULL;
    }

    free(tabla->file);
    free(tabla->tag);

    free(tabla);
}

void destruir_memoria() {
    if (map_tabla_paginas) {
        dictionary_destroy_and_destroy_elements(map_tabla_paginas, destruir_tabla_paginas);
        map_tabla_paginas = NULL;
    }

    free(marcos_ocupados);
    marcos_ocupados = NULL;

    free(espacio_memoria);
    espacio_memoria = NULL;
}
