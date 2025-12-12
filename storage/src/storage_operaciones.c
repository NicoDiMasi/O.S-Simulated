#include "include/storage.h"

op_code crear_file(char* nombre, char* nombre_tag){
    char* punto_montaje = config_get_string_value(config, "PUNTO_MONTAJE");
    char path[PATH_MAX];
    char path_tag[PATH_MAX];
    snprintf(path, PATH_MAX, "%s/files/%s", directorio_raiz, nombre);
    snprintf(path_tag, PATH_MAX, "%s/files/%s/%s", directorio_raiz, nombre, nombre_tag);
    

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
    
    char logical_blocks[PATH_MAX];
    snprintf(logical_blocks, PATH_MAX, "%s/logical_blocks", path_tag);

    if(!mkdir(logical_blocks, 0755)){
    } else{
        log_error(storage_logger, "Error en la creación del directorio de logical blocks del tag %s", nombre_tag);
        exit(NO_OK);
    }
    
    char path_metadata[PATH_MAX];
    snprintf(path_metadata, PATH_MAX, "%s/metadata.config", path_tag);
    FILE* metadata = fopen(path_metadata, "w");

    if(metadata){
        fwrite(DEF_METADATA, strlen(DEF_METADATA), 1, metadata);
        fclose(metadata);
    } else{
        log_error(storage_logger, "Error al crear el archivo de metadata para el tag %s", nombre_tag);
        exit(NO_OK);
    }


    pthread_mutex_t* nuevo_mutex = malloc(sizeof(pthread_mutex_t));
    char key_dicconario[PATH_MAX];
    snprintf(key_dicconario, PATH_MAX, "%s - %s", nombre, nombre_tag);

    dictionary_put(diccionario_mutex_tags, key_dicconario, nuevo_mutex);

    log_debug(storage_logger,"##<%d> - File Creado <%s>:<%s>",query_id,nombre,nombre_tag);
    return ALL_OK;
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

    char* ceros = malloc(tam_bloque);

    for(int i = 0;i<tam_bloque ;i++){
        ceros[i]='0';
    }



    char path_bl[PATH_MAX];
    snprintf(path_bl, PATH_MAX, "%s/logical_blocks/000000.dat", path_tag);

    int bloque_fisico = asignar_bloque_fisico();

    char path_bf[PATH_MAX];
    snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

    FILE* bf = fopen(path_bf,"w");

    fwrite(ceros,tam_bloque,1,bf);

    fclose(bf);

    log_debug(storage_logger, "BL = %s - BF = %s", path_bl, path_bf);


    return ALL_OK;
}

op_code truncado_file(char* nombre_file, char* nombre_tag, int tamanio){

    if(strcmp(nombre_file, "initial_file") == 0){
        log_error(storage_logger, "Error. No se puede modificar el initial_file");
        return NO_OK;
    }

    char path_file[PATH_MAX];
    snprintf(path_file, PATH_MAX, "%s/files/%s", directorio_raiz, nombre_file);

    if(access(path_file, F_OK) == -1){
        log_error(storage_logger, "Error, el archivo %s, que se quiere truncar, no existe", nombre_file);
        return EXIT_FAILURE;
    }
    
    char path_tag[PATH_MAX];
    snprintf(path_tag, PATH_MAX, "%s/%s", path_file, nombre_tag);

    if(existe_directorio(path_tag)==false)
        return NO_FILE;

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
    log_debug(storage_logger,"##<%d> - File Truncado <%s>:<%s> - Tamaño: <%d>",query_id,nombre_file,nombre_tag,tamanio);
    return ALL_OK;

}

op_code tag_de_file(char* nombre_file, char* tag_original,char*file_destino, char* tag_destino){
    char* path_original = obtener_path_tag(nombre_file,tag_original);
    if(existe_directorio(path_original)==false)
        return NO_FILE;
    char path_file_destino[PATH_MAX];
    snprintf(path_file_destino, PATH_MAX, "%s/files/%s", config_get_string_value(config, "PUNTO_MONTAJE"),file_destino);
    if(existe_directorio(path_file_destino)==false)
        return NO_FILE;
    char* path_destino = obtener_path_tag(file_destino,tag_destino);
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
    log_debug(storage_logger,"##<%d> - Tag creado <%s>:<%s>",query_id,file_destino,tag_destino);
    return ALL_OK;
}

op_code commit_tag(char* nombre_file,char* tag){
    char path_tag = obtener_path_tag(nombre_file,tag);
    if(existe_directorio(path_tag)==false)
        return NO_FILE;
    char* metadata_path = concatenate(path_tag, "/metadata.config");
    t_config* metadata = config_create(metadata_path);
    char* estado = config_get_string_value(metadata,"ESTADO");
    char** bloques = config_get_array_value(metadata, "BLOCKS");
    config_destroy(metadata);
    if(strcmp(estado,"COMMITED")== 0){
        log_info(storage_logger,"logger ya estaba confirmado");
        log_debug(storage_logger,"##<%d> - Commit de File:Tag <%s>:<%s>",query_id,nombre_file,tag);
        return ALL_OK;
    }else if (strcmp(estado,"WORK_IN_PROGRESS")== 0){
        // char path_physical[PATH_MAX];
        // char path_logical[PATH_MAX];
        // for (int i = 0; bloques[i] != NULL; i++) {
        // //deberia hacer otro for que vaya de tamanio del bitmap y comparar los hash
        // int bloque_fisico = atoi(bloques[i]);
        // snprintf(path_physical, PATH_MAX, "%s/physical_blocks/block%04d.dat", config_get_string_value(config, "PUNTO_MONTAJE"),i);
        // snprintf(path_logical, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag,i);
        //}
        log_debug(storage_logger,"##<%d> - Commit de File:Tag <%s>:<%s>",query_id,nombre_file,tag);
        return ALL_OK;
    }else
        return NO_OK;
}

op_code lectura_bloque(char* nombre_file,char* tag,int numero_bloque,char** contenido){
    char* path_tag = obtener_path_tag(nombre_file,tag);
    if(existe_directorio(path_tag)==false)
        return NO_FILE;
    char path_bloque[PATH_MAX];
    snprintf(path_bloque,PATH_MAX,"%s/logical_blocks/%06d.dat",path_tag,numero_bloque);
    // if(existe_archivo(path_bloque)==false)
    //     log_debug(storage_logger,path_bloque);
    //     return NO_TAG_STORAGE;
    *contenido = leer_archivo_completo(path_bloque);
    log_debug(storage_logger,"%s",*contenido);
    if (*contenido == NULL || strlen(*contenido) == 0) {
    log_warning(storage_logger, "contenido de bloque vacio");
    return NO_OK;
    }

    log_debug(storage_logger,"##<QUERY_ID> - Bloque Lógico Leído %s:%s - Número de Bloque: %d TAMANIO BLOQUE%d",nombre_file,tag,numero_bloque,strlen(*contenido));
    return ALL_OK;
}

op_code eliminar_tag(char* nombre_file,char* tag){
     char* path_tag = obtener_path_tag(nombre_file,tag);
     if(existe_directorio(path_tag)==false)
        return NO_FILE;
     char path_metadata[PATH_MAX];
     snprintf(path_metadata,PATH_MAX,"%s/metadata.config",path_tag);
     t_config* metadata = config_create(path_metadata);
     char** bloques = config_get_array_value(metadata, "BLOCKS");
     config_destroy(metadata);
     char path_physical[PATH_MAX];
     char path_logical[PATH_MAX];
     char comando[PATH_MAX];
    // Recorre y convierte a int
    for (int i = 0; bloques[i] != NULL; i++) {
        int bloque_fisico = atoi(bloques[i]);
        snprintf(path_physical, PATH_MAX, "%s/physical_blocks/block%d.dat", config_get_string_value(config, "PUNTO_MONTAJE"),i);
        int bloque_libre = bloque_fisico_libre(path_physical);
        snprintf(path_logical, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag,i);
        snprintf(comando,PATH_MAX,"rm -f %s",path_logical);
        if(bloque_libre == 0){
            system(comando);
        }else if (bloque_libre==1){            
            //lo desvinculo del bloque fisico
            system(comando);
            //libero el espacio que consume (elimino el archivo)
            //tengo que marcar en el bitmap que esta libre

        }else{
            return NO_OK;
        }
    }
    //elimino el path_metadata
    unlink(path_metadata);
    char path_dir_log[PATH_MAX];
    snprintf(path_dir_log, PATH_MAX, "%s/logical_blocks", path_tag);
    //elimino los directorios restantes
    eliminar_directorio(path_dir_log);
    eliminar_directorio(path_tag);
    log_debug(storage_logger,"##<%d> - Tag Eliminado <%s>:<%s>",query_id,nombre_file,tag);
    return ALL_OK;
}

op_code escritura_bloque(const char* file, const char* tag, int bloque_logico, char* contenido){

    if(strlen(contenido) > config_get_int_value(superblock_config, "BLOCK_SIZE")){
        log_error(storage_logger, "Error. El contenido a escribir es mayor que el tamaño del bloque");
        return NO_STORAGE;
    }

    char path_tag[PATH_MAX];
    snprintf(path_tag, PATH_MAX, "%s/files/%s/%s", directorio_raiz, file, tag);

    if(access(path_tag, F_OK) == -1){
        log_error(storage_logger, "Error. El tag no existe");
        return NO_FILE;
    }

    char path_bl[PATH_MAX];
    snprintf(path_bl, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    FILE* bl = fopen(path_bl, "r");

    if(bl == NULL){
        log_error(storage_logger, "Error. El tag %s no tiene el bloque logico %06d", tag, bloque_logico);
        return NO_OK;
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
        return NO_OK;
    }

    char path_bf[PATH_MAX];
    char* array_bloques_char = config_get_string_value(metadata, "BLOCKS");
    int bloque_fisico = bloque_fisico_en_indice(array_bloques_char, bloque_logico);

    if(bloque_fisico == 0){

        bloque_fisico = asignar_bloque_fisico();

        snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

        if(bloque_fisico == -1){
            return NO_OK;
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
            exit(NO_OK);
        }

        log_debug(storage_logger, "LINKS: %d", info.st_nlink);

        if(info.st_nlink > 2){
            bloque_fisico = asignar_bloque_fisico();
            log_debug(storage_logger, "BLOQUE FISICO: %d", bloque_fisico);
            imprimir_bitmap();

            snprintf(path_bf, PATH_MAX, "%s/physical_blocks/block%d.dat", directorio_raiz, bloque_fisico);

            if(bloque_fisico == -1){
                return NO_OK;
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
    return ALL_OK;
}
   
void imprimir_bitmap(void){
    char path_bitmap[PATH_MAX];
    snprintf(path_bitmap, PATH_MAX, "%s/bitmap.bin",
             config_get_string_value(config, "PUNTO_MONTAJE"));

    pthread_mutex_unlock(dictionary_get(diccionario_mutex_tags, key_diccionario));

    return EXIT_SUCCESS;
}

int bloque_fisico_en_indice(char* lista_asignados, int index){

    char* lista_copia = malloc(strlen(lista_asignados) + 1);
    strcpy(lista_copia, lista_asignados);
    // corregido el desplazamiento
    for(int i = 0; i < BLOCK_MAX - 1; i++){
        lista_copia[i] = lista_copia[i+1];
        if(lista_copia[i] == ']'){
            lista_copia[i] = '\0';
            break;
        }
    }

    char** array = string_split(lista_copia, ", ");
    // log_debug(storage_logger, "array[index] = %d", atoi(array[index]));
    free(lista_copia);
    return atoi(array[index]);
}

int asignar_bloque_fisico(void) {
    int fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    int cant_bloques = fs_size / block_size;
    int bitmap_bytes = (cant_bloques + 7) / 8;

    char path_bitmap[PATH_MAX];
    snprintf(path_bitmap, PATH_MAX, "%s/bitmap.bin",
             config_get_string_value(config, "PUNTO_MONTAJE"));

    FILE* bitarray = fopen(path_bitmap, "rb+");  // SIEMPRE BINARIO
    if (!bitarray) return -1;

    char* bitarray_buffer = malloc(bitmap_bytes);

    size_t read = fread(bitarray_buffer, 1, bitmap_bytes, bitarray);
    if (read != bitmap_bytes) {
        log_error(storage_logger, "Error leyendo bitmap (%zu/%d bytes)",
                  read, bitmap_bytes);
        free(bitarray_buffer);
        fclose(bitarray);
        return -1;
    }

    t_bitarray* bitmap = bitarray_create_with_mode(bitarray_buffer, bitmap_bytes, LSB_FIRST);

    int index = -1;

    for (int i = 0; i < cant_bloques; i++) {
        if (!bitarray_test_bit(bitmap, i)) {
            index = i;
            bitarray_set_bit(bitmap, i);
            break;
        }
    }

    if (index == -1) {
        log_error(storage_logger, "No hay bloques libres");
        bitarray_destroy(bitmap);
        free(bitarray_buffer);
        fclose(bitarray);
        return -1;
    }

    // Volver al inicio del archivo para escribir cambios
    fseek(bitarray, 0, SEEK_SET);
    fwrite(bitarray_buffer, 1, bitmap_bytes, bitarray);
    fflush(bitarray);

    bitarray_destroy(bitmap);
    free(bitarray_buffer);
    fclose(bitarray);

    return index;
}

char* formatear_lista_config(int nuevo_bloque, char* lista_asignados, int index){

    // corregido el desplazamiento
    for(int i = 0; i < BLOCK_MAX - 1; i++){
        lista_asignados[i] = lista_asignados[i+1];
        if(lista_asignados[i] == ']'){
            lista_asignados[i] = '\0';
            break;
        }
    }
    // log_debug(storage_logger, "lista asignados = %s", lista_asignados);

    char** array = string_split(lista_asignados, ", ");
    int tamanio = string_array_size(array);

    // log_debug(storage_logger, "tamanio array = %d", tamanio);

    char* nueva_lista = string_new();
    string_append(&nueva_lista, "[");

    for(int i = 0; i < tamanio; i++){
        if(i == index){
            char* tmp = string_itoa(nuevo_bloque);
            string_append(&nueva_lista, tmp);
            free(tmp);
        } else {
            string_append(&nueva_lista, array[i]);
        }

        if(i < tamanio - 1)
            string_append(&nueva_lista, ", ");
    }

    // Si index está fuera del tamaño, agregar al final
    if(index >= tamanio) {
        if(tamanio > 0)
            string_append(&nueva_lista, ", ");
        char* tmp = string_itoa(nuevo_bloque);
        string_append(&nueva_lista, tmp);
        free(tmp);
    }

    string_append(&nueva_lista, "]");

    // Liberar array del split
    string_iterate_lines(array, free);
    free(array);

    return nueva_lista; // el llamador debe hacer free()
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
        snprintf(path_logical, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag, offset + i);
        // log_debug(storage_logger, "Physical block = %s - Logical block = %s", path_physical, path_logical);
        if (link(path_physical, path_logical) == -1) {
            log_error(storage_logger, "Error al crear los bloques lógicos");
            exit(EXIT_FAILURE);
        }

    }
}


char* obtener_path_tag(const char* file,const char* tag){
     char* punto_montaje = config_get_string_value(config, "PUNTO_MONTAJE");

    char* path_tag = malloc(PATH_MAX);
    if (path_tag == NULL) {
        perror("malloc");
        return NULL;
    }

    snprintf(path_tag, PATH_MAX, "%s/files/%s/%s", punto_montaje, file, tag);
    return path_tag;  // el llamador debe hacer free(path_tag)
}

void copiar_archivo(const char* origen, const char* destino) {
    FILE* src = fopen(origen, "rb");
    FILE* dst = fopen(destino, "wb");
    if (!src || !dst) {
        perror("Error al abrir archivo");
        if (src) fclose(src);
        if (dst) fclose(dst);
        return;
    }

    char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        fwrite(buffer, 1, bytes, dst);
    }

    fclose(src);
    fclose(dst);
}

//copia un directorio y lo pega en otro
void copiar_directorio(const char* origen, const char* destino) {
    DIR* dir = opendir(origen);
    if (!dir) {
        perror("No se pudo abrir el directorio origen");
        return;
    }

    mkdir(destino, 0755);  // crea el directorio destino

    struct dirent* entrada;
    while ((entrada = readdir(dir)) != NULL) {
        if (strcmp(entrada->d_name, ".") == 0 || strcmp(entrada->d_name, "..") == 0)
            continue;

        char ruta_origen[PATH_MAX];
        char ruta_destino[PATH_MAX];
        snprintf(ruta_origen, PATH_MAX, "%s/%s", origen, entrada->d_name);
        snprintf(ruta_destino, PATH_MAX, "%s/%s", destino, entrada->d_name);

        struct stat st;
        stat(ruta_origen, &st);

        if (S_ISDIR(st.st_mode)) {
            copiar_directorio(ruta_origen, ruta_destino);  // recursivo
        } else if (S_ISREG(st.st_mode)) {
            copiar_archivo(ruta_origen, ruta_destino);
        }
    }

    closedir(dir);
}

void modificar_estado(const char* path, const char* nuevo_estado) {
    t_config* metadata = config_create(path);
    if (metadata == NULL) {
        perror("No se pudo abrir metadata.config");
        return;
    }

    config_set_value(metadata, "ESTADO", nuevo_estado);
    config_save(metadata);   // guarda los cambios en el archivo
    config_destroy(metadata);
}

char* leer_archivo_completo(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        perror("No se pudo abrir el archivo");
        return NULL;
    }

   
    char* buffer = malloc(tam_bloque);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    fread(buffer, 1, tam_bloque, f);

    fclose(f);
    return buffer;  // el llamador debe hacer free(buffer)
}

int bloque_fisico_libre(const char* path_bloque) {
    struct stat info;
    if (stat(path_bloque, &info) == -1) {
        perror("stat");
        return -1; // error
    }

    // Si el número de enlaces es 1, significa que este bloque físico
    // sólo está vinculado a un bloque lógico
    if (info.st_nlink == 2) {
        return 1; // se puede liberar
    } else if(info.st_nlink <= 1){
        return NO_OK; // nunca estuvo referenciado (la lista esta mal cosa que no puede pasar)
    }else {
        return 0; // todavía está referenciado
    }
}


bool existe_directorio(const char* path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        return S_ISDIR(st.st_mode); // true si es un directorio
    }
    return false; // no existe o no es directorio
}

bool existe_archivo(const char* path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

void eliminar_directorio(char* path){
    if (rmdir(path) == 0) {
        printf("Directorio eliminado correctamente.\n");
    } else {
        perror("Error al eliminar el directorio");
    }
}