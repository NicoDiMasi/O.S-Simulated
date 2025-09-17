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
    END
} tipo_instruccion;
typedef struct{
    int query_number;

    tipo_instruccion tipo_inst;
    int pc;
    char* file_name;
    int tag;
    int tamanio;
    int direccion_base;


}instrucciones;








void query_interpreter();
void leer_archivo(instrucciones *inst);

