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
    if(punto_montaje(directorio_raiz)){
        log_error(storage_logger,"Error al crear/encontrar el directorio raiz");
        exit(EXIT_FAILURE);
    }
    ruta_bitmap = concatenate(directorio_raiz, "/bitmap.bin");
    ruta_blocks_hash = concatenate(directorio_raiz, "/blocks_hash_index.config");
    ruta_physical_blocks = concatenate(directorio_raiz, "/physical_blocks");
    ruta_files = concatenate(directorio_raiz, "/files");
   
    int tam_bloque = config_get_int_value(superblock_config,"BLOCK_SIZE");
    int cantidad_bloques = config_get_int_value(superblock_config,"FS_SIZE") / tam_bloque;

    char bloques[cantidad_bloques][tam_bloque];

    if(crear_bitmap(ruta_bitmap,cantidad_bloques)){
        log_error(storage_logger,"Error al crear el bitmap.bin");
        exit(EXIT_FAILURE);
    }
    if(crear_block_hash(ruta_blocks_hash,cantidad_bloques,tam_bloque,bloques)){
        log_error(storage_logger,"Error al crear el blocks_hash_index.config");
        exit(EXIT_FAILURE);
    }
    if(crear_physical_blocks(ruta_physical_blocks,cantidad_bloques,tam_bloque)){
        log_error(storage_logger,"Error al crear el directorio physical_blocks");
        exit(EXIT_FAILURE);
    }
    if(crear_files(ruta_files)){
        log_error(storage_logger,"Error al crear el directorio files");
        exit(EXIT_FAILURE);
    }
}

int punto_montaje(char* directorio_raiz){

    if(access(directorio_raiz, F_OK) != -1) {
        log_debug(storage_logger,"El directorio ya existe: %s\n", directorio_raiz);
    } else{
            if (mkdir(directorio_raiz, 0777) == 0) {
            log_debug(storage_logger,"Directorio creado exitosamente: %s\n", directorio_raiz);
        } else {
            log_error(storage_logger,"Error al crear el directorio");
            return -1;
        }
    }
    return 0;
}


int crear_bitmap(char* ruta_bitmap,int cantidad_bloques){
    FILE* ptr_f;
    ptr_f = fopen(ruta_bitmap,"wb");
    if (ptr_f == NULL) {
        log_error(storage_logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }

    //contenido de bitmap.bin
    void* bitmap = malloc(cantidad_bloques/sizeof(char));
    memset(bitmap,0,cantidad_bloques/sizeof(char));
    fwrite(bitmap,1,cantidad_bloques/sizeof(char),ptr_f);
    free(bitmap);
    fclose(ptr_f);
    return 0;
}

int crear_block_hash(char* ruta_blocks_hash,int cantidad_bloques,int tam_bloque,char bloques[][tam_bloque]){
    FILE* ptr_f = fopen(ruta_blocks_hash,"w");
    if (ptr_f == NULL) {
        log_error(storage_logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }
    char* id;
    char mensaje[20];
    for(int i = 0;cantidad_bloques>=i;i++){
        if(esta_ocupado(cantidad_bloques)){
            id = crypto_md5(bloques[i],sizeof(config_get_int_value(superblock_config,"BLOCK_SIZE")));
            sprintf(mensaje, "=block%04d\n", i);
            size_t total = strlen(id) + strlen(mensaje) + 1;
            char* resultado = malloc(total);
            strcpy(resultado, id);
            strcat(resultado, mensaje);
            fwrite(resultado,strlen(resultado),1,ptr_f);
            free(resultado);
        }
    }
    free(id);
    fclose(ptr_f);

    return 0;
}

int crear_physical_blocks(char* ruta_physical_blocks,int cantidad_bloques,int tam_bloque){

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
    
    for(int i = 0; i < cantidad_bloques; i++){
        char* ruta_bloque = concatenate(ruta_physical_blocks, "/block");
        ruta_bloque = concatenate(ruta_bloque, string_itoa(i));
        ruta_bloque = concatenate(ruta_bloque, ".dat");
        FILE* ptr_f = fopen(ruta_bloque,"w");
        void* default_block = malloc(tam_bloque);
        memset(default_block,0,tam_bloque);
        fwrite(default_block,1,tam_bloque,ptr_f);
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

t_list* esta_ocupado(int cantidad_bloques){

    int bitmap_size = cantidad_bloques / 8;
    char* punto_montaje = config_get_string_value(config, "PUNTO_MONTAJE");
    char bitmap_path[PATH_MAX];
    snprintf(bitmap_path, PATH_MAX, "%s/bitmap.bin", punto_montaje);
    log_debug(storage_logger, "PATH = %s", bitmap_path);

    // lock
    FILE* bitmap = fopen(bitmap_path, "r+");
    char* bitarray = malloc(bitmap_size);
    fseek(bitmap, 0, SEEK_SET);
    fread(bitarray, bitmap_size, 1, bitmap);
    t_bitarray* bitmap_array = bitarray_create_with_mode(bitarray, bitmap_size, LSB_FIRST);
    
    t_list* lista_ocupados = list_create();

    for(int i = 0; i < cantidad_bloques; i++){
        if(bitarray_test_bit(bitmap_array, i)){
            list_add(lista_ocupados, i);
        }
    }
    
    fseek(bitmap, 0, SEEK_SET);
    fwrite(bitmap_array, bitmap_size, 1, bitmap);
    bitarray_destroy(bitmap_array);
    fclose(bitmap);
    // unlock

    return lista_ocupados;
}