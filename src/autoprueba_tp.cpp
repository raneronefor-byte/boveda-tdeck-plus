// autoprueba_tp.cpp — Pruebas del teclado en pantalla: que cada
// tecla escriba el carácter correcto (también ñ y tildes), que Retroceso borre el carácter entero, las capas, Intro,
// ✓ y cerrar sin perder lo escrito, sin «burbuja» en las contraseñas, y que funcione en TODOS los campos del
// programa (cada uno con su icono, y al abrir el teclado sube por encima de él y al cerrarlo todo vuelve a su sitio).
// Se escribe en campos de PRUEBA, en una pantalla de prueba que no se ve y se borra al terminar: los campos de verdad
// solo se abren y se cierran, sin tocar lo que tienen escrito.
// Se ejecutan en Diagnóstico (y «Probarlo todo») y también en la Raspberry Pi, con LVGL de verdad
// (pruebas/prueba_teclado_pantalla.sh).
#include <lvgl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "autoprueba.h"
#include "entrada.h"
#include "ui_interno.h"
#include "utf8.h"

namespace {

bool mal(char *d, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d, n, fmt, ap);
    va_end(ap);
    return false;
}

// --- La pantalla de prueba (no se muestra): un cuerpo con scroll como el de las pantallas de verdad, un hueco
// alto arriba (así los campos quedan donde los taparía el teclado) y tres campos hechos con crear_campo.
struct Banco {
    lv_obj_t *scr = nullptr, *c = nullptr, *hueco = nullptr, *una = nullptr, *pwd = nullptr, *varias = nullptr;
    lv_group_t *g = nullptr;
};

bool banco_crear(Banco &b)
{
    tp_cerrar();
    b.scr = lv_obj_create(nullptr);
    b.g = lv_group_create();
    b.c = lv_obj_create(b.scr);
    lv_obj_remove_style_all(b.c);
    lv_obj_set_size(b.c, 320, 200);
    lv_obj_set_pos(b.c, 0, 40);
    lv_obj_set_flex_flow(b.c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(b.c, 10, 0);
    lv_obj_set_style_pad_top(b.c, 6, 0);
    lv_obj_set_style_pad_bottom(b.c, 12, 0);
    lv_obj_set_style_pad_row(b.c, 6, 0);
    lv_obj_set_scroll_dir(b.c, LV_DIR_VER);
    b.hueco = lv_obj_create(b.c);
    lv_obj_remove_style_all(b.hueco);
    lv_obj_set_size(b.hueco, LV_PCT(100), 120);
    b.una = crear_campo(b.c, b.g, false, "Prueba", 0);
    b.pwd = crear_campo(b.c, b.g, true, "Contraseña de prueba", 0);
    b.varias = crear_campo(b.c, b.g, false, "Nota de prueba", 0, 112);
    lv_obj_update_layout(b.scr);
    return b.una && b.pwd && b.varias && tp_teclado();
}

void banco_borrar(Banco &b)
{
    tp_cerrar();
    if (b.una) borrar_campo(b.una);
    if (b.pwd) borrar_campo(b.pwd);
    if (b.varias) borrar_campo(b.varias);
    if (b.g) lv_group_del(b.g);   // primero el grupo (sus objetos aún existen), luego la pantalla
    if (b.scr) lv_obj_del(b.scr);
    b = Banco();
}

uint16_t n_teclas()
{
    lv_obj_t *kb = tp_teclado();
    return kb ? ((lv_btnmatrix_t *)kb)->btn_cnt : 0;
}

const char *texto_tecla(uint16_t id) { return lv_btnmatrix_get_btn_text(tp_teclado(), id); }

// ¿Es una tecla que escribe (no ⌫ ↵ ✓ X < > ni de cambiar de capa)?
bool escribe(const char *t)
{
    static const char *const NO[] = {"1#", "ABC", "abc", "ñá", "Bloq Mayús", LV_SYMBOL_BACKSPACE, LV_SYMBOL_NEW_LINE,
                                     LV_SYMBOL_OK, LV_SYMBOL_CLOSE, LV_SYMBOL_LEFT, LV_SYMBOL_RIGHT};
    for (const char *x : NO)
        if (!strcmp(t, x)) return false;
    return true;
}

// Como tocar la tecla 't' de la capa en la que está el teclado: el mismo evento que manda LVGL al soltar el dedo.
bool tocar(const char *t)
{
    for (uint16_t i = 0; i < n_teclas(); i++) {
        const char *x = texto_tecla(i);
        if (x && !strcmp(x, t)) {
            uint32_t id = i;
            lv_event_send(tp_teclado(), LV_EVENT_VALUE_CHANGED, &id);
            return true;
        }
    }
    return false;
}

// Tocar una tecla de otra capa (y quedarse en ella).
bool tocar_en(uint8_t capa, const char *t)
{
    tp_poner_capa(capa);
    return tocar(t);
}

const char *texto(lv_obj_t *ta) { return lv_textarea_get_text(ta); }

bool capa_tiene(uint8_t capa, const char *t)
{
    tp_poner_capa(capa);
    for (uint16_t i = 0; i < n_teclas(); i++)
        if (!strcmp(texto_tecla(i), t)) return true;
    return false;
}

const char *const NOMBRE_CAPA[TP_CAPAS] = {"minúsculas", "mayúsculas", "1#", "ñá"};

// ============================================================================================================
bool t_forma(char *d, size_t n)
{
    lv_obj_t *kb = tp_teclado();
    if (!kb) return mal(d, n, "no hay teclado en pantalla");
    lv_obj_update_layout(kb);
    lv_area_t a;
    lv_obj_get_coords(kb, &a);
    if (a.x1 != 0 || a.x2 != 319 || a.y1 != TP_ARRIBA || a.y2 != 239)
        return mal(d, n, "no ocupa la mitad de abajo: (%d,%d)-(%d,%d)", a.x1, a.y1, a.x2, a.y2);
    // Las cuatro capas, una a una.
    static const char *const MIN[] = {"1#", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "ABC", "a", "s", "d",
                                      "f", "g", "h", "j", "k", "l", "ñ", "_", "-", "z", "x", "c", "v", "b", "n", "m",
                                      ".", ",", ":", " "};
    static const char *const MAY[] = {"abc", "Q", "P", "A", "L", "Ñ", "Z", "M", "_", "-", ".", ",", ":"};
    static const char *const SIM[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "abc", "+", "&", "/", "*",
                                      "=", "%", "!", "?", "#", "<", ">", "\\", "@", "$", "(", ")", "{", "}", "[",
                                      "]", ";", "\"", "'"};
    static const char *const ENE[] = {"á", "é", "í", "ó", "ú", "ü", "Á", "É", "Í", "Ó", "Ú", "Ü",
                                      "ñ", "Ñ", "¿", "¡", "€", "°", "Bloq Mayús"};
    static const char *const TODAS[] = {LV_SYMBOL_BACKSPACE, LV_SYMBOL_CLOSE, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT,
                                        LV_SYMBOL_OK};
    struct { uint8_t capa; const char *const *t; size_t n; } L[] = {
        {TP_MIN, MIN, sizeof(MIN) / sizeof(MIN[0])}, {TP_MAY, MAY, sizeof(MAY) / sizeof(MAY[0])},
        {TP_SIM, SIM, sizeof(SIM) / sizeof(SIM[0])}, {TP_ENE, ENE, sizeof(ENE) / sizeof(ENE[0])}};
    unsigned total = 0;
    for (auto &l : L) {
        for (size_t i = 0; i < l.n; i++)
            if (!capa_tiene(l.capa, l.t[i])) return mal(d, n, "falta «%s» en la capa %s", l.t[i], NOMBRE_CAPA[l.capa]);
        for (const char *t : TODAS)
            if (!capa_tiene(l.capa, t)) return mal(d, n, "falta una tecla de acción en la capa %s", NOMBRE_CAPA[l.capa]);
        total += n_teclas();
    }
    if (!capa_tiene(TP_MIN, "ñá") || !capa_tiene(TP_MAY, "ñá") || !capa_tiene(TP_SIM, "ñá"))
        return mal(d, n, "falta la tecla «ñá» para ir a las tildes");
    // ↵ en las letras y en «ñá» (en la de números no: así es el teclado de LVGL).
    if (!capa_tiene(TP_MIN, LV_SYMBOL_NEW_LINE) || !capa_tiene(TP_MAY, LV_SYMBOL_NEW_LINE) ||
        !capa_tiene(TP_ENE, LV_SYMBOL_NEW_LINE))
        return mal(d, n, "falta la tecla " LV_SYMBOL_NEW_LINE);
    tp_poner_capa(TP_MIN);
    snprintf(d, n, "la mitad de abajo (320 x %d); 4 capas, %u teclas, todas las que pediste", TP_ALTO, total);
    return true;
}

bool t_escribir(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, "no se pudo preparar la prueba");
    tp_abrir(b.una);
    unsigned k = 0;
    bool ok = true;
    for (uint8_t c = 0; c < TP_CAPAS && ok; c++) {
        tp_poner_capa(c);
        for (uint16_t i = 0; i < n_teclas() && ok; i++) {
            const char *t = texto_tecla(i);
            if (!escribe(t)) continue;
            poner_en_campo(b.una, "");
            uint32_t id = i;
            lv_event_send(tp_teclado(), LV_EVENT_VALUE_CHANGED, &id);
            if (strcmp(texto(b.una), t) || !utf8_valido(texto(b.una))) {
                mal(d, n, "la tecla «%s» (capa %s) escribe «%s»", t, NOMBRE_CAPA[c], texto(b.una));
                ok = false;
            }
            if (tp_capa() != c) {
                mal(d, n, "tras «%s», el teclado cambió de capa", t);
                ok = false;
            }
            k++;
        }
    }
    if (ok && !tp_abierto()) ok = mal(d, n, "escribir cerró el teclado");
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, "%u teclas, cada una escribe lo que enseña (ñ Ñ á é í ó ú ü ¿ ¡ € °, signos y espacio)", k);
    return true;
}

bool t_borrar(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, "no se pudo preparar la prueba");
    tp_abrir(b.una);
    bool ok = false;
    do {
        // «añÁ€¿»: letras de 1, 2, 2, 3 y 2 bytes, de tres capas.
        if (!tocar_en(TP_MIN, "a") || !tocar("ñ") || !tocar_en(TP_ENE, "Á") || !tocar("€") || !tocar("¿")) {
            mal(d, n, "no se encontró una tecla");
            break;
        }
        if (strcmp(texto(b.una), "añÁ€¿")) {
            mal(d, n, "se escribió «%s» en vez de «añÁ€¿»", texto(b.una));
            break;
        }
        static const char *const QUEDA[] = {"añÁ€", "añÁ", "añ", "a", ""};
        bool bien = true;
        for (const char *q : QUEDA) {
            tocar(LV_SYMBOL_BACKSPACE);
            if (strcmp(texto(b.una), q) || !utf8_valido(texto(b.una))) {
                mal(d, n, "Retroceso dejó «%s» (debía quedar «%s»)", texto(b.una), q);
                bien = false;
                break;
            }
        }
        if (!bien) break;
        tocar(LV_SYMBOL_BACKSPACE);   // con el campo vacío: nada (no es «Atrás»)
        if (texto(b.una)[0] || !tp_abierto()) {
            mal(d, n, "Retroceso con el campo vacío hizo algo");
            break;
        }
        // Flechas: «ab», < , ñ → «añb»; > y Retroceso → «añ».
        tocar_en(TP_MIN, "a");
        tocar("b");
        tocar(LV_SYMBOL_LEFT);
        tocar("ñ");
        if (strcmp(texto(b.una), "añb")) {
            mal(d, n, "con < se escribió «%s» en vez de «añb»", texto(b.una));
            break;
        }
        tocar(LV_SYMBOL_RIGHT);
        tocar(LV_SYMBOL_BACKSPACE);
        if (strcmp(texto(b.una), "añ")) {
            mal(d, n, "con > y Retroceso quedó «%s» en vez de «añ»", texto(b.una));
            break;
        }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, "«añÁ€¿» y 5 veces Retroceso: cada vez una letra entera (de 1, 2 o 3 bytes); < y > mueven el "
                   "cursor");
    return true;
}

bool t_capas(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, "no se pudo preparar la prueba");
    EstadoMod antes = entrada_estado_mod(MOD_MAYUS);
    entrada_set_estado_mod(MOD_MAYUS, MOD_LIBRE);
    tp_abrir(b.una);
    bool ok = false;
    do {
        if (tp_capa() != TP_MIN) { mal(d, n, "no empieza en minúsculas"); break; }
        tocar("ABC");
        if (tp_capa() != TP_MAY) { mal(d, n, "ABC no lleva a las mayúsculas"); break; }
        tocar("1#");
        if (tp_capa() != TP_SIM) { mal(d, n, "1# no lleva a los números"); break; }
        tocar("abc");
        if (tp_capa() != TP_MIN) { mal(d, n, "abc no vuelve a las minúsculas"); break; }
        tocar("ñá");
        if (tp_capa() != TP_ENE) { mal(d, n, "ñá no lleva a las tildes"); break; }
        tocar("Bloq Mayús");
        if (entrada_estado_mod(MOD_MAYUS) != MOD_FIJO) { mal(d, n, "Bloq Mayús no fija las mayúsculas"); break; }
        tocar("abc");
        if (tp_capa() != TP_MAY) { mal(d, n, "con Bloq Mayús, abc no vuelve a las mayúsculas"); break; }
        tocar("abc");
        if (tp_capa() != TP_MIN || entrada_estado_mod(MOD_MAYUS) != MOD_LIBRE) {
            mal(d, n, "abc en mayúsculas no quita el Bloq Mayús");
            break;
        }
        // El Bloq Mayús del teclado físico (doble toque de Mayús) también cambia la capa.
        entrada_set_estado_mod(MOD_MAYUS, MOD_FIJO);
        tp_sincronizar_mayus();
        if (tp_capa() != TP_MAY) { mal(d, n, "el Bloq Mayús del teclado físico no pone las mayúsculas"); break; }
        entrada_set_estado_mod(MOD_MAYUS, MOD_LIBRE);
        tp_sincronizar_mayus();
        if (tp_capa() != TP_MIN) { mal(d, n, "al quitarlo, no vuelven las minúsculas"); break; }
        tocar("ABC");
        tocar("Ñ");
        if (strcmp(texto(b.una), "Ñ")) { mal(d, n, "la Ñ de las mayúsculas escribe «%s»", texto(b.una)); break; }
        ok = true;
    } while (false);
    entrada_set_estado_mod(MOD_MAYUS, antes);   // (como estaba)
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, "ABC, 1#, abc y ñá cambian de capa; Bloq Mayús (el de la pantalla y el del teclado físico) "
                   "pone las mayúsculas");
    return true;
}

int s_listos = 0;
void listo_cb(lv_event_t *) { s_listos++; }

bool t_intro(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, "no se pudo preparar la prueba");
    lv_obj_add_event_cb(b.una, listo_cb, LV_EVENT_READY, nullptr);
    s_listos = 0;
    bool ok = false;
    do {
        tp_abrir(b.una);
        tocar_en(TP_MIN, "x");
        tocar(LV_SYMBOL_NEW_LINE);
        if (s_listos != 1 || strcmp(texto(b.una), "x")) { mal(d, n, "Intro en una línea no acepta (como Intro)"); break; }
        tocar(LV_SYMBOL_OK);
        if (s_listos != 2) { mal(d, n, LV_SYMBOL_OK " en una línea no acepta"); break; }
        // Varias líneas: ↵ = salto de línea; ✓ = ya está (se cierra y lo escrito se queda).
        tp_abrir(b.varias);
        if (tp_destino() != b.varias) { mal(d, n, "no pasa al otro campo"); break; }
        tocar_en(TP_MIN, "a");
        tocar(LV_SYMBOL_NEW_LINE);
        tocar("b");
        if (strcmp(texto(b.varias), "a\nb")) { mal(d, n, "en una nota, " LV_SYMBOL_NEW_LINE " no hace un salto de línea"); break; }
        tocar(LV_SYMBOL_OK);
        if (tp_abierto() || strcmp(texto(b.varias), "a\nb")) { mal(d, n, LV_SYMBOL_OK " en una nota no cierra o pierde lo escrito"); break; }
        // La X, Alt+C, Atrás y deslizar hacia abajo lo cierran sin perder nada; la bola, además, va al menú.
        tp_abrir(b.una);
        tocar(LV_SYMBOL_CLOSE);
        if (tp_abierto() || strcmp(texto(b.una), "x")) { mal(d, n, "la X no cierra o pierde lo escrito"); break; }
        struct { uint8_t a; bool atendida; const char *nombre; } A[] = {
            {ACC_SALIR, true, "Alt+C"}, {ACC_ATRAS, true, "Atrás"}, {ACC_BAJAR_TECLADO, true, "deslizar hacia abajo"},
            {ACC_INICIO, false, "la pulsación larga de la bola"}};
        bool bien = true;
        for (auto &x : A) {
            tp_abrir(b.una);
            bool r = tp_atender(x.a);
            if (r != x.atendida || tp_abierto() || strcmp(texto(b.una), "x")) {
                mal(d, n, "%s no lo cierra bien", x.nombre);
                bien = false;
                break;
            }
        }
        if (!bien) break;
        if (tp_atender(ACC_SALIR)) { mal(d, n, "cerrado, se come Alt+C (no saldría de la pantalla)"); break; }
        // Tocar fuera lo cierra; tocar el teclado, el propio campo o su icono, no.
        tp_abrir(b.una);
        lv_area_t ca;
        lv_obj_get_coords(b.una, &ca);
        lv_point_t en_teclado = {160, 200}, en_campo = {(lv_coord_t)((ca.x1 + ca.x2) / 2), (lv_coord_t)((ca.y1 + ca.y2) / 2)};
        lv_point_t fuera = {160, 20};   // (donde va la cabecera)
        if (tp_toque_cierra(en_teclado) || tp_toque_cierra(en_campo)) { mal(d, n, "tocar el teclado o el campo lo cierra"); break; }
        lv_obj_t *ico = tp_icono_de(b.una);
        if (ico) {
            lv_area_t ia;
            lv_obj_get_coords(ico, &ia);
            lv_point_t en_icono = {(lv_coord_t)((ia.x1 + ia.x2) / 2), (lv_coord_t)((ia.y1 + ia.y2) / 2)};
            if (tp_toque_cierra(en_icono)) { mal(d, n, "tocar el icono lo cierra (él decide: abre o cierra)"); break; }
        }
        if (!tp_toque_cierra(fuera)) { mal(d, n, "tocar fuera no lo cierra"); break; }
        tp_cerrar();
        // Un cuerpo desplazado MÁS ALLÁ de su final (como queda tras borrarse un mensaje largo de abajo; así falló
        // «Contraseña (editar)» en la v0.7.3): al cerrar el teclado, todo vuelve exactamente a donde estaba.
        lv_obj_set_height(b.hueco, 500);
        lv_obj_update_layout(b.c);
        lv_obj_scroll_to_y(b.c, LV_COORD_MAX, LV_ANIM_OFF);
        lv_obj_set_height(b.hueco, 120);
        lv_obj_update_layout(b.c);
        lv_coord_t y0 = lv_obj_get_scroll_y(b.c);
        if (lv_obj_get_scroll_bottom(b.c) >= 0) { mal(d, n, "no se pudo desplazar la pantalla de prueba más allá de su final"); break; }
        tp_abrir(b.varias);
        tp_cerrar();
        lv_obj_update_layout(b.c);
        if (lv_obj_get_scroll_y(b.c) != y0) {
            mal(d, n, "con la pantalla desplazada más allá de su final, al cerrar no vuelve a su sitio (%d en vez de %d)",
                lv_obj_get_scroll_y(b.c), y0);
            break;
        }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, LV_SYMBOL_NEW_LINE " y " LV_SYMBOL_OK " aceptan (en una nota, " LV_SYMBOL_NEW_LINE " = salto y " LV_SYMBOL_OK
                   " cierra); la X, Alt+C, Atrás, deslizar hacia abajo y "
                   "tocar fuera lo cierran sin perder lo escrito, y la pantalla vuelve a su sitio (también si estaba "
                   "desplazada más allá de su final)");
    return true;
}

bool burbujas(unsigned *con)
{
    *con = 0;
    for (uint16_t i = 0; i < n_teclas(); i++)
        if (lv_btnmatrix_has_btn_ctrl(tp_teclado(), i, LV_BTNMATRIX_CTRL_POPOVER)) (*con)++;
    return *con > 0;
}

bool t_contrasena(char *d, size_t n)
{
    Banco b;
    if (!banco_crear(b)) return banco_borrar(b), mal(d, n, "no se pudo preparar la prueba");
    bool ok = false;
    unsigned k = 0;
    do {
        tp_abrir(b.pwd);
        for (uint8_t c = 0; c < TP_CAPAS; c++) {
            tp_poner_capa(c);
            if (burbujas(&k)) break;
        }
        if (k) { mal(d, n, "en una contraseña, %u teclas llevan burbuja", k); break; }
        tocar_en(TP_ENE, "ñ");
        if (strcmp(texto(b.pwd), "ñ")) { mal(d, n, "en la contraseña no escribe"); break; }
        tp_abrir(b.una);
        tp_poner_capa(TP_MIN);
        if (!burbujas(&k)) { mal(d, n, "en un campo normal no hay burbuja"); break; }
        if (lv_btnmatrix_has_btn_ctrl(tp_teclado(), 0, LV_BTNMATRIX_CTRL_POPOVER)) { mal(d, n, "1# lleva burbuja"); break; }
        tp_abrir(b.pwd);
        if (burbujas(&k)) { mal(d, n, "al volver a la contraseña vuelve la burbuja"); break; }
        ok = true;
    } while (false);
    banco_borrar(b);
    if (!ok) return false;
    snprintf(d, n, "en las contraseñas, ninguna tecla se amplía (4 capas); en un campo normal sí (las letras)");
    return true;
}

bool t_soltar(char *d, size_t n)
{
    lv_obj_t *kb = tp_teclado();
    if (!kb) return mal(d, n, "no hay teclado");
    unsigned k = 0;
    for (uint8_t c = 0; c < TP_CAPAS; c++) {
        tp_poner_capa(c);
        for (uint16_t i = 0; i < n_teclas(); i++) {
            const char *t = texto_tecla(i);
            if (!lv_btnmatrix_has_btn_ctrl(kb, i, LV_BTNMATRIX_CTRL_CLICK_TRIG))
                return mal(d, n, "«%s» actúa al tocar, no al soltar (deslizar escribiría)", t);
            bool repite = !lv_btnmatrix_has_btn_ctrl(kb, i, LV_BTNMATRIX_CTRL_NO_REPEAT);
            bool debe = !strcmp(t, LV_SYMBOL_BACKSPACE) || !strcmp(t, LV_SYMBOL_LEFT) || !strcmp(t, LV_SYMBOL_RIGHT);
            if (repite != debe) return mal(d, n, "«%s» %s al mantenerla", t, repite ? "se repite" : "no se repite");
            k++;
        }
    }
    tp_poner_capa(TP_MIN);
    snprintf(d, n, "%u teclas: todas al soltar el dedo; mantener solo repite " LV_SYMBOL_BACKSPACE " < >", k);
    return true;
}

bool t_letras(char *d, size_t n)
{
    unsigned k = 0;
    lv_obj_t *kb = tp_teclado();
    if (!kb) return mal(d, n, "no hay teclado");
    lv_obj_update_layout(kb);
    for (uint8_t c = 0; c < TP_CAPAS; c++) {
        tp_poner_capa(c);
        for (uint16_t i = 0; i < n_teclas(); i++) {
            const char *t = texto_tecla(i);
            const lv_area_t &ta = ((lv_btnmatrix_t *)kb)->button_areas[i];
            for (int burbuja = 0; burbuja < 2; burbuja++) {
                const lv_font_t *f = tp_fuente_tecla(t, burbuja != 0, lv_area_get_width(&ta));
                lv_point_t tam;
                lv_txt_get_size(&tam, t, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
                if (tam.x > lv_area_get_width(&ta) || (!burbuja && tam.y > lv_area_get_height(&ta)))
                    return mal(d, n, "«%s» (capa %s) no cabe en su tecla: %d x %d en %d x %d", t, NOMBRE_CAPA[c],
                               tam.x, tam.y, lv_area_get_width(&ta), lv_area_get_height(&ta));
                uint32_t j = 0;
                while (t[j]) {
                    uint32_t cp = _lv_txt_encoded_next(t, &j);
                    lv_font_glyph_dsc_t g;
                    if (!lv_font_get_glyph_dsc(f, &g, cp, 0) || (cp != ' ' && (g.box_w == 0 || g.box_h == 0)))
                        return mal(d, n, "«%s» (capa %s): sin dibujo en su letra", t, NOMBRE_CAPA[c]);
                    k++;
                }
            }
        }
    }
    tp_poner_capa(TP_MIN);
    snprintf(d, n, "%u letras y símbolos de las 4 capas (también en la burbuja), todos con dibujo y dentro de su "
                   "tecla", k);
    return true;
}

// --- Todos los campos del programa ------------------------------------------------------------------------
bool oculto(lv_obj_t *o)
{
    for (; o; o = lv_obj_get_parent(o))
        if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return true;
    return false;
}

struct Recuento {
    unsigned campos, ocultos, pantallas, solo_leer;
    char *d;
    size_t n;
    bool ok;
};

lv_obj_t *con_scroll(lv_obj_t *o)
{
    for (lv_obj_t *p = lv_obj_get_parent(o); p && lv_obj_get_parent(p); p = lv_obj_get_parent(p))
        if (lv_obj_has_flag(p, LV_OBJ_FLAG_SCROLLABLE) && (lv_obj_get_scroll_dir(p) & LV_DIR_VER)) return p;
    return nullptr;
}

void probar_campo(lv_obj_t *ta, PantallaId id, Recuento &r)
{
    r.campos++;
    const char *pn = nombre_pantalla(id);
    if (!lv_obj_has_flag(ta, FLAG_CAMPO)) {
        r.ok = mal(r.d, r.n, "«%s»: un campo no está hecho con crear_campo", pn);
        return;
    }
    if (lv_obj_has_flag(ta, FLAG_SOLO_LEER)) {   // (V3: la contraseña pendiente y las antiguas) sin teclado
        if (tp_icono_de(ta)) r.ok = mal(r.d, r.n, "«%s»: un campo de solo lectura con el icono del teclado", pn);
        r.solo_leer++;
        return;
    }
    if (ajustes_acc().teclado_pantalla && !tp_icono_de(ta)) {
        r.ok = mal(r.d, r.n, "«%s»: un campo sin el icono del teclado", pn);
        return;
    }
    if (oculto(ta)) {   // (en un trozo de la pantalla que ahora no se ve: solo el icono)
        r.ocultos++;
        return;
    }
    lv_obj_t *sc = con_scroll(ta);
    lv_coord_t pad = sc ? lv_obj_get_style_pad_bottom(sc, LV_PART_MAIN) : 0, y = sc ? lv_obj_get_scroll_y(sc) : 0;
    lv_coord_t alto = lv_obj_get_style_height(ta, LV_PART_MAIN);
    tp_abrir(ta);
    lv_obj_update_layout(ta);
    lv_area_t a, v = {0, 0, 0, 0};
    lv_obj_get_coords(lv_obj_get_parent(ta), &a);
    if (sc) lv_obj_get_coords(sc, &v);
    bool abierto = tp_destino() == ta && !lv_obj_has_flag(tp_teclado(), LV_OBJ_FLAG_HIDDEN);
    bool burbuja_bien = true;
    if (lv_obj_has_flag(ta, FLAG_CONTRASENA)) {
        for (uint16_t i = 0; i < n_teclas(); i++)
            if (lv_btnmatrix_has_btn_ctrl(tp_teclado(), i, LV_BTNMATRIX_CTRL_POPOVER)) burbuja_bien = false;
    }
    tp_cerrar();
    lv_obj_update_layout(ta);
    if (!abierto) {
        r.ok = mal(r.d, r.n, "«%s»: el teclado no se abre en un campo", pn);
    } else if (!sc) {
        r.ok = mal(r.d, r.n, "«%s»: un campo sin columna con scroll (no puede subir)", pn);
    } else if (a.y2 > TP_ARRIBA || a.y1 < v.y1) {
        r.ok = mal(r.d, r.n, "«%s»: el campo queda en y %d-%d (debe verse entre %d y %d)", pn, a.y1, a.y2, v.y1, TP_ARRIBA);
    } else if (!burbuja_bien) {
        r.ok = mal(r.d, r.n, "«%s»: una contraseña con burbuja", pn);
    } else if (lv_obj_get_style_pad_bottom(sc, LV_PART_MAIN) != pad || lv_obj_get_scroll_y(sc) != y ||
               lv_obj_get_style_height(ta, LV_PART_MAIN) != alto || tp_abierto()) {
        r.ok = mal(r.d, r.n, "«%s»: al cerrarlo, la pantalla no vuelve a como estaba", pn);
    }
}

void recorrer(lv_obj_t *o, PantallaId id, Recuento &r)
{
    if (!r.ok) return;
    if (lv_obj_check_type(o, &lv_textarea_class)) {
        probar_campo(o, id, r);
        return;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(o) && r.ok; i++) recorrer(lv_obj_get_child(o, (int32_t)i), id, r);
}

bool t_todos(char *d, size_t n)
{
    tp_cerrar();
    Recuento r = {0, 0, 0, 0, d, n, true};
    for (int i = 0; i < P_N && r.ok; i++) {
        lv_obj_t *scr = pantalla((PantallaId)i).scr;
        if (!scr) continue;
        unsigned antes = r.campos;
        recorrer(scr, (PantallaId)i, r);
        if (r.campos > antes) r.pantallas++;
    }
    tp_cerrar();
    if (!r.ok) return false;
    if (r.campos < 3) return mal(d, n, "solo se encontraron %u campos", r.campos);
    snprintf(d, n, "%u campos en %u pantallas: %s; en %u, el teclado se abre, el campo sube y vuelve al cerrar (%u "
                   "ocultos, %u de solo lectura)",
             r.campos, r.pantallas,
             ajustes_acc().teclado_pantalla ? "todos con su icono" : "sin icono (apagado en Accesibilidad)",
             r.campos - r.ocultos - r.solo_leer, r.ocultos, r.solo_leer);
    return true;
}

}  // namespace

const Prueba PRUEBAS_TP[] = {
    {"El teclado: la mitad de abajo y las 4 capas", PR_CRITICA, t_forma},
    {"Cada tecla escribe lo que enseña (ñ y tildes)", 0, t_escribir},
    {"Retroceso borra la letra entera; < > mueven el cursor", 0, t_borrar},
    {"Capas: ABC, abc, 1#, ñá y Bloq Mayús", 0, t_capas},
    {"Intro, " LV_SYMBOL_OK " y cerrar (lo escrito se queda)", 0, t_intro},
    {"Contraseñas: sin burbuja", 0, t_contrasena},
    {"Las teclas actúan al soltar el dedo", 0, t_soltar},
    {"Letras de las teclas: con dibujo y caben", 0, t_letras},
    {"Avisos Mayús, Alt y Sym: tocarlos los deja fijos", 0, ui_prueba_avisos},
    {"Todos los campos: icono, abrir, subir y cerrar", 0, t_todos},   // (la última: la Pi la repite sin icono)
};
const size_t N_PRUEBAS_TP = sizeof(PRUEBAS_TP) / sizeof(PRUEBAS_TP[0]);
