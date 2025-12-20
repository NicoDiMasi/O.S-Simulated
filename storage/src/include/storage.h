#ifndef STORAGE_H_
#define STORAGE_H_

// Defines logging
#define STORAGE_LOG_PATH "./logs/storage-minimum.log"
#define STORAGE_LOG_PATH_DEBUGGING "./logs/storage-debugging.log"

// Bibliotecas static utils
#include "../../../utils/include/utils.h"
#include "../../../utils/include/connections.h"
#include "../../../utils/include/protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <math.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>
#include <time.h>

// Defines connections
#define BACKLOG SOMAXCONN

// Defines operaciones
#define DEF_METADATA "TAMANIO=0\nBLOCKS=[]\nESTADO=WORK_IN_PROGRESS"
#define MAX_PATH 300
#define BLOCK_MAX 1024
#define PATH_DICCIONARIO "./Directorios/diccionario.dict"

// Variables globales
extern t_log *storage_logger;
extern t_config *config;
extern t_config* superblock_config;
extern uint32_t tam_bloque;
extern uint32_t query_id;
extern char* directorio_raiz;
extern int contador_workers;

// Semaforos
extern t_dictionary* diccionario_mutex_tags;
extern pthread_mutex_t mutex_diccionario;
extern pthread_mutex_t mutex_bitmap;
extern pthread_mutex_t mutex_blocks_hash;
extern pthread_mutex_t mutex_contador_workers;

typedef struct{
char* name_file;
char* tag;
int tamanio;
char* file_destino;
char* tag_destino;
int bloque_logico;
char* contenido;
uint32_t size_file;
uint32_t size_tag;
uint32_t size_contenido;
}t_operaciones;

typedef struct{
    int socket_cliente;
    int id_worker;
}t_thread_args;

// =========================================================================================================================================

// Prototipos

// storage_operaciones.c

// Crea un nuevo file, un nuevo tag
op_code crear_file(char* nombre, char* nombre_tag);

// Trunca un archivo, asignandole o sacandole bloques
op_code truncado_file(char* nombre_file, char* nombre_tag, int tamanio, int query_id);

// Trunca el initial_file
int truncado_initial_file(void);

//copia el tag original en un tag destino dentro de un mismo archivo
op_code tag_de_file(char* nombre_file, char* tag_original,char*file_destino, char* tag_destino, int query_id);

//hace commit del tag para saber que esta sincronizado con los bloques fisicos
op_code commit_tag(char* nombre_file, char* tag, int query_id);

// Escribe el contenido en un bloque fisico asociado a un bloque logico
op_code escritura_bloque(const char* file, const char* tag, int bloque_logico, const char* contenido, int query_id);

// Lee el contenido de un bloque
op_code lectura_bloque(char* nombre_file,char* tag,int numero_bloque,char** contenido);

// Elimina un tag de un archivo
op_code eliminar_tag(char* nombre_file, char* tag, int query_id);

// =========================================================================================================================================

// storage_utils.c

//crea el directorio para el donde se encuentra el tag enviado
char* obtener_path_tag(const char* ,const char* );

// Formatea una nueva lista compatible con la libreria config
char* formatear_lista_config(int nuevo_bloque, char* lista_asignados, int index);

// Retorna el numero de bloque fisico que tiene asignado un bloque logico (index)
int bloque_fisico_en_indice(char* lista_asignados, int index);

// Linkea el bloque logico al bloque un bloque fisico
int linkear_bloques(char* path_bl, char* path_bf);

// Imprime el bitmap
void imprimir_bitmap(void);

// Busca los bloques libres y retorna el indice de bloque
int asignar_bloque_fisico(void);

// Crea los bloques logicos de para un tag
int crear_bloques_logicos(int block_size, char* path_tag, int block_q, int actual_size);

// Determina si un bloque fisico esta referenciado por multiples bloques logicos
int bloque_fisico_libre(const char* path_bloque);

// Elimina un directorio completo
void eliminar_directorio(char* path);

// Copia un directorio completo
void copiar_directorio(const char* origen, const char* destino);

// Modifica el estado de la metadata de un tag
void modificar_estado(char* path, char* nuevo_estado);

// Lee un archivo completo
char* leer_archivo_completo(const char* path);

// Obtiene el path de un tag
char* obtener_path_tag(const char* file,const char* tag);

// Copia un archivo de origen a destino
void copiar_archivo(const char* origen, const char* destino);

// Retorna el tamanio de una lista de bloques de una metadata
int tamanio_lista_blocks(const char* lista_blocks);

// Elimina el ultimo bloque de una lista de bloques de una metadata
char* eliminar_ultimo_bloque_lista(char* lista);

bool existe_archivo(const char* path);

// Guarda un diccionario en el path especificado
void guardar_diccionario();

// Carga un diccionario guardado previamente en memoria
void cargar_diccionario();

// Busca en el blocks_hash_index.config algun bloque fisico que tenga el mimso hash que el bloque logico, si no lo encuentra, le asigna uno nuevo y lo ingresa en la config
int buscar_hash_bloque_fisico(char* hash_bl, char* path_bl, int bloque_fisico);

// Carga todos los bloques en la config de blocks_hash_index.config
int cargar_blocks_hash(void);

// Comprueba si un bloque fisico esta libre, y de estarlo lo libera en el bitmap
int liberar_bloque_fisico(const int bloque_fisico);

// Funcion auxiliar para evitar un warning
void liberar_string(char* str);

// Funcion usleep
void dormir_microsegundos(useconds_t us);

// Encuentra el MENOR bloque fisico que tenga el mismo hash en el blocks_hash_index.config
int encontrar_mismo_hash(char* hash_bl);
// =========================================================================================================================================

// storage_conexiones.c

// Iniciar servidor de storage
int iniciar_servidor_storage(char *puerto_escucha);

// Esperar a que se conecte un worker
int esperar_worker(int socket_servidor);

// Manejar conexion con worker
void* manejar_worker(t_thread_args* args);

//Maneja todas las operaciones que llegan desde worker
bool escuchar_operacion(int socket_cliente);

//lee un archivo por completo y devuelve el contenido
char* leer_archivo_completo(const char*);

//revisa si existe el FILE:TAG al que se le aplica la operacion
bool existe_directorio(const char* path);
// -----------------------------------------------------------------------------------------------------------------------------------------

// storage_estructuras.c

int punto_montaje(char* directorio_raiz);

int crear_bitmap(char* ruta_bitmap,int cantidad_bloques);

int crear_block_hash(char* ruta_blocks_hash,int cantidad_bloques,int tam_bloque,char bloques[][tam_bloque]);

int crear_physical_blocks(char* ruta_physical_blocks,int cantidad_bloques,int tam_bloque);

int crear_files(char* ruta_files);

// Inicializa las estructuras de almacenamiento
void inicializar_estructuras(char *directorio_raiz);

// Concatenar dos strings
char* concatenate(const char* str1, const char* str2);

// Borra las estructuras de almacenamiento
void borrar_estructuras(char *directorio_raiz);

t_list* esta_ocupado(int cantidad_bloques);

// =========================================================================================================================================

// main.c

// Libera memoria y cierra loggers
void storage_destroy(t_config* config, t_log* storage_logger, t_log* storageDebugger_logger);

// Crea el archivo inicial del FS
void crear_initial_file(void);

// =========================================================================================================================================

#endif