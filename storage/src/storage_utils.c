#include "include/storage.h"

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

        char ruta_origen[MAX_PATH];
        char ruta_destino[MAX_PATH];
        snprintf(ruta_origen, MAX_PATH, "%s/%s", origen, entrada->d_name);
        snprintf(ruta_destino, MAX_PATH, "%s/%s", destino, entrada->d_name);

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

void modificar_estado(char* path, char* nuevo_estado) {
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

char* obtener_path_tag(const char* file,const char* tag){

    char* path_tag = malloc(MAX_PATH);
    if (path_tag == NULL) {
        perror("malloc");
        return NULL;
    }

    snprintf(path_tag, MAX_PATH, "%s/files/%s/%s", directorio_raiz, file, tag);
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

int crear_bloques_logicos(int block_size, char* path_tag, int block_q, int actual_size){

    char path_physical[MAX_PATH];
    char path_logical[MAX_PATH];

    int offset = (int) ceil((double) actual_size/block_size);
   
    snprintf(path_physical, MAX_PATH, "%s/physical_blocks/block0.dat", directorio_raiz);

    for (int i = 0; i < block_q; i++) {
        snprintf(path_logical, MAX_PATH, "%s/logical_blocks/%06d.dat", path_tag, offset + i);
        if (link(path_physical, path_logical) == -1) {
            log_error(storage_logger, "Error al crear los bloques lógicos");
            exit(EXIT_FAILURE);
        }

    }

    return offset;
}

int linkear_bloques(char* path_bl, char* path_bf){

    if(remove(path_bl) != 0){
        log_error(storage_logger, "Error al eliminar el archivo %s", path_bl);
        exit(EXIT_FAILURE);
    }

    if(link(path_bf, path_bl) == -1){
        log_error(storage_logger, "Error al crear el link de %s a %s", path_bf, path_bl);
        exit(EXIT_FAILURE);
    }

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
    free(lista_copia);
    return atoi(array[index]);
}

int asignar_bloque_fisico(void) {
    int fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");

    int cant_bloques = fs_size / block_size;
    int bitmap_bytes = (cant_bloques + 7) / 8;

    char path_bitmap[MAX_PATH];
    snprintf(path_bitmap, MAX_PATH, "%s/bitmap.bin",
             directorio_raiz);

    pthread_mutex_lock(&mutex_bitmap);

    FILE* bitarray = fopen(path_bitmap, "rb+");  // SIEMPRE BINARIO
    if (!bitarray){
        pthread_mutex_unlock(&mutex_bitmap);
        return -1;
    }

    char* bitarray_buffer = malloc(bitmap_bytes);

    size_t read = fread(bitarray_buffer, 1, bitmap_bytes, bitarray);

    if (read != bitmap_bytes) {
        log_error(storage_logger, "Error leyendo bitmap (%zu/%d bytes)",
                  read, bitmap_bytes);
        free(bitarray_buffer);
        fclose(bitarray);
        pthread_mutex_unlock(&mutex_bitmap);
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
        pthread_mutex_unlock(&mutex_bitmap);
        return -1;
    }

    // Volver al inicio del archivo para escribir cambios
    fseek(bitarray, 0, SEEK_SET);
    fwrite(bitarray_buffer, 1, bitmap_bytes, bitarray);
    fflush(bitarray);

    bitarray_destroy(bitmap);
    free(bitarray_buffer);
    fclose(bitarray);
    pthread_mutex_unlock(&mutex_bitmap);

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

    char** array = string_split(lista_asignados, ", ");
    int tamanio = string_array_size(array);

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
    string_iterate_lines(array, liberar_string);
    free(array);

    return nueva_lista; // el llamador debe hacer free()
}

void imprimir_bitmap(void){
    char path_bitmap[MAX_PATH];
    snprintf(path_bitmap, MAX_PATH, "%s/bitmap.bin",
             directorio_raiz);

    int bitmap_size = (config_get_int_value(superblock_config, "FS_SIZE")
                      /config_get_int_value(superblock_config, "BLOCK_SIZE"))/8;

    FILE* bitmap = fopen(path_bitmap, "r");
    char* bitmap_copy = malloc(bitmap_size);
    fread(bitmap_copy, bitmap_size, 1, bitmap);
    fclose(bitmap);

    t_bitarray* bitarray = bitarray_create_with_mode(bitmap_copy, bitmap_size, LSB_FIRST);

    char* bitmap_str = string_new();   // string dinámico vacio

    for(int i = 0; i < bitmap_size * 8; i++){
        if(bitarray_test_bit(bitarray, i)) {
            string_append(&bitmap_str, "1");
        } else {
            string_append(&bitmap_str, "0");
        }
    }

    free(bitmap_str);        // correcto
    bitarray_destroy(bitarray);
    free(bitmap_copy);
}

int tamanio_lista_blocks(const char* lista_blocks){

    int i = 1;
    int contador = 0;
    while(i <= 10000){
        if(lista_blocks[i] == ']'){
            break;
        } else if(lista_blocks[i] == ',' || lista_blocks[i] == ' '){
            i++;
            continue;
        }
        i++;
        contador++;
    }

    return contador;
}

char* eliminar_ultimo_bloque_lista(char* lista_asignados){
    
    for(int i = 0; i < BLOCK_MAX - 1; i++){
        lista_asignados[i] = lista_asignados[i+1];
        if(lista_asignados[i] == ']'){
            lista_asignados[i] = '\0';
            break;
        }
    }

    char** array = string_split(lista_asignados, ", ");
    int tamanio = string_array_size(array);

    char* nueva_lista = string_new();

    string_append(&nueva_lista, "[");

    for(int i = 0; i < tamanio - 1; i++){
        
        string_append(&nueva_lista, array[i]);

        if(i < tamanio - 2)
            string_append(&nueva_lista, ", ");
    }

    string_append(&nueva_lista, "]");

    return nueva_lista;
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

void guardar_diccionario(){

    pthread_mutex_lock(&mutex_diccionario);
    t_list* lista_keys = dictionary_keys(diccionario_mutex_tags);

    FILE* ptr_file = fopen(PATH_DICCIONARIO, "w");

    char salto_linea = '\n';

    for(int i = 0; i < list_size(lista_keys); i++){
        char* key = (char*) list_get(lista_keys, i);
        fwrite(key, strlen(key), 1, ptr_file);
        fwrite(&salto_linea, sizeof(char), 1, ptr_file);
    }

    fclose(ptr_file);
    pthread_mutex_unlock(&mutex_diccionario);

}

void cargar_diccionario(){

    char* linea = NULL;
    size_t len = 0;

    FILE* ptr_file = fopen(PATH_DICCIONARIO, "r");

    while(getline(&linea, &len, ptr_file) != -1){
        size_t l = strlen(linea);
        if(l > 0 && linea[l - 1] == '\n'){
            linea[l - 1] = '\0';
        }
        pthread_mutex_t* nuevo_mutex = malloc(sizeof(pthread_mutex_t));
        pthread_mutex_init(nuevo_mutex, NULL);

        
        dictionary_put(diccionario_mutex_tags, linea, nuevo_mutex);
    }

    free(linea);
    fclose(ptr_file);
}

int buscar_hash_bloque_fisico(char* hash_bl, char* path_bl, int bloque_fisico){
    char path_hash_index[MAX_PATH];
    snprintf(path_hash_index, MAX_PATH, "%s/blocks_hash_index.config", directorio_raiz);
    
    char bloque_fisico_str[20];
    char path_bf[MAX_PATH];

    pthread_mutex_lock(&mutex_blocks_hash);

<<<<<<< HEAD
    t_config* blocks_hash_config = config_create(path_hash_index);
=======
    char path_hash_index[MAX_PATH];
    snprintf(path_hash_index, MAX_PATH, "%s/blocks_hash_index.config",directorio_raiz);

    t_config* blocks_hash = config_create(path_hash_index);
>>>>>>> f7a504239c6dc954e35c0170fdc60274a16847b0
    
    if(config_has_property(blocks_hash_config, hash_bl)){

        snprintf(bloque_fisico_str, 20, "block%d", bloque_fisico);
        char* bf_igual = config_get_string_value(blocks_hash_config, hash_bl);
        int bf_igual_int = atoi(bf_igual + 5);

        if(!strcmp(bf_igual, bloque_fisico_str)){
            config_destroy(blocks_hash_config);

            pthread_mutex_unlock(&mutex_blocks_hash);
            return bloque_fisico;
        }

        snprintf(path_bf, MAX_PATH, "%s/physical_blocks/%s.dat", directorio_raiz, bf_igual);
        linkear_bloques(path_bl, path_bf);

        if(!liberar_bloque_fisico(bloque_fisico)){
            snprintf(path_bf, MAX_PATH, "%s/physical_blocks/%s.dat", directorio_raiz, bloque_fisico_str);
            char* contenido = leer_archivo_completo(path_bf);

            char* hash = crypto_md5(contenido, config_get_int_value(superblock_config, "BLOCK_SIZE"));

            config_remove_key(blocks_hash_config, hash);
            config_save(blocks_hash_config);
            free(contenido);
            free(hash);
        }

        config_destroy(blocks_hash_config);

        pthread_mutex_unlock(&mutex_blocks_hash);

        cargar_blocks_hash();

        return bf_igual_int;
    }

    int bf = asignar_bloque_fisico();

    if(bf == -1){
        pthread_mutex_unlock(&mutex_blocks_hash);
        return -1;
    }

    snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat", directorio_raiz, bf);

<<<<<<< HEAD
=======
    // char comando[MAX_PATH];
    // snprintf(comando, MAX_PATH, "rm -f %s", path_bl);
    // system(comando);

>>>>>>> f7a504239c6dc954e35c0170fdc60274a16847b0
    linkear_bloques(path_bl, path_bf);

    liberar_bloque_fisico(bloque_fisico);

    if(!liberar_bloque_fisico(bloque_fisico)){
        snprintf(path_bf, MAX_PATH, "%s/physical_blocks/%s.dat", directorio_raiz, bloque_fisico_str);
        char* contenido = leer_archivo_completo(path_bf);

        char* hash = crypto_md5(contenido, config_get_int_value(superblock_config, "BLOCK_SIZE"));

        config_remove_key(blocks_hash_config, hash);
        config_save(blocks_hash_config);
        free(contenido);
        free(hash);
    }

    config_destroy(blocks_hash_config);

    pthread_mutex_unlock(&mutex_blocks_hash);

    cargar_blocks_hash();

    return bf;
}

int cargar_blocks_hash(void){

    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");
    int fs_size = config_get_int_value(superblock_config, "FS_SIZE");

    int cantidad_bloques = (int) ceil((double) fs_size/block_size);

    t_list* lista_bloques_ocupados = esta_ocupado(cantidad_bloques);

    if(list_size(lista_bloques_ocupados) == 0){
        return 0;
    }

    char* id;
    char bloque_fisico[20];
    char entrada_config[MAX_PATH];
    int posicion_bloque;
    char ruta_bloque_ocupado[MAX_PATH];
    char* contenido;
    char path_blocks_hash[MAX_PATH];

    pthread_mutex_lock(&mutex_blocks_hash);
    snprintf(path_blocks_hash, MAX_PATH, "%s/blocks_hash_index.config", directorio_raiz);
    FILE* ptr_config = fopen(path_blocks_hash, "w");

    for(int i = 0; list_size(lista_bloques_ocupados) > i; i++){
        posicion_bloque = *(int*) list_get(lista_bloques_ocupados, i);

        //armo leo el directorio physical_blocks para obtener el contenido
        sprintf(ruta_bloque_ocupado,"%s/physical_blocks/block%d.dat", directorio_raiz, posicion_bloque);

        contenido = leer_archivo_completo(ruta_bloque_ocupado);

        //genero el hash y lo escribo en el archivo
        id = crypto_md5(contenido, block_size);
        snprintf(bloque_fisico, 20, "block%d", posicion_bloque);
    
        snprintf(entrada_config, MAX_PATH, "%s=%s\n", id, bloque_fisico);

        fwrite(&entrada_config, strlen(entrada_config), 1, ptr_config);
    }

    fclose(ptr_config);
    pthread_mutex_unlock(&mutex_blocks_hash);
    free(id);
    free(contenido);

    return 0;
}

int liberar_bloque_fisico(const int bloque_fisico){

    char path_bf[MAX_PATH];
    snprintf(path_bf, MAX_PATH, "%s/physical_blocks/block%d.dat",
             directorio_raiz, bloque_fisico);

    // Si el bloque ya está libre, no hay nada que hacer
    if (!bloque_fisico_libre(path_bf)) {
        return 1;
    }

    char path_bitmap[MAX_PATH];
    snprintf(path_bitmap, MAX_PATH, "%s/bitmap.bin", directorio_raiz);

    int block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");
    int fs_size = config_get_int_value(superblock_config, "FS_SIZE");

    int cantidad_bloques = fs_size / block_size;
    int bitmap_size = (cantidad_bloques + 7) / 8;

    pthread_mutex_lock(&mutex_bitmap);

    FILE* ptr_bitmap = fopen(path_bitmap, "r+");
    if (ptr_bitmap == NULL) {
        pthread_mutex_unlock(&mutex_bitmap);
        return -1;
    }

    char* bitmap = malloc(bitmap_size);
    if (bitmap == NULL) {
        fclose(ptr_bitmap);
        pthread_mutex_unlock(&mutex_bitmap);
        return -1;
    }

    fread(bitmap, bitmap_size, 1, ptr_bitmap);

    t_bitarray* bitarray = bitarray_create_with_mode(bitmap, bitmap_size, LSB_FIRST);

    // Marcar el bloque como libre (0)
    bitarray_clean_bit(bitarray, bloque_fisico);

    fseek(ptr_bitmap, 0, SEEK_SET);
    fwrite(bitmap, bitmap_size, 1, ptr_bitmap);

    bitarray_destroy(bitarray);
    free(bitmap);
    fclose(ptr_bitmap);

    pthread_mutex_unlock(&mutex_bitmap);

    return 0;
}

void liberar_string(char* str){
    free(str);
}

void dormir_microsegundos(useconds_t us){
    struct timespec ts;
    ts.tv_sec  = us / 1000000;
    ts.tv_nsec = (us % 1000000) * 1000;
    nanosleep(&ts, NULL);
}