#include <master.h>
#include <time.h>
#include <pthread.h>

// Listas y colas globales

t_list *lista_ready = NULL; // prioridades
t_queue *cola_ready = NULL; // fifo
t_list *READY = NULL;
t_list *EXEC = NULL;
t_list *EXIT = NULL;

t_dictionary *socketWorker_por_query = NULL;
t_dictionary *socketQuery_por_query = NULL;
t_dictionary* workerID_por_socketWorker = NULL;

sem_t sem_hay_queries_ready;
sem_t sem_hay_desalojo;


// ------------ INICIALIZACIÓN ------------

void inicializar_estructuras_master(void)
{
    sem_init(&sem_hay_queries_ready,0,0);
    sem_init(&sem_hay_desalojo,0,0);

    // Inicializamos las estructuras globales si no existen
    if (lista_ready == NULL)
        lista_ready = list_create();

    if (cola_ready == NULL)
        cola_ready = queue_create();

    // Esto es un diccionario que asocia los sockets workers con el struct QUERY query enviadas
    if (socketWorker_por_query == NULL)
        socketWorker_por_query = dictionary_create();

    //este no se
    if (socketQuery_por_query == NULL)
        socketQuery_por_query = dictionary_create();
    if(workerID_por_socketWorker == NULL)
        workerID_por_socketWorker = dictionary_create();
    // cola de ready y otras para gestiones
    if (READY == NULL)
        READY = list_create();
    if (EXEC == NULL)
        EXEC = list_create();
    if (EXIT == NULL)
        EXIT = list_create();
    log_info(logger, "Estructuras inicializadas correctamente");
}

// void destruir_entry(char *key, void *value) {
//     free(key);
//     destruir_query(value);   // o free(value) si corresponde
// }

//dictionary_iterator(socketQuery_por_query, destruir_entry);
//dictionary_destroy(socketQuery_por_query);