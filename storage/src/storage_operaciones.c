#include "include/storage.h"

int crear_file(char* nombre, char* nombre_tag){
    char* path = concatenate(config_get_string_value(config, "PUNTO_MONTAJE"), concatenate("/files/", nombre));
    char* path_tag = concatenate(path, concatenate("/", nombre_tag));

    // Chequeo si existe el file, de no ser asi lo creo
    if((access(path, F_OK) != -1)){
        // Chequeo si existe el tag, de existir da error
        log_error(storage_logger, "El archivo %s ya existe", nombre_tag);
        return EXIT_FAILURE;
    }

    if(!mkdir(path, 0755)){
        log_debug(storage_logger, "File Creado %s", path);
    } else{
        log_error(storage_logger, "Error en la creación del file %s", nombre);
        exit(EXIT_FAILURE);
    }
    // Creo el tag con su metadata
    if(!mkdir(path_tag, 0755)){
        log_debug(storage_logger, "Tag creado %s:%s", nombre, nombre_tag);
    } else{
        log_error(storage_logger, "Error en la creación del tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }
       
    if(!mkdir(concatenate(path_tag, concatenate("/", "logical_blocks")), 0755)){
        log_debug(storage_logger, "Logical blocks creado para el tag %s", nombre_tag);
    } else{
        log_error(storage_logger, "Error en la creación del directorio de logical blocks del tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }
        
    FILE* metadata = fopen(concatenate(path_tag, concatenate("/", "metadata.config")), "w");

    if(metadata){
        fwrite(DEF_METADATA, strlen(DEF_METADATA), 1, metadata);
        fclose(metadata);
        log_debug(storage_logger, "Metadata para tag %s creada", nombre_tag);
    } else{
        log_error(storage_logger, "Error al crear el archivo de metadata para el tag %s", nombre_tag);
        exit(EXIT_FAILURE);
    }

    free(path);
    free(path_tag);

    return EXIT_SUCCESS;
}

int truncado_file(char* nombre_file, char* nombre_tag, int tamanio){

    char* path_file = concatenate(config_get_string_value(config, "PUNTO_MONTAJE"), concatenate("/files/", nombre_file));
    char* path_tag = concatenate(path_file, concatenate("/", nombre_tag));
    t_list* lista_libres;

    // Asigno o desasigno bloques segun lo requerido
    if(tamanio > 0){
        int block_q = (int) ceil((double) tamanio/config_get_int_value(superblock_config, "BLOCK_SIZE"));
        lista_libres = asignar_bloques(path_file, path_tag, block_q);
        if(lista_libres == NULL){
            return EXIT_FAILURE;
        }
        
    }
    // Actualizo la metadata
    t_config* metadata = config_create(concatenate(path_tag, "/metadata.config"));
    int prev_size = config_get_int_value(metadata, "TAMANIO");
    int new_size = prev_size + tamanio;
    config_set_value(metadata, "TAMANIO", string_itoa(new_size));
    char* lista_formateada = formatear_lista_config(lista_libres, config_get_string_value(metadata, "BLOCKS"));
    log_debug(storage_logger, "LISTA LIBRES %s", lista_formateada);
    config_set_value(metadata, "BLOCKS", lista_formateada);
    config_save(metadata);
    config_destroy(metadata);

    free(lista_formateada);
    free(path_file);
    free(path_tag);
    return EXIT_SUCCESS;
}

t_list* asignar_bloques(char* path_file, char* path_tag, int block_q){

    int fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    int cantidad_bloques = fs_size / block_size;
    int bitmap_size = cantidad_bloques / 8;

    char* bitmap_path = concatenate(config_get_string_value(config, "PUNTO_MONTAJE"), "/bitmap.bin");
    int fd = open(bitmap_path, O_RDWR);
    if (fd == -1) {
        log_error(storage_logger, "Error al crear el descriptor de archivo");
        exit(EXIT_FAILURE);
    }

    uint8_t* bitmap = mmap(NULL, bitmap_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (bitmap == MAP_FAILED) {
        log_error(storage_logger, "Error al mapear el archivo a memoria");
        close(fd);
        exit(EXIT_FAILURE);
    }

    t_list* lista_libres = list_create();
    int libres = 0;

    for(int i = 0; i < bitmap_size; i++){
        size_t byte_index = i / 8;
        size_t bit_index = i % 8;

        bool ocupado = (bitmap[byte_index] >> bit_index) & 1;

        if(!ocupado){
            list_add(lista_libres, i);
            libres++;
            if(libres == block_q){
                break;
            }
        }
    }

    if(libres < block_q){
        log_error(storage_logger, "No hay suficientes bloques libres");
        munmap(bitmap, bitmap_size);
        free(bitmap_path);
        return NULL;
    }


        
    munmap(bitmap, bitmap_size);
    free(bitmap_path);

    return lista_libres;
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