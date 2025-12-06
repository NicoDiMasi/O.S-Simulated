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
    cantidad_workers++;
    log_info(logger, "## Se conecta el Worker %d - Cantidad total de Workers: %d", worker_id, cantidad_workers);
 
    char* key_wID = string_itoa(worker_id); 
    dictionary_put(workerID_por_socketWorker, key_wID, socket_worker);
    free(key_wID); // dentro del diccionario se creo una copia de la key, que se limpiara cuando se destruya.

    bool seguir = true;
     uint32_t size;
    while (seguir){

        op_code op = recibir_operacion(*socket_worker); 

        if (op <= 0){ // error / desconexion
            log_info(logger, "Worker desconectado (fd=%d)", *socket_worker);
            op = WORKER_DESCONECTADO;
        }

        log_debug(logger, "Recibida la operacion: %s (%d)", opcode_to_string(op), op);
        fflush(stdout);

        switch (op){

        case PIDO_QUERY_A_MASTER: //va este
        {
            //armar_query(worker_id);
            t_query *query_desencolada = gestiona_envios(alg_planificacion);
            char* key_wSK = string_itoa(*socket_worker); 
            dictionary_put(socketWorker_por_query, key_wSK, query_desencolada);
            free(key_wSK);
            query_desencolada->workerID = worker_id;
            set_estado(query_desencolada, 2);
<<<<<<< HEAD
            

=======
            list_add(EXEC, query_desencolada);
>>>>>>> test-master
            t_paquete* paquete = crear_paquete(ENVIO_QUERY_A_WORKER);
            agregar_uint32_a_paquete(paquete,query_desencolada->pid);
            agregar_uint32_a_paquete(paquete,query_desencolada->pc);
            agregar_a_paquete(paquete,query_desencolada->path,query_desencolada->path_length);
            enviar_paquete(paquete,*socket_worker);
            eliminar_paquete(paquete);

            log_info(logger, "## Se envía la Query %d (%d) al Worker %d", query_desencolada->pid, query_desencolada->prioridad, worker_id);

            break;
        }
        case FINALIZAR_QUERY_A_MASTER: // FALTARIA RECIBIR MOTIVO (LA FUNCION RECIBE UNA QUERY QUE TERMINO DESDE WORKER) LA FUNCION DESENCOLA DE EXEC Y ENCOLA EN END. A LA VEZ LE INDICA A QUERY QUE TERMINE
        {
            uint32_t buffer_size;
            recv(*socket_worker, &buffer_size, sizeof(uint32_t), MSG_WAITALL);

            void* stream = malloc(buffer_size);
            recv(*socket_worker, stream, buffer_size, MSG_WAITALL);
            uint32_t pid;
            memcpy(&pid, stream, sizeof(uint32_t));
  
            t_query *query_finalizada = buscar_query_por_pid(EXEC, pid);
            set_estado(query_finalizada, 3);
            list_remove(READY, query_finalizada);
            list_add(EXIT,query_finalizada);

            free(stream);

            char* motivo = "FINALIZO LA QUERY";

            t_paquete* paquete_a_enviar = crear_paquete(EXIT_QUERY);
            agregar_a_paquete(paquete_a_enviar,motivo,strlen(motivo) +  1);
            enviar_paquete(paquete_a_enviar,query_finalizada->socket_query);
            eliminar_paquete(paquete_a_enviar);

            //CERRAR CONEXION CON QUERY Y LIBERAR EL SOCKET
            close(query_finalizada->socket_query);
            query_finalizada->socket_query = -1;
            //faltaria remover de diccionarios
            char* key = string_itoa(*socket_worker);
            dictionary_remove(socketWorker_por_query,key);
            free(key);
            
            
            break;
        }
        case DEVOLVER_QUERY_A_MASTER:
        {
<<<<<<< HEAD
            // uint32_t basura;
            // recv(*socket_worker, &basura, sizeof(uint32_t), MSG_WAITALL);
            // uint32_t guarda_id;
            // recv(*socket_worker, &guarda_id, sizeof(uint32_t), MSG_WAITALL);
            // int socket_query_buscado = obtener_socket_por_queryid(socketQuery_por_query, guarda_id);
            // armar_query(worker_id);
            // enviar_handshake(socket_query_buscado, EXIT_QUERY);
            // break;
=======
            char *key = string_itoa(*socket_worker);
            t_query *query_desolojada_worker = dictionary_get(socketWorker_por_query, key);
            
            uint32_t buffer_size;
            recv(*socket_worker, &buffer_size, sizeof(uint32_t), MSG_WAITALL);
            
            //Reservamos memoria para el stream y lo recibimos
            void* stream = malloc(buffer_size);
            recv(*socket_worker, stream, buffer_size, MSG_WAITALL);
            uint32_t pid,pc;
            int desplazamiento = 0;
            memcpy(&(pid), stream, sizeof(uint32_t));
            desplazamiento += sizeof(uint32_t);
            memcpy(&(pc), stream + desplazamiento, sizeof(uint32_t));
            query_desolojada_worker->pc = pc;
            set_estado(query_desolojada_worker,1);
            algoritmo_prioridades(ENCOLAR, query_desolojada_worker);
            list_add(READY, query_desolojada_worker);
            armar_query(worker_id);
            log_info(logger, "LA QUERY CON ID %d VOLVIO DEL DESALOJO", query_desolojada_worker->pid);
            free(key);
            free(stream);
            break;
>>>>>>> test-master
        }
        case LECTURA_A_MASTER:{ //aca hacer lo de enviarle la lectura a QueryControl
            //Recibe mensaje de worker
            t_buffer* buffer = recibir_buffer(&size, *socket_worker);
            t_mensaje* mensaje = mensaje_lectura_deserializar(buffer);

            //busca socket query
            char *key = string_itoa(*socket_worker);
            t_query *query_asociada = dictionary_get(socketQuery_por_query, key);
            
            t_paquete* paquete = crear_paquete(MENSAJE);
            agregar_a_paquete(paquete, mensaje->file_tag,mensaje->file_tag_length);
            agregar_a_paquete(paquete, mensaje->contenido,mensaje->contenido_length);
            enviar_paquete(paquete,query_asociada->socket_query);
            eliminar_paquete(paquete);
            free(key);
            free(mensaje);
            free(buffer);
            break;
        }

        // Che, entonces..Aca se me cerro la conexion con un Worker-> Tengo que eliminar al worker de mis numeros, y desconectar a la Query con Error e informar al Query Control
        // Worker Desconexion -> Buscar con socket Worker la query -> Buscar ocn la query el socket Query.
        case WORKER_DESCONECTADO:{  
            seguir = false;
            
            char* key = string_itoa(*socket_worker);

             // Obtenemos el valor
            t_query* query_recuperada = dictionary_get(socketWorker_por_query, key);
            if(query_recuperada==NULL){
                log_warning(logger,"no se encontro la query");
                abort();
            }
            dictionary_remove(socketWorker_por_query,key);
            char* key2 = string_itoa(query_recuperada->workerID);
            dictionary_remove(workerID_por_socketWorker,key2);
            // Liberamos la copia de la clave (string_itoa hace malloc)
            free(key);
            free(key2);

            enviar_handshake(query_recuperada->socket_query, EXIT_ERROR_QUERY);
            set_estado(query_recuperada, 4); // SETEA LA QUERY COMO ERROR
            list_add(EXIT, query_recuperada);
            cantidad_workers--;
            log_info(logger, "## Se desconecta el Worker %d - Se finaliza la Query %d - Cantidad total de Workers: %d", worker_id, (query_recuperada->pid), cantidad_workers);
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
            log_info(logger, "Query desconectada (fd=%d)", *socket_query);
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

                char* query_path = malloc(path_size); //hacerle free dsp
                memcpy(query_path, stream + desplazamiento, path_size);
                desplazamiento += path_size;
        
                memcpy(&(prioridad), stream + desplazamiento, sizeof(uint32_t));
                desplazamiento += sizeof(uint32_t);
                
                free(stream);

                t_query *query_creada = crear_query(query_path, "READY", prioridad);
                free(query_path);

                query_creada->socket_query = *socket_query;


                if( list_size(EXEC) == cantidad_workers){ //Si no hay workers verifica si desaloja alguno.
                t_query* query_en_ejecucion_menor_prioridad =  query_creada;
                for(int i = 0; i <= list_size(EXEC); i++){
                     t_query* query_en_ejecucion = list_get(EXEC,i);
                  if ( query_en_ejecucion_menor_prioridad->prioridad < query_en_ejecucion->prioridad)
                     {
                        query_en_ejecucion_menor_prioridad = query_en_ejecucion;
                     }
                }
                if(query_en_ejecucion_menor_prioridad != query_creada){
                  list_remove_element(EXEC, query_en_ejecucion_menor_prioridad);
                  set_estado(query_creada, 2);
                  list_add(EXEC, query_creada);
                  int socket_worker_desalojo = obtener_socket_por_queryid(socketWorker_por_query, query_en_ejecucion_menor_prioridad->pid);
                  enviar_handshake(socket_worker_desalojo, INTERRUPCION_DESDE_MASTER);
                  log_info(logger, "LA QUERY CON ID %d DESALOJO", query_en_ejecucion_menor_prioridad->pid);
                  free(query_en_ejecucion_menor_prioridad);
                  break;
                 }
                }
                // if( list_size(EXEC) == cantidad_workers){ //Si no hay workers verifica si desaloja alguno.
                // t_query* query_en_ejecucion_menor_prioridad =  query_creada;
                // query_en_ejecucion_menor_prioridad->prioridad = 0;
                // for(int i = 0; i <= list_size(EXEC); i++){
                //      t_query* query_en_ejecucion = list_get(EXEC,i);
                //      if ( query_en_ejecucion_menor_prioridad->prioridad < query_en_ejecucion->prioridad)
                //      {
                //         query_en_ejecucion_menor_prioridad = query_en_ejecucion;
                //      }
                // }
                 
                //HASTA ACA VA
                // UNA VEZ CREADA LA QUERY, ASOCIA SOCKET_QUERY A LA QUERY ENTERA

                char* key_skQ = string_itoa(*socket_query); 
                dictionary_put(socketQuery_por_query, key_skQ, query_creada);
                //free(key_skQ);  esto se libera cuando destruyas el diccionario

                if (strcmp(alg_planificacion, "FIFO") == 0){
                    algoritmo_FIFO(ENCOLAR, query_creada);
                }
                else if (strcmp(alg_planificacion, "PRIORIDADES") == 0){
                    algoritmo_prioridades(ENCOLAR, query_creada);
                }
                else{
                    log_warning(logger, "Algoritmo desconocido: %s", alg_planificacion);
                }

                log_info(logger, "## Se conecta un Query Control para ejecutar la Query %s con prioridad %d - Id asignado: %d. Nivel multiprocesamiento %d", query_creada->path, query_creada->prioridad, query_creada->pid, list_size(READY) + list_size(EXEC));

                break;
            }

            //SOLO en este case si trabajamos removiendo y agregando elementos en las listas READY y EXEC
            case QUERY_DESCONECTADA:
            {
                //3. Manejo de caída del cliente Query: si estaba en READY la doy de baja; si estaba en EXEC, coordino con el Worker para recuperar contexto, la termino y limpio todo.
                // // lógica especial si decidís manejar eso por mensaje

                seguir = false;
                char *key = string_itoa(*socket_query);
                t_query *query_a_desconectar = dictionary_get(socketQuery_por_query, key);
                free(key);

                if(query_a_desconectar == NULL){
                   log_warning(logger, "Error al obtener la query del diccionario (cuando de desconecta)");
                   abort();
                }

                uint32_t id_query = query_a_desconectar->pid;
                dictionary_remove(socketQuery_por_query,key);
                free(key);
                if (verifica_query_lista(id_query, READY) == true)
                { 
                   list_remove_element(READY, query_a_desconectar);
                   set_estado(query_a_desconectar, 3);
                   list_add(EXIT, query_a_desconectar); // LO MANDA A EXIT
                   log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", query_a_desconectar->pid, query_a_desconectar->prioridad, list_size(READY) + list_size(EXEC));  // EXIT
                }

                // SI LA QUERY MUERE(DESCONECTA) YA SE TIENE LA QEURY EN LA LISTA EXEC, ESTA MISMA SE REMUEVE Y SE LE EJECUTA
                // EL DESALOJO A WORKER MEDIANTE UNA INTERRUPCION
                else if (verifica_query_lista(id_query, EXEC) == true){

                    char *key2 = string_itoa(query_a_desconectar->workerID);
                    list_remove_element(EXEC, query_a_desconectar);
                    int *socket_worker_buscador = dictionary_get(workerID_por_socketWorker, key2);
                    free(key2);

                    if(socket_worker_buscador == NULL){
                     log_warning(logger, "Error al obtener el socket worker del diccionario (cuando de desconecta)");
                     abort();
                    }

                    enviar_handshake(*socket_worker_buscador, INTERRUPCION_DESDE_MASTER);
                    dictionary_remove(workerID_por_socketWorker,key2);

                    free(key2);
                    if(recibir_operacion(*socket_worker_buscador) == DEVOLVER_QUERY_A_MASTER)
                    {   
                        uint32_t tamanio;
                        void* buffer = recibir_buffer(&tamanio, *socket_worker_buscador);
                        
                        memcpy(&(query_a_desconectar->pc), buffer, tamanio);
                        free(buffer);
                    }
                    set_estado(query_a_desconectar, 3); //LO PONE EN EXIT
                    list_add(EXIT, query_a_desconectar);
                    log_info(logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d", query_a_desconectar->pid, query_a_desconectar->prioridad, list_size(READY) + list_size(EXEC));
                    free(socket_worker_buscador);
                }

                
                break;
            }
            default:
                log_warning(logger, "Operación desconocida de Query: %s (%d)", opcode_to_string(op),op);
                seguir = false;
                break;
            }
            //close(*socket_query);
            //free(socket_query);
        }   

        // Limpieza final: sacar de la lista, cerrar socket, liberar puntero
        close(*socket_query);
        free(socket_query);
        return NULL;
}       

//esto ve toda la parte de desalojar la query actual si es de menor prioridad

// if (recibir_operacion(*socket_query) == RECIBIR_PATH)
// {
//     // importante despues liberar query y paquete_del_query
//     t_query_path *query = deserializar_query_path(paquete_del_query->buffer);
//     if (query_mayor_prioridad != NULL && query->prioridad < query_mayor_prioridad->prioridad)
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