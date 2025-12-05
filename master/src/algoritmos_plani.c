#include <master.h>
#include <time.h>
#include <pthread.h>



// Algoritmo de planificación con prioridades y aging
t_query *algoritmo_prioridades(alg_accion accion, t_query *query)
{
    switch (accion)
    {
    case ENCOLAR:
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

        return NULL;
    }

    case DESENCOLAR:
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

// Devuelve un puntero a t_query cuando desencola, o NULL si solo encolamos
t_query *algoritmo_FIFO(alg_accion accion, t_query *query)
{
    switch (accion)
    {
    case ENCOLAR: // Crear y encolar
    {
        if (cola_ready == NULL)
            cola_ready = queue_create(); // inicializa la cola si no existe

        if (!query)
            return NULL;

        queue_push(cola_ready, query); // ✅ encola el proceso

        return NULL;
    }
    case DESENCOLAR: // Desencolar (siguiente a ejecutar)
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