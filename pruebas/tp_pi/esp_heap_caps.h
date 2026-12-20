// esp_heap_caps.h de mentira para compilar pantallas en la Raspberry Pi (pruebas con LVGL de verdad).
// La memoria libre no cambia: lo que se mide en el T-Deck aquí no se puede medir.
#pragma once
#include <stddef.h>
#include <stdint.h>
#define MALLOC_CAP_INTERNAL (1 << 11)
#define MALLOC_CAP_SPIRAM   (1 << 10)
#define MALLOC_CAP_8BIT     (1 << 2)
static inline size_t heap_caps_get_free_size(uint32_t) { return 200000; }
static inline size_t heap_caps_get_largest_free_block(uint32_t) { return 100000; }
