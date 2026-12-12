// autoprueba_fuentes.cpp — Pruebas de las letras de la pantalla (v0.5.1): que
// todo texto y símbolo de la interfaz exista en la fuente con que se pinta. Si falta, LVGL dibuja
// un rectángulo en su lugar (así salía el «−» de la calculadora en la v0.5.0).
//  1. Los símbolos de los textos del programa (src/simbolos_usados.h: lo rehace
//     pruebas/prueba_fuentes.py cada vez que se compila con compilar.sh) y todo el ASCII, en las 4
//     fuentes de texto (la letra normal o la grande puede tocarle a cualquier texto).
//  2. Lo que puede escribir el teclado (ñ, tildes, ü, ¿, ¡), en las 4.
//  3. Todas las pantallas, una a una: cada etiqueta, ayuda de campo e icono, con la fuente de verdad.
// Nunca apunta un texto de la pantalla: solo qué letra falta (si es de los textos del programa) y
// en qué pantalla. Lo escrito en los campos (tus datos) no se mira.
#include <lvgl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "simbolos_usados.h"
#include "teclado.h"
#include "ui_interno.h"
#include "utf8.h"

LV_FONT_DECLARE(font_es_12);
LV_FONT_DECLARE(font_es_14);
LV_FONT_DECLARE(font_es_18);
LV_FONT_DECLARE(font_es_22);
LV_FONT_DECLARE(font_iconos_26);
LV_FONT_DECLARE(font_tiempo_40);
LV_FONT_DECLARE(font_reloj_56);

namespace {
struct FuenteNombrada {
    const lv_font_t *f;
    const char *nombre;
};
const FuenteNombrada FUENTES[] = {
    {&font_es_12, "letra de 12"},    {&font_es_14, "letra de 14"},       {&font_es_18, "letra de 18"},
    {&font_es_22, "letra de 22"},    {&font_iconos_26, "iconos de 26"}, {&font_tiempo_40, "iconos de 40"},
    {&font_reloj_56, "reloj de 56"},
};
const int N_TEXTO = 4;   // las 4 primeras son las de texto

const char *nombre_fuente(const lv_font_t *f)
{
    for (const FuenteNombrada &x : FUENTES)
        if (x.f == f) return x.nombre;
    return "una fuente de LVGL (solo ASCII)";
}

bool tiene(const lv_font_t *f, uint32_t cp)
{
    lv_font_glyph_dsc_t g;
    memset(&g, 0, sizeof(g));
    return f && lv_font_get_glyph_dsc(f, &g, cp, 0) && !g.is_placeholder;
}

// ¿Es una letra de los textos del programa (y no, quizá, de un dato tuyo)? Solo esas se apuntan.
bool del_programa(uint32_t cp)
{
    if (cp < 0x80 || (cp >= 0xE000 && cp <= 0xF8FF)) return true;   // ASCII e iconos
    for (unsigned i = 0; i < N_SIMBOLOS_USADOS; i++)
        if (SIMBOLOS_USADOS[i] == cp) return true;
    for (uint32_t c = 0x20; c < 0x7F; c++)
        if (teclado_componer(c) == cp) return true;
    return false;
}

void letra(uint32_t cp, char *out, size_t n)
{
    char u[5] = {0};
    utf8_codificar(cp, u);
    if (cp >= 0xE000 && cp <= 0xF8FF) snprintf(out, n, "el icono U+%04X", (unsigned)cp);
    else snprintf(out, n, "«%s» (U+%04X)", u, (unsigned)cp);
}

__attribute__((format(printf, 3, 4))) bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// Comprueba 'cp' en las 4 fuentes de texto; si falta en alguna, lo explica en 'd'.
bool en_las_cuatro(uint32_t cp, char *d, size_t n, const char *que)
{
    for (int k = 0; k < N_TEXTO; k++) {
        if (tiene(FUENTES[k].f, cp)) continue;
        char l[32];
        letra(cp, l, sizeof(l));
        return mal(d, n, "%s %s no está en la %s: saldría un rectángulo", que, l, FUENTES[k].nombre);
    }
    return true;
}

// --- 1. Los textos del programa ------------------------------------------------------------------------------
bool f_textos(char *d, size_t n)
{
    // Antes, que la prueba sabe ver una letra que falta: la alfa griega (U+03B1) no está (no se usa).
    if (tiene(&font_es_14, 0x03B1))
        return mal(d, n, "la prueba no sabe ver una letra que falta (la alfa griega sale como si estuviera)");
    if (!tiene(&font_es_14, 'A')) return mal(d, n, "la prueba no ve ni la «A»");
    for (uint32_t c = 0x20; c < 0x7F; c++)
        if (!en_las_cuatro(c, d, n, "la letra")) return false;
    for (unsigned i = 0; i < N_SIMBOLOS_USADOS; i++)
        if (!en_las_cuatro(SIMBOLOS_USADOS[i], d, n, "el símbolo")) return false;
    snprintf(d, n, "ASCII y %u símbolos de los textos (− × ÷ √ π ² ° € ñ…) en las 4 letras (12, 14, 18 y 22)",
             N_SIMBOLOS_USADOS);
    return true;
}

// --- 2. Lo que escribe el teclado --------------------------------------------------------------------------------
bool f_teclado(char *d, size_t n)
{
    unsigned k = 0;
    for (uint32_t c = 0x20; c < 0x7F; c++) {
        uint32_t cp = teclado_componer(c);
        if (!cp) continue;
        if (!en_las_cuatro(cp, d, n, "lo que escribe el teclado,")) return false;
        k++;
    }
    if (k < 15) return mal(d, n, "el teclado solo compone %u letras (deberían ser ñ, tildes, ü, ¿ y ¡)", k);
    snprintf(d, n, "%u letras compuestas (ñ Ñ á é í ó ú ü ¿ ¡…) y todo el ASCII, en las 4 letras", k);
    return true;
}

// --- 3. Todas las pantallas --------------------------------------------------------------------------------------
struct Recorrido {
    uint32_t objetos, letras, fallos;
    char primero[160];
};

void mirar_texto(const char *t, const lv_font_t *f, const char *donde, Recorrido &r)
{
    if (!t) return;
    uint32_t i = 0;
    while (t[i]) {
        uint32_t cp = _lv_txt_encoded_next(t, &i);
        if (cp < 0x20 || cp == 0xF8FF || cp == 0x200C) continue;   // saltos de línea y los que no se pintan
        r.letras++;
        if (f && tiene(f, cp)) continue;
        if (r.fallos++) continue;   // se cuenta; se explica solo el primero
        if (del_programa(cp)) {
            char l[32];
            letra(cp, l, sizeof(l));
            snprintf(r.primero, sizeof(r.primero), "%s en «%s» (%s)", l, donde, nombre_fuente(f));
        } else {
            snprintf(r.primero, sizeof(r.primero),
                     "una letra que no es de los textos del programa (¿de un dato tuyo? no se apunta cuál) en «%s»", donde);
        }
    }
}

void recorrer(lv_obj_t *o, const char *donde, Recorrido &r, int nivel)
{
    if (!o || nivel > 40) return;
    r.objetos++;
    if (lv_obj_check_type(o, &lv_label_class)) {
        mirar_texto(lv_label_get_text(o), lv_obj_get_style_text_font(o, LV_PART_MAIN), donde, r);
    } else if (lv_obj_check_type(o, &lv_textarea_class)) {
        mirar_texto(lv_textarea_get_placeholder_text(o), lv_obj_get_style_text_font(o, LV_PART_TEXTAREA_PLACEHOLDER), donde, r);
        return;   // lo de dentro es lo escrito (tuyo): no se mira
    } else if (lv_obj_check_type(o, &lv_img_class)) {
        const void *src = lv_img_get_src(o);
        if (src && lv_img_src_get_type(src) == LV_IMG_SRC_SYMBOL)
            mirar_texto((const char *)src, lv_obj_get_style_text_font(o, LV_PART_MAIN), donde, r);
    }
    uint32_t h = lv_obj_get_child_cnt(o);
    for (uint32_t i = 0; i < h; i++) recorrer(lv_obj_get_child(o, (int32_t)i), donde, r, nivel + 1);
}

bool f_pantallas(char *d, size_t n)
{
    Recorrido r;
    memset(&r, 0, sizeof(r));
    unsigned pantallas = 0;
    for (int id = 0; id < (int)P_N; id++) {
        lv_obj_t *scr = pantalla((PantallaId)id).scr;
        if (!scr) continue;
        pantallas++;
        recorrer(scr, nombre_pantalla((PantallaId)id), r, 0);
    }
    recorrer(lv_layer_top(), "capa de encima (avisos, teclado en pantalla, Mayús…)", r, 0);
    if (pantallas < 30) return mal(d, n, "solo hay %u pantallas creadas (faltan)", pantallas);
    if (r.fallos) return mal(d, n, "%lu letras sin dibujo; la primera: %s", (unsigned long)r.fallos, r.primero);
    snprintf(d, n, "%u pantallas: %lu objetos y %lu letras, todas con su dibujo", pantallas, (unsigned long)r.objetos,
             (unsigned long)r.letras);
    return true;
}
}   // namespace

const Prueba PRUEBAS_FUENTES[] = {
    {"Letras: los textos del programa", 0, f_textos},
    {"Letras: lo que escribe el teclado", 0, f_teclado},
    {"Letras: todas las pantallas, una a una", 0, f_pantallas},
};
const size_t N_PRUEBAS_FUENTES = sizeof(PRUEBAS_FUENTES) / sizeof(PRUEBAS_FUENTES[0]);
