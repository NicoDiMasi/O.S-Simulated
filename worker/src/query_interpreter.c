#include "query_interpreter.h"






void query_interpreter(){
        
    int erratas = 0;
    (void) erratas;
    int valor_para_sincronizar_pc = 0;

    query = malloc(sizeof(query_t));
    query->query_path = malloc(256);

    //recibo query

    //solucion temporal la de TEST - luego implementar que el master orqueste el tema de las queries.
    uint32_t net = TEST;
    send(socket_master, &net, sizeof(uint32_t), 0);
    

    // char* valor = "hole";
    // t_paquete *paq_test = crear_paquete(TEST);
    // agregar_a_paquete(paq_test, &valor, strlen(valor) + 1);
    // enviar_paquete(paq_test,socket_master);
    // eliminar_paquete(paq_test);
    uint32_t op = recibir_operacion(socket_master);

    if(op == EJECUTAR_QUERY){
        uint32_t buffer_size;
        recv(socket_master, &buffer_size, sizeof(uint32_t), MSG_WAITALL);

        void* stream = malloc(buffer_size);
        recv(socket_master, stream, buffer_size, MSG_WAITALL);
        uint32_t tamanio_dato;

        int desplazamiento = 0;
        memcpy(&tamanio_dato, stream + desplazamiento, sizeof(uint32_t));
        desplazamiento += sizeof(uint32_t);

        memcpy(&query->query_id, stream + desplazamiento, tamanio_dato);
        desplazamiento += tamanio_dato;

    }

    sprintf(query->query_path, "%s/%d.query", config_global->path_queries, query->query_id);
    
    FILE* fp = fopen(query->query_path,"r+");
    char *line = NULL;
    size_t size = 0;
    ssize_t read;
    if (!fp){
        perror("File opening failed");
    }
    else{
        log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s",query->query_id, query->query_path);
    }
    
    int pc=0; // esto se lo vamos a tener que pedir a master junto al query_id

    //proceso linea x linea de la query y tomo la instruccion
    while ((read = getline(&line, &size, fp)) != -1) {

        if(line[0] != '\n' && valor_para_sincronizar_pc == pc){

            procesar_linea(line,pc);
            pc++;
        }
        //printf("%d",inst->tipo_inst);
        valor_para_sincronizar_pc++;
    }
    
    free(line);   // liberar el buffer al final
    fclose(fp);
    free(query->query_path);
    free(query);

} 


void procesar_linea(char* linea,int pc){

    char* instruccion[5] = {0};
    char* archivo[2]= {0};
    int respuesta;
    //armo el array con las instruccion
    separar_segun_delimitador(linea,instruccion," ");
    
    //recorrer_array(instruccion);
    //armo el archivo con un espacio para su nombre y el otro para su tag
    separar_segun_delimitador(instruccion[1],archivo,":");

    log_info(logger,"## Query %i: FETCH - Program Counter: %i - %s",query->query_id,pc,instruccion[0]);
    
    char* file_name = archivo[0];
    char* file_tag = archivo[1];


    //Interpreto la instruccion, reever 1 a 1. Luego, probar tambien 1 a 1 comunicacion con storage (modificando el query file)
    switch (obtener_tipo_instruccion(instruccion[0])) {
    case CREATE:
        t_paquete *p_instruccion;
        p_instruccion = crear_paquete(CREATE_FILE);
        agregar_a_paquete(p_instruccion,file_name,strlen(file_name) + 1);
        agregar_a_paquete(p_instruccion,file_tag,strlen(file_tag) + 1);
        enviar_paquete(p_instruccion,socket_storage);
        eliminar_paquete(p_instruccion);
        respuesta = recibir_handshake(socket_storage);
        if(respuesta==ALL_OK)
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query->query_id,instruccion[0]);
        else
            err_instruccion(respuesta);
        break;
    case TRUNCATE:
        
        break;
    case WRITE:
        
        break;
    case READ:
        
        break;
    case TAG:
        
        break;
    case COMMIT:
        
        return ;
        break;
    case FLUSH:
        return ;
        break;
    case DELETE:

        break;
    case END:

        break;
    case INVALID:
        printf("No se reconoce operacion: %s\n", instruccion[0]);
    default:
        break;
    } 
    // switch (obtener_tipo_instruccion(instruccion[0])) {

    // case CREATE:
    //        paquete_instruccion = crear_paquete(CREATE_FILE);
    //        agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
    //        agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
    //        enviar_paquete(paquete_instruccion,socket_storage);
    //        eliminar_paquete(paquete_instruccion);
    //        respuesta = recibir_handshake(socket_storage);
    //        if(respuesta==ALL_OK){
    //         log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
    //        }
    //        else{
    //         err_instruccion(respuesta);
    //        } 
    //     return inst;
    //     break;
    // case TRUNCATE:
    //     inst->tamanio = atoi(instruccion[2]);
    //        paquete_instruccion = crear_paquete(TRUNCATE_FILE);
    //        agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
    //        agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
    //        agregar_uint32_a_paquete(paquete_instruccion,inst->tamanio);
    //        enviar_paquete(paquete_instruccion,socket_storage);
    //        eliminar_paquete(paquete_instruccion);
    //        respuesta = recibir_handshake(socket_storage);
    //        if(respuesta==ALL_OK){
    //         log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
    //        }
    //        else{
    //         err_instruccion(respuesta);
    //        } 
    //     return inst;
    //     break;
    // case WRITE:
    //     inst->direccion_base = atoi(instruccion[2]);
    //     inst->contenido = instruccion[3];
    //     return inst;
    //     break;
    // case READ:
    //     inst->direccion_base = atoi(instruccion[2]);
    //     inst->tamanio = atoi(instruccion[3]);
    //     return inst;
    //     break;
    // case TAG:
    //     char* archivo_destino[2]= {0};
    //     separar_segun_delimitador(instruccion[2],archivo_destino,":");
    //     inst->file_destino = archivo_destino[0];
    //     inst->tag_destino = atoi(archivo_destino[1]);
    //     paquete_instruccion = crear_paquete(TAG_FILE);
    //     agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
    //     agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
    //     agregar_a_paquete(paquete_instruccion,inst->file_destino,sizeof(inst->file_destino));
    //     agregar_uint32_a_paquete(paquete_instruccion,inst->tag_destino);
    //     enviar_paquete(paquete_instruccion,socket_storage);
    //     eliminar_paquete(paquete_instruccion);
    //     respuesta = recibir_handshake(socket_storage);
    //     if(respuesta==ALL_OK){
    //         log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
    //     }
    //     else{
    //         err_instruccion(respuesta);
    //     } 
    //     return inst;
    //     break;
    // case COMMIT:
    //     paquete_instruccion = crear_paquete(COMMIT_TAG);
    //     agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
    //     agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
    //     enviar_paquete(paquete_instruccion,socket_storage);
    //     eliminar_paquete(paquete_instruccion);
    //     respuesta = recibir_handshake(socket_storage);
    //     if(respuesta==ALL_OK){
    //         log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
    //     }
    //     else{
    //         err_instruccion(respuesta);
    //     } 
    //    return inst;
    //     break;
    // case FLUSH:
    //     return inst;
    //     break;
    // case DELETE:
    //     paquete_instruccion = crear_paquete(DELETE_TAG);
    //     agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
    //     agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
    //     enviar_paquete(paquete_instruccion,socket_storage);
    //     eliminar_paquete(paquete_instruccion);
    //     respuesta = recibir_handshake(socket_storage);
    //     if(respuesta==ALL_OK){
    //         log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
    //     }
    //     else{
    //         err_instruccion(respuesta);
    //     }    
    //     return inst;
    //     break;
    // case INVALID:
    //     printf("No se reconoce operacion: %s\n", instruccion[0]);
    // default:
    //     break;
    // } 

    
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
    default:
        log_warning(logger,"no se entendio la respuesta de storage");
        break;
    }
}

void enviar_interrupcion(char* mensaje){
     t_paquete* paquete;
     enviar_handshake(socket_master,DEVOLVER_QUERY);
     paquete = crear_paquete(DEVOLVER_QUERY);
     agregar_a_paquete(paquete,mensaje,strlen(mensaje));
     enviar_paquete(paquete,socket_master);
     eliminar_paquete(paquete);
     free(paquete);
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



