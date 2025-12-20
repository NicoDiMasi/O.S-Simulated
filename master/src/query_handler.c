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

t_query* gestiona_envios(char *alg_planificacion) {
  pthread_mutex_lock(&mutex_ready);

    if (list_is_empty(READY)) {
        pthread_mutex_unlock(&mutex_ready);
        return NULL;
    }

    t_query* query;

    if (strcmp(alg_planificacion, "FIFO") == 0)
        query = algoritmo_FIFO(READY);
    else
        query = algoritmo_prioridades(READY);

    pthread_mutex_unlock(&mutex_ready);

    if (query == NULL)
        return NULL;

    pthread_mutex_lock(&mutex_exec);
    list_add(EXEC, query);
    pthread_mutex_unlock(&mutex_exec);

    return query;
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
t_query* obtener_query_por_socket(t_dictionary* diccionario, int socketWorker)
{
    char key[20];
    snprintf(key, sizeof(key), "%d", socketWorker);

    if (!dictionary_has_key(diccionario, key)) {
        return NULL;
    }

    return (t_query*) dictionary_get(diccionario, key);
}

bool comparar_prioridad(void* a, void* b) {
    t_query* q1 = (t_query*) a;
    t_query* q2 = (t_query*) b;

    // menor número = mayor prioridad
    if (q1->prioridad != q2->prioridad)
        return q1->prioridad < q2->prioridad;

    // empate → FIFO (tiempo en READY)
    return temporal_gettime(q1->tiempo_ready) > temporal_gettime(q2->tiempo_ready);
}

void replanificar_ready(void) {
    pthread_mutex_lock(&mutex_ready);
    list_sort(READY, comparar_prioridad);
    pthread_mutex_unlock(&mutex_ready);
}

bool comparar_prioridad_y_fifo(void* a, void* b) {
    t_query* q1 = a;
    t_query* q2 = b;

    if (q1->prioridad != q2->prioridad)
        return q1->prioridad < q2->prioridad;

    return temporal_gettime(q1->tiempo_ready) > temporal_gettime(q2->tiempo_ready);
}

//aging
bool replanificar_ready_locked(void) {
    bool cambio = false;

    for (int i = 0; i < list_size(READY); i++) {
        t_query* q = list_get(READY, i);

        int64_t espera = temporal_gettime(q->tiempo_ready);

        //Query 0 se le modificara la prioridad a 1 (restado 3 veces)

        //Query 0 se le modificara la prioridad a 1 (restado 2 veces)

        // todo el tiempo en efecto: aplica escalones acumulados
        int cant_veces_aging = espera / tiempo_aging;
        int prioridad_vieja = q->prioridad ;

        if(cant_veces_aging == 0 || q->prioridad == 0){
            //log_debug(logger,"No se actualizo la query %d porque su prioridad es %d o lo que se le resta es %d",q->pid,q->prioridad, cant_veces_aging);
            continue;
        }
        else{
            if(cant_veces_aging <= q->prioridad) {
                q->prioridad -= cant_veces_aging;
                log_info(logger,"## Query %d Cambio de prioridad: %d - %d",q->pid, prioridad_vieja, q->prioridad );
                cambio = true;
                //log_debug(logger,"Query %d se le modificara la prioridad a %d (restado %d veces)",q->pid,q->prioridad, cant_veces_aging);
            }
            else{
                q->prioridad = 0;
                log_info(logger,"## Query %d Cambio de prioridad: %d - %d",q->pid, prioridad_vieja, q->prioridad );
                cambio = true;
                //log_info(logger,"Query %d se le modificara la prioridad a %d",q->pid,q->prioridad);
            }
        }

        temporal_destroy(q->tiempo_ready);
        q->tiempo_ready = temporal_create();
    
    }
    
    if (cambio) {
        list_sort(READY, comparar_prioridad);
    }

    return cambio;
}

void* hilo_aging(void* _) {
    while (1) {
        sem_wait(&sem_hay_desalojo);

        while(!list_is_empty(READY)){
            bool cambio = false;

            pthread_mutex_lock(&mutex_ready);
            cambio = replanificar_ready_locked(); // consulta si es necesario replanificar y ordena la lista ready
            pthread_mutex_unlock(&mutex_ready);
            

            // Si cambió por aging, re-evaluo desalojo
            // if (cambio) {
            //     evaluar_desalojo_por_ready();
            // }

            t_query* query_EXEC_menor_prioridad;

            pthread_mutex_lock(&mutex_exec);
            if(!list_is_empty(EXEC)){
                query_EXEC_menor_prioridad = query_en_EXEC_menor_prioridad();
            }
            pthread_mutex_unlock(&mutex_exec);

            pthread_mutex_lock(&mutex_ready);

            t_query* query_de_ready = list_get(READY,0);

            if(query_EXEC_menor_prioridad->prioridad > query_de_ready->prioridad){
                pthread_mutex_unlock(&mutex_ready);
                solicito_desalojo(query_EXEC_menor_prioridad);
            }
            else
                pthread_mutex_unlock(&mutex_ready);
            usleep(tiempo_aging * 1000); 
        }
        
    }

    return NULL;
}

void desalojar_query(t_query* query_desalojada, t_query* query_para_EXEC){

}

t_query* query_en_EXEC_menor_prioridad(){

    t_query* query_minima_prioridad = list_get(EXEC,0);

     for (int i = 1; i < list_size(EXEC); i++) {
        
        t_query* query_a_comparar = list_get(EXEC, i);

        if(query_a_comparar->prioridad > query_minima_prioridad->prioridad){
            query_minima_prioridad = query_a_comparar;
        }
     }
     return query_minima_prioridad;
}



void evaluar_desalojo_por_ready(void) {
    // Si hay worker libre, no hace falta desalojar
    if (list_size(EXEC) < cantidad_workers) return;

    // Tomo la mejor prioridad READY (sin agarrar punteros vivos de más)
    int mejor_prio = -1;

    pthread_mutex_lock(&mutex_ready);
    if (!list_is_empty(READY)) {
        t_query* best = list_get(READY, 0); // ya ordenada
        mejor_prio = best->prioridad;
    }
    pthread_mutex_unlock(&mutex_ready);

    if (mejor_prio < 0) return;

    // Buscar víctima: la peor en EXEC que sea peor que mejor_prio
    t_query* victima = NULL;

    pthread_mutex_lock(&mutex_exec);
    for (int i = 0; i < list_size(EXEC); i++) {
        t_query* q_exec = list_get(EXEC, i);

        if (q_exec->prioridad > mejor_prio) {
            if (!victima || q_exec->prioridad > victima->prioridad) {
                victima = q_exec;
            }
        }
    }
    pthread_mutex_unlock(&mutex_exec);

    if (victima) {
        solicito_desalojo(victima);
    }
}



static void timespec_add_ms(struct timespec* ts, long ms) {
    ts->tv_sec  += ms / 1000;
    ts->tv_nsec += (ms % 1000) * 1000000L;
    if (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec++;
        ts->tv_nsec -= 1000000000L;
    }
}

void* hilo_aging_new(void* _) {
    for (;;) {

        // 1) Si READY está vacío, no tiene sentido tickear: espero señal
        pthread_mutex_lock(&mutex_ready);
        bool empty = list_is_empty(READY);
        pthread_mutex_unlock(&mutex_ready);

        if (empty) {
            pthread_mutex_lock(&mutex_aging);
            pthread_cond_wait(&cv_aging, &mutex_aging);
            pthread_mutex_unlock(&mutex_aging);
            continue;
        }

        // 2) Espero hasta el próximo tick de aging (sin usleep)
        struct timespec deadline;
        clock_gettime(CLOCK_REALTIME, &deadline);
        timespec_add_ms(&deadline, tiempo_aging);

        pthread_mutex_lock(&mutex_aging);
        int rc = pthread_cond_timedwait(&cv_aging, &mutex_aging, &deadline);
        pthread_mutex_unlock(&mutex_aging);

        // 3) Solo en timeout (tick real) hago aging + posible desalojo
        if (rc != ETIMEDOUT) {
            // se despertó por señal (entró/salió algo), pero NO fue tick:
            // podés simplemente seguir; el tick lo define ETIMEDOUT.
            continue;
        }

        if (strcmp(alg_planificacion, "PRIORIDADES") != 0)
            continue;

        // Aging + sort
        bool cambio = false;
        int prio_best_ready = -1;

        pthread_mutex_lock(&mutex_ready);
        if (!list_is_empty(READY)) {
            cambio = replanificar_ready_locked();
            if (!list_is_empty(READY)) {
                prio_best_ready = ((t_query*)list_get(READY, 0))->prioridad;
            }
        }
        pthread_mutex_unlock(&mutex_ready);

        if (!cambio || prio_best_ready < 0)
            continue;

        // 4) Comparar con EXEC para posible desalojo
        // OJO: no uses puntero de EXEC fuera del lock, copiá workerID/prioridad
        int worker_victima = -1;
        int prio_victima   = -1;

        pthread_mutex_lock(&mutex_exec);
        if (list_size(EXEC) == cantidad_workers) {
            for (int i = 0; i < list_size(EXEC); i++) {
                t_query* q_exec = list_get(EXEC, i);
                if (q_exec->prioridad > prio_best_ready) {
                    if (worker_victima == -1 || q_exec->prioridad > prio_victima) {
                        worker_victima = q_exec->workerID;
                        prio_victima   = q_exec->prioridad;
                    }
                }
            }
        }
        pthread_mutex_unlock(&mutex_exec);

        if (worker_victima != -1) {
            // ideal: hacé solicito_desalojo_worker(worker_victima)
            t_query tmp = {.workerID = worker_victima};
            solicito_desalojo(&tmp);
        }
    }
    return NULL;
}