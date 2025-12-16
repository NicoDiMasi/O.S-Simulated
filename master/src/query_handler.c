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
    query->pid = contador;
    contador++;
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
    query->cancelada_por_qc = false;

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
    pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
    dictionary_put(socketWorker_por_query, string_itoa(worker_id), query_desencolada);
    pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);
    set_estado(query_desencolada, 2);
    
    pthread_mutex_lock(&mutex_exec);
    list_add(EXEC, query_desencolada);
    pthread_mutex_unlock(&mutex_exec);

    t_paquete *paquete1 = crear_paquete(RECIBIR_QUERY);
    agregar_uint32_a_paquete(paquete1, query_desencolada->pid);
    agregar_uint32_a_paquete(paquete1, query_desencolada->pc);
    agregar_a_paquete(paquete1, query_desencolada->path, query_desencolada->path_length);
     
    pthread_mutex_lock(&mutex_dict_socketWorker_por_query); 
    int* socket_worker = dictionary_get(workerID_por_socketWorker, string_itoa(worker_id));
    pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);
    log_debug(logger,"%d",*socket_worker);
    pthread_mutex_lock(&mutex_send_worker);
    enviar_paquete(paquete1, *socket_worker);
    pthread_mutex_unlock(&mutex_send_worker);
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

        t_query *query = list_get(lista,i);

        if (query->pid == pid){
            log_info(logger, "Se encontró la query con PID %u", pid);
            return true;
        }

    }
    log_info(logger, "No se encontró ninguna query con PID %u", pid);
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
    t_query *query_a_desencolar;
    // esperar que haya ready
    //sem_wait(&sem_hay_queries_ready);
    if (strcmp(alg_planificacion, "FIFO") == 0){
        pthread_mutex_lock(&mutex_colaready);
        query_a_desencolar = algoritmo_FIFO(DESENCOLAR, NULL);
        pthread_mutex_unlock(&mutex_colaready);
        
        pthread_mutex_unlock(&mutex_ready);
        list_remove_element(READY, query_a_desencolar);
        pthread_mutex_unlock(&mutex_ready);
        // mover a EXEC
        pthread_mutex_lock(&mutex_exec);
        list_add(EXEC, query_a_desencolar);
        pthread_mutex_unlock(&mutex_exec);
        return query_a_desencolar;
    }
    else
    {   
        pthread_mutex_lock(&mutex_listaready);
        query_a_desencolar = algoritmo_prioridades(DESENCOLAR, NULL);
        pthread_mutex_unlock(&mutex_listaready);

        pthread_mutex_lock(&mutex_ready);
        list_remove_element(READY, query_a_desencolar);
        pthread_mutex_unlock(&mutex_ready);
        pthread_mutex_lock(&mutex_exec);
        list_add(EXEC, query_a_desencolar);
        pthread_mutex_unlock(&mutex_exec);
        return query_a_desencolar;
    }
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
    uint32_t offset = 0;

    memcpy(&mensaje->file_tag_length, buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    mensaje->file_tag = malloc(mensaje->file_tag_length);
    memcpy(mensaje->file_tag, buffer->stream + offset, mensaje->file_tag_length);
    offset += mensaje->file_tag_length;

    memcpy(&mensaje->contenido_length, buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    mensaje->contenido = malloc(mensaje->contenido_length);
    memcpy(mensaje->contenido, buffer->stream + offset, mensaje->contenido_length);

    return mensaje;
}

void mensaje_serializado_lectura(t_buffer* buffer,t_mensaje* mensaje){
  
    buffer->size = sizeof(uint32_t) + mensaje->file_tag_length + sizeof(uint32_t) + mensaje->contenido_length;

    buffer->stream = malloc(buffer->size);
    uint32_t offset = 0;

    memcpy(buffer->stream + offset, &mensaje->file_tag_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer->stream + offset, mensaje->file_tag, mensaje->file_tag_length);
    offset += mensaje->file_tag_length;

    memcpy(buffer->stream + offset, &mensaje->contenido_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(buffer->stream + offset, mensaje->contenido, mensaje->contenido_length);

}

void destruir_mensaje(t_mensaje* m){
    if(!m) return;
    free(m->file_tag);
    free(m->contenido);
    free(m);
}