#include "master.h"

pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_exit;

pthread_mutex_t mutex_colaready;
pthread_mutex_t mutex_listaready;

pthread_mutex_t mutex_send_query;
pthread_mutex_t mutex_send_worker;
pthread_mutex_t mutex_workers;

pthread_mutex_t mutex_dict_socketWorker_por_query;
pthread_mutex_t mutex_dict_socketQuery_por_query;
pthread_mutex_t mutex_dict_workerID_por_socketWorker;
 
pthread_mutex_t mutex_aging = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  cv_aging    = PTHREAD_COND_INITIALIZER;

void init_sync() {
    pthread_mutex_init(&mutex_ready, NULL);
    pthread_mutex_init(&mutex_exec, NULL);
    pthread_mutex_init(&mutex_exit, NULL);

    pthread_mutex_init(&mutex_colaready, NULL);
    pthread_mutex_init(&mutex_listaready, NULL);

    pthread_mutex_init(&mutex_send_worker, NULL);
    pthread_mutex_init(&mutex_send_query, NULL);
    pthread_mutex_init(&mutex_workers, NULL);

    pthread_mutex_init(&mutex_dict_socketWorker_por_query, NULL);
    pthread_mutex_init(&mutex_dict_socketQuery_por_query, NULL);
    pthread_mutex_init(&mutex_dict_workerID_por_socketWorker, NULL);


}

void destroy_sync() {
    pthread_mutex_destroy(&mutex_ready);
    pthread_mutex_destroy(&mutex_exec);
    pthread_mutex_destroy(&mutex_exit);

    pthread_mutex_destroy(&mutex_colaready);
    pthread_mutex_destroy(&mutex_listaready);

    pthread_mutex_destroy(&mutex_send_query);
    pthread_mutex_destroy(&mutex_send_worker);
    pthread_mutex_destroy(&mutex_workers);

    pthread_mutex_destroy(&mutex_dict_socketWorker_por_query);
    pthread_mutex_destroy(&mutex_dict_socketQuery_por_query);
    pthread_mutex_destroy(&mutex_dict_workerID_por_socketWorker);

}