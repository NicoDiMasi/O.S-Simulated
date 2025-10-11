#include "include/storage.h"

int crear_file(char* nombre, char* nombre_tag){
    const char* path = concatenate(config_get_string_value(config, "PUNTO_MONTAJE"), concatenate("/files/", nombre));
    const char* path_tag = concatenate(path, concatenate("/", nombre_tag));
    
    // Chequeo si existe el file, de no ser asi lo creo
    if(access(path, F_OK) != -1){
        // Chequeo si existe el tag, de existir da error
        if(access(path_tag, F_OK) != -1){
            log_error(storage_logger, "El tag %s del archivo %s ya existe", nombre_tag, path);
            return EXIT_FAILURE;
        }
    } else{
        if(!mkdir(path, 0755)){
            log_debug(storage_logger, "File Creado %s", path);
        } else{
            log_error(storage_logger, "Error en la creación del file %s", nombre);
            exit(EXIT_FAILURE);
        }
    }
    // Creo el tag con su metadata
    if(!mkdir(path_tag, 0755)){
            log_debug(storage_logger, "Tag creado %s:%s", nombre, nombre_tag);
        } else{
            log_error(storage_logger, "Error en la creación del tag %s", nombre_tag);
            exit(EXIT_FAILURE);
        }
        
    FILE* metadata = fopen(concatenate(path_tag, concatenate("/", "metadata.config")), "w");

    if(metadata){
        const char* lines = "TAMAÑO=0\nBLOCKS=[]\nESTADO=WORK_IN_PROGRESS";
        fwrite(lines, strlen(lines), 1, metadata);
        fclose(metadata);
        log_debug(storage_logger, "Metadata para tag %s creada", nombre_tag);
    } else{
        log_error(storage_logger, "Error al crear el archivo de metadata para el tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }

    return EXIT_SUCCESS;
}