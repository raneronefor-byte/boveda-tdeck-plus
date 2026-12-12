/* lv_mem_seguro.h — Memoria de LVGL que se borra al liberarse (Fase 4).
 * Por LVGL pasan las contraseñas que se escriben (también las que se ven con el ojo), las
 * notas y los usuarios descifrados: al liberar cada bloque, se pone a cero antes.
 * Desde la v0.4.3 va a la PSRAM: la RAM interna queda para el DMA y el cifrado por hardware
 * (ver src/lv_mem_seguro.c y docs/ESTADO.md, incidencia de la v0.4.2).
 * Se usa desde include/lv_conf.h (LV_MEM_CUSTOM_* y LV_ASSERT_HANDLER); el código está en
 * src/lv_mem_seguro.c y se prueba en la Pi con pruebas/prueba_memoria.sh. */
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *lv_mem_seguro_reservar(size_t n);
void lv_mem_seguro_liberar(void *p);
void *lv_mem_seguro_redimensionar(void *p, size_t n);
/* Si LVGL detecta un fallo (p. ej. sin memoria): fallo normal, que queda registrado. */
void lv_fallo_lvgl(void);

/* Lo que LVGL tiene reservado ahora (bytes pedidos y bloques), según dónde está, y lo máximo
 * que ha llegado a tener desde el arranque. Lo enseñan Diagnóstico y el registro de la SD. */
typedef struct {
    size_t bytes_psram, bloques_psram, pico_psram;
    size_t bytes_interna, bloques_interna, pico_interna;
} LvMemUso;
void lv_mem_seguro_uso(LvMemUso *u);

#ifdef __cplusplus
}
#endif
