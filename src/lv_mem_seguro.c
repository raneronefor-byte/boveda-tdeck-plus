/* lv_mem_seguro.c — Ver include/lv_mem_seguro.h.
 *
 * Cada bloque lleva delante 4 bytes: una marca y el tamaño pedido. Al liberarlo (o
 * moverlo al crecer) se pone a cero EXACTAMENTE lo pedido: nunca se escribe fuera.
 *
 * Por qué así (fallo de la v0.4.0, pantalla negra): antes se usaba
 * heap_caps_get_allocated_size(). En este ESP-IDF (Arduino 2.0.9, con
 * CONFIG_HEAP_POISONING_LIGHT) devuelve el tamaño del bloque ENTERO del montón (con sus
 * marcas de control). Borrar ese tamaño desde el dato pisaba la marca del final y 8 bytes
 * del bloque siguiente: el montón quedaba corrupto en la primera liberación de LVGL, el
 * chip se reiniciaba antes de encender la luz de la pantalla, y así una y otra vez.
 *
 * Dónde (desde la v0.4.3, incidencia de la v0.4.2): en la PSRAM. Antes era malloc(), que en
 * este ESP-IDF (CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=4096) pone todo bloque de hasta 4 KB
 * (todos los objetos de LVGL) en la RAM interna mientras quepa, y Arduino no reserva nada
 * para el DMA (CONFIG_SPIRAM_MALLOC_RESERVE_INTERNAL=0). Con las ~37 pantallas de la Fase 4,
 * LVGL llenaba la RAM interna, y el AES y el SHA por DMA (y los contextos de mbedTLS, que
 * solo pueden ir a la RAM interna) se quedaban sin memoria: «Probarlo todo» dio 20 de 60.
 * Solo si la PSRAM se llenase iría un bloque a la RAM interna (y los contadores lo dirían).
 *
 * pruebas/prueba_memoria.sh lo comprueba en la Pi imitando el montón del ESP32. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "mbedtls/platform_util.h"
#include "lv_mem_seguro.h"

/* Dónde se reserva. En la Pi, la prueba pone aquí su propio montón con marcas de control. */
#ifndef LVS_MALLOC_PSRAM
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "soc/soc_memory_types.h"
#define LVS_MALLOC_PSRAM(n)   heap_caps_malloc((n), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#define LVS_MALLOC_INTERNA(n) heap_caps_malloc((n), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
#define LVS_ES_PSRAM(p)       esp_ptr_external_ram(p)
#else
#define LVS_MALLOC_PSRAM(n)   malloc(n)
#define LVS_MALLOC_INTERNA(n) malloc(n)
#define LVS_ES_PSRAM(p)       1
#endif
#define LVS_FREE    free
#define LVS_REALLOC realloc
#endif

#define MARCA  0xB5000000u   /* byte alto: bloque nuestro */
#define TAMANO 0x00FFFFFFu   /* 24 bits: hasta 16 MB por bloque (la PSRAM tiene 8) */

/* Solo la tarea de la pantalla usa LVGL: los contadores no necesitan cerrojo. */
static LvMemUso s_uso;

static uint32_t *cabecera(void *p) { return (uint32_t *)p - 1; }

static int es_nuestro(const uint32_t *c) { return (c[0] & ~TAMANO) == MARCA; }

static void contar_mas(const void *c, size_t n)
{
    if (LVS_ES_PSRAM(c)) {
        s_uso.bytes_psram += n;
        s_uso.bloques_psram++;
        if (s_uso.bytes_psram > s_uso.pico_psram) s_uso.pico_psram = s_uso.bytes_psram;
    } else {
        s_uso.bytes_interna += n;
        s_uso.bloques_interna++;
        if (s_uso.bytes_interna > s_uso.pico_interna) s_uso.pico_interna = s_uso.bytes_interna;
    }
}

static void contar_menos(const void *c, size_t n)
{
    if (LVS_ES_PSRAM(c)) {
        s_uso.bytes_psram -= n;
        s_uso.bloques_psram--;
    } else {
        s_uso.bytes_interna -= n;
        s_uso.bloques_interna--;
    }
}

void *lv_mem_seguro_reservar(size_t n)
{
    if (n > TAMANO) return NULL;
    uint32_t *c = (uint32_t *)LVS_MALLOC_PSRAM(n + sizeof(uint32_t));
    if (!c) c = (uint32_t *)LVS_MALLOC_INTERNA(n + sizeof(uint32_t));   /* PSRAM llena (no debería) */
    if (!c) return NULL;
    c[0] = MARCA | (uint32_t)n;
    contar_mas(c, n);
    return c + 1;
}

void lv_mem_seguro_liberar(void *p)
{
    if (!p) return;
    uint32_t *c = cabecera(p);
    if (!es_nuestro(c)) {   /* no debería pasar: LVGL solo libera lo que reservó aquí */
        LVS_FREE(p);
        return;
    }
    size_t n = c[0] & TAMANO;
    contar_menos(c, n);
    mbedtls_platform_zeroize(c, n + sizeof(uint32_t));   /* lo pedido y nada más */
    LVS_FREE(c);
}

void *lv_mem_seguro_redimensionar(void *p, size_t n)
{
    if (!p) return lv_mem_seguro_reservar(n);
    if (n == 0) {
        lv_mem_seguro_liberar(p);
        return NULL;
    }
    uint32_t *c = cabecera(p);
    if (!es_nuestro(c)) return LVS_REALLOC(p, n);   /* no debería pasar */
    size_t viejo = c[0] & TAMANO;
    if (n <= viejo && (viejo - n < 256 || n >= viejo / 2)) {
        /* Cabe y no sobra mucho: se queda donde está y lo que sobra se pone a cero. */
        mbedtls_platform_zeroize((uint8_t *)p + n, viejo - n);
        contar_menos(c, viejo);
        c[0] = MARCA | (uint32_t)n;
        contar_mas(c, n);
        return p;
    }
    void *q = lv_mem_seguro_reservar(n);
    if (!q) return NULL;   /* como realloc: el bloque viejo sigue valiendo */
    memcpy(q, p, viejo < n ? viejo : n);
    lv_mem_seguro_liberar(p);
    return q;
}

void lv_mem_seguro_uso(LvMemUso *u)
{
    if (u) *u = s_uso;
}

/* Un fallo comprobado por LVGL (p. ej. sin memoria): en vez de quedarse colgado con la
 * pantalla sin cambiar, se para con un fallo normal. El registro de fallos (diag.cpp)
 * guarda dónde fue y, al volver a arrancar, la pantalla de arranque lo enseña. */
void lv_fallo_lvgl(void) { abort(); }
