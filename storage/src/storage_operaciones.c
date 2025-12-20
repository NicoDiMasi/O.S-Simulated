#include "include/storage.h"

op_code crear_file(char* nombre, char* nombre_tag){
    char path[MAX_PATH];
    char path_tag[MAX_PATH];
    snprintf(path, MAX_PATH, "%s/files/%s", directorio_raiz, nombre);
    snprintf(path_tag, MAX_PATH, "%s/files/%s/%s", directorio_raiz, nombre, nombre_tag);
    

    // Chequeo si existe el file, de no ser asi lo creo
    if((access(path, F_OK) != -1)){
        // Chequeo si existe el tag, de existir da error
        log_error(storage_logger, "El archivo %s ya existe", nombre_tag);
        return FILE_EXIST;
    }

    if(!mkdir(path, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del file %s", nombre);
        exit(NO_OK);
    }
    // Creo el tag con su metadata
    if(!mkdir(path_tag, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del tag %s", nombre_tag);
        exit(NO_OK);
    }
    
    char logical_blocks[MAX_PATH];
    int written = snprintf(logical_blocks, MAX_PATH,
                       "%s/logical_blocks", path_tag);

    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }   

    if(!mkdir(logical_blocks, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del directorio de logical blocks del tag %s", nombre_tag);
        exit(NO_OK);
    }
    
    char path_metadata[MAX_PATH];

    written = snprintf(path_metadata, MAX_PATH, "%s/metadata.config", path_tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    } 

    FILE* metadata = fopen(path_metadata, "w");

    if(metadata){
        fwrite(DEF_METADATA, strlen(DEF_METADATA), 1, metadata);
        fclose(metadata);
    } else{
        log_error(storage_logger, "Error al crear el archivo de metadata para el tag %s", nombre_tag);
        exit(NO_OK);
    }


   pthread_mutex_t* nuevo_mutex = malloc(sizeof(pthread_mutex_t));
   pthread_mutex_init(nuevo_mutex, NULL);

    char* key_diccionario = string_from_format("%s - %s", nombre, nombre_tag);

    dictionary_put(diccionario_mutex_tags, key_diccionario, nuevo_mutex);

    guardar_diccionario();

    return ALL_OK;
}

int truncado_initial_file(void){

    char path_file[MAX_PATH];
    snprintf(path_file, MAX_PATH, "%s/files/initial_file", directorio_raiz);
    
    char path_tag[MAX_PATH];
    int written = snprintf(path_tag, MAX_PATH, "%s/BASE", path_file);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    char path_metadata[MAX_PATH];
    written = snprintf(path_metadata, MAX_PATH, "%s/metadata.config", path_tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    t_config* metadata = config_create(path_metadata);
    config_set_value(metadata, "TAMANIO", string_itoa(block_size));
    config_set_value(metadata, "BLOCKS", "[0]");
    config_set_value(metadata, "ESTADO", "COMMITED");
    config_save(metadata);
    config_destroy(metadata);

    crear_bloques_logicos(block_size, path_tag, 1, 0);

    char path_bl[MAX_PATH];
    written = snprintf(path_bl, MAX_PATH, "%s/logical_blocks/000000.dat", path_tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    int bloque_fisico = 0;

    int fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    int bitmap_size = (fs_size/block_size)/8;

    char path_bitmap[MAX_PATH];
    snprintf(path_bitmap, MAX_PATH, "%s/bitmap.bin", directorio_raiz);

    FILE* bitmap = fopen(path_bitmap, "r+");

    char* buffer = malloc(bitmap_size);
    fread(buffer, bitmap_size, 1, bitmap);

    t_bitarray* bitarray = bitarray_create(buffer, bitmap_size);

    bitarray_set_bit(bitarray, 0);

    fseek(bitmap, 0, SEEK_SET);
    fwrite(buffer, bitmap_size, 1, bitmap);
    fclose(bitmap);
    free(buffer);
    bitarray_destroy(bitarray);

    char path_bf[MAX_PATH];
    snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

    FILE* bf = fopen(path_bf,"w");

    char* ceros = malloc(tam_bloque);

    for(int i = 0;i<tam_bloque ;i++){
        ceros[i]='0';
    }

    fwrite(ceros,tam_bloque,1,bf);

    fclose(bf);

    linkear_bloques(path_bl, path_bf);

    return ALL_OK;
}

op_code truncado_file(char* nombre_file, char* nombre_tag, int tamanio, int query_id){

    if(strcmp(nombre_file, "initial_file") == 0){
        log_error(storage_logger, "Error. No se puede modificar el initial_file");
        return NO_OK;
    }

    char path_file[MAX_PATH];
    snprintf(path_file, MAX_PATH, "%s/files/%s", directorio_raiz, nombre_file);

    char path_tag[MAX_PATH];
    int written = snprintf(path_tag, MAX_PATH, "%s/%s", path_file, nombre_tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    if(!existe_directorio(path_tag))
        return NO_FILE;

    char key_diccionario[MAX_PATH];
    snprintf(key_diccionario, MAX_PATH, "%s - %s", nombre_file, nombre_tag);
    pthread_mutex_lock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    char path_metadata[MAX_PATH];
    written = snprintf(path_metadata, MAX_PATH, "%s/metadata.config", path_tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }
    
    t_config* metadata = config_create(path_metadata);

    int actual_size = config_get_int_value(metadata, "TAMANIO");
    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    if(tamanio == actual_size){
        return ALL_OK;
    }

    if(tamanio == 0){
        char remove_logical_blocks[MAX_PATH];
        written = snprintf(remove_logical_blocks, MAX_PATH, "rm -rf %s/logical_blocks/*", path_tag);
        if (written < 0 || written >= MAX_PATH) {
            log_error(storage_logger, "Error, path truncado");
            exit(EXIT_FAILURE);
        }
    
        system(remove_logical_blocks);

        config_set_value(metadata, "TAMANIO", "0");
        config_set_value(metadata, "BLOCKS", "[]");
        config_save(metadata);
        config_destroy(metadata);

    }else if(tamanio > actual_size){
        int block_q = (int) ceil((double) (tamanio - actual_size)/block_size);

        int index = crear_bloques_logicos(block_size, path_tag, block_q, actual_size);

        int offset = (int) ceil((double) actual_size/block_size);

        for(int i = 0; i <= block_q; i++){
            log_info(storage_logger, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico 0", query_id, nombre_file, nombre_tag, i + offset);
        }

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

        char remove_logical_blocks[MAX_PATH];
        
        char* nueva_lista = strdup(config_get_string_value(metadata, "BLOCKS"));

        for(int i = tamanio_lista; i > block_q; i--){
            written = snprintf(remove_logical_blocks, MAX_PATH, "rm -f %s/logical_blocks/%06d.dat", path_tag, i - 1);
            if (written < 0 || written >= MAX_PATH) {
                log_error(storage_logger, "Error, path truncado");
                exit(EXIT_FAILURE);
            }

            log_info(storage_logger, "##%d - %s:%s Se eliminó el hard link del bloque lógico %06d al bloque físico %d", query_id, nombre_file, nombre_tag, i - 1, bloque_fisico_en_indice(nueva_lista, i - 1));
    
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

    log_info(storage_logger, "##%d - File Truncado %s:%s - Tamaño: %d", query_id, nombre_file, nombre_tag, tamanio);
    return ALL_OK;

}

op_code tag_de_file(char* nombre_file, char* tag_original,char*file_destino, char* tag_destino, int query_id){
    
    char path_org_file[MAX_PATH];
    snprintf(path_org_file, MAX_PATH, "%s/files/%s", directorio_raiz, nombre_file);

    if(!existe_directorio(path_org_file)){
        return NO_FILE;
    }

    char path_dest_file[MAX_PATH];
    snprintf(path_dest_file, MAX_PATH, "%s/files/%s", directorio_raiz, file_destino);
    
    if(!existe_directorio(path_dest_file)){
        return NO_FILE;
    }

    char path_org_tag[MAX_PATH];
    int written = snprintf(path_org_tag, MAX_PATH, "%s/%s", path_org_file, tag_original);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    if(!existe_directorio(path_org_tag)){
        return NO_FILE;
    }

    // Copia archivo original en el destino
    char* path_tag_destino = obtener_path_tag(file_destino, tag_destino);

    if(existe_directorio(path_tag_destino)){
        return FILE_EXIST;
    }

    copiar_directorio(path_org_tag, path_tag_destino);

    char path_metadata[MAX_PATH];
    snprintf(path_metadata,MAX_PATH,"%s/metadata.config", path_tag_destino);
    t_config* metadata = config_create(path_metadata);
    modificar_estado(path_metadata,"WORK_IN_PROGRESS");
    char* lista_asignados = config_get_string_value(metadata, "BLOCKS");
    
    int i = 0;
    int bloque_fisico;
    char path_bl_org[MAX_PATH];
    char path_bl_dest[MAX_PATH];
    char path_bf[MAX_PATH];

    while(i <= 10000){
        written = snprintf(path_bl_org, MAX_PATH, "%s/logical_blocks/%06d.dat", path_org_tag, i);
        if (written < 0 || written >= MAX_PATH) {
            log_error(storage_logger, "Error, path truncado");
            exit(EXIT_FAILURE);
        }
        FILE* bl_ptr = fopen(path_bl_org, "r");
        if(bl_ptr == NULL){
            break;
        }
        bloque_fisico = bloque_fisico_en_indice(lista_asignados, i);
        snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);
        snprintf(path_bl_dest, MAX_PATH, "%s/logical_blocks/%06d.dat", path_tag_destino, i);
        linkear_bloques(path_bl_dest, path_bf);
        log_info(storage_logger,"##%d - %s:%s Se agrego el hard link del bloque lógico %06d al bloque fisico %d", query_id,file_destino,tag_destino,i,bloque_fisico);
        i++;
    }

    pthread_mutex_t* nuevo_mutex = malloc(sizeof(pthread_mutex_t));
    pthread_mutex_init(nuevo_mutex, NULL);

    char key_diccionario[MAX_PATH];
    snprintf(key_diccionario, MAX_PATH, "%s - %s", file_destino, tag_destino);

    dictionary_put(diccionario_mutex_tags, key_diccionario, nuevo_mutex);

    guardar_diccionario();

    free(path_tag_destino);

    return ALL_OK;
}

op_code commit_tag(char* nombre_file, char* tag, int query_id){

    char path_tag[MAX_PATH];
    snprintf(path_tag, MAX_PATH, "%s/files/%s/%s", directorio_raiz, nombre_file, tag);

    if(!existe_directorio(path_tag)){
        return NO_FILE;
    }

    char key_diccionario[MAX_PATH];
    snprintf(key_diccionario, MAX_PATH, "%s - %s", nombre_file, tag);
    pthread_mutex_lock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    char metadata_path[MAX_PATH];
    int written = snprintf(metadata_path, MAX_PATH, "%s/metadata.config", path_tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    t_config* metadata = config_create(metadata_path);

    char* estado = config_get_string_value(metadata, "ESTADO");
    int tag_size = config_get_int_value(metadata, "TAMANIO");

    if(!strcmp(estado, "COMMITED")){

        config_destroy(metadata);
        log_warning(storage_logger, "##%d - Commit de File:Tag %s:%s ya existe", query_id, nombre_file, tag);
        pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));
        return ALL_OK;

    }

    char path_bl[MAX_PATH];

    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    int block_q = (int) ceil((double) tag_size/block_size);

    char* nueva_lista = string_new();

    char* hash_bl;

    char* contenido;

    for(int i = 0; i < block_q; i++){
        written = snprintf(path_bl, MAX_PATH, "%s/logical_blocks/%06d.dat", path_tag, i);
        if(!existe_archivo(path_bl)){
            return NO_FILE;
        }
        if (written < 0 || written >= MAX_PATH) {
            log_error(storage_logger, "Error, path truncado");
            exit(EXIT_FAILURE);
        }

        int bloque_fisico = bloque_fisico_en_indice(config_get_string_value(metadata, "BLOCKS"), i);

        if(bloque_fisico == 0){
            continue;
        }

        contenido = leer_archivo_completo(path_bl);

        hash_bl = crypto_md5(contenido, block_size);

        int nuevo_bf = buscar_hash_bloque_fisico(hash_bl, path_bl, bloque_fisico);

        if(nuevo_bf == -1){
            free(hash_bl);
            free(contenido);
            log_error(storage_logger, "Error, no hay bloques fisicos libres para asignarle al bloque logico");
            return NO_STORAGE;
        }

        if(nuevo_bf != bloque_fisico){
            log_info(storage_logger, "##%d - %s:%s Bloque Lógico %06d se reasigna de %d a %d", query_id, nombre_file, tag, i, bloque_fisico, nuevo_bf);
        }

        nueva_lista = formatear_lista_config(nuevo_bf, config_get_string_value(metadata, "BLOCKS"), i);

        config_set_value(metadata, "BLOCKS", nueva_lista);
        config_save(metadata);
        free(hash_bl);
        free(contenido);
    }

    config_set_value(metadata, "ESTADO", "COMMITED");
    config_save(metadata);
    config_destroy(metadata);

    pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    log_info(storage_logger, "##%d - Commit de File:Tag %s:%s", query_id, nombre_file, tag);
    
    free(nueva_lista);
    return ALL_OK;
}

op_code lectura_bloque(char* nombre_file, char* tag, int numero_bloque, char** contenido){

    *contenido = "0";

    char* path_tag = obtener_path_tag(nombre_file,tag);
    if(!existe_directorio(path_tag)){
        return NO_FILE;
    }

    char path_bloque[MAX_PATH];
    snprintf(path_bloque,MAX_PATH,"%s/logical_blocks/%06d.dat", path_tag, numero_bloque);

    if(!existe_archivo(path_bloque)){
        return NO_TAG_STORAGE;
    }

    char key_diccionario[MAX_PATH];
    snprintf(key_diccionario, MAX_PATH, "%s - %s", nombre_file, tag);
    pthread_mutex_lock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    *contenido = leer_archivo_completo(path_bloque);

    pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    return ALL_OK;
}

op_code eliminar_tag(char* nombre_file, char* tag, int query_id){


    char* path_tag = obtener_path_tag(nombre_file,tag);
    if(existe_directorio(path_tag)==false)
        return NO_FILE;

    char path_metadata[MAX_PATH];
    snprintf(path_metadata,MAX_PATH,"%s/metadata.config",path_tag);
    t_config* metadata = config_create(path_metadata);

    char** bloques = config_get_array_value(metadata, "BLOCKS");
    config_destroy(metadata);
    char path_physical[MAX_PATH];
    char path_logical[MAX_PATH];
    char comando[MAX_PATH];

    // Recorre y convierte a int
    for (int i = 0; bloques[i] != NULL; i++) {
        int bloque_fisico = atoi(bloques[i]);

        snprintf(path_logical, MAX_PATH, "%s/logical_blocks/%06d.dat", path_tag,i);
        int written = snprintf(comando,MAX_PATH,"rm -f %s", path_logical);
        if (written < 0 || written >= MAX_PATH) {
            log_error(storage_logger, "Error, path truncado");
            exit(EXIT_FAILURE);
        }

        system(comando);

        log_info(storage_logger,"##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d",query_id,nombre_file,tag,i,bloque_fisico);

        liberar_bloque_fisico(bloque_fisico);
    }

    // Elimino el mutex del diccionario
    char key_diccionario[MAX_PATH];
    snprintf(key_diccionario, MAX_PATH, "%s - %s", nombre_file, tag);
    free(dictionary_remove(diccionario_mutex_tags, key_diccionario));

    guardar_diccionario();

    //elimino el path_metadata
    unlink(path_metadata);
    char path_dir_log[MAX_PATH];
    snprintf(path_dir_log, MAX_PATH, "%s/logical_blocks", path_tag);
    //elimino los directorios restantes
    rmdir(path_dir_log);
    rmdir(path_tag);
    log_info(storage_logger,"##%d - Tag Eliminado %s:%s", query_id, nombre_file,tag);
    return ALL_OK;
}

op_code escritura_bloque(const char* file, const char* tag, int bloque_logico, const char* contenido, int query_id){


    if(!strcmp(file, "initial_file")){
        log_error(storage_logger, "Error, no se puede modificar el archivo inicial");
        return NO_FILE;
    }

    if(strlen(contenido) > config_get_int_value(superblock_config, "BLOCK_SIZE")){
        log_error(storage_logger, "Error. El contenido a escribir es mayor que el tamaño del bloque");
        return NO_STORAGE;
    }

    char path_file[MAX_PATH];
    snprintf(path_file, MAX_PATH, "%s/files/%s", directorio_raiz, file);

    char path_tag[MAX_PATH];
    int written = snprintf(path_tag, MAX_PATH, "%s/%s", path_file, tag);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    if(!existe_directorio(path_tag)){
        log_error(storage_logger, "Error. La combinacion File: %s - Tag: %s no existe", file, tag);
        return NO_FILE;
    }

    char path_bl[MAX_PATH];
    written = snprintf(path_bl, MAX_PATH, "%s/logical_blocks/%06d.dat", path_tag, bloque_logico);
    if (written < 0 || written >= MAX_PATH) {
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }


    if(!existe_archivo(path_bl)){
        log_error(storage_logger, "Error, el tag %s no tiene el bloque logico %06d", tag, bloque_logico);
    }

    char key_diccionario[MAX_PATH];
    snprintf(key_diccionario, MAX_PATH, "%s - %s", file, tag);
    pthread_mutex_lock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    char path_metadata[MAX_PATH];
    written = snprintf(path_metadata, MAX_PATH, "%s/metadata.config", path_tag);
    if (written < 0 || written >= MAX_PATH) {
        pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));
        log_error(storage_logger, "Error, path truncado");
        exit(EXIT_FAILURE);
    }

    t_config* metadata = config_create(path_metadata);

    if(strcmp(config_get_string_value(metadata, "ESTADO"), "COMMITED") == 0){
        pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));
        log_error(storage_logger, "Error. El tag %s se encuentra en estado COMMITED, no puede ser escrito", tag);
        return BLOCKED_WRITE;
    }

    char path_bf[MAX_PATH];
    char* array_bloques_char = config_get_string_value(metadata, "BLOCKS");
    int bloque_fisico = bloque_fisico_en_indice(array_bloques_char, bloque_logico);

    if(bloque_fisico == 0){

        bloque_fisico = asignar_bloque_fisico();

        if(bloque_fisico == -1){
            pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));
            return NO_STORAGE;
        }
        
        snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

        linkear_bloques(path_bl, path_bf);

        log_info(storage_logger, "##%d - %s:%s Se agregó el hard link del bloque lógico %06d al bloque físico %d", query_id, file, tag, bloque_logico, bloque_fisico);


        char* lista = formatear_lista_config(bloque_fisico, array_bloques_char, bloque_logico);

        config_set_value(metadata, "BLOCKS", lista);
        config_save(metadata);
        config_destroy(metadata);

    } else{

        snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

        struct stat info;

        if(stat(path_bf, &info) == -1){
            pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));
            log_error(storage_logger, "Error al obtener las estadísticas del bloque fisico %d", bloque_fisico);
            exit(EXIT_FAILURE);
        }

        log_debug(storage_logger, "LINKS = %d", info.st_nlink);

        if(info.st_nlink > 2){
            bloque_fisico = asignar_bloque_fisico();

            if(bloque_fisico == -1){
                pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));
                return NO_STORAGE;
            }

            snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

            linkear_bloques(path_bl, path_bf);

            log_info(storage_logger, "##%d - %s:%s Se agregó el hard link del bloque lógico %06d al bloque físico %d", query_id, file, tag, bloque_logico, bloque_fisico);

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

    cargar_blocks_hash();

    log_info(storage_logger, "##%d- Bloque Lógico Escrito %s:%s - Número de Bloque: %06d", query_id, file, tag, bloque_logico);

    return ALL_OK;
}
   
