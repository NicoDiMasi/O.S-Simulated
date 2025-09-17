#include "query_interpreter.h"






void query_interpreter(){


    //int erratas;

    instruccion *inst;

    // if(EJECUTAR_QUERY == recibir_operacion(socket_master)){

    //     erratas = recv(socket_master, &inst.query_number, sizeof(int), MSG_WAITALL);
    //     if(erratas <= 0)
    //         log_error(logger,"Error en el recibimiento de query");
    // }

    //log_info(logger,"Abrir archivo con path: %s/%d.query", pathQuerys, inst.query_number);
    //leer_archivo(&inst/*, path*/);

    FILE* fp = fopen("query_mock.txt","r+");
    char *line = NULL;
    size_t size = 0;
    ssize_t read;
    
    if (!fp){
        perror("File opening failed");
    }

    while ((read = getline(&line, &size, fp)) != -1) {
        //printf("Leí %zd chars: %s", read, line);

        inst = procesar_linea(line);
    }

    free(line);   // liberar el buffer al final
    fclose(fp);
}


instruccion* procesar_linea(char* linea){

    char *token = strtok(linea, " ");
    char* array_tokens[5] = {0};
    int i=0;

 

    while (token != NULL) {
        array_tokens[i] = token;
        token = strtok(NULL, " \n");
        i++;
    }   

    instruccion *inst;

    recorrer_array(array_tokens);

    //y bueno dsp ir completando la inst, y mas adelante hacer cosas con esa inst
    switch (obtener_tipo_instruccion(array_tokens[0])) {
    case CREATE:
        printf("lokitaa\n");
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
        break;
    case FLUSH:
        break;
    case DELETE:
        break;
    case END:
        break;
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

tipo_instruccion obtener_tipo_instruccion(char* token) {
    int cantidad = sizeof(tabla_instrucciones) / sizeof(tabla_instrucciones[0]);
    for (int i = 0; i < cantidad; i++) {
        if (strcmp(token, tabla_instrucciones[i].nombre) == 0) {
            return tabla_instrucciones[i].tipo;
        }
    }
    return INVALID;
}



void recorrer_array(char* array[]){
    for (int j = 0; j < 5; j++) {
        if (array[j] != NULL) {
            printf("Token %d: %s\n", j, array[j]);
        }
    }
}



