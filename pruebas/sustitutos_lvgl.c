// sustitutos_lvgl.c — Versiones mínimas de las funciones de LVGL que lv_txt.c
// necesita para enlazar en la Raspberry Pi. La prueba no las usa de verdad.
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct _lv_font_t;

uint16_t lv_font_get_glyph_width(const struct _lv_font_t *font, uint32_t letter, uint32_t letter_next)
{
    (void)font;
    (void)letter;
    (void)letter_next;
    return 0;
}

void *lv_mem_alloc(size_t size) { return malloc(size); }

int lv_vsnprintf(char *buffer, size_t count, const char *format, va_list va)
{
    return vsnprintf(buffer, count, format, va);
}

// Lo que hace LVGL si una comprobación falla (en el T-Deck: src/lv_mem_seguro.c).
void lv_fallo_lvgl(void) { abort(); }
