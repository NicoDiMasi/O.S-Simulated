#include <master.h>
#include <time.h>
#include <pthread.h>



// Algoritmo de planificación con prioridades y aging
t_query* algoritmo_prioridades(t_list* ready)
{
    if (list_is_empty(ready))
        return NULL;

    int idx_mejor = 0;
    t_query* mejor = list_get(ready, 0);
    t_query* query;
    for (int i = 0; i < list_size(ready); i++) {
        query = list_get(ready, i);

        /* AGING */
        int64_t tiempo = temporal_gettime(query->tiempo_ready);
        if (tiempo >= tiempo_aging && query->prioridad > 0) {
            query->prioridad--;
            temporal_destroy(query->tiempo_ready);
            query->tiempo_ready = temporal_create(); // reinicia aging
        }

        /* MENOR número = mayor prioridad */
        if (query->prioridad < mejor->prioridad) {
            mejor = query;
            idx_mejor = i;
        }
    }
    log_debug(logger, "Se modifico la prioridad de la query %d, a prioridad %d", query->pid, query->prioridad);
    
    temporal_stop(mejor->tiempo_ready);
    return list_remove(ready, idx_mejor);
}

// Devuelve un puntero a t_query cuando desencola, o NULL si solo encolamos
t_query* algoritmo_FIFO(t_list* ready) {
    if (list_is_empty(ready))
        return NULL;

    t_query* query = list_remove(ready, 0);
    temporal_stop(query->tiempo_ready);
    return query;
}