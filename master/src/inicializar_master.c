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
t_query *query_mayor_prioridad;
t_list *query_conectadas = NULL;
t_dictionary *socketWorker_por_query = NULL;
t_dictionary *socketQuery_por_query = NULL;
t_dictionary* workerID_por_socketWorker = NULL;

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