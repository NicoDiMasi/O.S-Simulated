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

int tag_de_file(char* nombre_file, char* tag_original, char* tag_destino){
    char* path_original = obtener_path_tag(nombre_file,tag_original);
    char* path_destino = obtener_path_tag(nombre_file,tag_destino);
    copiar_directorio(path_original,path_destino);
    log_debug(storage_logger,"se copio el TAG:%s en el TAG:%s",tag_original,tag_destino);
    char path_metadata[PATH_MAX];
    snprintf(path_metadata,PATH_MAX,"%s/metadata.config",path_destino);
    modificar_estado(path_metadata,"WORK_IN_PROGRESS");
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
    log_debug(storage_logger,"##<QUERY_ID> - Bloque Lógico Leído %s:%s - Número de Bloque: %d",nombre_file,tag,numero_bloque);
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
        snprintf(path_physical, PATH_MAX, "%s/physical_blocks/block%04d.dat", config_get_string_value(config, "PUNTO_MONTAJE"),i);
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
    log_debug(storage_logger, config_get_string_value(config, "PUNTO_MONTAJE"));
    snprintf(path_physical, PATH_MAX, "%s/physical_blocks/block0.dat", config_get_string_value(config, "PUNTO_MONTAJE"));

    for (int i = 0; i < block_q; i++) {
        snprintf(path_logical, PATH_MAX, "%s/logical_blocks/%06d.dat", path_tag, offset + i);
        log_debug(storage_logger, "Physical block = %s - Logical block = %s", path_physical, path_logical);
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

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char* buffer = malloc(size + 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }

    fread(buffer, 1, size, f);
    buffer[size] = '\0';  // terminador para usarlo como string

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
        return EXIT_FAILURE; // nunca estuvo referenciado (la lista esta mal cosa que no puede pasar)
    }else {
        return 0; // todavía está referenciado
    }
}

void eliminar_directorio(char* path){
    if (rmdir(path) == 0) {
        printf("Directorio eliminado correctamente.\n");
    } else {
        perror("Error al eliminar el directorio");
    }
}