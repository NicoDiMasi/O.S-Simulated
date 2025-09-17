#include <storage-estructuras.h>

void inicializar_estructuras(char *directorio_raiz,t_log *logger){
    char* ruta_superblock[200],ruta_bitmap[200],ruta_blocks_hash[200],ruta_physical_blocks[200],ruta_files[200];
    //creo los directorios
    concatenate(directorio_raiz,"/superblock.config",ruta_superblock);
    concatenate(directorio_raiz,"/bitmap.bin",ruta_bitmap);
    concatenate(directorio_raiz,"/blocks_hash_index.config",ruta_blocks_hash);
    concatenate(directorio_raiz,"/physical_blocks",ruta_physical_blocks);
    concatenate(directorio_raiz,"/files",ruta_files);

    crear_superblock(ruta_superblock,logger);
    crear_bitmap(ruta_bitmap,logger);
    crear_block_hash(ruta_blocks_hash,logger);
    crear_pysical_blocks(ruta_physical_blocks,logger);
    crear_files(ruta_files,logger);


}

int crear_superblock(char* ruta_superblock,t_log *logger){
    FILE* ptr_f = fopen(ruta_superblock,"w");
    if (puntero_archivo == NULL) {
        log_error(logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }

    //contenido de superblock.config

    fclose(ptr_f);

    return 0;
}

int crear_bitmap(char* ruta_bitmap,t_log *logger){
     FILE* ptr_f = fopen(ruta_bitmap,"w");
    if (puntero_archivo == NULL) {
        log_error(logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }

    //contenido de bitmap.bin

    fclose(ptr_f);

    return 0;
}

int crear_block_hash(char* ruta_blocks_hash,t_log *logger){
    FILE* ptr_f = fopen(ruta_blocks_hash,"w");
    if (puntero_archivo == NULL) {
        log_error(logger,"Error al abrir o crear el archivo!\n");
        return -1; // Indica un error
    }

    //contenido de block_hash_index.config

    fclose(ptr_f);

    return 0;
}

int crear_pysical_blocks(char* ruta_physical_blocks,t_log *logger){

if (mkdir(ruta_physical_blocks, 0777) == 0) {
        log_info(logger,"Directorio creado exitosamente: %s\n", ruta);
    } else {
        log_error(logger,"Error al crear el directorio");
        return -1;
    }


return 0;
}

int crear_files(char* ruta_files,t_log *logger){

if (mkdir(ruta_files, 0777) == 0) {
        log_info(logger,"Directorio creado exitosamente: %s\n", ruta);
    } else {
        log_error(logger,"Error al crear el directorio");
        return -1;
    }



return 0;
}