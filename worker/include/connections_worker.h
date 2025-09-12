#ifndef connections_worker_H_
#define connections_worker_H_

#include <worker.h>
// Bibliotecas static utils
#include <utils.h>



void conectar_a_master(char *ip, char *puerto);
void conectar_a_storage(char *ip, char *puerto);



#endif //connections_worker_H_