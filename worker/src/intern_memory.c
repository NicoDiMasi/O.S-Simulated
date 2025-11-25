#include "intern_memory.h"


void iniciar_memoria(uint32_t tam_bloque_storage){ 
   espacio_memoria = malloc(config_global->tam_memoria);

   uint32_t tam_memoria = config_global->tam_memoria;

   tam_pagina = tam_bloque_storage;

   cant_marcos = tam_memoria / tam_pagina;

   marcos_ocupados = calloc(cant_marcos, sizeof(bool));
}

//pensar donde se hace el list_destroy_and_destroy_elements(lista, free); para la tabla de paginas con cada proceso. ELIMINAR ESTE COMENTARIO UNA VEZ SOLUCIONADO
void acceso_memoria(t_list* list, uint32_t direccion_base){

   time_t current_time;
   current_time = time(NULL);


   entrada_pagina_t* pagina;

   uint32_t desplazamiento, marco;
   uint32_t direccion_logica = direccion_base + desplazamiento;
   uint32_t numero_pagina = direccion_logica / tam_pagina;
   desplazamiento = direccion_logica % tam_pagina;

   pagina = buscar_entrada(list, numero_pagina);

   //Si no esta es porque es el primer intento de acceso a la pagina, por lo que la agrego a la tabla (no tendra marco todavia).
   if(pagina == NULL){
      pagina = malloc(sizeof(entrada_pagina_t));
      pagina->nro_pagina = numero_pagina;
      pagina->marco = -1;
      pagina->presente = false;
      pagina->bit_uso = false;
      pagina->modificado = false;
      pagina->ultimo_acceso_timestamp = current_time;
      list_add(list, pagina);
   }

   //Busco el marco
   if(pagina->presente){
      marco = pagina->marco;
   }
   //Page Fault
   else{

   }

   uint32_t direccion_fisica = (marco * tam_pagina) + desplazamiento;

   //bifurcar por read o write

}

entrada_pagina_t* buscar_entrada(t_list* lista, uint32_t n_pagina) {
    int size = list_size(lista);

    for (int i = 0; i < size; i++) {
        entrada_pagina_t* pagina = (entrada_pagina_t*) list_get(lista, i);
        if (pagina->nro_pagina == n_pagina) {
            return pagina;   
        }
    }

    return NULL; 
}

