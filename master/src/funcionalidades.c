#include <master.h>
#include <time.h>
#include <pthread.h>

// Path actual recibido desde el módulo Query
char *path_recibido = NULL;
// Listas y colas globales
t_list *lista_ready = NULL;
t_queue *cola_ready = NULL;
t_list *READY = NULL;
t_list *EXEC = NULL;
t_list *EXIT = NULL;
t_query *q_control;
t_list *query_conectadas = NULL;
t_dictionary *asociador_ = NULL;
t_dictionary *asociador_socket_query = NULL;

t_dictionary* sockets_worker = NULL;

// Sockets y datos auxiliares
int socket_auxiliar = 0;
int socket_auxiliar1 = 0;
char *mensaje_lectura = NULL;

// Datos del Worker y planificador
uint32_t worker_actual = 0;
uint32_t cantidad_workers = 0;
// Contadores auxiliares
uint32_t pc_auxiliar = 0;
uint32_t pc_base = 0;

// ------------ INICIALIZACIÓN ------------

void inicializar_estructuras(void)
{
    // Inicializamos las estructuras globales si no existen
    if (lista_ready == NULL)
        lista_ready = list_create();

    if (cola_ready == NULL)
        cola_ready = queue_create();

    if (query_conectadas == NULL)
        query_conectadas = list_create();


    

    // Esto es un diccionario que asocia los sockets workers con las query_ID enviadas
    if (asociador_ == NULL)
        asociador_ = dictionary_create();
    if (asociador_socket_query == NULL)
        asociador_socket_query = dictionary_create();
    if(sockets_worker == NULL)
        sockets_worker = dictionary_create();
    // cola de ready y otras para gestiones
    if (READY == NULL)
        READY = list_create();
    if (EXEC == NULL)
        EXEC = list_create();
    if (EXIT == NULL)
        EXIT = list_create();
    log_info(logger, "Estructuras inicializadas correctamente");
}

// ------------ CREACIÓN DE QUERY ------------
void asignar_pid_unico(t_query *query)
{
    static uint32_t contador = 0;
    query->pid = ++contador;
}

t_query *crear_query(const char *path, const char *estado, uint32_t prioridad, uint32_t pc)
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

    query->pc = pc;
    query->prioridad = prioridad;
    query->prioridad_inicial = prioridad;
    query->tiempo_ready = temporal_create();

    return query;
}

// ------------ SERIALIZACIÓN ------------
void serializar_query(t_paquete *paquete, t_query *query)
{
    // Cargo el ID
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &query->pid, sizeof(uint32_t));
    paquete->buffer->size += sizeof(uint32_t);
    // Cargo el PC
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &query->pc, sizeof(uint32_t));
    paquete->buffer->size += sizeof(uint32_t);
}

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
t_paquete *recibir_paquete(int socket_cliente)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));

    // Primero recibimos el código de operación
    recv(socket_cliente, &(paquete->codigo_operacion), sizeof(int), MSG_WAITALL);

    // Luego el tamaño del buffer
    paquete->buffer = malloc(sizeof(t_buffer));
    recv(socket_cliente, &(paquete->buffer->size), sizeof(int), MSG_WAITALL);

    // Reservamos memoria para el stream y lo recibimos
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket_cliente, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    return paquete;
}

t_query_path *deserializar_query_path(t_buffer *buffer)
{
    t_query_path *query = malloc(sizeof(t_query_path));
    void *stream = buffer->stream;

    memcpy(&(query->query_size), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    query->query_path = malloc(query->query_size);
    memcpy(query->query_path, stream, query->query_size);
    query->query_path[query->query_size] = '\0'; // null-terminator
    stream += query->query_size;

    memcpy(&(query->prioridad), stream, sizeof(uint32_t));

    return query;
}

t_worker_id *deserializar_worker_id(t_buffer *buffer)
{
    t_worker_id *id = malloc(sizeof(t_query_path));
    void *stream = buffer->stream;

    memcpy(&(id->query_size), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    memcpy(&(id->worker_ID), stream, sizeof(uint32_t));

    return id;
}

// ------------ ENVÍO / RECEPCIÓN ------------
// void enviar_query(int socket_fd, t_query *query)
// {
//     uint32_t size;
//     void *paquete = serializar_query(query, &size);
//     if (!paquete)
//         return;

//     send(socket_fd, &size, sizeof(uint32_t), 0);
//     send(socket_fd, paquete, size, 0);
//     free(paquete);
// }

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
        t_query *query_desencolada = algoritmo_FIFO(2, NULL);
        list_add(READY, query_desencolada);
        query_sacada_de_ready = list_get(READY, 0);
        return query_sacada_de_ready;
    }
    else
    {
        t_query *query_desencolada1 = algoritmo_prioridades(2, NULL);
        list_add(READY, query_desencolada1);
        query_sacada_de_ready = list_get(READY, query_desencolada1->pid);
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
t_query *algoritmo_FIFO(int op, t_query *query)
{
    switch (op)
    {
    case 1: // Crear y encolar
    {
        if (!path_recibido)
            return NULL;

        if (cola_ready == NULL)
            cola_ready = queue_create(); // inicializa la cola si no existe

        if (!query)
            return NULL;

        queue_push(cola_ready, query); // ✅ encola el proceso
        // free(path_recibido);           // liberamos el path recibido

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
// Algoritmo de planificación con prioridades y aging
t_query *algoritmo_prioridades(int op, t_query *query)
{
    switch (op)
    {
    case 1:
    { // Encolar
        if (lista_ready == NULL)
            lista_ready = list_create();

        // Insertar ordenado por prioridad inicial
        int i;
        for (i = 0; i < list_size(lista_ready); i++)
        {
            t_query *otro = list_get(lista_ready, i);
            if (otro->prioridad_inicial > query->prioridad_inicial)
            {
                list_add_in_index(lista_ready, i, query);
                break;
            }
        }
        if (i == list_size(lista_ready))
            list_add(lista_ready, query);

        free(path_recibido);
        return NULL;
    }

    case 2:
    {
        // Desencolar con aging
        if (lista_ready == NULL || list_is_empty(lista_ready))
            return NULL;

        for (int i = 0; i < list_size(lista_ready); i++)
        {
            t_query *query1 = list_get(lista_ready, i);
            int64_t tiempo_ready = temporal_gettime(query1->tiempo_ready);

            if (tiempo_ready >= tiempo_aging && query1->prioridad_inicial > 0)
            {
                // Aging: mejorar prioridad
                query1->prioridad_inicial--;

                list_remove(lista_ready, i);

                // Reinsertar ordenado
                bool insertado = false;
                for (int j = 0; j < list_size(lista_ready); j++)
                {
                    t_query *otro = list_get(lista_ready, j);
                    if (otro->prioridad_inicial > query1->prioridad_inicial)
                    {
                        list_add_in_index(lista_ready, j, query);
                        insertado = true;
                        break;
                    }
                }
                if (!insertado)
                    list_add(lista_ready, query1);

                log_info(logger, "Proceso %u mejoró prioridad por aging. Nueva: %u",
                         query1->pid, query->prioridad_inicial);
                break; // Solo un cambio por iteración
            }
        }

        t_query *seleccionado = list_remove(lista_ready, 0);
        temporal_stop(seleccionado->tiempo_ready);
        int64_t ms = temporal_gettime(seleccionado->tiempo_ready);
        log_info(logger, "Proceso %u estuvo %ld ms en READY", seleccionado->pid, ms);
        return seleccionado;
    }

    default:
        return NULL;
    }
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
    if (lista == NULL || list_is_empty(lista))
    {
        log_warning(logger, "La lista está vacía, no se puede buscar PID %u", pid);
        return NULL;
    }

    for (int i = 0; i < list_size(lista); i++)
    {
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
// ------------ MANEJO DE CLIENTES ------------
void *manejar_cliente_worker(void *socket_cliente_ptr)
{
    cantidad_workers++;
    int socket_worker = *(int *)socket_cliente_ptr;
    free(socket_cliente_ptr);
    enviar_handshake(socket_worker, HANDSHAKE_MASTER);
    uint32_t worker_id;
    int bytes;
    bytes = recv(socket_worker, &worker_id, sizeof(uint32_t), 0); // Recibo workerID - luego servira para chequear que worker esta ocupado/libre
    if (bytes <= 0)
    {
        log_error(logger, "No se recibio el Worker-ID correctamente");
    }
    // Hay query disponible? -> hay worker disponible? -> poner a laburar al worker.
    log_info(logger, "## Se conecta el Worker %d - Cantidad total de Workers: %d", worker_id, cantidad_workers);


    dictionary_put(sockets_worker,string_itoa(worker_id),&socket_worker);

    while(1){
        uint32_t op_code = recibir_operacion(socket_worker);

        log_debug(logger, "Recibida la operacion: %s (%d)", opcode_to_string(op_code), op_code);
        fflush(stdout);

        switch (op_code)
        {

    // case ENVIO_WORKER_ID:
    // {
    //     // lo comento que me tira error de compilacion

    //     t_worker_id *work_id = deserializar_worker_id(paquete_del_worker->buffer);
    //     log_info(logger, "ID DE WORKER RECIBIDO=%d", work_id->worker_ID);
    //     worker_actual = work_id->worker_ID;
    // }

    // COMENTO LA SOLUCION PARA CONECTAR CON QUERY_CONTROL (ALEX)
    // Solucion temporaria - Esto lo tenemos que hacer cuando se chequee que hay query disponible.
        case ENVIAR_PATH:
        {
            int query_id = 3;
            t_paquete *paquete = crear_paquete(RECIBIR_PATH);
            log_info(logger, "Codigo operacion enviado: %u", RECIBIR_PATH);
            agregar_a_paquete(paquete, path_recibido, strlen(path_recibido));
            agregar_uint32_a_paquete(paquete, query_id);
            enviar_paquete(paquete, socket_worker);
            log_info(logger, "Path enviado a Worker: %s", path_recibido);
            eliminar_paquete(paquete);
            break;
        }
        case ENVIAR_QUERY:
        {
            armar_query(worker_id);

            break;
        }
        case FINALIZAR_QUERY:
        {
            t_paquete *paquete_recibido = recibir_paquete(socket_worker);
            t_query *query_vuelta_de_worker = deserializar_query(paquete_recibido->buffer);
            t_query *query_buscada = buscar_query_por_pid(EXEC, query_vuelta_de_worker->pid);
            set_estado(query_buscada, 1);
            algoritmo_prioridades(1, query_buscada);
            armar_query(worker_id);
            free(query_buscada);
            break;
        }
        case DEVOLVER_QUERY:
        {
            uint32_t guarda_id;
            recv(socket_worker, &guarda_id, sizeof(uint32_t), MSG_WAITALL);
            int socket_query_buscado = obtener_socket_por_queryid(asociador_socket_query, guarda_id);
            armar_query(worker_id);
            enviar_handshake(socket_query_buscado, EXIT_QUERY);
            free(socket_query_buscado);
        }
        case LECTURA:
            mensaje_lectura = recibir_mensaje(socket_worker);
        default:
            log_warning(logger, "Operación desconocida en worker.");
            abort();
        break;
        }
    }
    if (socket_worker == -1)
    {
        uint32_t* query_id = dictionary_get(sockets_worker, string_itoa(worker_id));
        int socket_query = obtener_socket_por_queryid(asociador_socket_query, query_id);
        enviar_handshake(socket_query, EXIT_QUERY);
        t_query *query_eror = buscar_query_por_pid(EXEC, query_id);
        set_estado(query_eror, 4); // SETEA LA QUERY COMO ERROR
        list_add(EXIT, query_eror);
        cantidad_workers--;
        log_info(logger, "## Se desconecta el Worker %d - Se finaliza la Query %d - Cantidad total de Workers: %d", worker_id, query_id, cantidad_workers);
    }
    return NULL;
}
void *manejar_cliente_query(void *socket_cliente_ptr)
{  
    //query ahora es un puntero asi que hay que liberarlo antes de eliminar la lista
    int* socket_query = malloc(sizeof(int));
    *socket_query = *(int*)socket_cliente_ptr;
    list_add(query_conectadas, socket_query);
    t_paquete *paquete_del_query = malloc(sizeof(t_paquete));
    paquete_del_query->buffer = malloc(sizeof(t_buffer));

    enviar_handshake(*socket_query, HANDSHAKE_MASTER);
    free(socket_cliente_ptr);
    recv(*socket_query, &(paquete_del_query->codigo_operacion), sizeof(uint32_t), 0);
    recv(*socket_query, &(paquete_del_query->buffer->size), sizeof(uint32_t), 0);
    paquete_del_query->buffer->stream = malloc(paquete_del_query->buffer->size);
    recv(*socket_query, paquete_del_query->buffer->stream, paquete_del_query->buffer->size, 0);

    if (paquete_del_query->codigo_operacion == RECIBIR_PATH)
    {
        // importante despues liberar query y paquete_del_query
        t_query_path *query = deserializar_query_path(paquete_del_query->buffer);
        if (q_control != NULL && query->prioridad < q_control->prioridad)
        {
            enviar_handshake(socket_auxiliar1, DESALOJAR_QUERY);
        }
        log_info(logger, "se recibio el querypath:%s,con la prioridad:%d", query->query_path, query->prioridad);
        path_recibido = query->query_path;

        t_query *query_creada = crear_query(query->query_path, "READY", query->prioridad, 0);

        // UNA VEZ CREADA LA QUERY, ASOCIA SOCKET_QUERY AL QUERY->ID
        dictionary_put(asociador_socket_query,string_itoa(socket_query), query_creada->pid);

        if (strcmp(alg_planificacion, "FIFO") == 0)
        {
            algoritmo_FIFO(1, query_creada);
        }
        else if (strcmp(alg_planificacion, "PRIORIDADES") == 0)
        {
            algoritmo_prioridades(1, query_creada); // Debe recibir el path también
        }
        else
        {
            log_warning(logger, "Algoritmo de planificación desconocido: %s", alg_planificacion);
            free(query->query_path);
        }
        free(query);
    }
    if (paquete_del_query->codigo_operacion == LECTURA)
    {
        enviar_mensaje(mensaje_lectura, *socket_query);
        log_info(logger, "Mensaje de lectura enviado: %s", mensaje_lectura);
    }

    free(paquete_del_query->buffer->stream);
    free(paquete_del_query->buffer);
    free(paquete_del_query);

    if (socket_query == -1)
    {   uint32_t* id_query = dictionary_get(asociador_socket_query, string_itoa(socket_query));
        if (verifica_query_lista(id_query, READY) == true)
        {
            t_query *q_sale = buscar_query_por_pid(READY, id_query);
            set_estado(q_sale, 3);
            log_info(logger, "Se desconecto la query: %d", q_sale->pid);
            list_add(EXIT, q_sale);
            free(q_sale);
        }
        else if (verifica_query_lista(id_query, EXEC) == true)
        {
            t_query *q_sale = buscar_query_por_pid(EXEC, id_query);
            int* socket_worker_buscador = obtener_socket_por_queryid(sockets_worker, q_sale->pid);
            t_paquete *paquete2 = crear_paquete(QUERY_DESCONECTADA);
            agregar_uint32_a_paquete(paquete2, q_sale->pid);
            enviar_paquete(paquete2, socket_worker_buscador);
            if (recibir_operacion(socket_worker_buscador) == RECIBIR_CONTEXTO)
            {
                t_paquete *paquete_recibido_contexto = recibir_paquete(socket_worker_buscador);
                t_query *query_vuelta_de_worker2 = deserializar_query(paquete_recibido_contexto->buffer);
                q_sale->pc = query_vuelta_de_worker2->pc;
            }
            set_estado(q_sale, 3);
            log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", q_sale->pid, q_sale->prioridad, cantidad_workers);
            list_add(EXIT, q_sale);
            free(q_sale);
            free(paquete2);
            free(socket_worker_buscador);
        } 
    }
    return NULL;
}

bool verifica_query_lista(uint32_t pid, t_list *lista)
{

    if (lista == NULL || list_is_empty(lista))
    {
        log_warning(logger, "La lista está vacía");
        return NULL;
    }

    for (int i = 0; i < list_size(lista); i++)
    {
        t_query *query = buscar_query_por_pid(lista, pid);
        if (query->pid == pid)
        {
            log_info(logger, "Se encontró la query con PID %u", pid);
            return true;
        }
        else
        {
            log_info(logger, "No se encontró ninguna query con PID %u", pid);
            return false;
        }
    }
}

void armar_query(uint32_t worker_id)
{
    t_paquete *paquete1 = crear_paquete(RECIBIR_QUERY);
    //ACA muere 1/12
    t_query *query_desencolada = gestiona_envios(alg_planificacion);
    if (q_control != NULL)
    {
        q_control = query_desencolada;
    }
    //char msj[1000];
    //sprintf(msj, "%d", dictionary_get(sockets_worker, worker_id));
    dictionary_put(asociador_, string_itoa(worker_id), query_desencolada->pid);
    set_estado(query_desencolada, 2);
    //t_list *l1 = list_get(READY, query_desencolada->pid - 1);
    list_add(EXEC, query_desencolada);
    //serializar_query(paquete1, query_desencolada);
    agregar_uint32_a_paquete(paquete1, query_desencolada->pid);
    agregar_uint32_a_paquete(paquete1, query_desencolada->pc);
    agregar_a_paquete(paquete1, query_desencolada->path, query_desencolada->path_length);
    int* socket_worker = dictionary_get(sockets_worker, string_itoa(worker_id));
    log_debug(logger,"%d",*socket_worker);
    enviar_paquete(paquete1, *socket_worker);
    log_info(logger, "## Se envía la Query %d (%d) al Worker %d", query_desencolada->pid, query_desencolada->prioridad, worker_id);
    eliminar_paquete(paquete1);
    //free(l1);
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
        if (val == NULL)
            continue;

        uint32_t stored_pid = *((uint32_t *)val);
        if (stored_pid == query_id)
        {
            socket_result = atoi(key); // convertimos la clave (string) a int socket
            break;
        }
    }

    list_destroy(keys); // destruye la lista de claves (no libera las claves en sí)
    return socket_result;
}