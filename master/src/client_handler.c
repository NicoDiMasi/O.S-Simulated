#include <master.h>
#include <time.h>
#include <pthread.h>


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

        switch (op_code){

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
            uint32_t basura;
            recv(socket_worker, &basura, sizeof(uint32_t), MSG_WAITALL);
            uint32_t guarda_id;
            recv(socket_worker, &guarda_id, sizeof(uint32_t), MSG_WAITALL);
            int socket_query_buscado = obtener_socket_por_queryid(asociador_socket_query, guarda_id);
            armar_query(worker_id);
            t_paquete *paquete = crear_paquete(EXIT_QUERY);
            char* mensaje = "FINALIZO LA QUERY";
            agregar_a_paquete(paquete,mensaje,strlen(mensaje + 1));
            enviar_paquete(paquete,socket_query_buscado);
            eliminar_paquete(paquete);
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
        t_query_path* query = deserializar_query_path(paquete_del_query->buffer);
        if (q_control != NULL && query->prioridad < q_control->prioridad)
        {
            enviar_handshake(socket_auxiliar1, DESALOJAR_QUERY);
        }
        log_info(logger, "se recibio el querypath:%s,con la prioridad:%d", query->query_path, query->prioridad);
        path_recibido = query->query_path;
        
        t_query *query_creada = crear_query(query->query_path, "READY", query->prioridad, 0);

        // UNA VEZ CREADA LA QUERY, ASOCIA SOCKET_QUERY AL QUERY->ID
        uint32_t* pid = malloc(sizeof(uint32_t));
        *pid = query_creada->pid;
        dictionary_put(asociador_socket_query,string_itoa(*socket_query), pid);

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


