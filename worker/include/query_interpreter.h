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
    uint32_t query_id;
    char* query_path;
    uint32_t pc;
}query;


typedef struct {
    char* nombre;
    tipo_instruccion tipo;
} instruccion_map;








void query_interpreter(char*,int);
instruccion* procesar_linea(char*,int);
void separar_segun_delimitador(char*,char* palabra[],char*);
tipo_instruccion obtener_tipo_instruccion(char* );
void recorrer_array(char*[]);