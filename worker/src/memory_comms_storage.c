#include "intern_memory.h"



void* pedir_pagina_a_storage(char* file, char* tag, uint32_t numero_pagina){
    t_paquete* paquete = crear_paquete(READ_BLOCK);
    agregar_a_paquete(paquete, file, strlen(file) + 1);
    agregar_a_paquete(paquete, tag, strlen(tag) + 1);
    agregar_uint32_a_paquete(paquete, numero_pagina);
    enviar_paquete(paquete, socket_storage);
    eliminar_paquete(paquete);

    void* pagina = malloc(tam_pagina);

    if (recibir_operacion(socket_storage) == ALL_OK) {
        uint32_t buffer_size;
        uint32_t tamanio_pagina_recibido;
        recv(socket_storage, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
        void* stream = malloc(buffer_size);
        recv(socket_storage, stream, buffer_size, MSG_WAITALL);
        memcpy(&tamanio_pagina_recibido,stream,sizeof(uint32_t));
        stream+=sizeof(uint32_t);

        memcpy(&pagina,stream,tamanio_pagina_recibido);

        if (tamanio_pagina_recibido != tam_pagina) {
            log_error(logger, "Storage devolvió %u bytes y esperaba %u", buffer_size, tam_pagina);
            free(pagina);
            return NULL;
        }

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

