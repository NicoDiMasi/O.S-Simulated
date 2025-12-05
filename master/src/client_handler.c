#include <master.h>
#include <time.h>
#include <pthread.h>


//reever todo el flujo
void *manejar_cliente_worker(void *socket_cliente_ptr)
{
    cantidad_workers++;
    //al final del hilo debo de hacer free(socket_worker) y nada mas, no destruir el diccionario con free.;
    int* socket_worker = socket_cliente_ptr;

    enviar_handshake(*socket_worker, HANDSHAKE_MASTER);
    uint32_t worker_id;
    int bytes;
    bytes = recv(*socket_worker, &worker_id, sizeof(uint32_t), 0); 
    if (bytes <= 0){
        log_error(logger, "No se recibio el Worker-ID correctamente");
    }

    // Hay query disponible? -> hay worker disponible? -> poner a laburar al worker.
    log_info(logger, "## Se conecta el Worker %d - Cantidad total de Workers: %d", worker_id, cantidad_workers);


    char* key_wID = string_itoa(worker_id); 
    dictionary_put(socketWorker_por_workerID, key_wID, socket_worker);
    free(key_wID); // dentro del diccionario se creo una copia de la key, que se limpiara cuando se destruya.

    bool seguir = true;

    while (seguir){

        op_code op = recibir_operacion(*socket_worker); 

        if (op <= 0){ // error / desconexion
            log_info(logger, "Worker desconectado (fd=%d)", *socket_worker);
            op = WORKER_DESCONECTADO;
        }

        log_debug(logger, "Recibida la operacion: %s (%d)", opcode_to_string(op), op);
        fflush(stdout);

        switch (op){

        case PIDO_QUERY:{ //mandoquery1

            int query_id = 3;
            t_paquete *paquete = crear_paquete(ENVIO_QUERY_A_WORKER);
            log_info(logger, "Codigo operacion enviado: %u", ENVIO_QUERY_A_WORKER);
            agregar_a_paquete(paquete, path_recibido, strlen(path_recibido));
            agregar_uint32_a_paquete(paquete, query_id);
            enviar_paquete(paquete, *socket_worker);
            log_info(logger, "Path enviado a Worker: %s", path_recibido);
            eliminar_paquete(paquete);
            break;
        }
        case ENVIAR_QUERY2: //mandoquery2? ver con cual conecta en worker.
        {
            armar_query(worker_id);

            break;
        }
        case FINALIZAR_QUERY: // hacer desde 0, recibir_paquete no funciona x ej
        {
            t_paquete *paquete_recibido = recibir_paquete(*socket_worker);
            t_query *query_vuelta_de_worker = deserializar_query(paquete_recibido->buffer);
            t_query *query_buscada = buscar_query_por_pid(EXEC, query_vuelta_de_worker->pid);
            set_estado(query_buscada, 1);
            algoritmo_prioridades(ENCOLAR, query_buscada);
            armar_query(worker_id);
            free(query_buscada);
            break;
        }
        case DEVOLVER_QUERY:
        {
            uint32_t basura;
            recv(*socket_worker, &basura, sizeof(uint32_t), MSG_WAITALL);
            uint32_t guarda_id;
            recv(*socket_worker, &guarda_id, sizeof(uint32_t), MSG_WAITALL);
            int socket_query_buscado = obtener_socket_por_queryid(socketQuery_por_query, guarda_id);
            armar_query(worker_id);
            enviar_handshake(socket_query_buscado, EXIT_QUERY);
            break;
        }
        case LECTURA:{

            mensaje_lectura = recibir_mensaje(*socket_worker);
            break;
        }

        // Che, entonces..Aca se me cerro la conexion con un Worker-> Tengo que eliminar al worker de mis numeros, y desconectar a la Query con Error e informar al Query Control
        // Worker Desconexion -> Buscar con socket Worker la query -> Buscar ocn la query el socket Query.
        case WORKER_DESCONECTADO:{  

            char* key = string_itoa(socket_worker);

             // Obtenemos el valor
            t_query* query_recuperada = (t_query*) dictionary_get(EXEC, key);

            int *socket_worker_guardado = dictionary_get(socketWorker_por_query, key);

            dictionary_remove(socketWorker_por_workerID,key);
            // Liberamos la copia de la clave (string_itoa hace malloc)
            free(key);

            enviar_handshake(query_recuperada->socket_query, EXIT_QUERY);
            set_estado(query_recuperada, 4); // SETEA LA QUERY COMO ERROR
            list_add(EXIT, query_recuperada);
            cantidad_workers--;
            log_info(logger, "## Se desconecta el Worker %d - Se finaliza la Query %d - Cantidad total de Workers: %d", worker_id, (query_recuperada->pid), cantidad_workers);
        }
        default:
            log_warning(logger, "Operación desconocida en worker.");
            abort();
            break;
        }
        
    }

    return NULL;
}

//esta rota por ahora
void *manejar_cliente_query(void *socket_cliente_ptr)
{
    // liberar puntero antes de eliminar lista
    int *socket_query = socket_cliente_ptr;

    list_add(query_conectadas, socket_query);

    enviar_handshake(*socket_query, HANDSHAKE_MASTER);

    bool seguir = true;

    while (seguir){

        op_code op = recibir_operacion(*socket_query); // Espera mensajes del query.

        if (op <= 0){ // error / desconexión
            log_info(logger, "Query desconectada (fd=%d)", *socket_query);
            op = QUERY_DESCONECTADA;
        }

        switch (op){

            case CREAR_QUERY:
            {
                // Recibo los datos de la query

                // Recibo el tamaño del buffer
                uint32_t buffer_size;
                recv(*socket_query, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
            
                // Reservamos memoria para el stream y lo recibimos
                void* stream = malloc(buffer_size);
                recv(*socket_query, stream, buffer_size, MSG_WAITALL);

                uint32_t desplazamiento = 0;
                uint32_t path_size, prioridad;

                memcpy(&(path_size), stream + desplazamiento, sizeof(uint32_t));
                desplazamiento += sizeof(uint32_t);

                char* query_path = malloc(path_size); //hacerle free dsp
                memcpy(query_path, stream + desplazamiento, path_size);
                desplazamiento += path_size;
        
                memcpy(&(prioridad), stream + desplazamiento, sizeof(uint32_t));
                desplazamiento += sizeof(uint32_t);
                
                free(stream);


                log_info(logger, "Se recibió la Query con path: %s, prioridad: %d", query_path, prioridad);

                t_query *query_creada = crear_query(query_path, "READY", prioridad);
                free(query_path);
                
                query_creada->socket_query = *socket_query;

                //HASTA ACA VA
                // UNA VEZ CREADA LA QUERY, ASOCIA SOCKET_QUERY A LA QUERY ENTERA

                char* key_skQ = string_itoa(*socket_query); 
                dictionary_put(socketQuery_por_query, key_skQ, query_creada);
                free(key_skQ);

                if (strcmp(alg_planificacion, "FIFO") == 0){
                    algoritmo_FIFO(ENCOLAR, query_creada);
                }
                else if (strcmp(alg_planificacion, "PRIORIDADES") == 0){
                    algoritmo_prioridades(ENCOLAR, query_creada);
                }
                else{
                    log_warning(logger, "Algoritmo desconocido: %s", alg_planificacion);
                }
                break;
            }

            case LECTURA:
            {
                // Ejemplo: si desde Query te mandan otro paquete para lectura
                t_paquete *paquete = recibir_paquete(*socket_query);
                // procesar lectura...
                eliminar_paquete(paquete);
                break;
            }

            case QUERY_DESCONECTADA:
            {
                //3. Manejo de caída del cliente Query: si estaba en READY la doy de baja; si estaba en EXEC, coordino con el Worker para recuperar contexto, la termino y limpio todo.
                // // lógica especial si decidís manejar eso por mensaje
                // seguir = false;
                // //     uint32_t *id_query = dictionary_get(socketQuery_por_query, string_itoa(socket_query));
                // if (verifica_query_lista(id_query, READY) == true)
                // {
                //     t_query *q_sale = buscar_query_por_pid(READY, id_query);
                //     set_estado(q_sale, 3);
                //     log_info(logger, "Se desconecto la query: %d", q_sale->pid);
                //     list_add(EXIT, q_sale);
                //     free(q_sale);
                // }
                // else if (verifica_query_lista(id_query, EXEC) == true){
                //     t_query *q_sale = buscar_query_por_pid(EXEC, id_query);
                //     //int *socket_worker_buscador = obtener_socket_por_queryid(*socketWorker_por_workerID, q_sale->pid);
                //     t_paquete *paquete2 = crear_paquete(QUERY_DESCONECTADA);
                //     agregar_uint32_a_paquete(paquete2, q_sale->pid);
                //     enviar_paquete(paquete2, socket_worker_buscador);
                //     if (recibir_operacion(socket_worker_buscador) == RECIBIR_CONTEXTO)
                //     {
                //         t_paquete *paquete_recibido_contexto = recibir_paquete(socket_worker_buscador);
                //         t_query *query_vuelta_de_worker2 = deserializar_query(paquete_recibido_contexto->buffer);
                //         q_sale->pc = query_vuelta_de_worker2->pc;
                //     }
                //     set_estado(q_sale, 3);
                //     log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", q_sale->pid, q_sale->prioridad, cantidad_workers);
                //     list_add(EXIT, q_sale);
                //     free(q_sale);
                //     free(paquete2);
                //     free(socket_worker_buscador);
                //     close(*socket_query);
                //     free(socket_query);
                //     break;
                }
            
            default:
                log_warning(logger, "Operación desconocida de Query: %s (%d)", opcode_to_string(op),op);
                seguir = false;
                break;
            }
        }   

        // Limpieza final: sacar de la lista, cerrar socket, liberar puntero
        list_remove_element(query_conectadas, socket_query); // o el remove que usen
        close(*socket_query);
        free(socket_query);
        return NULL;
}       



// if (recibir_operacion(*socket_query) == RECIBIR_PATH)
// {
//     // importante despues liberar query y paquete_del_query
//     t_query_path *query = deserializar_query_path(paquete_del_query->buffer);
//     if (q_control != NULL && query->prioridad < q_control->prioridad)
//     {
//         enviar_handshake(socket_auxiliar1, DESALOJAR_QUERY);
//     }
//     log_info(logger, "se recibio la Query con path: %s, con prioridad: %d", query->query_path, query->prioridad);
//     path_recibido = query->query_path;

//     t_query *query_creada = crear_query(query->query_path, "READY", query->prioridad, 0);

//     // UNA VEZ CREADA LA QUERY, ASOCIA SOCKET_QUERY AL QUERY->ID
//     uint32_t *pid = malloc(sizeof(uint32_t));
//     *pid = query_creada->pid;
//     dictionary_put(socketQuery_por_query, string_itoa(socket_query), pid);

//     if (strcmp(alg_planificacion, "FIFO") == 0)
//     {
//         algoritmo_FIFO(1, query_creada);
//     }
//     else if (strcmp(alg_planificacion, "PRIORIDADES") == 0)
//     {
//         algoritmo_prioridades(1, query_creada); // Debe recibir el path también
//     }
//     else
//     {
//         log_warning(logger, "Algoritmo de planificación desconocido: %s", alg_planificacion);
//         free(query->query_path);
//     }
//     free(query);
// }
// if (paquete_del_query->codigo_operacion == LECTURA)
// {
//     enviar_mensaje(mensaje_lectura, *socket_query);
//     log_info(logger, "Mensaje de lectura enviado: %s", mensaje_lectura);
// }

// free(paquete_del_query->buffer->stream);
// free(paquete_del_query->buffer);
// free(paquete_del_query);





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
