#include <master.h>
#include <time.h>
#include <pthread.h>
#include <string.h>
#include <commons/string.h>

//Aca puse todas las funciones que manejan querys, hay un par que no se usan pero las deje.

// ------------ CREACIÓN DE QUERY ------------
void asignar_pid_unico(t_query *query)
{
    static uint32_t contador = 0;
    query->pid = ++contador;
}

t_query *crear_query(const char *path, const char *estado, uint32_t prioridad)
{
    if (!path || !estado)
        return NULL;

    t_query *query = malloc(sizeof(t_query));
    if (!query)
        return NULL;

    asignar_pid_unico(query);

    query->path = strdup(path);
    query->path_length = strlen(path) + 1;

    query->estado = strdup(estado);
    query->estado_length = strlen(estado) + 1;

    query->pc = 0;
    query->prioridad = prioridad;
    query->prioridad_inicial = prioridad;
    query->tiempo_ready = temporal_create();

    return query;
}

void armar_query(uint32_t worker_id)
{

    t_query *query_desencolada = gestiona_envios(alg_planificacion);


    //esto que hace??
    // if (query_mayor_prioridad != NULL)
    // {
    //     query_mayor_prioridad = query_desencolada;
    // }


    //Asocio el socket Worker con la Query(ID).
    dictionary_put(socketWorker_por_query, string_itoa(worker_id), query_desencolada);
    set_estado(query_desencolada, 2);

    list_add(EXEC, query_desencolada);

    t_paquete *paquete1 = crear_paquete(RECIBIR_QUERY);
    agregar_uint32_a_paquete(paquete1, query_desencolada->pid);
    agregar_uint32_a_paquete(paquete1, query_desencolada->pc);
    agregar_a_paquete(paquete1, query_desencolada->path, query_desencolada->path_length);

    int* socket_worker = dictionary_get(workerID_por_socketWorker, string_itoa(worker_id));
    log_debug(logger,"%d",*socket_worker);
    enviar_paquete(paquete1, *socket_worker);

    log_info(logger, "## Se envía la Query %d (%d) al Worker %d", query_desencolada->pid, query_desencolada->prioridad, worker_id);
    eliminar_paquete(paquete1);

}




void set_estado(t_query *query, int dato)
{
    free(query->estado);
    query->estado = NULL;

    switch (dato)
    {
    case 1:
        query->estado = strdup("READY");
        break;
    case 2:
        query->estado = strdup("EXEC");
        break;
    case 3:
        query->estado = strdup("EXIT");
        break;
    case 4:
        query->estado = strdup("ERROR");
        break;   // ← FALTABA ESTE BREAK
    default:
        log_info(logger, "El estado ingresado es invalido");
        return;  // ← NO SIGAS SI NO ASIGNASTE ESTADO
    }

    query->estado_length = strlen(query->estado) + 1;
}

// Busca query por id y la retorna
t_query *buscar_query_por_pid(t_list *lista, uint32_t pid)
{
    if (lista == NULL || list_is_empty(lista)){
        log_warning(logger, "La lista está vacía, no se puede buscar PID %u", pid);
        return NULL;
    }

    for (int i = 0; i < list_size(lista); i++){
        t_query *query = list_get(lista, i);
        if (query->pid == pid)
        {
            log_info(logger, "Se encontró la query con PID %u", pid);
            return query;
        }
    }

    log_info(logger, "No se encontró ninguna query con PID %u", pid);
    return NULL;
}

bool verifica_query_lista(uint32_t pid, t_list *lista)
{

    if (lista == NULL || list_is_empty(lista)){
        log_warning(logger, "La lista está vacía");
        return NULL;
    }

    for (int i = 0; i < list_size(lista); i++){

        t_query *query = buscar_query_por_pid(lista, pid);

        if (query->pid == pid){
            log_info(logger, "Se encontró la query con PID %u", pid);
            return true;
        }
        else{
            log_info(logger, "No se encontró ninguna query con PID %u", pid);
            return false;
        }
    }

    return false;
}


t_query *recibir_query(int socket_fd)
{
    uint32_t size;
    if (recv(socket_fd, &size, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
        return NULL;

    void *buffer = malloc(size);
    if (!buffer)
        return NULL;

    if (recv(socket_fd, buffer, size, MSG_WAITALL) != (ssize_t)size)
    {
        free(buffer);
        return NULL;
    }

    t_buffer b = {.size = size, .stream = buffer};
    t_query *query = deserializar_query(&b);
    free(buffer);
    return query;
}

t_query *gestiona_envios(char *alg_planificacion)
{
    t_query *query_sacada_de_ready;
    if (strcmp(alg_planificacion, "FIFO") == 0)
    {
        t_query *query_desencolada = algoritmo_FIFO(DESENCOLAR, NULL);
        list_add(READY, query_desencolada);
        query_sacada_de_ready = list_get(READY, 0);
        return query_sacada_de_ready;
    }
    else
    {
        t_query *query_desencolada1 = algoritmo_prioridades(DESENCOLAR, NULL);
        list_add(READY, query_desencolada1);
        query_sacada_de_ready = list_get(READY, query_desencolada1->pid);
        return query_desencolada1;
    }
}

int obtener_socket_por_queryid(t_dictionary *dict, uint32_t query_id)
{
    if (!dict)
        return -1;

    t_list *keys = dictionary_keys(dict); // lista de char*
    int socket_result = -1;

    for (int i = 0; i < list_size(keys); i++)
    {
        char *key = list_get(keys, i);         // "1234" (string con el socket)
        void *val = dictionary_get(dict, key); // puntero a uint32_t guardado
        if (val != NULL){
            uint32_t stored_pid = *((uint32_t *)val);
            
            if (stored_pid == query_id){
                socket_result = atoi(key);// convertimos la clave (string) a int socket
            }
                 
        }
    }
    for (int i = 0; i < list_size(keys); i++) {
    free(list_get(keys, i));
    }
    list_destroy(keys); // destruye la lista de claves (no libera las claves en sí)
    return socket_result;
}


// ------------ LIBERAR QUERY ------------
void liberar_query(t_query *query)
{
    if (!query)
        return;
    free(query->path);
    free(query->estado);
    temporal_destroy(query->tiempo_ready);
    free(query);
}


// ------------ DES-SERIALIZACIÓN ------------

t_query *deserializar_query(t_buffer *buffer)
{
    t_query *query = malloc(sizeof(t_query));
    int offset = 0;

    memcpy(&(query->pid), buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(&(query->pc), buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    return query;
}
t_mensaje* mensaje_lectura_deserializar(t_buffer* buffer){
    t_mensaje* mensaje = malloc(sizeof(t_mensaje));

    void* stream = buffer -> stream;

    memcpy(&(mensaje->file_tag_length), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    mensaje->file_tag = malloc(mensaje->file_tag_length);
    memcpy(mensaje->file_tag, stream, mensaje->file_tag_length);
    
    memcpy(&(mensaje->contenido_length), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    mensaje->contenido = malloc(mensaje->contenido_length);
    memcpy(mensaje->contenido, stream, mensaje->contenido_length);

    return mensaje;
}

t_buffer* mensaje_serializado(t_mensaje* mensaje){

    t_buffer* buffer = malloc(sizeof(t_buffer));

    buffer->size = sizeof(uint32_t) + mensaje->file_tag_length +
                   sizeof(uint32_t) + mensaje->contenido_length;

    buffer->stream = malloc(buffer->size);
    void* stream = buffer->stream;

    // file_tag_length
    memcpy(stream, &(mensaje->file_tag_length), sizeof(uint32_t));
    stream += sizeof(uint32_t);

    // file_tag
    memcpy(stream, mensaje->file_tag, mensaje->file_tag_length);
    stream += mensaje->file_tag_length;

    // contenido_length
    memcpy(stream, &(mensaje->contenido_length), sizeof(uint32_t));
    stream += sizeof(uint32_t);

    // contenido
    memcpy(stream, mensaje->contenido, mensaje->contenido_length);

    return buffer;
}

int enviar_buffer(void* buffer, int socket_cliente)
{   
   
    if (send(socket_cliente, sizeof(t_buffer), sizeof(uint32_t), 0) <= 0)
        return -1;

    if (send(socket_cliente, buffer, sizeof(t_buffer), 0) <= 0)
        return -1;

    return 0;
}