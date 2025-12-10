#include "include/storage.h"

int crear_file(char* nombre, char* nombre_tag){
    char path[PATH_MAX];
    char path_tag[PATH_MAX];
    snprintf(path, PATH_MAX, "%s/files/%s", directorio_raiz, nombre);
    snprintf(path_tag, PATH_MAX, "%s/files/%s/%s", directorio_raiz, nombre, nombre_tag);
    

    // Chequeo si existe el file, de no ser asi lo creo
    if((access(path, F_OK) != -1)){
        // Chequeo si existe el tag, de existir da error
        log_error(storage_logger, "El archivo %s ya existe", nombre_tag);
        return EXIT_FAILURE;
    }

    if(!mkdir(path, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del file %s", nombre);
        exit(EXIT_FAILURE);
    }
    // Creo el tag con su metadata
    if(!mkdir(path_tag, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }
    
    char logical_blocks[PATH_MAX];
    snprintf(logical_blocks, PATH_MAX, "%s/logical_blocks", path_tag);

    if(!mkdir(logical_blocks, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del directorio de logical blocks del tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }
    
    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", path_tag);
    FILE* metadata = fopen(path_metadata, "w");

    if(metadata){
        fwrite(DEF_METADATA, strlen(DEF_METADATA), 1, metadata);
        fclose(metadata);
    } else{
        log_error(storage_logger, "Error al crear el archivo de metadata para el tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }

    pthread_mutex_t* nuevo_mutex = malloc(sizeof(pthread_mutex_t));
    char key_dicconario[PATH_MAX];
    snprintf(key_dicconario, PATH_MAX, "%s - %s", nombre, nombre_tag);

    dictionary_put(diccionario_mutex_tags, key_dicconario, nuevo_mutex);

    return EXIT_SUCCESS;
}

int truncado_initial_file(void){

    char path_file[PATH_MAX];
    snprintf(path_file, PATH_MAX, "%s/files/initial_file", directorio_raiz);
    
    char path_tag[PATH_MAX];
    snprintf(path_tag, PATH_MAX, "%s/BASE", path_file);

    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", path_tag);

    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    t_config* metadata = config_create(path_metadata);
    config_set_value(metadata, "TAMANIO", string_itoa(block_size));
    config_set_value(metadata, "BLOCKS", "[0]");
    config_set_value(metadata, "ESTADO", "COMMITED");
    config_save(metadata);
    config_destroy(metadata);

    crear_bloques_logicos(block_size, path_tag, 1);

    char path_bl[PATH_MAX];
    snprintf(path_bl, PATH_MAX, "%s/logical_blocks/000000.dat", path_tag);

    int bloque_fisico = asignar_bloque_fisico();

    char path_bf[PATH_MAX];
    snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

    log_debug(storage_logger, "BL = %s - BF = %s", path_bl, path_bf);


    return EXIT_SUCCESS;
}

int truncado_file(char* nombre_file, char* nombre_tag, int tamanio){

    if(strcmp(nombre_file, "initial_file") == 0){
        log_error(storage_logger, "Error. No se puede modificar el initial_file");
        return EXIT_FAILURE;
    }

    char path_file[PATH_MAX];
    snprintf(path_file, PATH_MAX, "%s/files/%s", directorio_raiz, nombre_file);

    if(access(path_file, F_OK) == -1){
        log_error(storage_logger, "Error, el archivo %s, que se quiere truncar, no existe", nombre_file);
        return EXIT_FAILURE;
    }
    
    char path_tag[PATH_MAX];
    snprintf(path_tag, PATH_MAX, "%s/%s", path_file, nombre_tag);

    if(access(path_tag, F_OK) == -1){
        log_error(storage_logger, "Error, el tag %s del archivo %s, que se quiere truncar, no existe", nombre_tag, nombre_file);
        return EXIT_FAILURE;
    }

    char key_diccionario[PATH_MAX];
    snprintf(key_diccionario, PATH_MAX, "%s - %s", nombre_file, nombre_tag);
    pthread_mutex_lock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", path_tag);

    t_config* metadata = config_create(path_metadata);

    int actual_size = config_get_int_value(metadata, "TAMANIO");
    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    if(tamanio == 0){
        char remove_logical_blocks[PATH_MAX];
        snprintf(remove_logical_blocks, PATH_MAX, "rm -rf %s/logical_blocks/*", path_tag);
        system(remove_logical_blocks);

        config_set_value(metadata, "TAMANIO", "0");
        config_set_value(metadata, "BLOCKS", "[]");
        config_save(metadata);
        config_destroy(metadata);

    }else if(tamanio > actual_size){
        int block_q = (int) ceil((double) (tamanio - actual_size)/block_size);

        crear_bloques_logicos(block_size, path_tag, block_q);

        int index = 0;

        char* nueva_lista = strdup(config_get_string_value(metadata, "BLOCKS"));

        for(int i = 0; i < block_q; i++){
            char* vieja = nueva_lista;
            nueva_lista = formatear_lista_config(0, vieja, index++);
            free(vieja);
        }

        config_set_value(metadata, "TAMANIO", string_itoa(tamanio));
        config_set_value(metadata, "BLOCKS", nueva_lista);
        config_save(metadata);
        config_destroy(metadata);

        free(nueva_lista);

    }else{
        int tamanio_lista = tamanio_lista_blocks(config_get_string_value(metadata, "BLOCKS"));

        int block_q = (int) ceil((double) (actual_size - tamanio)/block_size);

        char remove_logical_blocks[PATH_MAX];
        
        char* nueva_lista = strdup(config_get_string_value(metadata, "BLOCKS"));

        for(int i = tamanio_lista; i > block_q; i--){
            snprintf(remove_logical_blocks, PATH_MAX, "rm -f %s/logical_blocks/%06d.dat", path_tag, i - 1);
            log_debug(storage_logger, "comando = %s", remove_logical_blocks);
            system(remove_logical_blocks);
            char* vieja = nueva_lista;
            nueva_lista = eliminar_ultimo_bloque_lista(vieja);
            free(vieja);
        }

        config_set_value(metadata, "TAMANIO", string_itoa(tamanio));
        config_set_value(metadata, "BLOCKS", nueva_lista);
        config_save(metadata);
        config_destroy(metadata);

        free(nueva_lista);
    }
    
    pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    return EXIT_SUCCESS;
}

int tag_de_file(char* nombre_file, char* tag_original, char* tag_destino){
    char* path_original = obtener_path_tag(nombre_file,tag_original);
    char* path_destino = obtener_path_tag(nombre_file,tag_destino);
    copiar_directorio(path_original,path_destino);
    //log_debug(storage_logger,"se copio el TAG:%s en el TAG:%s",tag_original,tag_destino);
    char path_metadata[PATH_MAX];
    snprintf(path_metadata,PATH_MAX,"%s/metadata.config",path_destino);
    t_config* metadata = config_create(path_metadata);
    char* lista_asignados = config_get_string_value(metadata, "BLOCKS");
    
    int i = 0;
    int bloque_fisico;
    char path_bl_org[PATH_MAX];
    char path_bl_dest[PATH_MAX];
    char path_bf[PATH_MAX];

    while(i <= 10000){
        snprintf(path_bl_org, PATH_MAX, "%s/logical_blocks/%06d.dat", path_original, i);
        FILE* bl_ptr = fopen(path_bl_org, "r");
        if(bl_ptr == NULL){
            break;
        }
        bloque_fisico = (lista_asignados, i);
        snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);
        snprintf(path_bl_dest, PATH_MAX, "%s/logical_blocks/%06d.dat", path_destino, i);
        linkear_bloques(path_bl_dest, path_bf);
        i++;
    }

    free(path_original);
    free(path_destino);
    //faltaria hacer los casos por si no funciona
    return EXIT_SUCCESS;
}

int lectura_bloque(char* nombre_file,char* tag,int numero_bloque,char* contenido){
    char path_tag = obtener_path_tag(nombre_file,tag);
    char path_bloque[PATH_MAX];
    snprintf(path_bloque,PATH_MAX,"%s/logical_blocks/%06d.dat",path_tag,numero_bloque);
    contenido = leer_archivo_completo(path_bloque);
    if(contenido<= 0){
        log_warning(storage_logger,"contenido de bloque vacio");
        return EXIT_FAILURE;
    }
    //log_debug(storage_logger,"##<QUERY_ID> - Bloque Lógico Leído %s:%s - Número de Bloque: %d",nombre_file,tag,numero_bloque);
    return EXIT_SUCCESS;
}

int eliminar_tag(char* nombre_file,char* tag){
     char path_tag = obtener_path_tag(nombre_file,tag);
     char path_metadata[PATH_MAX];
     snprintf(path_metadata,PATH_MAX,"%s/metadata.config",path_tag);
     t_config* metadata = config_create(path_metadata);
     char** bloques = config_get_array_value(metadata, "BLOQUES");
     config_destroy(metadata);
     char path_physical[PATH_MAX];
     char path_logical[PATH_MAX];
    // Recorre y convierte a int
    for (int i = 0; bloques[i] != NULL; i++) {
        int bloque_fisico = atoi(bloques[i]);
        snprintf(path_physical, PATH_MAX, "%s/physical_blocks/block%04d.dat", directorio_raiz,i);
        int bloque_libre = bloque_fisico_libre(path_physical);
        snprintf(path_logical, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag,i);
        if(bloque_libre == 0){
            //lo desvinculo del bloque fisico
            unlink(path_logical);
            //libero el espacio que consume (elimino el archivo)
            unlink(path_logical);
        }else if (bloque_fisico==1){            
            //lo desvinculo del bloque fisico
            unlink(path_logical);
            //libero el espacio que consume (elimino el archivo)
            unlink(path_logical);
            //tengo que marcar en el bitmap que esta libre
        }else{
            return EXIT_FAILURE;
        }
    }
    //elimino el path_metadata
    unlink(path_metadata);
    char path_dir_log[PATH_MAX];
    snprintf(path_dir_log, PATH_MAX, "%s/logical_blocks", path_tag);
    //elimino los directorios restantes
    eliminar_directorio(path_dir_log);
    eliminar_directorio(path_tag);
    return EXIT_SUCCESS;
}

int escritura_bloque(const char* file, const char* tag, int bloque_logico, char* contenido){

    if(strlen(contenido) > config_get_int_value(superblock_config, "BLOCK_SIZE")){
        log_error(storage_logger, "Error. El contenido a escribir es mayor que el tamaño del bloque");
        return EXIT_FAILURE;
    }

    char path_tag[PATH_MAX];
    snprintf(path_tag, PATH_MAX, "%s/files/%s/%s", directorio_raiz, file, tag);

    if(access(path_tag, F_OK) == -1){
        log_error(storage_logger, "Error. El tag no existe");
        return EXIT_FAILURE;
    }

    char path_bl[PATH_MAX];
    snprintf(path_bl, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    FILE* bl = fopen(path_bl, "r");

    if(bl == NULL){
        log_error(storage_logger, "Error. El tag %s no tiene el bloque logico %06d", tag, bloque_logico);
        return EXIT_FAILURE;
    }

    fclose(bl);

    char key_diccionario[PATH_MAX];
    snprintf(key_diccionario, PATH_MAX, "%s - %s", file, tag);
    pthread_mutex_lock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", path_tag);

    t_config* metadata = config_create(path_metadata);

    if(strcmp(config_get_string_value(metadata, "ESTADO"), "COMMITED") == 0){
        log_error(storage_logger, "Error. El tag %s se encuentra en estado COMMITED, no puede ser escrito", tag);
        return EXIT_FAILURE;
    }

    char path_bf[PATH_MAX];
    char* array_bloques_char = config_get_string_value(metadata, "BLOCKS");
    int bloque_fisico = bloque_fisico_en_indice(array_bloques_char, bloque_logico);

    if(bloque_fisico == 0){

        bloque_fisico = asignar_bloque_fisico();

        snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

        if(bloque_fisico == -1){
            return EXIT_FAILURE;
        }
        
        linkear_bloques(path_bl, path_bf);

        snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

        char* lista = formatear_lista_config(bloque_fisico, array_bloques_char, bloque_logico);

        config_set_value(metadata, "BLOCKS", lista);
        config_save(metadata);
        config_destroy(metadata);

    } else{

        snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

        struct stat info;

        if(stat(path_bf, &info) == -1){
            log_error(storage_logger, "Error al obtener las estadísticas del bloque fisico");
            exit(EXIT_FAILURE);
        }

        log_debug(storage_logger, "LINKS: %d", info.st_nlink);

        if(info.st_nlink > 2){
            bloque_fisico = asignar_bloque_fisico();
            log_debug(storage_logger, "BLOQUE FISICO: %d", bloque_fisico);
            imprimir_bitmap();

            snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

            if(bloque_fisico == -1){
                return EXIT_FAILURE;
            }

            linkear_bloques(path_bl, path_bf);

            snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

            char* lista = formatear_lista_config(bloque_fisico, array_bloques_char, bloque_logico);

            config_set_value(metadata, "BLOCKS", lista);
            config_save(metadata);
            config_destroy(metadata);

        }

            
    }

    FILE* bf_ptr = fopen(path_bf, "w");
    fwrite(contenido, strlen(contenido), 1, bf_ptr);
    fclose(bf_ptr);

    pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    return EXIT_SUCCESS;
}