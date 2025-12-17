#include <master.h>
#include <time.h>
#include <pthread.h>

//reever todo el flujo
void *manejar_cliente_worker(void *socket_cliente_ptr){
    //al final del hilo debo de hacer free(socket_worker) y nada mas, no destruir el diccionario con free.;
    int* socket_worker = socket_cliente_ptr;
    enviar_handshake(*socket_worker, HANDSHAKE_MASTER);
    uint32_t worker_id;
    int bytes;
    bytes = recv(*socket_worker, &worker_id, sizeof(uint32_t), 0); 
    if (bytes <= 0){
        log_error(logger, "No se recibio el Worker-ID correctamente");
        abort();
    }

    // Hay query disponible? -> hay worker disponible? -> poner a laburar al worker.
    pthread_mutex_lock(&mutex_workers);
    cantidad_workers++;
    pthread_mutex_unlock(&mutex_workers);
    log_info(logger, "## Se conecta el Worker %d - Cantidad total de Workers: %d", worker_id, cantidad_workers);
 
    char* key_wID = string_itoa(worker_id); 
    pthread_mutex_lock(&mutex_dict_workerID_por_socketWorker);
    dictionary_put(workerID_por_socketWorker, key_wID, socket_worker);
    pthread_mutex_unlock(&mutex_dict_workerID_por_socketWorker);
    free(key_wID); // dentro del diccionario se creo una copia de la key, que se limpiara cuando se destruya.

    bool seguir = true;

    while (seguir){
        op_code op;
        op = recibir_operacion(*socket_worker); 

        if (op <= 0){ // error / desconexion
            log_info(logger, "Worker desconectado (fd=%d)", *socket_worker);
            op = WORKER_DESCONECTADO;
        }

        log_debug(logger, "Recibida la operacion: %s (%d)", opcode_to_string(op), op);
        fflush(stdout);

        switch (op){

        case PIDO_QUERY_A_MASTER: //va este
        {
            //gestiona envios actualiza las listas READY-EXEC
            sem_wait(&sem_hay_queries_ready);
            t_query *query_desencolada = gestiona_envios(alg_planificacion);

            if (!query_desencolada) {
                op_code resp = NO_HAY_QUERY;
                send(*socket_worker, &resp, sizeof(resp), 0);
                break;
            }

            set_estado(query_desencolada, 2);

            char* key_socketWorker = string_itoa(*socket_worker); 

            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            dictionary_put(socketWorker_por_query, key_socketWorker, query_desencolada);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            free(key_socketWorker);

            query_desencolada->workerID = worker_id;
        
            t_paquete* paquete = crear_paquete(ENVIO_QUERY_A_WORKER);
            agregar_uint32_a_paquete(paquete,query_desencolada->pid);
            agregar_uint32_a_paquete(paquete,query_desencolada->pc);
            agregar_a_paquete(paquete,query_desencolada->path,query_desencolada->path_length);
            pthread_mutex_lock(&mutex_send_worker);
            enviar_paquete(paquete,*socket_worker);
            pthread_mutex_unlock(&mutex_send_worker);
            eliminar_paquete(paquete);

            log_info(logger, "## Se envía la Query %d al Worker %d", query_desencolada->pid, worker_id);
           
            break;
        }
        case LECTURA_A_MASTER:{ //aca hacer lo de enviarle la lectura a QueryControl
            //Recibe mensaje de worker
            t_buffer* buffer = malloc(sizeof(t_buffer));

            if (recv(*socket_worker, &buffer->size, sizeof(uint32_t), MSG_WAITALL) <= 0){
                log_error(logger,"Error en Lectura a Master"); //catch de errores
            }

            buffer->stream = malloc(buffer->size);

            if (recv(*socket_worker, buffer->stream, buffer->size, MSG_WAITALL) <= 0){
                log_error(logger,"Error en Lectura a Master"); //catch de errores
            }

            t_mensaje* mensaje = mensaje_lectura_deserializar(buffer);

            free(buffer->stream);
            free(buffer);

            char* key_socketWorker = string_itoa(*socket_worker);

            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            t_query *query_asociada = dictionary_get(socketWorker_por_query, key_socketWorker);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            free(key_socketWorker);

            if (!query_asociada) {
                log_warning(logger,"No hay query asociada");
                break;
            }
             
            t_buffer* out = malloc(sizeof(t_buffer));
            mensaje_serializado_lectura(out, mensaje);

            t_paquete* paquete = crear_paquete(MENSAJE);
            paquete->buffer->size = out->size;
            paquete->buffer->stream = malloc(out->size);
            memcpy(paquete->buffer->stream, out->stream, out->size);

            free(out->stream);
            free(out);
            destruir_mensaje(mensaje);

            uint32_t query_pid = query_asociada->pid;
            int socket_query = query_asociada->socket_query;

            pthread_mutex_lock(&mutex_send_worker); // o mutex_send_query
            enviar_paquete(paquete, socket_query);
            pthread_mutex_unlock(&mutex_send_worker);

            log_info(logger, "## Se envía un mensaje de lectura de la Query %d en el Worker %d al Query Control.", query_pid, worker_id);
            eliminar_paquete(paquete);
            break;
        }
        //HAY DESALOJO CON PRORIDADES O CUANDO SE DESCONECTA QUERY. ALGO MAS ACTIVA ESTE FLUJO?
        // Query Estado: EXEC -> READY | EXEC -> EXIT (desconexion de qc)
        //REPUESTA POR INTERRUPCION -> REEVER!
        case DEVOLVER_QUERY_A_MASTER:
        {
            char *key_socketWorker = string_itoa(*socket_worker);

            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            t_query *query_desolojada_worker = dictionary_get(socketWorker_por_query, key_socketWorker);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            if (!query_desolojada_worker) {
                log_error(logger, "DEVOLVER_QUERY: no hay query asociada al socket worker %d", *socket_worker);
                free(key_socketWorker);
                break;
            }

            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            dictionary_remove(socketWorker_por_query, key_socketWorker);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            uint32_t buffer_size;
            recv(*socket_worker, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
            
            // se actualiza el estado de la Query desalojada
            pthread_mutex_lock(&mutex_exec);
            list_remove_element(EXEC, query_desolojada_worker);
            pthread_mutex_unlock(&mutex_exec);

            void* stream = malloc(buffer_size);
            recv(*socket_worker, stream, buffer_size, MSG_WAITALL);
            uint32_t pid,pc;
            int desplazamiento = 0;
            memcpy(&(pid), stream, sizeof(uint32_t));
            desplazamiento += sizeof(uint32_t);
            memcpy(&(pc), stream + desplazamiento, sizeof(uint32_t));
            query_desolojada_worker->pc = pc;
            free(stream);

            pthread_mutex_lock(&mutex_ready);
            bool cancelada_por_qc = query_desolojada_worker->cancelada_por_qc;
            pthread_mutex_unlock(&mutex_ready);

            if(cancelada_por_qc){
                //Si el Query Control fue cerrado con error, no debo de enviarle nada, solo mandar la query a EXIT.
                pthread_mutex_lock(&mutex_exit);
                list_add(EXIT,query_desolojada_worker);
                pthread_mutex_unlock(&mutex_exit);
                set_estado(query_desolojada_worker, 3);
                
                free(key_socketWorker);
                break;
            }

            pthread_mutex_lock(&mutex_ready);
            list_add(READY, query_desolojada_worker);
            pthread_mutex_unlock(&mutex_ready);
            set_estado(query_desolojada_worker, 1);
            
            free(key_socketWorker);
            log_info(logger, "LA QUERY CON ID %d VOLVIO DEL DESALOJO", query_desolojada_worker->pid);

            //DESDE ACA EL WORKER LE VUELVE A PEDIR OTRA QUERY.
            break;
        }

        // Query Estado: EXEC -> EXIT
        // A PARTIR DE "END" EN WORKER 
        case FINALIZAR_QUERY_A_MASTER: // FALTARIA LA FUNCION DESENCOLA DE EXEC Y ENCOLA EN END. A LA VEZ LE INDICA A QUERY QUE TERMINE
        {
            uint32_t buffer_size;
            recv(*socket_worker, &buffer_size, sizeof(uint32_t), MSG_WAITALL);

            void* stream = malloc(buffer_size);
            recv(*socket_worker, stream, buffer_size, MSG_WAITALL);
            uint32_t pid;
            memcpy(&pid, stream, sizeof(uint32_t));
            free(stream);

            char* key_socketWorker = string_itoa(*socket_worker);

            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            t_query *query_finalizada = dictionary_get(socketWorker_por_query, key_socketWorker);

            if (!query_finalizada) {
                log_error(logger, "No se encontró la query asociada al Worker %d al finalizar", worker_id);
                free(key_socketWorker);
                pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);
                seguir = false;
                break; 
            }

            if (query_finalizada->pid != pid) {
                log_error(logger, "Inconsistencia: Worker %d avisa fin de PID %u pero diccionario dice PID %u (fd=%d)", worker_id, pid, query_finalizada->pid, *socket_worker);
                abort();
            }

            dictionary_remove(socketWorker_por_query, key_socketWorker);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            free(key_socketWorker);

            char* key_socketQuery = string_itoa(query_finalizada->socket_query);

            pthread_mutex_lock(&mutex_dict_socketQuery_por_query);
            dictionary_remove(socketQuery_por_query, key_socketQuery);
            pthread_mutex_unlock(&mutex_dict_socketQuery_por_query);

            free(key_socketQuery);

            pthread_mutex_lock(&mutex_exec);
            list_remove_element(EXEC, query_finalizada);
            pthread_mutex_unlock(&mutex_exec);

            set_estado(query_finalizada, 3);

            pthread_mutex_lock(&mutex_exit);
            list_add(EXIT,query_finalizada);
            pthread_mutex_unlock(&mutex_exit);

            log_info(logger, "## Se terminó la Query %d en el Worker %d", query_finalizada->pid, query_finalizada->workerID);

            char* motivo = "FINALIZO LA QUERY SIN ERRORES";

            t_paquete* paquete_a_enviar = crear_paquete(EXIT_QUERY);
            agregar_a_paquete(paquete_a_enviar,motivo,strlen(motivo) +  1);

            pthread_mutex_lock(&mutex_send_worker); 
            enviar_paquete(paquete_a_enviar,query_finalizada->socket_query);
            pthread_mutex_unlock(&mutex_send_worker);

            eliminar_paquete(paquete_a_enviar);

            // esto no se cierra ya que se encargara el query handler.
            //close(query_finalizada->socket_query);
            //query_finalizada->socket_query = -1;
            break;
        }
        // Query Estado: EXEC -> EXIT
        case INTERRUPCION_DESDE_WORKER:
        {
            uint32_t buffer_size;
            recv(*socket_worker, &buffer_size, sizeof(uint32_t), MSG_WAITALL);

            void* stream = malloc(buffer_size);
            recv(*socket_worker, stream, buffer_size, MSG_WAITALL);

            uint32_t cursor = 0;
            int tamanio_mensaje;
            memcpy(&tamanio_mensaje, (char*)stream + cursor, sizeof(uint32_t));
            cursor += sizeof(uint32_t);

            char* mensaje = malloc(tamanio_mensaje);
            memcpy(mensaje, (char*)stream + cursor, tamanio_mensaje);
            mensaje[tamanio_mensaje] = '\0';

            free(stream);

            char* key = string_itoa(*socket_worker);
            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            t_query* query_recuperada = dictionary_get(socketWorker_por_query, key);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            t_paquete* paquet_a_query = crear_paquete(EXIT_QUERY);
            agregar_a_paquete(paquet_a_query, mensaje, tamanio_mensaje);
            enviar_paquete(paquet_a_query, query_recuperada->socket_query);
            eliminar_paquete(paquet_a_query);
            free(mensaje);

            set_estado(query_recuperada, 3);

            pthread_mutex_lock(&mutex_exec);
            list_remove_element(EXEC, query_recuperada);
            pthread_mutex_unlock(&mutex_exec);

            pthread_mutex_lock(&mutex_exit);
            list_add(EXIT, query_recuperada);
            pthread_mutex_unlock(&mutex_exit);

            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            dictionary_remove(socketWorker_por_query, key);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            char* key_q = string_itoa(query_recuperada->socket_query);

            pthread_mutex_lock(&mutex_dict_socketQuery_por_query);
            dictionary_remove(socketQuery_por_query, key_q);
            pthread_mutex_unlock(&mutex_dict_socketQuery_por_query);

            //close(query_recuperada->socket_query); esto no se cierra ya que se encargara el query handler.


            free(key);
            free(key_q);

        break;

        }
        // Che, entonces..Aca se me cerro la conexion con un Worker-> Tengo que eliminar al worker de mis numeros, y desconectar a la Query con Error e informar al Query Control
        // Worker Desconexion -> Buscar con socket Worker la query -> Buscar ocn la query el socket Query.
        // Query Estado: EXEC -> EXIT
        case WORKER_DESCONECTADO:{  
           

            char* key_socketWorker = string_itoa(*socket_worker);
            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            t_query* query_recuperada = dictionary_get(socketWorker_por_query, key_socketWorker);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);
            if (!query_recuperada) {
                // worker desconectado sin estar ejecutando query
                char* key_workerID = string_itoa(worker_id);

                pthread_mutex_lock(&mutex_dict_workerID_por_socketWorker);
                dictionary_remove(workerID_por_socketWorker, key_workerID);
                pthread_mutex_unlock(&mutex_dict_workerID_por_socketWorker);

                free(key_workerID);

                pthread_mutex_lock(&mutex_workers);
                cantidad_workers--;
                pthread_mutex_unlock(&mutex_workers);

                log_info(logger, "## Se desconecta el Worker %d - No tenía Query asignada - Cantidad total de Workers: %d", worker_id, cantidad_workers);
                break;
            }
            
            pthread_mutex_lock(&mutex_dict_socketWorker_por_query);
            dictionary_remove(socketWorker_por_query,key_socketWorker);
            pthread_mutex_unlock(&mutex_dict_socketWorker_por_query);

            char* key_workerID = string_itoa(query_recuperada->workerID);

            pthread_mutex_lock(&mutex_dict_workerID_por_socketWorker);
            dictionary_remove(workerID_por_socketWorker,key_workerID);
            pthread_mutex_unlock(&mutex_dict_workerID_por_socketWorker);

            // Liberamos la copia de la clave (string_itoa hace malloc)
            free(key_socketWorker);
            free(key_workerID);


            enviar_handshake(query_recuperada->socket_query, EXIT_ERROR_QUERY);
            set_estado(query_recuperada, 4); // SETEA LA QUERY COMO ERROR

            pthread_mutex_lock(&mutex_exec);
            list_remove_element(EXEC, query_recuperada);
            pthread_mutex_unlock(&mutex_exec);

            pthread_mutex_lock(&mutex_exit);
            list_add(EXIT, query_recuperada);
            pthread_mutex_unlock(&mutex_exit);

            char* key_socketQuery = string_itoa(query_recuperada->socket_query);
            //y el free a socket_query? <- acordate que es puntero
            
            pthread_mutex_lock(&mutex_dict_socketQuery_por_query);
            dictionary_remove(socketQuery_por_query, key_socketQuery);
            pthread_mutex_unlock(&mutex_dict_socketQuery_por_query);

            free(key_socketQuery);

            pthread_mutex_lock(&mutex_workers);
            cantidad_workers--;
            pthread_mutex_unlock(&mutex_workers);

            log_info(logger, "## Se desconecta el Worker <%d> - Se finaliza la Query <%d> - Cantidad total de Workers: <%d>", worker_id, (query_recuperada->pid), cantidad_workers);
            return;
            break;
        }
        default:
            log_warning(logger, "Operación desconocida en worker.");
            abort();
            break;
        }

    }
    close(*socket_worker);
    free(socket_worker);

    return NULL;
}

//esta rota por ahora
void *manejar_cliente_query(void *socket_cliente_ptr)
{
    // liberar puntero antes de eliminar lista
    int *socket_query = socket_cliente_ptr;

    enviar_handshake(*socket_query, HANDSHAKE_MASTER);

    bool seguir = true;

    while (seguir){

        op_code op = recibir_operacion(*socket_query); // Espera mensajes del query.
        
        if (op <= 0){ // error / desconexión
            log_error(logger, "Query desconectada (fd=%d)", *socket_query);
            op = QUERY_DESCONECTADA;
        }

        switch (op){

            case CREAR_QUERY_A_MASTER:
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

                char* query_path = malloc(path_size); 
                memcpy(query_path, stream + desplazamiento, path_size);
                desplazamiento += path_size;
        
                memcpy(&(prioridad), stream + desplazamiento, sizeof(uint32_t));
                desplazamiento += sizeof(uint32_t);
                
                free(stream);

                t_query *query_creada = crear_query(query_path, "READY", prioridad);
                free(query_path);

                query_creada->socket_query = *socket_query;
                log_info(logger, "PID DE LA QUERY CREADA: %d", query_creada->pid);
                //Si todos los workers estan trabajando -> No hay worker disponible -> Hay que verificar si es necesario desalojar.
                if(strcmp(alg_planificacion, "PRIORIDADES") == 0 && list_size(EXEC) == cantidad_workers){ 

                    t_query* query_en_ejecucion_menor_prioridad =  query_creada;
                    int n = list_size(EXEC);

                    for(int i = 0; i < n; i++){
                         pthread_mutex_lock(&mutex_exec);
                         t_query* query_en_ejecucion = list_get(EXEC,i);
                         pthread_mutex_unlock(&mutex_exec);
                      if (query_en_ejecucion_menor_prioridad->prioridad < query_en_ejecucion->prioridad){
                            query_en_ejecucion_menor_prioridad = query_en_ejecucion;
                         }
                    }
                    //aca es que encontro una query a reemplazar (NO SE MODIFICAN ESTADOS, ESO LO HACE WORKER_HANDLER)
                    if(query_en_ejecucion_menor_prioridad != query_creada){

                        char* key_wID = string_itoa(query_en_ejecucion_menor_prioridad->workerID);
                        pthread_mutex_lock(&mutex_dict_workerID_por_socketWorker); 
                        int* socket_worker_desalojo_ptr = dictionary_get(workerID_por_socketWorker, key_wID);
                        free(key_wID);
                        if (!socket_worker_desalojo_ptr) {
                            log_warning(logger, "No encontré worker %d para desalojar", query_en_ejecucion_menor_prioridad->workerID);
                        }
                        pthread_mutex_unlock(&mutex_dict_workerID_por_socketWorker); 
                        enviar_handshake(*socket_worker_desalojo_ptr, INTERRUPCION_DESDE_MASTER);
                        log_info(logger, "LA QUERY CON ID %d DESALOJO", query_en_ejecucion_menor_prioridad->pid);

                        break;
                        }
                    }
                 
                //HASTA ACA VA
                // UNA VEZ CREADA LA QUERY, ASOCIA SOCKET_QUERY A LA QUERY ENTERA

                char* key_socketQuery = string_itoa(*socket_query); 

                pthread_mutex_lock(&mutex_dict_socketQuery_por_query);
                dictionary_put(socketQuery_por_query, key_socketQuery, query_creada);
                pthread_mutex_unlock(&mutex_dict_socketQuery_por_query);

                free(key_socketQuery);  

                if (strcmp(alg_planificacion, "FIFO") == 0){

                    pthread_mutex_lock(&mutex_colaready);
                    algoritmo_FIFO(ENCOLAR, query_creada);
                    pthread_mutex_lock(&mutex_ready);
                    list_add(READY,query_creada);
                    pthread_mutex_unlock(&mutex_ready);
                    pthread_mutex_unlock(&mutex_colaready);
                }
                else if (strcmp(alg_planificacion, "PRIORIDADES") == 0){
                    pthread_mutex_lock(&mutex_listaready);
                    algoritmo_prioridades(ENCOLAR, query_creada);
                    pthread_mutex_lock(&mutex_ready); 
                    list_add(READY,query_creada);
                    pthread_mutex_unlock(&mutex_ready);
                    pthread_mutex_unlock(&mutex_listaready);
                }
                else{
                    log_warning(logger, "Algoritmo desconocido: %s", alg_planificacion);
                }
            
                log_info(logger, "## Se conecta un Query Control para ejecutar la Query %s con prioridad %d - Id asignado: %d. Nivel multiprocesamiento %d", query_creada->path, query_creada->prioridad, query_creada->pid, cantidad_workers);
                
                sem_post(&sem_hay_queries_ready);
                break;
            }

            case QUERY_DESCONECTADA:
            {
                // 3. Manejo de caída del cliente Query: si estaba en READY la doy de baja; si estaba en EXEC, 
                // coordino con el Worker para recuperar contexto, la termino y limpio todo.
                // lógica especial si decidís manejar eso por mensaje
                
                seguir = false;
                char *key_socketQuery = string_itoa(*socket_query);

                pthread_mutex_lock(&mutex_dict_socketQuery_por_query);
                t_query *query_a_desconectar = dictionary_get(socketQuery_por_query, key_socketQuery);
                if(query_a_desconectar == NULL){ // el workerHandler ya la limpio del diccionario -> cerrar socket
                    log_debug(logger,"No se encuentra la query del diccionario, posiblemente el workerHandler ya la limpio");
                    pthread_mutex_unlock(&mutex_dict_socketQuery_por_query);
                    break;
                }
                dictionary_remove(socketQuery_por_query,key_socketQuery);
                pthread_mutex_unlock(&mutex_dict_socketQuery_por_query);
                free(key_socketQuery);
                
                uint32_t id_query = query_a_desconectar->pid;
                if (verifica_query_lista(id_query, EXIT) == true){  
                    break;
                }

                //que quilombo: tambien hay que eliminarla de las listas de los algoritmos.. CHEQUEAR ESTO
                //Si QUERY->estado == READY SE REMUEVE
                if (verifica_query_lista(id_query, READY) == true)
                {  
                   pthread_mutex_lock(&mutex_ready);
                   list_remove_element(READY, query_a_desconectar);
                   pthread_mutex_unlock(&mutex_ready);

                   set_estado(query_a_desconectar, 3);

                   pthread_mutex_lock(&mutex_exit);
                   list_add(EXIT, query_a_desconectar); // LO MANDA A EXIT
                   pthread_mutex_unlock(&mutex_exit);

                   log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", query_a_desconectar->pid, query_a_desconectar->prioridad, cantidad_workers);  // EXIT
                }

                // Si QUERY->estado == EXEC SE DESALOJA DE WORKER MEDIANTE UNA INTERRUPCION (WorkerHandler es el que cambia los estados y limpia diccionarios)
                else if (verifica_query_lista(id_query, EXEC) == true){

                    char *key_workerID = string_itoa(query_a_desconectar->workerID);

                    pthread_mutex_lock(&mutex_dict_workerID_por_socketWorker);
                    int *socket_worker_a_desalojar = dictionary_get(workerID_por_socketWorker, key_workerID);
                    pthread_mutex_unlock(&mutex_dict_workerID_por_socketWorker);
                    free(key_workerID);

                    if(socket_worker_a_desalojar == NULL){
                        log_warning(logger, "Error al obtener el socket worker del diccionario (cuando de desconecta)");
                        abort();
                    }
                    
                    pthread_mutex_lock(&mutex_exec);
                    query_a_desconectar->cancelada_por_qc = true;
                    pthread_mutex_unlock(&mutex_exec);

                    enviar_handshake(*socket_worker_a_desalojar, INTERRUPCION_DESDE_MASTER);
                    log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", query_a_desconectar->pid, query_a_desconectar->prioridad, cantidad_workers);
                }
                break;
            }
            // case QUERY_END:{
            //     seguir = false;
            //     break;
            // }
            default:
                log_warning(logger, "Operación desconocida de Query: %s (%d)", opcode_to_string(op),op);
                seguir = false;
                break;
            }
        }   

        // Limpieza final: sacar de la lista, cerrar socket, liberar puntero
        close(*socket_query);
        free(socket_query);
        return NULL;
}       


//si se usa esta funcion, arreglarla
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