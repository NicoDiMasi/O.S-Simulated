#include "include/storage.h"

void borrar_estructuras(char *directorio_raiz){
    char command[256];

    // Eliminar archivo bitmap.bin
    snprintf(command, sizeof(command), "rm -f %s/bitmap.bin", directorio_raiz);
    system(command);

    // Eliminar archivo blocks_hash_index.config
    snprintf(command, sizeof(command), "rm -f %s/blocks_hash_index.config", directorio_raiz);
    system(command);

    // Eliminar directorio physical_blocks y su contenido
    snprintf(command, sizeof(command), "rm -rf %s/physical_blocks", directorio_raiz);
    system(command);

    // Eliminar directorio files y su contenido
    snprintf(command, sizeof(command), "rm -rf %s/files", directorio_raiz);
    system(command);
}

void inicializar_estructuras(char *directorio_raiz){
    char *ruta_bitmap, *ruta_blocks_hash, *ruta_physical_blocks, *ruta_files;

    //creo los directorios
    ruta_bitmap = concatenate(directorio_raiz, "/bitmap.bin");
    ruta_blocks_hash = concatenate(directorio_raiz, "/blocks_hash_index.config");
    ruta_physical_blocks = concatenate(directorio_raiz, "/physical_blocks");
    ruta_files = concatenate(directorio_raiz, "/files");

    if(crear_bitmap(ruta_bitmap)){
        log_error(storage_logger,"Error al crear el bitmap.bin");
        exit(EXIT_FAILURE);
    };
    if(crear_block_hash(ruta_blocks_hash)){
        log_error(storage_logger,"Error al crear el blocks_hash_index.config");
        exit(EXIT_FAILURE);
    };
    if(crear_physical_blocks(ruta_physical_blocks)){
        log_error(storage_logger,"Error al crear el directorio physical_blocks");
        exit(EXIT_FAILURE);
    };
    if(crear_files(ruta_files)){
        log_error(storage_logger,"Error al crear el directorio files");
        exit(EXIT_FAILURE);
    };
}

int crear_bitmap(char* ruta_bitmap){
    FILE* ptr_f = fopen(ruta_bitmap,"w");
    if (ptr_f == NULL) {
        log_error(storage_logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }

    //contenido de bitmap.bin
    int cantidad_bloques = config_get_int_value(superblock_config,"FS_SIZE") / config_get_int_value(superblock_config,"BLOCK_SIZE");
    void* bitmap = malloc(cantidad_bloques/sizeof(char));
    memset(bitmap,0,cantidad_bloques/sizeof(char));
    fwrite(bitmap,1,cantidad_bloques/sizeof(char),ptr_f);
    free(bitmap);
    fclose(ptr_f);

    return 0;
}

int crear_block_hash(char* ruta_blocks_hash){
    FILE* ptr_f = fopen(ruta_blocks_hash,"w");
    if (ptr_f == NULL) {
        log_error(storage_logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }

    //contenido de block_hash_index.config

    fclose(ptr_f);

    return 0;
}

int crear_physical_blocks(char* ruta_physical_blocks){

    if(access(ruta_physical_blocks, F_OK) != -1) {
        log_debug(storage_logger,"El directorio ya existe: %s\n", ruta_physical_blocks);
    } else{
        if (mkdir(ruta_physical_blocks, 0777) == 0) {
            log_debug(storage_logger,"Directorio creado exitosamente: %s\n", ruta_physical_blocks);
        } else {
            log_error(storage_logger,"Error al crear el directorio");
            return -1;
        }
    }
    int cantidad_bloques = config_get_int_value(superblock_config,"FS_SIZE") / config_get_int_value(superblock_config,"BLOCK_SIZE");
    
    for(int i = 0; i < cantidad_bloques; i++){
        char* ruta_bloque = concatenate(ruta_physical_blocks, "/block");
        ruta_bloque = concatenate(ruta_bloque, string_itoa(i));
        ruta_bloque = concatenate(ruta_bloque, ".dat");
        FILE* ptr_f = fopen(ruta_bloque,"w");
        void* default_block = malloc(config_get_int_value(superblock_config,"BLOCK_SIZE"));
        memset(default_block,0,config_get_int_value(superblock_config,"BLOCK_SIZE"));
        fwrite(default_block,1,config_get_int_value(superblock_config,"BLOCK_SIZE"),ptr_f);
        free(default_block);
        if (ptr_f == NULL) {
            log_error(storage_logger,"Error al abrir o crear el archivo!\n");
            free(ruta_bloque);
            return -1; // Indica un error
        }
        fclose(ptr_f);
        free(ruta_bloque);
    }
    
    return 0;
}

int crear_files(char* ruta_files){

    if(access(ruta_files, F_OK) != -1) {
        log_debug(storage_logger,"El directorio ya existe: %s\n", ruta_files);
    } else{
            if (mkdir(ruta_files, 0777) == 0) {
            log_debug(storage_logger,"Directorio creado exitosamente: %s\n", ruta_files);
        } else {
            log_error(storage_logger,"Error al crear el directorio");
            return -1;
        }
    }
    return 0;
}

char* concatenate(const char* str1, const char* str2) {
    char* result = malloc(strlen(str1) + strlen(str2) + 1);
    if (result == NULL) {
        log_error(storage_logger,"Error al crear la cadena concatenada");
        return NULL;
    }
    strcpy(result, str1);
    strcat(result, str2);
    return result;
}