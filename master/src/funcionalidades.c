#include <master.h>
#include <time.h>
#include <pthread.h>
#include <string.h>
// ------------ VARIABLES GLOBALES ------------
char *path_recibido;
t_list *lista_ready = NULL;

// ------------ TIMESTAMP ------------
uint64_t obtener_timestamp()
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// ------------ CREACIÓN DE QUERY ------------
void asignar_pid_unico(t_query *query)
{
    static uint32_t contador = 0;
    query->pid = ++contador;
}

t_query *crear_query(const char *path, const char *estado, uint32_t prioridad, double estimacion_inicial)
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

// ------------ SERIALIZACIÓN ------------
void *serializar_query(t_query *query, uint32_t *size_out)
{
    uint32_t total =
        sizeof(uint32_t) * 7 + sizeof(double) + sizeof(uint64_t) +
        query->path_length + query->estado_length;

    void *buffer = malloc(total);
    if (!buffer)
        return NULL;

    uint32_t offset = 0;
    memcpy(buffer + offset, &query->pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, &query->path_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, query->path, query->path_length);
    offset += query->path_length;
    memcpy(buffer + offset, &query->estado_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, query->estado, query->estado_length);
    offset += query->estado_length;
    memcpy(buffer + offset, &query->pc, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, &query->prioridad, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, &query->prioridad_inicial, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, &query->estimacion, sizeof(double));
    offset += sizeof(double);
    memcpy(buffer + offset, &query->timestamp_llegada, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    *size_out = total;
    return buffer;
}

t_query *deserializar_query(void *buffer)
{
    t_query *query = malloc(sizeof(t_query));
    if (!query)
        return NULL;

    uint32_t offset = 0;
    memcpy(&query->pid, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(&query->path_length, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    query->path = malloc(query->path_length);
    memcpy(query->path, buffer + offset, query->path_length);
    offset += query->path_length;

    memcpy(&query->estado_length, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    query->estado = malloc(query->estado_length);
    memcpy(query->estado, buffer + offset, query->estado_length);
    offset += query->estado_length;

    memcpy(&query->pc, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&query->prioridad, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&query->prioridad_inicial, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&query->estimacion, buffer + offset, sizeof(double));
    offset += sizeof(double);
    memcpy(&query->timestamp_llegada, buffer + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    return query;
}


t_query_path* deserializar_query_path(t_buffer* buffer) {
    t_query_path* query = malloc(sizeof(t_query_path));
    void* stream = buffer->stream;

    memcpy(&(query->query_size), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    query->query_path = malloc(query->query_size); 
    memcpy(query->query_path, stream, query->query_size);
    //query->query_path[query->query_size] = '\0';  // null-terminator
    stream += query->query_size;

    memcpy(&(query->prioridad), stream, sizeof(uint32_t));

    return query;
}
// ------------ ENVÍO / RECEPCIÓN ------------
void enviar_query(int socket_fd, t_query *query)
{
    uint32_t size;
    void *paquete = serializar_query(query, &size);
    if (!paquete)
        return;

    send(socket_fd, &size, sizeof(uint32_t), 0);
    send(socket_fd, paquete, size, 0);
    free(paquete);
}

t_query *recibir_query(int socket_fd)
{
    uint32_t size;
    if (recv(socket_fd, &size, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t))
        return NULL;

    void *buffer = malloc(size);
    if (!buffer)
        return NULL;

    if (recv(socket_fd, buffer, size, MSG_WAITALL) != size)
    {
        free(buffer);
        return NULL;
    }

    t_query *query = deserializar_query(buffer);
    free(buffer);
    return query;
}
t_query *gestiona_envios(char *alg_planificacion)
{

    if (strcmp(alg_planificacion, "FIFO") == 0)
    {
        t_query *query_desencolada = algoritmo_FIFO(2, NULL);
        return query_desencolada;
    }
    else
    {
        t_query *query_desencolada1 = algoritmo_prioridades(2, NULL, 0);
        return query_desencolada1;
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

// Devuelve un puntero a t_query cuando desencola, o NULL si solo encolamos
t_query *algoritmo_FIFO(int op, char *path_recibido)
{
    t_queue *cola_ready = NULL;
    switch (op)
    {
    case 1: // Crear y encolar
    {
        if (!path_recibido)
            return NULL;

        if (cola_ready == NULL)
            cola_ready = queue_create(); // inicializa la cola si no existe

        t_query *query = crear_query(path_recibido, "READY", 1, 0.0);
        if (!query)
            return NULL;

        queue_push(cola_ready, query); // ✅ encola el proceso
        free(path_recibido);           // liberamos el path recibido

        return NULL;
    }
    case 2: // Desencolar (siguiente a ejecutar)
    {
        if (cola_ready == NULL || queue_is_empty(cola_ready))
            return NULL;

        t_query *query = queue_pop(cola_ready); // ✅ saca el primero (FIFO)
        return query;
    }

    default:
        return NULL;
    }
}
//Algoritmo de planificación con prioridades y aging
t_query* algoritmo_prioridades(int op, char *path_recibido, int prioridad_recibida) {
    switch (op) {
    case 1: { // Encolar
        if (lista_ready == NULL)
            lista_ready = list_create();

        t_query* query = crear_query(path_recibido, "READY", prioridad_recibida, 0.0);

        // Insertar ordenado por prioridad inicial
        int i;
        for (i = 0; i < list_size(lista_ready); i++) {
            t_query* otro = list_get(lista_ready, i);
            if (otro->prioridad_inicial > query->prioridad_inicial) {
                list_add_in_index(lista_ready, i, query);
                break;
            }
        }
        if (i == list_size(lista_ready))
            list_add(lista_ready, query);

        free(path_recibido);
        return NULL;
    }

    case 2: { 
        // Desencolar con aging
        if (lista_ready == NULL || list_is_empty(lista_ready))
            return NULL;

        for (int i = 0; i < list_size(lista_ready); i++) {
            t_query* query = list_get(lista_ready, i);
            int64_t tiempo_ready = temporal_gettime(query->tiempo_ready);

            if (tiempo_ready >= tiempo_aging && query->prioridad_inicial > 0) {
                // Aging: mejorar prioridad
                query->prioridad_inicial--;

                list_remove(lista_ready, i);

                // Reinsertar ordenado
                bool insertado = false;
                for (int j = 0; j < list_size(lista_ready); j++) {
                    t_query* otro = list_get(lista_ready, j);
                    if (otro->prioridad_inicial > query->prioridad_inicial) {
                        list_add_in_index(lista_ready, j, query);
                        insertado = true;
                        break;
                    }
                }
                if (!insertado)
                    list_add(lista_ready, query);

                log_info(logger, "Proceso %u mejoró prioridad por aging. Nueva: %u",
                         query->pid, query->prioridad_inicial);
                break; // Solo un cambio por iteración
            }
        }

        t_query* seleccionado = list_remove(lista_ready, 0);
        temporal_stop(seleccionado->tiempo_ready);
        int64_t ms = temporal_gettime(seleccionado->tiempo_ready);
        log_info(logger, "Proceso %u estuvo %ld ms en READY", seleccionado->pid, ms);
        return seleccionado;
    }

    default:
        return NULL;
    }
}
// ------------ MANEJO DE CLIENTES ------------
void *manejar_cliente_worker(void *socket_cliente_ptr)
{
    int socket_worker = *(int *)socket_cliente_ptr;
    enviar_handshake(socket_worker, HANDSHAKE_MASTER);
    free(socket_cliente_ptr);
    log_info(logger, "Nuevo worker conectado (socket %d)", socket_worker);
    int op_code = recibir_handshake(socket_worker);
    switch (op_code)
    {
    case ENVIAR_PATH:
    {   
        path_recibido="hola.txt";
        //enviar_handshake(socket_worker, RECIBIR_PATH);
        //enviar_mensaje(path_recibido, socket_worker);
        t_paquete* paquete = crear_paquete(RECIBIR_PATH);
        log_info(logger, "Codigo operacion enviado: %u", RECIBIR_PATH);
         agregar_a_paquete(paquete,path_recibido,strlen(path_recibido));
       //agregar_uint32_a_paquete(paquete,query->query_id);
         enviar_paquete(paquete,socket_worker);
         log_info(logger, "Path enviado a Worker: %s", path_recibido);
         eliminar_paquete(paquete);
        break;
    }
    case ENVIAR_QUERY:
    {
        enviar_handshake(socket_worker, RECIBIR_QUERY);
        t_query *query_desencolada = gestiona_envios(alg_planificacion);
        enviar_query(socket_worker, query_desencolada);
        liberar_query(query_desencolada);
        break;
    }
    default:
        log_warning(logger, "Operación desconocida en worker.");
        break;
    }

    log_info(logger, "Worker desconectado.");
    close(socket_worker);
    return NULL;
}

void* manejar_cliente_query(void* socket_cliente_ptr) {
    
    int socket_query = *(int*)socket_cliente_ptr;
    t_paquete* paquete_del_query = malloc(sizeof(t_paquete));
    paquete_del_query->buffer = malloc(sizeof(t_buffer));
    
    
    enviar_handshake(socket_query, HANDSHAKE_MASTER);
    free(socket_cliente_ptr);

    recv(socket_query, &(paquete_del_query->codigo_operacion), sizeof(uint8_t), 0);
    recv(socket_query, &(paquete_del_query->buffer->size), sizeof(uint32_t), 0);
    paquete_del_query->buffer->stream = malloc(paquete_del_query->buffer->size);
    recv(socket_query, paquete_del_query->buffer->stream, paquete_del_query->buffer->size, 0);

    if(paquete_del_query->codigo_operacion == RECIBIR_PATH){
            //importante despues liberar query y paquete_del_query
           t_query_path* query = deserializar_query_path(paquete_del_query->buffer); 
            log_info(logger,"se recibio el querypath:%s,con la prioridad:%d",query->query_path,query->prioridad);
            path_recibido = query->query_path;
            //Comparación de strings correcta
            if (strcmp(alg_planificacion, "FIFO") == 0)
            {
               algoritmo_FIFO(1, query->query_path);
           }
            else if (strcmp(alg_planificacion, "PRIORIDADES") == 0)
            {
               algoritmo_prioridades(1, query->query_path, query->prioridad); // Debe recibir el path también
            }
           else
            {
               log_warning(logger, "Algoritmo de planificación desconocido: %s", alg_planificacion);
               free(query->query_path);
            }
           free(query);
        }
    free(paquete_del_query->buffer->stream);
    free(paquete_del_query->buffer);
    free(paquete_del_query);
    return NULL;
}





    
   
    // switch (recibir_operacion(socket_query))
    // {
    // case RECIBIR_PATH:
    //     char *path_recibido = recibir_mensaje(socket_query);
    //     // Comparación de strings correcta
    //     if (strcmp(alg_planificacion, "FIFO") == 0)
    //     {
    //         algoritmo_FIFO(1, path_recibido);
    //     }
    //     else if (strcmp(alg_planificacion, "PRIORIDADES") == 0)
    //     {
    //         algoritmo_prioridades(1, path_recibido, prioridad_recibida); // Debe recibir el path también
    //     }
    //     else
    //     {
    //         log_warning(logger, "Algoritmo de planificación desconocido: %s", alg_planificacion);
    //         free(path_recibido);
    //     }
    //     break;
    // default:
    //     log_warning(logger, "Operación desconocida en query.");
    //     break;
    // }