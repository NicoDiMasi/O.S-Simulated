#ifndef query_interpreter_H_
#define query_interpreter_H_

#include "utils.h"
#include "worker.h"

typedef enum {
    CREATE,
    TRUNCATE,
    WRITE,
    READ,
    TAG,
    COMMIT,
    FLUSH,
    DELETE,
    END,
    INVALID
} tipo_instruccion;

typedef struct{
    int query_number;

    char* tipo_inst;
    int pc;
    char* file_name;
    int tag;
    int tamanio;
    int direccion_base;
    char* contenido;
    char* file_destino;
    int tag_destino;
}instruccion;

typedef struct{
    uint32_t id;
    char* path;
    char* query_name;
    int path_size;
    uint32_t pc;
}query_t;


typedef struct {
    char* nombre;
    tipo_instruccion tipo;
} instruccion_map;


extern query_t *query;




void query_interpreter();
void procesar_linea(char*,int);
void separar_segun_delimitador(char*,char* palabra[],char*);
tipo_instruccion obtener_tipo_instruccion(char* );
void recorrer_array(char*[]);
void err_instruccion(int );
void enviar_interrupcion(char* );
void devolver_query(op_code op);
bool hay_interrupcion();


#endif //query_interpreter_H_