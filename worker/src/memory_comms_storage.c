#include "intern_memory.h"


// void* pedir_pagina_a_storage(char* file, char* tag, uint32_t numero_pagina){
//     t_paquete* paquete = crear_paquete(READ_BLOCK);
//     agregar_a_paquete(paquete, file, strlen(file) + 1);
//     agregar_a_paquete(paquete, tag, strlen(tag) + 1);
//     agregar_uint32_a_paquete(paquete, numero_pagina);
//     enviar_paquete(paquete, socket_storage);
//     eliminar_paquete(paquete);

//     //void* pagina = malloc(tam_pagina);
//     uint32_t op = recibir_operacion(socket_storage);
//     //[ op_code | size_buff | buffer] -- buffer: [stream_size | stream]
//     if (op == ALL_OK) {
//         uint32_t buffer_size;
//         recv(socket_storage, &buffer_size, sizeof(uint32_t), MSG_WAITALL);

//         log_debug(logger,"%d", buffer_size);

//         if (buffer_size - 4 != tam_pagina) {
//             log_error(logger, "Storage devolvió %u bytes y esperaba %u", buffer_size, tam_pagina);
//             //free(pagina);
//             return NULL;
//         }

//         buff->size = malloc(sizeof(uint32_t));
//         buff->stream = malloc(tam_pagina);
        
//         recv(socket_storage, stream, buffer_size, MSG_WAITALL);


//         log_debug(logger, "%d", sizeof(buff->stream));


//         return buff->stream;
//     }
//     else {
//         respuesta_storage = op;
//         log_error(logger, "Fallo el pedido de pagina a Storage (Op equivocada)");
//         //free(pagina);
//         return NULL;
//     }
// }

void* pedir_pagina_a_storage(char* file, char* tag, uint32_t numero_pagina) {
    // enviar request
    t_paquete* paquete = crear_paquete(READ_BLOCK);
    agregar_a_paquete(paquete, file, strlen(file) + 1);
    agregar_a_paquete(paquete, tag, strlen(tag) + 1);
    agregar_uint32_a_paquete(paquete, numero_pagina);
    enviar_paquete(paquete, socket_storage);
    eliminar_paquete(paquete);

    // recibir response
    uint32_t op = recibir_operacion(socket_storage);

    // según tus logs, la respuesta vuelve con READ_BLOCK (39), no ALL_OK
    if (op != ALL_OK) {
        respuesta_storage = op;
        return NULL;
    }

    uint32_t payload_size;
    if (recv(socket_storage, &payload_size, sizeof(uint32_t), MSG_WAITALL) <= 0) return NULL;

    void* payload = malloc(payload_size);
    if (!payload) return NULL;

    if (recv(socket_storage, payload, payload_size, MSG_WAITALL) <= 0) {
        free(payload);
        return NULL;
    }

    uint32_t block_size;
    memcpy(&block_size, payload, sizeof(uint32_t));

    if (block_size != tam_pagina || payload_size != sizeof(uint32_t) + tam_pagina) {
        log_error(logger, "Storage devolvió payload=%u block_size=%u; esperaba %u+4",
                  payload_size, block_size, tam_pagina);
        free(payload);
        return NULL;
    }

    void* pagina = malloc(tam_pagina);
    memcpy(pagina, (char*)payload + sizeof(uint32_t), tam_pagina);

    free(payload);
    return pagina;
}

void enviar_pagina_a_storage(entrada_pagina_t* victima) {
    char* file = victima->tabla_de_paginas->file;
    char* tag  = victima->tabla_de_paginas->tag;
    uint32_t nro_pagina = victima->nro_pagina;
    char* origen = espacio_memoria + victima->marco * tam_pagina;

    log_debug(logger, "CONTENIDO = %s - SIZE = %d", origen, strlen(origen));
    
    t_paquete* paquete = crear_paquete(WRITE_BLOCK);
    agregar_a_paquete(paquete, file, strlen(file) + 1);
    agregar_a_paquete(paquete, tag,  strlen(tag)  + 1);
    agregar_uint32_a_paquete(paquete, nro_pagina);
    agregar_a_paquete(paquete, origen, tam_pagina);
    enviar_paquete(paquete, socket_storage);
    eliminar_paquete(paquete);

}

// op_code enviar_paginas_modificadas(){
//     for (int i = 0; i < cant_marcos ; i++) {
//        entrada_pagina_t* pagina_a_enviar = marcos_ocupados[i];
//        if (pagina_a_enviar == NULL)
//         continue;
       
//        if (pagina_a_enviar->modificado) {
//           log_info(logger, "SE ENVIO LA PAGINA %d", pagina_a_enviar->nro_pagina);
//           enviar_pagina_a_storage(pagina_a_enviar);
//           pagina_a_enviar->modificado = 0;
//           op_code op = recibir_operacion(socket_storage);
//           if(op != ALL_OK){
//             respuesta_storage = op;
//             break;
//           }
//        }
//     }
//     return respuesta_storage;
