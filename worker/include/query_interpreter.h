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

typedef struct {
    char* nombre;
    tipo_instruccion tipo;
} instruccion_map;








void query_interpreter(char*,int);
instruccion* procesar_linea(char* );
void obtener_archivo(char* ,char* archivo[2]);
tipo_instruccion obtener_tipo_instruccion(char* );
void recorrer_array(char*[]);