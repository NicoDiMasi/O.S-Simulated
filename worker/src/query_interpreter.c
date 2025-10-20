#include "query_interpreter.h"






void query_interpreter(char* query_path,int pc){
        
    //int erratas;
    int valor_para_sincronizar_pc = 0;
    instruccion *inst = NULL;
    (void)inst;
    inst = malloc((sizeof(instruccion)));

    FILE* fp = fopen(query_path,"r+");
    char *line = NULL;
    size_t size = 0;
    ssize_t read;
    if (!fp){
        perror("File opening failed");
    }



    // if(EJECUTAR_QUERY == recibir_operacion(socket_master)){

    //     erratas = recv(socket_master, &inst.query_number, sizeof(int), MSG_WAITALL);
    //     if(erratas <= 0)
    //         log_error(logger,"Error en el recibimiento de query");
    // }

    //log_info(logger,"Abrir archivo con path: %s/%d.query", pathQuerys, inst.query_number);
    //leer_archivo(&inst/*, path*/);


    
    //proceso linea x linea de la query y tomo la instruccion
    while ((read = getline(&line, &size, fp)) != -1) {

        if(line[0] != '\n' && valor_para_sincronizar_pc == pc){
            inst = procesar_linea(line,pc);
            pc++;
        }
        //printf("%d",inst->tipo_inst);
        valor_para_sincronizar_pc++;
    }

    free(line);   // liberar el buffer al final
    fclose(fp);
}


instruccion* procesar_linea(char* linea,int pc){
    t_paquete* paquete_instruccion;
    char* palabras[5] = {0};
    char* archivo[2]= {0};
    instruccion *inst = NULL;
    inst = malloc((sizeof(instruccion)));

    //armo el array con las palabras
    separar_segun_delimitador(linea,palabras," ");
    
    //recorrer_array(palabras);
    //armo el archivo con un espacio para su nombre y el otro para su tag
    separar_segun_delimitador(palabras[1],archivo,":");
    inst->tipo_inst = palabras[0];
     log_info(logger,"## Query %i: FETCH - Program Counter: %i - %s",query_id,pc,inst->tipo_inst);
    
    //separo el caso end ya que es el unico que no usa nombre de archivo y tag
    if(obtener_tipo_instruccion(palabras[0])==END){
        enviar_handshake(socket_master,FINALIZAR_QUERY);
        return inst;
    }

    inst->file_name = archivo[0];
    inst->tag = atoi(archivo[1]);
    //y bueno dsp ir completando la inst, y mas adelante hacer cosas con esa inst

    switch (obtener_tipo_instruccion(palabras[0])) {

    case CREATE:
           paquete_instruccion = crear_paquete(CREATE_FILE);
           agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
           agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
           enviar_paquete(paquete_instruccion,socket_storage);
           eliminar_paquete(paquete_instruccion);
           if(recibir_handshake(socket_storage)==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
        }
        else{
            log_error(logger,"no se pudo ejecutar la instruccion");
        } 
        return inst;
        break;
    case TRUNCATE:
        inst->tamanio = atoi(palabras[2]);
           paquete_instruccion = crear_paquete(TRUNCATE_FILE);
           agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
           agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
           agregar_uint32_a_paquete(paquete_instruccion,inst->tamanio);
           enviar_paquete(paquete_instruccion,socket_storage);
           eliminar_paquete(paquete_instruccion);
           if(recibir_handshake(socket_storage)==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
            }
            else{
                log_error(logger,"no se pudo ejecutar la instruccion");
            } 
        return inst;
        break;
    case WRITE:
        inst->direccion_base = atoi(palabras[2]);
        inst->contenido = palabras[3];
        return inst;
        break;
    case READ:
        inst->direccion_base = atoi(palabras[2]);
        inst->tamanio = atoi(palabras[3]);
        return inst;
        break;
    case TAG:
        char* archivo_destino[2]= {0};
        separar_segun_delimitador(palabras[2],archivo_destino,":");
        inst->file_destino = archivo_destino[0];
        inst->tag_destino = atoi(archivo_destino[1]);
        paquete_instruccion = crear_paquete(TAG_FILE);
        agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
        agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
        agregar_a_paquete(paquete_instruccion,inst->file_destino,sizeof(inst->file_destino));
        agregar_uint32_a_paquete(paquete_instruccion,inst->tag_destino);
        enviar_paquete(paquete_instruccion,socket_storage);
        eliminar_paquete(paquete_instruccion);
        if(recibir_handshake(socket_storage)==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
        }
        else{
            log_error(logger,"no se pudo ejecutar la instruccion");
        } 
        return inst;
        break;
    case COMMIT:
        paquete_instruccion = crear_paquete(COMMIT_TAG);
        agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
        agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
        enviar_paquete(paquete_instruccion,socket_storage);
        eliminar_paquete(paquete_instruccion);
        if(recibir_handshake(socket_storage)==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
        }
        else{
            log_error(logger,"no se pudo ejecutar la instruccion");
        } 
       return inst;
        break;
    case FLUSH:
        return inst;
        break;
    case DELETE:
        paquete_instruccion = crear_paquete(DELETE_TAG);
        agregar_a_paquete(paquete_instruccion,inst->file_name,sizeof(inst->file_name));
        agregar_uint32_a_paquete(paquete_instruccion,inst->tag);
        enviar_paquete(paquete_instruccion,socket_storage);
        eliminar_paquete(paquete_instruccion);
        if(recibir_handshake(socket_storage)==ALL_OK){
            log_info(logger,"## Query %d: - Instrucción realizada: %s",query_id,inst->tipo_inst);
        }
        else{
            log_error(logger,"no se pudo ejecutar la instruccion");
        }      
        return inst;
        break;
    case INVALID:
        printf("No se reconoce operacion: %s\n", palabras[0]);
    default:
        break;
    } 

    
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

