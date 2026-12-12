// prueba_memoria_monton.h — Solo para pruebas/prueba_memoria.sh (en la Pi): el montón con
// marcas de control que sustituye a malloc/free en src/lv_mem_seguro.c y src/memoria.cpp.
// Para LVGL hay dos "sitios", como en el T-Deck: PSRAM y RAM interna (cada bloque recuerda
// de cuál salió) y se puede simular la PSRAM llena.
#pragma once
#include <stddef.h>

void *prueba_malloc(size_t n);
void prueba_free(void *p);
void *prueba_realloc(void *p, size_t n);
void *prueba_malloc_psram(size_t n);     // nullptr si se simula la PSRAM llena
void *prueba_malloc_interna(size_t n);
int prueba_es_psram(const void *p);
