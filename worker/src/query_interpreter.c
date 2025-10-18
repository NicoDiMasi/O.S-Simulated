#include "query_interpreter.h"






void query_interpreter(char* query_path){
        
    //int erratas;
    instruccion *inst = NULL;
    (void)inst;
    inst = malloc((sizeof(instruccion)));

    int pc = obtener_program_counter(query_path);
    FILE* fp = fopen("query_mock.txt","r+");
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

        if(line[0] != '\n')
            inst = procesar_linea(line);
            log_info(logger,"## Query <%i>: FETCH - Program Counter: <%i> - <%s>",query_id,pc,inst->tipo_inst);
        //printf("%d",inst->tipo_inst);

    }

    free(line);   // liberar el buffer al final
    fclose(fp);
}


instruccion* procesar_linea(char* linea){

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
    //separo el caso end ya que es el unico que no usa nombre de archivo y tag
    if(obtener_tipo_instruccion(palabras[0])==END){
        return inst;
    }

    inst->file_name = archivo[0];
    inst->tag = archivo[1];
    //y bueno dsp ir completando la inst, y mas adelante hacer cosas con esa inst

    switch (obtener_tipo_instruccion(palabras[0])) {

    case CREATE:
            
        return inst;
        break;
    case TRUNCATE:
        inst->tamanio = palabras[2];
        return inst;
        break;
    case WRITE:
        inst->direccion_base = palabras[2];
        inst->contenido = palabras[3];
        return inst;
        break;
    case READ:
        inst->direccion_base = palabras[2];
        inst->tamanio = palabras[3];
        return inst;
        break;
    case TAG:
        char* archivo_destino;
        separar_segun_delimitador(palabras[2],archivo_destino,":");
        inst->file_destino = archivo_destino[0];
        inst->tag_destino = archivo_destino[1];
        return inst;
        break;
    case COMMIT:
       
       return inst;
        break;
    case FLUSH:
        return inst;
        break;
    case DELETE:      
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

int obtener_program_counter(query_path){
    int pc = -1;
    char linea[256];
    FILE* ptr_f = fopen(config_global->path_queries,"a+");
    if (ptr_f == NULL) {
        printf("No se pudo abrir el archivo");
        return 1;
    }
    while (fgets(linea, sizeof(linea), ptr_f)) {
        if (strstr(linea, query_path)) {
            // Extraer el número al final de la línea
            char *numeroStr = strrchr(linea, ' ');
            if (numeroStr != NULL) {
                pc = atoi(numeroStr + 1);
            }
            break; 
        }
    }
    //si no se encontro el query 
    if(pc == -1){
        fseek(ptr_f, 0, SEEK_END);
        fprintf(ptr_f, "%s 0\n", query_path);
    }
    fclose(ptr_f);
    return pc;
}


