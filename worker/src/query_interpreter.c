#include "query_interpreter.h"






void query_interpreter(){
        
    //int erratas;
    instruccion *inst = NULL;
    (void)inst;
    inst = malloc((sizeof(instruccion)));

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
        //printf("%d",inst->tipo_inst);

    }

    free(line);   // liberar el buffer al final
    fclose(fp);
}


instruccion* procesar_linea(char* linea){

    char *token = strtok(linea, " ");
    char* palabras[5] = {0};
    char* archivo[2]= {0};
    int i=0;

 
    //armo el array con las palabras
    while (token != NULL) {
        if(token[strlen(token) - 1] == '\n'){
            printf("modifique el salto de %s",token); 
            token[strlen(token) - 1] = '\0';
        }
        palabras[i] = token;
        token = strtok(NULL, " \n");
        i++;
    }   

    instruccion *inst = NULL;
    inst = malloc((sizeof(instruccion)));

    inst->tipo_inst = obtener_tipo_instruccion(palabras[0]);
    //recorrer_array(palabras);
    //armo el archivo con un espacio para su nombre y el otro para su tag
    obtener_archivo(palabras[1],archivo);
    //y bueno dsp ir completando la inst, y mas adelante hacer cosas con esa inst

    switch (obtener_tipo_instruccion(palabras[0])) {

    case CREATE:
            printf("%s\n",palabras[0]);
            printf("%s\n",archivo[0]);
            printf("%s\n",archivo[1]);
        return inst;
        break;
    case TRUNCATE:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case WRITE:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case READ:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case TAG:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case COMMIT:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case FLUSH:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case DELETE:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
        break;
    case END:
        printf("%s\n",palabras[0]);
        printf("%s\n",archivo[0]);
        printf("%s\n",archivo[1]);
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

void obtener_archivo(char* linea,char* archivo[2]){
    char* token = strtok(linea,":");
    int i=0;

    while (token != NULL) {
        if(token[strlen(token) - 1] == '\n'){
            printf("modifique el salto de %s",token); 
            token[strlen(token) - 1] = '\0';
        }
        archivo[i] = token;
        token = strtok(NULL, " \n");
        i++;
    }
    return archivo;
}

void recorrer_array(char* array[]){
    for (int j = 0; j < 5; j++) {
        if (array[j] != NULL) {
            printf("Token %d: %s\n", j, array[j]);
        }
    }
}



