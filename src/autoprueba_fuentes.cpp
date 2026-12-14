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
#include "textos.h"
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
    IdTexto nombre;   // con texto_de()
};
const FuenteNombrada FUENTES[] = {
    {&font_es_12, TX_LETRA_DE_12},    {&font_es_14, TX_LETRA_DE_14},       {&font_es_18, TX_LETRA_DE_18},
    {&font_es_22, TX_LETRA_DE_22},    {&font_iconos_26, TX_ICONOS_DE_26}, {&font_tiempo_40, TX_ICONOS_DE_40},
    {&font_reloj_56, TX_RELOJ_DE_56},
};
const int N_TEXTO = 4;   // las 4 primeras son las de texto

const char *nombre_fuente(const lv_font_t *f)
{
    for (const FuenteNombrada &x : FUENTES)
        if (x.f == f) return texto_de(x.nombre);
    return TXT(UNA_FUENTE_DE_LVGL_SOLO_ASCII);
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
    if (cp >= 0xE000 && cp <= 0xF8FF) snprintf(out, n, TXT(EL_ICONO_U), (unsigned)cp);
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
        return mal(d, n, TXT(NO_ESTA_EN_LA_SALDRIA_UN), que, l, texto_de(FUENTES[k].nombre));
    }
    return true;
}

// --- 1. Los textos del programa ------------------------------------------------------------------------------
bool f_textos(char *d, size_t n)
{
    // Antes, que la prueba sabe ver una letra que falta: la alfa griega (U+03B1) no está (no se usa).
    if (tiene(&font_es_14, 0x03B1))
        return mal(d, n, TXT(LA_PRUEBA_NO_SABE_VER_UNA_LETRA));
    if (!tiene(&font_es_14, 'A')) return mal(d, n, TXT(LA_PRUEBA_NO_VE_NI_LA_A));
    for (uint32_t c = 0x20; c < 0x7F; c++)
        if (!en_las_cuatro(c, d, n, TXT(LA_LETRA))) return false;
    for (unsigned i = 0; i < N_SIMBOLOS_USADOS; i++)
        if (!en_las_cuatro(SIMBOLOS_USADOS[i], d, n, TXT(EL_SIMBOLO))) return false;
    snprintf(d, n, TXT(ASCII_Y_SIMBOLOS_DE_LOS_TEXTOS_N),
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
        if (!en_las_cuatro(cp, d, n, TXT(LO_QUE_ESCRIBE_EL_TECLADO))) return false;
        k++;
    }
    if (k < 15) return mal(d, n, TXT(EL_TECLADO_SOLO_COMPONE_LETRAS), k);
    snprintf(d, n, TXT(LETRAS_COMPUESTAS_N_N_A_E_I_O_U), k);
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
            snprintf(r.primero, sizeof(r.primero), TXT(EN), l, donde, nombre_fuente(f));
        } else {
            snprintf(r.primero, sizeof(r.primero),
                     TXT(UNA_LETRA_QUE_NO_ES_DE_LOS), donde);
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
    recorrer(lv_layer_top(), TXT(CAPA_DE_ENCIMA_AVISOS_TECLADO_EN), r, 0);
    if (pantallas < 30) return mal(d, n, TXT(SOLO_HAY_PANTALLAS_CREADAS), pantallas);
    if (r.fallos) return mal(d, n, TXT(LETRAS_SIN_DIBUJO_LA_PRIMERA), (unsigned long)r.fallos, r.primero);
    snprintf(d, n, TXT(PANTALLAS_OBJETOS_Y_LETRAS_TODAS), pantallas, (unsigned long)r.objetos,
             (unsigned long)r.letras);
    return true;
}
}   // namespace

const Prueba PRUEBAS_FUENTES[] = {
    {TX_LETRAS_LOS_TEXTOS_DEL_PROGRAMA, 0, f_textos},
    {TX_LETRAS_LO_QUE_ESCRIBE_EL_TECLADO, 0, f_teclado},
    {TX_LETRAS_TODAS_LAS_PANTALLAS_UNA_A, 0, f_pantallas},
};
const size_t N_PRUEBAS_FUENTES = sizeof(PRUEBAS_FUENTES) / sizeof(PRUEBAS_FUENTES[0]);
