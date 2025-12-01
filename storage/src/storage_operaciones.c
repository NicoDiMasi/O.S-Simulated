#include "include/storage.h"

int crear_file(char* nombre, char* nombre_tag){
    char* punto_montaje = config_get_string_value(config, "PUNTO_MONTAJE");
    char path[PATH_MAX];
    char path_tag[PATH_MAX];
    snprintf(path, PATH_MAX, "%s/files/%s", punto_montaje, nombre);
    snprintf(path_tag, PATH_MAX, "%s/files/%s/%s", punto_montaje, nombre, nombre_tag);
    

    // Chequeo si existe el file, de no ser asi lo creo
    if((access(path, F_OK) != -1)){
        // Chequeo si existe el tag, de existir da error
        log_error(storage_logger, "El archivo %s ya existe", nombre_tag);
        return EXIT_FAILURE;
    }

    if(!mkdir(path, 0755)){
        //log_debug(storage_logger, "File Creado %s", path);
    } else{
        log_error(storage_logger, "Error en la creación del file %s", nombre);
        exit(EXIT_FAILURE);
    }
    // Creo el tag con su metadata
    if(!mkdir(path_tag, 0755)){
        //log_debug(storage_logger, "Tag creado %s:%s", nombre, nombre_tag);
    } else{
        log_error(storage_logger, "Error en la creación del tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }
    
    char logical_blocks[PATH_MAX];
    snprintf(logical_blocks, PATH_MAX, "%s/logical_blocks", path_tag);

    if(!mkdir(logical_blocks, 0755)){
        //log_debug(storage_logger, "Logical blocks creado para el tag %s", nombre_tag);
    } else{
        log_error(storage_logger, "Error en la creación del directorio de logical blocks del tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }
    
    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", logical_blocks);
    FILE* metadata = fopen(concatenate(path_tag, concatenate("/", "metadata.config")), "w");

    if(metadata){
        fwrite(DEF_METADATA, strlen(DEF_METADATA), 1, metadata);
        fclose(metadata);
        //log_debug(storage_logger, "Metadata para tag %s creada", nombre_tag);
    } else{
        log_error(storage_logger, "Error al crear el archivo de metadata para el tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }

    return EXIT_SUCCESS;
}

int truncado_file(char* nombre_file, char* nombre_tag, int tamanio){

    if(strcmp(nombre_file, "initial_file") == 0){
        log_error(storage_logger, "Error. No se puede eliminar el initial_file");
        return EXIT_FAILURE;
    }
    char path_file[PATH_MAX];
    snprintf(path_file, PATH_MAX, "%s/files/%s", config_get_string_value(config, "PUNTO_MONTAJE"), nombre_file);
    
    char path_tag[PATH_MAX];
    snprintf(path_tag, PATH_MAX, "%s/%s", path_file, nombre_tag);

    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", path_tag);
    t_config* metadata = config_create(path_metadata);

    int actual_size = config_get_int_value(metadata, "TAMANIO");

    config_destroy(metadata);

    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    if(tamanio == 0){

        return EXIT_SUCCESS;
    } else if(tamanio > actual_size){
        int block_q = (int) ceil((double) (tamanio - actual_size)/block_size);
        crear_bloques_logicos(block_size, path_tag, block_q);
    }
    return EXIT_SUCCESS;
}

t_list* asignar_bloques(char* path_file, char* path_tag, int block_q){

    // int fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    // int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    

    
    
    // if(libres < block_q){
    //     log_error(storage_logger, "No hay suficientes bloques libres");
    //     bitarray_destroy(bitmap_array);
    //     fclose(bitmap);
    //     return NULL;
    // }

    

    // crear_bloques_logicos(lista_libres, block_size, path_tag);

    // return lista_libres;
}

char* formatear_lista_config(t_list* lista, char* lista_asignados){
    int buffer_size = list_size(lista) * 13 + 3 + strlen(lista_asignados);
    char* result = malloc(buffer_size);

    char* cierre = strchr(lista_asignados, ']');
    if (cierre) {
        int prefix_len = cierre - lista_asignados;
        strncpy(result, lista_asignados, prefix_len);
        result[prefix_len] = '\0';
    } else {
        strcpy(result, lista_asignados);
    }

    if (strlen(result) > 1 && result[strlen(result) - 1] != '[') {
        strcat(result, ", ");
    }

    for (int i = 0; i < list_size(lista); i++) {
        char temp[16];
        sprintf(temp, "%d", list_get(lista, i));
        strcat(result, temp);
        if (i < list_size(lista) - 1){
            strcat(result, ", ");
        }
    }
    strcat(result, "]");

    return result;
}

void crear_bloques_logicos(int block_size, char* path_tag, int block_q){

    char path_physical[PATH_MAX];
    char path_logical[PATH_MAX];
    char* metadata_path = concatenate(path_tag, "/metadata.config");
    t_config* metadata = config_create(metadata_path);
    int offset = (int) ceil((double) config_get_int_value(metadata, "TAMANIO")/block_size);
    config_destroy(metadata);
    free(metadata_path);
    log_debug(storage_logger,"%s", config_get_string_value(config, "PUNTO_MONTAJE"));
    snprintf(path_physical, PATH_MAX, "%s/physical_blocks/block0.dat", config_get_string_value(config, "PUNTO_MONTAJE"));

    for (int i = 0; i < block_q; i++) {
        snprintf(path_logical, PATH_MAX, "%s/logical_blocks/%d.dat", path_tag, offset + i);
        log_debug(storage_logger, "Physical block = %s - Logical block = %s", path_physical, path_logical);

        if (link(path_physical, path_logical) == -1) {
            log_error(storage_logger, "Error al crear los bloques lógicos");
            exit(EXIT_FAILURE);
        }

    }
}