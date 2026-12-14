// ui_teclado_pantalla.cpp — Teclado en pantalla (sustituye al
// botón «Ñ á» y a su panel). Es el teclado estándar de LVGL (lv_keyboard, como el de Meshtastic en el T-Deck) con
// los colores del tema y cuatro capas: minúsculas, mayúsculas, números y símbolos, y «ñá».
//   - Se abre con el icono de teclado a la derecha de cada campo (crear_campo → tp_preparar_campo). Ocupa la mitad
//     de abajo de la pantalla y el campo sube para verse; si es de varias líneas y no cabe, se encoge mientras
//     tanto. Al cerrarlo, todo vuelve a como estaba.
//   - Cada tecla llega al campo igual que la del teclado físico: LV_EVENT_KEY con el carácter UTF-8 empaquetado
//     (utf8_empaquetar_lvgl), después de reparar el texto si no fuese UTF-8 válido (entrada_texto_seguro). Así
//     Intro, el límite de letras y los atajos (calculadora) hacen lo mismo con los dos teclados, y Retroceso borra
//     el carácter entero. El foco no sale del campo: el teclado físico sigue funcionando a la vez.
//   - Todas las teclas actúan al SOLTAR el dedo (CLICK_TRIG): deslizar hacia abajo para cerrarlo no escribe nada.
//   - En los campos de contraseña, sin «burbuja» (la tecla pulsada no se amplía: no se ve lo que escribes).
//   - Se cierra, sin perder lo escrito, con su X, Alt+C, Atrás, deslizando el dedo hacia abajo sobre él o tocando
//     fuera de él (tocar el propio campo solo mueve el cursor). Si el foco pasa a otro campo, el teclado lo sigue.
// Sin Arduino más que millis(): se prueba también en la Raspberry Pi con LVGL de verdad
// (pruebas/prueba_teclado_pantalla.sh).
#include <Arduino.h>
#include <lvgl.h>
#include <string.h>
#include "entrada.h"
#include "textos.h"
#include "ui_interno.h"
#include "utf8.h"

namespace {

enum AccTp : uint8_t {
    TA_ESCRIBIR, TA_BORRAR, TA_INTRO, TA_ACEPTAR, TA_CERRAR, TA_IZQ, TA_DER,
    TA_A_MIN, TA_A_MAY, TA_A_SIM, TA_A_ENE, TA_BLOQ,
};

// Las cuatro capas, en el formato de LVGL ("\n" separa las filas; "" al final). La tecla
// «ñá» (para ir a la capa nueva) va en la fila de abajo, junto a la X.
const char *MAPA_MIN[] = {
    "1#", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", LV_SYMBOL_BACKSPACE, "\n",
    NO_T("ABC"), "a", "s", "d", "f", "g", "h", "j", "k", "l", "ñ", LV_SYMBOL_NEW_LINE, "\n",
    "_", "-", "z", "x", "c", "v", "b", "n", "m", ".", ",", ":", "\n",
    LV_SYMBOL_CLOSE, NO_T("ñá"), LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
const char *MAPA_MAY[] = {
    "1#", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", LV_SYMBOL_BACKSPACE, "\n",
    "abc", "A", "S", "D", "F", "G", "H", "J", "K", "L", "Ñ", LV_SYMBOL_NEW_LINE, "\n",
    "_", "-", "Z", "X", "C", "V", "B", "N", "M", ".", ",", ":", "\n",
    LV_SYMBOL_CLOSE, NO_T("ñá"), LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
const char *MAPA_SIM[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
    "abc", "+", "&", "/", "*", "=", "%", "!", "?", "#", "<", ">", "\n",
    "\\", "@", "$", "(", ")", "{", "}", "[", "]", ";", "\"", "'", "\n",
    LV_SYMBOL_CLOSE, NO_T("ñá"), LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
const char *MAPA_ENE[] = {
    "á", "é", "í", "ó", "ú", "ü", LV_SYMBOL_BACKSPACE, "\n",
    "Á", "É", "Í", "Ó", "Ú", "Ü", LV_SYMBOL_NEW_LINE, "\n",
    "abc", "ñ", "Ñ", "¿", "¡", "€", "°", "?", "\n",   // "?": poner_tecla_bloq() pone «Bloq Mayús» · «Caps Lock»
    LV_SYMBOL_CLOSE, "1#", LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
const char **const MAPAS[TP_CAPAS] = {MAPA_MIN, MAPA_MAY, MAPA_SIM, MAPA_ENE};
const lv_keyboard_mode_t MODO[TP_CAPAS] = {LV_KEYBOARD_MODE_TEXT_LOWER, LV_KEYBOARD_MODE_TEXT_UPPER,
                                           LV_KEYBOARD_MODE_SPECIAL, LV_KEYBOARD_MODE_USER_1};
const size_t MAX_TECLAS = 48;
lv_btnmatrix_ctrl_t s_ctrl[TP_CAPAS][MAX_TECLAS];

lv_obj_t *s_kb = nullptr;
lv_obj_t *s_destino = nullptr;   // el campo en el que se escribe (nullptr = cerrado)
uint8_t s_capa = TP_MIN;
uint32_t s_abierto_ms = 0;
bool s_mayus_visto = false;
// Lo cambiado para que el campo se vea por encima del teclado (se deshace al cerrar).
lv_obj_t *s_sc = nullptr;    // el contenedor con scroll que se desplazó
lv_coord_t s_sc_pad = 0, s_sc_y = 0;
lv_obj_t *s_enc = nullptr;   // campo de varias líneas encogido
lv_coord_t s_enc_alto = 0;

// La tecla Bloq Mayús va justo detrás de «°» en la capa «ñá». Su texto es del idioma («Bloq Mayús» · «Caps Lock»):
// se pone al crear el teclado y, al cambiar de idioma, en tp_idioma().
void poner_tecla_bloq()
{
    for (size_t i = 0; MAPA_ENE[i][0]; i++)
        if (!strcmp(MAPA_ENE[i], "°")) {
            MAPA_ENE[i + 1] = TXT(BLOQ_MAYUS);
            return;
        }
}

AccTp accion_de(const char *t)
{
    if (!strcmp(t, LV_SYMBOL_BACKSPACE)) return TA_BORRAR;
    if (!strcmp(t, LV_SYMBOL_NEW_LINE)) return TA_INTRO;
    if (!strcmp(t, LV_SYMBOL_OK)) return TA_ACEPTAR;
    if (!strcmp(t, LV_SYMBOL_CLOSE)) return TA_CERRAR;
    if (!strcmp(t, LV_SYMBOL_LEFT)) return TA_IZQ;
    if (!strcmp(t, LV_SYMBOL_RIGHT)) return TA_DER;
    if (!strcmp(t, "abc")) return TA_A_MIN;
    if (!strcmp(t, NO_T("ABC"))) return TA_A_MAY;
    if (!strcmp(t, "1#")) return TA_A_SIM;
    if (!strcmp(t, NO_T("ñá"))) return TA_A_ENE;
    if (!strcmp(t, TXT(BLOQ_MAYUS))) return TA_BLOQ;
    return TA_ESCRIBIR;
}

// Anchos relativos dentro de cada fila (LVGL: 1 a 15). Las letras, todas iguales y lo más anchas posible: en las
// filas de 12 teclas, unos 23 píxeles; en la capa «ñá», unos 40.
uint8_t ancho_de(const char *t, AccTp a)
{
    switch (a) {
    case TA_ESCRIBIR: return strcmp(t, " ") ? 4 : 14;
    case TA_BLOQ: return 12;
    case TA_CERRAR: case TA_IZQ: case TA_DER: return 4;
    case TA_ACEPTAR: return 6;
    default: return 6;   // 1#, ABC, abc, ñá, borrar e Intro
    }
}

void construir_ctrl(uint8_t c)
{
    size_t k = 0;
    for (const char **m = MAPAS[c]; (*m)[0] && k < MAX_TECLAS; m++) {
        if (!strcmp(*m, "\n")) continue;
        AccTp a = accion_de(*m);
        lv_btnmatrix_ctrl_t f = ancho_de(*m, a) | LV_BTNMATRIX_CTRL_CLICK_TRIG;
        if (a != TA_BORRAR && a != TA_IZQ && a != TA_DER) f |= LV_BTNMATRIX_CTRL_NO_REPEAT;   // (mantener ⌫ < > repite)
        if (a == TA_ESCRIBIR && strcmp(*m, " ")) f |= LV_BTNMATRIX_CTRL_POPOVER;            // la «burbuja»
        if (a != TA_ESCRIBIR) f |= LV_BTNMATRIX_CTRL_CHECKED;                                // otro color
        s_ctrl[c][k++] = f;
    }
}

void poner_capa(uint8_t c)
{
    if (c >= TP_CAPAS) return;
    s_capa = c;
    lv_keyboard_set_mode(s_kb, MODO[c]);
}

bool mayus_fija() { return entrada_estado_mod(MOD_MAYUS) == MOD_FIJO; }

// Colores especiales y letra de cada tecla (justo antes de dibujarla).
void dibujar_cb(lv_event_t *e)
{
    lv_obj_draw_part_dsc_t *d = lv_event_get_draw_part_dsc(e);
    if (!d || d->class_p != &lv_btnmatrix_class || d->type != LV_BTNMATRIX_DRAW_PART_BTN) return;
    const char *t = lv_btnmatrix_get_btn_text(s_kb, (uint16_t)d->id);
    if (!t || !d->label_dsc || !d->rect_dsc) return;
    bool pulsada = lv_btnmatrix_get_selected_btn(s_kb) == d->id && lv_obj_has_state(s_kb, LV_STATE_PRESSED);
    bool burbuja = pulsada && lv_btnmatrix_has_btn_ctrl(s_kb, (uint16_t)d->id, LV_BTNMATRIX_CTRL_POPOVER);
    d->label_dsc->font = tp_fuente_tecla(t, burbuja, d->draw_area ? lv_area_get_width(d->draw_area) : 0);
    if (pulsada) return;   // pulsada: turquesa (el estilo)
    switch (accion_de(t)) {
    case TA_ACEPTAR:
        d->rect_dsc->bg_color = C_TURQUESA;
        d->label_dsc->color = C_FONDO;
        break;
    case TA_A_ENE:
        d->label_dsc->color = C_AMBAR;
        break;
    case TA_BLOQ:
        if (mayus_fija()) {
            d->rect_dsc->bg_color = C_AMBAR;
            d->label_dsc->color = C_FONDO;
        } else {
            d->label_dsc->color = C_AMBAR;
        }
        break;
    default: break;
    }
}

void tecla_cb(lv_event_t *e)
{
    const uint32_t *id = (const uint32_t *)lv_event_get_param(e);
    if (id) tp_pulsar((uint16_t)*id);
}

// El primer antecesor con scroll vertical (el cuerpo de la pantalla), sin llegar a la pantalla.
lv_obj_t *contenedor_con_scroll(lv_obj_t *o)
{
    for (lv_obj_t *p = lv_obj_get_parent(o); p && lv_obj_get_parent(p); p = lv_obj_get_parent(p))
        if (lv_obj_has_flag(p, LV_OBJ_FLAG_SCROLLABLE) && (lv_obj_get_scroll_dir(p) & LV_DIR_VER)) return p;
    return nullptr;
}

// Que el campo (con su fila: el ojo y el icono) quede entero entre lo alto del contenedor y el teclado.
void subir_campo(lv_obj_t *ta)
{
    lv_obj_t *sc = contenedor_con_scroll(ta);
    if (!sc) return;
    s_sc = sc;
    s_sc_pad = lv_obj_get_style_pad_bottom(sc, LV_PART_MAIN);
    s_sc_y = lv_obj_get_scroll_y(sc);
    lv_obj_set_style_pad_bottom(sc, s_sc_pad + TP_ALTO, 0);   // sitio para subir también el último campo
    lv_obj_update_layout(sc);
    lv_area_t vis, a;
    lv_obj_get_coords(sc, &vis);
    lv_obj_t *fila = lv_obj_get_parent(ta);
    lv_obj_get_coords(fila, &a);
    const lv_coord_t tope = TP_ARRIBA - 2, arriba = vis.y1 + 2;
    lv_coord_t hueco = tope - arriba;
    if (lv_area_get_height(&a) > hueco && !lv_textarea_get_one_line(ta)) {
        // Varias líneas (una nota): se encoge mientras el teclado está abierto, para que se vea el cursor.
        lv_coord_t alto = lv_obj_get_height(ta) - (lv_area_get_height(&a) - hueco);
        if (alto < 40) alto = 40;
        s_enc = ta;
        s_enc_alto = lv_obj_get_style_height(ta, LV_PART_MAIN);
        lv_obj_set_height(ta, alto);
        lv_obj_update_layout(sc);
        lv_textarea_set_cursor_pos(ta, lv_textarea_get_cursor_pos(ta));   // (desplaza el texto hasta el cursor)
        lv_obj_get_coords(fila, &a);
    }
    lv_coord_t dy = 0;
    if (a.y2 > tope) dy = a.y2 - tope;
    if (a.y1 - dy < arriba) dy = a.y1 - arriba;
    if (dy) lv_obj_scroll_to_y(sc, lv_obj_get_scroll_y(sc) + dy, LV_ANIM_OFF);
}

void bajar_campo()
{
    if (s_enc) {
        lv_obj_set_height(s_enc, s_enc_alto);
        s_enc = nullptr;
    }
    if (s_sc) {
        lv_obj_set_style_pad_bottom(s_sc, s_sc_pad, 0);
        lv_obj_update_layout(s_sc);
        // Exactamente donde estaba, con lv_obj_scroll_by() y no con lv_obj_scroll_to_y(): esta no pasa del final,
        // y el cuerpo puede estar desplazado más allá de él (p. ej. tras borrarse un mensaje largo de abajo). Así lo
        // que se veía vuelve a su sitio (fallo de «Probarlo todo» en la v0.7.3, «Contraseña (editar)»).
        lv_obj_scroll_by(s_sc, 0, lv_obj_get_scroll_y(s_sc) - s_sc_y, LV_ANIM_OFF);
        s_sc = nullptr;
    }
}

// Un campo que se borra (la pantalla se rehace o se borra): si era el del teclado, se olvida todo SIN tocar nada
// (sus antecesores también se están borrando).
void campo_borrado_cb(lv_event_t *e)
{
    if (lv_event_get_target(e) != s_destino) return;
    s_destino = nullptr;
    s_sc = nullptr;
    s_enc = nullptr;
    if (s_kb) lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    entrada_set_zona_teclado(0);
}

void icono_cb(lv_event_t *e)
{
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_user_data(e);
    if (!ta) return;
    if (s_destino == ta) {   // otra vez el mismo icono: se cierra
        tp_cerrar();
        return;
    }
    if (lv_obj_get_group(ta)) lv_group_focus_obj(ta);   // el teclado físico sigue escribiendo en este campo
    tp_abrir(ta);
}

}  // namespace

// ============================================================================================================
const lv_font_t *tp_fuente_tecla(const char *t, bool burbuja, lv_coord_t ancho)
{
    switch (accion_de(t)) {
    case TA_ESCRIBIR:
        if (burbuja) {   // en la burbuja, más grande… si cabe en la tecla (la W, por ejemplo, no: se cortaría)
            lv_point_t tam;
            lv_txt_get_size(&tam, t, &font_es_22, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
            if (tam.x <= ancho) return &font_es_22;
        }
        return &font_es_18;
    case TA_A_MIN: case TA_A_MAY: case TA_A_SIM: case TA_BLOQ: return &font_es_14;   // «ABC», «Bloq Mayús»…
    default: return &font_es_18;   // «ñá» y los símbolos (⌫ ↵ ✓ X < >)
    }
}

// Al cambiar de idioma (ui.cpp, al rehacer las pantallas): el teclado no se rehace, solo la tecla Bloq Mayús de la
// capa «ñá» («Bloq Mayús» · «Caps Lock») y los anchos de esa capa.
void tp_idioma()
{
    poner_tecla_bloq();
    construir_ctrl(TP_ENE);
    if (s_kb) lv_keyboard_set_map(s_kb, MODO[TP_ENE], MAPAS[TP_ENE], s_ctrl[TP_ENE]);
}

void tp_crear()
{
    poner_tecla_bloq();   // antes de los anchos: la tecla Bloq Mayús es ancha
    for (uint8_t c = 0; c < TP_CAPAS; c++) construir_ctrl(c);
    s_kb = lv_keyboard_create(lv_layer_top());
    lv_obj_remove_event_cb(s_kb, lv_keyboard_def_event_cb);   // las teclas las atiende tp_pulsar
    lv_obj_remove_style_all(s_kb);                             // solo los colores del tema de la Bóveda
    lv_obj_set_size(s_kb, 320, TP_ALTO);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(s_kb, C_TARJETA, 0);
    lv_obj_set_style_bg_opa(s_kb, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(s_kb, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(s_kb, 2, 0);
    lv_obj_set_style_border_color(s_kb, C_TURQUESA, 0);
    lv_obj_set_style_pad_all(s_kb, 2, 0);
    lv_obj_set_style_pad_row(s_kb, 2, 0);
    lv_obj_set_style_pad_column(s_kb, 2, 0);
    // Las teclas: tarjeta clara con letra blanca; las de acción, oscuras con letra turquesa; pulsada, turquesa.
    lv_obj_set_style_bg_opa(s_kb, LV_OPA_COVER, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(s_kb, C_TARJETA_F, LV_PART_ITEMS);
    lv_obj_set_style_text_color(s_kb, C_TEXTO, LV_PART_ITEMS);
    lv_obj_set_style_text_font(s_kb, &font_es_18, LV_PART_ITEMS);
    lv_obj_set_style_radius(s_kb, 5, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(s_kb, C_FONDO, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(s_kb, C_TURQUESA, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(s_kb, C_TURQUESA, LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_text_color(s_kb, C_FONDO, LV_PART_ITEMS | LV_STATE_PRESSED);
    for (uint8_t c = 0; c < TP_CAPAS; c++) lv_keyboard_set_map(s_kb, MODO[c], MAPAS[c], s_ctrl[c]);
    lv_keyboard_set_popovers(s_kb, true);
    poner_capa(TP_MIN);
    lv_obj_add_event_cb(s_kb, tecla_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_add_event_cb(s_kb, dibujar_cb, LV_EVENT_DRAW_PART_BEGIN, nullptr);
    lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_CLICK_FOCUSABLE);   // el foco se queda en el campo
    lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_background(s_kb);   // por debajo de los avisos de la capa de encima (alarma, Mayús…)
}

// Con la contraseña a la vista (varias líneas), Intro no hace un salto de línea: acepta, como en una línea.
// Se atiende antes que LVGL (PREPROCESS) y se para ahí; y una contraseña nunca lleva saltos de línea.
static void pwd_intro_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    if (lv_event_get_key(e) != LV_KEY_ENTER || lv_textarea_get_one_line(ta)) return;
    lv_event_stop_processing(e);
    if (!lv_obj_has_flag(ta, FLAG_SOLO_LEER)) lv_event_send(ta, LV_EVENT_READY, nullptr);
}

static void pwd_insertar_cb(lv_event_t *e)
{
    const char *t = (const char *)lv_event_get_param(e);
    if (t && (strchr(t, '\n') || strchr(t, '\r'))) lv_textarea_set_insert_replace(lv_event_get_target(e), "");
}

// Oculta: una línea con puntos. A la vista: en varias líneas, para leerla entera sin moverse por ella.
void tp_ver_campo(lv_obj_t *ta, bool ver)
{
    lv_textarea_set_password_mode(ta, !ver);
    lv_textarea_set_one_line(ta, !ver);
    if (ver) lv_obj_set_height(ta, LV_SIZE_CONTENT);
}

void tp_preparar_campo(lv_obj_t *fila, lv_obj_t *ta, bool contrasena)
{
    lv_obj_add_flag(ta, FLAG_CAMPO);
    if (contrasena) {
        lv_obj_add_flag(ta, FLAG_CONTRASENA);
        lv_obj_add_event_cb(ta, pwd_insertar_cb, LV_EVENT_INSERT, nullptr);
        lv_obj_add_event_cb(ta, pwd_intro_cb, (lv_event_code_t)(LV_EVENT_KEY | LV_EVENT_PREPROCESS), nullptr);
    }
    lv_obj_add_event_cb(ta, campo_borrado_cb, LV_EVENT_DELETE, nullptr);
    if (!ajustes_acc().teclado_pantalla) return;
    // El icono: pequeño, a la derecha. No está en el grupo de foco (W/S no se paran en él) ni coge el foco al
    // tocarlo: es para el dedo y la flechita de la bola.
    lv_obj_t *b = lv_btn_create(fila);
    lv_obj_set_size(b, 38, 40);
    lv_obj_add_style(b, &st_tarjeta, 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_pad_all(b, 0, 0);
    lv_obj_set_style_bg_color(b, C_TARJETA_F, 0);
    lv_obj_set_style_text_color(b, C_TURQUESA, 0);
    lv_obj_set_style_bg_color(b, C_TURQUESA, LV_STATE_PRESSED);
    lv_obj_set_style_text_color(b, C_FONDO, LV_STATE_PRESSED);
    lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_add_flag(b, FLAG_ICONO_TP);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, &font_es_18, 0);
    lv_label_set_text(l, LV_SYMBOL_KEYBOARD);
    lv_obj_center(l);
    lv_obj_add_event_cb(b, icono_cb, LV_EVENT_CLICKED, ta);
}

lv_obj_t *tp_icono_de(lv_obj_t *ta)
{
    lv_obj_t *fila = ta ? lv_obj_get_parent(ta) : nullptr;
    if (!fila) return nullptr;
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(fila); i++) {
        lv_obj_t *h = lv_obj_get_child(fila, (int32_t)i);
        if (lv_obj_has_flag(h, FLAG_ICONO_TP) && lv_obj_get_event_user_data(h, icono_cb) == ta) return h;
    }
    return nullptr;
}

void tp_abrir(lv_obj_t *ta)
{
    if (!s_kb || !ta || ta == s_destino) return;
    bool estaba = s_destino != nullptr;
    if (estaba) bajar_campo();   // pasa a otro campo: lo del anterior, como estaba
    s_destino = ta;
    lv_keyboard_set_popovers(s_kb, !lv_obj_has_flag(ta, FLAG_CONTRASENA));
    s_mayus_visto = mayus_fija();
    if (!estaba) poner_capa(s_mayus_visto ? TP_MAY : TP_MIN);   // (de un campo a otro se queda la capa)
    lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    entrada_set_zona_teclado(TP_ARRIBA);
    s_abierto_ms = millis();
    subir_campo(ta);
}

void tp_cerrar()
{
    if (!s_kb) return;
    bajar_campo();
    s_destino = nullptr;
    if (!lv_obj_has_flag(s_kb, LV_OBJ_FLAG_HIDDEN)) lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    entrada_set_zona_teclado(0);
}

bool tp_abierto() { return s_destino != nullptr; }
lv_obj_t *tp_destino() { return s_destino; }
lv_obj_t *tp_teclado() { return s_kb; }
uint8_t tp_capa() { return s_capa; }
void tp_poner_capa(uint8_t capa)
{
    if (s_kb) poner_capa(capa);
}

bool tp_pulsar(uint16_t id)
{
    if (!s_kb) return false;
    const char *t = lv_btnmatrix_get_btn_text(s_kb, id);
    if (!t) return false;
    AccTp a = accion_de(t);
    bool fija = mayus_fija();
    switch (a) {
    case TA_A_MIN:
        // Desde mayúsculas, «abc» = minúsculas (y quita el Bloq Mayús); desde 1# o «ñá», vuelve a las letras.
        if (s_capa == TP_MAY) {
            if (fija) entrada_set_estado_mod(MOD_MAYUS, MOD_LIBRE);
            poner_capa(TP_MIN);
        } else {
            poner_capa(fija ? TP_MAY : TP_MIN);
        }
        s_mayus_visto = mayus_fija();
        return true;
    case TA_A_MAY: poner_capa(TP_MAY); return true;
    case TA_A_SIM: poner_capa(TP_SIM); return true;
    case TA_A_ENE: poner_capa(TP_ENE); return true;
    case TA_BLOQ:
        // El mismo Bloq Mayús que el del teclado físico (doble toque de Mayús): se ve arriba a la derecha.
        entrada_set_estado_mod(MOD_MAYUS, fija ? MOD_LIBRE : MOD_FIJO);
        s_mayus_visto = !fija;
        lv_obj_invalidate(s_kb);
        return true;
    case TA_CERRAR: tp_cerrar(); return true;
    default: break;
    }
    lv_obj_t *ta = s_destino;
    if (!ta) return false;
    uint32_t k = 0;
    switch (a) {
    case TA_BORRAR: k = LV_KEY_BACKSPACE; break;   // (con el campo vacío no hace nada: no es «Atrás»)
    case TA_IZQ: k = LV_KEY_LEFT; break;
    case TA_DER: k = LV_KEY_RIGHT; break;
    case TA_INTRO: k = LV_KEY_ENTER; break;        // una línea: aceptar y pasar al siguiente; varias: salto
    case TA_ACEPTAR:
        // En una nota, ✓ = ya está (Intro es el salto de línea). Una contraseña a la vista (varias líneas) acepta.
        if (!lv_textarea_get_one_line(ta) && !lv_obj_has_flag(ta, FLAG_CONTRASENA)) {
            tp_cerrar();
            return true;
        }
        k = LV_KEY_ENTER;
        break;
    case TA_ESCRIBIR: {
        uint32_t i = 0;
        k = utf8_empaquetar_lvgl(_lv_txt_encoded_next(t, &i));
        break;
    }
    default: break;
    }
    if (!k) return false;
    entrada_texto_seguro(ta);
    lv_event_send(ta, LV_EVENT_KEY, &k);   // (puede cambiar de pantalla: entonces el teclado ya se ha cerrado)
    return true;
}

void tp_sincronizar_mayus()
{
    bool fija = mayus_fija();
    if (fija == s_mayus_visto) return;
    s_mayus_visto = fija;
    if (!s_destino) return;
    if (fija && s_capa == TP_MIN) poner_capa(TP_MAY);
    else if (!fija && s_capa == TP_MAY) poner_capa(TP_MIN);
    lv_obj_invalidate(s_kb);   // (la tecla Bloq Mayús cambia de color)
}

bool tp_toque_cierra(lv_point_t p)
{
    if (!s_destino || p.y >= TP_ARRIBA) return false;   // sobre el teclado: es una tecla
    lv_obj_t *o = lv_indev_search_obj(lv_layer_top(), &p);
    if (o && o != lv_layer_top() && o != s_kb) return false;   // un aviso o Mayús/Alt/Sym de la capa de encima
    o = lv_indev_search_obj(lv_obj_get_screen(s_destino), &p);
    for (lv_obj_t *q = o; q; q = lv_obj_get_parent(q)) {
        if (q == s_destino) return false;                     // el propio campo: solo mueve el cursor
        if (lv_obj_has_flag(q, FLAG_ICONO_TP)) return false;   // un icono de teclado: él decide
    }
    return true;
}

void tp_loop(lv_obj_t *foco)
{
    if (!s_kb) return;
    if (!s_destino) {
        s_mayus_visto = mayus_fija();
        return;
    }
    if (foco != s_destino) {
        // El foco pasó a otro campo (Intro, ✓, W/S…): el teclado lo sigue. A otra cosa: se cierra.
        if (foco && lv_obj_has_flag(foco, FLAG_CAMPO) && ajustes_acc().teclado_pantalla) tp_abrir(foco);
        else tp_cerrar();
        return;
    }
    tp_sincronizar_mayus();
    lv_point_t p;
    uint32_t ms = 0;
    // (Solo los toques que empezaron DESPUÉS de abrirlo: el del icono que lo abrió no cuenta.)
    if (entrada_tomar_toque(&p, &ms) && (int32_t)(ms - s_abierto_ms) > 0 && tp_toque_cierra(p)) tp_cerrar();
}

bool tp_atender(uint8_t accion)
{
    if (!s_destino || accion == ACC_NINGUNA) return false;
    tp_cerrar();
    return accion != ACC_INICIO;
}
