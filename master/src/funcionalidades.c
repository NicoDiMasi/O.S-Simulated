#include <master.h>
// ------------ VARIABLES GLOBALES ------------
Nodo* frente_ready = NULL;
Nodo* final_ready  = NULL;


// ------------ FUNCIONES DE COLA ------------
Nodo* crearNodo(t_pcb* pcb) {
    Nodo* nuevoNodo = malloc(sizeof(Nodo));
    nuevoNodo->pcb = pcb;
    nuevoNodo->siguiente = NULL;
    return nuevoNodo;
}

void encolar(Nodo** frente, Nodo** final, t_pcb* pcb) {
    Nodo* nuevoNodo = crearNodo(pcb);
    if (*final == NULL) {
        *frente = *final = nuevoNodo;
    } else {
        (*final)->siguiente = nuevoNodo;
        *final = nuevoNodo;
    }
}

t_pcb* desencolar(Nodo** frente, Nodo** final) {
    if (*frente == NULL) {
        log_warning(logger, "La cola está vacía.");
        return NULL;
    }
    Nodo* temp = *frente;
    t_pcb* valor = temp->pcb;
    *frente = (*frente)->siguiente;
    if (*frente == NULL)
        *final = NULL;
    free(temp);
    return valor;
}

// ------------ CREACIÓN DE PCB Y QUERY ------------
void asignar_pid_unico(t_pcb* pcb) {
    static uint32_t contador = 0;
    pcb->pid = ++contador;
}

t_query* crear_query(const char* path) {
    if (path == NULL) return NULL;
    t_query* query_new = malloc(sizeof(t_query));
    query_new->path_length = strlen(path);
    query_new->path = strdup(path);
    return query_new;
}

t_pcb* crear_pcb(const char* estado, const char* path) {
    t_pcb* pcb_new = malloc(sizeof(t_pcb));
    asignar_pid_unico(pcb_new);
    pcb_new->estado_length = strlen(estado);
    pcb_new->estado = strdup(estado);
    pcb_new->query = crear_query(path);
    return pcb_new;
}

// ------------ MANEJO DE CLIENTES ------------
void* manejar_cliente_worker(void* socket_cliente_ptr) {
    int socket_worker= *(int*)socket_cliente_ptr;
    free(socket_cliente_ptr);
    char *path_recibido;
    log_info(logger, "Nuevo worker conectado (socket %d)", socket_worker);

    switch (recibir_operacion(socket_worker)) {
        case HANDSHAKE_WORKER:
            enviar_handshake(socket_worker, HANDSHAKE_MASTER);
            break;
        case OK: 
             enviar_mensaje(*path_recibido, socket_worker);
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
    free(socket_cliente_ptr);

    log_info(logger, "Nuevo query conectado (socket %d)", socket_query);

    switch (recibir_operacion(socket_query)) {
        case HANDSHAKE_QUERYMASTER:
            enviar_handshake(socket_query, HANDSHAKE_MASTER);
            break;
        case RECIBIR_PATH: {
            char* path_recibido = recibir_mensaje(socket_query);
            t_pcb* pcb = crear_pcb("READY", path_recibido);
            cola_ready(pcb);
            free(path_recibido);
            break;
        }
        default:
            log_warning(logger, "Operación desconocida en query.");
            break;
    }

    log_info(logger, "Query desconectado.");
    close(socket_query);
    return NULL;
}

void cola_ready(t_pcb* pcb) {
    encolar(&frente_ready, &final_ready, pcb);
    log_info(logger, "PCB %d encolado en READY", pcb->pid);
}

