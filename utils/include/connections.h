#ifndef CONNECTIONS_H
#define CONNECTIONS_H

#include<stdio.h>
#include<stdlib.h>
#include <commons/log.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<commons/string.h>
#include<string.h>
#include<readline/readline.h>
#include <stdint.h>
#include"pthread.h"
#include "protocol.h"


#define ROJO      "\x1b[31m"
#define VERDE     "\x1b[32m"
#define AMARILLO  "\x1b[33m"
#define AZUL      "\x1b[34m"

typedef struct
{
	int size;
	void* stream;
} t_buffer;

typedef struct
{
	u_int32_t codigo_operacion;
	t_buffer* buffer;
    
} t_paquete;


int iniciar_servidor(int puerto, t_log* logger);
int esperar_cliente(int socket_servidor, t_log* logger);
int conectar_a_servidor(const char* ip, int puerto,t_log* logger);
void enviar_handshake(int socket, op_code codigo);
op_code recibir_handshake(int socket);
void terminar_conexion(int socket_cliente);
void* manejar_cliente(void* arg);
const char* nombre_modulo(op_code code);


//Manejo de paquetes
void crear_buffer(t_paquete* paquete);
t_paquete* crear_paquete(op_code codigo_op);
void agregar_a_paquete(t_paquete* paquete, void* valor, uint32_t tamanio);
void agregar_entero_a_paquete(t_paquete* paquete, int x);
void agregar_uint32_a_paquete(t_paquete* paquete, uint32_t x); 
void agregar_uintptr_a_paquete(t_paquete* paquete, uintptr_t x); 
void enviar_paquete_debugg(t_paquete* paquete, int socket_cliente);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void enviar_mensaje(char* mensaje, int socket_cliente);
char* recibir_mensaje(int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
uint32_t recibir_operacion(int socket_cliente);
void* recibir_buffer(uint32_t* size, int socket_cliente);
void* serializar_paquete(t_paquete* paquete, size_t bytes);
void recibir_exactamente(int socket, void* destino, size_t tamanio);
const char* opcode_to_string(op_code code);

#endif // CONNECTIONS_H
