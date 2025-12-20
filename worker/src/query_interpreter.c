#include "query_interpreter.h"






bool query_interpreter(){

    int erratas = 0;
    (void) erratas;
    int valor_para_sincronizar_pc = 0;

    query = malloc(sizeof(query_t));
    query->path = malloc(256);

    // if(try_peek_u32(socket_master, &op) == ENVIO_QUERY_A_WORKER_POR_DESALOJO){ // SE FIJA SI EN EL SOCKET HAY MENSAJE DE DESALOJO "ENVIO_QUERY_A_WORKER_POR_DESALOJO"
    //    recv(socket_master, &op, sizeof(uint32_t), MSG_WAITALL); // CONSUMO EL PROTOCOLO "ENVIO_QUERY_A_WORKER_POR_DESALOJO"
    // }

    // else{ // SINO, LE PIDO A MASTER LA QUERY SIGUIENTE
    //     uint32_t protocolo = PIDO_QUERY_A_MASTER;
    //     send(socket_master,&protocolo,sizeof(uint32_t),0);
    //     op = recibir_operacion(socket_master);
    // }

    // uint32_t protocolo = PIDO_QUERY_A_MASTER;

    // send(socket_master,&protocolo,sizeof(uint32_t),0);

    // uint32_t op = recibir_operacion(socket_master);

    // log_debug(logger, "Recibida la operacion: %s (%d)", opcode_to_string(op), op);
    //  if(op == ENVIO_QUERY_A_WORKER){
    //     //DESEREALIZO LA QUERY
    //     uint32_t buffer_size;
    //     recv(socket_master, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
    //     void* stream = malloc(buffer_size);
    //     recv(socket_master, stream, buffer_size, MSG_WAITALL);

    //     int desplazamiento = 0;
    //     memcpy(&(query->id), stream + desplazamiento, sizeof(uint32_t));
    //     desplazamiento += sizeof(uint32_t);
    //     memcpy(&(query->pc), stream + desplazamiento, sizeof(uint32_t));
    //     desplazamiento += sizeof(uint32_t);
    //     memcpy(&(query->path_size), stream + desplazamiento, sizeof(uint32_t));
    //     desplazamiento += sizeof(uint32_t);

    //     query->query_name = malloc(query->path_size);
    //     memcpy(query->query_name, stream + desplazamiento, query->path_size);

    //     free(stream);
    //  }

    uint32_t protocolo = PIDO_QUERY_A_MASTER;
    send(socket_master, &protocolo, sizeof(uint32_t), 0);

    uint32_t op;
    for (;;) {
        op = recibir_operacion(socket_master);
        log_debug(logger, "Recibida la operacion: %s (%d)", opcode_to_string(op), op);

        if (op == INTERRUPCION_DESDE_MASTER) {
            // interrupción “colgada” cuando el worker está idle -> la consumimos y seguimos esperando la query real
            continue;
        }

        if (op == ENVIO_QUERY_A_WORKER) break;

        // cualquier otra cosa: no sigas como si tuvieras query
        log_error(logger, "Esperaba ENVIO_QUERY_A_WORKER pero llegó %d", op);
        return 0;
    }

    // ahora sí deserializás seguro
    uint32_t buffer_size;
    recv(socket_master, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
    void* stream = malloc(buffer_size);
    recv(socket_master, stream, buffer_size, MSG_WAITALL);

    int desplazamiento = 0;
    memcpy(&(query->id), stream + desplazamiento, sizeof(uint32_t)); desplazamiento += sizeof(uint32_t);
    memcpy(&(query->pc), stream + desplazamiento, sizeof(uint32_t)); desplazamiento += sizeof(uint32_t);

    memcpy(&(query->path_size), stream + desplazamiento, sizeof(uint32_t)); desplazamiento += sizeof(uint32_t);
    query->query_name = malloc(query->path_size);
    memcpy(query->query_name, stream + desplazamiento, query->path_size);

    free(stream);

    send(socket_storage,&(query->id),sizeof(uint32_t),0);
    sprintf(query->path, "%s/%s", config_global->path_queries, query->query_name);
    
    FILE* fp = fopen(query->path,"r+");
    char *line = NULL;
    size_t size = 0;
    ssize_t read;
    char msg[100];
    sprintf(msg, "Error al abrir archivo %s", query->path);

    if (!fp)
        perror(msg);
    else{
        log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: TP_ROOT/%s",query->id, query->path);

    }
    
    int current_line = 0;
    while (current_line < query->pc && getline(&line, &size, fp) != -1) {
        current_line++;
    }
    //proceso linea x linea de la query
    while ((read = getline(&line, &size, fp)) != -1) {

        if(line[0] != '\n'){
            if(procesar_linea(line,query->pc))
                query->pc++;
            else{
                break; //sale del while
            }
                
        }
        
        if(hay_interrupcion())
        {
            drenar_interrupciones();
            log_info(logger,"## Query %d: Desalojada a pedido de Master",query->id);
            t_paquete* paquete_terminal = crear_paquete(TERMINAR_QUERY_STORAGE);
            agregar_a_paquete(paquete_terminal, "OK", 3);
            enviar_paquete(paquete_terminal,socket_storage);
            eliminar_paquete(paquete_terminal);
            recibir_handshake(socket_storage);
            devolver_query(DEVOLVER_QUERY_A_MASTER);
            break; //sale del while a pedir otra query.
        }
    }
    
    free(line);
    fclose(fp);
    free(query->query_name);
    free(query->path);
    free(query);
    return 1;

} 


int procesar_linea(char* linea,int pc){

    char* instruccion[5] = {0};
    char* archivo[2]= {0};
    int respuesta;
    //Armo un array con la instruccion (linea)
    separar_segun_delimitador(linea,instruccion," ");
 
    if(obtener_tipo_instruccion(instruccion[0]) != END){
        separar_segun_delimitador(instruccion[1],archivo,":");
    }

    log_info(logger,"## Query %i: FETCH - Program Counter: %i - %s",query->id,pc,instruccion[0]);
    
    char* file_name = archivo[0];
    char* file_tag = archivo[1];
    uint32_t direccion_base, file_size, tamanio_lectura;
    char* contenido;

    t_paquete *p_instruccion;

    switch (obtener_tipo_instruccion(instruccion[0])) {
    case CREATE:
        p_instruccion = crear_paquete(CREATE_FILE);
        agregar_a_paquete(p_instruccion,file_name,strlen(file_name) + 1);
        agregar_a_paquete(p_instruccion,file_tag,strlen(file_tag) + 1);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);
        respuesta = recibir_operacion(socket_storage);
        log_debug(logger, "RESPUESTA = %d", respuesta);
        if(respuesta==ALL_OK)
            log_debug(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);
        else{
            err_instruccion(respuesta);
            return 0;
        }
        break;

    case TRUNCATE:
        file_size = atoi(instruccion[2]);
        p_instruccion = crear_paquete(TRUNCATE_FILE);
        agregar_a_paquete(p_instruccion,file_name, strlen(file_name) + 1);
        agregar_a_paquete(p_instruccion,file_tag, strlen(file_tag) + 1);
        agregar_uint32_a_paquete(p_instruccion, file_size);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);
        respuesta = recibir_operacion(socket_storage);
        if(respuesta==ALL_OK){
            log_debug(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);
        }
        else{
            err_instruccion(respuesta);
            return 0;
        }         
        break;

    case WRITE: 
        direccion_base = atoi(instruccion[2]);
        contenido = instruccion[3];
        respuesta = acceso_memoria(file_name,file_tag,direccion_base,ESCRITURA,0,contenido);
         if(respuesta==ALL_OK){
            log_debug(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);
            log_info(logger, "## Query %d: Acción: ESCRIBIR - Dirección Física: %d - Valor: %s.", query->id, direccion_base, contenido);
        }else{
            err_instruccion(respuesta);
            return 0;
        }      
        break;      

    case READ: 
        direccion_base = atoi(instruccion[2]);
        tamanio_lectura = atoi(instruccion[3]); 
        respuesta = acceso_memoria(file_name,file_tag,direccion_base,LECTURA,tamanio_lectura,NULL);
        if(respuesta==ALL_OK){
            log_debug(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);
            log_info(logger, "## Query %d: Acción: LEER - Dirección Física: %d - Valor: %d bytes.",query->id, direccion_base, tamanio_lectura);
        }
        else{
            err_instruccion(respuesta);
            return 0;
        }         
        break;        

    case TAG:
        char* archivo_destino[2]= {0};
        separar_segun_delimitador(instruccion[2],archivo_destino,":");
        char* file_name_dest = archivo_destino[0];
        char* file_tag_dest = archivo_destino[1];
        
        p_instruccion = crear_paquete(TAG_FILE);
        agregar_a_paquete(p_instruccion, file_name, strlen(file_name) + 1);
        agregar_a_paquete(p_instruccion,file_tag, strlen(file_tag) + 1);
        agregar_a_paquete(p_instruccion, file_name_dest, strlen(file_name_dest) + 1);
        agregar_a_paquete(p_instruccion,file_tag_dest, strlen(file_tag_dest) + 1);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);

        respuesta = recibir_operacion(socket_storage);
        if(respuesta==ALL_OK){
            log_debug(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);
        }
        else{
            err_instruccion(respuesta);
            return 0;
        } 
        break;
        
    case COMMIT: // incompleta
        enviar_paginas_modificadas(file_name,file_tag);
        p_instruccion = crear_paquete(COMMIT_TAG);
        agregar_a_paquete(p_instruccion, file_name, strlen(file_name) + 1);
        agregar_a_paquete(p_instruccion,file_tag, strlen(file_tag) + 1);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);

        respuesta = recibir_operacion(socket_storage);
        if(respuesta==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);

        }
        else{
            err_instruccion(respuesta);
            return 0;
        }         
        break;

    case FLUSH: 
        respuesta = enviar_paginas_modificadas(file_name,file_tag);
        if(respuesta==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);

        }
        else{
            err_instruccion(respuesta);
            return 0;
        }         
        break;
    case DELETE:
        p_instruccion = crear_paquete(DELETE_TAG);
        agregar_a_paquete(p_instruccion, file_name, strlen(file_name) + 1);
        agregar_a_paquete(p_instruccion,file_tag, strlen(file_tag) + 1);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);

        respuesta = recibir_operacion(socket_storage);
        if(respuesta==ALL_OK){
            log_debug(logger,"## Query %d: - Instrucción realizada: %s",query->id,instruccion[0]);
        }
        else{
            err_instruccion(respuesta);
            return 0;
        }    
        break;
    case END:
        enviar_paginas_modificadas_end();
        p_instruccion = crear_paquete(TERMINAR_QUERY_STORAGE);
        agregar_a_paquete(p_instruccion, "OK", 3);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);
        recibir_handshake(socket_storage);

        t_paquete* paquete_master = crear_paquete(FINALIZAR_QUERY_A_MASTER);
        agregar_uint32_a_paquete(paquete_master,query->id);
        enviar_paquete(paquete_master,socket_master);
        eliminar_paquete(paquete_master);
        break;
        
    case INVALID:
        log_warning(logger,"No se reconoce operacion: %s", instruccion[0]);
        return 0;
    default:
        break;
    }
    return 1;
}


void err_instruccion(int interrupcion_recibida){
    log_warning(logger,"Llego una interrupcion de storage");
    switch (interrupcion_recibida)
    {
    case NO_FILE:
        enviar_interrupcion("Una operación quiere realizar una acción sobre un File:Tag que no existe");
        break;
    case FILE_EXIST:
        enviar_interrupcion("La operación CREATE o la operación TAG intentan crear un un File:Tag que ya existen.");
        break;
    case NO_STORAGE:
        enviar_interrupcion("Al intentar asignar un nuevo bloque físico, no se encuentra ninguno disponible.");
        break;
    case BLOCKED_WRITE:
        enviar_interrupcion("Una query intenta escribir o truncar un File:Tag que se encuentre en estado COMMITED.");
        break;
    case NO_TAG_STORAGE:
        enviar_interrupcion("Una query intenta leer o escribir por fuera del tamaño del File:Tag.");
        break;   
    case NO_OK:
        log_error(logger,"error de storage no reconocido");
    default:
        log_warning(logger,"no se entendio la respuesta de storage");
        break;
    }
}

void enviar_interrupcion(char* mensaje){
     t_paquete* paquete = crear_paquete(INTERRUPCION_DESDE_WORKER);
     agregar_a_paquete(paquete,mensaje,strlen(mensaje) + 1);
     enviar_paquete(paquete,socket_master);
     eliminar_paquete(paquete);

    t_paquete* p_instruccion = crear_paquete(TERMINAR_QUERY_STORAGE);
    agregar_a_paquete(p_instruccion, "OK", 3);
    enviar_paquete(p_instruccion,socket_storage);
    eliminar_paquete(p_instruccion);
    recibir_handshake(socket_storage);
}

static instruccion_map tabla_instrucciones[] = {
    {"CREATE", CREATE},
    {"TRUNCATE", TRUNCATE},
    {"WRITE", WRITE},
    {"READ", READ},
    {"TAG", TAG},
    {"COMMIT", COMMIT},
    {"FLUSH", FLUSH},
    {"DELETE", DELETE},
    {"END", END}
};


//9 invalid
tipo_instruccion obtener_tipo_instruccion(char* token) {
    int cantidad = sizeof(tabla_instrucciones) / sizeof(tabla_instrucciones[0]);
    for (int i = 0; i < cantidad; i++) {

        if (strcmp(token, tabla_instrucciones[i].nombre) == 0) {
            return tabla_instrucciones[i].tipo;
        }
    }
    return INVALID;
}

void separar_segun_delimitador(char* linea,char* palabra[],char* delimitador){
    char* token = strtok(linea,delimitador);
    int i=0;

    while (token != NULL) {
        if(token[strlen(token) - 1] == '\n'){
            printf("modifique el salto de %s",token); 
            token[strlen(token) - 1] = '\0';
        }
        palabra[i] = token;
        token = strtok(NULL, " \n");
        i++;
    }
}

void recorrer_array(char* array[]){
    for (int j = 0; j < 5; j++) {
        if (array[j] != NULL) {
            printf("Token %d: %s\n", j, array[j]);
        }
    }
}

// bool hay_interrupcion(){

    
//     fd_set readfds;
//     FD_ZERO(&readfds);
//     FD_SET(socket_master, &readfds);

//     struct timeval timeout;
//     timeout.tv_sec = 0;
//     timeout.tv_usec = 0; // no esperar

//     int ready = select(socket_master + 1, &readfds, NULL, NULL, &timeout);
//     if (ready > 0 && FD_ISSET(socket_master, &readfds)) {
//         uint32_t op_code;
//         int bytes = recv(socket_master,&op_code,sizeof(uint32_t),MSG_WAITALL);

//         if(bytes == sizeof(uint32_t) && op_code == INTERRUPCION_DESDE_MASTER){
//                 return true;
//         }
//         else
//             return false;
//     }
// }

bool hay_interrupcion(void) {
    uint32_t op;

    if (!try_peek_u32(socket_master, &op)) return false;

    if (op != INTERRUPCION_DESDE_MASTER) return false;

    // consumo
    recv(socket_master, &op, sizeof(op), MSG_WAITALL);
    return true;
}
static bool try_peek_u32(int fd, uint32_t* out) {
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);

    struct timeval tv = { .tv_sec = 0, .tv_usec = 0 };
    int r = select(fd + 1, &rfds, NULL, NULL, &tv);
    if (r <= 0) return false;

    ssize_t n = recv(fd, out, sizeof(*out), MSG_PEEK | MSG_DONTWAIT);
    return n == sizeof(*out);
}


void devolver_query(op_code op){
    //si es interrupcion -> mencionar motivo

    t_paquete* paquete = crear_paquete(op);
    agregar_uint32_a_paquete(paquete, query->id);
    agregar_uint32_a_paquete(paquete, query->pc);
    // if(op == INTERRUPCION_DESDE_WORKER){
    //     char* motivo = "MOTIVO";
    //     agregar_a_paquete(paquete, motivo, strlen(motivo) +  1);
    // } 
    enviar_paquete(paquete, socket_master);
    eliminar_paquete(paquete);

}

static void drenar_interrupciones(void) {
    uint32_t op;
    while (try_peek_u32(socket_master, &op) && op == INTERRUPCION_DESDE_MASTER) {
        recv(socket_master, &op, sizeof(op), MSG_WAITALL);
    }
}



